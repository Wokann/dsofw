"""Fit the international profile in 256 KiB without moving the settings tail."""
from pathlib import Path
from struct import pack_into, unpack_from
import subprocess
import sys
import zlib

SOURCE = Path(__file__).resolve().parent
SETTINGS = 0x3FA00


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


def compile_stage(cpu, folder, prefix):
    stem = folder / ("stage%d" % cpu)
    elf = stem.with_suffix(".elf")
    arch = "arm7tdmi" if cpu == 7 else "arm946e-s"
    subprocess.run([
        prefix + "gcc", "-mcpu=" + arch, "-mthumb", "-Os", "-Wall", "-Wextra",
        "-ffreestanding", "-fno-strict-aliasing", "-nostdlib", "-I", folder,
        "-T", SOURCE / ("arm%d.ld" % cpu), SOURCE / "entry.s",
        SOURCE / ("boot%d.c" % cpu),
        "-lgcc", "-o", elf,
    ], check=True)
    subprocess.run([prefix + "objcopy", "-O", "binary", elf, stem.with_suffix(".bin")], check=True)
    symbols = subprocess.check_output([prefix + "nm", "--defined-only", elf], text=True)
    entry = next(int(s.split()[0], 16) for s in symbols.splitlines() if s.endswith(" _start"))
    check(entry % 256 == 0, "unaligned BIOS entry")
    return entry


def build(folder, tool, prefix, output):
    stock = Path(folder)
    dst = stock / "compact"
    dst.mkdir(parents=True, exist_ok=True)
    raw = (stock / "p1.bin").read_bytes() + (stock / "p2.bin").read_bytes()
    encoder = zlib.compressobj(9, zlib.DEFLATED, -15)
    stream = encoder.compress(raw) + encoder.flush()
    check(zlib.decompress(stream, -15) == raw, "programs did not round trip")
    padded = stream + bytes(-len(stream) % 8)
    # The stream ends immediately before the Wi-Fi profiles.
    # 紧贴 Wi-Fi 设置区之前存放，不改变原版资源的读法。
    offset = SETTINGS - len(padded)
    constants = dict(SECONDARY=offset, P1_BYTES=(stock / "p1.bin").stat().st_size,
                     P2_BYTES=(stock / "p2.bin").stat().st_size, STREAM_BYTES=len(stream),
                     PACKED_BYTES=len(padded), PACKED_CRC=crc16(padded), ORIGINAL_CRC=crc16(raw))
    (dst / "image.h").write_text("".join("#define %s %du\n" % item for item in constants.items()),
                                 encoding="ascii")
    arm7 = compile_stage(7, dst, prefix)
    arm9 = compile_stage(9, dst, prefix)
    header = bytearray((stock / "h.bin").read_bytes())
    pack_into("<H", header, 14, (0x02800000 - arm9) >> 8)
    pack_into("<H", header, 18, (0x03810000 - arm7) >> 8)
    (dst / "h.bin").write_bytes(header)
    image = dst / "staged.bin"
    subprocess.run([tool, "-c", image, "--layout", "layout_auto.ld", "-h", dst / "h.bin",
                    "-s", "256K", "-p1", "-comp", "-encrypt", "--offset", "0x200", dst / "stage9.bin",
                    "-p2", "-comp", "-encrypt", dst / "stage7.bin",
                    "-p3", "-comp", "-flashme", stock / "p3.bin",
                    "-p4", "-comp", "-flashme", stock / "p4.bin",
                    "-p5", "-comp", "-flashme", stock / "p5.bin"], check=True)
    rom = bytearray(image.read_bytes())
    boot = unpack_from("<20H", rom)
    check(boot[6] * 16 < boot[8] * 16 < boot[0] * 8, "stage placement")
    last = boot[11] * 8
    size = int.from_bytes(rom[last:last+3], "little") >> 2
    check(last + ((size + 7) & ~7) <= offset, "program overlaps P5")
    check(rom[offset:SETTINGS] == b"\xff" * len(padded), "program overlaps resources")
    check(rom[-0x600:] == b"\xff" * 0x600, "settings overlap")
    rom[offset:SETTINGS] = padded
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
