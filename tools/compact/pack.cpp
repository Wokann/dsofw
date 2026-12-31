#include "codec.h"
#include "streams.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <vector>
using namespace std;
using Bytes = vector<u8>;
Bytes encode(Bytes, bool, bool);
static Workspace workspace;
static void require(bool ok, const string &message)
{
    if (!ok)
        throw runtime_error(message);
}
static Bytes load(string path)
{
    ifstream f(path, ios::binary);
    require(bool(f), path);
    return Bytes(istreambuf_iterator<char>(f), {});
}
static void save(string path, const Bytes &data)
{
    ofstream f(path, ios::binary);
    f.write((const char *)data.data(), data.size());
    f.close();
    require(bool(f), path);
}
static void append(Bytes &a, const Bytes &b) { a.insert(a.end(), b.begin(), b.end()); }

// Each Hangul syllable can borrow its first 77 pixels from the previous
// glyph and its last 55 from the last glyph with the same layout and final.
// 前七行只与前一个字形比较，后五行与同一元音布局和终声的最近字形比较。
static Bytes hangulTags(const u8 *pixels, const u16 *characters)
{
    Bytes tags(HANGUL_TAGS);
    const u8 *seen[HANGUL_KEYS] = {};
    unsigned upper = 0, lower = 0;
    for (unsigned g = HANGUL_FIRST; g < HANGUL_END; ++g) {
        unsigned syllable = characters[g - KOREAN_MAP_FIRST] - 0xac00;
        require(syllable < 11172, "expected Hangul syllable");
        unsigned key = hangulKey(syllable);
        const u8 *p = pixels + 18 * g;
        const u8 *prev = p - 18;
        const u8 *ref = seen[key];
        // Byte 9 straddles rows 6 and 7. / 第 9 字节由第 6、7 行共用。
        bool top = !memcmp(p, prev, 9) && !((p[9] ^ prev[9]) & 31);
        bool bottom = syllable % 28 && ref && !((p[9] ^ ref[9]) & 224) && !memcmp(p + 10, ref + 10, 8);
        seen[key] = p;
        unsigned i = g - HANGUL_FIRST;
        tags[i / 4] |= (top | (bottom << 1)) << (2 * (i & 3));
        upper += top;
        lower += bottom;
    }
    cout << "Hangul upper: " << upper << ", lower: " << lower << endl;
    return tags;
}

// Compare exact 3x12 and 4x12 strips. Prefer the wider match, then the
// nearest one. Whole-glyph references consume no bits and do not enter the index.
// 只索引逐像素编码的字形。优先复用四列，其次三列，同宽时选最近的引用。
struct PrefixIndex {
    map<uint64_t, unsigned> last[2];
    unsigned position = 0, hits[2] = {};

    void bit(Bytes &tags, unsigned value)
    {
        if (!(position & 7))
            tags.push_back(0);
        tags.back() |= (value & 1) << (7 - (position & 7));
        ++position;
    }

    void emit(Bytes &tags, const u8 *glyph, unsigned g, const ColumnCosts *costs)
    {
        if (!costs) {
            bit(tags, 0);
            return;
        }
        uint64_t strip = 0;
        for (unsigned y = 0; y < 12; ++y) {
            unsigned i = 11 * y;
            strip = (strip << 4) | ((read16(glyph + (i >> 3)) >> (i & 7)) & 15);
        }
        unsigned back = 0, wide = 0;
        const float *bits = costs[g].bits;
        float best = 0;
        for (int k = 0; k < 2; ++k) {
            uint64_t key = k ? strip : strip & 0x777777777777ULL;
            auto &index = last[k];
            auto it = index.find(key);
            if (it != index.end() && g - it->second <= PREFIX_LIMIT) {
                unsigned distance = g - it->second;
                int price = 2;  // width and leading one / 列宽和首个 1
                for (unsigned v = distance; v > 1; v >>= 1)
                    price += 2;
                // Allow 8 or 11 extra estimated bits to skip 3 or 4 columns.
                // 为少解 3 或 4 列像素，分别允许额外花费约 8 或 11 位。
                float gain = bits[0] + bits[1] + bits[2] + (k ? bits[3] + 11.0f : 8.0f) - price;
                if (gain > best) {
                    best = gain;
                    back = distance;
                    wide = k;
                }
            }
            index[key] = g;
        }
        bit(tags, back != 0);
        if (!back)
            return;
        ++hits[wide];
        bit(tags, wide);
        // Elias gamma, most significant bit first. / 距离按高位在前写入。
        int n = 0;
        for (unsigned v = back; v > 1; v >>= 1) {
            bit(tags, 0);
            ++n;
        }
        for (; n >= 0; --n)
            bit(tags, back >> n);
    }
};

