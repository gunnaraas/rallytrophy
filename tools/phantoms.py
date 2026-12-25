#!/usr/bin/env python3
"""Phantom-declaration audit: a member function declared on a class the original does not define it on.

Many per-file "views" (stand-in structs for one original class) declare member functions that the original
defines on another class, e.g. include/race_scene.h declares `S6Cell* Cell(float* pos); // original: FUN_00411080`
on a Stage view while 0x411080 is Stage::Cell (FUNCTION marker in src/stage.cpp). AGENTS.md forbids that:
a method belongs on the class that defines it.

Two independent sources of evidence:

(a) text. Every function declaration or inline definition directly inside a struct/class body in include/ and
    src/ (brace tracking; comment lines, block comments and `#if 0` blocks are skipped) whose trailing `//`
    comment names an address (`0x411080`, `FUN_00411080`, `original: FUN_00411080`). The address is looked up
    in the markers of src/ (`// FUNCTION|NONMATCHING: RALLYTROPHY 0x...` plus the definition name, or the
    `// SYMBOL:` COFF name demangled), as match.py maps them. The declaring Class::name is compared with the
    defining Class::name:
      definite  the defining class differs from the declaring class (a free function counts as a class "")
                and the comment is of the form `0xADDR...`, `original: FUN_ADDR`, `FUN_ADDR` or `orig...`
      suspect   same class but another name (a rename left half done), or the address is only mentioned in
                free text ("calls FUN_00411170", "like 0x4a1ad0 but") and the class differs
    Ctors/dtors compare as the class's own name. Same-name classes in two headers are the same class.

(b) objects (build/obj, run `python3 -I tools/match.py --quiet` first). reloccheck.survey() resolves every
    relocation of every marked function. An external call target `?Name@Class@@...` that no built object defines
    is resolved by reloccheck's consistency rule (symbol -> address learned over all call sites, majority
    address); when that address is a marker defined under another mangled name, the declaration that produced
    the undefined symbol sits on a class the function is not defined on. The finding is reported at the
    declaration of Class::Name in the text index when there is exactly one, else at the first call site.
      definite  address resolved and defined under another mangled name (the symbol could never link)
    Targets whose address is not a marker (function not yet written) cannot be classified and are counted only.

Not covered: virtual-call slots, calls through pointers, declarations without an address comment (their class
is only checkable by (b)), functions the original defines twice (same address in several files).

Folded addresses (iteration 238): a definite row whose address is a linker-folded body is not evidence that the
declaring class is wrong (identical-COMDAT folding makes one address serve many classes' empty/constant functions).
Such rows are reported as `folded` (own section of the findings file, own count, not counted as definite). An address
is folded when
    - the markers at it define functions of two or more distinct classes, or
    - the original body there is a trivial stub: at most FOLDED_STUB_SIZE bytes in build/v100.json (`ret`,
      `xor eax,eax; ret`, `mov eax,1; ret n`).
    - (2026-12-24, iteration 346) a built object defines the declared Class::name itself and its body has the original's
      bytes (outside relocations) at that address: a true definition of this class whose copy the linker folded into the marked one.
Only definite rows are reclassified; suspect rows and every other field stay as they were.

usage: phantoms.py [--quiet] [--no-objs] [--no-write]
  --quiet     print only the summary line
  --no-objs   text evidence only (no build/obj needed)
  --no-write  do not write analysis/phantom-findings.txt
exit status: 1 if there are definite findings
"""
import glob
import os
import re
import sys
from collections import Counter, defaultdict

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from match import ROOT, marked_functions  # noqa: E402

ADDRESS = re.compile(r"(?:\b0x|FUN_)0*([0-9a-fA-F]{6})\b")
LEAD = re.compile(r"^\s*(?:original:?\s*|orig\w*:?\s*|=\s*)?(?:0x|FUN_)", re.I)
CLASS_OPEN = re.compile(r"\b(?:struct|class|union)\s+(\w+)\s*(?::[^{;]*)?(\{|$)")
MEMBER = re.compile(r"(operator\s*(?:\(\)|\[\]|[^\s(]+)|~?\w+)\s*\(")
KEYWORDS = {"if", "for", "while", "switch", "return", "sizeof", "typedef", "static_assert", "__declspec", "defined"}


OPERATORS = {"G": "operator-", "H": "operator+", "D": "operator*", "K": "operator/", "Y": "operator+=", "Z": "operator-=",
             "X": "operator*=", "4": "operator=", "A": "operator[]", "R": "operator()", "8": "operator==",
             "9": "operator!=", "M": "operator<", "O": "operator>", "5": "operator>>", "6": "operator<<"}


