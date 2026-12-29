HOSTCC ?= gcc
HOSTCFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wpedantic
ifeq ($(OS),Windows_NT)
EXE := .exe
HOSTLDFLAGS += -static -s
endif

TARGET := wav2swar$(EXE)

.PHONY: all clean
all: $(TARGET)

$(TARGET): wav2swar.c $(wildcard *.h) Makefile
	$(HOSTCC) $(HOSTCFLAGS) $< $(HOSTLDFLAGS) -o "$@"

clean:
	$(RM) "$(TARGET)"
