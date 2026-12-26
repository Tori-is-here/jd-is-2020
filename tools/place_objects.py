#!/usr/bin/env python3
"""Work out splits and symbol names for library files that match the original.

    python tools/place_objects.py MANIFEST.json [--write] [--report OUT.json]

MANIFEST.json is a list of {"name": "revolution/os/OS.c", "obj": "path/to/OS.o"}.
For each object this finds its functions in the original main.dol, then follows
relocations to find the data they use. With --write it updates splits.txt and
symbols.txt. An object is "complete" when every original function in its range
is matched exactly, which makes it a candidate for linking.
"""

import argparse
import bisect
import collections
import json
import re
import struct
from pathlib import Path

from find_object import R_REL14, find_exact

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config/S2UE41"
DOL = ROOT / "orig/S2UE41/sys/main.dol"
SYMBOL_RE = re.compile(r"^(\S+) = (\.?\w+):0x([0-9A-Fa-f]+); // (.*)$")
# Small data bases, from __init_registers.
SDA_BASE, SDA2_BASE = 0x807328C0, 0x807358C0
R_ADDR32, R_LO, R_HI, R_HA, R_REL24, R_SDA21 = 1, 4, 5, 6, 10, 109


class Dol:
    def __init__(self, path):
        d = Path(path).read_bytes()
        off, addr, size = (struct.unpack(">18I", d[i : i + 72]) for i in (0, 72, 144))
        self.segments = [(addr[i], addr[i] + size[i], d[off[i] : off[i] + size[i]], i < 7) for i in range(18) if size[i]]

    def read(self, addr, size):
        for lo, hi, data, _ in self.segments:
            if lo <= addr and addr + size <= hi:
                return data[addr - lo : addr - lo + size]
        return None

    def word(self, addr):
        raw = self.read(addr, 4)
        return struct.unpack(">I", raw)[0] if raw else None


class Obj:
    def __init__(self, path):
        d = Path(path).read_bytes()
        shoff = struct.unpack(">I", d[32:36])[0]
        entsize, num, shstr = struct.unpack(">HHH", d[46:52])
        raw = [struct.unpack(">10I", d[shoff + i * entsize :][:40]) for i in range(num)]

        def string(table, off):
            start = raw[table][4] + off
            return d[start : d.index(b"\0", start)].decode("latin1")

        self.sections = [
            {"name": string(shstr, s[0]), "type": s[1], "size": s[5], "align": s[8],
             "data": b"" if s[1] == 8 else d[s[4] : s[4] + s[5]]}
            for s in raw
        ]
        self.symbols = []
        symtab = next(s for s in raw if s[1] == 2)
        for o in range(symtab[4], symtab[4] + symtab[5], 16):
            name, value, size, info, _, shndx = struct.unpack(">IIIBBH", d[o : o + 16])
            self.symbols.append({"name": string(symtab[6], name), "value": value, "size": size,
                                 "bind": info >> 4, "type": info & 15, "sec": shndx})
        self.relocs = {}
        for s in raw:
            if s[1] == 4:
                rows = self.relocs.setdefault(s[7], [])
                for o in range(s[4], s[4] + s[5], 12):
                    off, info, addend = struct.unpack(">IIi", d[o : o + 12])
                    rows.append((off, info & 0xFF, info >> 8, addend))
        self.functions = sorted(
            (i for i, s in enumerate(self.symbols) if s["type"] == 2 and s["size"] and 0 < s["sec"] < num),
            key=lambda i: (self.symbols[i]["sec"], self.symbols[i]["value"]))
        self.by_section = {}
        self.pooled = {}  # section -> original addresses of its start
        for i, s in enumerate(self.symbols):
            if s["type"] in (0, 1) and s["size"] and 0 < s["sec"] < num and not s["name"].startswith("..."):
                self.by_section.setdefault(s["sec"], []).append(i)

    def owner(self, sec, value):
        """Symbol that covers an offset in a section (for section-relative relocations)."""
        for i in self.by_section.get(sec, []):
            s = self.symbols[i]
            if s["value"] <= value < s["value"] + s["size"]:
                return i
        return None


def signed16(v):
    return v - 0x10000 if v & 0x8000 else v


