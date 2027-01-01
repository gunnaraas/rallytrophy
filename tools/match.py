#!/usr/bin/env python3
"""Compile every source file under src/ with VC6 and check each marked function.

A function is marked by a comment on the line(s) right before its definition:
    // FUNCTION: RALLYTROPHY 0x4a1ad0
Functions that are known not to match yet are marked NONMATCHING instead; they
are compiled and compared but don't fail the run.
An optional // SYMBOL: <exact COFF name> disambiguates overloads; with it, no definition has to follow (compiler-generated functions).
The function's size comes from analysis/functions.csv or analysis/functions_extra.csv.

usage: match.py [--quiet] [--changed] [FILE...]   (default: every .c/.cpp under src/)
  --quiet    don't print MATCH or NONMATCHING lines; compiler output, COMPILE FAILED,
             DIFF blocks of FUNCTION-marked mismatches and the summary are still printed,
             plus one extra line counting MATCH / NONMATCHING / DIFF / COMPILE FAILED.
             A marker whose definition is not found is reported on stderr (WARNING line).
  --changed  check only src/ files that are modified, staged or untracked relative to
             HEAD (git); if any file under include/ changed, check every file instead.
Without flags the behaviour and output are unchanged.
exit status: 0 if every marked function matches
"""
import csv
import glob
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TARGET_EXE = os.path.join(ROOT, "orig", "RallyTrophy.exe")
CFLAGS = ["/nologo", "/c", "/O2", "/Oa", "/G6", "/W3", "/I", "..\\..\\include"]
# /YX stands for a precompiled header here; compile_source() makes a real one (/Yc, then /Yu) of each file's leading #includes, up to
# "#pragma hdrstop" if there is one. The original was built so (analysis/linking.md, "How the original was linked"): only with /Yu does VC6 lay out the
# variables without initialiser from the last to the first; without it, and with /YX, their order is a hash of the names. As with /YX the
# out-of-line copies of header inline functions come at the end of the object (analysis/NOTES-log.md, "Emission order").
CXXFLAGS = CFLAGS + ["/GX", "/YX"]
# Extra flags for experiments, e.g. RT_EXTRA_FLAGS="/Oa" (not for normal use).
CFLAGS += os.environ.get("RT_EXTRA_FLAGS", "").split()
CXXFLAGS += os.environ.get("RT_EXTRA_FLAGS", "").split()

MARKER = re.compile(r"\b(FUNCTION|NONMATCHING):\s*RALLYTROPHY\s+0x([0-9a-fA-F]+)")
DEFINITION = re.compile(r"^[\w\s\*&<>,:]*?((?:\w+::)*(?:operator\s*[^\s(]+|~?\w+))\s*\(")


def marked_functions(path, warn=False):
    """Yield (address, name or explicit COFF selector, nonmatching) per definition.

    A marker whose definition is not within 15 lines after its comment block (and before the next marker) is skipped;
    with warn=True (match.py's own runs) each such marker is reported on stderr."""
    lines = open(path).read().splitlines()
    for i, line in enumerate(lines):
        m = MARKER.search(line)
        if not m:
            continue
        symbol = None
        j = i + 1
        while j < len(lines) and lines[j].lstrip().startswith("//") and not MARKER.search(lines[j]):  # comment block of any length
            override = re.match(r"\s*//\s*SYMBOL:\s*(\S+)\s*$", lines[j])
            symbol = override.group(1) if override else symbol  # the last one counts
            j += 1
        found = symbol is not None  # names the function exactly: compiler-generated and inline ones have no definition here
        if found:
            yield int(m.group(2), 16), symbol, m.group(1) == "NONMATCHING"
        for follow in lines[j:j + 15] if not found else ():
            if MARKER.search(follow):  # the next marker: never take its definition
                break
            d = DEFINITION.match(follow)
            if d and not follow.lstrip().startswith(("/*", "//", "*")):
                yield int(m.group(2), 16), d.group(1), m.group(1) == "NONMATCHING"
                found = True
                break
        if not found and warn:
            print(f"WARNING {path}:{i + 1}: no definition of {m.group(1)} 0x{m.group(2)} within 15 lines after its "
                  f"comment block (before the next marker); this function is not checked", file=sys.stderr, flush=True)


def changed_sources():
    """src/ files differing from HEAD (modified, staged or untracked); None if include/ changed."""
    def git(*args):
        return subprocess.run(["git", *args], capture_output=True, text=True, cwd=ROOT, check=True).stdout.split()
    paths = set(git("diff", "--name-only", "--relative", "HEAD", "--", "src", "include"))
    paths |= set(git("ls-files", "--others", "--exclude-standard", "--", "src", "include"))
    if any(p.startswith("include/") for p in paths):
        return None
    return sorted(os.path.join(ROOT, p) for p in paths
                  if p.startswith("src/") and p.endswith((".c", ".cpp")) and os.path.exists(os.path.join(ROOT, p)))


def include_block(text):
    """Length of the leading #include block: up to #pragma hdrstop, or else the last #include in
    front of the first code, as /YX finds it."""
    blank = lambda m: re.sub(r"[^\n]", " ", m[0])
    plain = re.sub(r"//[^\n]*", blank, re.sub(r"/\*.*?\*/", blank, text, flags=re.S))
    end = depth = 0
    for m in re.finditer(r"[^\n]*\n", plain):
        line = m[0].strip()
        depth += bool(re.match(r"#\s*if", line)) - bool(re.match(r"#\s*endif", line))
        if re.match(r"#\s*pragma\s+hdrstop\b", line):
            break
        if re.match(r"#\s*(include|endif)\b", line) and not depth:
            end = m.end()
        elif line and not line.startswith("#"):
            break
    return end


