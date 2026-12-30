#include "stdio.h"
#include "console.h"
#include "filesystem.h"
#include <stddef.h>
#include <stdint.h>

void __attribute__((cdecl)) c_main(uint32_t size, uint16_t space, uint8_t bootDrive)
{
    FsErr err = FS_OK;
    ClearScreen();

    FatVolume vol = {0};
    err = FatInit(bootDrive, &vol);
    uint32_t fileSize = FatGetSize("foo.txt", &err);
    char *test = FatReadFile("foo.txt", 0, 0x1000500, &vol, &err);

    if (err != FS_OK || !test)
    {
        SetColor(LIGHT_RED, BLACK);
        printf("somewhere an error occured");
        goto end;
    }

    for (uint32_t i = 0; i < fileSize; i++)
        Putc(test[i]);

end:
    for (;;)
        continue;
}
