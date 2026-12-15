#!/usr/bin/env python3
"""split.py SRC.cpp [--keep NAME] [--move 0xADDR=SEGADDR]... NAME_FOR_SEGMENT... : split a src file at the
ctype<wchar_t>::id pairs (tools/tu/boundary_map.py).  Each NAME is "unk_XXXXXX.cpp" ; output file names are given
in segment order (lowest segment first); the file named by --keep gets the original header comments.  Items keep
their order; unmarked items attach to the next marked item; --move reassigns a function to the segment of SEGADDR.
Only a helper for iteration 173; check results with verify.py and match.py."""
import sys, io, contextlib, bisect, re
with contextlib.redirect_stdout(io.StringIO()):
    sys.path.insert(0, 'tools/tu'); import merge, boundary_map as B
args = sys.argv[1:]; src = args.pop(0); keep = None; move = {}; names = []
while args:
    a = args.pop(0)
    if a == '--keep': keep = args.pop(0)
    elif a == '--move': k, v = args.pop(0).split('='); move[int(k, 16)] = int(v, 16)
    else: names.append(a)
ends = [p + 0x20 for p in B.pairs()]
seg = lambda a: bisect.bisect_left(ends, move.get(a, a))
its = merge.parse(open(src, errors='surrogateescape').read())
keys = [merge.key(i) for i in its]
first = next(i for i, it in enumerate(its) if merge.kind(it) == 'code')
segs = sorted({seg(k) for k in keys if k})
assert len(segs) == len(names), (segs, names)
nm = dict(zip(segs, names)); out = {n: [] for n in names}
nxt = None; asg = [None] * len(its)
for i in range(len(its) - 1, first - 1, -1):
    if keys[i]: nxt = nm[seg(keys[i])]
    asg[i] = nxt or names[-1]
pre = its[:first]
for n in names:
    keepit = (n == keep)
    txt = []
    for p in pre:
        if keepit or merge.kind(p) == 'pp':
            txt.append(p if keepit else '\n'.join(l for l in p.split('\n') if not l.strip().startswith('//')))
    hdr = '' if keepit else f'// 2026-12-14 (iteration 173): split from {src.split("/")[-1]} at the ctype<wchar_t>::id pair ending this segment.\n'
    out[n] = [hdr + '\n'.join(txt)]
for i in range(first, len(its)): out[asg[i]].append(its[i])
d = src.rsplit('/', 1)[0]
for n, v in out.items():
    open(f'{d}/{n}', 'w').write('\n'.join(v) + '\n'); print(n, sum(1 for x in v if merge.key(x)), 'fns')
