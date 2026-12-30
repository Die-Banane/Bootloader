#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>
#include "stdio.h"
#include "bios.h"
#include "memory.h"
#include "filesystem.h"
#include "string.h"
#include "ctype.h"
#include "stdio.h"

struct Mbr
{
    uint8_t     raw[440];

    //optional fields
    uint32_t    diskId;
    uint16_t    reserved;

    Partition   table[4];

    uint16_t    bootSignature;
} __attribute__((packed));

struct Ext16
{
    uint8_t     driveNumber;
    uint8_t     flags;
    uint8_t     signature;
    uint32_t    volumeId;

    char        volumeLabel[11];
    char        systemIdentifier[8];

    uint8_t     raw[448];
} __attribute__((packed));

struct Ext32
{
    uint32_t    sectorsPerFat32;
    uint16_t    flags;
    uint16_t    fatVersion;
    uint32_t    rootCluster;
    uint16_t    fsInfoSector;
    uint16_t    backupBootSector;

    uint8_t     reserved[12];

    uint8_t     driveNumber;
    uint8_t     ntFlags;
    uint8_t     signature;
    uint32_t    volumeId;

    char        volumeLabel[11];
    char        systemIdentifier[8];

    uint8_t     raw[420];
} __attribute__((packed));

struct Bpb
{
    uint8_t     jmp[3];
    char        oemName[8];

    uint16_t    bytesPerSector;
    uint8_t     sectorsPerCluster;
    uint16_t    reservedSectors;
    uint8_t     fatCount;
    uint16_t    rootEntriesCount;
    uint16_t    totalSectors16;
    uint8_t     mediadescriptor;
    uint16_t    sectorsPerFat16;
    uint16_t    sectorsPerTrack;
    uint16_t    headCount;
    uint32_t    hiddenSectors;
    uint32_t    totalSectors32;

    union {
        struct Ext16 ext16;
        struct Ext32 ext32;
    } ext;

    uint16_t    bootSignature;
} __attribute__((packed));

struct DirEnt
{
    unsigned char   fileName[11];
    uint8_t         attributes;
    uint8_t         reserved;
    uint8_t         creationTimeTenth;
    uint16_t        creationTime;
    uint16_t        creationDate;
    uint16_t        lastAccessDate;
    uint16_t        firstClusterHigh; //for FAT 12 and FAT 16 always 0
    uint16_t        lastModTime;
    uint16_t        lastModDate;
    uint16_t        firstClusterLow;
    uint32_t        size;
} __attribute__((packed));

struct longFile
{
    uint8_t     order;
    char        firstChars[10];
    uint8_t     attribute; //always 0x0F
    uint8_t     type;
    uint8_t     checksum;
    char        middleChars[12];
    uint16_t    zero; //always 0
    char        finalChars[4];
} __attribute__((packed));

static struct
{
    /*union DirSlot {
      struct DirEnt ent;
      struct longFile lfn;
      } *dir;*/

    struct DirEnt *dir;
    uint32_t entries;
} rootDir = {0};

static Partition *GetActivePartition(void)
{
    static struct Mbr *mbr = (struct Mbr*)(MBR_POS);
    for (int i = 0; i < 4; i++)
    {
        if (mbr->table[i].active == 0x80) 
            return &mbr->table[i];
    }

    return NULL;
}

static bool LoadRootDir(FatVolume *vol)
{
    rootDir.dir = ReadDisk(vol->drive, vol->rootSectors, vol->rootLba, ROOT_DIR_POS);
    if (!rootDir.dir) return false;

    rootDir.entries = vol->rootEntries;

    return true;
}

static bool To83(const char *str, char out[12])
{
    // length = name + extension + '.'
    size_t len = strlen(str);
    if (len > 8 + 3 + 1) return false;

    size_t remaining;
    char *name = out;

    for (size_t i = 0; i < len; i++, name++)
    {
        if (str[i] != '.')
        {
            *name = toupper(str[i]);
        }
        else
        {
            if (i > 8) return false;
            remaining = 8 - i;
            for (size_t j = 0; j < remaining; j++, name++)
            {
                *name = ' ';
            }
            str += i + 1;
            break;
        }
    }

    for (size_t i = 0; i < 3; i++, str++, name++)
    {
        if (*str == '\0')
        {
            remaining = 3 - i;
            for (size_t j = 0; j < remaining; j++, name++)
                *name = ' ';

            break;
        }

        *name = toupper(*str);
    }

    *name = '\0';
    return true;
}

static struct DirEnt *GetEntry(const char *file, FsErr *err)
{
    if (!rootDir.dir)
    {
        *err = FS_ROOT_DIR_NOT_LOADED;
        return NULL;
    }

    char file83[12];
    To83(file, file83);

    for (size_t i = 0; i < rootDir.entries; i++)
    {
        struct DirEnt current = rootDir.dir[i];
        if (current.fileName[0] == 0x00) break; //end of a chain
        if (current.fileName[0] == 0xe5) continue; //this entry was deleted
        if (current.attributes & LFN) continue;
        if (current.attributes & (VOLUME_ID | DIRECTORY)) continue;

        if (memcmp(current.fileName, file83, 11) == 0)
        {
            *err = FS_OK;
            return &(rootDir.dir[i]);
        }
    }

    *err = FS_FILE_NOT_FOUND;
    return NULL;
}

