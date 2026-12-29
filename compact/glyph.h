// Each 11 x 12 bitmap occupies 18 bytes, least significant bit first.
// 每个 11 x 12 点阵占 18 字节，低位在前，最后 12 位为零。
enum { GLYPH_BYTES = 18, GLYPH_BITS = 132, FONT_RAW = 1, FONT_RANGE = 2 };

typedef struct {
    int16_t neighbors[256];
    int16_t position[GLYPH_BITS][8];
} GlyphModel;

// The upper bits of history hold the latest pixels. Combine the two preceding
// pixels and three from each of the previous two rows with a position bias.
// 历史高位为最新像素。前两点和前两行各三点用于预测，再按字内位置修正。
static u32 fontcodec(u8 *buf, u8 *stream, u32 bytes, GlyphModel *model, int encode, u32 glyphs)
{
    if (bytes < 4)
        return 0;
    u8 *start = stream, *end = stream + bytes;
    u32 low = 0, high = ~0u, code = 0;
    if (!encode)
        for (int i = 0; i < 4; i++)
            code = (code << 8) | *stream++;
    for (unsigned i = 0; i < sizeof(*model); i++)
        ((u8 *)model)[i] = 0;

    for (u32 g = 0; g < glyphs; g++, buf += GLYPH_BYTES) {
        u32 history = ~0u;
        for (int j = 0; j < GLYPH_BITS; j++) {
            u32 near = (history >> 30) | ((history >> 18) & 28) | ((history >> 4) & 224);
            u32 local = (history >> 31) | ((history >> 19) & 6);
            int16_t *a = &model->neighbors[near], *b = &model->position[j][local];
            int p = 32 + *a + *b;
            p = p < 1 ? 1 : p > 63 ? 63 : p;
            u32 cut = low + ((high - low) >> 6) * p;
            int bit = encode ? (buf[j >> 3] >> (j & 7)) & 1 : code <= cut;
            if (bit)
                high = cut;
            else
                low = cut + 1;
            while ((low ^ high) < 0x1000000) {
                if (stream == end)
                    return 0;
                if (encode)
                    *stream++ = low >> 24;
                else
                    code = (code << 8) | *stream++;
                low <<= 8;
                high = (high << 8) | 255;
            }
            // Rounded prediction error divided by 16. / 预测误差除以 16 并取整。
            int delta = ((bit * 64 + 72 - p) >> 4) - 4;
            *a += delta;
            *b += delta;
            history = (history >> 1) | ((u32)bit << 31);
            if (!encode && (j & 7) == 7)
                buf[j >> 3] = history >> 24;
        }
        if (!encode) {
            buf[16] = history >> 28;
            buf[17] = 0;
        }
    }
    if (encode) {
        if (end - stream < 4)
            return 0;
        for (int i = 0; i < 4; i++) {
            *stream++ = low >> 24;
            low <<= 8;
        }
    }
    return stream - start;
}
