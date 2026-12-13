#include "unk_4b2530.h"
#include <math.h>
#include <string.h>
#include "unk_468c40.h"
#include "unk_41c390.h"
#include "unk_40c280.h"

void __cdecl StageConstruct(int* p, const int& v); // 0x403140

struct ObjVec : StageIntVec { unsigned int SizeCall(); }; // 0x414460 out of line

static __forceinline void ObjInsert(ObjVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        unsigned int n = v->Size() + (M < v->Size() ? v->Size() : M);
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = s;
        for (int* f = v->first; f != P; ++f, ++q)
            StageConstruct(q, *f);
        v->Ufill(q, M, &X);
        v->Ucopy(P, v->last, q + M);
        v->Destroy(v->first, v->last);
        StageFree(v->first);
        v->end = s + n;
        v->last = s + v->SizeCall() + M;
        v->first = s;
    } else if ((unsigned int)(v->last - P) < M) {
        v->Ucopy(P, v->last, P + M);
        v->Ufill(v->last, M - (v->last - P), &X);
        for (int* p = P; p != v->last; ++p)
            *p = X;
        v->last += M;
    } else {
        v->Ucopy(v->last - M, v->last, v->last);
        int* d = v->last;
        for (int* f = v->last - M; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + M; ++p)
            *p = X;
        v->last += M;
    }
}

// FUNCTION: RALLYTROPHY 0x4b2530
void ModelLoader::Attach(void* obj, int parent)
{
    if (parent) ((ModelPart*)obj)->SetParent((*(std::vector<void*>*)((char*)this+0x48))[parent-1]);
    else {
        MeshVec* roots=(MeshVec*)((char*)this+0x28);
        roots->Ins(roots->end(),1,(EntryMesh* const&)obj);
    }
    ObjVec* objects=(ObjVec*)((char*)this+0x48);
    ObjInsert(objects,objects->last,1,(int&)obj);
}

// FUNCTION: RALLYTROPHY 0x4b26f0
// SYMBOL: ?insert@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IABV12@II@Z
typedef void Generated_4b26f0();
typedef std::string& (std::string::*StringInsertSub)(unsigned int, const std::string&, unsigned int, unsigned int);
StringInsertSub g_stringInsertSub_4b26f0 = &std::string::insert; // the address-of forces the out-of-line instance
// The original copies each edge through int registers, then subtracts in place (forwarding is not applied).
static __forceinline void CopyBits(float* dst, const float* src)
{
    const int* from = (const int*)src;
    int* to = (int*)dst;
    to[0] = from[0];
    to[1] = from[1];
    to[2] = from[2];
}
static __forceinline void SubFrom(float* dst, const float* s)
{
    dst[0] -= s[0];
    dst[1] -= s[1];
    dst[2] -= s[2];
}
// FUNCTION: RALLYTROPHY 0x4b5920
// Int-pun copies in forceinline helpers (CopyBits then SubFrom per edge); a plain loop gets forwarded by VC6 and
// is the wrong size.
// History: analysis/history/unk_4b2530.md
void CShape::Init(float* a, float* b, float* c, float* normal, float planeDist)
{
    v[0] = a;
    v[1] = b;
    v[2] = c;
    CopyBits(e, b);
    SubFrom(e, a);
    CopyBits(f, c);
    SubFrom(f, a);
    CopyBits(n, normal);
    d = -planeDist;
}
extern int DAT_0057b9c0,DAT_0057b9c4;
// Executable constants: 0x4e29b8 = float 1e-6, 0x4e29c0 = double zero,
// 0x4e1b30 = double 9.999999747378752e-6; 0x4e1344 holds the empty string.
extern int DAT_004e29b8;
extern const float *DAT_0057b9c8,*DAT_0057b9cc,*DAT_0057b9d0;
static __forceinline int FloatBits(float f) { return *(int*)&f; }
static __forceinline float Dot(const float* a,const float* b) {return (a[2]*b[2]+a[1]*b[1])+a[0]*b[0];}

