OUTPUT_FORMAT("binary")
ENTRY(kernel_main)

SECTIONS
{
    . = 0x8000;

    .text : AT(0x8000) {
        *(.text.kernel_main)
        *(.text)
    }

    .rodata : {
        *(.rodata)
    }

    .data : {
        *(.data)
    }

    .bss : {
        *(.bss)
    }
}