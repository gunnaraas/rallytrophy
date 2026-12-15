#!/usr/bin/env python3
"""C++ EH audit: does a MATCH function's built unwind data equal the original's FuncInfo?

match.py compares code bytes only. The EH prolog (`push -1; push __ehhandler`) and every `mov [ebp-4], state`
are in the code, so the state *numbers* in the body match, but the tables behind them (FuncInfo: unwind map,
try-block map, catch handlers) and the compiler-generated `__unwindfunclet$` cleanup code live outside the
compared bytes. A wrong member layout or destruction order can therefore be "exact" yet unwind differently
(iteration 217: CarBody's constructor matched while its member offsets/types were wrong).

For every MATCH function (build/obj: run match.py first) this reads the original's FuncInfo (found like ehmap.py: the
handler address after `push -1; push` in the first bytes, `mov eax, FuncInfo; jmp __CxxFrameHandler`) and the built
object's (reloc target of the prolog's `push offset __ehhandler$...`, then its `__ehfuncinfo$...` in .xdata$x, with
`__unwindtable$`, `__tryblocktable$`, `__catchsym$` and `__unwindfunclet$`/`__catch$` labels resolved through the
section relocations) and compares:
  presence   one side has no EH frame, or maxState / try-block count differ
  parent     state -> parent state of the unwind map, entry by entry
  action     a state has a cleanup funclet on one side only
  funclet    the cleanup funclets, instruction by instruction up to the first ret/jmp: opcode and operand bytes (so
             the `this` offset `lea ecx,[ebp-X]` / `mov ecx,[ebp-X]`, frame offsets and flags) with call/jmp/offset
             fields resolved to targets, as reloccheck.py does (function markers, address-embedding names, then
             learned symbol -> address consistency)
  try        try-block ranges (tryLow, tryHigh, catchHigh) and catch counts
  catch      catch handler adjectives, caught type (`??_R0` name vs RTTI name; none = catch(...)), object frame
             displacement and the handler's offset from the function start
Findings are definite, except [consistency] funclet call targets (suspect: an unmarked symbol whose address
differs from the majority address learned over all funclets). A funclet that jumps to `~T` of a different type or
at a different `[ebp-X]` is definite: that is a wrong member order / offset / type. After the first mismatch of a
function only the first few findings are listed (`+N more`).

usage: ehcheck.py [--quiet] [--nonmatching] [FILE.cpp | 0xADDRESS ...]   (default: every .c/.cpp under src/)
  --quiet  print only the summary line plus definite findings
  --nonmatching  check the NONMATCHING functions instead (the bodies differ, so only the EH structure is compared:
           maxState, parent tree, per-state cleanup presence, funclet call targets and `this` offset classes; a
           differing frame offset `[ebp-X]` is only a [frame] hint, the frame layout may differ). Reported as
           differences, never as definite failures; written to analysis/eh-nonmatching.txt on a whole-tree run.
Findings are also written to analysis/eh-findings.txt when run over the whole tree (no arguments).
exit status: 1 if a MATCH function has a definite finding (always 0 with --nonmatching)
"""
import glob
import os
import struct
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import ROOT, TARGET_EXE  # noqa: E402
from objcmp import IMAGE_BASE, PE, disasm  # noqa: E402
from reloccheck import embedded_address, load, relocations  # noqa: E402

DIR32, REL32 = 6, 0x14
MAX_LISTED = 6
_objs = {}


class Obj:
    """Minimal COFF reader: sections (data, relocations by offset) and symbols."""

    def __init__(self, path):
        b = self.b = open(path, "rb").read()
        _, nsec, _, symptr, nsym, optsz, _ = struct.unpack_from("<HHIIIHH", b, 0)
        strtab = symptr + 18 * nsym

        def name_at(off):
            raw = b[off:off + 8]
            if raw[:4] == b"\0\0\0\0":
                s = strtab + struct.unpack_from("<I", raw, 4)[0]
                return b[s:b.index(b"\0", s)].decode()
            return raw.rstrip(b"\0").decode()

        self.sections = [struct.unpack_from("<8sIIIIIIHHI", b, 20 + optsz + 40 * i) for i in range(nsec)]
        self.syms, i = {}, 0
        while i < nsym:
            off = symptr + 18 * i
            value, secnum, _, sclass, naux = struct.unpack_from("<IhHBB", b, off + 8)
            self.syms[i] = (name_at(off), value, secnum, sclass)
            i += 1 + naux
        self.relocs = {}

    def data(self, secnum, off, n):
        s = self.sections[secnum - 1]
        return self.b[s[4] + off:s[4] + min(off + n, s[3])]

    def section_relocs(self, secnum):
        if secnum not in self.relocs:
            s, d = self.sections[secnum - 1], {}
            for k in range(s[7]):
                va, symidx, rtype = struct.unpack_from("<IIH", self.b, s[5] + 10 * k)
                d[va] = (symidx, rtype)
            self.relocs[secnum] = d
        return self.relocs[secnum]

    def u32(self, secnum, off):
        return struct.unpack_from("<I", self.data(secnum, off, 4))[0]

    def ptr(self, secnum, off):
        """(secnum, offset, symbol name) a relocated pointer field points at, None if unrelocated."""
        r = self.section_relocs(secnum).get(off)
        if r is None or r[1] not in (DIR32, REL32):
            return None
        name, value, tsec, _ = self.syms.get(r[0], ("#?", 0, 0, 0))
        return tsec, value + self.u32(secnum, off), name