// Reuse consecutive 11x12 bitmaps and omit blank top rows. Metrics
// and character maps stay local to each language.
// 只合并相同点阵并省略空白首行，不合并字宽和字符映射。
static Bytes planGlyphs(const u8 *pixels, u32 count, const u8 *native, u32 available,
                        const u16 *characters, bool dense, const ColumnCosts *costs = nullptr)
{
    map<string, u32> index;
    auto key = [](const u8 *p) { return string((const char *)p, 18); };
    for (u32 i = 0; i < available; i++)
        if (!pendingHangul(i))
            index.emplace(key(native + 18 * i), i);
    Bytes runs(4), tags;
    PrefixIndex prefixes;
    if (!available)
        tags = hangulTags(pixels, characters);
    auto emit = [&](u32 n) {
        require(n <= 65535, "glyph run overflow");
        runs.push_back(n);
        runs.push_back(n >> 8);
    };
    u32 copied = 0, blank = 0;
    for (u32 g = 0; g < count;) {
        const u8 *p = pixels + 18 * g;
        auto found = index.find(key(p));
        u32 end = g + 1;
        if (found != index.end()) {
            u32 k = found->second;
            while (end < count && k + end - g < available && !pendingHangul(k + end - g) &&
                   !memcmp(pixels + end * 18, native + (k + end - g) * 18, 18))
                end++;
            emit(end);
            emit(k + 2);
            copied += end - g;
        } else {
            auto empty = [](const u8 *a) { return a[0] == 255 && (a[1] & 7) == 7; };
            bool first = empty(p);
            while (end < count && empty(pixels + end * 18) == first &&
                   !index.count(key(pixels + end * 18)))
                end++;
            // Join short runs to save two 4-byte records. Never merge reference runs.
            // 短段空白首行随相邻的整字形编码，不合并引用字形。
            if (dense && first && g && end < count && end - g <= 8)
                first = false;
            if (!first && g && read16(runs.data() + runs.size() - 2) == 0)
                runs.resize(runs.size() - 4);
            emit(end);
            emit(first);
            if (first)
                blank += end - g;
            if (available)
                for (u32 j = g; j < end; ++j)
                    prefixes.emit(tags, pixels + j * 18, j, costs);
        }
        g = end;
    }
    require(runs.size() <= 65535, "glyph run table overflow");
    require(tags.size() <= 65535, "glyph tag table overflow");
    runs[0] = runs.size();
    runs[1] = runs.size() >> 8;
    runs[2] = tags.size();
    runs[3] = tags.size() >> 8;
    if (available && costs)
        cout << "iQue 3-column: " << prefixes.hits[0] << ", 4-column: " << prefixes.hits[1] << endl;
    if (!available || costs)
        cout << "Shared: " << copied << ", blank top: " << blank << ", runs: " << (runs.size() - 4) / 4
             << ", tags: " << tags.size() << endl;
    // Leave room for the range stream. fontcodec moves the tags next to its last byte.
    // 为区间编码预留空间，编码结束时将标记紧接到实际流末尾。
    runs.resize(runs.size() + 32 * (count - copied) + 16);
    append(runs, tags);
    return runs;
}

// ARM9 indexes the curve from its midpoint without clipping. Bound the
// three terms independently, including combinations absent from this ROM.
// ARM9 从曲线中点直接查表。逐项检查上界，覆盖当前镜像未出现的组合。
static void checkLiteralWeights()
{
    int base = 0, score = 0;
    for (int value : odds)
        base = max(base, abs(value));
    for (int a : lg)
        for (int b : lg)
            score = max(score, abs(a - b));
    // Arithmetic shift by 7 rounds negative scores down. Check both extremes
    // against the initialized part of Work::padded, including unseen states.
    // 算术右移负数向下取整。按各列的最大绝对分值检查曲线表两端。
    for (const auto &plane : glyphWeights)
        for (const auto &column : plane) {
            int bound = 0;
            for (int weight : column)
                bound += weight * score;
            require(bound <= 247 * 128, "glyph score exceeds ARM9 probability table");
        }
    for (auto &stream : literalWeights)
        for (auto &lane : stream)
            for (auto &w : lane)
                require(abs(w.base) * base + (abs(w.previous) + abs(w.node)) * score <= 128 * 16384,
                        "literal score exceeds ARM9 probability table");
}

