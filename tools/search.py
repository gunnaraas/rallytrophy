#!/usr/bin/env python3
"""Search ordinary spellings of one function for the one that gives the original's bytes.

Start from a plain form of the function in SOURCE (it need not match). The search rewrites it at random: order of operands and
statements, place and form of declarations, compound assignments, loop and if forms, float or double constants. It never writes
redundant parentheses, casts, volatile or new locals. One run of cl compiles a whole batch, so this is about 10 to 40 forms a second
per job. A form that is exact has the original's machine code, so its behaviour is right; whether it reads like an original is for
the reader to judge. Forms that are not exact may misbehave and are hints only.

usage: search.py [-j JOBS] [-t MINUTES] [-b BATCH] [-s SEED] [-x EXACT] [-a ALTERNATIVES.py] SOURCE ADDRESS
  -j  compiler runs at the same time (default 4); -t  minutes (default 10)
  -x  stop after this many exact forms (default 5)
  -a  a Python file with SITES = [(old, [new, ...]), ...]: further spellings of parts of the function, each tried in place
Writes build/search/<address>/exact<n>.cpp and best.cpp (the function only; an exact form is first reduced to the edits it needs); SOURCE is not changed.
"""
import argparse
import difflib
import hashlib
import os
import random
import re
import shutil
import subprocess
import sys
import threading
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import match  # noqa: E402
import objcmp  # noqa: E402
import permute  # noqa: E402
from securom_api_map import IMAGE_BASE  # noqa: E402
from triage import sizes_table  # noqa: E402
from try_variants import split_function  # noqa: E402

PAD = b"\x90\xcc"


def groups(line):
    """(start, end) of every bracketed group of a line, and of the right side of an assignment or a return."""
    out, stack = [], []
    for i, c in enumerate(line):
        if c in "([":
            stack.append(i + 1)
        elif c in ")]" and stack:
            out.append((stack.pop(), i))
    m = re.match(r"^\s*(?:return\s+|.*?[^=!<>]=\s+)(.*);\s*$", line)
    if m:
        out.append(m.span(1))
    return out


def split_top(s, op):
    """Split s at the operators ` op ` outside brackets; None if there are none or a weaker operator stands beside them."""
    parts, depth, last, i = [], 0, 0, 0
    weaker = (" ? ", " : ", " == ", " != ", " < ", " > ", " <= ", " >= ", " && ", " || ", ", ", " = ") + ((" + ", " - ") if op == "*" else ())
    while i < len(s):
        depth += (s[i] in "([") - (s[i] in ")]")
        if not depth:
            if s.startswith(f" {op} ", i):
                parts.append(s[last:i])
                i += 3
                last = i
                continue
            if any(s.startswith(w, i) for w in weaker):
                return None
        i += 1
    return parts + [s[last:]] if parts else None


def permute_chain(lines, rng):
    """Another order of the terms of a sum, or of the factors of a product in it."""
    cand = []
    for i, line in enumerate(lines):
        if "//" in line or '"' in line or line.lstrip().startswith("#"):
            continue
        for a, b in groups(line):
            terms = split_top(line[a:b], "+")
            if terms and not any(" - " in t for t in terms):
                cand.append((i, a, b, terms, " + "))
            pos = a
            for t in terms or [line[a:b]]:
                factors = split_top(t, "*")
                if factors:
                    cand.append((i, pos, pos + len(t), factors, " * "))
                pos += len(t) + 3
    if not cand:
        return None
    i, a, b, parts, op = rng.choice(cand)
    new = parts[:]
    rng.shuffle(new)
    if new == parts:
        new.reverse()
    lines[i] = lines[i][:a] + op.join(new) + lines[i][b:]
    return lines


def target(statement):
    """The variable a statement sets or declares, or None."""
    m = re.match(r"^\s*(?:(?:const\s+|unsigned\s+)*[A-Za-z_][\w:]*[\s*&]+)?([A-Za-z_]\w*)[\w.\->\[\]]*\s*(?:[-+*/|&^]?=(?!=)|;|\()", statement)
    return m[1] if m and m[1] != "this" else None


def independent(a, b):
    """Neither statement sets a variable that the other names (calls through pointers are not seen)."""
    return not any(t and re.search(rf"\b{t}\b", other) for t, other in ((target(a), b), (target(b), a)))


