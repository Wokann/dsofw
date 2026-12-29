.section .rodata,data
@ CRT：复制描述符范围、初始化数据源、主 BSS 范围。
@ CRT: copy-descriptor bounds, initialized-data source, main BSS bounds.
.global Arm9CrtDataInitTable
.type Arm9CrtDataInitTable,@object
Arm9CrtDataInitTable:
	.word Arm9CopyTable, Arm9CopyTableEnd
	.word Arm9BssStart
	.word Arm9BssStart, UiImageStart
