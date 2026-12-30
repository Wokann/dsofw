"""Pack one unmodified master revision behind a self-contained recovery entry."""
from pathlib import Path
from struct import pack_into, unpack_from
import shutil
import subprocess
import sys
import zlib

SOURCE = Path(__file__).resolve().parent
SECONDARY = 0x1000


def check(ok, message):
    if not ok:
        raise SystemExit("failsafe: " + message)


def crc16(data):
    value = 0xffff
    for b in data:
        value ^= b
        for _ in range(8):
            value = (value >> 1) ^ (0xa001 if value & 1 else 0)
    return value


def compile_stage(cpu, folder, prefix, settings):
    stem = folder / ("stage%d" % cpu)
    elf = stem.with_suffix(".elf")
    arch = "arm7tdmi" if cpu == 7 else "arm946e-s"
    subprocess.run([
        prefix + "gcc", "-mcpu=" + arch, "-mthumb", "-Os", "-Wall", "-Wextra",
        "-ffreestanding", "-fno-strict-aliasing", "-nostdlib", "-I", folder,
        "-Wl,--defsym,SettingsOffset=%d" % settings,
        "-T", SOURCE / ("arm%d.ld" % cpu), SOURCE / "entry.s",
        SOURCE / ("recovery%d.s" % cpu), SOURCE / ("boot%d.c" % cpu),
        "-lgcc", "-o", elf,
    ], check=True)
    subprocess.run([prefix + "objcopy", "-O", "binary", elf, stem.with_suffix(".bin")], check=True)
    symbols = subprocess.check_output([prefix + "nm", "--defined-only", elf], text=True)
    entry = next(int(s.split()[0], 16) for s in symbols.splitlines() if s.endswith(" _start"))
    check(entry % 256 == 0, "unaligned BIOS entry")
    return entry


def build(revision, prefix, tool, crc_end, output):
    stock = Path("build") / revision
    dst = Path("build/failsafe") / revision
    dst.mkdir(parents=True, exist_ok=True)
    original = Path("official_" + revision + ".bin").read_bytes()
    expected = int(Path("official_" + revision + ".crc32").read_text().strip(), 0)
    check(zlib.crc32(original[:int(crc_end, 0)]) == expected, "retail reference CRC32")
    settings = len(original) - 0x200
    h = unpack_from("<20H", original)
    check(len(original) in (0x40000, 0x80000) and h[16] * 8 == settings, "settings offset")
    check(original[-0x600:] == b"\xff" * 0x600, "stock settings area not empty")
    check(h[10] & 0x1fff == 0xcb2 and h[7] == 0x4e00 and h[9] == 0x158, "unexpected RAM layout")
    first = min(h[0], h[1], h[11]) * 8  # P5 precedes P3 in v6 and v7.
    p1 = (stock / "p1.bin").read_bytes()
    p2 = (stock / "p2.bin").read_bytes()
    raw = p1 + p2
    check(crc16(raw) == h[3], "original boot CRC")
    compressor = zlib.compressobj(9, zlib.DEFLATED, -15, 9, zlib.Z_FIXED)
    stream = compressor.compress(raw) + compressor.flush()
    check(zlib.decompress(stream, -15) == raw, "secondary stream mismatch")
    padded = stream + bytes(-len(stream) % 4)
    check(SECONDARY + len(padded) <= first, "secondary stream overlaps stock data")

    # The first stage binds all offsets, lengths and CRCs. No secondary
    # header is needed to choose a slot or run the recovery code.
    # 一级内置长度、校验值和偏移，进入救砖时不依赖二级头。
    constants = dict(SECONDARY=SECONDARY, P1_BYTES=len(p1), P2_BYTES=len(p2),
                     STREAM_BYTES=len(stream), PACKED_BYTES=len(padded),
                     PACKED_CRC=crc16(padded), ORIGINAL_CRC=h[3])
    (dst / "image.h").write_text("".join("#define %s %du\n" % item for item in constants.items()),
                                 encoding="ascii")
    arm7 = compile_stage(7, dst, prefix, settings)
    arm9 = compile_stage(9, dst, prefix, settings)
    check(arm9 == 0x023fc000 and arm7 == 0x0380e000, "check bootstrap RAM allocation")

    # Only P2 placement is automatic. All other physical addresses stay fixed.
    # 只让一级 P2 自动排列，原版其余组件的物理起点均不变。
    layout = (Path("versions") / revision / "layout.ld").read_text(encoding="utf-8")
    lines = ["P2 auto" if line.startswith("P2 fixed ") else line for line in layout.splitlines()]
    (dst / "layout.ld").write_text("\n".join(lines) + "\n", encoding="utf-8")
    header = bytearray((stock / "h.bin").read_bytes())
    pack_into("<H", header, 14, (0x02800000 - arm9) >> 8)
    pack_into("<H", header, 18, (0x03810000 - arm7) >> 8)
    (dst / "h.bin").write_bytes(header)
    image = dst / "failsafe.bin"
    rsa = ["-rsa", stock / "rsa.bin"] if len(original) == 0x80000 else []
    subprocess.run([tool, "-c", image, "--layout", dst / "layout.ld", "-h", dst / "h.bin",
                    *rsa, "-s", "%dK" % (len(original) // 1024),
                    "-p1", "-comp", "-encrypt", dst / "stage9.bin",
                    "-p2", "-comp", "-encrypt", dst / "stage7.bin",
                    "-p3", "-comp", stock / "p3.bin", "-p4", "-comp", stock / "p4.bin",
                    "-p5", "-comp", stock / "p5.bin"], check=True)
    rom = bytearray(image.read_bytes())
    boot = unpack_from("<20H", rom)
    check(boot[6] == h[6] and boot[7] * 256 == 0x02800000 - arm9 and
          boot[9] * 256 == 0x03810000 - arm7, "bootstrap addresses")
    check(rom[:6] == original[:6] and rom[8:14] == original[8:14] and
          rom[20:h[6] * 16] == original[20:h[6] * 16], "header or signature changed")
    check(rom[first:] == original[first:], "P3/P4/P5 or settings changed")
    check(crc16((dst / "stage9.bin").read_bytes() + (dst / "stage7.bin").read_bytes()) == boot[3],
          "primary boot CRC")
    # Raw P2 export includes all padding through the next stock component.
    # Leave a full block before the payload and round-trip both boot images.
    # P2 原始导出会包含填充。二级数据前至少留一个完整块，再校验两段引导。
    check(boot[6] * 16 < boot[8] * 16 < SECONDARY, "bootstrap addresses overlap")
    check(rom[SECONDARY - 8:first] == b"\xff" * (first - SECONDARY + 8),
          "bootstrap exceeds the first sector")
    end7 = (len(rom[:first].rstrip(b"\xff")) + 7) & ~7
    rom[SECONDARY:SECONDARY + len(padded)] = padded
    image.write_bytes(rom)
    subprocess.run([tool, "-x", image, "-h", dst / "check.h.bin",
                    "-p1", "-decrypt", "-uncomp", dst / "start9.bin",
                    "-p2", "-decrypt", "-uncomp", dst / "start7.bin"], check=True)
    for cpu in (7, 9):
        check((dst / ("start%d.bin" % cpu)).read_bytes() ==
              (dst / ("stage%d.bin" % cpu)).read_bytes(), "bootstrap round trip")
    shutil.copyfile(image, output)
    print("failsafe %s: boot end %#x, secondary [%#x, %#x), stock tail %#x, settings %#x" %
          (revision, end7, SECONDARY, SECONDARY + len(padded), first, settings))


if __name__ == "__main__":
    build(*sys.argv[1:])
