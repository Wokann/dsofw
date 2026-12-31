"""Extend only the resident sections of the selected retail linker scripts."""
from pathlib import Path
import re
import sys


def after(text, anchor, lines):
    if text.count(anchor) != 1:
        raise ValueError("Missing or ambiguous linker anchor: " + anchor)
    return text.replace(anchor, anchor + "\n        " + "\n        ".join(lines))


def menu_objects(text):
    for section in ("text", "data", "bss"):
        anchor = "analog_clock" if section == "data" else "boot_menu"
        text = after(text, f"{anchor}.o(.{section})",
                     [f"{unit}.o(.{section})" for unit in extra9
                      if unit not in ("slot2_nds", "legacy_slot1") or section != "data"])
    return text


def international9(text):
    # International firmware places UI BSS after P3 and decoder tables after P5.
    # 国际版的 UI 和解压工作区分别跟随 P3、P5，不能套用韩版的倒推方式。
    text = re.sub(r"p3 +: ORIGIN = 0x\w+", "p3     : ORIGIN = 0x02360000", text)
    text = re.sub(r"p5 +: ORIGIN = 0x\w+", "p5     : ORIGIN = 0x023B0000", text)
    text = text.replace("    p1     :", "    work   : ORIGIN = 0x02314000 >> p1.bin\n    p1     :")
    text = text.replace("SECTIONS\n{", "SECTIONS\n{\n    Arm9ResourceLimit = 0x023F8000;")
    text = after(text, "rtc.o(.bss)", ["Arm9ResidentEnd = .;"])
    text = menu_objects(text)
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
        moved = ["main", "boot_menu"]
        if hotplug:
            moved += ["boot_setup", "lid"]
        if hotplug or backlight or passme:
            moved += ["menu_draw"]
        if hotplug or passme:
            moved += ["slot2"]
        if hotplug:
            moved += ["slot1"]
        if hotplug or backlight or rsapatch:
            moved += ["boot_info"]
        if hotplug or passme:
            moved += ["boot_launch"]
        if passme:
            moved += ["handoff"]
        if backlight:
            moved += ["power"]
        extra = extra9
        base = "0x023E0000"
        marker = "    .copy9 :"
        copy = "SIZEOF(.dtcm)"
    else:
        moved = (["boot_reset"] if passme else []) + ["boot_control"]
        if hotplug:
            moved += ["boot_transfer", "card_transfer"]
        extra = ["legacy_card"] if passme else []
        base = "0x03809000"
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
        # Optional menu objects can contain initialized data referenced by
        # their relocated code; copy it with the extension text.
        code.extend(name + ".o(.data)" for name in extra)
        script = after(script, "rtc.o(.bss)", ["Arm9ResidentEnd = .;"])
        script = script.replace("SECTIONS\n{", f"SECTIONS\n{{\n    Arm9ResourceLimit = {base};")
        if hotplug:
            script = script.replace("slot1.o(.bss)", "abi9.o(.bss)")
            zeros.append("slot1.o(.bss)")
        if passme:
            script = script.replace("message_tables.o(.data)", "abi9.o(.abi_messages)")
            code.append("message_tables.o(.data)")
    else:
        script = script.replace("Arm7BssEnd = .;", "Arm7ResidentEnd = .;")
        if hotplug:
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
region, revision = sys.argv[3:5]
hotplug, passme, backlight, rsapatch = map(int, sys.argv[5:9])
extra9 = []
if hotplug or passme:
    extra9.append("menu_cards")
    if hotplug:
        extra9.append("menu_slot1")
    extra9.append("menu_slot2")
    if passme:
        extra9.extend(("slot2_nds", "legacy_slot1"))
if revision == "eight":
    if cpu == 9:
        script = menu_objects(script)
    elif hotplug:
        script = after(script, "arm7_boot.o(.rodata)", ["card_transfer.o(.rodata)"])
elif region != "INTL":
    script = resident(script, cpu)
elif cpu == 9:
    script = international9(script)
elif hotplug:
    for section in ("text", "rodata", "bss"):
        anchor = "arm7_boot" if section == "rodata" else "boot_control"
        script = after(script, f"{anchor}.o(.{section})", [f"card_transfer.o(.{section})"])
if cpu == 7 and passme and (revision == "eight" or region == "INTL"):
    for section in ("text", "bss"):
        script = after(script, f"boot_control.o(.{section})", [f"legacy_card.o(.{section})"])
output.write_text(script, encoding="utf-8")
