#!/usr/bin/env python3
"""Generate build/gamedata.obj: every global our objects use and no source defines, with the original's bytes.

The object is a build product and must not be committed: its bytes are the game's and come from your own
orig/RallyTrophy.exe. It lets linkcheck.py --link link the program before all data has a definition in src/. A
global that gets a real definition disappears from it at the next run.

The names are the `data` group of linkcheck.py. Each is placed at its original address and gets the bytes up to the next
known address: the next global, defined or not, or the start of data that only library code refers to. A type of
fixed size (int, float, GUID ...) ends the item earlier unless our code reads beyond it. Items that touch in the
original also touch here, so names inside another item, and several names of one address, simply share its bytes.
Pointers (the original's base relocations) become relocations: to a symbol of ours, to a library function, or into this
object. What a pointer refers to and nobody defines (mostly strings) is taken over as well.
A name whose address holds a global that src/ defines under another name becomes a weak alias of that global.

usage: mkdata.py [--list]        (run match.py first; then linkcheck.py --with-data / --link)
  --list   print every item: address, size, section, name, the objects that use it, nearest objects by address
Reported problems:
  split     the original has one variable here, we have two: src/ defines it as a file-static, or as a part of a larger
            object, under another name. The generated copy is separate storage, so the linked program would misbehave.
  maybe split  the same, but it may only be the padding behind the variable of src/ (objects do not tell its size)
  pointer   a pointer whose target has no symbol: written as the raw original address
  short     our code reaches beyond the item, into a global that is defined in src/
  unclaimed bytes in .data behind a fixed-size item that are neither zero nor text and belong to no known global
"""
import os
import re
import struct
import sys
from bisect import bisect_right
from collections import defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from linkcheck import (BASE, BSS, CRT_LIBS, DATA, DIR32, END, GAMEDATA, LIBRARY, RDATA, Obj, Program, WEAK,  # noqa: E402
                       classify_undefined, coff_object, data_section, library_symbols)

FIXED = {"D": 1, "E": 1, "C": 1, "_N": 1, "F": 2, "G": 2, "H": 4, "I": 4, "J": 4, "K": 4, "M": 4, "N": 8, "_J": 8,
         "U_GUID@@": 16, "T_LARGE_INTEGER@@": 8}
FLAGS = {".rdata": 0x40000040 | 5 << 20, ".data": 0xC0000040 | 5 << 20, ".bss": 0xC0000080 | 5 << 20}  # 16-byte aligned
LITERAL = ("??_C@", "__real@", "$SG", "$T")


def type_code(name):
    m = re.match(r"\?[^?].*?@@[0-5](.*)$", name)
    return m.group(1) if m else ""


def fixed_size(name):
    return FIXED.get(re.sub(r"[AB]$", "", type_code(name)))