def obj_of(path):
    if path not in _objs:
        _objs[path] = Obj(path)
    return _objs[path]


def steps(code, vma=0):
    """[(offset, length)] of the instructions of a code blob."""
    ins = disasm(code, vma)
    return [(a - vma, (ins[k + 1][0] if k + 1 < len(ins) else vma + len(code)) - a) for k, (a, _) in enumerate(ins)]


def terminal(code):
    return code[0] in (0xC3, 0xC2) or code[0] == 0xE9


# ---------------------------------------------------------------------------------------------- original

def original_eh(pe, exe_relocs, address, size):
    """dict(max_state, parents, actions (funclet items or None), tries) of the original, None without an EH frame."""
    off = lambda va: pe.rva_to_off(va - IMAGE_BASE)
    rd = lambda va: struct.unpack_from("<I", pe.b, off(va))[0]
    head = pe.b[off(address):][:min(32, size)]  # not into the next function
    i = head.find(b"\x6a\xff\x68")
    if i < 0:
        return None
    handler = struct.unpack_from("<I", head, i + 3)[0]
    try:
        thunk = pe.b[off(handler):][:5]
    except (ValueError, struct.error):
        return None
    if len(thunk) < 5 or thunk[0] != 0xB8:
        return None
    info = struct.unpack_from("<I", thunk, 1)[0]
    magic, max_state, unwind, ntry, trymap = (rd(info + 4 * k) for k in range(5))
    parents, actions = [], []
    for s in range(max_state):
        to_state, action = rd(unwind + 8 * s), rd(unwind + 8 * s + 4)
        parents.append(to_state - (1 << 32) if to_state >= 1 << 31 else to_state)
        actions.append(funclet_original(pe, exe_relocs, action) if action else None)
    tries = []
    for t in range(ntry):
        lo, hi, catch_hi, n, handlers = (rd(trymap + 20 * t + 4 * k) for k in range(5))
        cs = []
        for h in range(n):
            adj, typ, disp, fn = (rd(handlers + 16 * h + 4 * k) for k in range(4))
            tname = pe.cstr(typ + 8 - IMAGE_BASE) if typ else None
            cs.append((adj, tname[1:] if tname else None, disp - (1 << 32) if disp >= 1 << 31 else disp, fn - address))
        tries.append(((lo, hi, catch_hi), cs))
    return dict(max_state=max_state, parents=parents, actions=actions, tries=tries)


def funclet_original(pe, exe_relocs, va):
    """[(bytes with fields zeroed, ('abs', address) | None, text)] up to the first ret / jmp."""
    code = pe.b[pe.rva_to_off(va - IMAGE_BASE):][:96]
    out = []
    for o, n in steps(code, va):
        raw = bytearray(code[o:o + n])
        target = None
        if raw[0] in (0xE8, 0xE9) and n == 5:
            target = (va + o + 5 + struct.unpack_from("<i", raw, 1)[0]) & 0xFFFFFFFF
            raw[1:5] = bytes(4)
        else:
            for f in range(n - 3):
                if va + o + f in exe_relocs:
                    target = struct.unpack_from("<I", raw, f)[0]
                    raw[f:f + 4] = bytes(4)
        out.append((bytes(raw), target, code[o:o + n]))
        if terminal(code[o:o + n]):
            break
    return out


# ---------------------------------------------------------------------------------------------- built

