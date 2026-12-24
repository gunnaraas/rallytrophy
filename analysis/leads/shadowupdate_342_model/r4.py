from H import *
from r3b import tr
def fl(t): return SOE.replace(ROWM,t+'\n};\n\nstruct SceneTransform {') 
us=fl('    union { struct { float x, y, z; }; float v[3]; };')
uv=fl('    union { float v[3]; struct { float x, y, z; }; };')
free='''static __forceinline void Normalize(MatrixRow& r)
{
    float len = (float)sqrt(r.x * r.x + r.y * r.y + r.z * r.z);
    float k = 1.0f / len;
    r *= k;
}
static __forceinline void Set(MatrixRow& r, float x, float y, float z) { r.x = x; r.y = y; r.z = z; }
static __forceinline void Clear(MatrixRow& r) { r.x = r.y = r.z = 0.0f; }
static __forceinline void Set(MatrixRow& r, const Vec3& v) { r.x = v.x; r.y = v.y; r.z = v.z; }
'''
def f1(s): 
    s=s.replace(INV,INV+free); return re.sub(r'axes\.(\w+)\.Normalize\(\)',r'Normalize(axes.\1)',s)
def f2(s): return s.replace('axes.up.Set(','Set(axes.up, ').replace('prod.position.Clear()','Clear(prod.position)')
def f3(s): return s.replace('axes.forward = w - cam->position','Set(axes.forward, w - cam->position)').replace('axes.position = cam->position','Set(axes.position, cam->position)')
V={'us':(Esrc,us),'uv':(Esrc,uv),'N':f1(Esrc),'NS':f2(f1(Esrc)),'NSA':f3(f2(f1(Esrc))),'NA':f3(f1(Esrc)),'S':f2(Esrc.replace(INV,INV+free)),'A':f3(Esrc.replace(INV,INV+free))}
if __name__=='__main__': tr(V)
