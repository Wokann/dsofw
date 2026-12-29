"""Validate both CPUs' linked ranges and the packed eight-language firmware."""
from pathlib import Path
import re
from struct import unpack_from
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


def check_image(image, parts):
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


def main(build, image=None):
    a, b = symbols(build, 9), symbols(build, 7)
    parts = {i: (build / f"p{i}.bin").read_bytes() for i in range(1, 6)}
    p1, p2 = a["Arm9ResetBootstrap"], b["Arm7ResetBootstrap"]
    p3, p4, p5 = a["UiImageStart"], b["WirelessImageStart"], a["ButtonLayouts"]
    expect("cold boot bases", (p1, p2), (0x02320000, 0x037FA800))
    # The ARM9 copy at 0x023fee00 must end before ARM7 clears 0x027ff000.
    check("ARM9 handoff copy", a["HandoffEnd"] - a["HandoffStart"], 0x200)
    header = image if image is not None else (build / "h.bin").read_bytes()
    expect("BIOS load addresses", boot_addresses(header), (p1, p2))
    if image is not None:
        check_image(image, parts)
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
    main(Path(sys.argv[1]), Path(sys.argv[2]).read_bytes() if len(sys.argv) > 2 else None)
