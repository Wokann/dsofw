ENTRY(_start)
MEMORY {
    boot (rx) : ORIGIN = 0x0380E000, LENGTH = 0x800
}
/* Leave 4 KiB for the font model and call stack. / 字形模型和调用栈共预留 4 KiB。 */
__stack = 0x0380F800;
SECTIONS {
    .text : { KEEP(*(.start)) *(.text*) *(.rodata*) . = ALIGN(4); } > boot
    .data : { *(.data*) *(.bss*) *(COMMON) } > boot
}
ASSERT(SIZEOF(.data) == 0, "stage must not need a C runtime")
