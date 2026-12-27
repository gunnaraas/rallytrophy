# loopcheck.py TRACE...: checks the loop rules of analysis/NOTES-log.md (iteration 306) on the @H lines of proxy.c and prints the counts.
# Needs the hooks listed in README.md, iteration 306.
import re,sys,collections
c=collections.Counter(); bad=[]
def sym(s): m=re.search(r'\{(\d+/\d+)',s); return m and m.group(1)
def adr(l): m=re.search(r'line -?\d+ ([0-9a-f]+) op([0-9a-f]+)',l); return m and m.groups()
for f in [a for a in sys.argv[1:] if a!='-v']:
    name=None; hoists=[]; stage=None; blk=None; pre={}; lat={}
    cand=[]; new=[]; loops=set()
    def close():
        # rule 2: new IVs of a round in the order of the popped candidates (one per distinct result with a new IV)
        global cand,new
        if new: c['rounds']+=1
        cand=[]; new=[]
    for l in open(f):
        if not l.startswith('@H'): continue
        t=l[3:].rstrip()
        if t.startswith('LOOP'): name=t; hoists=[]; pre={}; lat={}; starts=[]; stage=None; c['loops']+=1; nh=0; ups=collections.defaultdict(list); order=[]
        elif t.startswith('hoist'): hoists.append(adr(t)[0]); c['hoists']+=1
        elif t.startswith('reduce'):
            if new: close()
            cand.append(t); c['candidates']+=1
        elif t.startswith('new IV'): new.append(sym(t)); c['new IVs']+=1
        elif t.startswith('start'): starts.append(adr(t)[0])
        elif t.startswith('update'): c['updates']+=1; ups[new[-1]].append(adr(t)[0])
        elif t.startswith('combine'): c['combined']+=1
        elif re.match(r'(after|end)',t):
            stage=re.match(r'(after[^(]*|end)',t).group(0).strip(); pre[stage]=[]; lat[stage]=[]
        elif t.strip()=='preheader:': blk=pre
        elif t.strip()=='latch:': blk=lat
        elif stage and blk is not None and t.startswith('    line'):
            blk[stage].append((adr(t)[0],adr(t)[1],t.split(':',1)[1]))
        # when the preheader after strength reduction is complete (latch header follows), compare
        if t.strip()=='latch:':
            p=[x[0] for x in pre[stage]]
            if stage=='after hoisting' and hoists:
                k=[a for a in p if a in hoists]; c['hoist order ok' if k==[h for h in hoists if h in p] and p[len(p)-len(k):]==k else 'hoist order BAD']+=1
                if not(p[len(p)-len(k):]==k): bad.append((f,name,'hoist'))
            if stage=='after strength reduction' and starts:
                hs=[p.index(h) for h in hoists if h in p]; ss=[p.index(s) for s in starts if s in p]
                ok=ss==sorted(ss) and (not hs or not ss or max(hs)<min(ss)); c['start order ok' if ok else 'start order BAD']+=1
                if not ok: bad.append((f,name,'start'))
        if t.strip().startswith('behind'): order.append((ups[new[-1]][-1],adr(t)[0]))
        if t.startswith('after copy cleanup'):
            # rule 3: every update is put directly behind the update of its base IV; replay the insertions and compare the latch
            q=[x[0] for x in lat.get('after strength reduction',[])]; sim=[x[0] for x in lat.get('after the first combine',[])]
            for a,b in order:
                if a in sim: sim.remove(a) # address of a deleted instruction, used again
                if b in sim: sim.insert(sim.index(b)+1,a)
            r=[a for a in sim if a in q]; new_=[a for a,b in order if a in r]
            if len(set(new_))>1: c['latch order ok' if r==[a for a in q if a in r] else 'latch order BAD']+=1; '-v' in sys.argv and r!=[a for a in q if a in r] and print(r,[a for a in q if a in r]); c['updates in checked latches']+=len(set(new_))
        if stage=='end' and t.strip()=='latch:' and lat.get('after test replacement') is not None:
            a=' '.join(x[2] for x in lat['after test replacement']); b=' '.join(x[2] for x in lat.get('after countdown',[])); c['countdown' if a!=b else 'no countdown']+=1
for k,v in sorted(c.items()): print(f'{v:6} {k}')
for x in bad[:10]: print(*x)
