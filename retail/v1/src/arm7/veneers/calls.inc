@ Each veneer owns its target word, even when two targets are equal.
@ 每个跳板各自保存目标地址，相同目标也不共用常量池。
@ Thumb callers first switch to ARM. / Thumb 调用点先切换到 ARM 状态。
.macro ThumbToArm entry, target
.thumb
.global \entry
.type \entry,@function
\entry:
    bx pc
    nop
.arm
    ldr pc,1f
1:  .word \target
.endm

@ BX uses the target's low bit to return to Thumb. / BX 根据目标最低位转回 Thumb。
.macro ThumbToThumb entry, target
.thumb
.global \entry
.type \entry,@function
\entry:
    bx pc
    nop
.arm
    ldr r12,1f
    bx r12
1:  .word \target
.endm

.macro ArmToThumb entry, target
.arm
.global \entry
.type \entry,@function
\entry:
    ldr r12,1f
    bx r12
1:  .word \target
.endm