def move_statement(lines, rng):
    """Move a simple statement or declaration a few lines up or down, also into or out of a block, past lines that do not depend on it."""
    cand = permute.simple_lines(lines)
    if not cand:
        return None
    i, step = rng.choice(cand), rng.choice((-1, 1))
    j = i
    for _ in range(rng.choice((1, 1, 2, 3, 4, 6, 8))):
        if not 2 <= j + step < len(lines) - 1 or not independent(lines[i], lines[j + step]):
            break
        j += step
    if i == j:
        return None
    line = lines.pop(i)
    near = lines[min(j, len(lines) - 1)]
    indent = re.match(r"\s*", near if near.strip() not in ("{", "}") else line).group()
    lines.insert(j, indent + line.strip())
    return lines


def declare_first(lines, rng):
    """`T x = e;` to `T x;` at the start of the function, with the assignment left in place."""
    decl = re.compile(r"^(\s*)((?:const\s+|unsigned\s+)*[A-Za-z_][\w:]*[\s*]+)([A-Za-z_]\w*)\s*=\s*([^{}]*);\s*$")
    cand = [(i, decl.match(lines[i])) for i in permute.simple_lines(lines) if decl.match(lines[i])]
    if not cand:
        return None
    i, m = rng.choice(cand)
    lines[i] = f"{m[1]}{m[3]} = {m[4]};"
    first = next((k for k, l in enumerate(lines) if l.startswith("{")), 0)
    lines.insert(rng.choice((first + 1, i)), f"{'    ' if rng.random() < .5 else m[1]}{m[2]}{m[3]};")
    return lines


def join_decl(lines, rng):
    """`T x;` with a later `x = e;` to `T x = e;` there."""
    decl = re.compile(r"^\s*((?:const\s+|unsigned\s+)*[A-Za-z_][\w:]*[\s*]+)([A-Za-z_]\w*);\s*$")
    cand = [(i, decl.match(l)) for i, l in enumerate(lines) if decl.match(l) and not re.match(r"\s*(return|goto|delete)\b", l)]
    rng.shuffle(cand)
    for i, m in cand:
        for j in range(i + 1, len(lines)):
            if re.search(rf"\b{m[2]}\b", lines[j]):
                a = re.match(rf"^(\s*){m[2]} = (.*;)\s*$", lines[j])
                if a:
                    lines[j] = f"{a[1]}{m[1]}{m[2]} = {a[2]}"
                    del lines[i]
                    return lines
                break
    return None


def compound(lines, rng):
    """`a = a + b;` to `a += b;`"""
    form = re.compile(r"^(\s*)([\w.\->\[\]]+) = \2 ([-+*/]) (.*);\s*$")
    cand = [(i, form.match(l)) for i, l in enumerate(lines) if form.match(l)]
    if not cand:
        return None
    i, m = rng.choice(cand)
    if m[3] in "*/-" and re.search(r" [-+] ", m[4]):
        return None
    lines[i] = f"{m[1]}{m[2]} {m[3]}= {m[4]};"
    return lines


def inline_pointer(lines, rng):
    """`T* p = &a[i];` removed, a[i]. for p-> at every use (also a reference `T& r = a.b;`)."""
    decl = re.compile(r"^\s*(?:const\s+)?[A-Za-z_][\w:]*\s*([*&])\s*([A-Za-z_]\w*) = (&?)([\w.\->\[\]]+);\s*$")
    cand = [(i, m) for i, l in enumerate(lines) for m in [decl.match(l)] if m and (m[1] == "*") == bool(m[3])]
    if not cand:
        return None
    i, m = rng.choice(cand)
    rest = "\n".join(lines[i + 1:])
    if m[1] == "*":
        rest = re.sub(rf"(?<![\w.>])\*{m[2]}\b|(?<![\w.>]){m[2]}->", lambda u: m[4] if u[0][0] == "*" else m[4] + ".", rest)
    else:
        rest = re.sub(rf"(?<![\w.>]){m[2]}\b", lambda u: m[4], rest)
    return lines[:i] + rest.split("\n")


