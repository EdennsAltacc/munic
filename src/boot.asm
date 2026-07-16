[org 0x7c00]
KERNEL_OFFSET equ 0x8000

    mov [BOOT_DRIVE], dl
    mov bp, 0x7c00
    mov sp, bp

    call check_cpuid
    call load_kernel
    call switch_to_64bit
    jmp $

%include "src/gdt64.asm"

check_cpuid:
    pushfd
    pop eax
    mov ecx, eax
    xor eax, 1 << 21
    push eax
    popfd
    pushfd
    pop eax
    push ecx
    popfd
    cmp eax, ecx
    je no_cpuid
    
    mov eax, 0x80000000
    cpuid
    cmp eax, 0x80000001
    jb no_long_mode
    
    mov eax, 0x80000001
    cpuid
    test edx, 1 << 29
    jz no_long_mode
    ret

no_cpuid:
no_long_mode:
    mov ah, 0x0e
    mov al, 'E'
    int 0x10
    jmp $

load_kernel:
    mov di, 5
.retry:
    mov ax, 0x0000
    mov es, ax
    mov bx, KERNEL_OFFSET
    mov al, 20
    mov ch, 00
    mov dh, 00
    mov cl, 02
    mov dl, [BOOT_DRIVE]
    mov ah, 0x02
    int 0x13
    jnc .success
    
    xor ax, ax
    int 0x13
    dec di
    jnz .retry
    jmp disk_error
.success:
    ret

disk_error:
    mov ah, 0x0e
    mov al, 'D'
    int 0x10
    jmp $

[bits 16]
switch_to_64bit:
    cli
    
    mov edi, 0x1000
    xor eax, eax
    mov ecx, 3072
    rep stosd

    mov dword [0x1000], 0x2003
    mov dword [0x2000], 0x3003
    mov dword [0x3000], 0x0083

    mov eax, 0x1000
    mov cr3, eax

    mov eax, cr4
    or eax, 1 << 5
    mov cr4, eax

    mov ecx, 0xC0000080
    rdmsr
    or eax, 1 << 8
    wrmsr

    mov eax, cr0
    or eax, 1 << 31 | 1 << 0
    mov cr0, eax

    lgdt [gdt64_descriptor]
    jmp CODE_SEG:init_64bit

[bits 64]
init_64bit:
    mov ax, DATA_SEG
    mov ds, ax
    mov ss, ax
    mov es, ax
    mov fs, ax
    mov gs, ax

    mov rbp, 0x90000
    mov rsp, rbp

    mov rax, KERNEL_OFFSET
    jmp rax
    jmp $

BOOT_DRIVE db 0
times 510-($-$$) db 0
dw 0xaa55