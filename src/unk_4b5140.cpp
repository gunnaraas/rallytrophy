#include "unk_4b5140.h"
#include <math.h>
#include "x87_xform.h"

// Constants verified in the executable: 0x4e1348 = 1, 0x4e134c = 0,
// 0x4e138c = 0.5; DAT_00502430 is the cyclic index table {1, 2, 0}.
extern int DAT_00502430[3];


// FUNCTION: RALLYTROPHY 0x4b5140
void Mat4Src::Init(const Mat4* rot)
{
    const float* m = rot->m;
    float* q = (float*)v;
    float s = (m[5] + m[0]) + m[10];
    if (s > 0.0f) {
        s = (float)sqrt(s + 1.0f);
        q[3] = s * 0.5f;
        s = 0.5f / s;
        q[0] = (m[9] - m[6]) * s;
        q[1] = (m[2] - m[8]) * s;
        q[2] = (m[4] - m[1]) * s;
        return;
    }
    unsigned int i = 0;
    if (m[5] > m[0]) i = 1;
    if (m[10] > m[i*5]) i = 2;
    int j = DAT_00502430[i];
    int k = DAT_00502430[j];
    s = (float)sqrt(((m[i*5] - m[j*5]) - m[k*5]) + 1.0f);
    q[i] = s * 0.5f;
    s = 0.5f / s;
    q[3] = (m[j+k*4] - m[k+j*4]) * s;
    q[j] = (m[i+j*4] - m[j+i*4]) * s;
    q[k] = (m[i+k*4] - m[k+i*4]) * s;
}

// FUNCTION: RALLYTROPHY 0x4b5240
// Rotation matrix (row-major, translation part untouched) of the quaternion (x, y, z, w).
void Quat::ToMatrix(float* m)
{
    float x2 = x + x;
    float y2 = y + y;
    float z2 = z + z;
    float xw = x2 * w;
    float yw = y2 * w;
    float zw = z2 * w;
    float xx = x2 * x;
    float xy = y2 * x;
    float xz = z2 * x;
    float yy = y2 * y;
    float yz = z2 * y;
    float zz = z2 * z;
    m[0] = 1.0f - yy - zz;
    m[4] = xy + zw;
    m[8] = xz - yw;
    m[1] = xy - zw;
    m[5] = 1.0f - xx - zz;
    m[9] = yz + xw;
    m[2] = xz + yw;
    m[6] = yz - xw;
    m[10] = 1.0f - xx - yy;
}

// FUNCTION: RALLYTROPHY 0x4b5360
void InitIdentityMatrix()
{
    FV3 c = {0,0,1};
    FV3 b = {0,1,0};
    FV3 a = {1,0,0};
    ((BasisMatrix*)DAT_0057b980)->SetBasis(a,b,c);
}

// FUNCTION: RALLYTROPHY 0x4b5430
BasisMatrix::BasisMatrix(const FV3& a,const FV3& b,const FV3& c)
{
    DWORD* d=(DWORD*)m;
    const DWORD* p=(const DWORD*)&a;
    d[0]=p[0]; d[1]=p[1]; d[2]=p[2];
    p=(const DWORD*)&b;
    d[4]=p[0]; d[5]=p[1]; d[6]=p[2];
    p=(const DWORD*)&c;
    d[8]=p[0]; d[9]=p[1]; d[10]=p[2];
    d[14]=0; d[13]=0; d[12]=0; d[11]=0; d[7]=0; d[3]=0;
    m[15]=1;
}

// NONMATCHING: RALLYTROPHY 0x4b5490
// this = this * o (row vectors). The original is a hand-scheduled x87 loop (inline assembly in the source); the
// compiler's own loop code differs.
// 2026-12-06 (rung 10): frame `push ecx; mov [ebp-4],ecx; mov ecx,[ebp-4]` is a hand-written asm body (Codex had the exact
// asm 2026-10-26); 1.00 identical. Unrolled-j countdown 152/173, 164 differing; per-input accumulators 206, 199. Not kept.
void Mat4::Mul(const Mat4& o)
{
    for (int row = 0; row < 4; row++) {
        float* r = &m[row * 4];
        float a0 = r[0], a1 = r[1], a2 = r[2], a3 = r[3];
        for (int j = 0; j < 4; j++)
            r[j] = a0 * o.m[j] + a1 * o.m[4 + j] + a2 * o.m[8 + j] + a3 * o.m[12 + j];
    }
}

// NONMATCHING: RALLYTROPHY 0x4b5540
// this = a * b for affine matrices: rotation rows from the 3x3 products, translation row a[3] * R(b) + b[3].
// Original is a hand-scheduled x87 loop (inline assembly in the source).
// 2026-12-04 (rung 3): the unrolled-j + countdown form from SceneTransform::Multiply gave 130/145, 135 differing
// (1 worse than the j loop), so it was not kept.
// 2026-12-06 (rung 10): same asm-body frame as Mat4::Mul (this homed at [ebp-4], ebx loop counter); 1.00 identical; no
// shared helper does this row loop. Left as C++.
// 2026-12-09 (iteration 119, rung 3b): 5 variants (countdown rows + unrolled j float 136/103 insdiff, same with double and
// accumulated sums 141/105, accumulated float s 135/100, index form 119 bytes 141/95, x/y/z locals 136/103) vs 134/100: none better
// at size; the original ebp frame and per-row a-pointer reload are hand asm, so no source lever reaches it.
void Mat4Local::Multiply(const float* a, const Mat4Local& b)
{
    float* r = m;
    for (int row = 0; row < 4; row++, a += 4, r += 4) {
        float a0 = a[0], a1 = a[1], a2 = a[2];
        for (int j = 0; j < 3; j++)
            r[j] = a0 * b.m[j] + a1 * b.m[4 + j] + a2 * b.m[8 + j];
    }
    m[12] += b.m[12];
    m[13] += b.m[13];
    m[14] += b.m[14];
}


