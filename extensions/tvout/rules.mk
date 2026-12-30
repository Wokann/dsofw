override BUILD := build/tvout/$(FIRMWARE)
override LAYOUT := auto
EXTRA_DEFINES := -DEXTEND_TVOUT=1
LAYOUT_SCRIPT := extensions/tvout/layout.py

ifeq ($(FW_REGION),INTL)
EXTEND_P12 := -tvout
EXTEND_P345 := -flashme
endif

# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-tvout-layout check-tvout-image
custom_$(FIRMWARE).bin: | check-tvout-layout
check-tvout-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin)
	$(PYTHON) -B extensions/tvout/check_layout.py $(BUILD)
all: check-tvout-image
check-tvout-image: custom_$(FIRMWARE).bin
	$(PYTHON) -B extensions/tvout/check_layout.py $(BUILD) $<

# ABI of the signed UI and wireless programs. / 原版界面及无线模块的常驻接口。
ifneq ($(FW_REGION),INTL)
EXTRA_ARM9 += src/arm9/abi9.o
EXTRA_ARM7 += src/arm7/abi7.o
endif
