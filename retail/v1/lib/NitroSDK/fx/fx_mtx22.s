.text
.thumb
@ Write the diagonal first, then zero the off-diagonal pair. / 先写两个缩放系数，再清零非对角项。
.global MTX_Scale22_
.type MTX_Scale22_,@function
MTX_Scale22_:
	stmia r0!,{r1}
	mov r1,#0x0
	str r2,[r0,#0x8]
	mov r2,#0x0
	stmia r0!,{r1,r2}
	bx lr
