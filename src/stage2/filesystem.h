#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stddef.h>
#include <stdint.h>

//0x55 0xAA on disk; read back as a little-endian uint16_t this is 0xAA55
#define BOOT_SIG 0xAA55

typedef uint16_t fatCluster16_t;

typedef enum
{
    READ_ONLY   = 0x01,
    HIDDEN      = 0x02,
    SYSTEM      = 0x04,
    VOLUME_ID   = 0x08,
    DIRECTORY   = 0x10,
    ARCHIVE     = 0x20,
    LFN         = READ_ONLY | HIDDEN | SYSTEM | VOLUME_ID
} FatAttribute;

typedef enum
{
    FAT_UNKNOWN = 0,
    FAT_12,
    FAT_16,
    FAT_32
} FatType;

typedef enum
{
    FS_OK = 0,
    FS_NO_PARTITION,
    FS_NO_FILESYSTEM,
    FS_NOT_SUPPORTED,
    FS_FILE_NOT_FOUND,
    FS_NO_BOOT_SIGNATURE,
    FS_IO_ERROR,
    FS_ROOT_DIR_NOT_LOADED,
} FsErr;

typedef struct 
{
    uint8_t drive;
    FatType type;

    //everything is scaled to BIOS sectors (512B)
    uint16_t reserved;
    uint32_t fatSectors;
    uint32_t rootSectors;
    uint32_t dataSectors;

    uint8_t  sectorsPerCluster;
    uint32_t totalSectors;
    uint32_t totalClusters;

    uint32_t fatLba;
    uint32_t dataLba;
    uint32_t rootLba;
    uint16_t rootEntries;

    //fat32 only
    uint32_t rootCluster;
} FatVolume;

typedef struct
{
    uint8_t     active;
    
    //start of partition
    uint8_t     startingHead;
    uint16_t    start; //bits 0-5: starting sector bits 6-15: starting cylinder

    uint8_t     systemId;
    
    //end of partition
    uint8_t     endingHead;
    uint16_t    end; //bits 0-5: ending sector bits 6-15: ending cylinder

    uint32_t    startLba;
    uint32_t    totalSectors;
} __attribute__((packed)) Partition;

FsErr FatInit(uint8_t drive, FatVolume *vol);
void *FatReadFile(const char *path, size_t size, uintptr_t dst, FatVolume *vol, FsErr *err);
uint32_t FatGetSize(const char *file, FsErr *err);

#endif