def share_counter(lines, rng):
    """One counter for all loops: `int i;` at the start, `for (i = ..)` in place of `for (int i = ..)`, also for a loop with another name."""
    loop = re.compile(r"\bfor \(int (\w+) = ")
    cand = [(i, loop.search(l)[1]) for i, l in enumerate(lines) if loop.search(l)]
    if not cand:
        return None
    name = rng.choice(cand)[1]
    text = re.sub(rf"\bfor \(int {name} = ", f"for ({name} = ", "\n".join(lines))
    others = sorted({n for _, n in cand} - {name})
    if others and rng.random() < .3:
        other = rng.choice(others)
        text = re.sub(rf"\b{other}\b", name, text.replace(f"for (int {other} = ", f"for ({other} = "))
    lines = text.split("\n")
    first = next((k for k, l in enumerate(lines) if l.startswith("{")), 0)
    if not any(re.match(rf"\s*int {name};", l) for l in lines):
        lines.insert(first + 1, f"    int {name};")
    return lines


def literal(lines, rng):
    """1.5f to 1.5 or back."""
    cand = [(i, m) for i, l in enumerate(lines) if "//" not in l for m in re.finditer(r"(?<![\w.])\d+\.\d+(f?)(?!\w)", l)]
    if not cand:
        return None
    i, m = rng.choice(cand)
    lines[i] = lines[i][:m.start()] + (m[0][:-1] if m[1] else m[0] + "f") + lines[i][m.end():]
    return lines


MUTATIONS = [(permute_chain, 8), (permute.commute, 3), (move_statement, 10), (declare_first, 2),
             (join_decl, 2), (permute.inline_temp, 1), (permute.flip_if, 1), (permute.loop_form, 1), (permute.expand_compound, 1),
             (compound, 1), (literal, 1), (inline_pointer, 1), (share_counter, 1)]


def alternative(sites):
    def mutate(text, rng):
        cand = [(f, forms) for forms in sites for f in forms if text.count(f) == 1]
        if not cand:
            return None
        old, forms = rng.choice(cand)
        return text.replace(old, rng.choice([f for f in forms if f != old]))
    return mutate


def distance(a, b):
    """Edit distance of two byte strings (Myers, bit-parallel)."""
    if not a or not b:
        return len(a) + len(b)
    peq = {}
    for i, c in enumerate(a):
        peq[c] = peq.get(c, 0) | 1 << i
    full, top = (1 << len(a)) - 1, 1 << len(a) - 1
    pv, mv, score = full, 0, len(a)
    for c in b:
        eq = peq.get(c, 0)
        xv, xh = eq | mv, (((eq & pv) + pv) ^ pv) | eq
        ph, mh = mv | ~(xh | pv) & full, pv & xh
        score += bool(ph & top) - bool(mh & top)
        ph, mh = (ph << 1 | 1) & full, mh << 1 & full
        pv, mv = mh | ~(xv | ph) & full, ph & xv
    return score