def demangle_member(symbol):
    """(class, name) of a mangled member symbol, None otherwise. Templates keep their bare template name
    (`?$basic_string@...` -> basic_string); `??_G`/`??_E` (scalar deleting dtor) count as the dtor."""
    if not symbol.startswith("?"):
        return None
    if symbol.startswith("??"):
        code = symbol[2:]
        if code[:2] in ("_G", "_E"):
            comp, name = code[2:], None
            dtor = True
        elif code[0] in "01":
            comp, dtor, name = code[1:], code[0] == "1", None
        elif code[0] in OPERATORS:
            comp, dtor, name = code[1:], False, OPERATORS[code[0]]
        else:
            return None
        m = re.match(r"(?:\?\$)?([^@?]+)@", comp)
        if not m:
            return None
        cls = m.group(1)
        return cls, name or ("~" + cls if dtor else cls)
    m = re.match(r"\?([^@?]+)@(?:\?\$)?([^@?]+)@", symbol)
    return (m.group(2), m.group(1)) if m else None


def split_name(name):
    """('Class', 'member') of `A::B::member`, ('', 'name') for a free function; ctor/dtor keep their own form."""
    if name.startswith("?"):
        return demangle_member(name) or ("", name)
    parts = name.split("::")
    return (parts[-2] if len(parts) > 1 else ""), parts[-1]


def same_member(cls, a, b):
    return a == b


def marker_map():
    """address -> [(file, class, name, nonmatching)] over every marked function in src/."""
    out = defaultdict(list)
    for src in sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True)):
        for address, name, nonmatching in marked_functions(src):
            cls, member = split_name(name)
            out[address].append((os.path.relpath(src, ROOT), cls, member, nonmatching))
    return out


def strip_block_comments(text):
    """Blank out /* ... */ comments but keep line structure."""
    return re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)


def declarations(path):
    """Yield (line, class, name, comment) for each member function declared/defined directly in a class body."""
    text = strip_block_comments(open(path, errors="replace").read())
    stack, pending = [], None
    cond = []  # per open #if: True while inside an `#if 0` body
    for lineno, raw in enumerate(text.splitlines(), 1):
        stripped = raw.strip()
        if stripped.startswith("#"):
            d = re.match(r"#\s*(if|ifdef|ifndef|else|elif|endif)\b\s*(.*)", stripped)
            if d:
                kw, rest = d.groups()
                if kw in ("if", "ifdef", "ifndef"):
                    cond.append(kw == "if" and rest.split("//")[0].strip() == "0")
                elif kw in ("else", "elif") and cond:
                    cond[-1] = False if cond[-1] else cond[-1]
                elif kw == "endif" and cond:
                    cond.pop()
            continue
        if any(cond):
            continue
        code, _, comment = raw.partition("//")
        if stripped.startswith("//"):
            continue
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', code)
        cm = CLASS_OPEN.search(code)
        if cm and ";" not in code[:cm.end(1)] and not re.search(r"\b(?:struct|class|union)\s+\w+\s*[*&]", code):
            pending = cm.group(1)
        elif pending is not None and "{" not in code and ";" in code:
            pending = None  # forward declaration
        top = stack[-1] if stack else None
        scan = code
        if cm and cm.group(2) == "{" and pending:  # `struct X { void F(); };` on one line
            top, scan = ("class", pending), code[cm.end():]
        if top is not None and top[0] == "class" and "(" in scan:
            head = scan.split("{")[0]
            mm = MEMBER.search(head)
            if mm and mm.group(1) not in KEYWORDS and not head.lstrip().startswith(("typedef", "friend", "#")) \
                    and not re.search(r"\(\s*\*", head[:mm.end()]):
                yield lineno, top[1], re.sub(r"\s+", "", mm.group(1)), comment
        for ch in code:
            if ch == "{":
                stack.append(("class", pending) if pending else ("other", None))
                pending = None
            elif ch == "}" and stack:
                stack.pop()