static void pack(string root, string symbols, string file, bool dense)
{
    checkLiteralWeights();
    Header h = {};
    h.magic = MAGIC;
    Bytes program, original;
    // The boot pair comes first. Keep the LZ model alive for the two UI images.
    // 先解启动双核程序，再用同一字典续解两段界面程序。
    for (int i : {0, 1, 2, 3}) {
        auto part = load(root + "/p" + to_string(i + 1) + ".bin");
        require(!part.empty() && !(part.size() & 3), "invalid program alignment");
        h.size[i] = part.size();
        append(program, part);
    }
    require(h.size[0] <= COMPACT_STREAMS - 0x02320000 && h.size[1] <= 0x13800 &&
                h.size[2] <= COMPACT_CAPACITY && h.size[3] <= 0x14000,
            "program exceeds RAM");

    const u32 split = h.size[0] + h.size[1];
    require((program[split - 1] & 248) != 240 || (program[split + 1] & 248) != 248,
            "Thumb call split across P2/P3");
    original = program;
    // Group Thumb call targets by absolute halfword address. / 将 Thumb
    // 调用目标转换为绝对半字地址。
    for (size_t i = 0; i + 3 < program.size(); i += 2) {
        auto a = program.data() + i;
        if ((a[1] & 248) == 240 && (a[3] & 248) == 248) {
            u32 t = ((a[1] & 7) << 19) | (a[0] << 11) | ((a[3] & 7) << 8) | a[2];
            t += i / 2 + 2;
            a[0] = t;
            a[1] = 240 | ((t >> 19) & 7);
            a[2] = t >> 8;
            a[3] = 248 | ((t >> 16) & 7);
            i += 2;
        }
    }
    auto resources = load(root + "/p5.bin");
    append(original, resources);
    ifstream f(symbols);
    map<string, u32> address;
    u32 addr;
    string name;
    while (f >> hex >> addr >> name)
        address[name] = addr;
    h.size[4] = resources.size();
    h.resourceAddress = address.at("ButtonLayouts");
    require(address.at("UiImageStart") == COMPACT_STREAMS && h.resourceAddress == COMPACT_P5 &&
                h.resourceAddress + h.size[4] <= 0x023f8000 &&
                h.resourceAddress + h.size[4] == address.at("P345DecodeWorkspaceEnd"),
            "P5 outside resource region");
    // Use the last word as a forward halfword offset only when the iQue
    // bitmap lowered by one row reproduces the entire Korean bitmap.
    // 下移神游字形一行后须逐位匹配韩版点阵，才能在末半字记录引用。
    if (address.count("FontResourceZh3")) {
        auto small = [&](const string &suffix, u32 count) {
            u32 f = address.at("FontResource" + suffix) - h.resourceAddress;
            require(resources.size() >= 10 && f <= resources.size() - 10 && !(f & 1) &&
                    f + 10 + 14 * count <= resources.size(), "small font bounds");
            const auto *header = (const u16 *)(resources.data() + f);
            require(header[3] == count && (header[4] & 1023) == (9 | 9 << 5), "expected 9x9");
            return f + 10 + 2 * count;
        };
        h.small = small("3", 503);
        u32 zh = small("Zh3", 680);
        require(h.small + 2 * SMALL_ZH == zh, "unexpected 9x9 font spacing");
        int shared = 0;
        for (int i = 0; i < 503; i++) {
            auto *p = (u16 *)(resources.data() + h.small + 12 * i);
            require(p[5] <= 1, "nonzero small font padding");
            for (int j = 0; j < 680; j++) {
                auto *q = (u16 *)(resources.data() + zh + 12 * j);
                u16 restored[6];
                lowerGlyph(restored, q);
                if (!memcmp(p, restored, 12)) {
                    require(q - p <= 65535, "small font offset");
                    memset(p, 0, 12);
                    p[5] = q - p;
                    shared++;
                    break;
                }
            }
        }
        cout << "9x9 references: " << shared << endl;
    }
    Bytes glyph;
    for (unsigned i = 0; i < 2; i++) {
        const string suffix = i ? "Zh2" : "2";
        if (i && !address.count("FontResourceZh2"))
            break;
        auto &plane = h.fonts[i];
        u32 map = address.at("CharacterMap" + suffix) - h.resourceAddress;
        u32 font = address.at("FontResource" + suffix) - h.resourceAddress;
        auto &r = resources;
        require(font < r.size() - 10 && map < font && font - map >= 16, "missing system font");
        plane.glyphs = r[font + 6] | r[font + 7] << 8;
        require(((r[font + 8] | r[font + 9] << 8) & 1023) == (11 | 12 << 5), "expected 11x12");
        plane.pixels = font + 10 + 2 * plane.glyphs;
        u32 end = plane.pixels + 18 * plane.glyphs;
        require(end <= r.size() && plane.glyphs > 0 &&
                (!i || plane.pixels >= h.fonts[0].pixels + 18 * h.fonts[0].glyphs), "font bounds");
        for (u32 j = plane.pixels; j < end; j += 18)
            require(!(r[j + 16] & 240) && !r[j + 17], "nonzero glyph padding");
        auto native = r.data() + h.fonts[0].pixels;
        u32 available = i ? h.fonts[0].glyphs : 0;
        plane.mapList = map + 8 + *(u32 *)(r.data() + map + 12);
        require(plane.mapList + 4 < font, "invalid map");
        u16 *p = (u16 *)(r.data() + plane.mapList);
        int count = *p;
        require(plane.mapList + 4 + 2 * count <= font, "invalid character count");
        if (!i)
            require(count == KOREAN_MAP_COUNT && p[1] == KOREAN_MAP_FIRST &&
                        plane.glyphs == KOREAN_MAP_FIRST + KOREAN_MAP_COUNT, "unexpected Korean character map");
        p += 2;
        if (i) {
            require(plane.glyphs == 7226, "iQue plane changed");
            SwapWarningGlyphs((u16 *)(r.data() + plane.pixels));
        }
        auto *pixels = r.data() + plane.pixels;
        auto bits = planGlyphs(pixels, plane.glyphs, native, available, p, dense);
        if (available) {
            // Measure the first four columns before choosing any strip references.
            // 先禁用列引用试编码，估算每个字形前四列的实际位数。
            vector<ColumnCosts> costs(plane.glyphs);
            memset(&workspace, 0, sizeof workspace);
            require(fontcodec(pixels, bits.data(), &workspace.work, 1, plane.glyphs,
                              native, available, bits.size(), p, costs.data()), "invalid column trial");
            bits = planGlyphs(pixels, plane.glyphs, native, available, p, dense, costs.data());
        }
        memset(&workspace, 0, sizeof workspace);
        plane.bytes = fontcodec(r.data() + plane.pixels, bits.data(), &workspace.work, 1,
                                plane.glyphs, native, available, bits.size(), p);
        require(plane.bytes && plane.bytes <= bits.size(), "invalid glyph plan");
        bits.resize(plane.bytes);
        append(glyph, bits);
        cout << (i ? "iQue" : "Korean") << ": " << plane.glyphs << " glyphs -> " << plane.bytes << endl;
        for (int j = count - 1; j >= 0; j--)
            p[j] -= p[j - 1];
    }
    for (int i = 1; i >= 0; --i) {
        auto &g = h.fonts[i];
        resources.erase(resources.begin() + g.pixels, resources.begin() + g.pixels + 18 * g.glyphs);
    }
    // Reorder only the compact dictionary. Neither linked P5 nor its CRC changes.
    // 只调整压缩字典，P5 的链接位置和原始校验值保持不变。
    require(address.at("BgTiles1") == COMPACT_PANELS && address.at("BgMap0") == COMPACT_MAPS &&
            address.at("AsciiKeys") == COMPACT_KEYS && address.at("MenuOverlayCells") == COMPACT_LOGOS &&
            address.at("Messages_Japanese") == COMPACT_TAIL && resources.size() > COMPACT_MESSAGES,
            "update compact graphics ranges");
    auto first = resources.begin() + COMPACT_PREFIX;
    rotate(first, first + COMPACT_PANEL_BYTES, first + COMPACT_PANEL_BYTES + COMPACT_MAP_BYTES);
    rotate(first + COMPACT_MAP_BYTES, resources.begin() + COMPACT_MESSAGES - COMPACT_LOGO_BYTES,
           resources.begin() + COMPACT_MESSAGES);
    messageOffsets(resources.data(), resources.size(), 1);
    auto code = encode(move(program), true, dense);
    auto data = encode(move(resources), false, dense);
    code.resize((code.size() + 7) & ~size_t(7), 0);
    h.codeBytes = code.size();
    h.dataBytes = data.size();

    Bytes result(sizeof h);
    append(result, code);
    append(result, data);
    append(result, glyph);
    cout << "code " << code.size() << " data " << data.size() << " packed " << result.size()
         << " capacity " << MAX_PACKED << endl;
    require(result.size() <= MAX_PACKED, "payload overlaps settings");
    h.bytes = result.size();
    memcpy(result.data(), &h, sizeof h);
    require(h.bytes >= PREFIX_BYTES, "archive smaller than the SPI prefix");
    h.directoryCrc = checksum(result.data() + 12, DIRECTORY_END - 12);
    h.prefixCrc = checksum(result.data() + sizeof(Header), PREFIX_BYTES - sizeof(Header));
    memcpy(result.data(), &h, sizeof h);
    h.crc = checksum(result.data() + 12, h.bytes - 12);
    memcpy(result.data(), &h, sizeof h);
    Bytes restored(original.size());
    require(!expand((Header *)result.data(), restored.data(), &workspace) && original == restored,
            "P1-P5 mismatch");
    cout << "P1-P5 verified: " << original.size() << " -> " << result.size() << " bytes\n";
    save(file, result);
}

