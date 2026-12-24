#!/usr/bin/env python3
"""Lists declarations in include/ that no code uses: classes named only by themselves, methods and externs nobody calls.

usage: unused.py [FILE]    only headers that src/FILE includes (all headers without it)
Text search by name: a method is listed only if its name occurs nowhere else, so the list is short of some."""
import collections, glob, os, re, sys
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), ".."))
def code(p):
    out, depth = [], 0
    for l in open(p, errors="replace").read().split("\n"):
        d = l.strip()
        if depth: depth += d.startswith("#if"); depth -= d.startswith("#endif"); continue
        if d.startswith("#if 0"): depth = 1; continue
        out.append(re.sub(r"//.*", "", l))
    return re.sub(r"/\*.*?\*/", "", "\n".join(out), flags=re.S)
C = {p: code(p) for p in glob.glob("src/*.c*") + glob.glob("include/*.h")}
total = collections.Counter(w for t in C.values() for w in re.findall(r"\w+", t))
symbols = " ".join(re.findall(r"// SYMBOL: (\S+)", "\n".join(open(p, errors="replace").read() for p in glob.glob("src/*.c*"))))
def closure(f):
    seen, todo = set(), [f]
    while todo:
        p = todo.pop()
        if p in seen or p not in C: continue
        seen.add(p); todo += ["include/" + h for h in re.findall(r'#include\s+"([^"]+)"', C[p])]
    return seen
for p in sorted(closure(sys.argv[1]) if len(sys.argv) > 1 else C):
    if not p.endswith(".h"): continue
    t = C[p]
    for m in re.finditer(r"^(?:class|struct|union)\s+(\w+)[^;{]*\{", t, re.M):
        i, d = m.end(), 1
        while d and i < len(t): d += {"{": 1, "}": -1}.get(t[i], 0); i += 1
        n, body = m.group(1), t[m.start():i]
        fwd = sum(len(re.findall(r"\b(?:class|struct)\s+%s\s*;" % n, x)) for x in C.values())
        if total[n] - fwd == len(re.findall(r"\b%s\b" % n, body)):
            print(f"{p}: class {n} ({body.count(';')} members)" + (" [in a SYMBOL]" if n in symbols else ""))
    for m in re.finditer(r"\b(?:struct|class)\s+(\w+)\s*;|\bextern\s[^;(]*?\b(\w+)\s*(?:\[[^;]*)?;|^\s*[\w:<>*& ]+?[\s*&](\w+)\([^;{}]*\)[^;{}]*;", t, re.M):
        n = next(g for g in m.groups() if g)
        if total[n] == 1 and n not in symbols and not re.match(r"vf\d", n): print(f"{p}: {n}")
