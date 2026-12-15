"""TU boundary map: find per-TU ctype<wchar_t>::id guard/atexit initialiser pairs in the original exe and
compare them with the src/ files' function-marker ranges.  Usage: python3 -I tools/tu/boundary_map.py [--all]"""
import re, glob, os, sys, struct
R = re.compile(r'(?:FUNCTION|NONMATCHING|STUB)\w*:\s*RALLYTROPHY\s+0x([0-9a-fA-F]+)')
TEXT_VA, TEXT_OFF, TEXT_LEN = 0x401000, 0x1000, 0xe0000
G = re.compile(rb'\x8a\x0d(....)\xb0\x01\x84\xc8\x75\x08\x0a\xc8\x88\x0d(....)\xe9(....)'
               rb'\x90{7}\x68(....)\xe8(....)\x59\xc3', re.S)

def pairs(exe='orig/RallyTrophy.exe'):
    t = open(exe, 'rb').read()[TEXT_OFF:TEXT_OFF + TEXT_LEN]
    out = []
    for m in G.finditer(t):
        a = TEXT_VA + m.start()
        g1, g2, rel, ini, _ = m.groups()
        if g1 != g2 or TEXT_VA + m.start() + 25 + struct.unpack('<i', rel)[0] != a + 32 or len(m.group(0)) != 25 + 7 + 12 + 0:
            pass
        if a + 25 + struct.unpack('<i', rel)[0] == a + 32:
            out.append(a)
    return out

def markers():
    m = {}
    for f in sorted(glob.glob('src/*.c*')):
        for l in open(f, errors='ignore'):
            r = R.search(l)
            if r:
                m.setdefault(os.path.basename(f), []).append(int(r.group(1), 16))
    return {f: sorted(v) for f, v in m.items()}

def main():
    import bisect
    P = pairs(); M = markers()
    ends = [p + 0x20 for p in P]            # a TU's segment ends with its pair
    print(f"{len(P)} pairs (ctype<wchar_t>::id guard+atexit); segments = address ranges between pair ends")
    seg = {}                                # segment index -> {file: [addrs]}
    fseg = {}                               # file -> {segment: [addrs]}
    for f, v in M.items():
        for a in v:
            k = bisect.bisect_left(ends, a)   # first pair end >= a
            seg.setdefault(k, {}).setdefault(f, []).append(a)
            fseg.setdefault(f, {}).setdefault(k, []).append(a)
    def rng(k):
        return (ends[k-1] + 1 if k else 0x401000, ends[k] if k < len(ends) else 0x4c0000)
    print("(a) files spanning 2+ segments (split candidates), segment = lo-hi: n functions, other files interleaved in segment:")
    for f in sorted(fseg, key=lambda f: min(fseg[f][k][0] for k in fseg[f])):
        ks = sorted(fseg[f])
        if len(ks) < 2 or len(M[f]) > 300: continue
        print(f"  {f}: {len(ks)} segments")
        for k in ks:
            lo, hi = rng(k); others = sorted(set(seg[k]) - {f})
            print(f"    {lo:x}-{hi:x}: {len(fseg[f][k])} fns {min(fseg[f][k]):x}..{max(fseg[f][k]):x}  others={others}")
    print("(c) files with 2+ pairs inside their marker range = same list; merged-file check: files whose header notes say merged:")
    for f in sorted(M):
        t = open('src/' + f, errors='ignore').read()
        if re.search(r'merged|merge', t[:3000], re.I):
            ks = sorted(fseg[f]); print(f"  {f}: {len(ks)} segment(s) {[hex(rng(k)[1]) for k in ks]}")
    print("(b) segments holding 2+ files (weak merge candidates; segment without pair-bearing TU boundary between them):")
    for k in sorted(seg):
        if len(seg[k]) > 1:
            lo, hi = rng(k)
            print(f"  {lo:x}-{hi:x}: " + ", ".join(f"{f}({len(v)})" for f, v in sorted(seg[k].items(), key=lambda x: min(x[1]))))
    if '--all' in sys.argv: print([hex(p) for p in P])

main()
