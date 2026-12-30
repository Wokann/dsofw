# --- Build targets / 构建目标 -------------------------------------------------

FIRMWARES := v1 v2 v3 v4 v5 v6 v7 ique_v1 ique_v2 kor_v1
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

include tools.mk

COMPARE_TARGETS := $(addprefix compare_,$(FIRMWARES))
.PHONY: extend all $(FIRMWARES) $(COMPARE_TARGETS) compare_all clean
ifneq ($(filter extend $(FIRMWARES) $(COMPARE_TARGETS) compare_all clean clean-tools,$(MAKECMDGOALS)),)
.NOTPARALLEL:
endif

extend:
	$(MAKE) FIRMWARE=extend all

$(FIRMWARES):
	$(MAKE) FIRMWARE=$@ all

# Compare retail layouts even when LAYOUT=auto is set. / 原版校验始终使用固定布局。
compare_all: $(COMPARE_TARGETS)
$(COMPARE_TARGETS): compare_%:
	$(MAKE) FIRMWARE=$* LAYOUT=fixed all

clean: clean-tools
	rm -rf build
	rm -f custom_extend.bin custom_extend.sym $(foreach fw,$(FIRMWARES),$(foreach ext,bin sym,official_$(fw).$(ext) custom_$(fw).$(ext)))

# Host-only commands need no firmware layout. / 主机工具和清理不依赖固件布局。
DISPATCH := extend tools clean-tools clean $(FIRMWARES) $(COMPARE_TARGETS) compare_all
ifneq ($(filter-out $(DISPATCH),$(or $(MAKECMDGOALS),all)),)

# --- Revision and layout / 版本与布局 -----------------------------------------

FIRMWARE ?= v$(or $(VERSION),1)
ifneq ($(words $(FIRMWARE)),1)
$(error Select one firmware)
endif
ifeq ($(filter $(FIRMWARES) extend,$(FIRMWARE)),)
$(error $(FIRMWARE) is not a supported firmware)
endif

VERSION_DIR := versions/$(FIRMWARE)
include $(VERSION_DIR)/config.mk
ifeq ($(FIRMWARE),extend)
ifeq ($(EXTEND_HOTPLUG),0)
EXTEND_STOCK := 1
# A disabled profile reproduces the original image, including its fixed layout.
# 关闭独立功能时，直接使用所选原版的固定布局。
all:
	$(MAKE) FIRMWARE=$(BASE) LAYOUT=fixed all
	cp official_$(BASE).bin custom_extend.bin
	cp official_$(BASE).sym custom_extend.sym
else
override BUILD := build/extend/$(BASE)
PROFILE_RULES := versions/$(BASE)/config.mk $(VERSION_DIR)/checks.mk
include $(VERSION_DIR)/checks.mk
endif
else
override BUILD := build/$(FIRMWARE)
endif

ifndef EXTEND_STOCK
REVISION := $(if $(filter extend,$(FIRMWARE)),$(BASE),$(FIRMWARE))
LCF7 := versions/$(REVISION)/arm7.lcf
LCF9 := versions/$(REVISION)/arm9.lcf
ifneq ($(words $(wildcard $(LCF7) $(LCF9))),2)
$(error $(FIRMWARE) requires $(LCF7) and $(LCF9))
endif

ifneq ($(filter IQUE KOR,$(FW_REGION)),)
RSA_INPUT := $(BUILD)/rsa.bin
endif

LAYOUT ?= fixed
ifeq ($(LAYOUT),fixed)
LAYOUT_FILE := $(VERSION_DIR)/layout.ld
OUTPUT := official_$(FIRMWARE).bin
else ifeq ($(LAYOUT),auto)
LAYOUT_FILE := layout_auto.ld
OUTPUT := custom_$(FIRMWARE).bin
P1_OFFSET := --offset $(if $(RSA_INPUT),0x280,0x200)
else
$(error LAYOUT must be fixed or auto)
endif

SYMBOLS := $(OUTPUT:.bin=.sym)
ifeq ($(FIRMWARE),extend)
# The root output name is stable, so repack it for each selected configuration.
.PHONY: extend-output-force
$(OUTPUT) $(SYMBOLS): extend-output-force
endif

