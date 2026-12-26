#!/usr/bin/env python3
"""Show which file makes a linked main.elf drift away from the original.

    python tools/link_shift.py

Compares symbol addresses in build/S2UE41/main.elf with symbols.txt. Each line
is a place where the distance between the two changes, with the file that ends
there. The first line in a section is usually the real cause.
"""

import bisect
import re
import struct
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config/S2UE41"


def elf_symbols(path):
    d = path.read_bytes()
    shoff = struct.unpack(">I", d[32:36])[0]
    entsize, num = struct.unpack(">HH", d[46:50])
    sections = [struct.unpack(">10I", d[shoff + i * entsize :][:40]) for i in range(num)]
    out = {}
    for s in sections:
        if s[1] != 2:
            continue
        strs = sections[s[6]][4]
        for o in range(s[4], s[4] + s[5], 16):
            name, value, size, info, _, shndx = struct.unpack(">IIIBBH", d[o : o + 16])
            if name and info & 15 in (1, 2) and 0 < shndx < 0xFF00:
                text = d[strs + name : d.index(b"\0", strs + name)].decode("latin1")
                out.setdefault(text, []).append((value, size))
    return out


def main():
    built = elf_symbols(ROOT / "build/S2UE41/main.elf")
    units, current = {}, None
    for line in (CONFIG / "splits.txt").read_text().splitlines():
        if line and not line.startswith("\t"):
            current = line.split(":")[0]
        m = re.search(r"^\t(\S+)\s+start:0x(\w+) end:0x(\w+)", line)
        if m:
            units.setdefault(m[1], []).append((int(m[2], 16), int(m[3], 16), current))
    for v in units.values():
        v.sort()
    sections = {}
    for line in (CONFIG / "symbols.txt").read_text().splitlines():
        m = re.match(r"(\S+) = (\.?\w+):0x(\w+); // type:(\w+)", line)
        if m and m[4] != "label":
            sections.setdefault(m[2], []).append((int(m[3], 16), m[1]))
    clean = True
    for sec, rows in sections.items():
        shift, shown = 0, 0
        for addr, name in sorted(rows):
            hits = built.get(name)
            if not hits or len(hits) != 1:
                continue
            delta = hits[0][0] - addr
            if delta != shift:
                clean = False
                table = units.get(sec, [])
                k = bisect.bisect_left(table, (addr, 0, "")) - 1
                prev = table[k] if k >= 0 else (0, 0, "-")
                here = next((u for u in table if u[0] <= addr < u[1]), (0, 0, "undecompiled code"))
                if shown < 12:
                    print(f"{sec} {name} 0x{addr:08X}: {shift:+#x} -> {delta:+#x}  in {here[2]}, after {prev[2]} (ends 0x{prev[1]:08X})")
                shown += 1
                shift = delta
        if shown > 12:
            print(f"{sec}: {shown - 12} more")
    if clean:
        print("Every symbol is at its original address.")


if __name__ == "__main__":
    main()