class Search:
    def __init__(self, o):
        self.o, self.address = o, int(o.address, 16)
        with open(o.source, encoding="latin1", newline="") as f:
            text = f.read().replace("\r\n", "\n")
        start, end = split_function(text, self.address)
        cut = match.include_block(text)
        self.includes, self.before, self.start = text[:cut], text[cut:start], text[start:end]
        self.name = next(f[1] for f in match.marked_functions(o.source) if f[0] == self.address)
        sizes = sizes_table()
        later = [e for e in sizes if e > self.address]
        self.size, self.limit = sizes[self.address], min(later) - self.address if later else None
        pe = objcmp.PE(match.TARGET_EXE)
        self.relocs = objcmp.relocations(pe)
        self.image = pe.b[pe.rva_to_off(self.address - IMAGE_BASE):]
        self.out = os.path.join(match.ROOT, "build", "search", f"{self.address:x}")
        shutil.rmtree(self.out, ignore_errors=True)
        os.makedirs(self.out)
        self.lock = threading.Lock()
        self.seen, self.codes, self.pool, self.exact = set(), {}, [], []
        self.tried = self.failed = 0
        self.sites = []
        if o.alternatives:
            g = {}
            exec(open(o.alternatives).read(), g)
            self.sites = [[old, *new] for old, new in g["SITES"]]

    def in_code(self, offset):
        return 0x401000 <= self.address + offset < 0x4E2000

    def compare(self, obj):
        """(score, built size, differing bytes); score 0 is exact. Same rule as objcmp.main()."""
        built, masked, targets = objcmp.coff_function(obj, self.name)
        built = built.rstrip(PAD)
        size = self.size
        if len(built) > size and (self.image[size] not in PAD or objcmp.aligned_relocation_table(
                built, self.image, size, self.limit, targets, self.relocs, self.address)):
            size = len(self.image[:self.limit].rstrip(PAD)) if self.limit else len(built)
        fields = {i for r in range(self.address, self.address + size) if r in self.relocs for i in range(r - self.address, r - self.address + 4)}
        key = hashlib.md5(bytes(0 if i in masked else c for i, c in enumerate(built))).digest()
        if key in self.codes:
            return self.codes[key]
        original = self.image[:size]
        masked = masked | fields
        bad = sum(1 for i in range(max(len(built), size)) if i not in masked and built[i:i + 1] != original[i:i + 1])
        if not bad and len(built) == size:
            r = (0, size, 0)
        else:
            # Zero what the linker fills in on each side; calls have a relocation in the object only, so find them by opcode in the original.
            mine = {i for t in targets for i in range(t, t + 4)}
            calls = {i for c in range(size - 4) if original[c] == 0xE8 and self.in_code(c + 5 + int.from_bytes(original[c + 1:c + 5], "little", signed=True))
                     for i in range(c + 1, c + 5)}
            r = (1 + distance(bytes(0 if i in fields or i in calls else c for i, c in enumerate(original)),
                              bytes(0 if i in mine else c for i, c in enumerate(built))), len(built), bad)
        self.codes[key] = r
        return r

    def cl(self, folder, *args):
        flags = [f for f in match.CXXFLAGS if f != "/YX" and not f.startswith("..")]
        flags.remove("/I")
        for d in ("include", "src"):
            flags += ["/I", os.path.relpath(os.path.join(match.ROOT, d), folder).replace("/", "\\")]
        return subprocess.run([os.path.join(match.ROOT, "tools", "vc6.sh"), "cl", *flags, *args], capture_output=True, text=True, cwd=folder)

    def prepare(self, n):
        folder = os.path.join(self.out, f"job{n}")
        os.makedirs(folder)
        for name, content in (("inc.pch.h", self.includes), ("inc.cpp", '#include "inc.pch.h"\n')):
            with open(os.path.join(folder, name), "w", encoding="latin1", newline="") as f:
                f.write(content)
        r = self.cl(folder, "/Ycinc.pch.h", "/Fpinc.pch", "inc.cpp")
        if r.returncode:
            sys.exit(r.stdout)
        return folder

    def evaluate(self, folder, bodies):
        names = [f"v{i}" for i in range(len(bodies))]
        for n, body in zip(names, bodies):
            obj = os.path.join(folder, n + ".obj")
            if os.path.exists(obj):
                os.remove(obj)
            with open(os.path.join(folder, n + ".cpp"), "w", encoding="latin1", newline="") as f:
                f.write('#include "inc.pch.h"\n' + self.before + body + "\n")
        self.cl(folder, "/w", "/Yuinc.pch.h", "/Fpinc.pch", *[n + ".cpp" for n in names])
        out = []
        for n in names:
            try:
                out.append(self.compare(os.path.join(folder, n + ".obj")))
            except (SystemExit, OSError):
                out.append(None)
        return out

    def variant(self, rng):
        with self.lock:
            parent = self.pool[min(int(rng.expovariate(.25)), len(self.pool) - 1)]
        text, steps = parent[2], parent[1]
        kinds, weights = zip(*MUTATIONS)
        for _ in range(rng.choice((1, 1, 1, 2, 2, 3, 5))):
            if self.sites and rng.random() < .25:
                new = alternative(self.sites)(text, rng)
            else:
                lines = rng.choices(kinds, weights)[0](text.split("\n"), rng)
                new = "\n".join(lines) if lines else None
            if new and new != text:
                text, steps = new, steps + 1
        return text, steps

    def reduce(self, folder, text):
        """Undo one edit after the other, as long as the form stays exact."""
        start = self.start.split("\n")
        while True:
            lines = text.split("\n")
            hunks = [h for h in difflib.SequenceMatcher(None, start, lines, autojunk=False).get_opcodes() if h[0] != "equal"]
            forms = ["\n".join(lines[:c] + start[a:b] + lines[d:]) for _, a, b, c, d in hunks]
            # A moved line is two hunks: undo pairs too.
            for i, (_, a, b, c, d) in enumerate(hunks):
                forms += ["\n".join(lines[:c] + start[a:b] + lines[d:e] + start[f:g] + lines[h:]) for _, f, g, e, h in hunks[i + 1:]]
            forms = forms[:240]
            results = [r for k in range(0, len(forms), 40) for r in self.evaluate(folder, forms[k:k + 40])]
            good = [f for f, r in zip(forms, results) if r and r[0] == 0]
            if not good:
                return text
            text = min(good, key=lambda f: sum(a != b for a, b in zip(f.split("\n"), start)) + abs(f.count("\n") - len(start)))

    def work(self, n):
        rng = random.Random(f"{self.o.seed}/{n}")
        folder = self.prepare(n)
        while time.time() < self.stop and len(self.exact) < self.o.exact:
            batch = []
            for _ in range(self.o.batch * 20):
                text, steps = self.variant(rng)
                key = hash(text)
                with self.lock:
                    if key in self.seen:
                        continue
                    self.seen.add(key)
                batch.append((text, steps))
                if len(batch) == self.o.batch:
                    break
            if not batch:
                break
            results = self.evaluate(folder, [t for t, _ in batch])
            exact = {self.reduce(folder, t) for (t, _), r in zip(batch, results) if r and r[0] == 0}
            with self.lock:
                self.tried += len(batch)
                for (text, steps), r in zip(batch, results):
                    if r is None:
                        self.failed += 1
                    elif r[0]:
                        self.add((r[0], steps, text, r))
                for text in exact - set(self.exact):
                    self.exact.append(text)
                    self.write(f"exact{len(self.exact)}.cpp", text)
                    diff = [d for d in difflib.unified_diff(self.start.split("\n"), text.split("\n"), n=0, lineterm="") if d[:2] not in ("--", "++", "@@")]
                    print(f"EXACT {len(self.exact)} after {self.tried} forms, reduced to:\n" + "\n".join("    " + d for d in diff), flush=True)

    def add(self, item):
        """Keep the 40 best, at most 4 with the same code, and report a new best."""
        best = self.pool[0][0] if self.pool else 10 ** 9
        same = [p for p in self.pool if p[3] == item[3]]
        if len(same) >= 4:
            self.pool.remove(max(same, key=lambda p: p[1]) if item[1] <= max(p[1] for p in same) else same[random.randrange(4)])
        self.pool.append(item)
        self.pool.sort(key=lambda p: p[:2])
        del self.pool[40:]
        if item[0] < best:
            self.write("best.cpp", item[2])
            print(f"{self.tried:8} forms: score {item[0]}, size {item[3][1]}/{self.size}, {item[3][2]} bytes differ, {item[1]} steps", flush=True)

    def write(self, name, text):
        with open(os.path.join(self.out, name), "w", encoding="latin1") as f:
            f.write(text + "\n")

    def run(self):
        folder = self.prepare("start")
        r = self.evaluate(folder, [self.start])[0]
        if r is None:
            sys.exit("the start form does not compile")
        if r[0] == 0:
            print("the start form is exact already")
            return
        self.add((r[0], 0, self.start, r))
        began = time.time()
        self.stop = began + 60 * self.o.minutes
        threads = [threading.Thread(target=self.work, args=(n,)) for n in range(self.o.jobs)]
        for t in threads:
            t.start()
        for t in threads:
            t.join()
        print(f"{self.o.source} 0x{self.address:x}: {self.tried} forms in {time.time() - began:.0f} s, {self.failed} did not compile, "
              f"{len(self.codes)} different codes, {len(self.exact)} exact, best score {self.pool[0][0]}")


def main():
    p = argparse.ArgumentParser(usage=__doc__.split("usage: ")[1])
    p.add_argument("-j", dest="jobs", type=int, default=4)
    p.add_argument("-t", dest="minutes", type=float, default=10)
    p.add_argument("-b", dest="batch", type=int, default=40)
    p.add_argument("-s", dest="seed", default="1")
    p.add_argument("-x", dest="exact", type=int, default=5)
    p.add_argument("-a", dest="alternatives")
    p.add_argument("source")
    p.add_argument("address")
    Search(p.parse_args()).run()


if __name__ == "__main__":
    main()
