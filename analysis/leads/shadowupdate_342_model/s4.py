from s3 import *
import s3,pickle,hashlib,multiprocessing as mp,io,contextlib,itertools
def get(n,a):
    h=hashlib.md5(repr((a[0],a[1] if len(a)>1 else SO)).encode()).hexdigest()[:12]; f=f'{X}/pk/{h}'
    if os.path.exists(f): return pickle.load(open(f,'rb'))
    try: v=an(n,*a)
    except Exception as e: v=repr(e)[:300]
    shutil.rmtree(f'{X}/v/a_{n}',ignore_errors=True); d=v if isinstance(v,str) else dict(v.__dict__); 
    if not isinstance(v,str): d['cs']=list(CS)
    pickle.dump(d,open(f,'wb')); return d
def load(n,a):
    d=get(n,a)
    if isinstance(d,str): return d
    v=V(); v.__dict__.update(d); return v
def pre(v): auto.CS[0]=next((i for i,e in enumerate(v.ev) if e[0]=='a' and e[1]!=3 and len(e)>4 and e[4]),None); auto.LATE[:]=list(v.late)
def job(it):
    n,a,lo=it; v=load(n,a); f=io.StringIO()
    with contextlib.redirect_stdout(f):
        if isinstance(v,str): print(n,'ERR',v)
        else:
            try:
                pre(v); print(n,'raw',v.raw,'bad',v.bad,sc(cond(v),v.N)); print('      ',fields(v)); s3.LO=lo; ownscan(v)
            except Exception as e: print(n,v.raw,repr(e))
    return f.getvalue()
def pool(items,lo=-500):
    with mp.Pool(4,maxtasksperchild=1) as p: o=p.map(job,[(n,a,lo) for n,a in items],1)
    def k(s):
        m=re.search(r"\((\d+), '",s); return int(m[1]) if m else 99
    for s in sorted(o,key=k): print('\n'.join(s.split('\n')[:7]))
if __name__=='__main__':
    from s2 import form,U,Z,P,F,SOM
    pool([('_'.join(c),(form(*c),SOM)) for c in itertools.product(['uSet','uVec','uOwn'],['zClr','zVec'],['p=','pSet'],['f=','fSet'])])
