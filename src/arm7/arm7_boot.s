.include "include/firmware.inc"

.section .rodata,data
	.word RunFunctionPointerList
	.word 0x21, 0x100180
.global BootProcedureMask
BootProcedureMask:
	.word 0x3249

.data
@ CRT：复制描述符范围、初始化数据源、主 BSS 范围。
@ CRT: copy-descriptor bounds, initialized-data source, main BSS bounds.
.global Arm7CrtDataInitTable
Arm7CrtDataInitTable:
	.word Arm7CopyTable, Arm7CopyTableEnd
	.word Arm7BssStart
#if defined(EXTEND_BACKLIGHT5) && FW_REGION != INTL
	.word Arm7BssStart, Arm7ResidentEnd
#else
	.word Arm7BssStart, Arm7BssEnd
#endif
