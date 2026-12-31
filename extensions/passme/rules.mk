override BUILD := build/passme/$(FIRMWARE)
override LAYOUT := auto
EXTRA_DEFINES := -DEXTEND_PASSME=1
LAYOUT_SCRIPT := extensions/passme/layout.py

EXTRA_ARM7 := src/arm7/legacy_card.o
EXTRA_ARM9 := src/arm9/legacy_slot1.o src/arm9/ui/menu_cards.o src/arm9/ui/menu_slot2.o src/arm9/slot2_nds.o
ifeq ($(FW_REGION),INTL)
COMPACT_BOOT := 1
ARM_PREFIX ?= arm-none-eabi-
endif

# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-passme-layout check-passme-image
custom_$(FIRMWARE).bin: | check-passme-layout
check-passme-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin)
	$(PYTHON) -B extensions/passme/check_layout.py $(BUILD)
all: check-passme-image
check-passme-image: custom_$(FIRMWARE).bin
	$(PYTHON) -B extensions/passme/check_layout.py $(BUILD) $<

# ABI of the signed UI and wireless programs. / 原版界面及无线模块的常驻接口。
ifneq ($(FW_REGION),INTL)
EXTRA_ARM9 += src/arm9/abi9.o
$(BUILD)/arm9/ui/main.o: private FW_CFLAGS += -DSignalVBlank=ExtendSignalVBlank
EXTRA_ARM7 += src/arm7/abi7.o
endif
