#!/usr/bin/env python3
"""Compare the x87 arithmetic of our compiled functions with the original's.

--exact checks every byte-exact (FUNCTION) function for what match.py cannot see: match.py masks relocated
operands, so a swapped pair of globals or float literals, or a wrong one, still says MATCH. Both sides' x87
instructions are compared with each relocated operand resolved (floats in .rdata and literals by value, writable
globals by name / address), plus the --sym --resolve event comparison. A finding is a wrong global, constant or
operand order in our source. Not seen: float globals moved by integer instructions, and anything outside x87 code
(reloccheck.py audits all relocation targets); a swap of commutative operands shows as an operand difference but,
on purpose, not as a differing event (a+b == b+a). The last line is a SUMMARY (checked, with x87 code, skipped,
with findings); skipped functions are listed with the reason; exit status 1 if anything differs or was skipped.
2108 functions take about 4 CPU minutes: run 8 parts, 4 at a time (30-60 s each, ~2 min in all):
    for i in 0 1 2 3 4 5 6 7; do echo $i; done | xargs -P4 -I{} sh -c 'python3 -I tools/x87check.py --exact --part {}/8 > build/x87-{}.log'; cat build/x87-?.log
--check SRC:ADDR ... does the same for the named functions. Run match.py first (all of src/: the globals'
addresses are learned from every object).

The other modes are for NONMATCHING work (on an exact function they can report differences that are none:
writable globals are all 'G' without --resolve, and the default mode disassembles trailing jump tables).
The default aligns the original's and the built object's x87 instruction streams (memory operands masked
for alignment) and reports the differing chunks that contain arithmetic (fadd/fsub/fmul/fdiv),
with real operands, so wrong sum association, dropped terms or wrong fields stand out from
pure spill/stack-slot noise. Run match.py on the source first so build/obj is current.

--sym evaluates the x87 stack symbolically instead: every float store to a field, global or call
argument, every fist and every float compare becomes an event holding its expression tree
(a+b == b+a and a*b == b*a, but (a+b)+c != a+(b+c)); the event lists are aligned and only
events whose trees differ are printed. Frame slots are tracked relative to the entry esp, so
ebp and esp frames compare (an aligned frame's `and esp,-8` is ignored); the prologue (SEH frame,
saved registers, locals) is not taken for call arguments. Spilled values are forwarded; locals
read before any write and call results are renamed by first use within each event (L0.., R0..).
Float constants are compared by value: the original's .rdata operands are read from the exe, the
object's relocations resolve __real@ literals, read-only data defined in the object and
DAT_xxxxxxxx externs (read from the exe); writable globals are 'G'. An integer immediate stored to
a slot and read back as a float (mov [x],0x3f800000) is its float value. Control flow is walked
linearly: frame/field memory at a jump target reached after jmp/ret is restored from the jump,
values that disagree where a jump meets fall-through become phi(..), and a call forgets frame
slots within 0x40 bytes of any lea'd slot. A function whose esp or x87 depth disagrees at a jump
target is marked 'unreliable'. Every event carries its address (original VA / object offset).

--resolve (with --sym, 2026-12-20) names writable globals by their original address (@<hex>) instead of 'G': the
object's relocations are resolved the way reloccheck.py / relocset.py do (insdiff.fill), so a float sum of globals
in another association, or a wrong global, shows as a differing event (VC6 re-associates `a + b + c`; the masked
compare and 'G' hide it). It also takes float stores into a local Vec3 whose address is passed on (a frame slot
within 12 bytes after a lea'd one) as '&slot' events, so sums written into p.x / q.y before Call(&p, &q) are
compared too. Survey of build/obj first: ~15 s.

--locals (with --sym, 2026-12-20) gives stack locals and call results one name for the whole function instead of
renaming them per event (L0, R0 restart in every event), so a sum of three plain locals, or of one member through
three local pointers, compares by its grouping. The frame layouts differ, so a local is named by what it is, not
where it sits: a call forgets only the 12 bytes after a lea'd slot (a local Vec3 passed by pointer), so a
temporary spilled across a call stays its expression tree; a local struct read back (a slot within 0x40 bytes
after a lea'd one) is V<n>+<offset>, n = rank of its base's first lea in the code; any other
local read before a write is S<n> (first appearance), call results R<n> (call order among those that reach an
event). Commutative operands are re-sorted after renaming; '&slot' events are keyed by the offset in their local
only ('&slot+0x4'). It also lists, per function, every sum or product of three or more terms that both sides
compute but group differently, anywhere in the function ('regrouped': orig address | built offset | orig grouping
| built grouping, each term flattened; --quiet: the counts), which is the re-association check (it also reads every
float store into the frame, so a sum put into a local matrix that only a call reads is compared, 2026-12-24), and every a - b
or a / b that one side computes as b - a / b / a ('swapped'; (a - b)^2 vs (b - a)^2 is such a pair with the same
value); a grouping one side has at several sites is paired with each of the other side's. Shortcuts: a struct
larger than 12 bytes filled by a call reads back the value stored before the call (if any), and a scalar local
inside a struct's 0x40-byte window is named from that struct -- read such pairs in insdiff. Default output
(without --locals) is unchanged.

usage: x87check.py --exact [--part I/N] [--quiet]
       x87check.py --check [--quiet] SRC:ADDR ...
       x87check.py [--all] [--quiet] [--sym [--list] [--resolve] [--locals]] [SRC:ADDR ...]
  --exact  check every FUNCTION-marked function (see above); --part I/N: only the I-th of N slices (from 0)
  --check  the same check for the named functions
  --all    every function listed in analysis/nonmatching-triage.md
  --quiet  one summary line per function (arithmetic chunks / differing events)
  --sym    compare expression trees of float stores and compares (see above)
  --list   with --sym: one line per differing event, `orig_addr | built_off | orig tree | built tree`
           (aligned pairs in order; an unpaired side is '-')
  --locals with --sym: one name per stack local / call result for the whole function, plus the
           'regrouped' / 'swapped' lists (see above)
"""
import difflib
import functools
import glob
import hashlib
import math
import os
import re
import subprocess
import sys
import struct
import tempfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from asm_helpers import ROOT, pe_reader  # noqa: E402
from insdiff import fill, labelled  # noqa: E402
from match import marked_functions  # noqa: E402
from objcmp import coff_function, disasm as objcmp_disasm  # noqa: E402
from reloccheck import NAMED, embedded_address, survey  # noqa: E402
from triage import original_size, sizes_table  # noqa: E402

