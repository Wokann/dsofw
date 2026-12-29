#ifndef BG_CONTROL_H
#define BG_CONTROL_H

unsigned char *TryGetSubBg3CharacterBase(void);
unsigned char *TryGetMainBg3CharacterBase(void);
unsigned char *TryGetSubBg2CharacterBase(void);
unsigned char *TryGetMainBg2CharacterBase(void);
unsigned char *GetSubBg1CharacterBase(void);
unsigned char *GetMainBg1CharacterBase(void);
unsigned char *GetSubBg0CharacterBase(void);
unsigned char *GetMainBg0CharacterBase(void);
unsigned char *ResolveSubBg3TilemapAddress(void);
unsigned char *ResolveMainBg3TilemapAddress(void);
unsigned char *ResolveSubBg2TilemapAddress(void);
unsigned char *ResolveMainBg2TilemapAddress(void);
unsigned char *GetSubBg1TilemapBase(void);
unsigned char *GetMainBg1TilemapBase(void);
unsigned char *GetSubBg0TilemapBase(void);
unsigned char *GetMainBg0TilemapBase(void);

#endif