class Data:
    def __init__(self, P):
        self.P = P
        self.undefined = {n: a for n, a, _, _ in classify_undefined(P)["data"]}
        self.users = {n: sorted({o.name for o in objs}) for n, objs in P.undef.items()}
        self.problems = defaultdict(list)
        self.defined = []  # (address, size, name, external?, end that is certain) of the data src/ defines, literals included
        for key, (o, k) in P.everything.items():
            a = P.where.get(key)
            if a is not None and RDATA <= a < END and not o.code(k):
                lo, hi = o.extent(k)
                n = o.syms[k][0]
                size = 1 if n.endswith("@4EA") else hi - lo  # 4EA: the guard of a function-local static
                sure = a + max(size - (4 if isinstance(key, str) else 8), 1)  # the rest may be padding
                self.defined.append((a, size, n, isinstance(key, str), sure))
        self.defined.sort()
        self.reach = defaultdict(int)  # name -> bytes from its start that our code addresses by a constant offset
        for o in P.objs:
            for sec, info in enumerate(o.secs):
                for off, s, t in o.rel[sec]:
                    n = o.syms[s][0]
                    if t == DIR32 and n in self.undefined:
                        self.reach[n] = max(self.reach[n], struct.unpack_from("<i", o.b, info[2] + off)[0] + 1)
        game = {P.u32(r) for r in P.S["exe_relocs"] if r < LIBRARY}
        # data that library code refers to and game code does not
        library = {P.u32(r) for r in P.S["exe_relocs"] if LIBRARY <= r < RDATA and P.u32(r) >= RDATA} - game
        # one string literal or type descriptor of ours stands for a copy per object in the original
        literals = {a for key, votes in P.votes.items() for a in votes if a >= RDATA and
                    (key if isinstance(key, str) else key[1]).startswith(LITERAL + ("??_R0",))}
        self.starts = sorted({a for a, *_ in self.defined} | literals | library | {DATA, BSS, END} |
                             {a for a in self.undefined.values() if a is not None})
        self.items = {}  # address -> end
        self.weak = {}   # name -> external symbol of ours

    def next_start(self, a):
        return self.starts[bisect_right(self.starts, a)]

    def place(self):
        by_address = defaultdict(list)
        for n, a in self.undefined.items():
            if a is None or not RDATA <= a < END:
                self.problems["no place"].append(f"{n} {hex(a) if a else 'address unknown'}")
            else:
                by_address[a].append(n)
        for a, names in sorted(by_address.items()):
            holders = [d for d in self.defined if d[0] <= a < d[0] + d[1] and not d[2].startswith(LITERAL)]
            same = [d for d in holders if d[0] == a and d[3]]
            reach = max(self.reach[n] for n in names)
            if a >= DATA and same:  # constants may exist twice, variables may not
                self.weak.update({n: same[0][2] for n in names})
                if reach > same[0][1]:
                    self.problems["short"].append(f"0x{a:x} {names[0]}: {reach} bytes used, {same[0][2]} has {same[0][1]}")
                continue
            if a >= DATA and holders:
                kind = "split" if a < holders[0][4] else "maybe split"
                self.problems[kind].append(f"0x{a:x} {' '.join(names)}: inside {holders[0][2]} "
                                              f"(0x{holders[0][0]:x}, {holders[0][1]} bytes{'' if holders[0][3] else ', static'})")
            end = self.next_start(a)
            sizes = [fixed_size(n) for n in names]
            if all(sizes) and reach <= max(sizes) < end - a:
                rest = bytes(self.P.image[a + max(sizes) - BASE:end - BASE])
                if a >= DATA and any(rest) and not all(c == 0 or 32 <= c < 127 or c in b"\t\r\n" for c in rest):
                    self.problems["unclaimed"].append(f"0x{a + max(sizes):x}..0x{end:x} behind {names[0]}")
                end = a + max(sizes)
            inside = [d for d in self.defined if d[0] == end and not d[2].startswith(LITERAL)]
            if reach > end - a and inside:
                self.problems["short"].append(f"0x{a:x} {names[0]}: {reach} bytes used, {inside[0][2]} starts after {end - a}")
            self.items[a] = end
        self.follow_pointers()

    def covered(self, t):
        return any(a <= t < end for a, end in self.items.items())

    def follow_pointers(self):
        """Fill self.targets {address of a pointer: symbol, or None for a place in this object}."""
        P, self.targets, todo = self.P, {}, list(self.items.items())
        self.taken = {}
        library = {n for lib in CRT_LIBS for n in library_symbols(lib)}
        relocs = sorted(P.S["exe_relocs"])
        library_at = defaultdict(set)
        for n, a in P.where.items():
            if isinstance(n, str) and n in library:
                library_at[a].add(n)
        while todo:
            a, end = todo.pop()
            for r in relocs[bisect_right(relocs, a - 1):bisect_right(relocs, end - 1)]:
                t = P.u32(r)
                ours = sorted(n for n in P.at.get(t, ()) if n in P.defs)
                if t < RDATA or library_at.get(t):
                    names = ours or sorted(library_at.get(t, ()))
                    if names:
                        self.targets[r] = (names[0], 0)
                    else:
                        self.problems["pointer"].append(f"0x{r:x} -> code 0x{t:x} {' '.join(sorted(P.at.get(t, ())))}")
                    continue
                if self.covered(t):
                    self.targets[r] = None
                    continue
                holder = [d for d in self.defined if d[0] <= t < d[0] + d[1] and d[3] and not d[2].startswith(LITERAL)]
                if holder:
                    self.targets[r] = (holder[0][2], t - holder[0][0])
                    continue
                text = bytes(P.image[t - BASE:t - BASE + 4096]).split(b"\0")[0]
                if t >= END:
                    self.problems["pointer"].append(f"0x{r:x} -> 0x{t:x}")
                    continue
                printable = all(c >= 32 or c in b"\t\r\n" for c in text)
                stop = t + len(text) + 1 if t < BSS and printable else self.next_start(t)
                self.items[t] = self.taken[t] = stop
                self.targets[r] = None
                todo.append((t, stop))

    def build(self):
        """COFF bytes; also fills self.layout {address: (section, offset)}."""
        P, runs = self.P, []
        for a, end in sorted(self.items.items()):
            if runs and a <= runs[-1][1] and data_section(a) == data_section(runs[-1][0]):
                runs[-1][1] = max(end, runs[-1][1])
            else:
                runs.append([a, end])
        used = {data_section(a) for a, _ in runs}
        names = [n for n in FLAGS if n in used]  # an empty section would still align what follows to 16
        size, content, places = dict.fromkeys(names, 0), {n: bytearray() for n in names}, []
        for a, end in runs:
            sec = data_section(a)
            at = size[sec] + (a - size[sec]) % 16  # keep the original's alignment
            content[sec] += bytes(at - size[sec]) + P.image[a - BASE:end - BASE]
            size[sec] = at + end - a
            places.append((a, end, sec, at))

        def where(t):
            a, _, sec, at = next(p for p in places if p[0] <= t < p[1])
            return sec, at + t - a

        relocs = {n: [] for n in names}
        for r, target in sorted(self.targets.items()):
            sec, at = where(r)
            symbol, add = target or where(P.u32(r))
            struct.pack_into("<I", content[sec], at, add)
            relocs[sec].append((at, symbol, DIR32))
        symbols = [(n, 0, i + 1, 0, 3) for i, n in enumerate(names)]
        for n, a in sorted(self.undefined.items(), key=lambda x: (x[1] or 0, x[0])):
            if n not in self.weak and a in self.items:
                sec, at = where(a)
                symbols.append((n, at, names.index(sec) + 1, 0, 2))
        sections = [(n, FLAGS[n], size[n] if n == ".bss" else content[n], relocs[n]) for n in names]
        return coff_object(sections, symbols, self.weak)

    def check(self, path):
        """Read the object back: every item must equal the original, every pointer must reach its original target."""
        P, o = self.P, Obj(open(path, "rb").read(), path)
        index = {s[0]: k for k, s in o.syms.items() if s[2] > 0}
        section = {n: o.syms[index[n]][2] for n in FLAGS if n in index}
        home = {s[1:3][::-1]: self.undefined[n] for n, k in index.items() for s in [o.syms[k]] if n in self.undefined}
        fields = {(section[n], off): s for n in section for off, s, _ in o.rel[section[n]]}
        compared = 0
        for (sec, value), a in home.items():
            if o.secs[sec][5] & 0x80:
                assert not any(P.image[a - BASE:self.items[a] - BASE])
                continue
            for i in range(self.items[a] - a):
                if any((sec, value + i - j) in fields for j in range(4)):
                    continue
                assert o.b[o.secs[sec][2] + value + i] == P.image[a + i - BASE], hex(a + i)
                compared += 1
        for r, target in self.targets.items():
            if target:
                key = next(k for k in P.everything if k == target[0]) if target[0] in P.everything else target[0]
                assert P.where[key] + target[1] == P.u32(r), (hex(r), target)
        return compared


