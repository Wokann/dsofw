.text
.thumb

@ Reset enters Thumb here before using the shared file description.
@ 复位流程经此跳转到读取共享文件描述的 Thumb 函数。
.global DownloadEntry
.type DownloadEntry,@function
DownloadEntry:
    ldr r3,DownloadTarget
    bx r3
DownloadTarget:	.word RestoreDownloadedProgram
