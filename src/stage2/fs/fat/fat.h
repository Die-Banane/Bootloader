#ifndef FAT_H
#define FAT_H

#include <stddef.h>
#include <stdint.h>
#include <filesystem.h>

typedef uint16_t cluster16_t;

typedef enum
{
    READ_ONLY	= 0x01,
    HIDDEN	= 0x02,
    SYSTEM	= 0x04,
    VOLUME_ID	= 0x08,
    DIRECTORY	= 0x10,
    ARCHIVE	= 0x20,
    LFN		= READ_ONLY | HIDDEN | SYSTEM | VOLUME_ID
} FAT_ATTRIBUTES;

typedef enum
{
    FAT_UNKNOWN = 0,
    FAT_12,
    FAT_16,
    FAT_32
} FatType;

typedef struct 
{
    uint8_t drive;
    FatType type;

    uint16_t reserved;
    uint32_t fatSectors;
    uint32_t rootSectors;
    uint32_t dataSectors;

    uint16_t bytesPerSector;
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

FsErr FatInit(uint8_t drive, Partition *activePart, FatVolume *vol);
Partition *GetActivePartition(void);

void *Fat16ReadFile(const char *path, size_t size, uintptr_t dst, FsErr *err, FatVolume *vol);

#endif
