# 链接后检查双核内存边界，打包后再检查压缩流和设置区。
.PHONY: check-eight-layout check-eight-image
$(OUTPUT): | check-eight-layout
check-eight-layout: $(BUILD)/arm9.elf.xMAP $(BUILD)/arm7.elf.xMAP $(COMPONENTS)
	$(PYTHON) -B $(VERSION_DIR)/check_layout.py $(BUILD)
all: check-eight-image
check-eight-image: $(OUTPUT)
	$(PYTHON) -B $(VERSION_DIR)/check_layout.py $(BUILD) $<
