#ifndef UTF16_H
#define UTF16_H

#include "types.h"

u16 *Utf16StrChr(const u16 *text, u16 ch);
int Utf16StrNCmp(const u16 *left, const u16 *right, unsigned count);
u16 *Utf16StrCat(u16 *dst, const u16 *src);
u16 *Utf16StrNCpy(u16 *dst, const u16 *src, unsigned count);
u16 *Utf16StrCpy(u16 *dst, const u16 *src);
unsigned Utf16StrLen(const u16 *text);

extern const u16 DecimalDigits[10];

u16 *WriteDecimal(u16 *dst, int value);
u16 *WriteTwoDigits(u16 *dst, int value);

#endif
