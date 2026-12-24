from auto import *
def off(s): 
    m=re.search(r'([+-])0x([0-9a-f]+)$',s); return (int(m[2],16)*(1 if m[1]=='+' else -1)) if m else 0
def role(tr3,kind):
    """list of (axis, 'p' first?)"""
    # tr3: products of one sum; pos offset of the axis given by kind lists
    r=[]
    for a,b in tr3:
        a,b=off(a),off(b); hi=max(a,b); r.append((hi,a==hi))
    ax={h:i for i,h in enumerate(sorted(x[0] for x in r))}
    return [(ax[h],f) for h,f in r]   # position row has the highest offsets
def cond(v):
    C=[]
    for i in range(12):
        o,w=role(v.t[i],0),role(v.w[i],0); d=dict(w)
        if i<6:
            x=[f for a,f in o if a==0][0]; 
            if v.X[i] is None: C.append(None); continue
            a,b=v.X[i]; 
            C.append(('m',a,b) if x==d[0] else ('m',b,a))
        else:
            e={}
            for (ax,pf),p in zip(o,v.X[i]): e[ax]=(p if pf==d[ax] else p[::-1])
            C.append(('s',[e[ax] for ax,_ in w]))
    return C
def sc(C,N):
    s=''
    for c in C:
        if c is None: s+='?'
        elif c[0]=='m': s+='.x'[not N[c[1]]%8>N[c[2]]%8]
        else:
            p=[(N[a],N[b]) for a,b in c[1]]; k=[(max(q)+2*min(q))%2048 for q in p]
            s+='.' if k[0]>k[1]>k[2] and all(a>b for a,b in p) else 'x' if all(a>b for a,b in p) else 'f'
    return s
def fields(v):
    C=cond(v); o=[]
    for nm,ix in (('prod',(6,7,8)),('axes',(9,10,11))):
        P={};X=[]
        for i in ix:
            t=role(v.t[i],0); r={}
            for (ax,pf),p in zip(t,v.X[i]):
                a,b=p if pf else p[::-1]; P['xyz'[ax]]=v.N[a]; r['xyz'[ax]]=v.N[b]
            X.append(tuple(r[c] for c in 'xyz'))
        o.append(f"{nm} pos {tuple(P[c] for c in 'xyz')} r {X[0]} u {X[1]} f {X[2]}")
    return ' '.join(o)
def scan(v,mx=40,pts=None):
    C=cond(v); q0=[q for q,o in enumerate(v.ops) if o[0]=='a']; res={}
    ownend=min(q for q,o in enumerate(v.ops) if o[0]=='f')
    P={'own':q0[12],'mid':q0[[i for i,q in enumerate(q0) if q>ownend][0]]}
    for n,q in P.items():
        for c in range(0,mx): 
            N=go(v.ops,{q:(c,4*c if n=='own' else 0)}); s=sc(C,N); res.setdefault((s.count('x')+s.count('f')+s.count('?'),s),[]).append(f"{n[0]}{c}{'' if N['g']==v.N['g'] else '^'}")
    return res
def rep(items):
    with cf2.ThreadPoolExecutor(4) as ex: vs=list(ex.map(lambda k:(k[0],sa(*k)),items))
    for n,v in vs:
        if isinstance(v,str): print(n,'ERR',v); continue
        try: r=sorted(scan(v).items())[:3]; print(n,v.raw,v.prof,'bad',v.bad,sc(cond(v),v.N),'glob',v.N['g'],'|',' || '.join(f'{k[1]} {" ".join(x[:5])}' for k,x in r)); print('      ',fields(v))
        except Exception as e: print(n,v.raw,v.prof,'scan',repr(e))
    return dict(vs)
def sa(n,a):
    try: return an(n,*a)
    except Exception as e: return repr(e)
if __name__=='__main__':
    from v1 import *
    h=lambda st,z='cm':hdr(CLR[z]+mem('SetForward',8,st)+mem('SetUp',4,st)+mem('SetPosition',12,st))
    U=(UP[0],UP[1]%'Vec3(0.0f, 1.0f, 0.0f)')
    I=[('E',(base,)),('z_cm',(sub(base,Z),h('m'),V3)),('m1_fup',(sub(base,Z,FW,U,PO),h('m'),V3)),('m0_fup',(sub(base,FW,U,PO),h('m'),V3)),('m1_fp',(sub(base,Z,FW,PO),h('m'),V3)),('m1_p',(sub(base,Z,PO),h('m'),V3)),('Row1_fup',(sub(base,Z,FW,U,PO),h('Row'),V3)),('m0_f',(sub(base,FW),h('m'),V3))]
    rep(I); print(len(open(R+'-scratch/count').read()))
