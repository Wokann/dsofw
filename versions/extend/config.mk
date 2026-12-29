FW_REGION := KOR
FW_KOR_VERSION := 1
EXTEND_8_LANGUAGES ?= 0
EXTEND_HOTPLUG ?= 0
EXTEND_BACKLIGHT5 ?= 1
EXTEND_PASSME ?= 0
EXTEND_RSAPATCH ?= 0
EXTEND_OPTIONS := EXTEND_8_LANGUAGES EXTEND_HOTPLUG EXTEND_BACKLIGHT5 EXTEND_PASSME EXTEND_RSAPATCH
$(foreach option,$(EXTEND_OPTIONS),$(if $(filter-out 0 1,$($(option))),$(error $(option) must be 0 or 1)))
$(foreach option,$(EXTEND_OPTIONS),$(if $(filter 1,$(words $($(option)))),,$(error $(option) must be 0 or 1)))
EXTRA_DEFINES := -DEXTEND_VERSION $(foreach option,$(EXTEND_OPTIONS),$(if $(filter 1,$($(option))),-D$(option)))
IMAGE_SIZE := 512K
override LAYOUT := auto
EXTEND_AVAILABLE := EXTEND_BACKLIGHT5
$(foreach option,$(filter-out $(EXTEND_AVAILABLE),$(EXTEND_OPTIONS)),$(if $(filter 1,$($(option))),$(error $(option) is not available in this branch)))
