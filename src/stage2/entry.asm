BITS 16

extern c_main
extern _size
global entry

section .data
space: dw 0
boot_drive: db 0

section .text
entry:
    pop ax
    mov [boot_drive], al
   
;get the starting address of EBDA
    xor ax, ax
    int 0x12
    mov [space], ax
    
    call enable_a20
    cmp ax, 1
    jne halt 		;TODO: make error function

    cli
    lgdt [gdtr]
    mov eax, cr0
    or eax, 1
    mov cr0, eax

    jmp 0x08:pm_entry

halt:
    hlt
    jmp halt

BITS 32
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x7C00

    movzx eax, byte [boot_drive]
    movzx ebx, word [space]

    push eax
    push ebx
    push _size

    call c_main

pm_halt:
    hlt
    jmp pm_halt

%include "a20.asm"
%include "gdt.asm"
