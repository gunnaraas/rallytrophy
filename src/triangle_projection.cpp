// Triangle/projection overlap tests (0x4b5920..0x4b6800). 2026-12-14 (iteration 173): split from unk_4b2530.cpp: own TU, segment 0x4b5911..0x4b69e0 (pair 0x4b69c0).
// Formerly src/unk_4b5920.cpp.
#include "triangle_projection_includes.h"
#include <math.h>
#include <string.h>
#include "car_body_integration.h"
#include "stage_cell.h"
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
void Tri3::Init(const float* a, const float* b, const float* c, const float* normal, float planeDist)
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
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
const float* g_otherTriangleA;  // 0x57b9d0
const float* g_otherTriangleB;  // 0x57b9cc
// Executable constants: 0x4e29b8 = float 1e-6, 0x4e29c0 = double zero,
// 0x4e1b30 = double 9.999999747378752e-6; 0x4e1344 holds the empty string.
extern const int g_triangleEpsilonBits;  // 0x4e29b8
const float* g_otherTriangleC;  // 0x57b9c8
int g_projectedAxisX;  // 0x57b9c4
int g_projectedAxisY;  // 0x57b9c0
static __forceinline int FloatBits(float f) { return *(int*)&f; }
static __forceinline float Dot(const float* a,const float* b) {return (a[2]*b[2]+a[1]*b[1])+a[0]*b[0];}
// Same dot as an accumulated sum (z, then y, then x); VC6 orders the x87 operands of its products differently.
static __forceinline float DotSum(const float* a,const float* b) {float s=a[2]*b[2];s+=a[1]*b[1];s+=a[0]*b[0];return s;}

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
// FUNCTION: RALLYTROPHY 0x4b59b0
// 2026-12-24 (iteration 341): the cast to the base class is gone. Previous lines: commit a8c87605.
// Matches: accumulated-sum dots for u0 and the plane dots give the original x87 operand order; the volatile y store holds the axis=0 init after the third fabs.
// History: analysis/history/unk_4b2530.md
int Tri3::Overlap(const float* a,const float* b,const float* c,const float* normal,float plane)
{
    TriangleProjection* t=this;
    float u0=DotSum(a,t->n)+t->d,u1=Dot(t->n,b)+t->d,u2=Dot(c,t->n)+t->d; // fakematch: DotSum for u0 only (Dot for u1/u2) puts all u/v x-terms in the original x87 operand order
    if (FloatBits((float)fabs(u0))<g_triangleEpsilonBits) u0=0;
    if (FloatBits((float)fabs(u1))<g_triangleEpsilonBits) u1=0;
    if (FloatBits((float)fabs(u2))<g_triangleEpsilonBits) u2=0;
    float pu1=u1*u0,pu2=u2*u0;
    if(pu1>0 && pu2>0) return false;
    float v0=DotSum(normal,t->v[0])-plane,v1=DotSum(normal,t->v[1])-plane,v2=DotSum(normal,t->v[2])-plane;
    if (FloatBits((float)fabs(v0))<g_triangleEpsilonBits) v0=0;
    if (FloatBits((float)fabs(v1))<g_triangleEpsilonBits) v1=0;
    if (FloatBits((float)fabs(v2))<g_triangleEpsilonBits) v2=0;
    float pv1=v1*v0,pv2=v2*v0;
    if(pv1>0 && pv2>0) return false;
    Vec3 direction;Cross((float*)&direction,t->n,normal);
    // fakematch (resolved 2026-12-24, iteration 338): fabsf; its own float parameter holds the axis=0 init back, the volatile store is gone. Previous lines: commit 4b5812f9.
    float x=fabsf(direction.x),y=fabsf(direction.y),z=fabsf(direction.z);
    unsigned int axis=0;
    // Original converts the absolute-value float bit patterns to signed integers before comparison.
    if((float)*(int*)&y>x) {axis=1;x=y;} if((float)*(int*)&z>x) axis=2;
    float aa,bb,cc,xx0,xx1,dd,ee,ff,yy0,yy1;
    float p0=t->v[0][axis],p1=t->v[1][axis],p2=t->v[2][axis];
    g_otherTriangleA=a;g_otherTriangleB=b;g_otherTriangleC=c;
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
        if(absolute.x>absolute.z) {g_projectedAxisX=1;g_projectedAxisY=2;}
        else {g_projectedAxisX=0;g_projectedAxisY=1;}
    } else {
        g_projectedAxisX=0;g_projectedAxisY=1;
        if(!(absolute.z>absolute.y)) g_projectedAxisY=2;
    }
    if(Edges(v[0],v[1])) return true;
    if(Edges(v[1],v[2])) return true;
    if(Edges(v[2],v[0])) return true;
    if(Point(v[0],g_otherTriangleA,g_otherTriangleB,g_otherTriangleC)) return true;
    return Point(g_otherTriangleA,v[0],v[1],v[2])!=0;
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
    int ix=g_projectedAxisX,iy=g_projectedAxisY;
    float ax=b[ix]-a[ix],ay=b[iy]-a[iy];
    float bx,by,cx,cy,f,d;
    EDGE_TEST(g_otherTriangleA,g_otherTriangleB)
    EDGE_TEST(g_otherTriangleB,g_otherTriangleC)
    EDGE_TEST(g_otherTriangleC,g_otherTriangleA)
    return 0;
}
// FUNCTION: RALLYTROPHY 0x4b64e0
int TriangleProjection::Point(const float* p,const float* a,const float* b,const float* c)
{
    int iy=g_projectedAxisY,ix=g_projectedAxisX;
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
    // 2026-12-24 (iteration 340): the volatile casts had no effect. Previous lines: commit 2e8ec187.
    float side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    if(*(int*)&side&0x80000000)return 0;
    Vec3 edge=*(const Vec3*)v[2];edge-=*(const Vec3*)v[1];
    Cross((float*)&cross,n,(float*)&edge);
    side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    if(*(int*)&side&0x80000000)return 0;
    delta.x=p[0];delta.y=p[1];delta.z=p[2];
    delta.x-=v[2][0];delta.y-=v[2][1];delta.z-=v[2][2];
    edge.x=v[0][0];edge.y=v[0][1];edge.z=v[0][2];edge-=*(const Vec3*)v[2];
    Cross((float*)&cross,n,(float*)&edge);
    side=(delta.y*cross.y+delta.z*cross.z)+delta.x*cross.x;
    int neg=*(int*)&side&0x80000000;return !neg;
}
static __forceinline float EdgeDot(const float* a,const float* b){return (a[1]*b[1]+a[2]*b[2])+a[0]*b[0];}
// FUNCTION: RALLYTROPHY 0x4b6800
// 2026-12-24 (iteration 341): the cast to the base class is gone. Previous lines: commit a8c87605.
// The b-side dot reads its z term through Vec3 views (N->z*B->z) and the y/x terms through the float arrays.
// The unused pn alias is load-bearing: without it VC6 emits the y product before the z product again.
float Tri3::EdgeDist(const float* a,const float* b,float* out,float* endpoint)
{
    TriangleProjection* t=this;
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

extern const int g_triangleEpsilonBits = 0x358637bd;  // 0x4e29b8: the bits of 1e-6f
