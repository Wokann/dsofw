# Metrowerks ARM toolchains / Metrowerks ARM 工具链
PYTHON ?= python3

MW56_DIR := tools/mwccarm/1.2/b56
MW72_DIR := tools/mwccarm/1.2/base
MW_TOOLS := mwccarm.exe mwasmarm.exe mwasmarm-incbin.exe mwldarm.exe ELFIO.dll MSL_All-DLL80_x86.dll lmgr8c.dll
MW_FILES := $(foreach dir,$(MW56_DIR) $(MW72_DIR),$(addprefix $(dir)/,$(MW_TOOLS)))

$(MW_FILES) &:
	$(PYTHON) -B "tools/get_mwccarm.py"

# Host tools / 主机工具
ifeq ($(OS),Windows_NT)
TOOL_EXEEXT := .exe
endif

tool = tools/$(1)/$(1)$(TOOL_EXEEXT)
COMPACT_TOOL := $(call tool,compact)
DSFWTOOL := $(call tool,dsfwtool)
CRC_TOOL := $(call tool,flashmecrc)
BMP2NDS := $(call tool,bmp2nds)
WAV2SWAR := $(call tool,wav2swar)
BIN2C := $(call tool,bin2c)
MAP2SYM := $(call tool,map2sym)
TEXT_TOOL := $(call tool,textenc)
HOST_TOOLS := $(notdir $(patsubst %/Makefile,%,$(filter-out tools/compact/Makefile,$(wildcard tools/*/Makefile))))

.PHONY: tools clean-tools
tools: $(MW_FILES) $(foreach tool_name,$(HOST_TOOLS),$(call tool,$(tool_name)))
clean-tools: clean-compact $(addprefix clean-,$(HOST_TOOLS))
.PHONY: clean-compact
clean-compact:
	$(MAKE) -C tools/compact clean

$(COMPACT_TOOL): $(wildcard tools/compact/*.cpp compact/*.h) include/compact_layout.h include/compact_warning.h tools/compact/Makefile
	$(MAKE) -C tools/compact

define host_tool
$(call tool,$(1)): $(wildcard tools/$(1)/*.[ch]) tools/$(1)/Makefile
	$$(MAKE) -C tools/$(1)
.PHONY: clean-$(1)
clean-$(1):
	$$(MAKE) -C tools/$(1) clean
endef
$(foreach name,$(HOST_TOOLS),$(eval $(call host_tool,$(name))))
