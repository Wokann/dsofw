"""Validate both CPUs' linked ranges and the packed eight-language firmware."""
from pathlib import Path
import re
from struct import unpack_from
from zlib import crc32
import sys


def expect(name, actual, expected):
    if actual != expected:
        raise SystemExit(f"{name}: got {actual!r}, expected {expected!r}")


def check(name, end, limit):
    if end > limit:
        raise SystemExit(f"{name} ends at {end:#010x}, past {limit:#010x} by {end-limit:#x} bytes")


def symbols(build, cpu):
    data = (build / f"arm{cpu}.elf.xMAP").read_text(encoding="ascii", errors="replace")
    pattern = r"^(?:#>|  )([0-9A-Fa-f]{8})[ \t]+(?:[0-9A-Fa-f]{8}[ \t]+\.\w+[ \t]+)?(\w+)[ \t]+\("
    return {name: int(addr, 16) for addr, name in re.findall(pattern, data, re.M)}


def boot_addresses(header):
    # BIOS stores scaled distances from the top of each address space.
    ram9, _, ram7, shifts = unpack_from("<4H", header, 14)
    expect("ARM7 WRAM destination", shifts & 0x1000, 0)
    return (0x02800000 - (ram9 << (2 + ((shifts >> 3) & 7))),
            0x03810000 - (ram7 << (2 + ((shifts >> 9) & 7))))


def check_image(image, parts, staged):
    expect("settings area", image[-0x600:] == b"\xff" * 0x600, True)
    expect("flash size", len(image), 0x80000)
    expect("settings", unpack_from("<H", image, 32)[0] << 3, 0x7FE00)
    end = 0x280
    sizes = []
    for i, field in enumerate((0, 2, 22), 3):
        start = unpack_from("<H", image, field)[0] << 3
        check(f"before P{i}", end, start)
        check(f"P{i} header", start + 12, 0x7FA00)
        size = int.from_bytes(image[start:start+3], "little") >> 2
        check(f"P{i} stream header", 12, size)
        end = start + size
        check(f"P{i} before settings tail", end, 0x7FA00)
        expect(f"P{i} decoded size", int.from_bytes(image[start+5:start+8], "big"), len(parts[i]))
        sizes.append((size + 7) & ~7)
    # P5 is consumed before P3 and P4 share the staging buffer.
    check("P3 + P4 staging", sizes[0] + sizes[1], 0x40000)
    check("P5 staging", sizes[2], 0x40000)
    if staged:
        raw = parts[1] + parts[2]
        offset = (0x7FA00 - len(raw)) & ~7
        check("failsafe first sector", unpack_from("<H", image)[0] << 3, 0x1000)
        check("P5 before raw P1/P2", (end + 7) & ~7, offset)
        expect("raw P1/P2", image[offset:offset+len(raw)] == raw, True)
        print(f"512 KiB raw P1/P2 at {offset:#07x}, {len(raw)} bytes, "
              f"{offset-((end+7)&~7)} bytes free after P5")