// Keep the BIOS boot streams and the checksums of the unpacked components.
// 保留标准引导流和各组件原始校验值，替换二级存储布局。
static void assemble(string root, string output)
{
    auto rom = load(root + "/reference.bin");
    auto pack = load(root + "/payload.bin");
    require(rom.size() == 524288 && pack.size() >= sizeof(Header) && pack.size() <= MAX_PACKED, "image size");
    auto *h = (Header *)pack.data();
    auto *fields = (u16 *)rom.data();
    u32 start = fields[0] * 8, second = fields[1] * 8;
    require(start == PAYLOAD && second > start && second < rom.size(), "archive address");
    // P2 is automatically placed and may spill past P3 when the bootstrap grows.
    // 引导代码增大时，自动布局可能把 P2 放到压缩包内。
    u32 boot9 = fields[6] << (2 + (fields[10] & 7));
    u32 boot7 = fields[8] << (2 + ((fields[10] >> 6) & 7));
    require(boot9 == 0x180 && boot9 < boot7 && boot7 < start,
            "BIOS boot streams must start at 0x180 and fit before the archive");
    auto p3 = load(root + "/p3.bin"), p4 = load(root + "/p4.bin");
    static StreamWork work;
    static StreamBuffer buffer;
    Bytes restored(COMPACT_CAPACITY);
    u32 n = restoreStream(&work, &buffer, restored.data(), 0, p3.data(), p3.size());
    require(n && n == second - start, "P3 span");
    u32 end = restoreStream(&work, &buffer, restored.data(), n, p4.data(), p4.size());
    require(end && equal(restored.begin(), restored.begin() + end, rom.begin() + start),
            "staged P3/P4 differ from retail compression");
    require(h->magic == MAGIC && h->bytes == pack.size() &&
                h->crc == checksum(pack.data() + 12, pack.size() - 12),
            "archive CRC");
    rom.resize(0x40000);
    fields = (u16 *)rom.data();
    fields[10] = (fields[10] & 0xfff) | 0x2000;
    fields[16] = 0x7fc0;
    // Directory, compressed programs and resources. / 目录、程序流和资源流。
    fields[1] = (PAYLOAD + sizeof(Header)) / 8;
    fields[11] = (PAYLOAD + sizeof(Header) + h->codeBytes + 7) / 8;
    fill(rom.begin() + start, rom.end(), 0xff);
    copy(pack.begin(), pack.end(), rom.begin() + start);
    cout << "P3/P4 verified; " << LIMIT - start - pack.size() << " bytes free before settings\n";
    save(output, rom);
}
int main(int argc, char **argv)
try {
    if (argc == 4 && string(argv[1]) == "assemble") {
        assemble(argv[2], argv[3]);
        return 0;
    }
    bool dense = argc == 6 && string(argv[5]) == "--dense";
    if ((argc == 5 || dense) && string(argv[1]) == "pack") {
        pack(argv[2], argv[3], argv[4], dense);
        return 0;
    }
    throw runtime_error("compact pack BUILD SYMBOLS OUTPUT [--dense]");
} catch (const exception &e) {
    cerr << "compact: " << e.what() << '\n';
    return 1;
}