class Placer:
    def __init__(self, dol):
        self.dol = dol
        self.sda, self.sda2 = SDA_BASE, SDA2_BASE
        self.known = {}  # name -> address, as called by other files

    def masked(self, obj, idx):
        s = obj.symbols[idx]
        code = obj.sections[s["sec"]]["data"][s["value"] : s["value"] + s["size"]]
        mask = bytearray(b"\xff" * len(code))
        for off, kind, _, _ in obj.relocs.get(s["sec"], []):
            if s["value"] <= off < s["value"] + s["size"]:
                word = (off - s["value"]) & ~3
                bits = {R_REL24: 0x03FFFFFC, 2: 0x03FFFFFC, R_REL14: 0xFFFC, R_SDA21: 0x1FFFFF, R_ADDR32: 0xFFFFFFFF}.get(kind, 0xFFFF)
                keep = struct.unpack(">I", mask[word : word + 4])[0] & ~bits
                mask[word : word + 4] = struct.pack(">I", keep)
        return bytes(code), bytes(mask)

    def hits(self, obj, idx):
        code, mask = self.masked(obj, idx)
        return find_exact([(lo, data) for lo, _, data, code_seg in self.dol.segments if code_seg], code, mask)

    def targets(self, obj, sec, start, size, addr):
        """Yield (symbol index, address) for each relocation in placed code or data."""
        half = {}
        for off, kind, sym, addend in obj.relocs.get(sec, []):
            if not start <= off < start + size:
                continue
            at = addr + off - start
            word = self.dol.word(at & ~3)
            if word is None:
                continue
            target = None
            if kind == R_REL24:
                delta = word & 0x03FFFFFC
                target = (at & ~3) + (delta - 0x04000000 if delta & 0x02000000 else delta)
            elif kind == R_SDA21:
                base = {13: self.sda, 2: self.sda2, 0: 0}.get((word >> 16) & 31)
                target = None if base is None else base + signed16(word & 0xFFFF)
            elif kind == R_ADDR32:
                target = self.dol.word(at)
            elif kind in (R_HA, R_HI, R_LO):
                half.setdefault((sym, addend), {})[kind] = word & 0xFFFF
            if target is not None:
                yield from self.resolve(obj, sym, addend, target)
        for (sym, addend), v in half.items():
            if R_LO in v and R_HA in v:
                yield from self.resolve(obj, sym, addend, ((v[R_HA] << 16) + signed16(v[R_LO])) & 0xFFFFFFFF)
            elif R_LO in v and R_HI in v:
                yield from self.resolve(obj, sym, addend, (v[R_HI] << 16) | v[R_LO])

    @staticmethod
    def resolve(obj, sym, addend, target):
        s = obj.symbols[sym]
        if s["type"] == 3 or s["name"].startswith("..."):
            # Section symbol, or the base mwcc uses for pooled data: find what it points into.
            offset = s["value"] + addend
            obj.pooled.setdefault(s["sec"], set()).add(target - offset)
            owner = obj.owner(s["sec"], offset)
            if owner is not None:
                yield owner, target - (offset - obj.symbols[owner]["value"])
        else:
            yield sym, target - addend

    def fits(self, obj, idx, addr):
        """True if a function agrees with the original code at an exact address."""
        code, mask = self.masked(obj, idx)
        raw = self.dol.read(addr, len(code))
        return raw is not None and all((a ^ b) & m == 0 for a, b, m in zip(raw, code, mask))

    def extend(self, obj, placed, original):
        """Place functions that directly touch a placed neighbour in the original."""
        starts = [f[0] for f in original]
        sizes = dict(original)
        changed = True
        while changed:
            changed = False
            for n, i in enumerate(obj.functions):
                if i in placed:
                    continue
                size = obj.symbols[i]["size"]
                spots = []
                before = next((j for j in reversed(obj.functions[:n]) if j in placed), None)
                after = next((j for j in obj.functions[n + 1 :] if j in placed), None)
                if before is not None:
                    spots.append(bisect.bisect_right(starts, placed[before]))
                if after is not None:
                    spots.append(bisect.bisect_left(starts, placed[after]) - 1)
                for k in spots:
                    if 0 <= k < len(starts) and starts[k] not in placed.values() and sizes[starts[k]] == size:
                        if self.fits(obj, i, starts[k]):
                            placed[i] = starts[k]
                            changed = True
                            break
        return placed

    def place_at(self, obj, addr):
        """Place functions one after another from a given address, without those that do not fit."""
        placed = {}
        for i in obj.functions:
            if self.fits(obj, i, addr):
                placed[i] = addr
                addr += obj.symbols[i]["size"]
                addr += -addr % max(obj.sections[obj.symbols[i]["sec"]].get("align", 4), 4)
        return placed

    def place(self, obj):
        hits = {i: self.hits(obj, i) for i in obj.functions}
        order = {i: n for n, i in enumerate(obj.functions)}
        anchors = {i: h[0] for i, h in hits.items() if len(h) == 1 and obj.symbols[i]["size"] >= 16}
        if not anchors:
            return None
        # Keep the largest set of anchors that is in the object's own order.
        seq = sorted(anchors.items(), key=lambda kv: order[kv[0]])
        best = []
        for i, a in seq:
            prev = max((b for b in best if b[-1][1] < a), key=lambda b: sum(obj.symbols[x]["size"] for x, _ in b), default=[])
            best.append(prev + [(i, a)])
        chain = max(best, key=lambda b: sum(obj.symbols[x]["size"] for x, _ in b))
        span = sum(obj.symbols[i]["size"] for i in obj.functions) + 0x800
        centre = max(chain, key=lambda x: obj.symbols[x[0]]["size"])[1]
        placed = {i: a for i, a in chain if abs(a - centre) <= span}
        near_known = {n: a for n, a in self.known.items() if abs(a - centre) <= span}
        # What other files call by name beats a guess between look-alike functions.
        for i in obj.functions:
            s = obj.symbols[i]
            want = near_known.get(s["name"]) if s["bind"] else None
            if want and self.fits(obj, i, want):
                placed[i] = want
        used = {near_known[obj.symbols[i]["name"]]: i for i in obj.functions if obj.symbols[i]["name"] in near_known}
        placed = {i: a for i, a in placed.items() if used.get(a, i) == i}
        blocked = set(used)
        # Place repeated small functions between their neighbours. Those in front of the
        # first placed function go last to first, so that each one has its successor.
        first = min((order[j] for j in placed), default=0)
        front = [i for i in obj.functions if order[i] < first]
        for i in [*front[::-1], *(i for i in obj.functions if order[i] >= first)]:
            if i in placed or not hits[i]:
                continue
            before = [placed[j] + obj.symbols[j]["size"] for j in placed if order[j] < order[i]]
            after = [placed[j] for j in placed if order[j] > order[i]]
            lo = max(before) if before else min(placed.values()) - 0x200
            hi = min(after) if after else max(placed.values()) + span
            size = obj.symbols[i]["size"]
            if before:
                near = [h for h in hits[i] if lo <= h and h + size <= hi and h - lo < (0x40 if not after else 1 << 30)]
                near = [h for h in near if h not in blocked][:1]
            else:
                near = [h for h in hits[i] if lo <= h and h + size <= hi and hi - h - size < 0x20 and h not in blocked][-1:]
            if near:
                placed[i] = near[0]
        return placed

    def follow(self, obj, placed):
        """Resolve data symbols from placed functions, then from placed data."""
        found, bad = {}, set()
        queue = [(obj.symbols[i]["sec"], obj.symbols[i]["value"], obj.symbols[i]["size"], a) for i, a in placed.items()]
        while queue:
            while queue:
                for sym, addr in self.targets(obj, *queue.pop()):
                    s = obj.symbols[sym]
                    if sym in placed:
                        if placed[sym] != addr:
                            bad.add(sym)
                        continue
                    if sym in found:
                        if found[sym] != addr:
                            bad.add(sym)
                        continue
                    found[sym] = addr
                    if s["type"] != 2 and s["size"] and 0 < s["sec"] < len(obj.sections):
                        queue.append((s["sec"], s["value"], s["size"], addr))
            # Data that fill adds can point to more data, such as a table of strings.
            before = set(found)
            self.fill(obj, found, bad)
            for sym in found.keys() - before:
                s = obj.symbols[sym]
                if s["type"] != 2:
                    queue.append((s["sec"], s["value"], s["size"], found[sym]))
        return found, bad

    def fill(self, obj, found, bad):
        """Add data this file defines that only other files, or nothing, refer to."""
        for sec, members in obj.by_section.items():
            section = obj.sections[sec]
            pool = obj.pooled.get(sec, set())
            whole = len(pool) == 1  # pooled data is never stripped, so all of it is present
            bases = pool if whole else {found[i] - obj.symbols[i]["value"] for i in members if i in found and i not in bad}
            reach = [found[i] for i in members if i in found]
            for i in members:
                s = obj.symbols[i]
                if i in found:
                    continue
                addr = self.known.get(s["name"]) if s["bind"] else None
                if addr is None and len(bases) == 1:
                    addr = min(bases) + s["value"]
                    data = section["data"][s["value"] : s["value"] + s["size"]]
                    if not whole and not any(data) and not min(reach) < addr < max(reach):
                        continue
                if addr and (section["type"] == 8 or self.fits(obj, i, addr)):
                    found[i] = addr


