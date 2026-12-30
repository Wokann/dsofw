ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x0380E000, LENGTH = 0x1000
}
__stack = 0x0380F800;
SECTIONS {
    .text : { KEEP(*(.start)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
