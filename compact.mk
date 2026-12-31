# BIOS bootstrap and lossless archive / BIOS 引导程序和无损压缩包
ARM_PREFIX ?= arm-none-eabi-
STAGE_FLAGS := -ffreestanding -fno-strict-aliasing -fno-unwind-tables -nostdlib -Wl,-e,_start
STAGE_HEADERS := $(wildcard compact/*.h) include/compact_layout.h include/compact_warning.h
ifeq ($(EXTEND_FAILSAFE),1)
STAGE_FLAGS += -DEXTEND_FAILSAFE=1
RECOVERY7 := compact/recovery7.s
RECOVERY9 := compact/recovery9.s
else
# The original ARM7 linker script still checks space for the recovery tail.
# 不链接救砖代码时，原 ARM7 链接脚本中的尾段长度为零。
STAGE7_FLAGS := -Wl,--defsym,RecoveryTailBytes=0
endif

$(BUILD)/stage9.elf: compact/entry.s $(RECOVERY9) compact/cache9.s compact/literal9.s compact/glyph9.s compact/boot9.c compact/arm9.ld $(STAGE_HEADERS) compact.mk | $(BUILD)
	$(ARM_PREFIX)gcc $(STAGE_FLAGS) -Os -marm -fno-tree-pre -fno-schedule-insns2 -mcpu=arm946e-s -Tcompact/arm9.ld $(filter %.s %.c,$^) -lgcc -o $@

$(BUILD)/stage7.elf: compact/entry.s $(RECOVERY7) compact/boot7.c compact/arm7.ld $(STAGE_HEADERS) compact.mk | $(BUILD)
	$(ARM_PREFIX)gcc $(STAGE_FLAGS) $(STAGE7_FLAGS) -Os -fno-ipa-cp -mthumb -mcpu=arm7tdmi -Tcompact/arm7.ld $(filter %.s %.c,$^) -lgcc -o $@

$(BUILD)/stage%.bin: $(BUILD)/stage%.elf
	$(ARM_PREFIX)objcopy -O binary $< $@

# The intermediate image provides the BIOS streams, retail CRCs and a byte
# reference for the two signed streams. / 中间镜像提供引导流、CRC 和签名流对照。
# Only P1/P2 are stored as built. P3/P4 are the byte reference for restoreStream.
# P1/P2 直接写入镜像。P3/P4 保持原编码，供 restoreStream 逐字节比对。
$(BUILD)/reference.bin: $(COMPONENTS) $(BUILD)/stage9.bin $(BUILD)/stage7.bin layout_256.ld $(DSFWTOOL) compact.mk
	"$(DSFWTOOL)" -c $@ --layout layout_256.ld -h $(BUILD)/h.bin -s 512K \
		-p1 -comp -best -encrypt $(BUILD)/stage9.bin -p2 -comp -best -encrypt $(BUILD)/stage7.bin \
		-p3 -comp $(BUILD)/p3.bin -p4 -comp $(BUILD)/p4.bin -p5 -comp $(BUILD)/p5.bin

$(BUILD)/payload.bin: $(COMPONENTS) $(BUILD)/arm7.elf.xMAP $(BUILD)/arm9.elf.xMAP $(COMPACT_TOOL) compact.mk | $(SYMBOLS)
	"$(COMPACT_TOOL)" pack $(BUILD) $(SYMBOLS) $@ $(if $(or $(filter 1,$(EXTEND_TVOUT)),$(filter 11,$(EXTEND_HOTPLUG)$(EXTEND_PASSME))),--dense)

$(OUTPUT): $(BUILD)/reference.bin $(BUILD)/payload.bin $(COMPACT_TOOL)
	"$(COMPACT_TOOL)" assemble $(BUILD) $@