static bool LoadCluster(uint16_t cluster, uintptr_t location, FatVolume *vol)
{
    uint64_t lba = (uint64_t)(cluster - 2) * vol->sectorsPerCluster + vol->dataLba;
    if (!ReadDisk(vol->drive, vol->sectorsPerCluster, lba, location))
        return false;

    return true;
}

static uint16_t GetNextCuster(uint16_t currentCluster, FatVolume *vol)
{
    uint32_t offset = (uint32_t)currentCluster * 2;
    uint64_t sector = (vol->fatLba + offset) / SECTOR_SIZE;
    uint16_t inSectorOffset = offset % SECTOR_SIZE;

    //reuse VBR_POS, because we only need the VBR to initialize the FatVolume struct
    uint16_t *loaded = (uint16_t*)ReadDisk(vol->drive, 1, sector, VBR_POS);

    uint16_t nextCluster = *(loaded + inSectorOffset);
    return nextCluster;
}

static FatType FatDetect(FatVolume *vol)
{
    if (vol->totalClusters < 4085)
        return FAT_12;
    else if (vol->totalClusters < 65525)
        return FAT_16;
    else
        return FAT_32;
}

FsErr FatInit(uint8_t drive, FatVolume *vol)
{
    const Partition *activePart = GetActivePartition();
    if (!activePart) return FS_NO_PARTITION;

    struct Bpb *bpb = ReadDisk(drive, 1, activePart->startLba, VBR_POS);
    if (!bpb || bpb->bootSignature != BOOT_SIG)
        return FS_NO_BOOT_SIGNATURE;

    uint16_t bps = bpb->bytesPerSector;
    uint8_t scale = bps / SECTOR_SIZE;

    //exFat is not supported; bps must be a power of two >= 512
    if (bps >= 512 && (bps & (bps - 1)) == 0 && bpb->sectorsPerCluster != 0)
    {
        uint32_t totalSectors = bpb->totalSectors16 == 0
            ? bpb->totalSectors32
            : bpb->totalSectors16;

        uint32_t fatSectors = bpb->fatCount * (bpb->sectorsPerFat16 == 0
            ? bpb->ext.ext32.sectorsPerFat32
            : bpb->sectorsPerFat16);

        uint32_t rootSectors = ((uint32_t)bpb->rootEntriesCount * 32 + (bps - 1)) / bps;

        uint32_t dataSectors = totalSectors - (fatSectors + rootSectors + bpb->reservedSectors);

        vol->totalClusters = dataSectors / bpb->sectorsPerCluster;

        //translate everything to bios sectors
        vol->totalSectors = totalSectors * scale;
        vol->fatSectors = fatSectors * scale;

        vol->rootSectors = rootSectors * scale;
        if ((uint32_t)vol->rootSectors * SECTOR_SIZE > SCRATCH_BUFFER_POS)
            return FS_NOT_SUPPORTED; //rootdir got to big

        vol->dataSectors = dataSectors * scale;

        vol->type = FatDetect(vol);
    }
    else
        vol->type = FAT_UNKNOWN;

    vol->reserved = bpb->reservedSectors * scale;
    vol->sectorsPerCluster = bpb->sectorsPerCluster * scale;

    vol->fatLba = activePart->startLba + vol->reserved;
    vol->rootLba = vol->fatLba + vol->fatSectors;
    vol->dataLba = vol->rootLba + vol->rootSectors;

    vol->drive = drive;

    vol->rootCluster = vol->type == FAT_32
        ? bpb->ext.ext32.rootCluster
        : 0;

    vol->rootEntries = bpb->rootEntriesCount;

    if (!LoadRootDir(vol))
        return FS_ROOT_DIR_NOT_LOADED;

    return FS_OK;
}

uint32_t FatGetSize(const char *file, FsErr *err)
{
    struct DirEnt *ent = GetEntry(file, err);
    return ent->size;
}

// reads size bytes of a file and puts them to dst in memory, if size is 0 it reads the whole file
static void *Fat16ReadFile(const char *file, size_t size, uintptr_t dst, FatVolume *vol, FsErr *err)
{
    struct DirEnt *ent = GetEntry(file, err);

    size_t bytesToRead = size == 0 ? (size_t)ent->size : size;
    uint32_t clusterSize = SECTOR_SIZE * vol->sectorsPerCluster;
    uint32_t remainingClusters = bytesToRead / clusterSize + (bytesToRead % clusterSize != 0 ? 1 : 0);

    uint16_t cluster = ent->firstClusterLow;
    uintptr_t dest = dst;
    while (remainingClusters > 0)
    {
        if (!LoadCluster(cluster, dest, vol))
            return NULL;

        remainingClusters--;
        dest += clusterSize;
        if (remainingClusters == 0) break;

        cluster = GetNextCuster(cluster, vol);
        if (cluster == 0xfff7) return NULL;
        if (cluster < 2) return NULL;
        if (cluster >= 0xfff8) return NULL;
    }

    return (void*)dst;
}

void *FatReadFile(const char *file, size_t size, uintptr_t dst, FatVolume *vol, FsErr *err)
{
    void *result;
    switch (vol->type)
    {
        case FAT_16:
            result = Fat16ReadFile(file, size, dst, vol, err);
            break;

        default:
            result = NULL;
    }
    return result;
}