def funclet_built(ob, secnum, start):
    """[(bytes with fields zeroed, (symbol, addend) | None, raw)] of a built funclet."""
    code = ob.data(secnum, start, 96)
    relocs = ob.section_relocs(secnum)
    out = []
    for o, n in steps(code):
        raw = bytearray(code[o:o + n])
        target = None
        for f in range(n - 3):
            r = relocs.get(start + o + f)
            if r and r[1] in (DIR32, REL32):
                target = (ob.syms[r[0]][0], struct.unpack_from("<i", raw, f)[0] if r[1] == DIR32 else 0)
                raw[f:f + 4] = bytes(4)
        out.append((bytes(raw), target, code[o:o + n]))
        if terminal(code[o:o + n]):
            break
    return out


def built_eh(ob, info, size):
    """Same shape as original_eh for the built function; None without an EH frame."""
    secnum, start = info["secnum"], info["start"]
    head = ob.data(secnum, start, min(32, size))
    i = head.find(b"\x6a\xff\x68")
    if i < 0:
        return None
    p = ob.ptr(secnum, start + i + 3)
    if p is None:
        return None
    hsec, hoff, _ = p
    q = ob.ptr(hsec, hoff + 1)  # mov eax, offset __ehfuncinfo$
    if q is None or ob.data(hsec, hoff, 1) != b"\xb8":
        return None
    fsec, foff, _ = q
    u = lambda k: ob.u32(fsec, foff + 4 * k)
    max_state, ntry = u(1), u(3)
    parents, actions = [], []
    uw = ob.ptr(fsec, foff + 8)
    for s in range(max_state):
        if uw is None:
            break
        to_state = ob.u32(uw[0], uw[1] + 8 * s)
        parents.append(to_state - (1 << 32) if to_state >= 1 << 31 else to_state)
        a = ob.ptr(uw[0], uw[1] + 8 * s + 4)
        actions.append(funclet_built(ob, a[0], a[1]) if a else None)
    tries = []
    tm = ob.ptr(fsec, foff + 16)
    for t in range(ntry):
        base = tm[1] + 20 * t
        lo, hi, catch_hi, n = (ob.u32(tm[0], base + 4 * k) for k in range(4))
        hp = ob.ptr(tm[0], base + 16)
        cs = []
        for h in range(n):
            hb = hp[1] + 16 * h
            adj, disp = ob.u32(hp[0], hb), ob.u32(hp[0], hb + 8)
            ty = ob.ptr(hp[0], hb + 4)
            fn = ob.ptr(hp[0], hb + 12)
            tname = ty[2][5:-2] if ty else None  # ??_R0?AVFoo@@@8 -> ?AVFoo@@
            cs.append((adj, tname, disp - (1 << 32) if disp >= 1 << 31 else disp, fn[1] - start if fn else None))
        tries.append(((lo, hi, catch_hi), cs))
    return dict(max_state=max_state, parents=parents, actions=actions, tries=tries)


# ---------------------------------------------------------------------------------------------- compare

def show(items, original):
    out = []
    for raw, target, full in items:
        text = full.hex(" ")
        if target is not None:
            text += f" -> {'0x%x' % target if original else '%s%+d' % target if target[1] else target[0]}"
        out.append(text)
    return " | ".join(out)


def compare_funclets(o, b, resolve, learn):
    """None if equal, else a text; fields resolved through `resolve` (built target -> address or None)."""
    if len(o) != len(b):
        return "length differs"
    for (oraw, otarget, _), (braw, btarget, _) in zip(o, b):
        if oraw != braw or (otarget is None) != (btarget is None):
            return "code differs"
        if otarget is None:
            continue
        addr = resolve(btarget)
        if addr is not None:
            if addr != otarget:
                return "target differs"
        else:
            learn.append((btarget[0] + ("%+d" % btarget[1] if btarget[1] else ""), otarget))
    return None


def mask_frame(raw):
    """(bytes with a frame displacement zeroed, displacement or None): `lea/mov reg,[ebp+disp]` in the disp8 or disp32
    form (the form depends on the frame size, so it is not compared)."""
    if len(raw) in (3, 6) and raw[0] in (0x8D, 0x8B) and raw[1] in (0x45, 0x4D, 0x85, 0x8D):
        disp = struct.unpack_from("<b" if len(raw) == 3 else "<i", raw, 2)[0]
        return bytes([raw[0], raw[1] & 0x3F]), disp
    return raw, None


