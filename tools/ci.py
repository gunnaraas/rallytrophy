#!/usr/bin/env python3
"""Checks that need neither Visual C++ 6 nor the game: the same command runs locally and in GitHub Actions.

usage: ci.py [CHECK...]    default: every check; exit status 1 if one has a finding
                           (`compile` is left out by default where clang or the Windows headers are missing)
       ci.py --list        names and descriptions of the checks

Byte matching is NOT covered: only match.py, on a machine with the compiler and the executable, proves a match.
tools/ci_baseline.txt lists the accepted old findings (one `kind name` per line); it should only get shorter.
tools/tests/test_ci.py breaks a small tree in every way listed here and expects the finding.
"""
import collections
import csv
import os
import re
import shutil
import subprocess
import sys
import time
import traceback
from concurrent.futures import ThreadPoolExecutor
from urllib.parse import unquote

TOOLS = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, TOOLS)
import match  # noqa: E402
import progress  # noqa: E402

Finding = collections.namedtuple("Finding", "path line text")
IGNORED = {".git", "orig", "extracted", "toolchain", "build", "__pycache__", ".venv", ".claude", "tool-results"}

# ---- repository hygiene ----
GAME_OR_BUILD = set("exe dll asi flt m3d obj o lib a pdb ilk pch idb exp res iso bin zip 7z rar cab "
                    "bzf bik tga bmf bmp wav mp3 sav rep hs npf spf apf ai sha".split())
MAGIC = [(b"MZ", "a DOS/Windows program"), (b"\x7fELF", "an ELF program"), (b"\x4c\x01", "a COFF object"),
         (b"!<arch>", "a library"), (b"BIKi", "a Bink film"), (b"bbzf", "a game archive"), (b"RIFF", "a RIFF file"),
         (b"PK\x03\x04", "a zip archive"), (b"7z\xbc\xaf", "a 7z archive")]
SIZE_LIMIT = 5_000_000
# The brackets keep these patterns from matching their own source line.
SECRETS = [
    (re.compile(r"(?i)(?<![\w-])(?=[a-z-]*[0-9])[0-9a-z]{4}(?:-[0-9a-z]{4}){3}(?![\w-])"), "looks like a product key"),
    (re.compile(r"-----BEGIN [A-Z ]*PRIVATE[ ]KEY"), "private key"),
    (re.compile(r"\b(?:gh[pousr]_|github_pat_|sk-ant-)\w{16}"), "access token"),
]
PERSONAL = [
    (re.compile(r"/home/\w"), "path in a home directory"),
    (re.compile(r"(?i)\b[a-z]:\\+Users\\+\w"), "path in a user's folder"),
    (re.compile(r"/tmp/[c]laude"), "path in a scratch directory"),
]
CONFLICT = re.compile(r"^(?:<{7}|>{7}|\|{7})(?: |$)")


def tracked(root):
    """Relative paths of the files in the repository: from git, or by walking an export without .git."""
    if os.path.exists(os.path.join(root, ".git")):
        out = subprocess.run(["git", "ls-files", "-z", "--cached", "--others", "--exclude-standard"],
                             cwd=root, check=True, capture_output=True).stdout.decode()
        names = sorted(set(out.split("\0")) - {""})
    else:
        names = []
        for folder, dirs, files in os.walk(root):
            dirs[:] = sorted(d for d in dirs if d not in IGNORED)
            names += [os.path.relpath(os.path.join(folder, f), root) for f in sorted(files)]
    return [n for n in names if os.path.isfile(os.path.join(root, n)) and not os.path.islink(os.path.join(root, n))]


def text_of(root, path):
    with open(os.path.join(root, path), encoding="utf-8", errors="replace") as f:
        return f.read()


def check_hygiene(root):
    """no game files, build products, keys, personal paths or conflict markers"""
    out, names = [], tracked(root)
    for path in names:
        extension = path.rsplit(".", 1)[-1].lower() if "." in path else ""
        if extension in GAME_OR_BUILD:
            out.append(Finding(path, 0, f"*.{extension} is game content or a build product"))
            continue
        with open(os.path.join(root, path), "rb") as f:
            data = f.read()
        kind = next((what for magic, what in MAGIC if data.startswith(magic)), None)
        if kind or b"\0" in data:
            out.append(Finding(path, 0, f"is {kind or 'a binary file'}"))
            continue
        if len(data) > SIZE_LIMIT:
            out.append(Finding(path, 0, f"{len(data)} bytes, the limit is {SIZE_LIMIT}"))
        for i, line in enumerate(data.decode("utf-8", "replace").split("\n"), 1):
            for pattern, what in SECRETS + PERSONAL:
                if pattern.search(line):
                    out.append(Finding(path, i, what + " (not printed here)"))
            if CONFLICT.match(line):
                out.append(Finding(path, i, "merge conflict marker"))
    return out, f"{len(names)} files"


