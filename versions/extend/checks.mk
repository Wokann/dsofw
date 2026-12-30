ifeq ($(FW_REGION),INTL)
EXTEND_P12 := -tvout
EXTEND_P345 := -flashme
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
$(BUILD)/arm9/boot_info.o: private FW_CFLAGS += $(if $(filter-out ique_v1,$(BASE)),-DRestoreBacklight=ExtendRestoreBacklight) -DMatchesBiosLogo=ExtendMatchesBiosLogo -DIsValidRtcTime=ExtendIsValidRtcTime -DIsValidRtcDate=ExtendIsValidRtcDate
$(BUILD)/arm9/power.o: private FW_CFLAGS += -DRequestPowerOff=ExtendRequestPowerOff $(if $(filter ique_v1,$(BASE)),-DSetBacklight=ExtendSetBacklight)
EXTRA_ARM7 += src/arm7/abi7.o
endif
