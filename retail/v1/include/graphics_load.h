#ifndef GRAPHICS_LOAD_H
#define GRAPHICS_LOAD_H

#include "types.h"

void LoadMainBgPalette(const void *src, u32 offset, u32 size);
void LoadSubBgPalette(const void *src, u32 offset, u32 size);
void LoadMainObjPalette(const void *src, u32 offset, u32 size);
void LoadSubObjPalette(const void *src, u32 offset, u32 size);
void LoadMainOam(const void *src, u32 offset, u32 size);
void LoadSubOam(const void *src, u32 offset, u32 size);
void LoadMainObjTiles(const void *src, u32 offset, u32 size);
void LoadSubObjTiles(const void *src, u32 offset, u32 size);
void LoadMainBg0Tilemap(const void *src, u32 offset, u32 size);
void LoadSubBg0Tilemap(const void *src, u32 offset, u32 size);
void LoadMainBg1Tilemap(const void *src, u32 offset, u32 size);
void LoadSubBg1Tilemap(const void *src, u32 offset, u32 size);
void LoadMainBg2Tilemap(const void *src, u32 offset, u32 size);
void LoadSubBg2Tilemap(const void *src, u32 offset, u32 size);
void LoadMainBg3Tilemap(const void *src, u32 offset, u32 size);
void LoadSubBg3Tilemap(const void *src, u32 offset, u32 size);
void LoadMainBg0Tiles(const void *src, u32 offset, u32 size);
void LoadSubBg0Tiles(const void *src, u32 offset, u32 size);
void LoadMainBg1Tiles(const void *src, u32 offset, u32 size);
void LoadSubBg1Tiles(const void *src, u32 offset, u32 size);
void LoadMainBg2Tiles(const void *src, u32 offset, u32 size);
void LoadSubBg2Tiles(const void *src, u32 offset, u32 size);
void LoadMainBg3Tiles(const void *src, u32 offset, u32 size);
void LoadSubBg3Tiles(const void *src, u32 offset, u32 size);

#endif