X87 = re.compile(r"^f(add|sub|mul|div|ld|st|xch|chs|sqrt|com|ucom|abs)")
ARITH = re.compile(r"^f(add|sub|mul|div)")


def x87(blob):
    """Return [(masked, real)] for the x87 instructions in a code blob."""
    with tempfile.NamedTemporaryFile(suffix=".bin") as f:
        f.write(blob)
        f.flush()
        out = subprocess.run(["objdump", "-D", "-b", "binary", "-mi386", "-Mintel", f.name],
                             capture_output=True, text=True).stdout
    seq = []
    for line in out.splitlines():
        if line.count("\t") < 2:
            continue
        ins = line.split("\t")[-1].strip()
        op = ins.split()[0] if ins else ""
        if X87.match(op):
            ops = ins[len(op):].strip()
            seq.append((f"{op} {'mem' if 'PTR' in ops else ops}".strip(), ins.replace("DWORD PTR ", "")))
    return seq


@functools.lru_cache(maxsize=None)
def markers(source):
    return {a: n for a, n, _ in marked_functions(os.path.join(ROOT, source))}


def obj_path(source):
    return os.path.join(ROOT, "build", "obj", os.path.splitext(os.path.basename(source))[0] + ".obj")


def locate(source, address):
    """(COFF name selector, object path, original size) of one marked function; ValueError says what is missing.
    The size is the matcher's (triage.original_size): it covers catch handlers and jump tables."""
    if not os.path.exists(os.path.join(ROOT, source)):
        raise ValueError(f"no source file {source}")
    if address not in markers(source):
        raise ValueError(f"no FUNCTION/NONMATCHING marker with a definition for this address in {source}")
    obj = obj_path(source)
    if not os.path.exists(obj):
        raise ValueError(f"no object {os.path.relpath(obj, ROOT)} (run match.py on the source)")
    if address not in sizes_table():
        raise ValueError("address not in analysis/functions.csv or functions_extra.csv")
    return markers(source)[address], obj, original_size(obj, markers(source)[address], address)


def check(exe, off, source, address, size):
    symbol, obj, _ = locate(source, address)
    o = x87(exe[off(address):off(address) + size])
    b = x87(coff_function(obj, symbol)[0])
    sm = difflib.SequenceMatcher(a=[m for m, _ in o], b=[m for m, _ in b], autojunk=False)
    chunks = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != "equal" and any(ARITH.match(m) for m, _ in o[i1:i2] + b[j1:j2]):
            chunks.append(([r for _, r in o[max(0, i1 - 4):i2 + 2]], [r for _, r in b[max(0, j1 - 4):j2 + 2]]))
    return len(o), len(b), chunks


REGS = ("eax", "ebx", "ecx", "edx", "esi", "edi", "ebp", "esp")
IMM = re.compile(r"0x[0-9a-f]+|\d+")


def disasm(blob):
    """Return [(address, mnemonic, operand text)] for every instruction in a code blob."""
    seq = []
    for a, t in objcmp_disasm(blob):
        op, _, ops = t.partition(" ")
        seq.append((a, op, ops.strip()))
    return seq


def text(t):
    if not isinstance(t, tuple):
        return str(t)
    if t[0] == "@" and t[1] == "frame":
        return "&" + Sym.name(t[1:])  # address of a stack slot
    if t[0] == "@":
        return t[1] + (f"{t[2]:+#x}" if t[2] else "") if t[1] else f"{t[2]:#x}"
    if len(t) == 2:
        return f"{t[0]}({text(t[1])})"
    return f"({text(t[1])} {t[0]} {text(t[2])})"


def arith(base, x, y):
    if base in ("fadd", "fmul"):
        a, b = sorted((x, y), key=repr)  # commutative only, never re-associated
        return ("+" if base == "fadd" else "*", a, b)
    if base.endswith("r"):
        x, y = y, x
    return ("-" if base.startswith("fsub") else "/", x, y)


