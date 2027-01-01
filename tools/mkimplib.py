#!/usr/bin/env python3
"""Make import libraries for the DLLs the game links against and the VC6 toolchain has no .lib for.

The names come from the original's own import tables: SecuROM moved the live table to .idata, but the linker's table at
the start of .rdata is intact and still holds every name. For each DLL without a library in toolchain/vc98/lib that is
  build/implib/<dll>.def   the exports, one per imported name (or <dll>.c, below)
  build/implib/<dll>.lib   made from it by the toolchain's LIB.EXE
mss32 and binkw32 export the full decorated name (_Foo@4), as DLLs do that were compiled with __declspec(dllexport). Their libraries were in the
older form, with a small object file for each function (LIB /LINK50COMPAT): the original's Rich header counts 67 objects of the tool that
writes them, the 62 functions of these two DLLs and the 5 objects that belong to the libraries themselves. This matters for more than the
header: each of these objects has the call thunk as a COMDAT, which takes part in the sort before /OPT:ICF (analysis/linking.md, "How the original was linked").
The library is made here from a compiled file with these exports (<dll>.c).
dinput8 exports the bare name (Foo). LIB.EXE cannot express that: it stores a __stdcall name as `no prefix` (_Foo@4 is looked up as Foo@4), so
the name type in the import member is set afterwards. A bare name needs the argument size, which is not in the exe: it is taken from the
symbol our objects refer to.
The hints (the place of a name in the DLL's export table) are the ones in the original's table.

usage: mkimplib.py        (run match.py first)
Prints each library and checks that every symbol of these DLLs our objects use resolves; exit status 1 if one does not.
"""
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from linkcheck import CRT_LIBS, LIBDIR, OUT_LIBS, SYSTEM_LIBS, Obj, library_symbols, object_files  # noqa: E402
from match import ROOT, TARGET_EXE  # noqa: E402
from securom_api_map import PE  # noqa: E402

NAME, UNDECORATE = 1, 3  # import by the symbol as it is / without prefix and @size


def set_name_type(path, wanted):
    """Set the name type of every import member of the .lib; `wanted`: symbol -> name type. Returns the members seen."""
    b, i, seen = bytearray(open(path, "rb").read()), 8, 0
    while i < len(b):
        size = int(b[i + 48:i + 58])
        body = i + 60
        if b[body:body + 4] == b"\0\0\xff\xff":  # short import member: 20 byte header, symbol, DLL
            symbol = bytes(b[body + 20:b.index(b"\0", body + 20)]).decode()
            kind = struct.unpack_from("<H", b, body + 18)[0]
            struct.pack_into("<H", b, body + 18, kind & 3 | wanted[symbol] << 2)
            seen += 1
        i = body + size + (size & 1)
    open(path, "wb").write(b)
    return seen


def set_hints(path, hints):
    """Write the hints into the import members; `hints`: exported name -> hint. Returns the members seen."""
    b, i, seen = bytearray(open(path, "rb").read()), 8, 0
    while i < len(b):
        size, body = int(b[i + 48:i + 58]), i + 60
        if b[body:body + 4] == b"\0\0\xff\xff":
            symbol = bytes(b[body + 20:b.index(b"\0", body + 20)]).decode()
            at, name = body + 16, symbol if symbol in hints else symbol[1:].split("@")[0]
        else:                                    # an object file: the hint and the name are its section .idata$6
            at = name = None
            for h in range(body + 20, body + 20 + 40 * struct.unpack_from("<H", b, body + 2)[0], 40) if b[body:body + 2] == b"\x4c\x01" else ():
                if b[h:h + 8] == b".idata$6":
                    at = body + struct.unpack_from("<I", b, h + 20)[0]
                    name = bytes(b[at + 2:b.index(b"\0", at + 2)]).decode()
        if name in hints:
            struct.pack_into("<H", b, at, hints[name])
            seen += 1
        i = body + size + (size & 1)
    open(path, "wb").write(b)
    return seen


