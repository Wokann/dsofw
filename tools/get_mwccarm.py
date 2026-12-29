"""Install both Nintendo DS Metrowerks ARM 1.2 toolchains from mwccarm.zip."""

import argparse
import hashlib
import io
from pathlib import Path
from urllib.request import urlopen
from zipfile import BadZipFile, ZipFile


URL = "https://decomp.aetias.com/files/mwccarm.zip"
ROOT = Path(__file__).resolve().parent / "mwccarm/1.2"
COMPILERS = {
    "b56": "ecdc6da1d8671ade95fa33fb28474a5cd4d8f45dc0fbf1138676753b357d5b80",
    "base": "87b4f748825ded418355e4ae35e032ce8b27c083cc4c60598ce2a75d346e4399",  # b72
}
INCBIN_SHA256 = "07fc8ecca02fd2d2a693c218cde82c7f3b7554aef45691adc26e10481f3786e9"
COMMON = {
    "mwasmarm.exe": "594267b3567c1ea9945abac5a752697a262adec3259e4bad35aecd9c724e908a",
    "mwldarm.exe": "2fcfacd7b33f364affb99f6dcdc541c65c70c866bec2dfcded6084709a4429a3",
    "ELFIO.dll": "25c6e63e127cc6461fee88eb08c189a09ed698ed7e86e7e76831914ca8eec4d2",
    "MSL_All-DLL80_x86.dll": "11a6d47c8d076eb6eee9a21573e49d371886a5d4ac00ee3619ff0b0e25c45af1",
    "lmgr8c.dll": "9fe9d8939383ffec02752b86f7b18b8005426bac021c9066e64a5c220ed863b0",
}


def checked(data, digest, name):
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f"SHA-256 mismatch for {name}")
    return data


def install(archive):
    pending = {}
    missing = {}
    for version, digest in COMPILERS.items():
        for name, expected in {**COMMON, "mwccarm.exe": digest}.items():
            path = ROOT / version / name
            if not path.is_file() or hashlib.sha256(path.read_bytes()).hexdigest() != expected:
                missing[path] = expected

    if missing:
        if archive is None:
            print(f"Downloading {URL}", flush=True)
            with urlopen(URL, timeout=60) as response:
                archive = io.BytesIO(response.read())
        with ZipFile(archive) as package:
            for path, expected in missing.items():
                member = "mwccarm/1.2/" + path.relative_to(ROOT).as_posix()
                pending[path] = checked(package.read(member), expected, member)

    # pret's line ending and .incbin fixes apply to both copies of MWASM b19.
    # https://github.com/pret/pokediamond/blob/master/tools/mwasmarm_patcher/mwasmarm_patcher.c
    for version in COMPILERS:
        assembler = ROOT / version / "mwasmarm.exe"
        fixed = bytearray(pending[assembler] if assembler in pending else assembler.read_bytes())
        fixed[0x57614] = 0x05
        fixed[0xD47] = 0x8D
        target = assembler.with_name("mwasmarm-incbin.exe")
        checked(fixed, INCBIN_SHA256, target)
        if not target.is_file() or target.read_bytes() != fixed:
            pending[target] = fixed

    for path, data in pending.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
    print(f"MWCC b56 and b72 ready in {ROOT}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--archive", type=Path, help="use an existing mwccarm.zip offline")
    try:
        install(parser.parse_args().archive)
    except (OSError, BadZipFile, KeyError, ValueError) as error:
        raise SystemExit(f"Failed to install MWCC ARM: {error}") from error
