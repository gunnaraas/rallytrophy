import sys; sys.path.insert(0,'SCRATCH')
from v import *
DT='SCRATCH/dt'
def one(name,src,hdrs,size,hooks=INL):
    d=f'{DT}/out/{name}_{size}'; os.makedirs(d,exist_ok=True); open(d+'/u.cpp','w').write(src)
    open(d+'/size.txt','w').write(f'InitEnvironment@Stage {size}\n' if size else '')
    if os.path.exists(d+'/trace.obj'): os.remove(d+'/trace.obj')
    t=DT
    if hdrs:  # own root with own include
        t=d+'/root'; shutil.rmtree(t,ignore_errors=True); os.makedirs(t+'/tools'); shutil.copytree(W+'include',t+'/include')
        for h,x in hdrs.items(): open(t+'/include/'+h,'w').write(x)
        os.symlink(DT+'/toolchain',t+'/toolchain'); os.symlink(DT+'/build',t+'/build'); shutil.copytree(DT+'/tools',t+'/tools',dirs_exist_ok=True)
        subprocess.run(['touch','-r',DT+'/tools/c2trace/proxy.c',t+'/tools/c2trace/proxy.c'])
    p=subprocess.run([t+'/tools/c2trace/trace.sh',d+'/u.cpp',d,hooks],capture_output=True,text=True,timeout=90)
    if not os.path.exists(d+'/trace.obj'): return name,size,None,p.stdout[-500:]+p.stderr[-300:]
    sym=next(n for a,n,_ in marked_functions(W+F) if a==A); o=d+'/trace.obj'
    r=vscan.compare(o,sym,vscan.pe,vscan.RL,A,vscan.original_size(o,sym,A,vscan.pe),None)
    df=[x for x in difflib.unified_diff(r[0],r[1],lineterm='',n=0) if x[0] in '+-' and x[:3] not in('+++','---')]
    return name,size,(len(df),r[2:],df),d
def classes(d,lo,hi):
    top,bodies,log=inlsim.parse(d+'/c2t.out','InitEnvironment@Stage'); out=[];prev=None
    for s in range(lo,hi):
        k=tuple(inlsim.replay(top,bodies,s))
        if k!=prev: out.append(s); prev=k
    return top[1],len(log),out
def sweep(name,src,hdrs={},lo=1850,hi=2150,show=3):
    n,_,r,d=one(name,src,hdrs,0)
    if r is None: print(name,'FAIL',d); return
    real,sites,cl=classes(d,lo,hi); 
    with cf.ThreadPoolExecutor(4) as ex: rs=list(ex.map(lambda s:one(name,src,hdrs,s),cl))
    print(f'{name}: real size {real}: {r[0]} lines {r[1]}; {len(cl)} classes'); 
    for x in sorted((q for q in rs if q[2]),key=lambda q:q[2][0])[:show]: print('   size',x[1],x[2][0],x[2][1])
    return r,rs
def left(log): return tuple(c for d,c,v in log if v!='inline')
import pickle
def target():
    top,b,log=inlsim.parse(DT+'/out/base_0/c2t.out','InitEnvironment@Stage'); return left(inlsim.replay(top,b,1946))
CNT=[0]
def probe(name,src,hdrs={},show=0,lo=1500,hi=2800,web=False):
    n,_,r,d=one(name,src,hdrs,0); CNT[0]+=1
    if r is None: return f'{name}: FAIL {d}',None
    top,b,log=inlsim.parse(d+'/c2t.out','InitEnvironment@Stage'); T=target()
    ok=[s for s in range(lo,hi) if left(inlsim.replay(top,b,s))==T]
    msg=f'{name}: size {top[1]} sites {len(b[top[0]])} real {r[0]} {r[1]}'
    if not ok: return msg+' | no size gives the calls',None
    s=ok[len(ok)//2]; n,_,q,d=one(name,src,hdrs,s,INL+(','+WEB if web else '')); CNT[0]+=1
    return msg+f' | sizes {ok[0]}..{ok[-1]}: {q[0]} {q[1]}'+('  *** EXACT' if q[0]==0 else '')+(' '+' | '.join(q[2][:show]) if show else ''),q
def probes(vs,show=0,web=False):
    with cf.ThreadPoolExecutor(4) as ex: rs=list(ex.map(lambda kv:probe(kv[0],*(kv[1] if isinstance(kv[1],tuple) else (kv[1],)),show=show,web=web),vs.items()))
    for m,q in rs: print(m)
    return {k:q for k,(m,q) in zip(vs,rs)}
def webs(d):
    L=open(d+'/c2t.out',errors='replace').read().split('\n'); idx=[i for i,l in enumerate(L) if l.startswith('@@ 10733b7b')]
    best=None
    for k in range(len(idx)):
        seg=L[(idx[k-1] if k else 0):idx[k]]
        if any(re.match(r'@C .* web \d+ prio 18 second 0 weight 1',l) for l in seg) and any('from v11 ' in l for l in seg): best=seg
    if not best: return 'no trio'
    key={}; out=[]; ev=[]
    for l in best:
        m=re.match(r'@L (new|free) (\{\S+\}) web (\d+)(?: from ([vs]\d+))? from (.*)',l)
        if m:
            k=m[4] or m[2]; k={'v4294967295':'-1'}.get(k,k); t='I' if '10720d43' in m[5] else 'X' if '10721465' in m[5] or '10721530' in m[5] else 'S'
            if m[1]=='new': key[m[3]]=k; ev.append((k,int(m[3]),t))
            continue
        m=re.match(r'@V split (.*)',l)
        if m: out.append((m[1].split(),[key[x] for x in m[1].split()])); ev.append(('|',0,''))
    s=[]
    for a in ' '.join(f'{k}:{n}{t}' for k,n,t in ev if t!='S').split(): s.append(a)
    ks=[i for i,(k,n,t) in enumerate(ev) if k=='v11' and t=='X']
    if not ks: return 'v11 no X piece; splits '+' / '.join(','.join(b) for a,b in out[:5])
    i=ks[-1]; j=max(q for q in range(i) if ev[q][0]=='|'); e=next(q for q in range(i,len(ev)) if ev[q][0]=='|')
    bat=[x for x in out if 'v10' in x[1] and len(x[1])<20]
    return 'batch '+(' '.join(f'{k}:{a}' for a,k in zip(*bat[0])) if bat else '-')+' | third '+' '.join(f'{k}:{n}{t}' for k,n,t in ev[j+1:e])
def wprobes(vs,show=0):
    r=probes(vs,show=show,web=True)
    for k in r:
        if r[k]:
            ds=[x for x in os.listdir(DT+'/out') if x.startswith(k+'_') and x!=k+'_0']; ds=max(ds,key=lambda x:os.path.getmtime(f'{DT}/out/{x}/c2t.out'))
            print('  ',k,webs(f'{DT}/out/{ds}'))
    return r