# --- Source selection / 源文件选择 --------------------------------------------

# The layouts select objects. Wildcards identify their source language.
# 链接脚本选择对象，按源文件扩展名决定编译方式。
vpath %.c src

lcf_files = $(sort $(foreach sec,text rodata data bss,\
    $(patsubst %.o(.$(sec)),%.o,$(filter %.o(.$(sec)),$(file <$(1))))))
INPUT7 := $(sort $(call lcf_files,$(LCF7)) $(EXTRA_ARM7))
INPUT9 := $(sort $(call lcf_files,$(LCF9)) $(EXTRA_ARM9))
INPUTS := $(INPUT7) $(INPUT9)
ARM7_INPUTS := $(notdir $(INPUT7))
ARM9_INPUTS := $(notdir $(INPUT9))
COMPONENTS := $(addprefix $(BUILD)/,h.bin p1.bin p2.bin p3.bin p4.bin p5.bin) $(RSA_INPUT)
ifneq ($(words $(INPUTS)),$(words $(sort $(notdir $(INPUTS)))))
$(error Duplicate object basename in $(FIRMWARE))
endif

VENEERS := $(patsubst src/arm7/veneers/%,$(BUILD)/arm7/%,$(filter src/arm7/veneers/%,$(INPUTS)))
SRC := $(filter-out src/arm7/veneers/%,$(filter src/%,$(INPUTS)))
DATA := $(filter data/% strings/%,$(INPUTS))
vpath %.c $(sort $(dir $(DATA)))
SOURCES := $(wildcard src/*.c src/arm[79]/*.c src/arm[79]/*/*.c $(DATA:.o=.c))
C_SRC := $(filter $(SRC:.o=.c) $(DATA:.o=.c),$(SOURCES))

obj = $(addprefix $(BUILD)/,$(patsubst src/%,%,$(filter src/%,$(1:.c=.o))) \
    $(notdir $(filter data/% strings/%,$(1:.c=.o))))
C_OBJECTS := $(call obj,$(C_SRC))

ASM_SRC := $(filter $(SRC:.o=.s),$(wildcard src/arm[79]/*.s src/arm[79]/*/*.s))
ASM_OBJECTS := $(patsubst src/%.s,$(BUILD)/%.o,$(ASM_SRC))
THUMB_PADDING := $(patsubst src/%,$(BUILD)/%,$(filter %_align.o,$(SRC)))
SDK_OBJECTS := $(foreach f,$(filter lib/NitroSDK/%,$(INPUTS)),\
    $(BUILD)/$(if $(filter arm7_%,$(notdir $(f))),arm7,arm9)/$(notdir $(f)))
OBJECTS := $(C_OBJECTS) $(ASM_OBJECTS) $(SDK_OBJECTS) $(THUMB_PADDING) $(VENEERS)
MISSING := $(filter-out $(notdir $(OBJECTS)),$(notdir $(INPUTS)))
ifneq ($(strip $(MISSING)),)
$(error No source for $(MISSING))
endif

ARM7_OBJS := $(filter $(addprefix %/,$(ARM7_INPUTS)),$(OBJECTS))
ARM9_OBJS := $(filter $(addprefix %/,$(ARM9_INPUTS)),$(OBJECTS))

# --- Toolchain / 工具链 -------------------------------------------------------

INCLUDE_DIRS := include src sounds strings $(BUILD)
VERSION_MACRO := FW_$(FW_REGION)_VERSION
FW_TARGET := $(EXTRA_DEFINES) -DFW_REGION=$(FW_REGION) -D$(VERSION_MACRO)=$($(VERSION_MACRO)) -include include/config.h
FW_CFLAGS := $(FW_TARGET) $(foreach dir,$(INCLUDE_DIRS),-i $(dir))
FW_ASFLAGS := $(FW_TARGET)

MW_DIR := $(if $(filter v1 v2,$(REVISION)),$(MW56_DIR),$(MW72_DIR))
MWCC := $(MW_DIR)/mwccarm.exe
MWASM := $(MW_DIR)/mwasmarm-incbin.exe
MWLD := $(MW_DIR)/mwldarm.exe
MWCC_FLAGS = -lang c99 -nostdinc -Cpp_exceptions off -O4,p -interworking -inline on,noauto $(FW_CFLAGS)
MWLD_FLAGS := -nostdlib -interworking -nodead -map

