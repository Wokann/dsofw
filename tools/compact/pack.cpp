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
Bytes encode(Bytes, bool);
static Model model;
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
static void pack(string root, string symbols, string file)
{
    Header h = {};
    h.magic = MAGIC;
    Bytes program, original;
    for (int i = 0; i < 4; i++) {
        auto part = load(root + "/p" + to_string(i + 1) + ".bin");
        require(!part.empty() && !(part.size() & 3), "invalid program alignment");
        h.size[i] = part.size();
        append(program, part);
    }
    require(h.size[0] < 0x44000 && h.size[1] < 0x13800 && h.size[2] < 0x18000 &&
                h.size[3] < 0x10000,
            "program exceeds RAM");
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
    require(h.resourceAddress >= 0x2370000 && h.resourceAddress + h.size[4] <= 0x23fe000 &&
                h.resourceAddress + h.size[4] == address.at("P345DecodeWorkspaceEnd"),
            "P5 outside resource region");
    h.mapOffset = address.at("CharacterMap2") - h.resourceAddress;
    auto font = address.at("FontResource2") - h.resourceAddress;
    require(font + 10 < h.size[4] && h.mapOffset + 16 < font, "missing system font");
    auto &r = resources;
    h.glyphs = r[font + 6] | r[font + 7] << 8;
    require(((r[font + 8] | r[font + 9] << 8) & 1023) == (11 | 12 << 5), "expected 11x12");
    h.fontOffset = font + 10 + 2 * h.glyphs;
    u32 end = h.fontOffset + GLYPH_BYTES * h.glyphs;
    require(end <= r.size() && h.glyphs > 0, "font bounds");
    for (u32 i = h.fontOffset; i < end; i += GLYPH_BYTES)
        require(!(r[i + 16] & 240) && !r[i + 17], "nonzero glyph padding");
    Bytes glyph(r.begin() + h.fontOffset, r.begin() + end);
    r.erase(r.begin() + h.fontOffset, r.begin() + end);
    // Encode sorted character codes as differences. / 有序字符列表按差值保存。
    u8 *m = r.data() + h.mapOffset;
    u32 list = h.mapOffset + 8 + *(u32 *)(m + 12);
    require(list + 4 < font, "invalid map");
    u16 *p = (u16 *)(r.data() + list);
    int count = *p;
    p += 2;
    require(list + 4 + 2 * count <= font, "invalid character count");
    for (int i = count - 1; i >= 0; i--)
        p[i] -= p[i - 1];
    auto code = encode(move(program), true);
    auto data = encode(move(resources), false);
    code.resize((code.size()+7)&~size_t(7),0);
    h.codeBytes = code.size();
    h.dataBytes = data.size();
    // Prefer direct copying whenever the bitmap fits. / 空间足够时直接保留点阵。
    h.fontFormat = FONT_RAW;
    size_t used = sizeof h + code.size() + data.size();
    require(used < MAX_PACKED, "no room for font");
    if (glyph.size() > MAX_PACKED - used) {
        Bytes packed(MAX_PACKED - used);
        GlyphModel predictor;
        u32 n = fontcodec(glyph.data(), packed.data(), packed.size(), &predictor, 1, h.glyphs);
        require(n != 0, "font overlaps settings");
        packed.resize(n);
        glyph.swap(packed);
        h.fontFormat = FONT_RANGE;
    }
    h.fontBytes = glyph.size();
    Bytes result(sizeof h);
    append(result, code);
    append(result, data);
    append(result, glyph);
    require(result.size() <= MAX_PACKED, "payload overlaps settings");
    h.bytes = result.size();
    require(code.size() + sizeof h >= PREFIX_BYTES, "program shorter than SPI prefix");
    memcpy(result.data(), &h, sizeof h);
    h.prefixCrc = checksum(result.data() + 16, PREFIX_BYTES - 16);
    memcpy(result.data(), &h, sizeof h);
    h.crc = checksum(result.data() + 12, h.bytes - 12);
    memcpy(result.data(), &h, sizeof h);
    // Exercise both completion orders. Each CPU must preserve the other's P5 bytes.
    // 按两种先后顺序核对，确保两颗 CPU 不会覆盖对方的 P5 数据。
    auto *archive = (Header *)result.data();
    require(!checkArchive(archive), "invalid archive");
    Bytes temp(original.size()), restored(h.size[4]);
    auto p5 = original.end() - h.size[4];
    for (bool fontFirst : {false, true}) {
        fill(restored.begin(), restored.end(), fontFirst ? 0 : 0xff);
        if (fontFirst)
            require(!expandFont(archive, restored.data()), "font decode failed");
        require(!expandBody(archive, temp.data(), restored.data(), &model), "body decode failed");
        if (!fontFirst)
            require(!expandFont(archive, restored.data()), "font decode failed");
        require(equal(original.begin(), p5, temp.begin()) &&
                    equal(p5, original.end(), restored.begin()),
                "P1-P5 mismatch");
    }
    cout << "P1-P5 verified: " << original.size() << " -> " << result.size() << " bytes\n";
    save(file, result);
}

// Keep the BIOS boot streams and the checksums of the unpacked components.
// 保留标准引导流和各组件原始校验值，替换二级存储布局。
static void assemble(string root, string output)
{
    auto rom = load(root + "/reference.bin");
    auto pack = load(root + "/payload.bin");
    require(rom.size() == 524288 && pack.size() <= MAX_PACKED, "image size");
    auto *h = (Header *)pack.data();
    auto *fields = (u16 *)rom.data();
    u32 start = fields[0] * 8, second = fields[1] * 8;
    require(start == PAYLOAD && second > start && second < rom.size(), "archive address");
    auto p3 = load(root + "/p3.bin"), p4 = load(root + "/p4.bin");
    static StreamWork work;
    Bytes restored(0x20000);
    u32 n = restoreStream(&work, restored.data(), 0, p3.data(), p3.size());
    require(n && n == second - start, "P3 span");
    u32 end = restoreStream(&work, restored.data(), n, p4.data(), p4.size());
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
    if (argc == 5 && string(argv[1]) == "pack") {
        pack(argv[2], argv[3], argv[4]);
        return 0;
    }
    throw runtime_error("compact pack BUILD SYMBOLS OUTPUT");
} catch (const exception &e) {
    cerr << "compact: " << e.what() << '\n';
    return 1;
}
