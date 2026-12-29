@ NDS registers, shared structures and header fields. / 寄存器、共享结构与固件头字段。
.equ REG_DISPCNT_A,                                     0x04000000
.equ REG_DISPSTAT,                                      0x04000004
.equ REG_VCOUNT,                                        0x04000006
.equ REG_BG0CNT,                                        0x04000008
.equ REG_BG1CNT,                                        0x0400000a
.equ REG_BG2CNT,                                        0x0400000c
.equ REG_BG3CNT,                                        0x0400000e
.equ REG_BG0HOFS,                                       0x04000010
.equ REG_BG1HOFS,                                       0x04000014
.equ REG_BG2HOFS,                                       0x04000018
.equ REG_BG3HOFS,                                       0x0400001c
.equ REG_BG2PA,                                         0x04000020
.equ REG_BG2PD,                                         0x04000026
.equ REG_BG3PA,                                         0x04000030
.equ REG_BG3PD,                                         0x04000036
.equ REG_BLDCNT,                                        0x04000050
.equ REG_BLDALPHA,                                      0x04000052
.equ REG_MASTER_BRIGHT,                                 0x0400006c
.equ REG_DMA0SAD,                                       0x040000b0
.equ REG_DMA0FILL,                                      0x040000e0
.equ REG_DISPCNT_B,                                     0x04001000
.equ REG_BG0CNT_SUB,                                    0x04001008
.equ REG_BG1CNT_SUB,                                    0x0400100a
.equ REG_BG2CNT_SUB,                                    0x0400100c
.equ REG_BG3CNT_SUB,                                    0x0400100e
.equ REG_BG0HOFS_SUB,                                   0x04001010
.equ REG_BG1HOFS_SUB,                                   0x04001014
.equ REG_BG2HOFS_SUB,                                   0x04001018
.equ REG_BG3HOFS_SUB,                                   0x0400101c
.equ REG_BG2PA_SUB,                                     0x04001020
.equ REG_BG2PD_SUB,                                     0x04001026
.equ REG_BG3PA_SUB,                                     0x04001030
.equ REG_BG3PD_SUB,                                     0x04001036
.equ REG_BLDCNT_SUB,                                    0x04001050
.equ REG_BLDALPHA_SUB,                                  0x04001052
.equ REG_MASTER_BRIGHT_SUB,                             0x0400106c
.equ REG_IME,                                           0x04000208
.equ REG_IE,                                            0x04000210
.equ REG_IF,                                            0x04000214
.equ REG_EXMEMCNT_ARM9,                                 0x04000204
.equ REG_KEYINPUT,                                      0x04000130
.equ REG_KEYXY,                                         0x04000136
.equ REG_RCNT_ARM7,                                     0x04000134
.equ REG_SIODATA32_ARM7,                                0x04000120
.equ REG_SIOCNT_ARM7,                                   0x04000128
.equ TIMER0_DATA,                                       0x04000100
.equ TIMER0_CR,                                         0x04000102
.equ TIMER1_DATA,                                       0x04000104
.equ TIMER1_CR,                                         0x04000106
.equ REG_IPC_SYNC,                                      0x04000180
.equ REG_IPC_FIFO_CR,                                   0x04000184
.equ REG_IPC_FIFO_TX,                                   0x04000188
.equ REG_IPC_FIFO_RX,                                   0x04100000
.equ REG_AUXSPICNT,                                     0x040001a0
.equ REG_ROMCTRL,                                       0x040001a4
.equ REG_GCCMDOUT,                                      0x040001a8
.equ REG_SPICNT,                                        0x040001c0
.equ REG_SPIDATA,                                       0x040001c2
.equ VRAM_A_CR,                                         0x04000240
.equ VRAM_B_CR,                                         0x04000241
.equ VRAM_C_CR,                                         0x04000242
.equ VRAM_D_CR,                                         0x04000243
.equ VRAM_E_CR,                                         0x04000244
.equ VRAM_F_CR,                                         0x04000245
.equ VRAM_G_CR,                                         0x04000246
.equ REG_WRAMCNT,                                       0x04000247
.equ VRAM_H_CR,                                         0x04000248
.equ VRAM_I_CR,                                         0x04000249
.equ REG_DIVCNT,                                        0x04000280
.equ REG_DIV_NUMER,                                     0x04000290
.equ REG_DIV_DENOM,                                     0x04000298
.equ REG_DIV_RESULT,                                    0x040002a0
.equ REG_SQRTCNT,                                       0x040002b0
.equ REG_SQRT_PARAM,                                    0x040002b8
.equ REG_POSTFLG,                                       0x04000300
.equ REG_POWERCNT,                                      0x04000304
.equ REG_POWERCNT_ARM7,                                 0x04000304
.equ REG_WIFIWAITCNT_ARM7,                              0x04000206
.equ REG_GCDATAIN,                                      0x04100010
.equ REG_SOUNDCNT_ARM7,                                 0x04000500
.equ SCHANNEL0_CR,                                      0x04000400
.equ SCHANNEL0_SAD,                                     0x04000404
.equ SCHANNEL0_PNT,                                     0x0400040a
.equ SCHANNEL0_LEN,                                     0x0400040c
.equ SCHANNEL0_PAN,                                     0x04000402
.equ SCHANNEL0_TIMER,                                   0x04000408
.equ REG_SNDCAP0CNT,                                    0x04000508
.equ REG_SNDCAP1CNT,                                    0x04000509
.equ REG_SNDCAP0DAD,                                    0x04000510
.equ REG_SNDCAP0LEN,                                    0x04000514
.equ KEYXY_LID_CLOSED,                                  (1 << 7)
.equ BG_PALETTE,                                        0x05000000
.equ BG_PALETTE_SUB,                                    BG_PALETTE + 0x400
.equ VRAM_A,                                            0x06800000
.equ VRAM_SUB_BG,                                       0x06200000
.equ OAM,                                               0x07000000
.equ OAM_SUB,                                           OAM + 0x400
.equ Arm7WramBase,                                      0x03800000
.equ Arm7WramEnd,                                       0x03810000
.equ Arm7SharedWramStart,                               0x037f8000
.equ Arm7FirmwareReservedWramStart,                     0x0380f000
.equ Bios9NintendoLogoAddress,                          0xffff0020
.equ Bios7IrqFlagsAddress,                              0x0380fff8
.equ Bios7IrqHandlerSlot,                               0x0380fffc
.equ FirmwareWlWorkPointerSlot,                         0x0380fff4
.equ WifiIoWs1Base,                                     0x04808000
.equ WifiRamBase,                                       0x04804000
.equ REG_WIFI_MODE_RST,                                 WifiIoWs1Base + 0x004
.equ REG_WIFI_MODE_WEP,                                 WifiIoWs1Base + 0x006
.equ REG_WIFI_TXSTATCNT,                                WifiIoWs1Base + 0x008
.equ REG_WIFI_UNKNOWN_00A,                              WifiIoWs1Base + 0x00A
.equ REG_WIFI_IF,                                       WifiIoWs1Base + 0x010
.equ REG_WIFI_IE,                                       WifiIoWs1Base + 0x012
.equ REG_WIFI_MACADDR_0,                                WifiIoWs1Base + 0x018
.equ REG_WIFI_BSSID_0,                                  WifiIoWs1Base + 0x020
.equ REG_WIFI_AID_LOW,                                  WifiIoWs1Base + 0x028
.equ REG_WIFI_AID_FULL,                                 WifiIoWs1Base + 0x02A
.equ REG_WIFI_TX_RETRYLIMIT,                            WifiIoWs1Base + 0x02C
.equ REG_WIFI_RXCNT,                                    WifiIoWs1Base + 0x030
.equ REG_WIFI_WEP_CNT,                                  WifiIoWs1Base + 0x032
.equ REG_WIFI_POWER_US,                                 WifiIoWs1Base + 0x036
.equ REG_WIFI_POWER_TX,                                 WifiIoWs1Base + 0x038
.equ REG_WIFI_POWERSTATE,                               WifiIoWs1Base + 0x03C
.equ REG_WIFI_POWERFORCE,                               WifiIoWs1Base + 0x040
.equ REG_WIFI_RANDOM,                                   WifiIoWs1Base + 0x044
.equ REG_WIFI_UNKNOWN_048,                              WifiIoWs1Base + 0x048
.equ REG_WIFI_RXBUF_BEGIN,                              WifiIoWs1Base + 0x050
.equ REG_WIFI_RXBUF_END,                                WifiIoWs1Base + 0x052
.equ REG_WIFI_RXBUF_WRCSR,                              WifiIoWs1Base + 0x054
.equ REG_WIFI_RXBUF_WR_ADDR,                            WifiIoWs1Base + 0x056
.equ REG_WIFI_RXBUF_RD_ADDR,                            WifiIoWs1Base + 0x058
.equ REG_WIFI_RXBUF_READCSR,                            WifiIoWs1Base + 0x05A
.equ REG_WIFI_RXBUF_GAP,                                WifiIoWs1Base + 0x062
.equ REG_WIFI_TXBUF_WR_ADDR,                            WifiIoWs1Base + 0x068
.equ REG_WIFI_TXBUF_BEACON,                             WifiIoWs1Base + 0x080
.equ REG_WIFI_TXBUF_TIM,                                WifiIoWs1Base + 0x084
.equ REG_WIFI_LISTENCOUNT,                              WifiIoWs1Base + 0x088
.equ REG_WIFI_BEACONINT,                                WifiIoWs1Base + 0x08C
.equ REG_WIFI_LISTENINT,                                WifiIoWs1Base + 0x08E
.equ REG_WIFI_TXBUF_CMD,                                WifiIoWs1Base + 0x090
.equ REG_WIFI_TXBUF_REPLY1,                             WifiIoWs1Base + 0x094
.equ REG_WIFI_TXBUF_REPLY2,                             WifiIoWs1Base + 0x098
.equ REG_WIFI_TXBUF_LOC1,                               WifiIoWs1Base + 0x0A0
.equ REG_WIFI_TXBUF_LOC3,                               WifiIoWs1Base + 0x0A8
.equ REG_WIFI_TXREQ_RESET,                              WifiIoWs1Base + 0x0AC
.equ REG_WIFI_TXREQ_SET,                                WifiIoWs1Base + 0x0AE
.equ REG_WIFI_TXREQ_READ,                               WifiIoWs1Base + 0x0B0
.equ REG_WIFI_TXBUF_RESET,                              WifiIoWs1Base + 0x0B4
.equ REG_WIFI_TXBUSY,                                   WifiIoWs1Base + 0x0B6
.equ REG_WIFI_TXSTAT,                                   WifiIoWs1Base + 0x0B8
.equ REG_WIFI_PREAMBLE,                                 WifiIoWs1Base + 0x0BC
.equ REG_WIFI_CMD_TOTALTIME,                            WifiIoWs1Base + 0x0C0
.equ REG_WIFI_CMD_REPLYTIME,                            WifiIoWs1Base + 0x0C4
.equ REG_WIFI_RXFILTER,                                 WifiIoWs1Base + 0x0D0
.equ REG_WIFI_RXFILTER2,                                WifiIoWs1Base + 0x0E0
.equ REG_WIFI_US_COUNTCNT,                              WifiIoWs1Base + 0x0E8
.equ REG_WIFI_US_COMPARECNT,                            WifiIoWs1Base + 0x0EA
.equ REG_WIFI_US_COMPARE0,                              WifiIoWs1Base + 0x0F0
.equ REG_WIFI_US_COMPARE1,                              WifiIoWs1Base + 0x0F2
.equ REG_WIFI_US_COMPARE2,                              WifiIoWs1Base + 0x0F4
.equ REG_WIFI_US_COMPARE3,                              WifiIoWs1Base + 0x0F6
.equ REG_WIFI_US_COUNT0,                                WifiIoWs1Base + 0x0F8
.equ REG_WIFI_US_COUNT1,                                WifiIoWs1Base + 0x0FA
.equ REG_WIFI_US_COUNT2,                                WifiIoWs1Base + 0x0FC
.equ REG_WIFI_US_COUNT3,                                WifiIoWs1Base + 0x0FE
.equ REG_WIFI_CONTENTFREE,                              WifiIoWs1Base + 0x10C
.equ REG_WIFI_CMD_COUNT,                                WifiIoWs1Base + 0x118
.equ REG_WIFI_CONFIG_124,                               WifiIoWs1Base + 0x124
.equ REG_WIFI_CONFIG_128,                               WifiIoWs1Base + 0x128
.equ REG_WIFI_POST_BEACON,                              WifiIoWs1Base + 0x134
.equ REG_WIFI_CONFIG_140,                               WifiIoWs1Base + 0x140
.equ REG_WIFI_CONFIG_150,                               WifiIoWs1Base + 0x150
.equ REG_WIFI_BB_CNT,                                   WifiIoWs1Base + 0x158
.equ REG_WIFI_BB_WRITE,                                 WifiIoWs1Base + 0x15A
.equ REG_WIFI_BB_READ,                                  WifiIoWs1Base + 0x15C
.equ REG_WIFI_BB_BUSY,                                  WifiIoWs1Base + 0x15E
.equ REG_WIFI_BB_MODE,                                  WifiIoWs1Base + 0x160
.equ REG_WIFI_BB_POWER,                                 WifiIoWs1Base + 0x168
.equ REG_WIFI_RF_DATA2,                                 WifiIoWs1Base + 0x17C
.equ REG_WIFI_RF_DATA1,                                 WifiIoWs1Base + 0x17E
.equ REG_WIFI_RF_BUSY,                                  WifiIoWs1Base + 0x180
.equ REG_WIFI_RF_CNT,                                   WifiIoWs1Base + 0x184
.equ REG_WIFI_TX_HDR_CNT,                               WifiIoWs1Base + 0x194
.equ REG_WIFI_RF_PINS,                                  WifiIoWs1Base + 0x19C
.equ REG_WIFI_RXSTAT_INC_IF,                            WifiIoWs1Base + 0x1A8
.equ REG_WIFI_RXSTAT_INC_IE,                            WifiIoWs1Base + 0x1AA
.equ REG_WIFI_RXSTAT_OVF_IF,                            WifiIoWs1Base + 0x1AC
.equ REG_WIFI_RXSTAT_OVF_IE,                            WifiIoWs1Base + 0x1AE
.equ REG_WIFI_RXSTAT,                                   WifiIoWs1Base + 0x1B0
.equ REG_WIFI_TX_ERR_COUNT,                             WifiIoWs1Base + 0x1C0
.equ REG_WIFI_CMD_STAT,                                 WifiIoWs1Base + 0x1D0
.equ REG_WIFI_TX_SEQNO,                                 WifiIoWs1Base + 0x210
.equ REG_WIFI_RF_STATUS,                                WifiIoWs1Base + 0x214
.equ REG_WIFI_UNKNOWN_228,                              WifiIoWs1Base + 0x228
.equ REG_WIFI_UNKNOWN_244,                              WifiIoWs1Base + 0x244
.equ REG_WIFI_RXTX_ADDR,                                WifiIoWs1Base + 0x268
.equ REG_WIFI_UNKNOWN_290,                              WifiIoWs1Base + 0x290
.equ FirmwareHeaderDataBytes,                           0x000180
.equ FirmwareHeaderP3RomaddrOffset,                     0x0000
.equ FirmwareHeaderP4RomaddrOffset,                     0x0002
.equ FirmwareHeaderP3P4Crc16Offset,                     0x0004
.equ FirmwareHeaderP1P2Crc16Offset,                     0x0006
.equ FirmwareHeaderIdentifierOffset,                    0x0008
.equ FirmwareHeaderP1RomaddrOffset,                     0x000c
.equ HeaderPart1RamaddrOffset,                          0x000e
.equ FirmwareHeaderP2RomaddrOffset,                     0x0010
.equ HeaderPart2RamaddrOffset,                          0x0012
.equ HeaderShiftAmountsOffset,                          0x0014
.equ FirmwareHeaderP5RomaddrOffset,                     0x0016
.equ FirmwareHeaderTimestampOffset,                     0x0018
.equ FirmwareHeaderConsoleTypeOffset,                   0x001d
.equ FirmwareHeaderUnused1Offset,                       0x001e
.equ FirmwareHeaderUserSettingsOffset,                  0x0020
.equ FirmwareHeaderUnknown1Offset,                      0x0022
.equ FirmwareHeaderUnknown2Offset,                      0x0024
.equ FirmwareHeaderP5Crc16Offset,                       0x0026
.equ FirmwareHeaderUnused2Offset,                       0x0028
.equ FirmwareHeaderWifiConfigCrc16Offset,               0x002a
.equ FirmwareHeaderWifiConfigLengthOffset,              0x002c
.equ FirmwareHeaderWifiConfigOffset,                    0x002e
.equ FirmwarePart1RamaddrEncodingBase,                  0x02800000
.equ FirmwarePart2RamaddrEncodingBase,                  0x03810000
.equ FirmwareBootInfoAddress,                           0x027ffc00
.equ FirmwareBootParamAddress,                          0x027ffc40
.equ BootInfoCardHeaderCrc16Offset,                     0x00000008
.equ BootInfoBios7Crc16Offset,                          0x00000010
.equ BootInfoCardSecureDisableOffset,                   0x00000012
.equ BootInfoHasSerialDebuggerOffset,                   0x00000014
.equ BootInfoRtcRandomOffset,                           0x00000017
.equ BootInfoGbaIdOffset,                               0x00000030
.equ BootInfoGbaFlagsOffset,                            0x00000035
.equ BootInfoVBlankCountOffset,                         0x0000003c
.equ FirmwareWlAdjustedTimeSlot,                        0x0380fff0
.equ FirmwareUserSettingsSharedAddress,                 0x027ffc80
.equ UserSettingsThemeOffset,                           0x02
.equ UserSettingsBirthMonthOffset,                      0x03
.equ UserSettingsBirthDayOffset,                        0x04
.equ UserSettingsNameOffset,                            0x06
.equ UserSettingsNameLengthOffset,                      0x1a
.equ UserSettingsMessageOffset,                         0x1C
.equ UserSettingsMessageLengthOffset,                   0x50
.equ UserSettingsAlarmHourOffset,                       0x52
.equ UserSettingsTouchAdcX1Offset,                      0x58
.equ UserSettingsTouchAdcY1Offset,                      0x5a
.equ UserSettingsTouchPixelX1Offset,                    0x5c
.equ UserSettingsTouchPixelY1Offset,                    0x5d
.equ UserSettingsTouchAdcX2Offset,                      0x5e
.equ UserSettingsTouchAdcY2Offset,                      0x60
.equ UserSettingsTouchPixelX2Offset,                    0x62
.equ UserSettingsTouchPixelY2Offset,                    0x63
.equ UserSettingsOptionsOffset,                         0x64
.equ UserSettingsRtcOffset,                             0x68
.equ NdsCartHeaderRamAddress,                           0x027ffe00
.equ NdsCartHeaderEnd,                                 NdsCartHeaderRamAddress + 0x200
.equ NdsCartHeaderNintendoLogoOffset,                   0xC0
.equ NdsCartHeaderArm9EntryAddress,                    NdsCartHeaderRamAddress + 0x24
.equ NdsCartHeaderArm9RamAddress,                       NdsCartHeaderRamAddress + 0x28
.equ NdsCartHeaderArm9SizeAddress,                      NdsCartHeaderRamAddress + 0x2c
.equ NdsCartHeaderArm7EntryAddress,                    NdsCartHeaderRamAddress + 0x34
.equ NdsCartHeaderArm7RamAddress,                       NdsCartHeaderRamAddress + 0x38
.equ NdsCartHeaderArm7SizeAddress,                      NdsCartHeaderRamAddress + 0x3c
.equ Bios9DebugVectorAddress,                           0x027ffd9c
.equ FirmwareSystemWorkAddress,                         FirmwareBootInfoAddress
.equ SystemWorkRtcOffset,                               0x1e8
.equ SystemWorkWirelessCallbackControlOffset,           0x396
.equ SystemWorkArm9ThreadInfoOffset,                    0x3a0
.equ SystemWorkArm7ThreadInfoOffset,                    0x3a4
.equ SystemWorkKeyXYStateOffset,                        0x3a8
.equ SystemWorkLidClosedMask,                           (1 << 15)
.equ SystemWorkTouchPanelOffset,                        0x3aa
.equ SystemWorkArm9LockIdsOffset,                       0x3b0
.equ SystemWorkArm7LockIdsOffset,                       0x3b8
.equ SystemWorkVramCLockOffset,                         0x3C0
.equ SystemWorkCartridgeLockOffset,                     0x3E8
.equ SystemWorkInitLockOffset,                          0x3f0
.equ SystemWorkArm7MemorySizeCheckOffset,               0x3fa
.equ FirmwareBootSharedAddress,                         0x027ff860
.equ BootSharedSettingsFlashOffset,                     0x08
.equ BootSharedP4DestinationOffset,                     0x0c
.equ BootSharedP4StagingOffset,                         0x10
.equ BootSharedP5Crc16Offset,                           0x14
.equ BootSharedP3P4Crc16Offset,                         0x16
.equ BootSharedEventSyncOffset,                         0x28
.equ BootSharedEventFlagsOffset,                        0x30
.equ FirmwareComponentStagingAddress,                   0x022c0000
.equ LidStateOpenedMask,                                (1 << 8)
.equ LidStateClosedMask,                                (1 << 9)
.equ PxiFifoChannelCount,                               32
.equ SystemWorkPxiArm9AvailableOffset,                  0x388
.equ SystemWorkPxiArm7AvailableOffset,                  0x38C
.equ ThreadContextCpsrOffset,                           0x0
.equ ThreadContextR0Offset,                             0x4
.equ ThreadContextSpOffset,                             0x38
.equ ThreadContextLrOffset,                             0x3C
.equ ThreadContextPcPlus4Offset,                        0x40
.equ ThreadContextSvcSpOffset,                          0x44
.equ ThreadContextArithmeticOffset,                     0x48
.equ ThreadContextSvcStackBytes,                        0x40
.equ REG_KEYCNT,                                        0x04000132
.equ BootSharedSettingsInvalidOffset,                   0x4
.equ BootSharedArm9StateOffset,                         0x20
.equ BootSharedArm7StateOffset,                         0x24
.equ Slot2BusBaseAddress,                               0x8000000
.equ FirmwareBootInfoScratchAddress,                    0x27FF800
.equ BootScratchRtcSourceOffset,                        0x18
.equ BootScratchBios7CrcSourceOffset,                   0x50
.equ RetailP1RamAddress,                                0x02320000
.equ RetailP2RamAddress,                                0x037fa800

@ 已确认的请求记录字段偏移：链指针、命令及四个参数。
@ Proven request-record field offsets: link, command and four arguments.
.equ RequestRecordNextOffset, 0x0
.equ RequestRecordCommandOffset, 0x4
.equ RequestRecordArgument0Offset, 0x8
.equ RequestRecordArgument1Offset, 0xC
.equ RequestRecordArgument2Offset, 0x10
.equ RequestRecordArgument3Offset, 0x14

.equ REG_SQRT_RESULT,                                   0x040002b4
.equ REG_WINOUT_SUB,                                    0x0400104a
.equ SpriteVramBase,                                    0x06400000
