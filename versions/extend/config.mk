# Build the selected retail revision unchanged before adding the bootstrap.
# 原版仍按固定布局独立构建，救砖开关只影响 custom_extend。
BASE ?= kor_v1
EXTEND_FAILSAFE ?= 1
ARM_PREFIX ?= arm-none-eabi-

ifneq ($(words $(BASE)),1)
$(error Select one BASE firmware)
endif
ifeq ($(filter $(FIRMWARES),$(BASE)),)
$(error BASE must be one of $(FIRMWARES))
endif
ifneq ($(words $(EXTEND_FAILSAFE)),1)
$(error EXTEND_FAILSAFE must be 0 or 1)
endif
ifeq ($(filter 0 1,$(EXTEND_FAILSAFE)),)
$(error EXTEND_FAILSAFE must be 0 or 1)
endif

include versions/$(BASE)/config.mk

all:
	$(MAKE) FIRMWARE=$(BASE) LAYOUT=fixed all
ifeq ($(EXTEND_FAILSAFE),1)
	$(PYTHON) -B versions/extend/build.py $(BASE) "$(ARM_PREFIX)" "$(DSFWTOOL)" $(CRC32_END)
else
	cp official_$(BASE).bin custom_extend.bin
endif
	cp official_$(BASE).sym custom_extend.sym