def compare_structure(o, b, resolve):
    """[(kind, text)] for a NONMATCHING function: EH structure only (bodies differ, so frame offsets are hints)."""
    out, disps = [], []
    if o is None or b is None:
        return [("presence", f"original {'has' if o else 'has no'} EH frame, built {'has' if b else 'has no'}")]
    if o["max_state"] != b["max_state"]:
        out.append(("presence", f"maxState orig {o['max_state']} built {b['max_state']}"))
    if len(o["tries"]) != len(b["tries"]):
        out.append(("try", f"try blocks orig {len(o['tries'])} built {len(b['tries'])}"))
    for s in range(min(o["max_state"], len(b["parents"]), b["max_state"])):
        if o["parents"][s] != b["parents"][s]:
            out.append(("parent", f"state {s}: parent orig {o['parents'][s]} built {b['parents'][s]}"))
        oa, ba = o["actions"][s], b["actions"][s]
        if (oa is None) != (ba is None):
            out.append(("action", f"state {s}: cleanup orig {'yes' if oa else 'none'} built {'yes' if ba else 'none'}"))
        elif oa is not None:
            if len(oa) != len(ba):
                out.append(("funclet", f"state {s}: length differs: orig [{show(oa, True)}] built [{show(ba, False)}]"))
                continue
            why = frame = None
            for (oraw, ot, _), (braw, bt, _) in zip(oa, ba):
                om, of = mask_frame(oraw)
                bm, bf = mask_frame(braw)
                if om != bm or (ot is None) != (bt is None):
                    why = "code differs"
                elif ot is not None:
                    addr = resolve(bt)
                    if addr is not None and addr != ot:
                        why = "target differs"
                if of != bf:
                    frame = (of, bf)
                if of is not None and bf is not None:
                    disps.append((s, of, bf))
            if why:
                out.append(("funclet", f"state {s}: {why}: orig [{show(oa, True)}] built [{show(ba, False)}]"))
            elif frame:
                out.append(("frame", f"state {s}: frame offset orig {frame[0]:+#x} built {frame[1]:+#x} (hint)"))
    # slot order: do the destroyed objects sit in the same order in the frame (the layout can still be shifted)?
    uo = sorted({d[1] for d in disps})
    ub = sorted({d[2] for d in disps})
    wrong = [d[0] for d in disps if uo.index(d[1]) != ub.index(d[2])]
    if wrong and len(uo) == len(ub):
        out.append(("order", f"slot order differs for states {wrong[:8]}{'...' if len(wrong) > 8 else ''} (hint)"))
    return out


