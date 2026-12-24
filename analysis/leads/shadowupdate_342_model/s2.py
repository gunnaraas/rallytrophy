from s1 import *
import multiprocessing as mp, itertools
def job(it):
    import io,contextlib
    f=io.StringIO()
    with contextlib.redirect_stdout(f): full([it,it][:1])
    return f.getvalue()
def pool(items,sort=True):
    # one item per process: the model keeps globals
    with mp.Pool(4,maxtasksperchild=1) as p: o=p.map(job,items,1)
    def k(s):
        m=re.search(r'\| (\S{12}) ',s); return sum(c in 'xf?' for c in m[1]) if m else 99
    for s in sorted(o,key=k): print(s,end='')
MEM='''    void SetPosition(const Vec3& p) { position = p; }
    void SetForward(const Vec3& d) { forward = d; }
    void SetUp(const Vec3& d) { up = d; }
'''
SOM=one=None
import H
SOM=H.one(H.SOE,'    const ScenePoint& translation()',MEM+'    const ScenePoint& translation()')
U={'uSet':'axes.up.Set(0.0f, 1.0f, 0.0f);','uVec':'axes.up = Vec3(0.0f, 1.0f, 0.0f);','uOwn':'axes.up.x = axes.up.z = 0.0f;\n    axes.up.y = 1.0f;'}
Z={'zClr':'prod.position.Clear();','zVec':'prod.position = Vec3(0.0f, 0.0f, 0.0f);','zPos':'prod.SetPosition(Vec3(0.0f, 0.0f, 0.0f));'}
P={'p=':'axes.position = cam->position;','pSet':'axes.SetPosition(cam->position);'}
F={'f=':'axes.forward = w - cam->position;','fSet':'axes.SetForward(w - cam->position);'}
def form(u,z,p,f):
    s=base
    for a,b in ((U['uSet'],U[u]),(Z['zClr'],Z[z]),(P['p='],P[p]),(F['f='],F[f])): s=H.one(s,a,b)
    return s
if __name__=='__main__':
    pool([('_'.join(c),(form(*c),SOM)) for c in itertools.product(U,Z,P,F)])
