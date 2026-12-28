#!/usr/bin/env python3
"""Do the C runtime's start-up and shut-down tables of our linked images call the same functions in the same order as the original's?

usage: initorder.py [--list] [--no-link]      (run match.py first; about 1 min)
  --list     print every entry: index, original address, our address, how it was checked, our names (several = folded)
  --no-link  use the images already in build/link/ instead of running link.py

Tables: C++ initializers (__xc_a..__xc_z), C initializers (__xi_a..), pre-terminators (__xp_a..), terminators (__xt_a..).
Entry i of ours is the same as entry j of the original when
  code    (game) our object's function, laid over the original at j, has the same bytes, and every variable and function it names
          stands where the original's operand points; the $E functions it calls or hands to atexit are followed in the same way,
          so the order of the destructors run at exit is covered
  bytes   (library) the linked bytes equal the original's, address fields aside
  place   (library, stored encrypted in the original) nothing to compare: only the position says so
Nothing is run. exit status: 0 if every table of both images is equal, else 1
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from link import OUT, TOOLS, Image, code_symbols, read_map  # noqa: E402
from linkcheck import BASE, LIBRARY, XC_A, XC_Z, Program  # noqa: E402
from match import TARGET_EXE  # noqa: E402

TABLES = [("C++ initializers", "___xc", XC_A, XC_Z), ("C initializers", "___xi", 0x4F2488, 0x4F24A0),
          ("pre-terminators", "___xp", 0x4F24A4, 0x4F24AC), ("terminators", "___xt", 0x4F24B0, 0x4F24B8)]
ENCRYPTED = range(0x4C0000, 0x4C5000)


def compare(n, m, same):
    """Align our n entries with the original's m: the longest common sequence under same(i, j).

    Returns (pairs [(i, j)], moved [(i, j)], extra [i], missing [j]); `moved` entries are in both tables at other places."""
    memo = {(i, j): same(i, j) for i in range(n) for j in range(m)}
    best = [[0] * (m + 1) for _ in range(n + 1)]
    for i in range(n - 1, -1, -1):
        for j in range(m - 1, -1, -1):
            best[i][j] = max(best[i + 1][j], best[i][j + 1], best[i + 1][j + 1] + 1 if memo[i, j] else 0)
    pairs, extra, missing, i, j = [], [], [], 0, 0
    while i < n or j < m:
        if i < n and j < m and memo[i, j] and best[i][j] == best[i + 1][j + 1] + 1:
            pairs.append((i, j))
            i, j = i + 1, j + 1
        elif j == m or i < n and best[i][j] == best[i + 1][j]:
            extra.append(i)
            i += 1
        else:
            missing.append(j)
            j += 1
    moved = []
    for i in list(extra):
        j = next((j for j in missing if memo[i, j]), None)
        if j is not None:
            moved.append((i, j))
            extra.remove(i)
            missing.remove(j)
    return pairs, moved, extra, missing


def entries(image, start, end):
    """The pointers between the two null symbols of a table."""
    return [image.u32(a) for a in range(start + 4, end, 4)]


class Linked:
    def __init__(self, P, original, tag, output):
        self.P, self.original = P, original
        self.image = Image(os.path.join(OUT, output))
        self.publics, statics, _ = read_map(tag)
        self.names = {}                  # our address -> names
        for name, a in list(self.publics.items()) + [(f"{n} ({u})", a) for (u, n), a in statics.items()]:
            self.names.setdefault(a, []).append(name)
        self.starts = sorted(self.names)
        self.code = {}                   # our address -> [(object, symbol index)] of our functions
        for name, _, o, k in code_symbols(P):
            if name in self.publics:
                self.code.setdefault(self.publics[name], []).append((o, k))
        self.how = {}                    # (our address, original address) -> (kind, unchecked operands)

    def fits(self, o, k, a, seen):
        """(does our function match the original at a, operands without a known home)"""
        if (o.path, k) in seen:
            return True, 0
        seen.add((o.path, k))
        same, found = self.P.overlay(o, k, a)
        unknown = 0
        for s, target in found:
            name, _, sec, _, _ = o.syms[s]
            if not same:
                break
            key = self.P.key(o, s)
            same = self.P.where.get(key, target) == target
            if same and name.startswith("_$E") and sec > 0:
                same, more = self.fits(o, s, target, seen)
                unknown += more
            elif key not in self.P.where:
                unknown += 1
        return same, unknown

    def same(self, ours, theirs):
        if (ours, theirs) not in self.how:
            found = None
            if theirs < LIBRARY:
                for o, k in self.code.get(ours, ()):
                    ok, unknown = self.fits(o, k, theirs, set())
                    if ok and (found is None or unknown < found[1]):
                        found = ("code", unknown)
            elif ours not in self.code:
                if theirs in ENCRYPTED:
                    found = ("place", 0)
                elif self.library_bytes(ours, theirs):
                    found = ("bytes", 0)
            self.how[ours, theirs] = found
        return self.how[ours, theirs] is not None

    def library_bytes(self, ours, theirs):
        end = min([a for a in self.starts if a > ours], default=ours + 16)
        a, b = self.image.m[ours - BASE:end - BASE], self.original.m[theirs - BASE:theirs - BASE + end - ours]
        a = a.rstrip(b"\x90\xcc")
        masked = {r - ours + j for r in self.image.relocations() for j in range(4) if ours <= r < end}
        masked |= {i + j for i, c in enumerate(a) if c in (0xE8, 0xE9) for j in range(1, 5)}  # call and jmp distances
        return bool(a) and all(a[i] == b[i] for i in range(len(a)) if i not in masked)


def main(argv):
    if "--no-link" not in argv:
        r = subprocess.run([sys.executable, "-I", os.path.join(TOOLS, "link.py")], capture_output=True, text=True)
        if r.returncode:
            sys.exit("link.py failed:\n" + r.stdout + r.stderr)
    P = Program()
    original = Image(TARGET_EXE)
    different = 0
    for tag, output in (("RallyTrophy", "RallyTrophy.exe"), ("ordered", "ordered.image")):
        L = Linked(P, original, tag, output)
        print(f"{output}:")
        for title, symbol, start, end in TABLES:
            theirs = entries(original, start, end)
            ours = entries(L.image, L.publics[symbol + "_a"], L.publics[symbol + "_z"])
            pairs, moved, extra, missing = compare(len(ours), len(theirs), lambda i, j: L.same(ours[i], theirs[j]))
            different += len(moved) + len(extra) + len(missing)
            used = [L.how[ours[i], theirs[j]] for i, j in pairs + moved]
            kinds = {k: sum(u[0] == k for u in used) for k in ("code", "bytes", "place")}
            print(f"  {title:18} original {len(theirs):4}  ours {len(ours):4}  same place {len(pairs):4}  moved {len(moved)}  "
                  f"extra {len(extra)}  missing {len(missing)}   checked by {', '.join(f'{k} {v}' for k, v in kinds.items() if v)}; "
                  f"operands without a known home {sum(u[1] for u in used)}; "
                  f"folded {sum(len(L.names.get(a, ())) > 1 for a in ours)}")
            name = lambda i: " = ".join(L.names.get(ours[i], ["?"]))
            for i, j in moved:
                print(f"      moved   ours [{i}] is the original's [{j}] 0x{theirs[j]:x}: {name(i)}")
            for i in extra:
                print(f"      extra   ours [{i}] 0x{ours[i]:x}: {name(i)}")
            for j in missing:
                print(f"      missing original [{j}] 0x{theirs[j]:x}")
            if "--list" in argv:
                for i, j in pairs:
                    kind, unknown = L.how[ours[i], theirs[j]]
                    print(f"      {j:4} 0x{theirs[j]:x} 0x{ours[i]:x} {kind}{f' ?{unknown}' if unknown else ''} {name(i)}")
    return 1 if different else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
