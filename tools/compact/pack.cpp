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
    require(h.size[0] <= COMPACT_STREAMS - 0x02320000 && h.size[1] <= 0x13800 &&
                h.size[2] <= COMPACT_CAPACITY && h.size[3] <= 0x14000,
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
    require(address.at("UiImageStart") == COMPACT_STREAMS && h.resourceAddress == COMPACT_P5 &&
                h.resourceAddress + h.size[4] <= 0x023f8000 &&
                h.resourceAddress + h.size[4] == address.at("P345DecodeWorkspaceEnd"),
            "P5 outside resource region");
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
        Bytes bits(32 * plane.glyphs + 16);
        memset(&workspace, 0, sizeof workspace);
        plane.bytes = fontcodec(r.data() + plane.pixels, bits.data(), &workspace.work, 1, plane.glyphs);
        bits.resize(plane.bytes);
        append(glyph, bits);
        cout << (i ? "iQue" : "Korean") << ": " << plane.glyphs << " glyphs -> " << plane.bytes << endl;
        plane.mapList = map + 8 + *(u32 *)(r.data() + map + 12);
        require(plane.mapList + 4 < font, "invalid map");
        u16 *p = (u16 *)(r.data() + plane.mapList);
        int count = *p;
        p += 2;
        require(plane.mapList + 4 + 2 * count <= font, "invalid character count");
        for (int j = count - 1; j >= 0; j--)
            p[j] -= p[j - 1];
    }
    for (int i = 1; i >= 0; --i) {
        auto &g = h.fonts[i];
        resources.erase(resources.begin() + g.pixels, resources.begin() + g.pixels + 18 * g.glyphs);
    }
    auto code = encode(move(program), true);
    auto data = encode(move(resources), false);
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
    auto p3 = load(root + "/p3.bin"), p4 = load(root + "/p4.bin");
    static StreamWork work;
    Bytes restored(COMPACT_CAPACITY);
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