class Sym:
    """Linear symbolic walk of one function: integer registers, frame slots and the x87 stack.

    Integer values that may be addresses are ('@', base, offset); esp starts as the frame
    pointer, so ebp and esp frames give the same slot names (offsets from the entry esp)."""

    def __init__(self, const=lambda addr, nxt, ops: "G", stable=False):
        self.const = const    # (insn address, next address, operand text) -> constant label or 'G'
        self.stable = stable  # --locals: a call forgets only the 12 bytes after a lea'd local (stable_events)
        self.cur = self.nxt = 0
        self.prologue = True
        self.leas = set()     # frame offsets whose address was taken (lea)
        self.lea_order = []   # the same in order of their first lea in the code (--locals)
        self.msaved = {}      # jump target -> frame/field memory at the jump
        self.reg = {r: ("@", r + "0", 0) for r in REGS}
        self.reg["ecx"] = ("@", "this", 0)
        self.reg["esp"] = ("@", "frame", 0)
        self.pushed = 0       # bytes pushed since the last call (its arguments)
        self.skip_add = 0     # the call just popped its arguments; ignore a cdecl `add esp`
        self.mem, self.st, self.ev = {}, [], []
        self.fstores = []     # float stores to frame slots: (address, offset, value), see events(slots=True)
        self.ncall, self.bad = 0, 0
        self.saved = {}       # jump target -> (esp, ebp, x87 stack)

    @staticmethod
    def ptr(v):
        return v[1:] if isinstance(v, tuple) and v[0] == "@" else (text(v), 0)

    def key(self, ops):
        """Canonical memory operand (base, offset); base 'frame' = entry esp, 'abs' = absolute (read as 'G')."""
        m = re.search(r"\[(.*)\]", ops)
        if "fs:" in ops or not m:
            return ("fs", 0) if "fs:" in ops else ("abs", self.const(self.cur, self.nxt, ops) if "ds:" in ops else "G")
        base, off, rest = None, 0, []
        for t in re.findall(r"[+-]?[^+-]+", m.group(1).replace(" ", "")):
            sign, v = (-1, t[1:]) if t[0] == "-" else (1, t.lstrip("+"))
            if IMM.fullmatch(v):
                off += sign * int(v, 0)
            elif v in REGS and base is None:
                base, o = self.ptr(self.reg[v])
                off += o
            else:
                r, _, scale = v.partition("*")
                rest.append(text(self.reg.get(r, r)) + ("*" + scale if scale else ""))
        base = "+".join([base or "abs"] + rest) if rest else base or "abs"
        return (base, off)

    def load(self, k):
        if k in self.mem:
            return self.mem[k]
        return self.name(k)

    @staticmethod
    def name(k):
        base, off = k
        if base == "frame":
            return f"arg{off:+#x}" if off > 0 else f"loc{off:+#x}"
        if base in ("abs", "fs"):
            return (off if isinstance(off, str) else "G") if base == "abs" else base
        return f"M[{base}{off:+#x}]" if off else f"M[{base}]"

    def store(self, k, v, fpu):
        isfloat = fpu or isinstance(v, tuple) and v[0] != "@"
        if k[0] == "abs":
            if isfloat:
                self.ev.append((self.cur, self.name(k), v))  # never forwarded
            return
        self.mem[k] = v
        if isfloat and k[0] != "frame":
            self.ev.append((self.cur, self.name(k), v))
        elif isfloat and self.esp() <= k[1] < self.esp() + self.pushed:
            self.ev.append((self.cur, "arg", v))  # outgoing call argument
        elif isfloat:
            self.fstores.append((self.cur, k[1], v))

    def esp(self):
        b, o = self.ptr(self.reg["esp"])
        return o if b == "frame" else 0

    def top(self, i=0):
        return self.st[-1 - i] if len(self.st) > i else f"ret{self.ncall}"

    def put(self, i, v):
        while len(self.st) <= i:
            self.st.insert(0, f"ret{self.ncall}")
        self.st[-1 - i] = v

    def pop(self):
        return self.st.pop() if self.st else f"ret{self.ncall}"

    @staticmethod
    def sti(t):
        m = re.fullmatch(r"st\((\d)\)", t)
        return int(m.group(1)) if m else 0

    def value(self, a):
        if a in REGS:
            return self.reg[a]
        if "[" in a or "ds:" in a:
            return self.load(self.key(a))
        return ("@", "", int(a, 0)) if IMM.fullmatch(a) else a

    def add(self, r, n):
        b, o = self.ptr(self.reg[r])
        self.reg[r] = ("@", b, o + n)

    def step(self, addr, op, ops, after_jump, nxt=0):
        self.cur, self.nxt = addr, nxt
        if addr in self.msaved:
            if after_jump:  # reached only by a jump: memory is what it was at the jump
                self.mem = dict(self.msaved[addr])
            else:  # a merge: values the two paths disagree on are unknown
                for k in set(self.msaved[addr]) | set(self.mem):
                    if self.msaved[addr].get(k) != self.mem.get(k):
                        self.mem[k] = "phi(" + ("slot" if k[0] == "frame" else self.name(k)) + ")"
        if addr in self.saved:
            esp, ebp, st = self.saved[addr]
            if after_jump:
                self.reg["esp"], self.reg["ebp"], self.st = esp, ebp, list(st)
            elif esp != self.reg["esp"] or len(st) != len(self.st):
                self.bad += 1
        args = [a.strip() for a in ops.split(",")] if ops else []
        if self.prologue and not (op in ("push", "sub", "and") or op == "mov" and ("fs:" in ops or ops == "ebp,esp")):
            self.prologue, self.pushed = False, 0  # SEH frame, saved registers and locals are not arguments
        skip, self.skip_add = self.skip_add, 0
        if op.startswith("j") or op == "loop":
            if IMM.fullmatch(ops):
                self.saved.setdefault(int(ops, 16), (self.reg["esp"], self.reg["ebp"], list(self.st)))
                self.msaved.setdefault(int(ops, 16), dict(self.mem))
        elif op.startswith("f"):
            self.fpu(op, args, ops, "[" in ops or "ds:" in ops)
        elif op == "push":
            v = self.value(ops)
            self.add("esp", -4)
            self.pushed += 4 * (v != ("@", ops + "0", 0))  # saving a callee-saved register is not an argument
            self.store(("frame", self.esp()), v, False)
        elif op == "pop":
            if ops in REGS:
                self.reg[ops] = self.mem.get(("frame", self.esp()), "popped")
            self.add("esp", 4)
            self.pushed = max(0, self.pushed - 4)
        elif op == "call":
            self.ncall += 1
            self.add("esp", self.pushed)  # thiscall/stdcall callee pops its arguments
            self.skip_add, self.pushed = self.pushed, 0
            for r in ("eax", "ecx", "edx"):
                self.reg[r] = f"ret{self.ncall}"
            # shortcut: a lea'd slot is assumed to cover 0x40 bytes; track object sizes if that bites
            # (--locals: only a local struct's 12 bytes, so a temporary spilled across the call keeps its value)
            self.mem = {k: v for k, v in self.mem.items()
                        if k[0] == "frame" and not any(o <= k[1] < o + (12 if self.stable and k[1] < 0 else 0x40)
                                                       and (k[1] < 0) == (o < 0) for o in self.leas)}
        elif op == "leave":
            self.reg["esp"] = self.reg["ebp"]
            self.reg["ebp"] = self.mem.get(("frame", self.esp()), "popped")
            self.add("esp", 4)
        elif op in ("add", "sub") and len(args) == 2 and args[0] in REGS and IMM.fullmatch(args[1]):
            n = int(args[1], 0) * (1 if op == "add" else -1)
            if args[0] == "esp":
                if skip and n > 0:
                    return
                self.pushed = max(0, self.pushed - n)
            self.add(args[0], n)
        elif op in ("mov", "movsx", "movzx") and len(args) == 2:
            v = self.value(args[1])
            if args[0] in REGS:
                self.reg[args[0]] = v
            else:
                self.store(self.key(args[0]), v, False)
        elif op == "lea" and len(args) == 2 and args[0] in REGS:
            k = self.key(args[1])
            self.reg[args[0]] = ("@",) + k
            if k[0] == "frame":
                if k[1] not in self.leas:
                    self.lea_order.append(k[1])
                self.leas.add(k[1])
        elif op == "and" and args and args[0] == "esp":
            return  # aligned frame (and esp,-8): keep entry-esp offsets; esp slots are off by the padding only
        elif op == "xor" and len(args) == 2 and args[0] == args[1] and args[0] in REGS:
            self.reg[args[0]] = ("@", "", 0)
        elif op in ("cmp", "test"):
            for v in {repr(self.value(a)): self.value(a) for a in args}.values():
                if isinstance(v, tuple) and v[0] != "@":
                    self.ev.append((self.cur, "bits", v))  # integer compare of a float's bits
        elif args and args[0] in REGS:
            v = f"{op}({','.join(text(self.value(a)) for a in args)})"
            # integer hashing (MD5) doubles such a string at every instruction: keep a long one as its digest
            self.reg[args[0]] = v if len(v) < 200 else "int_" + hashlib.md5(v.encode()).hexdigest()[:8]
        elif args and "[" in args[0]:
            self.mem.pop(self.key(args[0]), None)

    def fload(self, ops):
        """A float memory operand; an integer immediate stored there (mov [x],0x3f800000) is its float value."""
        v = self.load(self.key(ops))
        if isinstance(v, tuple) and v[:2] == ("@", "") and "DWORD" in ops:
            return label(struct.unpack("<f", struct.pack("<I", v[2] & 0xffffffff))[0], False)
        return v

    def fpu(self, op, args, ops, mem):
        base = op[:-1] if op.endswith("p") and op not in ("fcomp", "fucomp", "fcompp", "fucompp") else op
        if op in ("fld", "fild"):
            v = (self.load(self.key(ops)) if op == "fild" else self.fload(ops)) if mem else self.top(self.sti(args[0]))
            self.st.append(("int", v) if op == "fild" else v)
        elif op in ("fld1", "fldz"):
            self.st.append("1" if op == "fld1" else "0")
        elif base in ("fst", "fist"):
            v = ("fist", self.top()) if base == "fist" else self.top()
            if mem:
                self.store(self.key(ops), v, True)
            else:
                self.put(self.sti(args[0]), v)
            if op.endswith("p"):
                self.pop()
        elif base in ("fadd", "fsub", "fsubr", "fmul", "fdiv", "fdivr"):
            if mem:
                d, x, y = 0, self.top(), self.fload(ops)
            else:
                args = args or ["st(1)", "st"]
                args = args if len(args) == 2 else ["st", args[0]]
                d = self.sti(args[0])
                x, y = self.top(d), self.top(self.sti(args[1]))
            self.put(d, arith(base, x, y))
            if op.endswith("p"):
                self.pop()
        elif op == "fxch":
            i = self.sti(args[0]) if args else 1
            a, b = self.top(), self.top(i)
            self.put(0, b)
            self.put(i, a)
        elif op in ("fchs", "fabs", "fsqrt", "fsin", "fcos", "frndint"):
            self.put(0, (op[1:], self.top()))
        elif op == "fpatan":
            x = self.pop()
            self.put(0, ("atan2", self.top(), x))
        elif op.startswith(("fcom", "fucom")):
            other = self.fload(ops) if mem else self.top(self.sti(args[0]) if args else 1)
            self.ev.append((self.cur, "cmp", tuple(sorted((self.top(), other), key=repr))))
            for _ in range(op.count("p")):
                self.pop()
        elif op == "ftst":
            self.ev.append((self.cur, "cmp", (self.top(), "0")))


