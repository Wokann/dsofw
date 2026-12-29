#ifndef LAYOUT_H
#define LAYOUT_H

#define OFFSET(type, member) ((unsigned long)&((struct type *)0)->member)
#define AXIS(pos, origin, align) { (pos), (origin), (align) }

struct CellAxis {
    signed short position : 12;
    unsigned short origin : 2;
    unsigned short align : 2;
};

struct CellEntry {
    struct CellAxis x, y;
    unsigned long cell;
};

struct CellLayout {
    char magic[4];
    unsigned short reserved, count;
    struct CellEntry entries[1];
};

struct ButtonBounds {
    struct CellAxis x, y;
    unsigned char width, height;
};

int ResolveCellX(struct CellAxis axis, int width);
int ResolveCellY(struct CellAxis axis, int height);
int HitTestButtons(const void *layout, int x, int y);
struct ButtonBounds *GetButtonBounds(void *layout, int index);

#endif
