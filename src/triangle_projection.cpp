// Triangle/projection overlap tests (0x4b5920..0x4b6800), segment 0x4b5911..0x4b69e0 (pair 0x4b69c0).
#include "triangle_projection_includes.h"
#include <math.h>
#include <string.h>
#include "stage_cell.h"
#include "x87_cross.h"
#include "float_bits.h"
#include "dot_product.h"
// The component of *p along an axis (0 x, 1 y, 2 z).
static inline const float& Axis(const Vec3* p,int axis) {return (&p->x)[axis];}
// FUNCTION: RALLYTROPHY 0x4b5920
// History: analysis/history/unk_4b2530.md
void Tri3::Init(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* normal, float planeDist)
{
    v[0] = a;
    v[1] = b;
    v[2] = c;
    e = *b;
    e -= *a;
    f = *c;
    f -= *a;
    n = *normal;
    d = -planeDist;
}
// The definitions without initialiser are in the original's order: with a precompiled header the compiler
// lays them out from the last to the first.
const Vec3* g_otherTriangleA;  // 0x57b9d0
const Vec3* g_otherTriangleB;  // 0x57b9cc
// Executable constants: 0x4e29b8 = float 1e-6, 0x4e29c0 = double zero,
// 0x4e1b30 = double 9.999999747378752e-6.
extern const int g_triangleEpsilonBits;  // 0x4e29b8
const Vec3* g_otherTriangleC;  // 0x57b9c8
int g_projectedAxisX;  // 0x57b9c4
int g_projectedAxisY;  // 0x57b9c0

// FUNCTION: RALLYTROPHY 0x4b59b0
// 1 when the triangle a, b, c (its plane given by normal and plane) cuts this one: the overlap of the two pieces of the line in
// which the planes meet.
// History: analysis/history/unk_4b2530.md
int Tri3::Overlap(const Vec3* a,const Vec3* b,const Vec3* c,const Vec3* normal,float plane)
{
    float u0=DotXYZ(n,*a)+d,u1=DotXYZ(n,*b)+d,u2=DotXYZ(n,*c)+d;
    if (FloatBits((float)fabs(u0))<g_triangleEpsilonBits) u0=0;
    if (FloatBits((float)fabs(u1))<g_triangleEpsilonBits) u1=0;
    if (FloatBits((float)fabs(u2))<g_triangleEpsilonBits) u2=0;
    float pu1=u1*u0,pu2=u2*u0;
    if(pu1>0 && pu2>0) return false;
    float v0=DotXYZ(*normal,*v[0])-plane,v1=DotXYZ(*normal,*v[1])-plane,v2=DotXYZ(*normal,*v[2])-plane;
    if (FloatBits((float)fabs(v0))<g_triangleEpsilonBits) v0=0;
    if (FloatBits((float)fabs(v1))<g_triangleEpsilonBits) v1=0;
    if (FloatBits((float)fabs(v2))<g_triangleEpsilonBits) v2=0;
    float pv1=v1*v0,pv2=v2*v0;
    if(pv1>0 && pv2>0) return false;
    Vec3 direction;X87Cross(&direction.x,&n.x,&normal->x);
    // fabsf: its own float parameter holds the axis=0 init back.
    float x=fabsf(direction.x),y=fabsf(direction.y),z=fabsf(direction.z);
    unsigned int axis=0;
    // The integer bit pattern of y and z is converted to float, not reinterpreted: any y or z that is not zero counts as larger than
    // what it is compared with, so axis is the last one with a component. A slip of the original.
    if((float)*(int*)&y>x) {axis=1;x=y;} if((float)*(int*)&z>x) axis=2;
    float aa,bb,cc,xx0,xx1,dd,ee,ff,yy0,yy1;
    float p0=Axis(v[0],axis),p1=Axis(v[1],axis),p2=Axis(v[2],axis);
    g_otherTriangleA=a;g_otherTriangleB=b;g_otherTriangleC=c;
    if (pv1>0.0f) { aa=p2; bb=(p0-p2)*v2; cc=(p1-p2)*v2; xx0=v2-v0; xx1=v2-v1; }
    else if (pv2>0.0f) { aa=p1; bb=(p0-p1)*v1; cc=(p2-p1)*v1; xx0=v1-v0; xx1=v1-v2; }
    else if (v1*v2>0.0f || v0!=0.0f) { aa=p0; bb=(p1-p0)*v0; cc=(p2-p0)*v0; xx0=v0-v1; xx1=v0-v2; }
    else if (v1!=0.0f) { aa=p1; bb=(p0-p1)*v1; cc=(p2-p1)*v1; xx0=(float)(v1-v0); xx1=v1-v2; }
    else if (v2!=0.0f) { aa=p2; bb=(p0-p2)*v2; cc=(p1-p2)*v2; xx0=(float)(v2-v0); xx1=v2-v1; }
    else return Coplanar();
    float q0=Axis(a,axis),q1=Axis(b,axis),q2=Axis(c,axis);
    if (pu1>0.0f) { dd=q2; ee=(q0-q2)*u2; ff=(q1-q2)*u2; yy0=u2-u0; yy1=u2-u1; }
    else if (pu2>0.0f) { dd=q1; ee=(q0-q1)*u1; ff=(q2-q1)*u1; yy0=u1-u0; yy1=u1-u2; }
    else if (u1*u2>0.0f || u0!=0.0f) { dd=q0; ee=(q1-q0)*u0; ff=(q2-q0)*u0; yy0=u0-u1; yy1=u0-u2; }
    else if (u1!=0.0f) { dd=q1; ee=(q0-q1)*u1; ff=(q2-q1)*u1; yy0=u1-u0; yy1=u1-u2; }
    else if (u2!=0.0f) { dd=q2; ee=(q0-q2)*u2; ff=(q1-q2)*u2; yy0=u2-u0; yy1=u2-u1; }
    else return Coplanar();
    float isect1[2],isect2[2],tmp;
    float xx=xx0*xx1,yy=yy0*yy1,xxyy=xx*yy;
    tmp=aa*xxyy;
    isect1[0]=tmp+bb*xx1*yy;
    isect1[1]=tmp+cc*xx0*yy;
    tmp=dd*xxyy;
    isect2[0]=tmp+ee*xx*yy1;
    isect2[1]=tmp+ff*xx*yy0;
    if(isect1[0]>isect1[1]) std::swap(isect1[0],isect1[1]);
    if(isect2[0]>isect2[1]) std::swap(isect2[0],isect2[1]);
    if(isect1[1]<isect2[0] || isect2[1]<isect1[0]) return 0;
    return 1;
}