# ---- source ----
def source_files(root):
    return [p for p in tracked(root) if p.startswith(("src/", "include/")) and p.endswith((".c", ".cpp", ".h"))]


def live_lines(lines):
    """[(line, is it outside `#if 0`?)]"""
    out, dead = [], 0
    for line in lines:
        directive = re.match(r"\s*#\s*(if\w*|else|elif|endif)\b\s*(\w*)", line)
        word = directive.group(1) if directive else ""
        if dead:
            if word.startswith("if"):
                dead += 1
            elif word == "endif":
                dead -= 1
            elif word in ("else", "elif") and dead == 1:
                dead = 0
            out.append((line, False))
        else:
            if word == "if" and directive.group(2) == "0":
                dead = 1
            out.append((line, not dead))
    return out


def table(root, name):
    """(header, [(line number, fields)]) of analysis/<name>.csv"""
    with open(os.path.join(root, "analysis", name + ".csv"), newline="", encoding="utf-8") as f:
        reader = csv.reader(f)
        header = next(reader, [])
        return header, [(reader.line_num, row) for row in reader]


def hex_value(text):
    return int(text, 16) if re.fullmatch(r"0x[0-9a-f]+", text) else None


def known_functions(root):
    out = {}
    for name in ("functions", "functions_extra"):
        for line, row in table(root, name)[1]:
            if row and hex_value(row[0]) is not None:
                out.setdefault(hex_value(row[0]), (f"analysis/{name}.csv", line))
    return out


def check_markers(root):
    """every function of the tables has exactly one marker, and match.py finds the definition after it"""
    out, known, seen = [], known_functions(root), {}
    for path in source_files(root):
        checked = set()
        if path.startswith("src/"):
            checked = {address for address, _, _ in match.marked_functions(os.path.join(root, path))}
        for i, (line, live) in enumerate(live_lines(text_of(root, path).split("\n")), 1):
            for m in match.MARKER.finditer(line):
                address = int(m.group(2), 16)
                name = f"{m.group(1)} marker {address:#x}"
                if not path.startswith("src/"):
                    out.append(Finding(path, i, f"{name} in a header: match.py reads src/ only"))
                elif not live:
                    out.append(Finding(path, i, f"{name} inside #if 0"))
                elif address not in known:
                    out.append(Finding(path, i, f"{name} is not in functions.csv or functions_extra.csv"))
                elif address in seen:
                    out.append(Finding(path, i, f"{name} is a second one, the first is at {seen[address]}"))
                elif address not in checked:
                    out.append(Finding(path, i, f"{name} has no definition behind it: match.py skips it"))
                if live:
                    seen.setdefault(address, f"{path}:{i}")
    for address, (path, line) in sorted(known.items()):
        if progress.GAME_START <= address < progress.GAME_END and address not in seen:
            out.append(Finding(path, line, f"function {address:#x} has no marker in src/"))
    return out, f"{len(seen)} markers"


def baseline(root):
    try:
        lines = text_of(root, "tools/ci_baseline.txt").split("\n")
    except FileNotFoundError:
        return set()
    return {" ".join(l.split("#")[0].split()) for l in lines} - {""}


def instructions(code):
    """Number of assembly instructions in these lines: `__asm fld v`, `__asm { fld v }` and blocks over several lines."""
    count, inside = 0, False
    for line in code:
        at = line.find("__asm")
        if at >= 0:
            inside, line = "{" in line[at:], line[at + 5:]
        elif not inside:
            continue
        count += bool(line.strip(" \t{}\\"))
        inside = inside and "}" not in line
    return count


