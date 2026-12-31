ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x02368000, LENGTH = 0x7000
}
__stack = 0x02370000;
SECTIONS {
    .text : { KEEP(*(.start)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
