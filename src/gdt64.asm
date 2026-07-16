gdt64_start:
gdt64_null:
    dq 0x0
gdt64_code:
    dq 0x00209A0000000000
gdt64_data:
    dq 0x0000920000000000
gdt64_end:

gdt64_descriptor:
    dw gdt64_end - gdt64_start - 1
    dd gdt64_start

CODE_SEG equ gdt64_code - gdt64_start
DATA_SEG equ gdt64_data - gdt64_start