def text_findings(markers):
    """[(kind, file, line, dcls, dname, address, defs)], plus the declaration index {(cls, name): [(file, line)]}."""
    findings, index = [], defaultdict(list)
    files = sorted(glob.glob(os.path.join(ROOT, "include", "**", "*.h*"), recursive=True) +
                   glob.glob(os.path.join(ROOT, "src", "**", "*.[ch]*"), recursive=True))
    for path in files:
        rel = os.path.relpath(path, ROOT)
        for line, dcls, dname, comment in declarations(path):
            index[(dcls, dname)].append((rel, line))
            m = ADDRESS.search(comment)
            if not m:
                continue
            address = int(m.group(1), 16)
            defs = markers.get(address)
            if not defs:
                continue
            direct = bool(LEAD.match(comment))
            if any(c == dcls and same_member(dcls, n, dname) for _, c, n, _ in defs):
                continue  # matches a definition at that address
            if any(c == dcls for _, c, _, _ in defs):
                findings.append(("suspect", rel, line, dcls, dname, address, defs, "same class, other name"))
            elif direct:
                findings.append(("definite", rel, line, dcls, dname, address, defs, "other class"))
            else:
                findings.append(("suspect", rel, line, dcls, dname, address, defs, "address in free text"))
    return findings, index


def object_findings(markers, index):
    """Undefined call targets that reloccheck resolves to an address defined under another mangled name."""
    from reloccheck import survey  # noqa: E402
    from objcmp import coff_function  # noqa: F401,E402
    import struct
    S = survey()
    by_name = {}
    for _, address, _, _, obj, _, info in S["funcs"]:
        by_name[info["name"]] = address
    defined = set()
    for obj in glob.glob(os.path.join(ROOT, "build", "obj", "*.obj")):
        b = open(obj, "rb").read()
        _, nsec, _, symptr, nsym, _, _ = struct.unpack_from("<HHIIIHH", b, 0)
        strtab, i = symptr + 18 * nsym, 0
        while i < nsym:
            off = symptr + 18 * i
            raw = b[off:off + 8]
            if raw[:4] == b"\0\0\0\0":
                s = strtab + struct.unpack_from("<I", raw, 4)[0]
                name = b[s:b.index(b"\0", s)].decode()
            else:
                name = raw.rstrip(b"\0").decode()
            secnum, = struct.unpack_from("<h", b, off + 12)
            naux = b[off + 17]
            if secnum > 0:
                defined.add(name)
            i += 1 + naux
    real_name = {a: n for n, a in by_name.items()}
    aliases = set()  # `#pragma comment(linker, "/alternatename:FROM=TO")` makes FROM resolve at link time
    for path in glob.glob(os.path.join(ROOT, "src", "**", "*.[ch]*"), recursive=True) + \
            glob.glob(os.path.join(ROOT, "include", "**", "*.h*"), recursive=True):
        aliases.update(re.findall(r"/alternatename:([^=\"]+)=", open(path, errors="replace").read()))
    found, unclassified, seen = [], set(), set()
    for file, fname, faddr, off, symbol, addend, built, orig, kind, key, nm in S["sites"]:
        if kind != "consistency" or not symbol.startswith("?") or symbol in defined or isinstance(key, tuple):
            continue
        if key not in S["code_keys"]:
            continue
        top = S["expected"].get(key)
        if top is None:
            unclassified.add(symbol)
            continue
        dm = demangle_member(symbol)
        if dm is None:
            continue
        if (symbol, top) in seen:
            continue
        seen.add((symbol, top))
        defs = markers.get(top)
        if not defs:
            unclassified.add(symbol)
            continue
        if any(split_name(n)[0] == dm[0] and split_name(n)[1] == dm[1] for n in [real_name.get(top, "")] if n):
            continue
        decl = index.get(dm, [])
        where = next((d for d in decl if d[0] == file), decl[0] if decl else (file, 0))
        kind = "suspect" if symbol in aliases else "definite"
        why = f"undefined {symbol}{' (linker /alternatename alias)' if kind == 'suspect' else ''}, called from {fname}"
        found.append((kind, where[0], where[1], dm[0], dm[1], top, defs, why))
    return found, len(unclassified)


FOLDED_STUB_SIZE = 6


def folded_addresses(findings, markers):
    """Addresses whose body is shared by several classes (see the module docstring)."""
    import json
    sizes = {}
    try:
        with open(os.path.join(ROOT, "build", "v100.json")) as f:
            sizes = json.load(f)
    except (OSError, ValueError):
        pass
    out = {}
    for address in {f[5] for f in findings}:
        classes = {c for _, c, _, _ in markers.get(address, ()) if c}
        size = sizes.get(hex(address), {}).get("size")
        if len(classes) >= 2:
            out[address] = f"{len(classes)} classes define it"
        elif size is not None and size <= FOLDED_STUB_SIZE:
            out[address] = f"{size}-byte stub"
    return out


