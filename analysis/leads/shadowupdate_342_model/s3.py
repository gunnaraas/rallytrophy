from s1 import *
import auto
LO=-1200
def ownscan(v,name=''):
    """drop m own symbols and n own temps right before the inlined code; report sums right"""
    auto.CS[0]=next((i for i,e in enumerate(v.ev) if e[0]=='a' and e[1]!=3 and len(e)>4 and e[4]),None); auto.LATE[:]=list(v.late)
    C=cond(v); ops=v.ops
    e0=min(q for q,o in enumerate(ops) if o[0]=='a' and v.ev[o[2]][1]==5 and q>40)     # first inline parameter after the own body
    syms=[q for q in range(e0) if ops[q][0]=='a']; T=sum(o[1] for o in ops[:e0] if o[0]=='t')
    used=set(x for c in C if c for x in ([c[1],c[2]] if c[0]=='m' else [y for p in c[1] for y in p]))
    res={}
    for m in range(-40,len(syms)-12):
        for n in range(LO,T,8):
            S=len(syms)-m; t=T-n
            # own part: S symbols and t temps interleaved evenly, then the rest as it is
            new=[]; keep=syms[len(syms)-S:] if S<=len(syms) else syms
            ks=[ops[q] for q in keep]+[('a',-1-i,ops[0][2]) for i in range(max(0,S-len(syms)))]
            a=0
            for i,o in enumerate(ks):
                new.append(o); b=t*(i+1)//len(ks)
                if b>a: new.append(('t',b-a,o[2])); a=b
            N=go(new+ops[e0:])
            try: s=sc(C,N)
            except KeyError: continue
            res.setdefault((sum(c in 'xf?' for c in s),s),[]).append((m,n))
    print(name,'own symbols',len(syms),'temps',T,'first after',e0)
    for k,x in sorted(res.items())[:8]: print('   ',k,len(x),x[:4],x[-3:])
if __name__=='__main__':
    v=an('E',base); ownscan(v,'E'); shutil.rmtree(f'{X}/v/a_E',ignore_errors=True)
