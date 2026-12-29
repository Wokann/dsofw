@ BSS reference points; gaps have no file bytes. / BSS 引用位置，不占用镜像空间。
.bss
.global ChildSendCommand
ChildSendCommand:                   .space 0x4
.global SessionDrop
SessionDrop:                        .space 0x8
.global ParentSend
ParentSend:                         .space 0x8
.global ParentDrop
ParentDrop:                         .space 0x8
.global LinkDrop
LinkDrop:                           .space 0x8
.global RejectedStation
RejectedStation:                    .space 0xC
.global RadioTickCommand
RadioTickCommand:                      .space 0x4