def load_symbols():
    lines = (CONFIG / "symbols.txt").read_text().splitlines()
    rows = []
    for line in lines:
        m = SYMBOL_RE.match(line)
        if m:
            size = re.search(r"size:0x([0-9A-Fa-f]+)", m[4])
            rows.append({"name": m[1], "sec": m[2], "addr": int(m[3], 16), "attrs": m[4], "size": int(size[1], 16) if size else 0})
    return rows


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("manifest")
    p.add_argument("--write", action="store_true")
    p.add_argument("--only", nargs="+", metavar="NAME", help="with --write, change only these files")
    p.add_argument("--at", nargs="+", default=[], metavar="NAME=ADDR", help="start of files whose code occurs more than once")
    p.add_argument("--report")
    args = p.parse_args()
    at = {name: int(addr, 16) for name, addr in (a.split("=") for a in args.at)}

    dol = Dol(DOL)
    rows = load_symbols()
    placer = Placer(dol)
    funcs = sorted((r["addr"], r["size"]) for r in rows if "type:function" in r["attrs"])
    fstart = [f[0] for f in funcs]
    known = set(fstart)
    dol_sections = {}
    for r in rows:
        lo, hi = dol_sections.get(r["sec"], (1 << 32, 0))
        if "type:label" not in r["attrs"]:
            dol_sections[r["sec"]] = (min(lo, r["addr"]), max(hi, r["addr"] + r["size"]))

    entries = json.loads(Path(args.manifest).read_text())
    objects = {e["name"]: Obj(e["obj"]) for e in entries}
    votes = {}
    for obj in objects.values():
        placed = {i: a for i, a in (placer.place(obj) or {}).items() if obj.symbols[i]["size"] >= 0x40}
        found, bad = placer.follow(obj, placed)
        for i, a in found.items():
            s = obj.symbols[i]
            if s["bind"] and s["name"] and i not in bad:
                votes.setdefault(s["name"], {}).setdefault(a, 0)
                votes[s["name"]][a] += 1
    placer.known = {n: max(v, key=v.get) for n, v in votes.items() if len(v) == 1}
    results = []
    for entry in entries:
        obj = objects[entry["name"]]
        placed = placer.place_at(obj, at[entry["name"]]) if entry["name"] in at else placer.place(obj)
        if not placed:
            results.append({"name": entry["name"], "status": "not found"})
            continue
        # Short code can match by chance in the middle of another function.
        placed = {i: a for i, a in placed.items() if a in known or obj.symbols[i]["size"] >= 0x40}
        if not placed:
            results.append({"name": entry["name"], "status": "not found"})
            continue
        placed = placer.extend(obj, placed, funcs)
        found, bad = placer.follow(obj, placed)
        names, differs = {}, []
        for i, a in {**found, **placed}.items():
            s = obj.symbols[i]
            if not (0 < s["sec"] < len(obj.sections)) or not s["size"] or i in bad:
                continue
            if s["type"] == 2 and i not in placed:
                continue
            sec = obj.sections[s["sec"]]["name"]
            limits = dol_sections.get(sec)
            if not limits or not limits[0] <= a < limits[1]:
                continue
            if s["type"] != 2 and obj.sections[s["sec"]]["type"] != 8 and not placer.fits(obj, i, a):
                differs.append(s["name"])
                continue
            names[a] = (sec, s["name"], s["size"], s["bind"], s["type"])
        unplaced = [obj.symbols[i]["name"] for i in obj.functions if i not in placed]
        # Where the file's own code is: its largest function that is not weak.
        own = [i for i in placed if obj.symbols[i]["bind"] != 2] or list(placed)
        centre = placed[max(own, key=lambda i: obj.symbols[i]["size"])]
        results.append({"name": entry["name"], "names": names, "centre": centre, "differs": differs, "bad": [obj.symbols[i]["name"] for i in bad],
                        "unplaced": unplaced, "matched": sum(obj.symbols[i]["size"] for i in placed)})

    # Files share weak and identical functions: the linker keeps the copy of the first file.
    taken = set()
    sharers = collections.Counter(a for r in results for a, v in r.get("names", {}).items() if v[4] == 2)
    for r in sorted((r for r in results if "names" in r), key=lambda r: r["centre"]):
        # The same goes for weak data, such as type information and the strings it uses.
        names = {a: v for a, v in r["names"].items() if a not in taken}
        # It does not keep one that lies behind code of the next file.
        code = sorted(a for a, v in names.items() if v[4] == 2)
        for a in code:
            lo, hi = sorted((a, r["centre"]))
            between = fstart[bisect.bisect_left(fstart, lo) : bisect.bisect_left(fstart, hi)]
            if names[a][3] == 2 and sharers[a] > 1 and any(b not in r["names"] for b in between):
                del names[a]
        taken |= names.keys()
        r["names"], r["extents"] = names, {}
        for a, (sec, _, size, _, _) in names.items():
            lo, hi = r["extents"].get(sec, (1 << 32, 0))
            r["extents"][sec] = (min(lo, a), max(hi, a + size))
        # Original functions inside the range that the source does not reproduce.
        r["missing"] = []
        for sec in (".text", ".init"):
            if sec in r["extents"]:
                lo, hi = r["extents"][sec]
                for k in range(bisect.bisect_left(fstart, lo), bisect.bisect_left(fstart, hi)):
                    if funcs[k][0] not in names:
                        r["missing"].append(funcs[k])
        r["status"] = "partial" if r["missing"] or r["bad"] or r["differs"] else "complete"

    # Drop files that claim the same bytes as another; keep the one with more code.
    owner = {}
    for r in sorted((r for r in results if "extents" in r), key=lambda r: -r["matched"]):
        clash = {o["name"] for sec, (lo, hi) in r["extents"].items() for o in owner.values()
                 if sec in o["extents"] and lo < o["extents"][sec][1] and o["extents"][sec][0] < hi}
        if clash:
            r["status"], r["clash"] = "clash", sorted(clash)
        else:
            owner[r["name"]] = r

    for r in results:
        if "extents" not in r:
            print(f"{r['status']:<9} {r['name']}")
            continue
        text = r["extents"].get(".text") or r["extents"].get(".init") or (0, 0)
        note = f" missing {len(r['missing'])}" if r["missing"] else ""
        note += f" conflicting {r['bad'][:4]}" if r["bad"] else ""
        note += f" data differs {r['differs'][:4]}" if r["differs"] else ""
        note += f" with {r['clash']}" if r.get("clash") else ""
        print(f"{r['status']:<9} {r['name']} 0x{text[0]:08X}-0x{text[1]:08X} {r['matched']} bytes{note}")
    if args.report:
        Path(args.report).write_text(json.dumps(results, indent=1))
    if args.write:
        write(owner, rows, placer.known, dol_sections, args.only)


