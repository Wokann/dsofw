.text
.arm

@ Word copy routine retained in WRAM during program handoff.
@ 交接程序时留在 WRAM 的按字复制例程。
.global PxiStart
.type PxiStart,@function
PxiStart:
    add r12,r1,r2
CopyNextWord:
    cmp r1,r12
    ldmltia r0!,{r2}
    stmltia r1!,{r2}
    blt CopyNextWord
    bx lr