OBJ_DIRS := $(sort $(patsubst %/,%,$(dir $(OBJECTS))))
$(sort $(BUILD) $(OBJ_DIRS)):
	mkdir -p $@

$(OBJECTS): $(MW_FILES) include/config.h Makefile $(VERSION_DIR)/config.mk $(PROFILE_RULES) | $(OBJ_DIRS)

# --- CPU and file options / CPU 与文件编译选项 --------------------------------

arm7 = $(filter $(addprefix $(BUILD)/arm7/,$(addsuffix .o,$(1))),$(C_OBJECTS))
arm9 = $(filter $(addprefix $(BUILD)/arm9/,$(addsuffix .o,$(1))),$(C_OBJECTS))
$(C_OBJECTS): CPU := arm946e
$(filter $(BUILD)/arm9/ui/%,$(C_OBJECTS)): private FW_CFLAGS += -opt space
$(call arm9,month_view download/download_verify): private FW_CFLAGS += -opt level=1,space
$(call arm9,bn_bits): private FW_CFLAGS += -opt level=3
$(call arm7,wireless/wl_channel boot_radio_power sound/sound_note): private FW_CFLAGS += -opt level=1,space
$(ASM_OBJECTS): CPU := arm5te
$(ASM_OBJECTS): include/firmware.inc

ARM7_C := $(filter $(ARM7_OBJS),$(C_OBJECTS))
$(ARM7_C): CPU := arm7tdmi
$(ARM7_C): private FW_CFLAGS += -DARM7 -opt space

# Later builds still use b56 for these files. / 后续版本中的这些文件仍用 b56。
ifeq ($(filter v1 v2,$(REVISION)),)
MW56_OBJECTS := $(call arm9,ui/boot_animation ui/chat_history ui/chat_overlay font_render layout \
    month_view sound/sound_alarm_slots ui/sprite_layout ui/text_render) $(call arm7,sound/sequence_player sound/sound_%)
$(MW56_OBJECTS): private MWCC := $(MW56_DIR)/mwccarm.exe

$(BUILD)/arm9/frame_reset_head.o $(BUILD)/arm7/radio/radio_calibration.o: private FW_CFLAGS += -opt level=1
$(call arm7,wireless/wl_address_check wireless/wl_channel_check): private FW_CFLAGS += -opt level=1,space
$(call arm7,radio/radio_queue radio/radio_deadline radio/radio_frames): private FW_CFLAGS += -opt speed
endif

# Only the startup table walker uses an ARMv5 Thumb BLX in the original ARM7 image.
# 原 ARM7 镜像仅在遍历初始化表时使用 ARMv5 的 Thumb BLX。
$(BUILD)/arm7/init_array.o: CPU := arm946e
$(filter $(BUILD)/arm7/%,$(ASM_OBJECTS)): CPU := arm4t

# Read MWCC's DOS paths relative to the project directory.
# 统一 MWCC 的路径分隔符，按各版本的对象文件载入依赖。
MW_PROJECT := $(shell pwd -W 2>/dev/null || pwd)
mw_paths = $(subst $(MW_PROJECT)/,,$(subst \,/,$(file <$(1:.o=.d))))
mw_headers = $(filter %.h %.inc,$(call mw_paths,$(1)))

compile = "$(MWCC)" $(MWCC_FLAGS) -proc $(CPU) -thumb
dependencies = $(compile) -M "$<" > "$(@:.o=.d)"

# A removed header invalidates the old dependency list. / 头文件移动后重新生成依赖。
$(foreach obj,$(C_OBJECTS),$(eval $(obj): $(call mw_headers,$(obj))))
$(filter-out $(BUILD)/%,$(sort $(foreach obj,$(C_OBJECTS),$(call mw_headers,$(obj))))):

# --- C preprocessing and compilation / C 预处理与编译 -------------------------

CHARMAPS := charmap_utf8.txt charmap_utf16.txt

