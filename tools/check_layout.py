"""Validate both CPUs' linked ranges and the packed retail firmware with optional features."""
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


# Hash the original signature and both aligned streams as staged by ARM7.
# 逐版本固定原版签名和 ARM7 实际暂存的两个对齐压缩流。
RETAIL = {
    "ique_v1": "814dbcebd5b5bedc706f395c9d451d7b780f878d1b6a8d684ace26b837ef6b50",
    "ique_v2": "d2c8c89e6c1c7e439d9dbf36d46719a14973be1f21886ff03c048f9f8f82a78f",
    "kor_v1": "7ee9f550930a59c3852a6eccd8c06da7d60872a7cfcbee3a681b318a815a06a1",
}


def check_image(image, parts, intl, base, rsapatch):
    protected = image[0x200:0x280]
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
        if not intl and i in (3, 4):
            protected += image[start:start + sizes[-1]]
    if not intl:
        digest = sha256(protected).hexdigest()
        if rsapatch:
            result = "PASS" if digest == RETAIL[base] else f"WARNING (got {digest}, expected {RETAIL[base]})"
            print(f"retail signature and staged P3/P4: {result}")
        else:
            expect("retail signature and staged P3/P4", digest, RETAIL[base])
    # P5 is consumed before P3 and P4 share the staging buffer.
    check("P3 + P4 staging", sizes[0] + sizes[1], 0x40000)
    check("P5 staging", sizes[2], 0x40000)


def main(build, hotplug, passme, rsapatch, staged, image=None):
    intl = build.name.startswith("v")
    a, b = symbols(build, 9), symbols(build, 7)
    parts = {i: (build / f"p{i}.bin").read_bytes() for i in range(1, 6)}
    p1, p2 = a["Arm9ResetBootstrap"], b["Arm7ResetBootstrap"]
    p3, p4, p5 = a["UiImageStart"], b["WirelessImageStart"], a["ButtonLayouts"]
    expect("cold boot bases", (p1, p2), (0x02320000, 0x037FA800))
    if hotplug:
        check("menu card mailbox base", p1 if intl else a["Extension9Bss"], a["MenuCardBuffer"])
        check("menu card mailbox end", a["MenuCardBuffer"] + 0x23c, p3 if intl else a["Extension9End"])
    if passme:
        tail = a["Slot2TailEnd"] - a["Slot2TailStart"]
        if tail <= 0 or tail % 4:
            raise SystemExit("Invalid Slot-2 ARM9 tail length")
        check("Slot-2 work before raw cleanup", 0x02280000 + max(0x100, tail), 0x02280220)
        if not intl:
            expect("Slot-2 raw cleanup base", min(a["UiBootZeroStart"], a["P345DecodeWorkspace"]),
                   0x02280220)
        # Phase E clears both sides of the ARM9 running code in 32-byte blocks.
        keep_lo = a["ClearArm9Tcm"] & ~31
        keep_hi = (a["Slot2TailEnd"] + 31) & ~31
        check("Slot-2 lower clear", 0x02300000, keep_lo)
        check("Slot-2 ARM9 entry after lower clear", keep_lo, a["Slot2EnterArm9"])
        check("Slot-2 ARM9 entry before tail", a["Slot2EnterArm9"], a["Slot2TailStart"])
        check("Slot-2 upper clear", keep_hi, 0x023FF000)
        check("Slot-2 ARM9 tail", a["Slot2TailEnd"],
              p1 + len(parts[1]) if intl else a["Extension9Bss"])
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
    # The ARM9 copy at 0x023fee00 must end before ARM7 clears 0x027ff000.
    check("ARM9 handoff copy", a["HandoffEnd"] - a["HandoffStart"], 0x200)
    header = image if image is not None else (build / "h.bin").read_bytes()
    boot = (p1, p2)
    if image is not None and staged:
        boot = (0x023FC000, 0x0380E000)
    expect("BIOS load addresses", boot_addresses(header), boot)
    if image is not None:
        check_image(image, parts, intl, build.name, rsapatch)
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
    hotplug, passme, _, rsapatch, staged = map(int, sys.argv[2:7])
    main(Path(sys.argv[1]), hotplug, passme, rsapatch, staged,
         Path(sys.argv[7]).read_bytes() if len(sys.argv) > 7 else None)
