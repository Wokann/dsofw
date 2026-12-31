"""Extend only the resident sections of the selected retail linker scripts."""
from pathlib import Path
import re
import sys


def after(text, anchor, lines):
    if text.count(anchor) != 1:
        raise ValueError("Missing or ambiguous linker anchor: " + anchor)
    return text.replace(anchor, anchor + "\n        " + "\n        ".join(lines))


def international9(text):
    # International firmware places UI BSS after P3 and decoder tables after P5.
    # 国际版的 UI 和解压工作区分别跟随 P3、P5，不能套用韩版的倒推方式。
    text = re.sub(r"p3 +: ORIGIN = 0x\w+", "p3     : ORIGIN = 0x02360000", text)
    text = re.sub(r"p5 +: ORIGIN = 0x\w+", "p5     : ORIGIN = 0x023B0000", text)
    text = text.replace("    p1     :", "    work   : ORIGIN = 0x02314000 >> p1.bin\n    p1     :")
    text = text.replace("SECTIONS\n{", "SECTIONS\n{\n    Arm9ResourceLimit = 0x023F8000;")
    text = after(text, "rtc.o(.bss)", ["Arm9ResidentEnd = .;"])
    for section in ("text", "data", "bss"):
        anchor = "analog_clock" if section == "data" else "boot_menu"
        text = after(text, f"{anchor}.o(.{section})",
                     [f"{unit}.o(.{section})" for unit in ("menu_cards", "menu_slot1", "menu_slot2", "legacy_slot1")
                      if unit != "legacy_slot1" or section != "data"])
    text = text.replace("        signature_heap.o(.bss)\n", "")
    return text.rstrip().rsplit("}", 1)[0] + """
    .bss :
    {
        Arm9WorkStart = .;
        signature_heap.o(.bss)
        Arm9WorkBytes = . - Arm9WorkStart;
    } > work
}
"""


def resident(script, cpu):
    """Keep every original P3/P4 dependency at its published address."""
    if cpu == 9:
        moved = ["main", "boot_menu", "boot_setup", "lid", "menu_draw", "slot2", "slot1", "boot_info", "boot_launch", "handoff", "power"]
        extra = ["menu_cards", "menu_slot1", "menu_slot2", "legacy_slot1"]
        base = "0x023E0000"
        marker = "    .copy9 :"
        copy = "SIZEOF(.dtcm)"
    else:
        moved = ["boot_reset", "boot_control", "boot_transfer", "card_transfer", "pmic"]
        extra = ["legacy_card"]
        base = "0x03809800"
        marker = "    .copy7 :"
        copy = "Arm7ResetSize"
    script = script.replace("MEMORY\n{", f"MEMORY\n{{\n    ext : ORIGIN = {base} >> p{1 if cpu == 9 else 2}.bin")
    # Replace expanded objects by their original-size ABI slots.
    # 用原尺寸接口占位，保持被 P3/P4 引用的函数和静态数据地址不动。
    for name in moved:
        original = f" {name}.o(.text)"
        if script.count(original) != 1:
            if name == "card_transfer" and not script.count(original):
                continue
            raise ValueError("Missing or ambiguous resident section: " + name)
        script = script.replace(original, f" abi{cpu}.o(.abi_{name})")
    code = [name + ".o(.text)" for name in moved + extra]
    zeros = [name + ".o(.bss)" for name in extra if name != "menu_cards"]
    if cpu == 9:
        code.extend(name + ".o(.data)" for name in extra)
        script = after(script, "rtc.o(.bss)", ["Arm9ResidentEnd = .;"])
        script = script.replace("SECTIONS\n{", f"SECTIONS\n{{\n    Arm9ResourceLimit = {base};")
        script = script.replace("slot1.o(.bss)", "abi9.o(.bss)")
        zeros.append("slot1.o(.bss)")
    else:
        script = script.replace("Arm7BssEnd = .;", "Arm7ResidentEnd = .;")
        script = script.replace("card_transfer.o(.bss)", "abi7.o(.bss)")
        code.append("card_transfer.o(.rodata)")
        zeros.append("card_transfer.o(.bss)")
    if script.count(marker) != 1 or script.count(f"+ {copy};") != 1:
        raise ValueError("Unsupported CRT layout")
    script = script.replace(f"+ {copy};", f"+ {copy} + Extension{cpu}Bytes;")
    block = [f"    .ext{cpu} :", "    {", f"        Extension{cpu}Start = .;"]
    block.extend("        " + line for line in code)
    block.extend(["        . = ALIGN(32);", "    } > ext",
                  f"    Extension{cpu}Bytes = SIZEOF(.ext{cpu});",
                  "    .bss :", "    {", f"        Extension{cpu}Bss = .;"])
    block.extend("        " + line for line in zeros)
    block.extend(["        . = ALIGN(32);", f"        Extension{cpu}End = .;",
                  f"        Extension{cpu}Zero = . - Extension{cpu}Bss;", "    } >> ext"])
    if cpu == 7:
        block.append("    Arm7BssEnd = Extension7End;")
    return script.replace(marker, "\n".join(block) + "\n" + marker)


source, output = map(Path, sys.argv[1:3])
script = source.read_text(encoding="utf-8")
cpu = int(source.stem[-1])
script = re.sub(r"(?m)\b(?:[\w.-]+/)+([\w.-]+\.o)\(", r"\1(", script)
if sys.argv[3] != "INTL":
    script = resident(script, cpu)
elif cpu == 9:
    script = international9(script)
else:
    for section in ("text", "rodata", "bss"):
        anchor = "arm7_boot" if section == "rodata" else "boot_control"
        script = after(script, f"{anchor}.o(.{section})", [f"card_transfer.o(.{section})"])
    for section in ("text", "bss"):
        script = after(script, f"boot_control.o(.{section})", [f"legacy_card.o(.{section})"])
output.write_text(script, encoding="utf-8")
