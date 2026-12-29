HOSTCC ?= gcc
HOSTCFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wpedantic
ifeq ($(OS),Windows_NT)
EXE := .exe
HOSTLDFLAGS += -static -s
endif

TARGET := bin2c$(EXE)

.PHONY: all clean
all: $(TARGET)

$(TARGET): bin2c.c $(wildcard *.h) Makefile
	$(HOSTCC) $(HOSTCFLAGS) $< $(HOSTLDFLAGS) -o "$@"

clean:
	$(RM) "$(TARGET)"