def asm_helpers(lines):
    """(line number, name, instructions, comment above) of every helper, macro or class with inline assembly
    that carries no function marker"""
    live = live_lines(lines)
    code = [re.sub(r"//.*", "", line) if ok else "" for line, ok in live]
    i = 0
    while i < len(code):
        if not re.search(r"\b(__asm|_emit)\b", code[i]):
            i += 1
            continue
        top = i
        while top and not (re.match(r"[A-Za-z_]|#\s*define", code[top]) and not re.match(r"\w+:\s*$", code[top])):
            top -= 1
        end = i
        if code[top].startswith("#"):
            while end + 1 < len(code) and code[end].rstrip().endswith("\\"):
                end += 1
        else:
            while end + 1 < len(code) and not code[end].startswith("}"):
                end += 1
        above = top - 1         # comment lines, blank lines and `#if 0` blocks above it belong to it
        while above >= 0 and (not live[above][1] or re.match(r"\s*(//|#\s*endif|template\b|__declspec\(naked\)|$)", lines[above])):
            above -= 1
        comment = "\n".join(line for line, ok in live[above + 1:top] if ok)
        name = re.match(r"#\s*define\s+(\w+)|(?:struct|class)\s+(\w+)|[^(]*?([\w:~]+)\s*\(", code[top])
        name = next(filter(None, name.groups()), "?") if name else "?"
        if not match.MARKER.search(comment):
            yield top + 1, name, instructions(code[i:end + 1]), comment
        i = end + 1


ORIGINAL_ASM = re.compile(r"(?i)asm-kept|inline (?:assembl|x87)|assembler|hand-written")
IDIOM = 2   # `fld v; fistp r`


def check_asm(root):
    """inline assembly is a short idiom, or its comment says that the original has it"""
    out, accepted, used, helpers = [], baseline(root), set(), 0

    def report(key, finding):
        if key in accepted:
            used.add(key)
        else:
            out.append(finding)

    for path in source_files(root):
        for line, name, size, comment in asm_helpers(text_of(root, path).split("\n")):
            helpers += 1
            if size > IDIOM and not ORIGINAL_ASM.search(comment):
                report(f"asm-helper {name}", Finding(path, line, f"{name}: assembly without `// asm-kept: <evidence>` above it"))
    where = {}
    for path in source_files(root):
        for i, line in enumerate(text_of(root, path).split("\n"), 1):
            for m in match.MARKER.finditer(line):
                where[int(m.group(2), 16)] = path, i
    for address in sorted(with_root(root, progress.marked)[2]):
        report(f"asm-function {address:#x}",
               Finding(*where[address], f"{address:#x}: inline assembly in the body without `// asm-kept: <evidence>` above the marker"))
    note = f"{helpers} helpers, {len(used)} accepted by the baseline"
    unused = sorted(k for k in accepted - used if k.startswith("asm-"))
    return out, note + (f"; no longer needed in ci_baseline.txt: {', '.join(unused)}" if unused else "")


def check_includes(root):
    """every #include "..." exists and #if / #endif are balanced"""
    out, count = [], 0
    for path in source_files(root):
        open_ifs = []
        for i, (line, live) in enumerate(live_lines(text_of(root, path).split("\n")), 1):
            m = re.match(r'\s*#\s*include\s+"([^"]+)"', line)
            if m and live:
                count += 1
                if not any(os.path.isfile(os.path.join(root, d, m.group(1))) for d in (os.path.dirname(path), "include")):
                    out.append(Finding(path, i, f'#include "{m.group(1)}": no such file'))
            m = re.match(r"\s*#\s*(if|ifdef|ifndef|else|elif|endif)\b", line)
            if m and m.group(1).startswith("if"):
                open_ifs.append(i)
            elif m and not open_ifs:
                out.append(Finding(path, i, f"#{m.group(1)} without #if"))
            elif m and m.group(1) == "endif":
                open_ifs.pop()
        out += [Finding(path, i, "#if without #endif") for i in open_ifs]
    return out, f"{count} includes"


# ---- compiler ----
class Missing(Exception):
    """A check cannot run on this machine: a finding if it was asked for by name, else only a note."""


# The target is mingw's: its headers do not work with -fms-compatibility or clang's MSVC target.
CLANG = ["clang", "--target=i686-w64-mingw32", "-fsyntax-only", "-DRT_LAYOUT_CHECKS", "-fms-extensions", "-fasm-blocks",
         "-w", "-Wno-address-of-temporary", "-fno-spell-checking", "-fno-caret-diagnostics", "-fno-color-diagnostics",
         "-ferror-limit=200", "-D__MINGW_USE_VC2005_COMPAT", "-flax-vector-conversions=all", "-Iinclude"]