def check_glyph_tags(tags, p5, pixels, table, indices, korean):
    """Verify every proposed copy independently against the linked P5 bitmaps."""
    def bitmap(index):
        start = pixels + 18 * index
        return int.from_bytes(p5[start:start + 18], "little")

    if korean:
        expect("Korean character map", unpack_from("<HH", p5, table), (2537, 393))
        expect("Hangul tags", len(tags), (2906 - 579 + 3) // 4)
        seen = {}
        mask = (1 << 77) - 1
        for i, g in enumerate(range(579, 2906)):
            code = unpack_from("<H", p5, table + 4 + 2 * (g - 393))[0]
            expect("Hangul syllable", 0xAC00 <= code <= 0xD7A3, True)
            q, final = divmod(code - 0xAC00, 28)
            vowel = q % 21
            key = (8 <= vowel < 20, 13 <= vowel <= 17,
                   vowel in (1, 3, 5, 7, 9, 10, 11, 14, 15, 16, 19), final)
            flags = (tags[i // 4] >> (2 * (i % 4))) & 3
            value = bitmap(g)
            if flags & 1:
                expect("Hangul upper rows", value & mask, bitmap(g - 1) & mask)
            if flags & 2:
                expect("Hangul lower rows", value >> 77, seen.get(key))
            seen[key] = value >> 77
        return

    at = 0

    def bit():
        nonlocal at
        check("iQue tag bit", at + 1, len(tags) * 8)
        at += 1
        return (tags[(at - 1) // 8] >> (7 - (at - 1) % 8)) & 1

    for g in indices:
        if not bit():
            continue
        width = 3 + bit()
        zeros = 0
        while not bit():
            zeros += 1
            check("prefix distance bits", zeros, 10)
        back = 1
        for _ in range(zeros):
            back = 2 * back + bit()
        check("prefix distance", back, g)
        mask = sum(((1 << width) - 1) << (11 * y) for y in range(12))
        expect("iQue column prefix", bitmap(g) & mask, bitmap(g - back) & mask)
    expect("iQue tag length", (at + 7) // 8, len(tags))


def warning_order(build, parts, base):
    # A changed warning or font must never read a bitmap before it is ready.
    # 检查实际链接的表，避免提示文字或字库更新后读到尚未解码的点阵。
    linked = (build / "arm9.elf.xMAP").read_text("ascii", errors="replace")

    def table(name, size):
        pattern = rf"^  ([0-9A-Fa-f]{{8}}) ([0-9A-Fa-f]{{8}}) \.rodata {name}\$\d+\s+\(boot_setup\.o\)"
        matches = re.findall(pattern, linked, re.M)
        expect(name + " linked table", len(matches), 1)
        address, length = (int(x, 16) for x in matches[0])
        expect(name + " size", length, size)
        return address - 0x02320000

    addr = symbols(build, 9)
    src = parts[5]

    def characters(name, expected):
        font = addr[name] - base
        ranges, codes = (font + 8 + n for n in unpack_from("<II", src, font + 8))
        chars = []
        for i in range(unpack_from("<H", src, ranges)[0]):
            lo, hi = unpack_from("<HH", src, ranges + 2 + 4*i)
            chars.extend(range(lo, hi+1))
        count, start = unpack_from("<HH", src, codes)
        expect(name + " sorted list offset", len(chars), start)
        chars.extend(unpack_from(f"<{count}H", src, codes+4))
        expect(name + " glyph count", len(chars), expected)
        return chars

    native = characters("CharacterMap2", 2930)
    chinese = characters("CharacterMapZh2", 7226)
    later = unpack_from("<25H", parts[1], table("later", 50))
    expect("disjoint warning swaps", min(later) >= 352 and len(set(later)) == len(later), True)
    pages = table("pages", 64)
    # At WARNING_READY the native plane and 352 packed iQue glyphs are ready.
    # 八语使用同一时点，韩版字库已完成，神游字库已解出压缩顺序的前 352 字。
    for lang in range(8):
        chars = chinese if lang == 6 else native
        page = unpack_from("<I", parts[1], pages + lang*8)[0] - base
        expect("warning layout", src[page:page+4], b"JNLL")
        used = set()
        for i in range(unpack_from("<H", src, page+6)[0]):
            entry = page + 8 + 12*i
            face = src[entry+7] >> 4
            if face in (1, 2, 3):
                continue  # Already complete in P5. / 其他字号随 P5 一起就绪。
            expect("warning font", face, 0)
            pos = page + unpack_from("<I", src, entry+8)[0]
            while (code := unpack_from("<H", src, pos)[0]):
                if code >= 32:
                    expect(f"warning {lang} U+{code:04X}", code in chars, True)
                    used.add(chars.index(code))
                pos += 2
        if lang == 6:
            expect("early Chinese glyphs", used - set(range(327)), set(later))
        else:
            check(f"warning {lang} glyphs", max(used) + 1, len(native))
    packed = bytearray(src)
    pixels = addr["FontResourceZh2"] - base + 10 + 2*len(chinese)
    for i, j in enumerate(later, 327):
        a, b = pixels + 18*i, pixels + 18*j
        packed[a:a+18], packed[b:b+18] = packed[b:b+18], packed[a:a+18]
    return packed


def check_compact(build, image, parts, p3, p5, sound):
    # Boot streams end at the archive. Wi-Fi profiles and both user pages
    # must stay outside it, including the last partial byte of the glyphs.
    offset, limit = 0x2720, 0x3FA00
    expect("flash size", len(image), 0x40000)
    expect("size field", unpack_from("<H", image, 20)[0] >> 12, 2)
    expect("settings", unpack_from("<H", image, 32)[0] << 3, 0x3FE00)
    expect("settings tail reserved", image[limit:] == b"\xff" * 0x600, True)
    rom9, _, rom7, _, shifts = unpack_from("<5H", image, 12)
    boot9 = rom9 << (2 + (shifts & 7))
    boot7 = rom7 << (2 + ((shifts >> 6) & 7))
    expect("ARM9 bootstrap offset", boot9, 0x180)
    expect("header length before bootstrap", len((build / "h.bin").read_bytes()), boot9)
    check("ARM7 helper image size", len((build / "stage7.bin").read_bytes()), 0x1000)
    expect("ARM7 bootstrap before archive", boot9 < boot7 < offset, True)
    expect("archive address", unpack_from("<H", image)[0] << 3, offset)
    reference = (build / "reference.bin").read_bytes()
    expect("boot streams", image[boot9:offset] == reference[boot9:offset], True)
    for field in (4, 6, 38):
        expect("component CRC", image[field:field+2], reference[field:field+2])
    stream_end = unpack_from("<H", reference, 22)[0] << 3
    check("P3/P4 temporary streams", p3 + stream_end - offset, p5)
    magic, length, crc, code, data, address = unpack_from("<6I", image, offset)
    expect("eight archive", magic, 0x36353250)
    header_bytes, prefix_bytes = 88, 0xc000
    check("SPI prefix", prefix_bytes, length)
    end = offset + length
    check("archive before Wi-Fi", end, limit)
    expect("archive CRC32", crc32(image[offset+12:end]), crc)
    directory_crc, prefix_crc = unpack_from("<2I", image, offset+80)
    expect("directory CRC32", crc32(image[offset+12:offset+80]), directory_crc)
    expect("prefix CRC32", crc32(image[offset+header_bytes:offset+prefix_bytes]), prefix_crc)
    expect("program start", unpack_from("<H", image, 2)[0] * 8, offset + header_bytes)
    expect("resource start", unpack_from("<H", image, 22)[0] * 8, offset + header_bytes + code)
    expect("archive payload", image[offset:end] == (build / "payload.bin").read_bytes(), True)
    expect("P5 destination", address, p5)
    expect("component sizes", unpack_from("<5I", image, offset+24),
           tuple(map(len, parts.values())))
    fonts = [unpack_from("<4I", image, offset+i) for i in (48, 64)]
    expect("archive lengths", header_bytes + code + data + sum(f[3] for f in fonts), length)
    small = unpack_from("<I", image, offset+44)[0]
    if small:
        check("small font", small + 503*12, len(parts[5]))
        expect("small font alignment", small & 1, 0)
    stream = offset + header_bytes + code + data
    native = fonts[0][0]
    parts = dict(parts)
    parts[5] = warning_order(build, parts, p5)
    expect("main glyph counts", [font[1] for font in fonts], [2930, 7226])
    check("small glyphs before menu messages", p5 + small + 2*(503*6 + 5 + 680 + 680*6), 0x023E968C)
    for i, (pixels, count, table, size) in enumerate(fonts):
        if count:
            check("deferred glyphs before sound snapshot", p5 + pixels + 18 * count, sound)
        if not count:
            expect("absent font stream", size, 0)
            continue
        entries = unpack_from("<H", parts[5], table)[0]
        check("font map before both planes", table+4+2*entries, native)
        check("font plane", pixels+18*count, len(parts[5]))
        check("font stream", 12, size)
        plan, tags = unpack_from("<HH", image, stream)
        check("first glyph run", 8, plan)
        check("glyph run table and tags", plan + 4 + tags, size)
        expect("glyph run alignment", plan % 4, 0)
        encoded = []
        first = 0
        for pos in range(stream+4, stream+plan, 4):
            last, mode = unpack_from("<HH", image, pos)
            expect("glyph run bounds", first < last <= count, True)
            start, stop = pixels+18*first, pixels+18*last
            if mode >= 2:
                check("shared glyphs", mode-2+last-first, fonts[0][1] if i else 0)
                source = native + (mode-2)*18
                expect("shared bitmap", parts[5][start:stop] ==
                       parts[5][source:source+stop-start], True)
            else:
                encoded.extend(range(first, last))
                if mode:
                    expect("blank top row", all(unpack_from("<H", parts[5], p)[0] & 2047 == 2047
                                                 for p in range(start, stop, 18)), True)
            first = last
        expect("glyph coverage", first, count)
        check_glyph_tags(image[stream + size - tags:stream + size], parts[5], pixels, table, encoded, i == 0)
        stream += size
    print(f"256 KiB archive end {end:#07x}, free {limit-end} bytes before Wi-Fi")


def main(build, hotplug, passme, mode, image=None):
    a, b = symbols(build, 9), symbols(build, 7)
    parts = {i: (build / f"p{i}.bin").read_bytes() for i in range(1, 6)}
    p1, p2 = a["Arm9ResetBootstrap"], b["Arm7ResetBootstrap"]
    p3, p4, p5 = a["UiImageStart"], b["WirelessImageStart"], a["ButtonLayouts"]
    expect("cold boot bases", (p1, p2), (0x02320000, 0x037FA800))
    if hotplug:
        check("menu card mailbox base", p1, a["MenuCardBuffer"])
        check("menu card mailbox end", a["MenuCardBuffer"] + 0x23c, min(p3, 0x02362000))
    # The ARM9 copy at 0x023fee00 must end before ARM7 clears 0x027ff000.
    check("ARM9 handoff copy", a["HandoffEnd"] - a["HandoffStart"], 0x200)
    if passme:
        tail = a["Slot2TailEnd"] - a["Slot2TailStart"]
        if tail <= 0 or tail % 4:
            raise SystemExit("Invalid Slot-2 ARM9 tail length")
        check("PassMe work before raw cleanup", 0x02280000 + max(0x220, tail), 0x02280220)
        expect("Slot-2 raw cleanup base", min(a["UiBootZeroStart"], a["P345DecodeWorkspace"]),
               0x02280220)
        # Phase E clears both sides of the ARM9 running code in 32-byte blocks.
        keep_lo = a["ClearArm9Tcm"] & ~31
        keep_hi = (a["Slot2TailEnd"] + 31) & ~31
        check("Slot-2 lower clear", 0x02300000, keep_lo)
        check("Slot-2 ARM9 entry after lower clear", keep_lo, a["Slot2EnterArm9"])
        check("Slot-2 ARM9 entry before tail", a["Slot2EnterArm9"], a["Slot2TailStart"])
        check("Slot-2 upper clear", keep_hi, 0x023FF000)
        check("Slot-2 ARM9 tail in P1", a["Slot2TailEnd"], p1 + len(parts[1]))
        check("Slot-2 ARM7 above raw images", 0x0380F000, b["Slot2EnterArm7"])
        check("Slot-2 ARM7 resident code", b["Slot2EnterArm7End"],
              b["Arm7ResetStart"] + b["Arm7ResetSize"])
        # The original stack helper rounds the low clear up to 32 bytes.
        low_clear_end = (b["Arm7ResetStart"] + 31) & ~31
        for name in ("PrepareArm7HandoffStacks", "ClearArm7Range", "Slot2EnterArm7"):
            check("Slot-2 WRAM clear before " + name, low_clear_end, b[name])
        check("Slot-2 code before upper clear", b["Slot2EnterArm7End"], 0x0380F980)
        # Reconstruct the CRT source cursor and verify the resident copy.
        cursor = b["Arm7BssStart"]
        found = False
        for offset in range(b["Arm7CopyTable"], b["Arm7CopyTableEnd"], 12):
            dst, size, zero = unpack_from("<3I", parts[2], offset - p2)
            if dst == b["Arm7ResetStart"]:
                expect("ARM7 resident copy", size, b["Arm7ResetSize"])
                found = True
            elif dst < b["Slot2EnterArm7End"] and dst + size + zero > b["Slot2EnterArm7"]:
                raise SystemExit("ARM7 CRT record overlaps Slot-2 entry")
            cursor += size
        expect("ARM7 resident copy present", found, True)
        expect("ARM7 CRT payload end", cursor, b["Arm7CopyTable"])
    header = image if image is not None else (build / "h.bin").read_bytes()
    compact = mode == "compact"
    bios = (0x023F6000, 0x0380E000) if compact else (p1, p2)
    if mode == "1" and image is not None:
        bios = (0x023FC000, 0x0380E000)
    expect("BIOS load addresses", boot_addresses(header), bios)
    if compact:
        # P1 calls back into the bootstrap after the original CRT has run.
        # 防止增量构建残留旧的字库或校验入口。
        for entry in (bios[0] + 0x24, bios[0] + 0x28):
            expect(f"P1 bootstrap entry {entry:#x}", entry.to_bytes(4, "little") in parts[1], True)
        expect("temporary streams", (p3, p5), (0x02362000, 0x0237E000))
        # The immutable P5 dictionary is also the snapshot for the sound CRC.
        # 保留原始 P5 字典，用于续解及声音区校验。
        check("expanded P1-P4 before P5 dictionary", 0x02120000 + sum(len(parts[i]) for i in range(1, 5)), 0x02170000)
        expect("message boundary", a["Messages_Japanese"], 0x023E968C)
        expect("compact graphics boundaries",
               tuple(a[k] for k in ("BgTiles1", "BgMap0", "AsciiKeys", "MenuOverlayCells")),
               (0x023C03F4, 0x023C6F74, 0x023CD174, 0x023E3CA8))
        expect("reserved menu OBJ tiles", unpack_from("<I", parts[5], a["MenuCells"] - p5 + 20)[0], 67840)
        expect("sound snapshot offset", a["NitroSoundArchive"], 0x023BBE64)
        check("flat P5 before archive", 0x02170000 + len(parts[5]) - 18 * (2930 + 7226), 0x021C0000)
        # Late decoding walks exactly eight contiguous BMG files. The packing
        # filter must find precisely their offset tables within the final 64 KiB.
        # 续解依次读取八个连续的 BMG，打包时的差分表必须恰好对应这八个文件。
        data = parts[5]
        banks = ["Japanese", "English", "French", "German", "Korean", "Spanish", "Italian", "Chinese"]
        start = a["Messages_Japanese"] - p5
        offsets = []
        for name in banks:
            expect(name + " message bank", a["Messages_" + name], p5 + start)
            offsets.append(start)
            check(name + " BMG header", start + 48, len(data))
            expect(name + " BMG magic", data[start:start+8], b"MESGbmg1")
            expect(name + " BMG index", data[start+32:start+36], b"INF1")
            length = unpack_from("<I", data, start+8)[0]
            count, width = unpack_from("<HH", data, start+40)
            expect(name + " BMG offset width", width, 4)
            expect(name + " BMG alignment", length & 3, 0)
            check(name + " BMG offsets", 48 + count*4, length)
            start += length
            check(name + " BMG end", start, len(data))
        expect("BMG filter range", [i for i in range(len(data)-65536, len(data), 4)
                                    if data[i:i+8] == b"MESGbmg1"], offsets)
        check("boot pair before ARM7 helper", 0x02200000 + len(parts[1]) + len(parts[2]), 0x02260000)
        check("ARM7 arena before helper", b["Arm7BssEnd"], 0x0380E000)
        check("ARM7 helper before PXI", 0x0380E000 + 0x1000, b["PxiStart"])
        check("ARM7 helper copy before UI", 0x02260000 + 0x1000, a["UiBootZeroStart"])
        check("late font workspace after ITCM code", a["ItcmRuntimeEnd"], 0x01FF9000)
        sound = a["NitroSoundArchive"]
        # Two nonempty, word-aligned CRC16 spans. / 两段整字校验范围均须非空。
        expect("P5 CRC split", p5 < sound < p5 + len(parts[5]), True)
        expect("sound snapshot alignment", (sound | (p5 + len(parts[5]))) & 3, 0)
        expect("P5 word alignment", p5 & 3, 0)
        check("P5 before ARM9 bootstrap stack", p5 + len(parts[5]), bios[0] - 0x1000)
        check("ARM9 bootstrap before BIOS mirror", bios[0] + (build / "stage9.bin").stat().st_size, 0x023F8000)
        check("ARM7 match chains before tokens", 0x02200000 + 4 * 8192 + 2 * (p5 - p3), 0x02240000)
        check("ARM7 tokens before decoder", 0x02240000 + 2 * (p5 - p3), 0x02280000)
        check("P2 before ARM7 bootstrap", p2 + len(parts[2]), bios[1])
    if image is not None:
        if compact:
            check_compact(build, image, parts, p3, p5, sound)
        else:
            check_image(image, parts, mode == "1")
        return

    # CRT copies initialized data out of the temporary BSS area before clearing it.
    for cpu, m, base, data, limit in ((9, a, p1, parts[1], p3), (7, b, p2, parts[2], b["Arm7BssEnd"])):
        prefix = f"Arm{cpu}"
        lo, hi = m[prefix+"CopyTable"], m[prefix+"CopyTableEnd"]
        bss = m[prefix+"BssStart"]
        record = unpack_from("<5I", data, m[prefix+"CrtDataInitTable"] - base)
        expect(prefix+" CRT", record, (lo, hi, bss, bss, limit))
        check(prefix+" copy table", hi, base + len(data))
        check(prefix+" load", base + len(data), limit)

    check("shared ARM7 WRAM", b["SharedWramEnd"], p2)
    check("private ARM7 heap", b["Arm7BssEnd"], b["PxiStart"])
    check("PXI", b["PxiStart"] + b["PxiInitSize"] + 4, b["Arm7ResetStart"])
    # The reset stub runs below the original system stack during handoff.
    reset_end = b["Arm7ResetStart"] + b["Arm7ResetSize"]
    check("ARM7 reset before system stack", reset_end, 0x0380F980)
    check("P2 before BIOS scratch", p2 + len(parts[2]), 0x0380FBE0)
    check("UI BSS base", 0x02280000, a["UiBootZeroStart"])
    check("UI BSS", a["UiBootZeroStart"] + a["UiBootZeroBytes"], 0x022C0000)
    check("decoder base", 0x02280000, a["P345DecodeWorkspace"])
    check("decoder before staging", a["P345DistanceOneChildren"] + 0x4000, 0x022C0000)
    check("staging before P4", 0x02300000, p4)
    expect("P4 end", p4 + len(parts[4]), b["ServiceBssStart"])
    work, size = a["Arm9WorkStart"], a["Arm9WorkBytes"]
    expect("work base", work, a["SignatureHeap"])
    expect("work alignment", (work | size) & 31, 0)
    check("P4 BSS", b["ServiceBssStart"] + b["ServiceBssBytes"], work)
    check("ARM9 work before P1", work + size, p1)
    expect("work clear record", unpack_from("<3I", parts[1], a["Arm9CopyTableEnd"] - p1 - 12),
           (work, 0, size))

    entries = unpack_from("<3I", parts[1], a["UiEntrypoints"] - p1)
    for name, entry in zip(("RunPictoChat", "RunDownloadScreen", "FirmwareUiEntry"), entries):
        expect(name, entry, a[name] | 1)
        check(name, p3, a[name])
        check(name, a[name] + 2, p3 + len(parts[3]))
    expect("P5 reverse base", a["P345DecodeWorkspaceEnd"] - len(parts[5]), p5)
    expect("BIOS9 mirror boundary", a["Arm9ResourceLimit"], 0x023F8000)
    for name, end, limit in (("P1", a["Arm9ResidentEnd"], p3),
                             ("P3", p3 + len(parts[3]), p5),
                             ("P5", p5 + len(parts[5]), 0x023F8000)):
        check(name, end, limit)
        print(f"{name} end {end:#010x}, free {limit-end:#x} bytes")


if __name__ == "__main__":
    hotplug, passme = map(int, sys.argv[2:4])
    main(Path(sys.argv[1]), hotplug, passme, sys.argv[6],
         Path(sys.argv[7]).read_bytes() if len(sys.argv) > 7 else None)
