#ifndef COMPACT_WARNING_H
#define COMPACT_WARNING_H

/* The first 327 iQue glyphs already refer to the native plane. Put the
 * remaining warning glyphs immediately after them. Disjoint swaps are
 * their own inverse. The character map and metrics never move.
 * 前 327 字复用韩版点阵。紧接着放入健康提示其余字形，成对交换两次即可
 * 还原，不调整字符映射和字宽。下标与原始字库的对应关系由构建检查。 */
enum {
    WARNING_FIRST = 327, WARNING_END = 352, WARNING_NATIVE = 2930,
    WARNING_READY = WARNING_NATIVE + WARNING_END
};
static void SwapWarningGlyphs(unsigned short *plane)
{
    static const unsigned short later[WARNING_END - WARNING_FIRST] = {
        352, 379, 641, 672, 677, 913, 916, 920, 1284, 1510, 1541, 1590, 1608,
        1730, 1983, 2443, 2839, 3116, 3201, 3530, 3661, 4509, 4811, 6316, 7207
    };
    int i, j;
    unsigned short *src = plane + WARNING_FIRST * 9;
    for (i = 0; i < WARNING_END - WARNING_FIRST; i++) {
        unsigned short *dst = plane + later[i] * 9;
        for (j = 0; j < 9; j++) {
            unsigned short value = *dst;
            *dst++ = *src;
            *src++ = value;
        }
    }
}

#endif