OWN_HEADERS = os.path.join(TOOLS, "clang")
CLANG_C = ["-x", "c", "-std=gnu89"]
CLANG_CPP = ["-x", "c++", "-std=gnu++98", "-nostdinc++", "-Xclang", "-fno-wchar",
             "-I" + os.path.join(OWN_HEADERS, "include"), "-include", os.path.join(OWN_HEADERS, "compat.h")]
MINGW_HEADERS = "/usr/i686-w64-mingw32/include"     # Debian and Ubuntu: mingw-w64-i686-dev
LAYOUT_CHECK = re.compile(r"\s*typedef char \w+\[")


def windows_headers():
    """Options for the Windows headers: mingw's, or VC6's in $RT_WINDOWS_HEADERS."""
    folder = os.environ.get("RT_WINDOWS_HEADERS")
    if not folder:      # clang finds mingw's by itself only when mingw's GCC is installed too
        return ["-idirafter", MINGW_HEADERS] if os.path.isdir(MINGW_HEADERS) else []
    return ["-nostdinc", "-isystem", os.path.abspath(folder),
            "-D_MSC_VER=1200", "-D_MSC_EXTENSIONS", "-D_M_IX86=600", "-U__STDC__"]    # what cl.exe defines


def clang(root, options, source, text=None):
    """(exit status, [(path, line, message)], everything clang printed)"""
    r = subprocess.run(CLANG + options + windows_headers() + [source], cwd=root, input=text, capture_output=True,
                       text=True, errors="replace")
    errors = re.findall(r"^(.+?):(\d+):\d+: (?:fatal )?error: (.*)$", r.stderr, re.M)
    # Without the parts that depend on the headers, so that ci_baseline.txt fits every machine.
    return r.returncode, [(path, int(line), re.sub(r" \(aka '[^']*'\)", "", message)) for path, line, message in errors], r.stderr


def check_compile(root):
    """clang accepts every source file (syntax and types), and the size and offset checks of the classes hold"""
    if not shutil.which("clang"):
        raise Missing("clang is not installed")
    status, errors, output = clang(root, CLANG_CPP, "-", "#include <windows.h>\n")
    if status:
        reason = errors[0][2] if errors else (output.strip().split("\n")[0] or f"exit status {status}")
        raise Missing(f"clang cannot read <windows.h> ({reason}): install mingw-w64-i686-dev or set RT_WINDOWS_HEADERS")
    files = [p for p in source_files(root) if p.startswith("src/") and p.endswith((".c", ".cpp"))]
    with ThreadPoolExecutor(min(4, os.cpu_count() or 1)) as pool:
        results = list(pool.map(lambda p: clang(root, CLANG_C if p.endswith(".c") else CLANG_CPP, p), files))
    out, accepted, used = [], baseline(root), set()
    for source, (status, errors, output) in zip(files, results):
        if status and not errors:
            out.append(Finding(source, 0, f"clang failed: {output.strip()[-300:] or status}"))
        for path, line, message in errors:
            path = os.path.normpath(path)
            if not path.startswith(("src/", "include/")):       # in a library header: name the file that uses it
                path, line, message = source, 0, f"{os.path.basename(path)}:{line}: {message}"
            key = " ".join(f"compile {path} {message}".split())
            if key in accepted:
                used.add(key)
                continue
            if "negative" in message and LAYOUT_CHECK.match(text_of(root, path).split("\n")[line - 1]):
                message = "layout check fails, a size or offset of the class is not the original's: " + message
            finding = Finding(path, line, message)
            if finding not in out:      # a header is read by many files
                out.append(finding)
    layouts = sum(ok and bool(LAYOUT_CHECK.match(text)) for p in source_files(root) for text, ok in live_lines(text_of(root, p).split("\n")))
    unused = sorted(k for k in accepted - used if k.startswith("compile "))
    return out, (f"{len(files)} files, {layouts} layout checks, {len(used)} accepted by the baseline"
                 + (f"; no longer needed in ci_baseline.txt: {', '.join(unused)}" if unused else ""))


# ---- tables ----
TABLES = {  # name: (address columns, key columns that must be unique, sorted by the first column?)
    "functions": ("entry", "entry", True),
    "functions_extra": ("entry", "entry", False),       # new rows are appended
    "globals": ("address", "name", True),
    "modules": ("start end", "name", False),
    "fields": ("", "class offset slot old new", False),
    "names": ("", "old new", False),
    "api_callsites": ("site redirect_slot", "site", True),
}


