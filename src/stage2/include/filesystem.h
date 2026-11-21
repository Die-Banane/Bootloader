#ifndef FILESYSTEM_H
#define FILESYSTEM_H

#include <stddef.h>
#include <stdint.h>

//0x55 0xAA on disk; read back as a little-endian uint16_t this is 0xAA55
#define BOOT_SIG 0xAA55

typedef struct
{
    uint8_t 	active;
    
    //start of partition
    uint8_t 	startingHead;
    uint16_t 	start; //bits 0-5: starting sector bits 6-15: starting cylinder

    uint8_t 	systemId;
    
    //end of partition
    uint8_t 	endingHead;
    uint16_t 	end; //bits 0-5: ending sector bits 6-15: ending cylinder

    uint32_t 	startLba;
    uint32_t 	totalSectors;
} __attribute__((packed)) Partition;

struct Mbr
{
    uint8_t		raw[440];

    //optional fields
    uint32_t		diskId;
    uint16_t		reserved;

    Partition		table[4];

    uint16_t		bootSignature;
} __attribute__((packed));

struct Ext16
{
    uint8_t 	driveNumber;
    uint8_t	flags;
    uint8_t	signature;
    uint32_t	volumeId;

    char	volumeLabel[11];
    char	systemIdentifier[8];

    uint8_t	raw[448];
} __attribute__((packed));

struct Ext32
{
    uint32_t	sectorsPerFat32;
    uint16_t	flags;
    uint16_t	fatVersion;
    uint32_t	rootCluster;
    uint16_t	fsInfoSector;
    uint16_t	backupBootSector;
    
    uint8_t	reserved[12];

    uint8_t	driveNumber;
    uint8_t	ntFlags;
    uint8_t	signature;
    uint32_t	volumeId;

    char	volumeLabel[11];
    char	systemIdentifier[8];

    uint8_t	raw[420];
} __attribute__((packed));

struct Bpb
{
    uint8_t 	jmp[3];
    char 	oemName[8];

    uint16_t 	bytesPerSector;
    uint8_t 	sectorsPerCluster;
    uint16_t 	reservedSectors;
    uint8_t 	fatCount;
    uint16_t 	rootEntriesCount;
    uint16_t 	totalSectors16;
    uint8_t 	mediadescriptor;
    uint16_t 	sectorsPerFat16;
    uint16_t 	sectorsPerTrack;
    uint16_t 	headCount;
    uint32_t 	hiddenSectors;
    uint32_t 	totalSectors32;

    union {
	struct Ext16 ext16;
	struct Ext32 ext32;
    } ext;

    uint16_t	bootSignature;
} __attribute__((packed));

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

struct Fs
{
    void *(*ReadFile)(const char *path, size_t size, uintptr_t dst, FsErr *err);
};

void FsInit(uint8_t drive, FsErr *err);
void *FsReadFile(const char *path, size_t size, uintptr_t dst);
Partition *GetActivePartition(void);

#endif
