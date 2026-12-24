from s4 import *
def fine(a):
    n,src,ms,ns,cond_=a; v=load(n,src); pre(v); C=cond(v); ops=v.ops
    e0=min(q for q,o in enumerate(ops) if o[0]=='a' and v.ev[o[2]][1]==5 and q>40)
    syms=[q for q in range(e0) if ops[q][0]=='a']; T=sum(o[1] for o in ops[:e0] if o[0]=='t'); r=collections.defaultdict(list)
    for m in ms:
        S=len(syms)-m
        U=set(x for c in C if c for x in ([c[1],c[2]] if c[0]=='m' else [y for p in c[1] for y in p]))
        fr=[q for q in syms if ops[q][1] not in U]
        if S<13 or m>len(fr): continue
        dr=set(fr[:max(0,m)]); ks=[ops[q] for q in syms if q not in dr]+[('a',-1-i,ops[0][2]) for i in range(max(0,S-len(syms)))]
        for n_ in ns:
            t=T-n_
            if t<0: continue
            new=[];z=0
            for i,o in enumerate(ks):
                new.append(o); b=t*(i+1)//len(ks)
                if b>z: new.append(('t',b-z,o[2])); z=b
            N=go(new+ops[e0:]); s=sc(C,N); w=sum(c in 'xf?' for c in s)
            if w<=1: r[s].append((m,n_))
    return n,dict(r)
def finepool(items,ms=range(-60,56),ns=range(-420,262,2)):
    jobs=[(n,a,list(ms)[i::4],ns,0) for n,a in items for i in range(4)]
    with mp.Pool(8,maxtasksperchild=1) as p: o=p.map(fine,jobs,1)
    R=collections.defaultdict(lambda:collections.defaultdict(list))
    for n,r in o:
        for s,x in r.items(): R[n][s]+=x
    for n in R:
        print(n)
        for s,x in sorted(R[n].items()): x.sort(key=lambda t:abs(t[0])+abs(t[1])/4); print('    ',s,len(x),x[:6])
if __name__=='__main__':
    from s2 import form,SOM
    finepool([('_'.join(c),(form(*c),SOM)) for c in itertools.product(['uSet','uVec','uOwn'],['zClr','zVec'],['p='],['f=','fSet'])])
