#ifndef FAT_H
#define FAT_H

#include <stddef.h>
#include <stdint.h>



FsErr FatInit(uint8_t drive, Partition *activePart, FatVolume *vol);
Partition *GetActivePartition(void);

#endif
