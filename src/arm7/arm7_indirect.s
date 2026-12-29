.include "include/firmware.inc"

.text
.thumb

@ ===== function __call_via_r0 =====
.global __call_via_r0
.type __call_via_r0,@function
__call_via_r0:
	bx r0
	.balign 4, 0

@ ===== function __call_via_r1 =====
.global __call_via_r1
.type __call_via_r1,@function
__call_via_r1:
	bx r1
	.balign 4, 0

@ ===== function __call_via_r2 =====
.global __call_via_r2
.type __call_via_r2,@function
__call_via_r2:
	bx r2
	.balign 4, 0

@ ===== function __call_via_r3 =====
.global __call_via_r3
.type __call_via_r3,@function
__call_via_r3:
	bx r3
	.balign 4, 0

@ ===== function __call_via_r4 =====
.global __call_via_r4
.type __call_via_r4,@function
__call_via_r4:
	bx r4
	.balign 4, 0

@ ===== function __call_via_r5 =====
.global __call_via_r5
.type __call_via_r5,@function
__call_via_r5:
	bx r5
	.balign 4, 0
