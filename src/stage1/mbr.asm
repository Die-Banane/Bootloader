org 0x7C00
BITS 16

jmp short main
nop

;dummy FAT16 BPB
;some BIOS require these
OEMName:            db "DUMMY   "
BytesPerSector:     dw 512
SectorsPerCluster:  db 1
ReservedSectors:    dw 1
FATCount:           db 2
RootEntries:        dw 512
TotalSectors16:     dw 0
MediaDescriptor:    db 0xF8
SectorsPerFAT16:    dw 32
SectorsPerTrack:    dw 63
HeadCount:          dw 255
HiddenSectors:      dd 0
TotalSectors32:     dd 0x00010000
DriveNumber:        db 0x80
Reserved:           db 0
ExtendedSignature:  db 0x29
VolumeID:           dd 0x12345678
VolumeLabel:        db "DUMMY      "
SystemIdentifier:   db "FAT16   "

main:
;initialisation
    cli
    jmp 0x0000:.cs_init
.cs_init:
    xor ax, ax
    mov es, ax
    mov ds, ax
    mov ss, ax
    mov sp, 0x7C00
    sti

    mov [boot_drive], dl    ;save bootdrive

;error if booting from floppy disk
    cmp dl, 0x80
    jb error

;chech if BIOS supports extended mode
    mov ah, 0x41
    mov bx, 0x55AA
    int 0x13

    jc error
    cmp bx, 0xAA55
    jne error

    mov dl, [boot_drive]
    mov ah, 0x42
    mov si, DAP
    int 0x13
    jc error

    xor ax, ax
    mov al, [boot_drive]
    push ax         ;pass boot_drive to stage 2 (zero-extended 16 bit)

    jmp 0x7E00          ;stage 2 location

halt:
    hlt
    jmp halt

error:
    jmp halt
;TODO: think of a good way to do proper error handling

DAP:
    .size:          db 0x10
                    db 0
    .count:         dw 24
    .offset:        dw 0x7E00
    .segment:       dw 0
    .start_sector:  dq 1

boot_drive: db 0

times 510 - ($ - $$) db 0
dw 0xAA55
