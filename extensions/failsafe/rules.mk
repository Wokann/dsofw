# Build the original image first. / 使用固定布局的原版作为二级固件。
ARM_PREFIX ?= arm-none-eabi-

.PHONY: force-custom
all: custom_$(FIRMWARE).bin custom_$(FIRMWARE).sym

custom_$(FIRMWARE).bin: official_$(FIRMWARE).bin official_$(FIRMWARE).crc32 force-custom
	$(PYTHON) -B extensions/failsafe/build.py $(FIRMWARE) "$(ARM_PREFIX)" "$(DSFWTOOL)" $(CRC32_END) $@

custom_$(FIRMWARE).sym: official_$(FIRMWARE).sym force-custom
	cp $< $@
