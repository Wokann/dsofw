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


def check_compact(build, image, parts, p3, p5):
    # Boot streams end at the archive. Wi-Fi profiles and both user pages
    # must stay outside it, including the last partial byte of the glyphs.
    offset, limit = 0x2300, 0x3FA00
    expect("flash size", len(image), 0x40000)
    expect("size field", unpack_from("<H", image, 20)[0] >> 12, 2)
    expect("settings", unpack_from("<H", image, 32)[0] << 3, 0x3FE00)
    expect("settings tail reserved", image[limit:] == b"\xff" * 0x600, True)
    rom9, _, rom7, _, shifts = unpack_from("<5H", image, 12)
    boot9 = rom9 << (2 + (shifts & 7))
    boot7 = rom7 << (2 + ((shifts >> 6) & 7))
    expect("ARM9 bootstrap offset", boot9, 0x200)
    expect("ARM7 bootstrap before archive", boot9 < boot7 < offset, True)
    expect("archive address", unpack_from("<H", image)[0] << 3, offset)
    reference = (build / "reference.bin").read_bytes()
    expect("boot streams", image[0x200:offset] == reference[0x200:offset], True)
    for field in (4, 6, 38):
        expect("component CRC", image[field:field+2], reference[field:field+2])
    stream_end = unpack_from("<H", reference, 22)[0] << 3
    check("P3/P4 temporary streams", p3 + stream_end - offset, p5)
    magic, length, crc, code, data, address = unpack_from("<6I", image, offset)
    expect("eight archive", magic, 0x36353249)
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
    for i, (pixels, count, table, size) in enumerate(fonts):
        if not count:
            expect("absent font stream", size, 0)
            continue
        check("font map", table+4, pixels)
        check("font plane", pixels+18*count, len(parts[5]))
        check("font stream", 10, size)
        plan = unpack_from("<H", image, stream)[0]
        check("glyph run table", plan+4, size)
        expect("glyph run alignment", plan % 4, 2)
        first = 0
        for pos in range(stream+2, stream+plan, 4):
            last, mode = unpack_from("<HH", image, pos)
            expect("glyph run bounds", first < last <= count, True)
            start, stop = pixels+18*first, pixels+18*last
            if mode >= 2:
                check("shared glyphs", mode-2+last-first, fonts[0][1] if i else 0)
                source = native + (mode-2)*18
                expect("shared bitmap", parts[5][start:stop] ==
                       parts[5][source:source+stop-start], True)
            elif mode:
                expect("blank top row", all(unpack_from("<H", parts[5], p)[0] & 2047 == 2047
                                             for p in range(start, stop, 18)), True)
            first = last
        expect("glyph coverage", first, count)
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
        check("Slot-2 work before raw cleanup", 0x02280000 + max(0x100, tail), 0x02280220)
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
    bios = (0x02100000, 0x0380E000) if compact else (p1, p2)
    if mode == "1" and image is not None:
        bios = (0x023FC000, 0x0380E000)
    expect("BIOS load addresses", boot_addresses(header), bios)
    if compact:
        expect("temporary streams", (p3, p5), (0x02362000, 0x0237E000))
        check("expanded P1-P5 before ARM7 tokens", 0x02120000 + sum(map(len, parts.values())), 0x02240000)
        check("ARM7 tokens before decoder", 0x02240000 + 2 * (p5 - p3), 0x02280000)
        check("P2 before ARM7 bootstrap", p2 + len(parts[2]), bios[1])
    if image is not None:
        if compact:
            check_compact(build, image, parts, p3, p5)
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
