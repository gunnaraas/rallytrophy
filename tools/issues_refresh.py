#!/usr/bin/env python3
"""Refresh the GitHub module issues at a daily checkpoint: each issue's <!-- status --> block and title count from the
// NONMATCHING markers in src/ and analysis/nonmatching-triage.md (run tools/triage.py first). Issues whose functions
are all exact are closed; NONMATCHING functions no module issue lists go to #94. Update #65's headline by hand.
usage: issues_refresh.py [--apply] [--pr N]   (dry run by default; --pr names the PR in close comments)"""
import datetime, glob, json, re, subprocess, sys, tempfile

APPLY = "--apply" in sys.argv
DATE = datetime.date.today().isoformat()
PR = sys.argv[sys.argv.index("--pr") + 1] if "--pr" in sys.argv else None
nm = {}
for f in sorted(glob.glob("src/*.cpp")):
    for m in re.finditer(r"// NONMATCHING: RALLYTROPHY (0x[0-9a-f]+)", open(f, errors="replace").read()):
        nm[int(m.group(1), 16)] = f

tri = {}
for line in open("analysis/nonmatching-triage.md"):
    c = [x.strip() for x in line.split("|")]
    if len(c) > 7 and c[1].strip("`").startswith("0x"):
        tri[int(c[1].strip("`"), 16)] = c

def row(a):
    c = tri.get(a)
    if c:
        name, built, orig, diff = c[3], c[5], c[6], c[7]
    else:
        name, built, orig, diff = "?", "?", "?", "?"
    return "| `%s` | `%s` | %s | %s / %s | %s |" % (hex(a), name.strip("`"), nm[a], built, orig, diff)

HEAD = "| Address | Function | File | Built / orig bytes | Diff bytes |\n|---|---|---|---|---|"

def gh(*args):
    return subprocess.run(["gh", *args], capture_output=True, text=True, check=True).stdout

issues = json.loads(gh("issue", "list", "--state", "open", "--limit", "100", "--json", "number,title,body"))
claimed = set()
plans = []
for i in issues:
    n, t, b = i["number"], i["title"], i["body"]
    m = re.search(r"<!-- status -->(.*?)<!-- /status -->", b, re.S)
    if n == 94 or not m or not t.startswith("Match "):
        continue
    rest = b[m.end():]
    listed = {int(x, 16) for x in re.findall(r"`(0x4[0-9a-f]{5})`", m.group(1) + rest)}
    still = sorted(a for a in listed if a in nm)
    claimed |= set(still)
    name = re.match(r"Match (.*?): ", t).group(1)
    if not still:
        plans.append((n, "close", name, None, None))
        continue
    block = ("<!-- status -->\n**Status %s** (current source markers; sizes from `analysis/nonmatching-triage.md`): "
             "%d function(s) still NONMATCHING.\n\n%s\n%s\n\nThe table below is the original 2026-11 snapshot; rows "
             "not listed above now match.\n<!-- /status -->") % (DATE, len(still), HEAD, "\n".join(row(a) for a in still))
    title = "Match %s: %d NONMATCHING function%s" % (name, len(still), "" if len(still) == 1 else "s")
    plans.append((n, "edit", title, b[:m.start()] + block + b[m.end():], t))

rest = sorted(a for a in nm if a not in claimed)
b94 = json.loads(gh("issue", "view", "94", "--json", "body"))["body"]
intro = b94.split("\n\n|")[0]
body94 = "%s\n\n**Status %s:** %d function(s).\n\n%s\n%s\n" % (intro, DATE, len(rest), HEAD, "\n".join(row(a) for a in rest))
plans.append((94, "edit", "Match functions not covered by a module issue: %d NONMATCHING functions" % len(rest), body94, None))

for p in plans:
    print(p[0], p[1], p[2], "" if p[1] == "close" else "(was: %s)" % p[4])
print("total NONMATCHING", len(nm), "claimed by modules", len(claimed), "in #94", len(rest))
if APPLY:
    for n, kind, title, body, _ in plans:
        if kind == "close":
            gh("issue", "close", str(n), "--comment", "All functions of this module are byte-exact as of %s%s." % (DATE, " (PR #%s)" % PR if PR else ""))
        else:
            with tempfile.NamedTemporaryFile("w", suffix=".md", delete=False) as tf:
                tf.write(body)
            gh("issue", "edit", str(n), "--title", title, "--body-file", tf.name)
    print("applied")