def check_tables(root):
    """columns, addresses, order and duplicates of analysis/*.csv; the names of globals.csv exist in the source"""
    out, rows = [], 0
    words = set()
    for path in source_files(root):
        words.update(re.findall(r"\w+", text_of(root, path)))
    for name, (addresses, key, ordered) in TABLES.items():
        path = f"analysis/{name}.csv"
        header, body = table(root, name)
        missing = [c for c in (addresses + " " + key).split() if c not in header]
        if missing:
            out.append(Finding(path, 1, f"no column {', '.join(missing)}"))
            continue
        seen, last = {}, -1
        for line, row in body:
            rows += 1
            if len(row) != len(header):
                out.append(Finding(path, line, f"{len(row)} fields, the header has {len(header)} (quote a text that holds a comma)"))
                continue
            record = dict(zip(header, row))
            bad = [c for c in addresses.split() if hex_value(record[c]) is None]
            if bad:
                out.append(Finding(path, line, f"{', '.join(bad)}: not an address like 0x401000"))
                continue
            if "size" in record and not record["size"].isdigit():
                out.append(Finding(path, line, "size is not a number"))
            k = tuple(record[c] for c in key.split())
            if k in seen:
                out.append(Finding(path, line, f"{' '.join(k)}: also in line {seen[k]}"))
            seen.setdefault(k, line)
            if ordered:
                value = hex_value(row[0])
                if value < last:
                    out.append(Finding(path, line, f"{row[0]} is not in order"))
                last = value
            if name == "globals" and not set(re.findall(r"\w+", record["name"])) <= words:
                out.append(Finding(path, line, f"{record['name']} is not in src/ or include/: renamed without this table?"))
            if name == "modules" and hex_value(record["start"]) >= hex_value(record["end"]):
                out.append(Finding(path, line, f"{record['name']}: start is not below end"))
    return out, f"{rows} rows"


# ---- documents ----
def check_links(root):
    """relative links in the Markdown files lead to a file"""
    out, count = [], 0
    for path in tracked(root):
        if not path.endswith(".md"):
            continue
        fenced = False
        for i, line in enumerate(text_of(root, path).split("\n"), 1):
            if line.lstrip().startswith("```"):
                fenced = not fenced
            if fenced:
                continue
            for target in re.findall(r"\]\(<?([^)\s>]+)>?(?:\s+\"[^\"]*\")?\)", re.sub(r"(`+).*?\1", "x", line)):
                file = unquote(target.split("#")[0])
                if not re.search(r"[./]", file) or re.match(r"[a-z]+:", file):  # `a[i](p)` is code, not a link
                    continue
                count += 1
                if not os.path.exists(os.path.join(root, os.path.dirname(path), file)):
                    out.append(Finding(path, i, f"link to {target}: no such file"))
    return out, f"{count} links"


def with_root(root, function):
    """Calls a function of progress.py for another tree."""
    old, progress.ROOT = progress.ROOT, root
    try:
        return function()
    finally:
        progress.ROOT = old


def check_progress(root):
    """the generated progress report and picture are those of the present markers and tables"""
    text, image = with_root(root, progress.summary)
    undated = lambda t: re.sub(r"_Updated \S+ by", "_Updated by", t).strip()
    path = "analysis/PROGRESS-REPORT.md"
    content = text_of(root, path)
    out = []
    if content.count(progress.BEGIN) != 1 or content.count(progress.END) != 1:
        out.append(Finding(path, 0, "the progress block has lost its markers"))
    elif undated(content.split(progress.BEGIN)[1].split(progress.END)[0]) != undated(text):
        out.append(Finding(path, content[:content.index(progress.BEGIN)].count("\n") + 1,
                           "out of date: run python3 -I tools/progress.py"))
    if text_of(root, "analysis/" + progress.SVG_NAME) != image:
        out.append(Finding("analysis/" + progress.SVG_NAME, 0, "out of date: run python3 -I tools/progress.py"))
    return out, re.search(r"Byte-exact \| ([^|]*?) \|", text).group(1) + " functions exact"