// FUNCTION: RALLYTROPHY 0x4b5fc0
// Triangles in one plane: projects both along the largest component of the normal, then tests the edges and the corners.
int Tri3::Coplanar()
{
    Vec3 absolute;
    absolute.x=(float)fabs(n.x);absolute.y=(float)fabs(n.y);absolute.z=(float)fabs(n.z);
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
    bx=Axis(U,ix)-Axis(V,ix);by=Axis(U,iy)-Axis(V,iy);cx=Axis(a,ix)-Axis(U,ix);cy=Axis(a,iy)-Axis(U,iy); \
    f=bx*ay-by*ax;d=cx*by-cy*bx; \
    if ((f>0 && d>=0 && d<=f) || (f<0 && d<=0 && d>=f)) { \
        d=cy*ax-cx*ay; \
        if(f>0) {if(d>=0 && d<=f)return 1;} else if(d<=0 && d>=f)return 1; }
// FUNCTION: RALLYTROPHY 0x4b6140
// 1 when the projected edge a-b crosses an edge of the other triangle.
int Tri3::Edges(const Vec3* a,const Vec3* b)
{
    int ix=g_projectedAxisX,iy=g_projectedAxisY;
    float ax=Axis(b,ix)-Axis(a,ix),ay=Axis(b,iy)-Axis(a,iy);
    float bx,by,cx,cy,f,d;
    EDGE_TEST(g_otherTriangleA,g_otherTriangleB)
    EDGE_TEST(g_otherTriangleB,g_otherTriangleC)
    EDGE_TEST(g_otherTriangleC,g_otherTriangleA)
    return 0;
}
// FUNCTION: RALLYTROPHY 0x4b64e0
// 1 when the projected point p lies inside the projected triangle a, b, c.
int Tri3::Point(const Vec3* p,const Vec3* a,const Vec3* b,const Vec3* c)
{
    int iy=g_projectedAxisY,ix=g_projectedAxisX;
    float x=Axis(b,iy)-Axis(a,iy),y=-(Axis(b,ix)-Axis(a,ix));
    float d=(-x*Axis(a,ix)-y*Axis(a,iy))+y*Axis(p,iy)+x*Axis(p,ix);
    x=Axis(c,iy)-Axis(b,iy);y=-(Axis(c,ix)-Axis(b,ix));
    float d2=(-x*Axis(b,ix)-y*Axis(b,iy))+y*Axis(p,iy)+x*Axis(p,ix);
    x=Axis(a,iy)-Axis(c,iy);y=-(Axis(a,ix)-Axis(c,ix));
    if(d*d2>0.0 &&
       d*((-x*Axis(c,ix)-y*Axis(c,iy))+y*Axis(p,iy)+x*Axis(p,ix))>0.0) return 1;
    return 0;
}
// FUNCTION: RALLYTROPHY 0x4b65d0
// 1 when p, a point in the plane of the triangle, lies inside it.
int Tri3::Contains(const Vec3* p)
{
    Vec3 cross;X87Cross(&cross.x,&n.x,&e.x);
    Vec3 delta=*p;delta-=*v[1];
    float side=DotXYZ(delta,cross);
    if(*(int*)&side&0x80000000)return 0;
    Vec3 edge=*v[2];edge-=*v[1];
    X87Cross(&cross.x,&n.x,&edge.x);
    side=DotXYZ(delta,cross);
    if(*(int*)&side&0x80000000)return 0;
    delta=*p;delta-=*v[2];
    edge=*v[0];edge-=*v[2];
    X87Cross(&cross.x,&n.x,&edge.x);
    side=DotXYZ(delta,cross);
    int neg=*(int*)&side&0x80000000;return !neg;
}
// FUNCTION: RALLYTROPHY 0x4b6800
// Where the segment a-b passes through the triangle: returns its fraction (1 = it does not), out gets the point and endpoint the end of the
// segment behind the plane.
float Tri3::SegmentHit(const Vec3* a,const Vec3* b,Vec3* out,Vec3* endpoint)
{
    float da=DotXYZ(n,*a)+d;
    if((DotXYZ(n,*b)+d)*da<=0) {
        Vec3 delta=*b;delta-=*a;
        float denom=DotXYZ(delta,n);
        if(!(9.999999747378752e-06f<=fabs(denom))) return 1;
        {
            float s=-(da/denom);
            if(s>=0 && s<=1) {
                Vec3 p=*a+delta*s;
                if(Contains(&p)) {
                    *out=p;
                    int neg=*(int*)&da&0x80000000;
                    if(neg) {*endpoint=*a;return s;}
                    *endpoint=*b;return s;
                }
            }
        }
    }
    return 1;
}

extern const int g_triangleEpsilonBits = 0x358637bd;  // 0x4e29b8: the bits of 1e-6f