def real(name):
    """Value label of an MSVC literal __real@4@<80-bit hex> (float) / __real@8@... (double)."""
    size, h = name.split("@")[1], int(name.split("@")[2], 16)
    e, mant = (h >> 64) & 0x7fff, h & ((1 << 64) - 1)
    v = (-1) ** (h >> 79) * math.ldexp(mant, e - 16383 - 63) if e else 0.0
    return label(v, size == "8")


def label(v, double):
    if double:
        return f"{v:.17g}d"
    return f"{struct.unpack('<f', struct.pack('<f', v))[0]:.9g}"


def rdata(exe):
    """(start, end) VAs of the original's .rdata, where its float constants live."""
    pe = struct.unpack_from("<I", exe, 0x3c)[0]
    count, opt = struct.unpack_from("<H", exe, pe + 6)[0], struct.unpack_from("<H", exe, pe + 20)[0]
    base = struct.unpack_from("<I", exe, pe + 52)[0]
    for i in range(count):
        name, vs, rva = struct.unpack_from("<8sII", exe, pe + 24 + opt + 40 * i)
        if name.rstrip(b"\0") == b".rdata":
            return base + rva, base + rva + vs
    return 0, 0


def exe_const(exe, off, rd, resolve=False):
    """Constant resolver for the original: .rdata float/double operands become their value.
    Other absolute operands are 'G', or @<address> with `resolve`."""
    def const(addr, nxt, ops, va=None):
        m = re.search(r"ds:(0x[0-9a-f]+)", ops)
        va = int(m.group(1), 16) if va is None else va
        if not rd[0] <= va < rd[1] or not re.search(r"[DQ]WORD PTR", ops):
            return "@%x" % va if resolve else "G"  # writable data (or an integer/80-bit operand): not a constant
        q = "QWORD" in ops
        return label(struct.unpack_from("<d" if q else "<f", exe, off(va))[0], q)
    return const


