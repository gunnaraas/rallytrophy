#!/usr/bin/env python3
"""Replay the VC6 /G6 list scheduler (c2 0x1073af90) from a trace with hooks 10733b7b,1073af90,1073b669.
usage: schedsim.py OUT/c2t.out                      check: how many regions replay to the traced order
       schedsim.py OUT/c2t.out NAME [LINE_LO HI]    show the regions of one function: cycle, pick, priority
Rules (NOTES iteration 304): highest priority first, then lowest input number; at most 3 per cycle, one per unit
(0 integer / memory, 2 x87); an instruction may start when its earliest cycle <= cycle + the queue of its unit."""
import re, sys
def parse(path):
    regs, cur = [], None
    for l in open(path, errors='replace'):
        if l.startswith('@D '): cur = dict(name=l.split()[1], nodes={}, k=[]); regs.append(cur)
        elif l.startswith('@N') and cur:
            n = dict(i=int(re.search(r'#(\d+)', l)[1]), txt=l.rstrip().split(' | ', 1)[-1] if ' | ' in l else '')
            for f in ('prio', 'unit', 'npred', 'fold', 'line', 'height', 'nsucc', 'thr'):
                m = re.search(r'\b%s (\d+)' % f, l); n[f] = int(m[1]) if m else 0
            m = re.search(r' op(\w+) (\w+)', l); n['op'], n['a'] = (int(m[1], 16), m[2]) if m else (None, None)
            n['e'] = [(int(a), int(d), int(f, 16)) for a, d, f in re.findall(r'>(\d+):\w+:(\d+):-?\d+:(\w+)', l)]
            cur['nodes'][n['i']] = n
        elif l.startswith('@K') and cur: cur['k'].append(l.split()[1])
    return regs
def sim(r):
    N = r['nodes']; end = max(N); st = {i: dict(p=n['npred'], f=n['fold'], t=0) for i, n in N.items()}
    ready, busy, out = [], [0] * 4, []
    def release(e):
        to, _, f = e; s = st[to]; was = s['p'] != s['f']
        if f: s['f'] -= 1
        s['p'] -= 1
        if was and s['p'] == s['f']: ready.append(to)
    for to, d, f in N[0]['e']:
        st[to]['p'] -= 1
        if st[to]['p'] == st[to]['f']: ready.append(to)
    cyc = 0
    while ready and cyc < 100000:
        picks, stop = [], False
        while len(picks) < 3 and not stop:
            for i in sorted(ready, key=lambda i: (-N[i]['prio'], i)):
                if i == end: stop = True; break
                u = N[i]['unit']
                if u < 4:
                    if u in [q[1] for q in picks] or busy[u] >= 3: continue
                else:
                    if max(busy) >= 3: continue
                    u = 0
                b = max(busy[u], 0)
                if st[i]['t'] > cyc + b: continue
                ready.remove(i); picks.append((i, u)); out.append((cyc, i))
                for e in N[i]['e']:
                    st[e[0]]['t'] = max(st[e[0]]['t'], cyc + b + e[1]); release(e)
                break
            else: stop = True
        for i, u in picks: busy[u] = max(busy[u], 0) + N[i]['thr']
        busy = [b - 1 for b in busy]; cyc += 1
        if ready == [end]: break
    return out
if __name__ == '__main__':
    rs = parse(sys.argv[1]); ok = bad = 0
    for r in rs:
        o = sim(r); same = [r['nodes'][i]['a'] for _, i in o] == r['k']; ok += same; bad += not same
        if len(sys.argv) > 2 and sys.argv[2] in r['name']:
            ls = [n['line'] for n in r['nodes'].values() if n['a']]
            if len(sys.argv) > 4 and not any(int(sys.argv[3]) <= x <= int(sys.argv[4]) for x in ls): continue
            print('region', r['name'], 'lines', min(ls), max(ls), 'replay', 'ok' if same else 'DIFFERS')
            for c, i in o:
                n = r['nodes'][i]; print(f"  c{c:<4}#{i:<3} p{n['prio']:<7} h{n['height']:<4}+{n['nsucc']:<3} line {n['line']} op{n['op']:x} {n['txt'][:150]}")
    print(f'{ok} regions replay exactly, {bad} differ')
