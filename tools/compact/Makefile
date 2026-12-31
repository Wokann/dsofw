CXX ?= g++
ifeq ($(OS),Windows_NT)
EXE := .exe
LDFLAGS += -static -s
endif
TARGET := compact$(EXE)
.PHONY: all clean
all: $(TARGET)
$(TARGET): pack.cpp parse.cpp $(wildcard ../../compact/*.h) ../../include/compact_layout.h ../../include/compact_warning.h Makefile
	$(CXX) -std=c++17 -O3 -Wall -fno-strict-aliasing -I../../compact pack.cpp parse.cpp $(LDFLAGS) -o $@
clean:
	$(RM) $(TARGET)
