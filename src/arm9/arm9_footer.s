.section .rodata,data
#ifdef KEEP_BOOT_RECORDS
.global Arm9SdkFooter
Arm9SdkFooter:
#endif
@ ARM9 SDK footer / ARM9 SDK 尾标
    .word 0xDEC00621, Arm9CrtOffset, 0