# ---- tools ----
def check_tools(root):
    """the Python and shell tools have no syntax error, and tools/tests passes"""
    out, count = [], 0
    for path in tracked(root):
        if path.startswith("tools/") and path.endswith(".py"):
            count += 1
            try:
                compile(text_of(root, path), path, "exec", dont_inherit=True)
            except SyntaxError as error:
                out.append(Finding(path, error.lineno or 0, f"syntax error: {error.msg}"))
        elif path.startswith("tools/") and path.endswith(".sh"):
            count += 1
            shell = "bash" if "bash" in text_of(root, path).split("\n")[0] else "sh"
            r = subprocess.run([shell, "-n", os.path.join(root, path)], capture_output=True, text=True)
            if r.returncode:
                line = re.search(r": (?:line )?(\d+): ", r.stderr)
                out.append(Finding(path, int(line.group(1)) if line else 0, "shell syntax error"))
    tests = "no tests"
    if os.path.isdir(os.path.join(root, "tools", "tests")):
        r = subprocess.run([sys.executable, "-I", "-B", "-W", "ignore::ResourceWarning", "-m", "unittest", "discover", "-s", os.path.join(root, "tools", "tests")],
                           capture_output=True, text=True, cwd=root)
        ran = re.search(r"Ran (\d+) test", r.stderr)
        tests = f"{ran.group(1) if ran else 0} tests"
        if r.returncode or not ran or ran.group(1) == "0":
            print(r.stderr, file=sys.stderr)
            failed = re.findall(r"^(?:FAIL|ERROR): (.*)", r.stderr, re.M)
            out.append(Finding("tools/tests", 0, "failed: " + (", ".join(failed) or "no test ran")))
    return out, f"{count} scripts, {tests}"


CHECKS = {"hygiene": check_hygiene, "markers": check_markers, "asm": check_asm, "includes": check_includes,
          "compile": check_compile, "tables": check_tables, "links": check_links, "progress": check_progress, "tools": check_tools}


def main(argv):
    root = progress.ROOT
    if argv == ["--list"]:
        for name, check in CHECKS.items():
            print(f"{name:9} {check.__doc__}")
        return 0
    unknown = [a for a in argv if a not in CHECKS]
    if unknown:
        sys.exit(f"unknown check: {' '.join(unknown)} (known: {' '.join(CHECKS)})")
    github = os.environ.get("GITHUB_ACTIONS") == "true"
    rows, details, failed = [], [], False
    for name in argv or CHECKS:
        start = time.monotonic()
        try:
            findings, note = CHECKS[name](root)
        except Missing as reason:
            if not argv:
                print(f"{name:9} {'skipped':12} {'':7}  {reason}", flush=True)
                rows.append(f"| {name} | {CHECKS[name].__doc__} | skipped | {reason} | |")
                continue
            findings, note = [Finding("tools/ci.py", 0, f"{name} cannot run: {reason}")], ""
        except (Exception, SystemExit) as error:  # a table too broken to read must not hide the other checks
            traceback.print_exc()
            findings, note = [Finding("tools/ci.py", 0, f"{name} stopped: {type(error).__name__}: {error}")], ""
        seconds = time.monotonic() - start
        failed |= bool(findings)
        verdict = f"{len(findings)} findings" if findings else "ok"
        print(f"{name:9} {verdict:12} {seconds:5.1f} s  {note}", flush=True)
        rows.append(f"| {name} | {CHECKS[name].__doc__} | {'❌ ' + verdict if findings else '✅'} | {note} | {seconds:.1f} s |")
        for f in findings:
            place = f"{f.path}:{f.line}" if f.line else f.path
            print(f"    {place}: {f.text}")
            details.append(f"- `{place}`: {f.text}")
            if github:
                text = f.text.replace("%", "%25").replace("\n", "%0A")
                print(f"::error file={f.path},line={f.line or 1},title={name}::{text}")
    if os.environ.get("GITHUB_STEP_SUMMARY"):
        with open(os.environ["GITHUB_STEP_SUMMARY"], "a", encoding="utf-8") as f:
            f.write("## Checks\n\n| Check | What it proves | Result | Seen | Time |\n|---|---|---|---|---|\n" + "\n".join(rows) + "\n\n")
            if details:
                more = f"\n- ... and {len(details) - 200} more in the log" if len(details) > 200 else ""
                f.write("## Findings\n\n" + "\n".join(details[:200]) + more + "\n\n")
            try:
                f.write("## Progress\n\nFrom the markers in the source; CI cannot compile and compare.\n\n"
                        + with_root(root, progress.summary)[0].split("![")[0])
            except (Exception, SystemExit) as error:
                f.write(f"No progress numbers: {type(error).__name__}\n")
    return 1 if failed else 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