def obj_rodata(path):
    """{symbol: bytes from its definition on} for symbols defined in a read-only section of a COFF object."""
    b = open(path, "rb").read()
    _, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", b, 0)
    secs = [struct.unpack_from("<8sIIIIIIHHI", b, 20 + optsz + 40 * i) for i in range(nsec)]
    out, i = {}, 0
    while i < nsym:
        off = symptr + 18 * i
        raw = b[off:off + 8]
        if raw[:4] == b"\0\0\0\0":
            s = symptr + 18 * nsym + struct.unpack_from("<I", raw, 4)[0]
            raw = b[s:b.index(b"\0", s)]
        value, secnum, _, _, naux = struct.unpack_from("<IhHBB", b, off + 8)
        if 0 < secnum <= nsec and not secs[secnum - 1][9] & 0x80000000 and secs[secnum - 1][4]:
            start = secs[secnum - 1][4] + value  # initialised, not IMAGE_SCN_MEM_WRITE
            out[raw.rstrip(b"\0").decode()] = b[start:start + 8]
        i += 1 + naux
    return out


def obj_const(targets, exe_c, rodata):
    """Constant resolver for the object: __real@ literals, read-only data defined in the object
    and DAT_xxxxxx externs (read from the exe) via relocations."""
    def const(addr, nxt, ops):
        t = next((targets[k] for k in range(addr, nxt) if k in targets), "")
        if t.startswith("__real@"):
            return real(t)
        if t in rodata and re.search(r"[DQ]WORD PTR", ops):
            q = "QWORD" in ops
            return label(struct.unpack_from("<d" if q else "<f", rodata[t].ljust(8, b"\0"))[0], q)
        va = embedded_address(t) if t else None  # _DAT_x, C++ ?DAT_x@@3MA, or a name in analysis/globals.csv
        return exe_c(addr, nxt, ops, va) if va is not None else "G"
    return const


def walk(blob, const=None, slots=False, stable=False):
    """The symbolic walk of one function: (Sym, [(address, key, tree, slot offset or None)])."""
    s = Sym(const, stable) if const else Sym(stable=stable)
    prev = ""
    dis = disasm(blob)
    for i, (addr, op, ops) in enumerate(dis):
        if prev == "ret" and all(t < addr for t in s.saved):
            break  # end of the body: what follows (EH funclets, padding) is not this function
        s.step(addr, op, ops, prev in ("jmp", "ret"), dis[i + 1][0] if i + 1 < len(dis) else len(blob))
        prev = op
    ev = [(a, k, v, None) for a, k, v in s.ev]
    if slots:
        ev = sorted(ev + [(a, "&slot", v, o) for a, o, v in s.fstores if any(l <= o < l + 12 for l in s.leas)],
                    key=lambda e: e[0])
    return s, ev


def events(blob, const=None, base=0, slots=False):
    """Return ([(address, event string)], unreliability count) for one function's code.
    `slots`: float stores into a frame slot within 12 bytes after a lea'd one (a local Vec3 passed by pointer) are
    events too, keyed '&slot'."""
    s, ev = walk(blob, const, slots)
    def ren(t):  # stack slots and call numbers differ between builds: name them by first use in the event
        t, names = text(t), {}
        for m in re.findall(r"loc-0x[0-9a-f]+|\bret\d+", t):
            names.setdefault(m, f"L{len(names)}" if m[0] == "l" else f"R{len(names)}")
        return re.sub(r"loc-0x[0-9a-f]+|\bret\d+", lambda m: names[m.group(0)], t)
    out = []
    for a, k, v, _ in ev:
        if k == "cmp":
            out.append((a + base, "cmp " + " ? ".join(ren(x) for x in v)))
        else:
            out.append((a + base, f"{ren(k)} = {ren(v)}"))
    return out, s.bad


LOCAL = re.compile(r"loc-0x[0-9a-f]+|\bret\d+")


def parts(k, v, o):
    """The raw texts of one event's key / value (or a compare's two operands)."""
    if k == "cmp":
        return [text(x) for x in v]
    return [text(k) if o is None else "&" + Sym.name(("frame", o)), text(v)]


