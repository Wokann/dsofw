#ifndef BG_REGISTERS_H
#define BG_REGISTERS_H

#define MAIN_DISPLAY (*(volatile unsigned long *)0x04000000)
#define SUB_DISPLAY  (*(volatile unsigned long *)0x04001000)
#define MAIN_BG(n)   (*(volatile unsigned short *)(0x04000008 + 2 * (n)))
#define SUB_BG(n)    (*(volatile unsigned short *)(0x04001008 + 2 * (n)))

#define MAIN_VRAM 0x06000000
#define SUB_VRAM  0x06200000
#define BG_MODE 7
#define BITMAP 0x80
#define TILE_BLOCK(control) (((control) & 0x003c) >> 2)
#define MAP_BLOCK(control)  (((control) & 0x1f00) >> 8)
#define MAIN_TILE_OFFSET (((MAIN_DISPLAY & 0x07000000) >> 24) * 0x10000)
#define MAIN_MAP_OFFSET  (((MAIN_DISPLAY & 0x38000000) >> 27) * 0x10000)

#endif
