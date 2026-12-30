"""Pack an extended image with a compact or recovery bootstrap."""
from pathlib import Path
from struct import pack_into, unpack_from
import subprocess
import sys
import zlib

SOURCE = Path(__file__).resolve().parent
RECOVERY = SOURCE / "failsafe"


def check(ok, message):
    if not ok:
        raise SystemExit("compact: " + message)


def crc16(data):
    value = 0xffff
    for b in data:
        value ^= b
        for _ in range(8):
            value = (value >> 1) ^ (0xa001 if value & 1 else 0)
    return value


def compile_stage(cpu, folder, prefix, recovery, capacity):
    stem = folder / ("stage%d" % cpu)
    elf = stem.with_suffix(".elf")
    arch = "arm7tdmi" if cpu == 7 else "arm946e-s"
    code = RECOVERY if recovery else SOURCE
    extra = []
    if recovery:
        extra = ["-DDYNAMIC_BOOT=1", "-Wl,--defsym,SettingsOffset=%d" % (capacity - 0x200),
                 code / ("recovery%d.s" % cpu)]
    subprocess.run([
        prefix + "gcc", "-mcpu=" + arch, "-mthumb", "-Os", "-Wall", "-Wextra",
        "-ffreestanding", "-fno-strict-aliasing", "-nostdlib", "-I", folder,
        "-T", code / ("arm%d.ld" % cpu), code / "entry.s",
        *extra, code / ("boot%d.c" % cpu),
        "-lgcc", "-o", elf,
    ], check=True)
    subprocess.run([prefix + "objcopy", "-O", "binary", elf, stem.with_suffix(".bin")], check=True)
    symbols = subprocess.check_output([prefix + "nm", "--defined-only", elf], text=True)
    entry = next(int(s.split()[0], 16) for s in symbols.splitlines() if s.endswith(" _start"))
    check(entry % 256 == 0, "unaligned BIOS entry")
    return entry


def build(folder, tool, prefix, output, failsafe):
    stock = Path(folder)
    recovery = bool(int(failsafe))
    intl = stock.name.startswith("v")
    capacity = 0x40000 if intl else 0x80000
    tail = capacity - 0x600
    dst = stock / ("recovery" if recovery else "compact")
    dst.mkdir(parents=True, exist_ok=True)
    p1 = (stock / "p1.bin").read_bytes()
    p2 = (stock / "p2.bin").read_bytes()
    raw = p1 + p2
    # eight_256 uses compact.mk. Only the 512 KiB eight recovery build comes here.
    # 八语 512 KiB 版直接存放原始程序，256 KiB 版由 compact.mk 独立打包。
    direct = recovery and stock.name == "eight" and capacity == 0x80000
    if direct:
        stream = raw
    else:
        encoder = zlib.compressobj(9, zlib.DEFLATED, -15)
        stream = encoder.compress(raw) + encoder.flush()
        check(zlib.decompress(stream, -15) == raw, "programs did not round trip")
    padded = stream + bytes(-len(stream) % 8)
    # The stream ends immediately before the Wi-Fi profiles.
    # 紧贴 Wi-Fi 设置区之前存放，不改变原版资源的读法。
    offset = tail - len(padded)
    constants = dict(SECONDARY=offset, P1_BYTES=len(p1), P2_BYTES=len(p2),
                     ORIGINAL_CRC=crc16(raw))
    if direct:
        # Alignment padding is outside the read and the joint P1/P2 CRC.
        constants.update(RAW_SECONDARY=1, PACKED_BYTES=len(raw))
    else:
        constants.update(STREAM_BYTES=len(stream), PACKED_BYTES=len(padded),
                         PACKED_CRC=crc16(padded))
    # Both cores use the same scratch window above the BIOS cartridge copy.
    # Larger images can reuse only bytes the decoder has already consumed.
    if direct or len(raw) > 0x20000 or len(padded) > 0x17000:
        check(max(len(raw), len(padded)) <= 0x37000, "boot workspace overflow")
        constants["SHARED_SCRATCH"] = 1
    (dst / "image.h").write_text("".join("#define %s %du\n" % item for item in constants.items()),
                                 encoding="ascii")
    arm7 = compile_stage(7, dst, prefix, recovery, capacity)
    arm9 = compile_stage(9, dst, prefix, recovery, capacity)
    header = bytearray((stock / "h.bin").read_bytes())
    pack_into("<H", header, 14, (0x02800000 - arm9) >> 8)
    pack_into("<H", header, 18, (0x03810000 - arm7) >> 8)
    (dst / "h.bin").write_bytes(header)
    image = dst / "staged.bin"
    region = [] if intl else ["-rsa", stock / "rsa.bin"]
    compression = ["-flashme"] if intl else []
    p1_offset = "0x200" if intl else "0x280"
    check((arm7, arm9) == (0x0380E000, 0x023FC000), "bootstrap RAM allocation")
    subprocess.run([tool, "-c", image, "--layout", "layout_auto.ld", "-h", dst / "h.bin",
                    *region, "-s", "%dK" % (capacity // 1024), "-p1", "-comp", "-encrypt", "--offset", p1_offset, dst / "stage9.bin",
                    "-p2", "-comp", "-encrypt", dst / "stage7.bin",
                    "-p3", "-comp", *compression, stock / "p3.bin",
                    "-p4", "-comp", *compression, stock / "p4.bin",
                    "-p5", "-comp", *compression, stock / "p5.bin"], check=True)
    rom = bytearray(image.read_bytes())
    boot = unpack_from("<20H", rom)
    check(boot[6] * 16 < boot[8] * 16 < boot[0] * 8, "stage placement")
    if recovery:
        check(boot[0] * 8 <= 0x1000, "recovery bootstrap exceeds the first 4 KiB")
    check(boot[16] * 8 == capacity - 0x200, "settings offset")
    check(crc16((dst / "stage9.bin").read_bytes() + (dst / "stage7.bin").read_bytes()) == boot[3],
          "bootstrap CRC mismatch")
    last = boot[11] * 8
    size = int.from_bytes(rom[last:last+3], "little") >> 2
    check(last + ((size + 7) & ~7) <= offset, "program overlaps P5")
    check(rom[offset:tail] == b"\xff" * len(padded), "program overlaps resources")
    check(rom[-0x600:] == b"\xff" * 0x600, "settings overlap")
    rom[offset:tail] = padded
    image.write_bytes(rom)
    subprocess.run([tool, "-x", image, "-h", dst / "check.h.bin",
                    "-p1", "-decrypt", "-uncomp", dst / "start9.bin",
                    "-p2", "-decrypt", "-uncomp", dst / "start7.bin"], check=True)
    for cpu in (7, 9):
        check((dst / ("start%d.bin" % cpu)).read_bytes() ==
              (dst / ("stage%d.bin" % cpu)).read_bytes(), "bootstrap round trip")
    Path(output).write_bytes(rom)


if __name__ == "__main__":
    build(*sys.argv[1:])