def stable_events(so, eo, sb, eb, base):
    """--locals: both sides' events as (address, string) with one name per local / call result for the function.

    The walk (Sym.stable) keeps spilled temporaries across calls, so the locals left are read before any write:
    a slot within 0x40 bytes after a lea'd one is (nearest lea'd base, offset), V<n>+<offset>, the bases numbered
    by the order of the first lea of each lea'd slot in the code (calls pass them in program order, so it does not
    depend on the load order of a sum); any other local is S<n> by first appearance; call results are R<n> by
    call order among those that reach an event. '&slot' events (stores into a lea'd local) are keyed by the offset
    in that local only ('&slot+0x4').

    The third and fourth items are every float store into the frame, named the same way, for regrouped() only: a sum
    stored into a local struct beyond its first 12 bytes (a matrix's position row) is no '&slot' event, and if only
    a call reads it, no other event holds it. They are not aligned as events, since spills differ between builds."""
    def side(sym, ev):
        rets = sorted({int(n[3:]) for _, k, v, o in ev for p in parts(k, v, o) for n in LOCAL.findall(p)
                       if n[0] == "r"})
        stores = [(a, "&frame", v, None) for a, _, v in sym.fstores]
        rets += sorted({int(n[3:]) for _, _, v, _ in stores for n in LOCAL.findall(text(v)) if n[0] == "r"}
                       - set(rets))  # after the events' own, whose names stay as they are
        singles, memo = [], {}

        def lea_base(o, size=12):
            cands = [l for l in sym.leas if l <= o < l + size]
            return max(cands) if cands else None

        def nm(n):
            if n not in memo:
                o = int(n[3:], 16) if n[0] == "l" else 0
                l = lea_base(o, 0x40) if n[0] == "l" else None
                if n[0] == "r":
                    memo[n] = "R%d" % rets.index(int(n[3:]))
                elif l is None:
                    singles.append(n)
                    memo[n] = "S%d" % (len(singles) - 1)
                else:
                    memo[n] = f"V{sym.lea_order.index(l)}" + (f"{o - l:+#x}" if o != l else "")
            return memo[n]

        def canon(t):  # rename the leaves, then sort commutative operands by their new names
            if not isinstance(t, tuple) or t[0] == "@":
                return LOCAL.sub(lambda m: nm(m.group(0)), text(t))
            if len(t) == 2:
                return (t[0], canon(t[1]))
            a, b = canon(t[1]), canon(t[2])
            if t[0] in ("+", "*"):
                a, b = sorted((a, b), key=repr)
            return (t[0], a, b)
        out = []
        for a, k, v, o in ev + stores:
            if k == "cmp":
                xs = sorted((canon(x) for x in v), key=repr)
                e = Event("cmp " + " ? ".join(text(x) for x in xs))
            else:
                l = lea_base(o) if o is not None else None
                key = canon(k) if o is None else "&slot" + (f"{o - l:+#x}" if l is not None and o != l else "")
                xs = [canon(v)]
                e = Event(f"{text(key)} = {text(xs[0])}")
            e.chains = [c for x in xs for c in chains(x)]
            out.append((a, e))
        return out[:len(ev)], out[len(ev):]
    (o, ho), (b, hb) = side(so, eo), side(sb, eb)
    return [(a + base, e) for a, e in o], b, [(a + base, e) for a, e in ho], hb


class Event(str):
    """An event string (--locals) that also carries `chains`: [(terms, grouping)] for every sum / product of three
    or more terms in it (see chains)."""
    chains = ()


def flat(t):
    """Text of a tree with every sum / product chain flattened into one sorted operand list."""
    if not isinstance(t, tuple):
        return t
    if len(t) == 2:
        return f"{t[0]}({flat(t[1])})"
    if t[0] not in ("+", "*"):
        return f"({flat(t[1])} {t[0]} {flat(t[2])})"
    return "{" + f" {t[0]} ".join(sorted(flat(x) for x in terms(t))) + "}"


def terms(t):
    """The operands of the maximal + or * chain rooted at t."""
    out, todo = [], [t]
    while todo:
        x = todo.pop()
        if isinstance(x, tuple) and len(x) == 3 and x[0] == t[0]:
            todo += [x[1], x[2]]
        else:
            out.append(x)
    return out


def chains(t):
    """[(terms key, grouping text)] for every + / * chain of three or more terms in a canonical tree, and for every
    - / division (key: both operands, grouping: their order). The grouping shows the chain's own parentheses with
    each term flattened, so an inner chain's grouping does not repeat in the outer one."""
    if not isinstance(t, tuple):
        return []
    if len(t) == 2:
        return chains(t[1])
    out = []
    if t[0] in ("+", "*"):
        ts = terms(t)
        if len(ts) >= 3:
            def shape(x):
                if isinstance(x, tuple) and len(x) == 3 and x[0] == t[0]:
                    a, b = sorted((shape(x[1]), shape(x[2])))
                    return f"({a} {t[0]} {b})"
                return flat(x)
            out.append((t[0] + " " + " , ".join(sorted(flat(x) for x in ts)), shape(t)))
        for x in ts:
            out += chains(x)
        return out
    if t[0] in ("-", "/"):
        a, b = flat(t[1]), flat(t[2])
        out.append((t[0] + " " + " , ".join(sorted((a, b))), f"({a} {t[0]} {b})"))
    return out + chains(t[1]) + chains(t[2])


