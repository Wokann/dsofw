# Discover missing generated includes with the active revision's preprocessor flags.
# 按当前版本的宏展开资源引用，首次构建时允许生成文件尚不存在。
HOSTCC ?= gcc
ifneq ($(filter-out sounds,$(or $(MAKECMDGOALS),all)),)
ASSET_SRC := $(filter data/graphics/% data/fonts/font_% data/sounds/%,$(C_SRC))
ASSET_DEPS := $(BUILD)/assets.d
$(ASSET_DEPS): $(ASSET_SRC) $(LCF9) $(VERSION_DIR)/config.mk include/config.h assets.mk Makefile | $(BUILD)
	$(HOSTCC) -MM -MG $(FW_TARGET) -Iinclude -Isrc -Istrings -Isounds $(ASSET_SRC) > "$@.tmp"
	sed -E 's@^([^ ]+\.o):@$(BUILD)/\1:@; s@([[:space:]])([^ /]+\.(4bpp|1bpp|pal|tilemap|swar)\.inc)@\1$(BUILD)/\2@g' "$@.tmp" > "$@"
	$(RM) "$@.tmp"

include $(ASSET_DEPS)
ASSETS := $(sort $(filter $(BUILD)/%.inc,$(file <$(ASSET_DEPS))))
endif

$(BUILD)/%.inc: $(BUILD)/% $(BIN2C) | $(BUILD)
	"$(BIN2C)" "$<" "$@"

GRAPHICS_DIRS := $(wildcard graphics/*/)
vpath %.bmp $(GRAPHICS_DIRS)
vpath %.tilemap $(GRAPHICS_DIRS)
vpath %.pal $(GRAPHICS_DIRS)

# Default geometry; owners specify exceptions. / 特殊尺寸由资源所在目录定义。
$(BUILD)/%.tilemap.inc: COLUMNS := 1
$(BUILD)/%.tilemap.inc: MAP_BYTES := 2048
$(BUILD)/%.pal.inc: COLUMNS := 0
include $(wildcard graphics/*/rules.mk)

.PRECIOUS: $(BUILD)/%.4bpp $(BUILD)/%.1bpp
$(BUILD)/%.4bpp: %.bmp $(BMP2NDS) assets.mk | $(BUILD)
	"$(BMP2NDS)" tiles "$<" "$@"

$(BUILD)/%.1bpp: %.bmp $(BMP2NDS) assets.mk graphics/fonts/rules.mk | $(BUILD)
	"$(BMP2NDS)" font "$<" "$@" $(GLYPHS)

$(BUILD)/%.tilemap.inc: %.tilemap $(BIN2C) assets.mk | $(BUILD)
	"$(BIN2C)" "$<" "$@" $(COLUMNS) $(MAP_BYTES)

$(BUILD)/%.pal.inc: %.pal $(BIN2C) assets.mk | $(BUILD)
	"$(BIN2C)" "$<" "$@" $(COLUMNS) 512

.PHONY: graphics
graphics: $(filter-out %.swar.inc,$(ASSETS))

# Instrument wave IDs are positional. / 音色按序号引用采样。
WAVES := $(addprefix sounds/waves/,$(file <sounds/waves.order))
$(BUILD)/waves.swar: $(WAVES) sounds/waves.order $(WAV2SWAR) assets.mk | $(BUILD)
	"$(WAV2SWAR)" "$@" $(WAVES)

.PRECIOUS: $(BUILD)/waves.swar
.PHONY: sounds
sounds: $(BUILD)/waves.swar.inc
