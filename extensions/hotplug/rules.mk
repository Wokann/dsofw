override BUILD := build/hotplug/$(FIRMWARE)
override LAYOUT := auto
EXTRA_DEFINES := -DEXTEND_HOTPLUG=1
LAYOUT_SCRIPT := extensions/hotplug/layout.py

EXTRA_ARM7 := src/arm7/card_transfer.o src/arm7/legacy_card.o
EXTRA_ARM9 := src/arm9/legacy_slot1.o src/arm9/ui/menu_cards.o src/arm9/ui/menu_slot1.o src/arm9/ui/menu_slot2.o
ifeq ($(FW_REGION),INTL)
COMPACT_BOOT := 1
ARM_PREFIX ?= arm-none-eabi-
endif

# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-hotplug-layout check-hotplug-image
custom_$(FIRMWARE).bin: | check-hotplug-layout
check-hotplug-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin)
	$(PYTHON) -B extensions/hotplug/check_layout.py $(BUILD)
all: check-hotplug-image
check-hotplug-image: custom_$(FIRMWARE).bin
	$(PYTHON) -B extensions/hotplug/check_layout.py $(BUILD) $<

# ABI of the signed UI and wireless programs. / 原版界面及无线模块的常驻接口。
ifneq ($(FW_REGION),INTL)
EXTRA_ARM9 += src/arm9/abi9.o
$(BUILD)/arm9/power.o: private FW_CFLAGS += -DRequestPowerOff=ExtendRequestPowerOff $(if $(filter ique_v1,$(FIRMWARE)),-DSetBacklight=ExtendSetBacklight)
$(BUILD)/arm9/ui/main.o: private FW_CFLAGS += -DSignalVBlank=ExtendSignalVBlank
$(BUILD)/arm9/ui/lid.o: private FW_CFLAGS += -DSetLidOpenedCallback=ExtendSetLidOpenedCallback -DSetAfterSleepCallback=ExtendSetAfterSleepCallback -DSetBeforeSleepCallback=ExtendSetBeforeSleepCallback
$(BUILD)/arm9/boot_info.o: private FW_CFLAGS += -DRestoreBacklight=ExtendRestoreBacklight -DMatchesBiosLogo=ExtendMatchesBiosLogo -DIsValidRtcTime=ExtendIsValidRtcTime -DIsValidRtcDate=ExtendIsValidRtcDate
EXTRA_ARM7 += src/arm7/abi7.o
$(BUILD)/arm7/boot_transfer.o: private FW_CFLAGS += -DArm7OrSharedEventFlags=ExtendArm7OrSharedEventFlags
endif
