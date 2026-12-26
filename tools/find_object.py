#!/usr/bin/env python3
"""Find where compiled functions sit in the original main.dol.

Compile a library file, then run:
    python tools/find_object.py orig/S2UE41/sys/main.dol path/to/file.o [...]

Each function in the object is compared with the original code. Bits that the
linker fills in (relocations) are ignored. "exact" means every other bit agrees.
"""

import argparse
import struct
from pathlib import Path

R_ADDR32, R_LO, R_HI, R_HA, R_ADDR24, R_REL24, R_REL14, R_SDA21 = 1, 4, 5, 6, 2, 10, 11, 109


def dol_code(path):
    data = Path(path).read_bytes()
    offs = struct.unpack(">18I", data[:72])
    addrs = struct.unpack(">18I", data[72:144])
    sizes = struct.unpack(">18I", data[144:216])
    return [(addrs[i], data[offs[i] : offs[i] + sizes[i]]) for i in range(7) if sizes[i]]


def obj_functions(path):
    """Yield (name, code, mask) for each function, in section order."""
    d = Path(path).read_bytes()
    shoff = struct.unpack(">I", d[32:36])[0]
    shentsize, shnum = struct.unpack(">HH", d[46:50])
    sections = [struct.unpack(">10I", d[shoff + i * shentsize :][:40]) for i in range(shnum)]
    relocs = {}
    for s in sections:
        if s[1] == 4:  # SHT_RELA
            for o in range(s[4], s[4] + s[5], 12):
                off, info, _ = struct.unpack(">IIi", d[o : o + 12])
                relocs.setdefault(s[7], []).append((off, info & 0xFF))
    symtab = next(s for s in sections if s[1] == 2)
    strs = sections[symtab[6]]
    out = []
    for o in range(symtab[4], symtab[4] + symtab[5], 16):
        name, value, size, info, _, shndx = struct.unpack(">IIIBBH", d[o : o + 16])
        if info & 0xF != 2 or not size or not 0 < shndx < shnum:
            continue
        start = strs[4] + name
        label = d[start : d.index(b"\0", start)].decode()
        base = sections[shndx][4] + value
        code = bytearray(d[base : base + size])
        mask = bytearray(b"\xff" * size)
        for off, kind in relocs.get(shndx, []):
            word = (off - value) & ~3
            if not value <= off < value + size:
                continue
            bits = {R_REL24: 0x03FFFFFC, R_ADDR24: 0x03FFFFFC, R_REL14: 0xFFFC,
                    R_SDA21: 0x1FFFFF, R_ADDR32: 0xFFFFFFFF}.get(kind, 0xFFFF)
            keep = struct.unpack(">I", mask[word : word + 4])[0] & ~bits
            mask[word : word + 4] = struct.pack(">I", keep)
        out.append((shndx, value, label, bytes(code), bytes(mask)))
    out.sort()
    return [x[2:] for x in out]


def find_exact(sections, code, mask):
    # Anchor on the longest run of bytes that has no relocations.
    best, start = (0, 0), None
    for i in range(len(mask) + 1):
        if i < len(mask) and mask[i] == 0xFF:
            start = i if start is None else start
        elif start is not None:
            best = max(best, (i - start, -start))
            start = None
    length, anchor = best[0], -best[1]
    hits = []
    if length < 4:
        return hits
    want = int.from_bytes(code, "big") & int.from_bytes(mask, "big")
    bits = int.from_bytes(mask, "big")
    for addr, text in sections:
        i = text.find(code[anchor : anchor + length])
        while i >= 0:
            pos = i - anchor
            if pos >= 0 and pos % 4 == 0 and pos + len(code) <= len(text):
                if int.from_bytes(text[pos : pos + len(code)], "big") & bits == want:
                    hits.append(addr + pos)
            i = text.find(code[anchor : anchor + length], i + 1)
    return hits


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("dol")
    p.add_argument("objects", nargs="+")
    p.add_argument("-s", "--summary", action="store_true", help="only print totals per object")
    args = p.parse_args()
    sections = dol_code(args.dol)
    for obj in args.objects:
        funcs = obj_functions(obj)
        found = size = 0
        lines = []
        for name, code, mask in funcs:
            hits = find_exact(sections, code, mask)
            if hits:
                found += 1
                size += len(code)
            where = ", ".join(f"0x{h:08X}" for h in hits[:4]) or "-"
            more = f" (+{len(hits) - 4} more)" if len(hits) > 4 else ""
            lines.append(f"  {name:<36} 0x{len(code):<6X} {where}{more}")
        total = sum(len(c) for _, c, _ in funcs)
        print(f"{obj}: {found}/{len(funcs)} functions, {size}/{total} bytes exact")
        if not args.summary:
            print("\n".join(lines))


if __name__ == "__main__":
    main()
