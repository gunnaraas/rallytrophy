from T import *
from t import tr,prof
import t as TT, sim, sys
import concurrent.futures as cf2
from vscan import compare,original_size,pe,RL
HOOK='1070592f,107281cd,107017eb,10706247'
def terms(L):
    """12 lists of 3 (offset a, offset b) per fchs"""
    out=[];cur=[];p=None
    for l in L:
        m=re.match(r'fld\s+DWORD PTR \[(\S+)\]',l)
        if m: p=m[1]; continue
        m=re.match(r'fmul\s+DWORD PTR \[(\S+)\]',l)
        if m: cur.append((p,m[1])); continue
        if l.startswith('fchs'): out.append(cur[-3:]); cur=[]
    return out
class V: pass
def an(n,src,so=SO,v3=V3):
    f=tr('a_'+n,src,so,v3,HOOK); v=V(); v.n=n; d=os.path.dirname(f)
    o=d+'/trace.obj'; r=compare(o,sym,pe,RL,A,original_size(o,sym,A,pe),None); v.or_,v.our=r[0],r[1]
    v.raw=len([x for x in difflib.unified_diff(r[0],r[1],lineterm='',n=0) if x[0] in '+-' and x[:3] not in('+++','---')]); v.prof=prof(r[0],r[1])
    ev=sim.load(f); live={}
    # link frees
    LATE[0]=None; CS[0]=next((i for i,e in enumerate(ev) if e[0]=='a' and e[1]!=3 and len(e)>4 and e[4]),None)
    v.ev=ev; v.ops=mk(ev); N=go(v.ops)
    b0=[i for i,e in enumerate(ev) if e[0]=='a' and e[1] not in (3,7,8) and e[2]!='new' and int(e[2])!=N[i]]
    if b0: LATE[0]=b0[0]-(ev[b0[0]-1][2]=='new'); LATE[1]=int(ev[b0[0]][2])-N[b0[0]]; N=go(v.ops)
    v.late=tuple(LATE); bad=[i for i,e in enumerate(ev) if e[0]=='a' and e[1] not in (3,7,8) and e[2]!='new' and int(e[2])!=N[i]]; v.bad=len(bad)
    # products
    open(f+'2','w').write(''.join(l for l in open(f,errors='replace') if l[:2]!='@Y'))
    p=subprocess.run(['python3',R+'/tools/c2trace/show.py',f+'2','0','99999','107281cd'],capture_output=True,text=True).stdout.split('\n')
    g=[];cur=[]
    for l in p:
        if ' op16f ' in l:
            q=re.findall(r'(\[14c B=)?r?[a-z]?[0-9a-f]+\{(\d+)/(\d)[^}]*\}',l.split('<-')[1])[:2]; cur.append([(int(b),int(c),bool(a)) for a,b,c in q])
        if ' op161 ' in l: g.append(cur[-3:]); cur=[]
    v.g=g; v.t=terms(v.our); v.w=terms(v.or_)
    # source order in g for body/cam is x product last (y,z temps): map by code only for prod/axes; for body/cam take the /4 pair
    last={}
    for i,k in N.items():
        if i not in('g','l','c') and k is not None: last[k]=i
    v.X=[]; v.last=last
    for i in range(12):
        if i in (6,7,8,9,10,11):
            byn=[]
            for a in g[i]: byn.append(tuple(last.get(x[0]) for x in a))
            # products in g are in evaluation order of the tree, code order may differ: match with pos partner below
            v.X.append(byn)
        else:
            a=[x for x in g[i] if x[0][1]==4 and x[1][1]==4]; v.X.append(tuple(last.get(y[0]) for y in a[0]) if a else None)
    v.N=N; return v
def mk(ev):
    ops=[]; 
    # link
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; num={}; own={}
    for i,e in enumerate(ev):
        if e[1] in (7,8): continue
        if e[0]=='f':
            j=own.get(e[2]); ops.append(('f',j,i)); 
            free.append(e[2])
        elif e[1]==3:
            if e[3]: continue
            if nt==et: nt=G;et=G=G+32
            nt+=1
            if ops and ops[-1][0]=='t': ops[-1]=('t',ops[-1][1]+1,ops[-1][2])
            else: ops.append(('t',1,i))
        else:
            if free: x=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                x=n1;n1+=1
            own[x]=i; ops.append(('a',i,i))
    return ops
LATE=[None,0]; CS=[None,1408]
def go(ops,ins={}):
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; N={}
    for q,(k,x,i_) in enumerate(ops):
        if CS[0] is not None and i_>=CS[0] and not N.get('c'): G=max(G,CS[1]); N['c']=1
        if LATE[0] is not None and i_>=LATE[0] and not N.get('l'): G+=LATE[1]; N['l']=1
        if q in ins:
            a,b=ins[q]
            for _ in range(a):
                if free: free.pop(); continue
                if n1==e1: n1=G;e1=G=G+32
                n1+=1
            if k=='t': x+=b
            else:
                for _ in range(b):
                    if nt==et: nt=G;et=G=G+32
                    nt+=1
        if k=='t':
            while x:
                if nt==et: nt=G;et=G=G+32
                d=min(x,et-nt); nt+=d; x-=d
        elif k=='a':
            if free: N[x]=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                N[x]=n1; n1+=1
        elif x in N: free.append(N[x])
    N['g']=G; return N
if __name__=='__main__':
    v=an('E',base); print(v.raw,v.prof,v.bad); 
    for i in range(12): print(i,v.g[i] if i<len(v.g) else None,v.t[i],v.w[i],v.X[i])
    print(len(v.g),len(v.t),len(v.w))