# Text resources and UI code using encoded literals. / 文本资源与使用编码字面量的界面代码。
TEXT_SRC := $(filter strings/% data/fonts/font_map_% data/ui/health_text.c data/ui/text_layouts.c \
    src/arm9/ui/% src/arm9/month_view.c,$(C_SRC))
CHARMAP_OBJECTS := $(call obj,$(TEXT_SRC))

$(filter-out $(CHARMAP_OBJECTS),$(C_OBJECTS)): $(BUILD)/%.o: %.c
	$(compile) -c "$<" -o "$@"
	$(dependencies)

# Encode marked literals after preprocessing. / 预处理后再转换文本编码。
$(CHARMAP_OBJECTS): $(BUILD)/%.o: %.c $(TEXT_TOOL) $(CHARMAPS)
	$(compile) -E -ppopt line "$<" -o "$(@:.o=.i)"
	"$(TEXT_TOOL)" "$(@:.o=.i)" "$(@:.o=.c)" $(CHARMAPS)
	$(compile) -c "$(@:.o=.c)" -o "$@"
	$(dependencies)

# --- Assembly / 汇编 ----------------------------------------------------------

$(ASM_OBJECTS): $(BUILD)/%.o: src/%.s
	"$(MWASM)" -gnu -proc $(CPU) $(FW_ASFLAGS) -c "$<" -o "$@"

$(BUILD)/arm7/arm7_memory.o: SDK_FLAGS := -proc arm4t -DARM7=1
$(BUILD)/arm9/memory.o: SDK_FLAGS := -proc arm5te -DARM9=1
$(BUILD)/arm9/fx_mtx22.o: SDK_FLAGS := -proc arm5te
$(BUILD)/arm7/arm7_memory.o $(BUILD)/arm9/memory.o: lib/NitroSDK/mi/memory.s
$(BUILD)/arm9/fx_mtx22.o: lib/NitroSDK/fx/fx_mtx22.s
$(SDK_OBJECTS):
	"$(MWASM)" -gnu $(FW_ASFLAGS) $(SDK_FLAGS) -c "$(filter %.s,$^)" -o "$@"

$(BUILD)/arm7/arm7_cpu.o $(BUILD)/arm9/irq_mask.o: src/common/irq_mask.inc