def write(owner, rows, called, dol_sections, only=None):
    split_path = CONFIG / "splits.txt"
    blocks = [b for b in split_path.read_text().strip().split("\n\n")]
    header, units = blocks[0], {}
    for b in blocks[1:]:
        first, *rest = b.splitlines()
        units[first.split(":")[0]] = (first, rest)
    starts = {}
    for r in owner.values():
        for sec, (lo, _) in r["extents"].items():
            starts.setdefault(sec, []).append(lo)
    for r in rows:
        starts.setdefault(r["sec"], []).append(r["addr"])
    for v in starts.values():
        v.sort()
    claims = {}
    for r in owner.values():
        for sec, (lo, _) in r["extents"].items():
            claims.setdefault(sec, []).append(lo)
    known = {}
    for r in rows:
        known.setdefault(r["sec"], []).append((r["addr"], r["addr"] + r["size"]))
    for v in known.values():
        v.sort()

    def covering(sec, addr):
        k = bisect.bisect_right(known[sec], (addr, 1 << 40)) - 1
        return known[sec][k] if k >= 0 and addr < known[sec][k][1] else None

    replaced = {}
    chosen = [r for r in owner.values() if not only or r["name"] in only]
    if only and (absent := set(only) - {r["name"] for r in chosen}):
        raise SystemExit(f"not placed: {sorted(absent)}")
    for r in chosen:
        lines = []
        for sec, (lo, hi) in sorted(r["extents"].items()):
            if sec in ("extab", "extabindex", ".ctors", ".dtors"):
                end = hi
            elif sec in (".text", ".init"):
                end = (hi + 15) & ~15
                k = bisect.bisect_left(starts[sec], hi)
                if k < len(starts[sec]):
                    end = min(end, starts[sec][k])
                if end not in claims[sec]:
                    end = hi  # undecompiled code follows and brings its own padding
            else:
                # Each file's data starts on 8 bytes, and no symbol crosses a boundary.
                lo, end = lo & ~7, (hi + 7) & ~7
                while (s := covering(sec, lo)) and s[0] < lo:
                    lo = s[0] & ~7
                while (s := covering(sec, end)) and s[0] < end:
                    end = (s[1] + 7) & ~7
                limit = [x for x in claims[sec] if x > r["extents"][sec][0]]
                end = min([end, dol_sections[sec][1], *limit])
            extra = " align:16" if sec == ".text" and r["name"].startswith(("revolution/", "homebuttonLib/")) else ""
            lines.append(f"\t{sec:<11} start:0x{lo:08X} end:0x{end:08X}{extra}")
        units[r["name"]] = (f"{r['name']}:", lines)
        replaced.update(r["names"])
    body = sorted(units.values(), key=lambda u: min((int(re.search(r"start:0x(\w+)", x)[1], 16) for x in u[1] if ".text" in x or ".init" in x), default=0))
    split_path.write_text("\n\n".join([header] + ["\n".join([f, *x]) for f, x in body]) + "\n", newline="\n")

    spans = sorted((a, a + v[2]) for a, v in replaced.items())
    begin = [s[0] for s in spans]
    placed_names = {v[1] for v in replaced.values() if v[3] != 0}
    labels = {r["name"] for r in rows if "type:label" in r["attrs"]}
    # Only generated names change: identical functions from two files share one copy.
    named = {r["addr"] for r in rows if not re.match(r"(fn|lbl|gap|jumptable)_", r["name"])}
    rename = {a: n for n, a in called.items() if a not in replaced and a not in named and n not in placed_names | labels}
    placed_names |= set(rename.values())
    taken = {}
    out = []
    for r in rows:
        k = bisect.bisect_right(begin, r["addr"]) - 1
        inside = k >= 0 and r["addr"] < spans[k][1]
        if inside and "type:label" not in r["attrs"]:
            continue
        name = r["name"]
        if r["addr"] in rename and "type:label" not in r["attrs"]:
            name = rename[r["addr"]]
        elif name in placed_names and "type:label" not in r["attrs"]:
            # An earlier guess used this name; the placed object is the better source.
            name = f"{'fn' if 'type:function' in r['attrs'] else 'lbl'}_{r['addr']:08X}"
        attrs = r["attrs"]
        if k + 1 < len(begin) and begin[k + 1] < r["addr"] + r["size"]:
            attrs = attrs.replace(f"size:0x{r['size']:X}", f"size:0x{begin[k + 1] - r['addr']:X}").replace(" data:string", "")
        out.append((r["addr"], r["sec"], name, attrs))
        taken[name] = r["addr"]
    for a, (sec, name, size, bind, kind) in replaced.items():
        scope = {0: "local", 1: "global", 2: "weak"}.get(bind, "global")
        if scope != "local" and taken.get(name, a) != a:
            scope = "local"
        taken[name] = a
        out.append((a, sec, name, f"type:{'function' if kind == 2 else 'object'} size:0x{size:X} scope:{scope}"))
    rank = {}
    for r in rows:
        rank.setdefault(r["sec"], len(rank))
    out.sort(key=lambda x: (rank.get(x[1], 99), x[0]))
    (CONFIG / "symbols.txt").write_text("".join(f"{n} = {s}:0x{a:08X}; // {t}\n" for a, s, n, t in out), newline="\n")
    print(f"wrote {len(chosen)} splits and {len(replaced)} symbols")


if __name__ == "__main__":
    main()