def own_definitions(findings):
    """Definite findings (class, name, address) whose class defines the function itself with the original's code at the address."""
    import struct
    from match import TARGET_EXE
    from objcmp import PE, relocations
    from triage import compare, original_size
    wanted = defaultdict(set)
    for f in findings:
        if f[0] == "definite":
            wanted[f[3], f[4]].add(f[5])
    pe = PE(TARGET_EXE)
    target_relocations, own = relocations(pe), set()
    for obj in sorted(glob.glob(os.path.join(ROOT, "build", "obj", "*.obj"))):
        b = open(obj, "rb").read()
        symptr, nsym = struct.unpack_from("<II", b, 8)
        strtab, i = symptr + 18 * nsym, 0
        while i < nsym:
            off = symptr + 18 * i
            raw = b[off:off + 8]
            if raw[:4] == b"\0\0\0\0":
                at = strtab + struct.unpack_from("<I", raw, 4)[0]
                raw = b[at:b.index(b"\0", at)]
            name = raw.rstrip(b"\0").decode()
            if struct.unpack_from("<h", b, off + 12)[0] > 0 and name.startswith("?"):
                member = demangle_member(name)
                for address in wanted.get(member, ()) if member else ():
                    result = compare(obj, name, pe, target_relocations, address, original_size(obj, name, address, pe), None)
                    differing, built_size, target_size = result[2:5]
                    if differing == 0 and built_size == target_size:
                        own.add(member + (address,))
            i += 1 + b[off + 17]
    return own


def main(argv):
    quiet = "--quiet" in argv
    markers = marker_map()
    findings, index = text_findings(markers)
    unclassified = 0
    objs_ok = "--no-objs" not in argv and os.path.isdir(os.path.join(ROOT, "build", "obj"))
    if objs_ok:
        extra, unclassified = object_findings(markers, index)
        have = {(f[3], f[4], f[5]) for f in findings}  # same declared Class::name at the same address
        findings += [e for e in extra if (e[3], e[4], e[5]) not in have]
    elif "--no-objs" not in argv:
        print("note: build/obj missing, text evidence only (run python3 -I tools/match.py --quiet first)")
    folded = folded_addresses(findings, markers)
    findings = [(("folded" if f[0] == "definite" and f[5] in folded else f[0]),) + f[1:7] +
                ((f[7] + f"; folded address: {folded[f[5]]}") if f[0] == "definite" and f[5] in folded else f[7],)
                for f in findings]
    own = own_definitions(findings) if objs_ok else set()
    findings = [("folded",) + f[1:7] + (f[7] + "; folded address: the class has its own definition with this body",)
                if f[0] == "definite" and (f[3], f[4], f[5]) in own else f for f in findings]
    findings.sort(key=lambda f: ({"definite": 0, "suspect": 1}.get(f[0], 2), f[1], f[2]))
    lines = []
    for kind, file, line, dcls, dname, address, defs, why in findings:
        if kind == "folded" and not any(l.startswith("# folded") for l in lines):
            lines.append("# folded: the address is a linker-folded shared body, not evidence of a phantom (see tools/phantoms.py)")
        real = " / ".join(f"{c + '::' if c else ''}{n}" for _, c, n, _ in defs)
        file = file if line else f"{file} (call site, declaration not located)"
        lines.append(f"{file}:{line or ''} [{kind}] declared {dcls}::{dname}, real {real} @0x{address:x} ({why})")
    counts = Counter(f[0] for f in findings)
    kinds = Counter(f[7].split(",")[0].split(" ")[0] for f in findings)
    files = Counter(f[1] for f in findings if f[0] == "definite")
    top = ", ".join(f"{f} {n}" for f, n in files.most_common(5))
    by = Counter((f[0], "objects" if f[7].startswith("undefined") else "text") for f in findings)
    summary = (f"phantoms: {counts['definite']} definite (text {by['definite', 'text']}, objects {by['definite', 'objects']}), "
               f"{counts['suspect']} suspect (text {by['suspect', 'text']}, objects {by['suspect', 'objects']}); "
               f"{unclassified} undefined call targets unclassifiable; top files (definite): {top or 'none'}, "
               f"{counts['folded']} folded")
    if not quiet:
        print("\n".join(lines))
    print(summary)
    if "--no-write" not in argv:
        with open(os.path.join(ROOT, "analysis", "phantom-findings.txt"), "w") as f:
            f.write("# generated by tools/phantoms.py\n" + "\n".join(lines) + "\n\n" + summary + "\n")
    return 1 if counts["definite"] else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