# Select only the veneers referenced by the current layout.
# 仅生成当前版本链接脚本中列出的跳板。
veneer_objects = $(patsubst VENEER_%,$(BUILD)/arm7/%.o,$(filter VENEER_%,$(file <$(1))))
$(foreach f,$(wildcard src/arm7/veneers/*.s),$(eval $(call veneer_objects,$(f)): $(f)))
$(VENEERS): src/arm7/veneers/calls.inc
	"$(MWASM)" -gnu -proc arm4t $(FW_ASFLAGS) -DVENEER_$(basename $(@F))=1 -c "$(filter %.s,$^)" -o "$@"

$(THUMB_PADDING): src/common/thumb_align.c
	"$(MWCC)" $(MWCC_FLAGS) -proc arm7tdmi -thumb -DALIGN_NAME=$(@F:.o=) -c "$(filter %.c,$^)" -o "$@"

# Graphics and sound conversion / 图形与音频转换
include assets.mk

# --- ARM7 and ARM9 linking / 双 CPU 链接 --------------------------------------

# MWLD uses basenames. Strip directories only from the linker input.
# MWLD 按文件名索引，源码中的目录仅在传入链接器时去掉。
strip_dirs = $(if $(1),$(subst $(firstword $(1)),,$(call strip_dirs,$(wordlist 2,$(words $(1)),$(1)),$(2))),$(2))
$(BUILD)/arm7.lcf: $(LCF7) Makefile
$(BUILD)/arm9.lcf: $(LCF9) Makefile
ifeq ($(FIRMWARE),extend)
$(BUILD)/arm7.lcf $(BUILD)/arm9.lcf: versions/extend/layout.py $(VERSION_DIR)/config.mk | $(BUILD)
	$(PYTHON) -B versions/extend/layout.py versions/$(REVISION)/$(@F) $@ $(FW_REGION)
else
$(BUILD)/arm7.lcf $(BUILD)/arm9.lcf: | $(BUILD)
	$(file >$@,$(call strip_dirs,$(sort $(dir $(call lcf_files,$<))),$(file <$<)))
endif

# MWLD appends each output section with >>. Start every link with empty components.
# MWLD 用 >> 逐段追加，重新链接前需清空各组件。
ARM7_OUTPUTS := $(BUILD)/p2.bin $(BUILD)/p4.bin
ARM9_OUTPUTS := $(filter-out $(ARM7_OUTPUTS),$(COMPONENTS))

$(ARM7_OUTPUTS) $(BUILD)/arm7.elf $(BUILD)/arm7.elf.xMAP &: $(ARM7_OBJS) $(BUILD)/arm7.lcf Makefile
	@for f in $(ARM7_OUTPUTS); do : > "$$f" || exit 1; done
	$(file >$(BUILD)/arm7.rsp,$(ARM7_OBJS))
	"$(MWLD)" $(MWLD_FLAGS) -m Arm7ResetBootstrap -proc arm7tdmi -o $(BUILD)/arm7.elf $(BUILD)/arm7.lcf @$(BUILD)/arm7.rsp

$(ARM9_OUTPUTS) $(BUILD)/arm9.elf $(BUILD)/arm9.elf.xMAP &: $(ARM9_OBJS) $(BUILD)/arm9.lcf Makefile
	@for f in $(ARM9_OUTPUTS); do : > "$$f" || exit 1; done
	$(file >$(BUILD)/arm9.rsp,$(ARM9_OBJS))
	"$(MWLD)" $(MWLD_FLAGS) -m Arm9ResetBootstrap -proc arm946e -o $(BUILD)/arm9.elf $(BUILD)/arm9.lcf @$(BUILD)/arm9.rsp

$(SYMBOLS): $(BUILD)/arm7.elf.xMAP $(BUILD)/arm9.elf.xMAP $(MAP2SYM) Makefile
	"$(MAP2SYM)" $(filter %.xMAP,$^) > "$@"

# --- Firmware packing / 固件打包 ----------------------------------------------

$(OUTPUT): $(COMPONENTS) $(LAYOUT_FILE) $(DSFWTOOL) Makefile $(VERSION_DIR)/config.mk | $(SYMBOLS)
ifeq ($(COMPACT_BOOT),1)
	$(PYTHON) -B versions/extend/compact/pack.py $(BUILD) "$(DSFWTOOL)" "$(ARM_PREFIX)" $@
else
	"$(DSFWTOOL)" -c $@ --layout $(LAYOUT_FILE) -h $(BUILD)/h.bin $(if $(RSA_INPUT),-rsa $(RSA_INPUT)) -s $(IMAGE_SIZE) \
		-p1 -comp -encrypt $(P1_OFFSET) $(BUILD)/p1.bin -p2 -comp -encrypt $(BUILD)/p2.bin \
		-p3 -comp $(BUILD)/p3.bin -p4 -comp $(BUILD)/p4.bin -p5 -comp $(BUILD)/p5.bin
endif

# --- Image checks / 镜像校验 --------------------------------------------------

ifeq ($(LAYOUT),fixed)
# CRC differences are advisory. / CRC 不一致仅作提示。
OFFICIAL_PRIVATE_FILL_START := 0x28
OFFICIAL_PRIVATE_FILL_END := 0x170
CRC32_FILE := official_$(FIRMWARE).crc32
CRC32_EXPECTED = $(strip $(file <$(CRC32_FILE)))

all: $(CRC_TOOL) $(CRC32_FILE)
endif

all: $(OUTPUT) $(SYMBOLS)
	@test -s "$(SYMBOLS)" && test "$$(wc -c < "$(OUTPUT)")" -eq $(if $(filter 512K,$(IMAGE_SIZE)),524288,262144)
ifeq ($(LAYOUT),fixed)
	@test -n "$(CRC32_EXPECTED)"
	"$(CRC_TOOL)" crc32-official --warn-mismatch --image "$(OUTPUT)" --range-end "$(CRC32_END)" \
		--private-fill-start "$(OFFICIAL_PRIVATE_FILL_START)" --private-fill-end "$(OFFICIAL_PRIVATE_FILL_END)" \
		--expected "$(CRC32_EXPECTED)"
endif

endif

endif
