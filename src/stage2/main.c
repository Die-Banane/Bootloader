#include "fs/fat/fat.h"
#include <stdio.h>
#include <console.h>
#include <filesystem.h>

void __attribute__((cdecl)) c_main(uint32_t size, uint16_t space, uint8_t bootDrive)
{
    FsErr err = FS_OK;
    ClearScreen();

    Partition *part = GetActivePartition();

    FatVolume vol;
    err = FatInit(bootDrive, part, &vol);
    
end:
    if (err != FS_OK)
    {
	SetColor(LIGHT_RED, BLACK);
	printf("somewhere an error occured");
    }
	
    for (;;)
	continue;
}