def main(argv):
    quiet = "--quiet" in argv
    nonmatching_mode = "--nonmatching" in argv
    args = [a for a in argv if a not in ("--quiet", "--nonmatching")]
    wanted = {int(a, 16) for a in args if a.lower().startswith("0x")}
    files = [a for a in args if not a.lower().startswith("0x")]
    whole = not args
    all_funcs = load(sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True)))
    markers = {}
    for _, address, _, _, obj, _, info in all_funcs:
        markers[(obj, info["name"]) if info["static"] else info["name"]] = address
    funcs = [f for f in all_funcs if f[3] == nonmatching_mode]
    if files:
        paths = {os.path.relpath(os.path.abspath(f), ROOT) for f in files}
        funcs = [f for f in funcs if f[0] in paths]
    if wanted:
        funcs = [f for f in funcs if f[1] in wanted]
    pe = PE(TARGET_EXE)
    exe_relocs = set(relocations(pe))

    def resolver(obj):
        def resolve(target):
            symbol, addend = target
            for key in ((obj, symbol), symbol):
                if key in markers:
                    return markers[key] + addend
            e = embedded_address(symbol)
            return e + addend if e is not None else None
        return resolve

    findings, learned = [], []  # (file, name, address, kind, text, definite)
    n_eh = n_ok = 0
    for file, address, name, nonmatching, obj, code, info in funcs:
        ob = obj_of(obj)
        o = original_eh(pe, exe_relocs, address, len(code.rstrip(b"\x90\xcc")))
        b = built_eh(ob, info, len(code.rstrip(b"\x90\xcc")))
        if o is None and b is None:
            continue
        n_eh += 1
        out = []

        def add(kind, text, definite=True):
            out.append((kind, text, definite))

        if nonmatching_mode:
            if o is not None and b is not None:
                for kind, text in compare_structure(o, b, resolver(obj)):
                    add(kind, text, kind not in ("frame", "order"))
        elif o is None or b is None:
            add("presence", f"original {'has' if o else 'has no'} EH frame, built {'has' if b else 'has no'}")
        elif o["max_state"] != b["max_state"] or len(o["tries"]) != len(b["tries"]):
            add("presence", f"maxState orig {o['max_state']} built {b['max_state']}, "
                            f"try blocks orig {len(o['tries'])} built {len(b['tries'])}")
        else:
            resolve = resolver(obj)
            for s in range(o["max_state"]):
                if s >= len(b["parents"]):
                    break
                if o["parents"][s] != b["parents"][s]:
                    add("parent", f"state {s}: parent orig {o['parents'][s]} built {b['parents'][s]}")
                oa, ba = o["actions"][s], b["actions"][s]
                if (oa is None) != (ba is None):
                    add("action", f"state {s}: cleanup orig {'yes' if oa else 'none'} built {'yes' if ba else 'none'}")
                elif oa is not None:
                    learn = []
                    why = compare_funclets(oa, ba, resolve, learn)
                    if why:
                        add("funclet", f"state {s}: {why}: orig [{show(oa, True)}] built [{show(ba, False)}]")
                    else:
                        learned.extend((file, name, address, s, *l) for l in learn)
            for t, (ot, bt) in enumerate(zip(o["tries"], b["tries"])):
                if ot[0] != bt[0] or len(ot[1]) != len(bt[1]):
                    add("try", f"block {t}: states orig {ot[0]} built {bt[0]}, catches orig {len(ot[1])} built {len(bt[1])}")
                    continue
                for c, (oc, bc) in enumerate(zip(ot[1], bt[1])):
                    if oc != bc:
                        add("catch", f"block {t} catch {c}: orig (adj 0x{oc[0]:x}, type {oc[1]}, obj [ebp{oc[2]:+#x}], "
                                     f"handler +0x{oc[3]:x}) built (adj 0x{bc[0]:x}, type {bc[1]}, obj [ebp{bc[2]:+#x}], "
                                     f"handler +0x{bc[3] if bc[3] is not None else -1:x})")
        if not out:
            n_ok += 1
        for k, (kind, text, definite) in enumerate(out):
            if k >= MAX_LISTED * (3 if nonmatching_mode else 1):
                findings.append((file, name, address, "more", f"+{len(out) - k} more", not nonmatching_mode))
                break
            findings.append((file, name, address, kind, text, definite))

    # funclet call targets no marker or name resolves: the majority original address per built symbol is expected
    votes = defaultdict(Counter)
    for _, _, _, _, sym, addr in learned:
        votes[sym][addr] += 1
    for file, name, address, s, sym, addr in learned:
        expected = votes[sym].most_common(1)[0][0]
        if addr != expected:
            findings.append((file, name, address, "consistency",
                             f"state {s}: {sym} -> 0x{addr:x}, elsewhere 0x{expected:x}", False))

    findings.sort(key=lambda f: (f[0], f[2], f[3]))
    lines = [f"{f[0]} {f[1]} 0x{f[2]:x}: [{f[3]}] {f[4]}" + ("" if f[5] or nonmatching_mode else " (suspect)") for f in findings]
    bad = {f[2] for f in findings if f[5]}
    sus = {f[2] for f in findings if not f[5]} - bad
    for l, f in zip(lines, findings):
        if not quiet or f[5]:
            print(l)
    if nonmatching_mode:
        differ = {f[2] for f in findings if f[5]}
        hints = {f[2] for f in findings if not f[5]} - differ
        summary = (f"EH NONMATCHING {n_eh} functions with EH / {n_ok} same structure / {len(differ)} structure differs / "
                   f"{len(hints)} frame hints only")
        print(summary)
        if whole:
            with open(os.path.join(ROOT, "analysis", "eh-nonmatching.txt"), "w") as fh:
                fh.write("# tools/ehcheck.py --nonmatching: NONMATCHING functions whose built EH structure differs from the original's\n")
                fh.write("# (bodies differ: only maxState, parents, cleanup presence, funclet targets / this offsets; [frame] = hint)\n")
                fh.write("# " + summary + "\n")
                fh.write("\n".join(lines) + "\n")
        return 0
    summary = (f"EH {n_eh} MATCH functions with EH / {n_ok} identical / {len(bad)} definite / "
               f"{len(sus)} suspect only (definite findings {sum(f[5] for f in findings)})")
    print(summary)
    if whole:
        with open(os.path.join(ROOT, "analysis", "eh-findings.txt"), "w") as fh:
            fh.write("# tools/ehcheck.py: MATCH functions whose built EH data differs from the original's FuncInfo\n")
            fh.write("# " + summary + "\n")
            fh.write("\n".join(lines) + "\n")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
