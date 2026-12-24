import os,re,sys,subprocess,difflib,collections,shutil
import concurrent.futures as cf
W='/tmp/claude-1000/s/979455810726/scratchpad/ws/bi4'; X=W+'-scratch'
sys.path[:0]=[W+'/tools',W+'/tools/c2trace']
from vscan import compare,original_size,pe,RL
A=0x4b9d30; FL='/nologo /c /O2 /Oa /G6 /W3 /GX'.split()
SO=open(W+'/include/scene_object.h').read(); V3=open(W+'/include/vec3.h').read(); UH=open(W+'/include/unk_4b9d30.h').read()
SRC=open(W+'/src/unk_4b9d30.cpp').read()
SYM='?Update@ShadowUpdater@@QAEXPAVSceneNode@@0PBMM@Z'
def one(s,a,b):
    assert s.count(a)==1,(s.count(a),a); return s.replace(a,b)
ROWM='''    float x, y, z;
};

struct SceneTransform {'''
E_MEM='''    void Set(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    void Clear() { x = y = z = 0.0f; }
    __forceinline void Normalize()
    {
        float len = (float)sqrt(x * x + y * y + z * z);
        float k = 1.0f / len;
        *this *= k;
    }
    MatrixRow& operator*=(float k) { x *= k; y *= k; z *= k; return *this; }
'''
SOE=one(SO,ROWM,E_MEM+ROWM)
HEAD='''#include <math.h>
#include "unk_4b9d30.h"
#include "x87_cross.h"
#include "x87_xform.h"
#include "vec3.h"
#include "vec2.h"
'''
INV='''static __forceinline float Dot(const MatrixRow& a, const MatrixRow& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
static __forceinline void SetTranslation(SceneTransform& out, const SceneTransform& m)
{
    out.m[12] = -Dot(m.position, m.right);
    out.m[13] = -Dot(m.position, m.up);
    out.m[14] = -Dot(m.position, m.forward);
}
static __forceinline void SetInverse(SceneTransform& out, const SceneTransform& m)
{
    out.SetInverseOf(m);
    SetTranslation(out, m);
}
'''
B1='''void ShadowUpdater::Update(SceneNode* body, SceneNode* cam, const float* centre, float radius)
{
    SceneTransform invBody, invCam, prod, invProd;
    SetInverse(invBody, body->world);
    SetInverse(invCam, cam->world);
    prod.Multiply(&body->world, &invCam);
    SetInverse(invProd, prod);
    prod.position.Clear();

    ScenePoint w;
    float x = cam->world.m[8];
    float z = cam->world.m[10];
    if (x * x + z * z < 0.001f) {
        x = cam->world.m[4];
        z = cam->world.m[6];
    }
    float len = (float)sqrt(x * x + z * z);
    x /= len;
    z /= len;
    float uOffset = (float)((atan2(z, x) + 3.1415927f) * (1.0 / 3.1415927f));

    X87XformT(&w.x, centre, body->local.m, &body->position.x);
    SceneTransform axes, invAxes, clip, q;
'''
B2='''    axes.forward = w - cam->position;
    axes.forward.Normalize();
    axes.up.Set(0.0f, 1.0f, 0.0f);
    X87Cross(&axes.m[0], &axes.m[4], &axes.m[8]);
    axes.right.Normalize();
    X87Cross(&axes.m[4], &axes.m[8], &axes.m[0]);
    axes.position = cam->position;
    axes.up.Normalize();
    SetInverse(invAxes, axes);
    clip.Multiply(&body->world, &invAxes);
'''
B3='''
    float k = 0.3f / radius;
    q = clip;
    unsigned i = 0;
    std::vector<ShadowMesh*>::iterator it = meshes.begin();
    clip.m[0] *= k;
    clip.m[0] *= 0.5f;
    clip.m[1] *= k;
    clip.m[4] *= k;
    clip.m[4] *= 0.5f;
    clip.m[5] *= k;
    clip.m[8] *= k;
    clip.m[8] *= 0.5f;
    clip.m[9] *= k;
    clip.m[12] *= k;
    clip.m[12] *= 0.5f;
    clip.m[13] *= k;
    q.m[0] *= 0.15f;
    q.m[1] *= 0.3f;
    q.m[4] *= 0.15f;
    q.m[5] *= 0.3f;
    q.m[8] *= 0.15f;
    q.m[9] *= 0.3f;
    uOffset += clip.m[12];
    float f8 = 0.5f - clip.m[13];
    for (; i < (unsigned)meshes.size(); i++, it++) {
        ShadowMesh* m = *it;
        ShadowVertex* v = m->verts;
        for (int n = m->count; n > 0; n--) {
            Vec2 a((clip.m[8] * v->pos[2] + clip.m[4] * v->pos[1]) + clip.m[0] * v->pos[0], (clip.m[9] * v->pos[2] + clip.m[5] * v->pos[1]) + clip.m[1] * v->pos[0]);
            Vec2 b(q.m[0] * v->normal[0] + q.m[8] * v->normal[2] + q.m[4] * v->normal[1],
                   q.m[1] * v->normal[0] + q.m[9] * v->normal[2] + q.m[5] * v->normal[1]);
            v->u = a.x + b.x + uOffset; v->v = f8 - a.y - b.y;
            v++;
        }
    }
}
'''
Esrc=HEAD+INV+B1+B2+B3
HOOK='107281cd,10733b7b'
def comp(n,src,so=SOE,v3=V3,hook=None,keep=False,uh=UH):
    d=f'{X}/v/{n}'; shutil.rmtree(d,ignore_errors=True); os.makedirs(d+'/inc')
    for f in ('x87_cross.h','x87_xform.h','vec2.h'): shutil.copy(W+'/include/'+f,d+'/inc')
    open(d+'/inc/scene_object.h','w').write(so); open(d+'/inc/vec3.h','w').write(v3); open(d+'/inc/unk_4b9d30.h','w').write(uh)
    open(d+'/inc/u.cpp','w').write(src); open(X+'/count','a').write('.')
    if hook: p=subprocess.run([W+'/tools/c2trace/trace.sh',d+'/inc/u.cpp',d,hook],capture_output=True,text=True,timeout=90); o=d+'/trace.obj'
    else: p=subprocess.run([W+'/tools/vc6.sh','cl',*FL,'/Fou.obj','inc\\u.cpp','/I',f'Z:{W}/include'],cwd=d,capture_output=True,text=True,timeout=90); o=d+'/u.obj'
    if not os.path.exists(o): return n,None,(p.stdout+p.stderr)[-400:]
    r=compare(o,SYM,pe,RL,A,original_size(o,SYM,A,pe),None)
    res=(n,r[0],r[1])
    if not keep: shutil.rmtree(d)
    return res
