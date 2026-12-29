# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-extend-layout check-extend-image
custom_extend.bin: | check-extend-layout
check-extend-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin)
	$(PYTHON) -B versions/extend/check_layout.py $(BUILD) $(EXTEND_HOTPLUG) $(EXTEND_PASSME)
all: check-extend-image
check-extend-image: custom_extend.bin
	$(PYTHON) -B versions/extend/check_layout.py $(BUILD) $(EXTEND_HOTPLUG) $(EXTEND_PASSME) $<
