ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x02100000, LENGTH = 0x10000
}
__stack = ORIGIN(boot);
SECTIONS {
    .text : { KEEP(*(.start)) KEEP(*(.late)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT(finishCjk == 0x02100024, "check COMPACT_FONT_ENTRY")
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