// o = a x b; inline assembler in the original (the operands are reloaded from stack locals, which forces an ebp frame).
inline void Cross(float* o,const float* a,const float* b)
{
    __asm {
        mov ecx, a
        mov edx, b
        mov eax, o
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx]
        fxch st(2)
        fsubp st(5), st
        fsubp st(3), st
        fsubp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}
// x-term of the v2 plane dot; the (v,n) parameter order is what makes VC6 emit the y/z products and the x-term in the original's order.
// NONMATCHING: RALLYTROPHY 0x4b59b0
// 2026-11-17 (~20 compiles, 57 insns unchanged): orig places the Coplanar call + shared epilogue right after arm 1 (v2!=0 jumps back to it) and keeps i0/i1/j1 in fresh locals (-0x3c/-0x38/-0x30, frame 0x3c) where ours reuses the dead param slots (frame 0x34). Swap/Ord-helper/sum/coplanar-placement forms: no gain.
// Interval temporaries, x87 scheduling and exception-frame allocation differ.
// Tried 2026-10-30 night: 319->146 insns via preloaded axis values, shared product temps pu1/pu2 (u1*u0,u2*u0) reused by INTERVAL, x reused as running max with (float)bits(y)>x, final arm as D2==0?Coplanar:arm; still differs: arms 2 and 5 laid out-of-line (VC6 merges the duplicated V1/V2 arms), Vec3 direction at -0x40 not -0x48 (frame 0x34 vs 0x3c), tail x87 store slots.
// Tried 2026-11-01 re-pass: 146->105 insns by restructuring INTERVAL tail as else-if D1==0 with nested D2==0 Coplanar test then the V1 arm last (breaks VC6 arm merging), V2 arm in that branch storing X1 before X0; ~25 more variants (Moller-style D1!=0/D2!=0/else Coplanar = 188, v0 normal[0]-first sum and volatile/temp chains, no effect on fld order) failed; still differs: Coplanar block placed inline not after arm6, Vec3 direction at -0x40 not -0x48 (frame 0x34 vs 0x3c), tail x87 store slots; sums already match the asm order.
// 2026-11-13 pass: Moller NEWCOMPUTE_INTERVALS order (V2,V1,V0 arms then D1!=0 V1, D2!=0 V2, else Coplanar; second interval has no Coplanar), and (float)(a-b) around xx0 / yy1 in the late arms: VC6 otherwise merges them with the early arms (-> 1381 bytes), the cast keeps them separate. 119 -> 59 insns (u2 as Dot(t->n,c)), 1381 -> 1512 bytes; left: tail x87 temp slots, fabs hunk order, dot sum operand order, Coplanar 'mov ecx,esi' before fstp.
// 2026-11-16 pass: 59 -> 57 insns, 1512 -> 1525 bytes via lo/hi if/else range selection (hi=..;lo=.. order) instead of tmp swaps; operand-order swaps of the v dot x-terms, fabs/axis init order and an extra u2!=0 arm made no gain (VC6 canonicalises the first two; the arm blew up to 211 insns). Left: i/j temps reuse param slots (frame 0x34 vs 0x3c).
// 2026-12-06 (rung 10, Sonnet): 1525 -> 1538 bytes (= original), 377 -> 18 differing bytes. Evidence: the original's final u-chain tests u1 then u2 and jumps to the SHARED Coplanar call (4b5d3f) when both are zero, so the second chain does end in `else return t->Coplanar();` (an `else if (u1!=0) ... else if (u2!=0) ... else Coplanar`, Moller's order), and the tail is Moller's isect1[2]/isect2[2] with xxyy=xx*yy, tmp=a*xxyy, SORT via a float tmp and `if (isect1[1]<isect2[0] || isect2[1]<isect1[0]) return 0`. Dots: u1=Dot(t->n,b), u2=Dot(c,t->n). Left: the u1 and v-dot x-term operand order (VC6 canonicalises; 64 combos of forms tried, all 18), and `xor ecx,ecx` (axis=0) sits after the third fld/fabs in the original.
// 2026-12-06 (rung 10 fresh-eyes, ~50 compiles, still 18): tried Moller DOT macros (both term orders, N local, d1=t->d local: 43 / 1307 bytes), 512 spellings of the u1 dot with Vec3 views (all >=32), Dot(b,t->n) (still 18), axis=0 declared after y/z or as int, Moller max/bb axis selection (18). Only gain: an unused `int zi=FloatBits(z);` after `axis=0` gives 16 (fixes the u1 x-term, keeps v2 x-term and xor ecx), but it is a dead local so not kept.
// 2026-12-08 (rung 1, ~35 compiles, 18 -> 14): a SEPARATE swap temp for the second sort (`float t2;` inside the 2nd swap, `tmp` kept for the first) also fixes the u1 and v1 x-term operand order; left: v2 x-term (normal[0]*v[2][0] loads v first; operand order/Dot/temps/casts no effect) and `xor ecx,ecx` position. Tried and no gain: int locals for the compare bits (worse, 816), t2 at top, tmp/array declaration orders, axis forms (int, split, ternary), Dot(normal,v2).
// 2026-12-08 (rung 2, ~50 compiles, 14 -> 12): the v2 x-term through an inline helper `XTerm(v,n){return n[0]*v[0];}` (v first in the parameter list) keeps the y/z products in order but still loads v before normal[0] there (a helper that returns the whole dot, or one with (n,v) parameters or float temps, swaps the y/z products or blows up to 1000+ bytes). `xor ecx,ecx` stays after the first fabs whatever the declaration/assignment position of axis (before x, after y, after z, comma expression, ternary, split decl, via pointer views): 0 effect. Left: v2 x-term operand order and the xor position.
// Not merged (2026-12-08 review): the one-term XTerm helper is steering in a non-exact function; the committed body stays at 14.
// 2026-12-08 (rung 7, ~25 compiles, stays 14): type re-derivation, no gain: Vec3 views of normal/v[2] (14), local vertex pointers w0..w2 or Vec3* views (1544 bytes, 920), v0/v1/v2 as separate declarations (14) or v2 first (76/1018), direction as float[3] (compile error/1306), Vec3 abs triple or ternary axis (>=768), `const Vec3& N` for normal (27). Vertex storage is already const float* v[3]; Tri3 is an opaque 0x34 struct cast to TriangleProjection.
// 2026-12-09 (rung 5, ~110 compiles, stays 14): permute.py 25 rounds x16 (best 14, no gain), reorder.py (one block, source order best), declorder.py (no groups), own variants of the v2 expression (paren/commute/-plane first/*normal/deref), axis int/0u/split, fabs split decls: all 14 (two worse: 18, 20).
// 2026-12-09 (iteration 115, rung 1b, ~35 compiles, stays 14): accumulated v2 sums (s=z; s+=y; s+=x; -plane, float and double s), double px for the x-term, Vec3-view x-term, local vertex pointer (18), commuted sum, sum split at -plane, v2 declared late/interleaved with the fabs tests (205), DAT stores hoisted before v0 (19), double x/y/z (18), axis forms ((y>x)&&0, split assign, declared between y and z), Dot/FloatBits as plain inline instead of forceinline: all 14 or worse; v2 x-term still loads v first and xor ecx stays after the first fabs.
// 2026-12-13 (iteration 125, rung 3b, ~70 compiles, stays 14): all 8 commute combos of the v0/v1/v2 x-terms (identical), (*(t->v+2))[0], split v2 declaration, local normal/vertex pointers or unused nx/vx/w/n locals (18-27/886), threshold int local (22/1338), else-axis=0 and if(0) axis forms, tmp/tA/tB/tC naming of the 4 temp roles (15 partitions: best 14, others 16-20), extra decl, array order, return !(..): no gain. x-term order flips with remote temp naming (x87 operand order is not local to v2); left: v2 x-term and xor ecx position.
// 2026-12-13 (iteration 128, rung 3b, ~60 compiles, stays 14): steered variant reaches 4 differing bytes (same size): `*(volatile float*)&y=y;` between the y and z fabs declarations (volatile store barrier, fixes the xor ecx position) plus `(*(volatile const float*)&normal[0])*t->v[0][0]` in v0 (fixes the v0 x-term order; the old v2 note was really v0); left: `mov eax,normal` / `mov edx,[esi]` load order before the v0 dot. No gain: dead int temps (8-10), int-copy compare bits (20), temp renames, v1/v2 commutes, volatile on other terms or hoisted into a temp (1000+), extra int temps before direction/at top (8). Saved in scratch/steered_4bytes.cpp.
int Tri3::Overlap(const float* a,const float* b,const float* c,const float* normal,float plane)
{
    TriangleProjection* t=(TriangleProjection*)this;
    float u0=Dot(a,t->n)+t->d,u1=Dot(t->n,b)+t->d,u2=Dot(c,t->n)+t->d;
    if (FloatBits((float)fabs(u0))<DAT_004e29b8) u0=0;
    if (FloatBits((float)fabs(u1))<DAT_004e29b8) u1=0;
    if (FloatBits((float)fabs(u2))<DAT_004e29b8) u2=0;
    float pu1=u1*u0,pu2=u2*u0;
    if(pu1>0 && pu2>0) return false;
    float v0=((t->v[0][2]*normal[2]+t->v[0][1]*normal[1])+normal[0]*t->v[0][0])-plane,v1=((t->v[1][2]*normal[2]+t->v[1][1]*normal[1])+t->v[1][0]*normal[0])-plane,v2=((t->v[2][2]*normal[2]+t->v[2][1]*normal[1])+normal[0]*t->v[2][0])-plane;
    if (FloatBits((float)fabs(v0))<DAT_004e29b8) v0=0;
    if (FloatBits((float)fabs(v1))<DAT_004e29b8) v1=0;
    if (FloatBits((float)fabs(v2))<DAT_004e29b8) v2=0;
    float pv1=v1*v0,pv2=v2*v0;
    if(pv1>0 && pv2>0) return false;
    Vec3 direction;Cross((float*)&direction,t->n,normal);
    float x=(float)fabs(direction.x),y=(float)fabs(direction.y),z=(float)fabs(direction.z);
    unsigned int axis=0;
    // Original converts the absolute-value float bit patterns to signed integers before comparison.
    if((float)*(int*)&y>x) {axis=1;x=y;} if((float)*(int*)&z>x) axis=2;
    float aa,bb,cc,xx0,xx1,dd,ee,ff,yy0,yy1;
    float p0=t->v[0][axis],p1=t->v[1][axis],p2=t->v[2][axis];
    DAT_0057b9d0=a;DAT_0057b9cc=b;DAT_0057b9c8=c;
    if (pv1>0.0f) { aa=p2; bb=(p0-p2)*v2; cc=(p1-p2)*v2; xx0=v2-v0; xx1=v2-v1; }
    else if (pv2>0.0f) { aa=p1; bb=(p0-p1)*v1; cc=(p2-p1)*v1; xx0=v1-v0; xx1=v1-v2; }
    else if (v1*v2>0.0f || v0!=0.0f) { aa=p0; bb=(p1-p0)*v0; cc=(p2-p0)*v0; xx0=v0-v1; xx1=v0-v2; }
    else if (v1!=0.0f) { aa=p1; bb=(p0-p1)*v1; cc=(p2-p1)*v1; xx0=(float)(v1-v0); xx1=v1-v2; }
    else if (v2!=0.0f) { aa=p2; bb=(p0-p2)*v2; cc=(p1-p2)*v2; xx0=(float)(v2-v0); xx1=v2-v1; }
    else return t->Coplanar();
    float q0=a[axis],q1=b[axis],q2=c[axis];
    if (pu1>0.0f) { dd=q2; ee=(q0-q2)*u2; ff=(q1-q2)*u2; yy0=u2-u0; yy1=u2-u1; }
    else if (pu2>0.0f) { dd=q1; ee=(q0-q1)*u1; ff=(q2-q1)*u1; yy0=u1-u0; yy1=u1-u2; }
    else if (u1*u2>0.0f || u0!=0.0f) { dd=q0; ee=(q1-q0)*u0; ff=(q2-q0)*u0; yy0=u0-u1; yy1=u0-u2; }
    else if (u1!=0.0f) { dd=q1; ee=(q0-q1)*u1; ff=(q2-q1)*u1; yy0=u1-u0; yy1=u1-u2; }
    else if (u2!=0.0f) { dd=q2; ee=(q0-q2)*u2; ff=(q1-q2)*u2; yy0=u2-u0; yy1=u2-u1; }
    else return t->Coplanar();
    float isect1[2],isect2[2],tmp;
    float xx=xx0*xx1,yy=yy0*yy1,xxyy=xx*yy;
    tmp=aa*xxyy;
    isect1[0]=tmp+bb*xx1*yy;
    isect1[1]=tmp+cc*xx0*yy;
    tmp=dd*xxyy;
    isect2[0]=tmp+ee*xx*yy1;
    isect2[1]=tmp+ff*xx*yy0;
    if(isect1[0]>isect1[1]) {tmp=isect1[0];isect1[0]=isect1[1];isect1[1]=tmp;}
    float t2;if(isect2[0]>isect2[1]) {t2=isect2[0];isect2[0]=isect2[1];isect2[1]=t2;}
    if(isect1[1]<isect2[0] || isect2[1]<isect1[0]) return 0;
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4b5fc0
int TriangleProjection::Coplanar()
{
    Vec3 absolute;
    absolute.x=(float)fabs(n[0]);absolute.y=(float)fabs(n[1]);absolute.z=(float)fabs(n[2]);
    if(absolute.x>absolute.y) {
        if(absolute.x>absolute.z) {DAT_0057b9c4=1;DAT_0057b9c0=2;}
        else {DAT_0057b9c4=0;DAT_0057b9c0=1;}
    } else {
        DAT_0057b9c4=0;DAT_0057b9c0=1;
        if(!(absolute.z>absolute.y)) DAT_0057b9c0=2;
    }
    if(Edges(v[0],v[1])) return true;
    if(Edges(v[1],v[2])) return true;
    if(Edges(v[2],v[0])) return true;
    if(Point(v[0],DAT_0057b9d0,DAT_0057b9cc,DAT_0057b9c8)) return true;
    return Point(DAT_0057b9d0,v[0],v[1],v[2])!=0;
}
#define EDGE_TEST(U,V) \
    bx=U[ix]-V[ix];by=U[iy]-V[iy];cx=a[ix]-U[ix];cy=a[iy]-U[iy]; \
    f=bx*ay-by*ax;d=cx*by-cy*bx; \
    if ((f>0 && d>=0 && d<=f) || (f<0 && d<=0 && d>=f)) { \
        d=cy*ax-cx*ay; \
        if(f>0) {if(d>=0 && d<=f)return 1;} else if(d<=0 && d>=f)return 1; }
// FUNCTION: RALLYTROPHY 0x4b6140
int TriangleProjection::Edges(const float* a,const float* b)
{
    int ix=DAT_0057b9c4,iy=DAT_0057b9c0;
    float ax=b[ix]-a[ix],ay=b[iy]-a[iy];
    float bx,by,cx,cy,f,d;
    EDGE_TEST(DAT_0057b9d0,DAT_0057b9cc)
    EDGE_TEST(DAT_0057b9cc,DAT_0057b9c8)
    EDGE_TEST(DAT_0057b9c8,DAT_0057b9d0)
    return 0;
}
// FUNCTION: RALLYTROPHY 0x4b64e0
int TriangleProjection::Point(const float* p,const float* a,const float* b,const float* c)
{
    int iy=DAT_0057b9c0,ix=DAT_0057b9c4;
    float x=b[iy]-a[iy],y=-(b[ix]-a[ix]);
    float d=(-x*a[ix]-y*a[iy])+y*p[iy]+x*p[ix];
    x=c[iy]-b[iy];y=-(c[ix]-b[ix]);
    float d2=(-x*b[ix]-y*b[iy])+y*p[iy]+x*p[ix];
    x=a[iy]-c[iy];y=-(a[ix]-c[ix]);
    if(d*d2>0.0 &&
       d*((-x*c[ix]-y*c[iy])+y*p[iy]+x*p[ix])>0.0) return 1;
    return 0;
}
// FUNCTION: RALLYTROPHY 0x4b65d0
int TriangleProjection::Contains(const float* p)
{
    Vec3 cross;Cross((float*)&cross,n,e);
    Vec3 delta=*(const Vec3*)p;delta-=*(const Vec3*)v[1];
    float side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    if((*(volatile int*)&side)&0x80000000)return 0;
    Vec3 edge=*(const Vec3*)v[2];edge-=*(const Vec3*)v[1];
    Cross((float*)&cross,n,(float*)&edge);
    side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    if((*(volatile int*)&side)&0x80000000)return 0;
    delta.x=p[0];delta.y=p[1];delta.z=p[2];
    delta.x-=v[2][0];delta.y-=v[2][1];delta.z-=v[2][2];
    edge.x=v[0][0];edge.y=v[0][1];edge.z=v[0][2];edge-=*(const Vec3*)v[2];
    Cross((float*)&cross,n,(float*)&edge);
    side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    int neg=*(int*)&side&0x80000000;return !neg;
}
static __forceinline float EdgeDot(const float* a,const float* b){return (a[1]*b[1]+a[2]*b[2])+a[0]*b[0];}
// FUNCTION: RALLYTROPHY 0x4b6800
// The b-side dot reads its z term through Vec3 views (N->z*B->z) and the y/x terms through the float arrays.
// The unused pn alias is load-bearing: without it VC6 emits the y product before the z product again.
float Tri3::EdgeDist(const float* a,const float* b,float* out,float* endpoint)
{
    TriangleProjection* t=(TriangleProjection*)this;
    float da=EdgeDot(a,t->n)+t->d;
    const Vec3* N=(const Vec3*)t->n;const float* pn=t->n;const Vec3* B=(const Vec3*)b;
    if(((N->z*B->z+t->n[1]*b[1])+t->n[0]*b[0]+t->d)*da<=0) {
        Vec3 delta=*(const Vec3*)b;delta-=*(const Vec3*)a;
        float dz=delta.z;float denom=(dz*t->n[2]+delta.y*t->n[1])+delta.x*t->n[0];
        if(!(9.999999747378752e-06f<=fabs(denom))) return 1;
        {
            float s=-(da/denom);
            if(s>=0 && s<=1) {
                Vec3 p=*(const Vec3*)a+delta*s;
                if(t->Contains((float*)&p)) {
                    out[0]=p.x;((unsigned int*)out)[1]=((unsigned int*)&p)[1];((unsigned int*)out)[2]=((unsigned int*)&p)[2];
                    int neg=*(int*)&da&0x80000000;
                    if(neg) {endpoint[0]=a[0];endpoint[1]=a[1];endpoint[2]=a[2];return s;}
                    endpoint[0]=b[0];endpoint[1]=b[1];endpoint[2]=b[2];return s;
                }
            }
        }
    }
    return 1;
}
extern int DAT_0050243c;
extern MSG DAT_0057b9d8;
extern BOOL (WINAPI *DAT_004e1198)(LPMSG,HWND,UINT,UINT,UINT);
extern LRESULT (WINAPI *DAT_004e1194)(const MSG*);
extern BOOL (WINAPI *DAT_004e1190)(const MSG*);
extern void (__cdecl *DAT_0059b2f8)();
// FUNCTION: RALLYTROPHY 0x4b69f0
int __cdecl FUN_004b69f0(int wait)
{
    if(!DAT_0050243c)return 0;
    BOOL (WINAPI *peek)(LPMSG,HWND,UINT,UINT,UINT)=DAT_004e1198;
    BOOL (WINAPI *translate)(const MSG*)=DAT_004e1190;
    LRESULT (WINAPI *dispatch)(const MSG*)=DAT_004e1194;
    int waiting=wait!=0;
    int r;
    while((r=peek(&DAT_0057b9d8,0,0,0,1))==1 || waiting) {
        if(r) {
            if(DAT_0057b9d8.message==0x12) {DAT_0050243c=0;DAT_0057b9f4=1;break;}
            translate(&DAT_0057b9d8);dispatch(&DAT_0057b9d8);
        } else if(waiting) {
            if(*(char*)(wait+0x28))break;
            DAT_0059b2f8();
        }
    }
    return DAT_0050243c;
}
