/*		this is a memory map of stage2
 * 
 *		    +----------------------------+
 * 		    |  Reserved for BIOS         |
 * 0x500 	+----------------------------+
 * 		    |  VBR of active partition   |
 * 0x700	+----------------------------+
 *		    |  Root directory of active  |
 *		    |  partition                 |
 * 0x4700	+----------------------------+
 *		    |  free                      |
 * 0x4800	+----------------------------+
 *		    |  ReadDisk scratch buffer   |
 * 0x6800	+----------------------------+
 *		    |  Stack                     |
 * 0x7C00	+----------------------------+
 *		    |  Dap for BiosReadDisk      |
 * 0x7E00	+----------------------------+
 *		    |  Stage 2                   |
 *		    +----------------------------+
 *
 */


#ifndef MEMORY_H
#define MEMORY_H

#define VBR_POS 		        0x500
#define ROOT_DIR_POS 		    0x700
#define SCRATCH_BUFFER_POS 	    0x4800
#define SCRATCHBUFFER_SIZE 	    (0x6800-0x4800)
#define SCRATCHBUFFER_SECTORS 	(SCRATCHBUFFER_SIZE/512)
#define DAP_ADR 		        0x7C00
#define STAGE2_POS 		        0x7E00

#define MBR_POS             0x7C00
#define RM_MAX              (0xffff*0x10+0xffff) //highest addressabile address in real mode
#define VGA_POS             0xB8000
#define MAX_READ_SECTORS    127

#endif
