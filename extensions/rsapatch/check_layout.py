"""Validate both CPUs' linked ranges and the packed extend firmware."""
from pathlib import Path
from hashlib import sha256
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


RETAIL_RSA = {
    "ique_v1": "b3ede7387d5bb41a18691ee1c8af7a5e078e6772b141ee032f60727e8955021b",
    "ique_v2": "c31c9871c20f2c42de3090437ae95a1a46a250c016dde6dfdb734dd9577e83b5",
    "kor_v1": "ea4a6bb35d323eea2d88f020cce49e885e8418c333e1c9b4e18c88d3aa9c55a6",
}


def report_retail_rsa(build, image):
    # RSA patch does not require the retail signature. Report the block
    # comparison without rejecting an otherwise valid patched image.
    source = build / "rsa.bin"
    try:
        rsa = source.read_bytes()
    except OSError as error:
        print(f"RSA reference: WARNING ({error})")
        return
    digest = sha256(rsa).hexdigest()
    expected = RETAIL_RSA.get(build.name)
    if expected is None:
        print(f"RSA reference: WARNING (no retail digest for {build.name}; got {digest})")
    elif digest == expected:
        print(f"RSA reference: PASS ({digest})")
    else:
        print(f"RSA reference: WARNING (got {digest}, expected {expected})")
    if image[0x200:0x280] == rsa:
        print("RSA image block: PASS (matches input)")
    else:
        print("RSA image block: WARNING (differs from input)")


def check_image(image, parts, intl, build):
    capacity = 0x40000 if intl else 0x80000
    tail = capacity - 0x600
    expect("untouched settings", image[tail:] == b"\xff" * 0x600, True)
    expect("flash size", len(image), capacity)
    expect("settings", unpack_from("<H", image, 32)[0] << 3, capacity - 0x200)
    end = 0x200 if intl else 0x280
    sizes = []
    for i, field in enumerate((0, 2, 22), 3):
        start = unpack_from("<H", image, field)[0] << 3
        check(f"before P{i}", end, start)
        check(f"P{i} header", start + 12, tail)
        size = int.from_bytes(image[start:start+3], "little") >> 2
        check(f"P{i} stream header", 12, size)
        end = start + size
        check(f"P{i} before settings tail", end, tail)
        expect(f"P{i} decoded size", int.from_bytes(image[start+5:start+8], "big"), len(parts[i]))
        sizes.append((size + 7) & ~7)
    if not intl:
        report_retail_rsa(build, image)
    # P5 is consumed before P3 and P4 share the staging buffer.
    check("P3 + P4 staging", sizes[0] + sizes[1], 0x40000)
    check("P5 staging", sizes[2], 0x40000)


