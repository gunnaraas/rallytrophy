import itertools,collections,time
from fast import *
OI={o[1]:q for q,o in enumerate(ops) if o[0]=='a'}
def go2(moves,ins=()):
    """moves {field: ('at',event,order)} : field allocated at op of that event instead of its own place"""
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; N={}; at=collections.defaultdict(list); ins=dict(ins)
    for f,(e,o) in moves.items(): at[OI[e]].append((o,T[f]))
    gone={T[f] for f in moves}
    for q,(k,x,_) in enumerate(ops):
        l=[z for _,z in sorted(at.get(q,()))]
        a,b=ins.get(q,(0,0))
        for z in l+[None]*a:
            if free: v=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                v=n1;n1+=1
            if z is not None: N[z]=v
        x0=x if k!='t' else x
        if k=='t':
            x0+=b
            while x0:
                if nt==et: nt=G;et=G=G+32
                d=min(x0,et-nt); nt+=d; x0-=d
        else:
          for _ in range(b):
                if nt==et: nt=G;et=G=G+32
                nt+=1
          if k=='a':
            if x in gone: continue
            if free: N[x]=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                N[x]=n1; n1+=1
          elif x in N: free.append(N[x])
    N['g']=G; return N
def opts(p,early,late):
    c='xyz'; o=[('cur',{})]
    for perm in ('xyz','zyx'): o.append(('own_'+perm,{p+a:(early,i) for i,a in enumerate(perm)}))
    o.append(('ownx',{p+'x':(early,0)}))
    o.append(('latex',{p+'x':(late,0)}))
    return o
G=[('pp',61,2021),('f',137,1976),('u',145,1926),('r',174,1439),('a',190,2033)]
if __name__=='__main__':
    res=[]
    for combo in itertools.product(*[opts(*g) for g in G]):
        mv={}
        for n,d in combo: mv.update(d)
        s=score(go2(mv)); res.append((bad(s),s,[n for n,_ in combo]))
    res.sort(key=lambda r:r[0]); print(collections.Counter(r[0] for r in res))
    for r in res[:40]: print(r)