def main(argv):
    P = Program()
    D = Data(P)
    D.place()
    os.makedirs(os.path.dirname(GAMEDATA), exist_ok=True)
    with open(GAMEDATA, "wb") as f:
        f.write(D.build())
    compared = D.check(GAMEDATA)
    owners = sorted((P.where[k], o.name) for k, (o, s) in P.everything.items() if P.where.get(k, 0) >= DATA
                    and not o.code(s) and o.secs[o.syms[s][2]][0] in (".data", ".bss"))
    if "--list" in argv:
        names = defaultdict(list)
        for n, a in D.undefined.items():
            names[a].append(n)
        for a, end in sorted(D.items.items()):
            i = bisect_right(owners, (a, "~"))
            near = " ".join(f"{o}@{b:x}" for b, o in owners[max(i - 1, 0):i] + owners[i:i + 1]) if a >= DATA else ""
            print(f"0x{a:x} {end - a:6} {data_section(a):6} {' '.join(names[a]) or '(taken over: a pointer refers to it)'}"
                  f"  used by {', '.join(sorted({u for n in names[a] for u in D.users[n]})[:4])}; near {near}")
        for n, target in sorted(D.weak.items()):
            print(f"0x{D.undefined[n]:x} alias {n} = {target}")
    sizes = defaultdict(int)
    for a, end in D.items.items():
        sizes[data_section(a)] += end - a
    print(f"{os.path.relpath(GAMEDATA)}: {len(D.undefined) - len(D.weak) - len(D.problems['no place'])} names, {len(D.weak)} weak aliases, "
          f"{len(D.taken)} strings and tables taken over; " + ", ".join(f"{s} {n}" for s, n in sizes.items()) + " bytes; "
          f"{len(D.targets)} pointers relocated; {compared} bytes read back equal to the original's")
    for kind in ("no place", "split", "maybe split", "short", "pointer", "unclaimed"):
        print(f"{kind}: {len(D.problems[kind])}")
        for line in D.problems[kind]:
            print("      " + line)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