def split_source(src, folder):
    """Write src into folder as includes.pch.h (its leading #includes), includes.cpp and the rest under its own name. False: it has none."""
    with open(src, encoding="latin1", newline="") as f:
        text = f.read()
    end = include_block(text)
    header = '#include "includes.pch.h"\n'
    if end:
        for name, content in (("includes.pch.h", text[:end]), ("includes.cpp", header),
                              (os.path.basename(src), header + "#line %d\n" % (text.count("\n", 0, end) + 1) + text[end:])):
            with open(os.path.join(folder, name), "w", encoding="latin1", newline="") as f:
                f.write(content)
    return bool(end)


def compile_source(src, outdir, flags):
    """cl in outdir. With /YX in flags the leading #includes become a header of their own, precompiled with /Yc and used with /Yu:
    see CXXFLAGS. The files have the source's name, so the object and the messages look as if cl had read the source."""
    cl = [os.path.join(ROOT, "tools", "vc6.sh"), "cl"]
    run = lambda folder, *a: subprocess.run([*cl, *a], capture_output=True, text=True, cwd=folder)
    name = os.path.basename(src)
    stem = os.path.splitext(name)[0]
    with tempfile.TemporaryDirectory(prefix=stem + ".", dir=outdir) as d:
        up = [os.path.relpath(os.path.join(ROOT, "include"), d).replace("/", "\\") if f.startswith("..") else f for f in flags if f != "/YX"]
        up += ["/I", os.path.relpath(os.path.dirname(src), d).replace("/", "\\")]
        if "/YX" not in flags or not split_source(src, d):
            return run(outdir, *flags, os.path.relpath(src, outdir).replace("/", "\\"))
        cc = run(d, *up, "/Ycincludes.pch.h", "/Fpincludes.pch", "includes.cpp")
        if cc.returncode == 0:
            cc = run(d, *up, "/Yuincludes.pch.h", "/Fpincludes.pch", "/Fo..\\" + stem + ".obj", name)
        return cc


def main(argv):
    quiet = "--quiet" in argv
    changed = "--changed" in argv
    files = [a for a in argv if a not in ("--quiet", "--changed")]
    if changed:
        found = changed_sources()
        if found is None:
            print("note: a file under include/ changed; checking every file")
            files = []
        elif not found and not files:
            print("no changed files under src/")
            return 0
        else:
            files = sorted(set(files) | set(found))
    sizes = {}
    entries = []
    # functions_extra.csv adds functions Ghidra didn't find (e.g. only referenced as data).
    for name in ("functions.csv", "functions_extra.csv"):
        for r in csv.DictReader(open(os.path.join(ROOT, "analysis", name))):
            sizes[int(r["entry"], 16)] = int(r["size"])
    entries = sorted(sizes)
    def limit(address):  # bytes to the next known function
        later = [e for e in entries if e > address]
        return str(later[0] - address) if later else ""
    files = files or sorted(glob.glob(os.path.join(ROOT, "src", "**", "*.c*"), recursive=True))
    outdir = os.path.join(ROOT, "build", "obj")
    os.makedirs(outdir, exist_ok=True)
    total = matched = near = 0
    failed = 0
    for src in files:
        src = os.path.abspath(src)
        cplusplus = src.endswith(".cpp")
        obj = os.path.join(outdir, os.path.splitext(os.path.basename(src))[0] + ".obj")
        flags = CXXFLAGS if cplusplus else CFLAGS
        rel = os.path.relpath(src, outdir).replace("/", "\\")
        cc = compile_source(src, outdir, flags)
        log = "\n".join(l for l in cc.stdout.replace("\r", "").splitlines()
                        if l.strip() and l.strip() != os.path.basename(src))
        if log:
            print(log)
        if cc.returncode != 0:
            print(f"COMPILE FAILED {src}")
            failed += 1
            total += sum(1 for f in marked_functions(src, warn=True) if not f[2])
            continue
        for address, name, nonmatching in marked_functions(src, warn=True):
            if nonmatching:
                r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "objcmp.py"),
                                    obj, name, TARGET_EXE, hex(address), str(sizes[address]), limit(address)],
                                   capture_output=True, text=True)
                if not quiet:
                    print("NONMATCHING " + (r.stdout.splitlines() or [r.stderr.strip()])[0])
                near += 1
                continue
            total += 1
            r = subprocess.run([sys.executable, "-I", os.path.join(ROOT, "tools", "objcmp.py"),
                                obj, name, TARGET_EXE, hex(address), str(sizes[address]), limit(address)],
                               capture_output=True, text=True)
            if not (quiet and r.returncode == 0):
                print(r.stdout.rstrip() or r.stderr.rstrip())
            matched += r.returncode == 0
    print(f"\n{matched}/{total} marked functions match" + (f" ({near} NONMATCHING)" if near else ""))
    if quiet:
        print(f"MATCH {matched} / NONMATCHING {near} / DIFF {total - matched} / COMPILE FAILED {failed}")
    return 0 if matched == total else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