// NONMATCHING: RALLYTROPHY 0x4b55e0
// this = this * other for affine matrices (see Mat4Local::Multiply); the original is a hand-scheduled x87 loop.
// 2026-12-04 (rung 3): ~17 variants (unrolled j, countdown row loop, a0-grouped accumulators, double temps, do/while,
// pointer vs index rows): best 120/137 bytes, 128 differing; original is a hand-written asm frame (ecx spilled to
// [ebp-4], a0..a2 reloaded per product) that VC6 codegen never produces. Unrolled j + countdown (110 -> 120) not kept: the original is inline asm, so
// a closer size is meaningless and the plain loop reads better.
// 2026-12-06 (rung 10): 1.00 identical; no shared helper fits (X87Xform/X87XformT store translation-added rows). Left as C++.
void SceneTransform::Multiply(const SceneTransform* other)
{
    const float* o = other->m;
    float* r = m;
    for (int row = 0; row < 4; row++, r += 4) {
        float a0 = r[0], a1 = r[1], a2 = r[2];
        for (int j = 0; j < 3; j++)
            r[j] = a0 * o[j] + a1 * o[4 + j] + a2 * o[8 + j];
    }
    m[12] += o[12];
    m[13] += o[13];
    m[14] += o[14];
}

// FUNCTION: RALLYTROPHY 0x4b5670
void RawMatrix::FromEuler(float rx,float ry,float rz)
{
    float sx=(float)sin(rx);
    m[14]=0; m[13]=0; m[12]=0; m[11]=0; m[7]=0; m[3]=0;
    m[15]=1;
    float cx=(float)cos(rx),sy=(float)sin(ry),cy=(float)cos(ry);
    float cz=(float)cos(rz),sz=(float)sin(rz);
    float t=sy*sx; float u=sy*cx;
    m[0]=cz*cy; m[1]=sz*cy; m[2]=-sy;
    m[4]=t*cz-sz*cx; m[5]=cz*cx+t*sz; m[6]=cy*sx;
    m[8]=sz*sx+u*cz; m[9]=u*sz-cz*sx; m[10]=cy*cx;
}

// FUNCTION: RALLYTROPHY 0x4b5760
// History: 224/230 bytes with float temporaries (VC6 reloaded s*z and t*z*y from memory); `double` temporaries for the
// two shared products, narrowed with (float) casts at the subtractions, keep them in x87 registers (exact).
// Rotation matrix about the (unit) axis by angle radians.
void RawMatrix::FromAxisAngle(const Vec3& axis, float angle)
{
    float s = (float)sin(angle);
    m[15] = 1;
    float c = (float)cos(angle);
    float t = 1.0f - c;
    float tx = t * axis.x;
    float tz = t * axis.z;
    float sx = s * axis.x;
    float sy = s * axis.y;
    float sz = s * axis.z;
    m[0] = tx * axis.x + c;
    m[2] = tx * axis.z + sy;
    double a = tx * axis.y;
    m[1] = (float)a - sz;
    m[4] = sz + a;
    m[8] = tz * axis.x - sy;
    m[10] = tz * axis.z + c;
    double b = tz * axis.y;
    m[6] = (float)b - sx;
    m[9] = sx + b;
    m[5] = axis.y * axis.y * t + c;
    m[3] = m[7] = m[11] = m[14] = m[13] = m[12] = 0;
}
// NONMATCHING: RALLYTROPHY 0x4b5850
// Row vector times a 3x3 rotation plus the translation row. The original reads the matrix through the ADDRESS OF
// the pointer parameter (`lea edx, [ebp+0xc]`, inline-assembly bug), so it multiplies by stack words instead of
// *mat; `&mat` below reproduces that. The x87 body is the X87Xform schedule instruction for instruction; only the
// argument setup and the three result stores (named `r` slots in the original's own asm) differ.
// 2026-12-06 (rung 10): plain C++ body (123/149, 141 differing, insdiff --norm 80) -> X87Xform helper (154/149, 118
// differing, 20 lines). With mat->m instead of &mat it is 148/149, 52 differing, but that would fix the original's bug.
// 2026-12-08 (iteration 77, rung 1): the original is hand-written inline asm (this store/reload in the prologue, lea of the parameter slot and stack result temps right before the x87 block, results copied out with fld/mov pairs); the 5-byte gap is that scaffolding, which typed C++ cannot produce. Not worked further.
// 2026-12-08 (iteration 93, rung 2, ~3 compiles): temp ScenePoint t + copy-construct r(t.x,t.y,t.z): 162/149, insdiff --norm 25 lines, worse; reverted. Parked with the other original-asm functions (open question to the user on how they count).
ScenePoint PtRot::Rot(const Mat4* mat)
{
    ScenePoint r;
    X87Xform(&r.x, &x, (const float*)&mat);
    return r;
}