def diff(a,b): return [x for x in difflib.unified_diff(a,b,lineterm='',n=0) if x[0] in '+-' and x[:3] not in('+++','---')]
def sums(L):
    out=[];cur=[];p=None
    for l in L:
        m=re.match(r'fld\s+DWORD PTR \[(\S+)\]',l)
        if m: p=m[1]; continue
        m=re.match(r'fmul\s+DWORD PTR \[(\S+)\]',l)
        if m: cur.append((p,m[1])); continue
        if l.startswith('fchs'): out.append(cur[-3:]); cur=[]
    return out
def off(s):
    m=re.search(r'([+-])0x([0-9a-f]+)$',s); return (int(m[2],16)*(1 if m[1]=='+' else -1)) if m else 0
def role(t):
    r=[]
    for a,b in t:
        a,b=off(a),off(b); hi=max(a,b); r.append((hi,a==hi))
    ax={h:i for i,h in enumerate(sorted(x[0] for x in r))}
    return ' '.join(('P' if f else 'p')+'xyz'[ax[h]] for h,f in r)
def show(r):
    n,a,b=r
    if a is None: print(n,'FAIL',b); return
    d=diff(a,b); s=[role(x) for x in sums(b)]; w=[role(x) for x in sums(a)]
    print(('*** EXACT ' if not d else '')+n,len(d),'bad sums:',[(i,s[i]) for i in range(min(len(s),len(w))) if s[i]!=w[i]] if len(s)==len(w) else (len(s),len(w)))
    return d
def run(vs,**k):
    with cf.ThreadPoolExecutor(4) as ex: rs=list(ex.map(lambda kv:comp(kv[0],*(kv[1] if isinstance(kv[1],tuple) else (kv[1],)),**k),vs.items()))
    return {r[0]:(r,show(r)) for r in rs}
