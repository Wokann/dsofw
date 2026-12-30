.include "include/firmware.inc"

.data
.global IrqWaitQueue
.type IrqWaitQueue,@object
IrqWaitQueue:
    .short 0
    .space 30
.size IrqWaitQueue, . - IrqWaitQueue

.section .rodata,data
@ Destination, copy length, clear length / 目标地址、复制长度、清零长度
.global Arm9CopyRegions
.type Arm9CopyRegions,@object
Arm9CopyRegions:
    .word ItcmRuntimeStart, ItcmInitSize, 0
    .word DtcmRuntimeStart, DtcmInitSize, 0
#if defined(EXTEND_BACKLIGHT5) && FW_REGION != INTL
    .word Extension9Start, Extension9Bytes, Extension9Zero
#elif defined(EXTEND_BACKLIGHT5)
    .word Arm9WorkStart, 0, Arm9WorkBytes
#endif
.size Arm9CopyRegions, . - Arm9CopyRegions
