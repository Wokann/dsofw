EXTRA_ARM9 := src/arm9/ui/menu_cards.o src/arm9/ui/menu_slot2.o src/arm9/slot2_nds.o
ifeq ($(FW_REGION),INTL)
COMPACT_BOOT := 1
ARM_PREFIX ?= arm-none-eabi-
endif

# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-extend-layout check-extend-image
custom_extend.bin: | check-extend-layout
check-extend-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin)
	$(PYTHON) -B versions/extend/check_layout.py $(BUILD)
all: check-extend-image
check-extend-image: custom_extend.bin
	$(PYTHON) -B versions/extend/check_layout.py $(BUILD) $<

# ABI of the signed UI and wireless programs. / 原版界面及无线模块的常驻接口。
ifneq ($(FW_REGION),INTL)
EXTRA_ARM9 += src/arm9/abi9.o
$(BUILD)/arm9/ui/main.o: private FW_CFLAGS += -DSignalVBlank=ExtendSignalVBlank
EXTRA_ARM7 += src/arm7/abi7.o
endif
