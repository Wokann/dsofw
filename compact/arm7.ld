ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x0380E000, LENGTH = 0x1000
}
__stack = 0x0380F800;
SECTIONS {
    .text : { KEEP(*(.start)) KEEP(*(.late)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT((finishStreams & ~1) == 0x0380e024, "check late ARM7 entry")
ASSERT(__stack == 0x0380F800 && __stack + RecoveryTailBytes <= 0x0380FBE0,
       "recovery tail overlaps BIOS workspace")
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