def regrouped(o, b):
    """--locals: [(kind, orig address, built offset, orig grouping, built grouping)] for each sum / product of three
    or more terms that both sides compute but group differently ('regrouped') and each difference or quotient of
    the same two operands taken in the other order ('swapped'), anywhere in the function, not only in differing
    events (check_sym adds every float store into the frame); the first address of each grouping is given."""
    def table(ev):
        t = {}
        for a, e in ev:
            for key, shape in e.chains:
                t.setdefault(key, {}).setdefault(shape, a)
        return t
    to, tb = table(o), table(b)
    out = []
    for key in to:
        if key in tb and set(to[key]) != set(tb[key]):  # a grouping one side lacks, against the other's
            only_o, only_b = set(to[key]) - set(tb[key]), set(tb[key]) - set(to[key])
            for so in sorted(only_o or to[key]):
                for sb in sorted(only_b or tb[key]):
                    if so != sb:
                        out.append(("swapped" if key[0] in "-/" else "regrouped", to[key][so], tb[key][sb], so, sb))
    return sorted(out, key=lambda r: r[1:])


def check_sym(exe, off, source, address, size, survey=None, stable=False):
    """Return (orig count, built count, [(orig [(addr, ev)], built [(off, ev)])], unreliability).
    With a reloccheck.survey() result, globals are compared by resolved address (--resolve). With `stable`
    (--locals) the events use function-wide local names and a fifth item is the regrouped() list."""
    symbol, obj, _ = locate(source, address)
    exe_c = exe_const(exe, off, rdata(exe), survey is not None)
    image = exe[off(address):off(address) + size]
    blob, _, targets = coff_function(obj, symbol)
    obj_c = obj_const(targets, exe_c, obj_rodata(obj))
    if survey is not None:  # both sides with every relocated field holding its original target
        image, _, blob, bfields = fill(obj, symbol, survey["pe"], address, size, survey)
        labels = {v: lab for v, lab in bfields.values() if not lab.startswith("@")}

        def obj_c(addr, nxt, ops, plain=obj_c):
            t = next((targets[k] for k in range(addr, nxt) if k in targets), "")
            m = re.search(r"ds:(0x[0-9a-f]+)", ops)
            if t.startswith("__real@") or not m:
                return plain(addr, nxt, ops)
            return labels.get(int(m.group(1), 16)) or exe_c(addr, nxt, ops)
    if stable:
        so, eo = walk(image, exe_c, survey is not None, True)
        sb, eb = walk(blob, obj_c, survey is not None, True)
        o, b, stores_o, stores_b = stable_events(so, eo, sb, eb, address)
        bad_o, bad_b = so.bad, sb.bad
    else:
        o, bad_o = events(image, exe_c, address, survey is not None)
        b, bad_b = events(blob, obj_c, 0, survey is not None)
    sm = difflib.SequenceMatcher(a=[e for _, e in o], b=[e for _, e in b], autojunk=False)
    diffs = [(o[i1:i2], b[j1:j2]) for tag, i1, i2, j1, j2 in sm.get_opcodes() if tag != "equal"]
    if stable:
        return len(o), len(b), diffs, bad_o + bad_b, regrouped(o + stores_o, b + stores_b)
    return len(o), len(b), diffs, bad_o + bad_b


def code_end(dis, address, size):
    """Offset where a function's instructions end: its first jump table (`jmp [reg*4+table]`), else `size`."""
    tables = [int(m.group(1), 16) - address for _, t in dis
              for m in [re.match(r"jmp\s+DWORD PTR \[\w+\*4\+0x([0-9a-f]+)\]", t)] if m]
    return min([t for t in tables if 0 < t < size] + [size])


def operands(exe, off, rd, source, address, survey, names):
    """(number of x87 instructions, [(orig address, orig instruction, built offset, built instruction)]).

    Both sides' x87 instructions with every relocated operand resolved to its original target (insdiff.fill):
    a float or double in .rdata (or a literal) is shown as its value, a writable global by its address and name.
    A pair that differs, or an unpaired instruction ('-'), is a wrong global, constant, field or operand order.
    This is what match.py cannot see in an exact function, where only relocated operands can differ."""
    symbol, obj, size = locate(source, address)
    image, ofields, code, bfields = fill(obj, symbol, survey["pe"], address, size, survey)
    for k, t in coff_function(obj, symbol)[2].items():
        if t.startswith("__real@") and k in bfields:  # a literal is its value: fill() may have placed it on any
            bfields[k] = (bfields[k][0], "const " + real(t))  # original address holding the same bytes
    orig = labelled(image, address, ofields)
    built = [(a - address, t) for a, t in labelled(code, address, bfields)]
    end = code_end(objcmp_disasm(image, address), address, size)
    orig = [(a, t) for a, t in orig if a < address + end]
    end = code_end(objcmp_disasm(code, address), address, len(code))  # the build's own table (it may be longer)
    built = [(a, t) for a, t in built if a < end]

    def show(t):
        width = "QWORD" if "QWORD PTR" in t else "DWORD"

        def one(m):
            va = int(m.group(1), 16)
            if rd[0] <= va < rd[1] and re.search(r"[DQ]WORD PTR", t):
                q = width == "QWORD"
                return "const " + label(struct.unpack_from("<d" if q else "<f", exe, off(va))[0], q)
            return names.get(va, "@" + m.group(1))
        return re.sub(r"@([0-9a-f]+)", one, re.sub(r"\s+", " ", t))

    o = [(a, show(t)) for a, t in orig if t.startswith("f") and not t.startswith("fs ")]
    b = [(a, show(t)) for a, t in built if t.startswith("f") and not t.startswith("fs ")]
    sm = difflib.SequenceMatcher(a=[t for _, t in o], b=[t for _, t in b], autojunk=False)
    out = []
    for tag, i1, i2, j1, j2 in sm.get_opcodes():
        if tag != "equal":
            for k in range(max(i2 - i1, j2 - j1)):
                oa, ot = o[i1 + k] if i1 + k < i2 else ("-", "-")
                ba, bt = b[j1 + k] if j1 + k < j2 else ("-", "-")
                out.append((oa, ot, ba, bt))
    return len(o), out


