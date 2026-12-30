FW_REGION := KOR
FW_KOR_VERSION := 1
IMAGE_SIZE := 512K
LCF7 := versions/kor_v1/arm7.lcf
ifneq ($(LAYOUT),compact)
override LAYOUT := auto
endif

# Optional features / 可选功能，命令行可逐项覆盖
EXTEND_HOTPLUG := 1
EXTEND_PASSME := 1
EXTEND_BACKLIGHT5 := 1
EXTEND_RSAPATCH := 1
EXTEND_FAILSAFE := 1
EXTEND_TVOUT := 1
