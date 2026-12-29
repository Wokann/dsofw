#ifndef FIRMWARE_HEADER_H
#define FIRMWARE_HEADER_H

struct FirmwarePrefix {
    unsigned short menuRom, wirelessRom, menuWirelessCrc, bootCrc;
    char id[4];
    unsigned short arm9Rom, arm9Ram, arm7Rom, arm7Ram;
    unsigned short shifts, resourcesRom;
    unsigned char minute, hour, day, month, year, console;
    unsigned short reserved, settings, unknown1, unknown2, resourcesCrc;
};

#endif
