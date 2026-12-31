ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x023F6000, LENGTH = 0x2000
}
__stack = ORIGIN(boot);
SECTIONS {
    .text : { KEEP(*(.start)) KEEP(*(.late)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT(lateEntry == 0x023F6024, "check COMPACT_FONT_ENTRY")
ASSERT(compactCrc16 == 0x023F6028, "check COMPACT_CRC_ENTRY")
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