def old_form(dll, stem, names):
    """Make <stem>.lib from a compiled file that exports `names`, in the form of Visual C++ 5."""
    with open(os.path.join(OUT_LIBS, stem + ".c"), "w") as f:
        for n in sorted(names):
            name, size = n[1:].split("@")
            f.write(f"__declspec(dllexport) void __stdcall {name}({', '.join(f'int a{i}' for i in range(int(size) // 4)) or 'void'}) {{}}\n")
    vc6 = os.path.join(ROOT, "tools", "vc6.sh")
    r = subprocess.run([vc6, "cl", "/nologo", "/c", stem + ".c"], cwd=OUT_LIBS, capture_output=True, text=True)
    return r if r.returncode else subprocess.run([vc6, "lib", "/nologo", "/machine:ix86", "/LINK50COMPAT", "/def", f"/name:{dll}", f"/out:{stem}.lib",
                                                  stem + ".obj"], cwd=OUT_LIBS, capture_output=True, text=True)


def main():
    pe = PE(TARGET_EXE)
    undefined = {s[0] for path in object_files()[0] for s in Obj(open(path, "rb").read()).syms.values()
                 if s[2] == 0 and s[4] == 2}
    used = {re.sub(r"^__imp_", "", n) for n in undefined if re.search(r"@\d+$", n)}
    dlls, hints = {}, {}
    for _, dll, name, hint in pe.imports():
        dlls.setdefault(dll, []).append(name)
        hints.setdefault(dll, {})[name] = hint
    os.makedirs(OUT_LIBS, exist_ok=True)
    failed = False
    for dll, names in sorted(dlls.items()):
        stem = os.path.splitext(dll)[0]
        if os.path.exists(os.path.join(LIBDIR, stem + ".lib")):
            continue
        wanted = {}
        for name in names:
            if re.fullmatch(r"_\w+@\d+", name):
                wanted[name] = NAME
                continue
            symbols = [s for s in used if re.fullmatch(r"_%s@\d+" % re.escape(name), s)]
            if len(symbols) != 1:
                print(f"{dll}: {name}: argument size unknown (symbols in our objects: {symbols})")
                failed = True
                continue
            wanted[symbols[0]] = UNDECORATE
        decorated = set(wanted.values()) == {NAME}
        if decorated:
            r = old_form(dll, stem, wanted)
        else:
            with open(os.path.join(OUT_LIBS, stem + ".def"), "w") as f:
                f.write(f"LIBRARY {dll}\nEXPORTS\n" + "".join(f"    {s[1:]}\n" for s in sorted(wanted)))
            r = subprocess.run([os.path.join(ROOT, "tools", "vc6.sh"), "lib", "/nologo", "/machine:ix86",
                                f"/def:{stem}.def", f"/out:{stem}.lib"], cwd=OUT_LIBS, capture_output=True, text=True)
        lib = os.path.join(OUT_LIBS, stem + ".lib")
        if r.returncode or not os.path.exists(lib):
            sys.exit(f"LIB.EXE failed for {dll}:\n{r.stdout}{r.stderr}")
        assert decorated or set_name_type(lib, wanted) == len(wanted), dll
        assert set_hints(lib, hints[dll]) == len(wanted), dll
        os.remove(os.path.join(OUT_LIBS, stem + ".exp"))
        missing = {s for s in wanted if not {s, "__imp_" + s} <= library_symbols(lib)}
        print(f"{os.path.relpath(lib, ROOT)}: {len(wanted)} imports, {len(used & set(wanted))} used by our objects"
              + (f", NOT in the library: {sorted(missing)}" if missing else ""))
        failed |= bool(missing)
    libs = CRT_LIBS + SYSTEM_LIBS + [os.path.join(OUT_LIBS, n) for n in os.listdir(OUT_LIBS) if n.endswith(".lib")]
    known = {n for lib in libs for n in library_symbols(lib)}
    lost = sorted(n for n in undefined if n.startswith("__imp_") and n not in known)
    print(f"__imp_ symbols of our objects: {sum(n.startswith('__imp_') for n in undefined)}, unresolved: {lost or 0}")
    return failed or bool(lost)


if __name__ == "__main__":
    sys.exit(main())