def exact_functions():
    """[(source, address)] of every FUNCTION-marked (byte-exact) function under src/."""
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True)):
        out += [(os.path.relpath(path, ROOT), a) for a, _, nm in marked_functions(path) if not nm]
    return out


def reason(e):
    """One line saying why a function could not be checked."""
    text_ = str(e.code if isinstance(e, SystemExit) else e).split("; defined:")[0].replace(ROOT + os.sep, "")
    return f"{type(e).__name__}: {text_}"


def check_all(exe, off, todo, survey, quiet):
    """--check / --exact: operands() and the symbolic event comparison for every function, then a summary.
    Returns 1 if anything differs or was skipped."""
    rd = rdata(exe)
    names = {}
    for name, va in NAMED.items():
        names.setdefault(va, name)
    checked = with_x87 = findings = events_ = unreliable = 0
    skipped = []
    for source, address in todo:
        try:
            n, ops = operands(exe, off, rd, source, address, survey, names)
            no, _, diffs, bad = check_sym(exe, off, source, address, locate(source, address)[2], survey)
        except (Exception, SystemExit) as e:
            skipped.append((source, address, reason(e)))
            continue
        checked += 1
        with_x87 += bool(n)
        events_ += no
        unreliable += bool(bad)
        if ops or diffs:
            findings += 1
            print(f"0x{address:x} {source} ({markers(source)[address]}): {len(ops)} x87 operand differences, "
                  f"{sum(max(len(x), len(y)) for x, y in diffs)} differing events")
            if not quiet:
                for oa, ot, ba, bt in ops:
                    print(f"  orig {oa if oa == '-' else hex(oa)}: {ot}  |  built "
                          f"{ba if ba == '-' else hex(ba)}: {bt}")
                for oc, bc in diffs:
                    print("\n".join([f"  orig  {a:#x}: {e}" for a, e in oc]
                                    + [f"  built {a:#x}: {e}" for a, e in bc]))
    for source, address, why in skipped:
        print(f"0x{address:x} {source}: skipped ({why})")
    print(f"SUMMARY checked {checked} (with x87 code {with_x87}, float events {events_}, "
          f"symbolic walk unreliable in {unreliable}), skipped {len(skipped)}, functions with findings {findings}")
    return 1 if findings or skipped else 0


def triage():
    for line in open(os.path.join(ROOT, "analysis", "nonmatching-triage.md")):
        cols = [c.strip() for c in line.split("|")]
        if line.startswith("| 0x"):
            source, address = cols[2], int(cols[1], 16)
            if any(a == address and nm for a, _, nm in marked_functions(os.path.join(ROOT, source))):
                yield source, address


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    part = None
    if "--part" in sys.argv:
        part = sys.argv[sys.argv.index("--part") + 1]
        args.remove(part)
    todo = list(triage()) if "--all" in sys.argv else [(s, int(a, 16)) for s, a in (x.split(":") for x in args)]
    exe, off = pe_reader()
    S = None
    if "--exact" in sys.argv or "--check" in sys.argv:
        if "--exact" in sys.argv:
            todo = exact_functions()
        if part:
            i, n = map(int, part.split("/"))
            todo = todo[i % n::n]
        return check_all(exe, off, todo, survey(), "--quiet" in sys.argv)
    if "--sym" in sys.argv and "--resolve" in sys.argv:
        S = survey()
    for source, address in todo:
        if "--sym" in sys.argv:
            try:
                no, nb, diffs, bad, *rg = check_sym(exe, off, source, address, locate(source, address)[2], S,
                                                    "--locals" in sys.argv)
            except (Exception, SystemExit) as e:
                print(f"0x{address:x} {source}: skipped ({reason(e)})")
                continue
            n = sum(max(len(x), len(y)) for x, y in diffs)
            print(f"0x{address:x} {source}: events {no}/{nb}, {n} differ" + (", unreliable" if bad else "")
                  + (f", {sum(r[0] == 'regrouped' for r in rg[0])} regrouped, "
                     f"{sum(r[0] == 'swapped' for r in rg[0])} swapped" if rg else ""))
            if rg and "--quiet" not in sys.argv:  # --locals: 3+ term sums / products grouped differently, a-b vs b-a
                for kind, oa, ba, og, bg in rg[0]:
                    print(f"  {kind} {oa:#x} | {ba:#x} | {og} | {bg}")
            if "--list" in sys.argv:  # one line per differing event, paired in order; '-' = unpaired
                for oc, bc in diffs:
                    for i in range(max(len(oc), len(bc))):
                        oa, oe = oc[i] if i < len(oc) else ("-", "-")
                        ba, be = bc[i] if i < len(bc) else ("-", "-")
                        print(f"  {oa if oa == '-' else hex(oa)} | {ba if ba == '-' else hex(ba)} | {oe} | {be}")
            elif "--quiet" not in sys.argv:
                for oc, bc in diffs:
                    print("\n".join([f"  orig  {a:#x}: {e}" for a, e in oc] + [f"  built {a:#x}: {e}" for a, e in bc]
                                    + ["  --"]))
            continue
        try:
            no, nb, chunks = check(exe, off, source, address, locate(source, address)[2])
        except (Exception, SystemExit) as e:
            print(f"0x{address:x} {source}: skipped ({reason(e)})")
            continue
        print(f"0x{address:x} {source}: x87 {no}/{nb}, {len(chunks)} arithmetic chunks differ")
        if "--quiet" not in sys.argv:
            for oc, bc in chunks:
                print("  orig : " + " | ".join(oc))
                print("  built: " + " | ".join(bc))


if __name__ == "__main__":
    sys.exit(main())
