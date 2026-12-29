# BIOS bootstrap and lossless archive / BIOS 引导程序和无损压缩包
ARM_PREFIX ?= arm-none-eabi-
STAGE_FLAGS := -Os -mthumb -ffreestanding -fno-strict-aliasing -fno-unwind-tables -nostdlib -Wl,-e,_start
STAGE_HEADERS := $(wildcard compact/*.h) include/compact_layout.h

$(BUILD)/stage9.elf: compact/entry.s compact/cache9.s compact/boot9.c compact/arm9.ld $(STAGE_HEADERS) compact.mk | $(BUILD)
	$(ARM_PREFIX)gcc $(STAGE_FLAGS) -mcpu=arm946e-s -Tcompact/arm9.ld $(filter %.s %.c,$^) -lgcc -o $@

$(BUILD)/stage7.elf: compact/entry.s compact/boot7.c compact/arm7.ld $(STAGE_HEADERS) compact.mk | $(BUILD)
	$(ARM_PREFIX)gcc $(STAGE_FLAGS) -mcpu=arm7tdmi -Tcompact/arm7.ld $(filter %.s %.c,$^) -lgcc -o $@

$(BUILD)/stage%.bin: $(BUILD)/stage%.elf
	$(ARM_PREFIX)objcopy -O binary $< $@

# The intermediate image provides the BIOS streams, retail CRCs and a byte
# reference for the two signed streams. / 中间镜像提供引导流、CRC 和签名流对照。
$(BUILD)/reference.bin: $(COMPONENTS) $(BUILD)/stage9.bin $(BUILD)/stage7.bin layout_256.ld $(DSFWTOOL) compact.mk
	"$(DSFWTOOL)" -c $@ --layout layout_256.ld -h $(BUILD)/h.bin -rsa $(RSA_INPUT) -s 512K \
		-p1 -comp -encrypt $(BUILD)/stage9.bin -p2 -comp -encrypt $(BUILD)/stage7.bin \
		-p3 -comp $(BUILD)/p3.bin -p4 -comp $(BUILD)/p4.bin -p5 -comp $(BUILD)/p5.bin

$(BUILD)/payload.bin: $(COMPONENTS) $(BUILD)/arm7.elf.xMAP $(BUILD)/arm9.elf.xMAP $(COMPACT_TOOL) compact.mk | $(SYMBOLS)
	"$(COMPACT_TOOL)" pack $(BUILD) $(SYMBOLS) $@

$(OUTPUT): $(BUILD)/reference.bin $(BUILD)/payload.bin $(COMPACT_TOOL)
	"$(COMPACT_TOOL)" assemble $(BUILD) $@