def main(build, image=None):
    intl = build.name.startswith("v")
    a, b = symbols(build, 9), symbols(build, 7)
    parts = {i: (build / f"p{i}.bin").read_bytes() for i in range(1, 6)}
    p1, p2 = a["Arm9ResetBootstrap"], b["Arm7ResetBootstrap"]
    p3, p4, p5 = a["UiImageStart"], b["WirelessImageStart"], a["ButtonLayouts"]
    expect("cold boot bases", (p1, p2), (0x02320000, 0x037FA800))
    # The ARM9 copy at 0x023fee00 must end before ARM7 clears 0x027ff000.
    check("ARM9 handoff copy", a["HandoffEnd"] - a["HandoffStart"], 0x200)
    header = image if image is not None else (build / "h.bin").read_bytes()
    boot = (p1, p2)
    expect("BIOS load addresses", boot_addresses(header), boot)
    if image is not None:
        check_image(image, parts, intl, build)
        return

    # CRT copies initialized data out of the temporary BSS area before clearing it.
    clear7 = b["Arm7BssEnd"] if intl else b["Arm7ResidentEnd"]
    for cpu, m, base, data, limit in ((9, a, p1, parts[1], p3), (7, b, p2, parts[2], clear7)):
        prefix = f"Arm{cpu}"
        lo, hi = m[prefix+"CopyTable"], m[prefix+"CopyTableEnd"]
        bss = m[prefix+"BssStart"]
        record = unpack_from("<5I", data, m[prefix+"CrtDataInitTable"] - base)
        expect(prefix+" CRT", record, (lo, hi, bss, bss, limit))
        check(prefix+" copy table", hi, base + len(data))
        load_limit = limit if intl or cpu == 9 else m["Extension7Start"]
        check(prefix+" load", base + len(data), load_limit)
        if (hi - lo) % 12 or hi <= lo:
            raise SystemExit(prefix+" invalid CRT record count")
        expect(prefix+" copy source end", bss + sum(unpack_from("<I", data, x - base + 4)[0]
               for x in range(lo, hi, 12)), lo)
        if not intl:
            start, size, zero, end = (m[f"Extension{cpu}" + suffix]
                                      for suffix in ("Start", "Bytes", "Zero", "End"))
            expect(prefix+" extension record", unpack_from("<3I", data, hi - base - 12),
                   (start, size, zero))
            expect(prefix+" extension end", start + size + zero, end)
            expect(prefix+" extension BSS", m[f"Extension{cpu}Bss"], start + size)
            expect(prefix+" extension alignment", (start | size | end) & 31, 0)
            # Each fixed ABI entry must point to a Thumb function in the copied region.
            # 固定接口的目标必须落在已搬移的 Thumb 代码内。
            for name, address in m.items():
                if name.startswith("Extend") and name[6:] in m and start <= address < start + size:
                    slot = m[name[6:]] - base
                    expect(name, unpack_from("<HHI", data, slot), (0x4b00, 0x4718, address | 1))
            check(prefix+" resident BSS", limit, start)
            check(prefix+" extension", end, 0x023F8000 if cpu == 9 else b["PxiStart"])

    check("shared ARM7 WRAM", b["SharedWramEnd"], p2)
    check("private ARM7 heap", b["Arm7BssEnd"], b["PxiStart"])
    check("PXI", b["PxiStart"] + b["PxiInitSize"] + 4, b["Arm7ResetStart"])
    # The reset stub runs below the original system stack during handoff.
    reset_end = b["Arm7ResetStart"] + b["Arm7ResetSize"]
    check("ARM7 reset before system stack", reset_end, 0x0380F980)
    check("P2 before BIOS scratch", p2 + len(parts[2]), 0x0380FBE0)
    ui = a["UiBootZeroStart"]
    ui_end = ui + a["UiBootZeroBytes"]
    decoded = a["P345DecodeWorkspaceEnd"]
    if intl:
        # P3 and P5 own their respective BSS. v1/v2 use the C decoder.
        # 国际版解压表在 P5 后，v1 和 v2 使用 C 版解压器。
        expect("UI BSS base", ui, p3 + len(parts[3]))
        check("UI BSS before P5", ui_end, p5)
        check("P5 before decoder", p5 + len(parts[5]), a["ResourceWorkSpace"])
        check("decoder workspace", a["P345DistanceOneChildren"] + 0x4000, decoded)
        check("decoder before BIOS mirror", decoded, 0x023F8000)
    else:
        check("UI BSS base", 0x02280000, ui)
        check("UI BSS", ui_end, 0x022C0000)
        check("decoder base", 0x02280000, a["P345DecodeWorkspace"])
        check("decoder before staging", a["P345DistanceOneChildren"] + 0x4000, 0x022C0000)
        expect("P5 reverse base", decoded - len(parts[5]), p5)
    check("staging before P4", 0x02300000, p4)
    expect("P4 end", p4 + len(parts[4]), b["ServiceBssStart"])
    if intl:
        work, size = a["Arm9WorkStart"], a["Arm9WorkBytes"]
        expect("work base", work, a["SignatureHeap"])
        expect("work alignment", (work | size) & 31, 0)
        check("P4 BSS", b["ServiceBssStart"] + b["ServiceBssBytes"], work)
        check("ARM9 work before P1", work + size, p1)
        expect("work clear record", unpack_from("<3I", parts[1], a["Arm9CopyTableEnd"] - p1 - 12),
               (work, 0, size))
    else:
        check("P4 BSS before P1", b["ServiceBssStart"] + b["ServiceBssBytes"], p1)
        expect("ARM7 heap after extension", b["Arm7BssEnd"], b["Extension7End"])
        expect("ARM9 arena before extension", a["Arm9ResourceLimit"], a["Extension9Start"])

    entries = unpack_from("<3I", parts[1], a["UiEntrypoints"] - p1)
    for name, entry in zip(("RunPictoChat", "RunDownloadScreen", "FirmwareUiEntry"), entries):
        expect(name, entry, a[name] | 1)
        check(name, p3, a[name])
        check(name, a[name] + 2, p3 + len(parts[3]))
    check("BIOS9 mirror boundary", a["Arm9ResourceLimit"], 0x023F8000)
    for name, end, limit in (("P1", a["Arm9ResidentEnd"], p3),
                             ("P3", p3 + len(parts[3]), p5),
                             ("P5", p5 + len(parts[5]), a["Arm9ResourceLimit"])):
        check(name, end, limit)
        print(f"{name} end {end:#010x}, free {limit-end:#x} bytes")


if __name__ == "__main__":
    main(Path(sys.argv[1]), Path(sys.argv[2]).read_bytes() if len(sys.argv) > 2 else None)
