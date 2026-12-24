// 2026-12-14 (TU boundary map): split from unk_4b5140.cpp. The previous TU ends with the ctype<wchar_t>::id initialiser pair 0x4b5320/0x4b5340;
// this TU (0x4b5360..0x4b5910) ends with the pair 0x4b58f0/0x4b5910.
#include "unk_4b5140.h"
#include <math.h>

// 2026-12-24: the _$E block is the initialiser of the static identity matrix (wrapper 0x4b5350, ctor thunk 0x4b5360, atexit
// registration 0x4b5400, guarded destructor 0x4b5410); the hand-written InitIdentityMatrix is gone.
// Previous lines: commit 0d22901a.
BasisMatrix BasisMatrix::identity(Vec3(1, 0, 0), Vec3(0, 1, 0), Vec3(0, 0, 1));

// FUNCTION: RALLYTROPHY 0x4b5350
// SYMBOL: _$E19
void Anchor4b5350();

// FUNCTION: RALLYTROPHY 0x4b5360
// SYMBOL: _$E15
void Anchor4b5360();

// FUNCTION: RALLYTROPHY 0x4b5400
// SYMBOL: _$E18
void Anchor4b5400();

// FUNCTION: RALLYTROPHY 0x4b5410
// SYMBOL: _$E16
void Anchor4b5410();

// FUNCTION: RALLYTROPHY 0x4b5430
BasisMatrix::BasisMatrix(const Vec3& a,const Vec3& b,const Vec3& c)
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

// asm-kept: the original's hand-written inline assembly: asm-body frame (push ecx; mov [ebp-4],ecx; mov ecx,[ebp-4]),
// a dec/jne row loop counted in eax and an fxch/faddp st(5) x87 schedule VC6 does not emit from C or C++.
// FUNCTION: RALLYTROPHY 0x4b5490
// this = this * o for 4x4 row-major matrices (row vectors), computed in place one row at a time.
// Matches as the original's own __asm body: `this` spilled by the compiler for `mov ecx, this`, no saved registers.
// History: analysis/history/unk_4b5140.md
void SceneTransform::Mul(const SceneTransform& o)
{
    // For each of the four rows r of this: r = r * o (r[j] = sum over k of r[k] * o.m[4k + j]).
    __asm {
        mov ecx, this               // ecx = current row of this
        mov edx, o                  // edx = o.m
        mov eax, 4                  // row count
    row_loop:
        fld dword ptr [ecx]         // a0 = this row [0]
        fld dword ptr [edx]
        fmul st, st(1)              // r0 = a0 * o[0]
        fld dword ptr [edx+0x04]
        fmul st, st(2)              // r1 = a0 * o[1]
        fld dword ptr [edx+0x08]
        fmul st, st(3)              // r2 = a0 * o[2]
        fld dword ptr [edx+0x0c]
        fmulp st(4), st             // r3 = a0 * o[3]; stack r2 r1 r0 r3
        fld dword ptr [ecx+4]       // a1 = this row [1]
        fld dword ptr [edx+0x10]
        fmul st, st(1)
        fld dword ptr [edx+0x14]
        fmul st, st(2)
        fxch st(1)
        faddp st(5), st             // r0 += a1 * o[4]
        fld dword ptr [edx+0x18]
        fmul st, st(2)
        fxch st(1)
        faddp st(4), st             // r1 += a1 * o[5]
        fld dword ptr [edx+0x1c]
        fmulp st(2), st
        faddp st(2), st             // r2 += a1 * o[6]
        faddp st(4), st             // r3 += a1 * o[7]
        fld dword ptr [ecx+8]       // a2 = this row [2]
        fld dword ptr [edx+0x20]
        fmul st, st(1)
        fld dword ptr [edx+0x24]
        fmul st, st(2)
        fxch st(1)
        faddp st(5), st             // r0 += a2 * o[8]
        fld dword ptr [edx+0x28]
        fmul st, st(2)
        fxch st(1)
        faddp st(4), st             // r1 += a2 * o[9]
        fld dword ptr [edx+0x2c]
        fmulp st(2), st
        faddp st(2), st             // r2 += a2 * o[10]
        faddp st(4), st             // r3 += a2 * o[11]
        fld dword ptr [ecx+12]      // a3 = this row [3]
        fld dword ptr [edx+0x30]
        fmul st, st(1)
        fld dword ptr [edx+0x34]
        fmul st, st(2)
        fxch st(1)
        faddp st(5), st             // r0 += a3 * o[12]
        fld dword ptr [edx+0x38]
        fmul st, st(2)
        fxch st(1)
        faddp st(4), st             // r1 += a3 * o[13]
        fld dword ptr [edx+0x3c]
        fmulp st(2), st
        faddp st(2), st             // r2 += a3 * o[14]
        faddp st(4), st             // r3 += a3 * o[15]
        fxch st(2)                  // stack r0 r1 r2 r3
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+0x04]
        fstp dword ptr [ecx+0x08]
        fstp dword ptr [ecx+0x0c]
        add ecx, 0x10
        dec eax
        jne row_loop
    }
}

// 2026-12-17 (iteration 260): Mat4Local is SceneTransform (include/unk_4b9d30.h); a and b below are SceneTransform pointers. Old line:
#if 0
void Mat4Local::Multiply(const float* a, const Mat4Local& b)
#endif
// asm-kept: the original's hand-written inline assembly: asm-body frame (push ecx; push ebx; mov [ebp-4],ecx), a dec/jne
// row loop counted in ebx and an fxch/faddp st(4) x87 schedule VC6 does not emit from C or C++.
// FUNCTION: RALLYTROPHY 0x4b5540
// this = a * b for affine matrices: rotation rows are the 3x3 products, translation row a[3] * R(b) + b[3].
// Matches as the original's own __asm body; the compiler saves ebx because the block uses it.
// History: analysis/history/unk_4b5140.md
// SYMBOL: ?Multiply@SceneTransform@@QAEXPBU1@0@Z
void SceneTransform::Multiply(const SceneTransform* a, const SceneTransform* b)
{
    // Each row i: m row i [0..2] = a row i [0..2] * the 3x3 part of b (the fourth column is left alone);
    // then the translation row m[12..14] += b.m[12..14].
    __asm {
        mov ecx, a                  // ecx = current row of a
        mov edx, b                  // edx = b.m
        mov eax, this               // eax = current row of this
        mov ebx, 4                  // row count
    row_loop:
        fld dword ptr [ecx]         // a0
        fld dword ptr [edx]
        fmul st, st(1)              // r0 = a0 * b[0]
        fld dword ptr [edx+0x04]
        fmul st, st(2)              // r1 = a0 * b[1]
        fld dword ptr [edx+0x08]
        fmulp st(3), st             // r2 = a0 * b[2]; stack r1 r0 r2
        fld dword ptr [ecx+4]       // a1
        fld dword ptr [edx+0x10]
        fmul st, st(1)
        fld dword ptr [edx+0x14]
        fmul st, st(2)
        fld dword ptr [edx+0x18]
        fmulp st(3), st
        fxch st(1)
        faddp st(4), st             // r0 += a1 * b[4]
        faddp st(2), st             // r1 += a1 * b[5]
        faddp st(3), st             // r2 += a1 * b[6]
        fld dword ptr [ecx+8]       // a2
        fld dword ptr [edx+0x20]
        fmul st, st(1)
        fld dword ptr [edx+0x24]
        fmul st, st(2)
        fld dword ptr [edx+0x28]
        fmulp st(3), st
        fxch st(1)
        faddp st(4), st             // r0 += a2 * b[8]
        faddp st(2), st             // r1 += a2 * b[9]
        faddp st(3), st             // r2 += a2 * b[10]
        fxch st(1)                  // stack r0 r1 r2
        fstp dword ptr [eax]
        fstp dword ptr [eax+0x04]
        fstp dword ptr [eax+0x08]
        add ecx, 0x10
        add eax, 0x10
        dec ebx
        jne row_loop
        fld dword ptr [eax-0x10]    // translation row += b[12..14]
        fadd dword ptr [edx+0x30]
        fld dword ptr [eax-0x0c]
        fadd dword ptr [edx+0x34]
        fld dword ptr [eax-0x08]
        fadd dword ptr [edx+0x38]
        fxch st(2)
        fstp dword ptr [eax-0x10]
        fstp dword ptr [eax-0x0c]
        fstp dword ptr [eax-0x08]
    }
}


// asm-kept: the original's hand-written inline assembly: asm-body frame (push ecx; mov [ebp-4],ecx; mov ecx,[ebp-4]),
// a dec/jne row loop counted in eax and an fxch/faddp st(4) x87 schedule VC6 does not emit from C or C++.
// FUNCTION: RALLYTROPHY 0x4b55e0
// this = this * other for affine matrices (see Mat4Local::Multiply), in place.
// Matches as the original's own __asm body (same block as Mat4Local::Multiply with the output row in ecx).
// History: analysis/history/unk_4b5140.md
// SYMBOL: ?Multiply@SceneTransform@@QAEXPBU1@@Z
void SceneTransform::Multiply(const SceneTransform* other)
{
    // In place, each row i: m row i [0..2] = m row i [0..2] * the 3x3 part of other (fourth column left alone);
    // then the translation row m[12..14] += other->m[12..14].
    __asm {
        mov ecx, this               // ecx = current row of this
        mov edx, other              // edx = other->m
        mov eax, 4                  // row count
    row_loop:
        fld dword ptr [ecx]         // a0
        fld dword ptr [edx]
        fmul st, st(1)              // r0 = a0 * b[0]
        fld dword ptr [edx+0x04]
        fmul st, st(2)              // r1 = a0 * b[1]
        fld dword ptr [edx+0x08]
        fmulp st(3), st             // r2 = a0 * b[2]; stack r1 r0 r2
        fld dword ptr [ecx+4]       // a1
        fld dword ptr [edx+0x10]
        fmul st, st(1)
        fld dword ptr [edx+0x14]
        fmul st, st(2)
        fld dword ptr [edx+0x18]
        fmulp st(3), st
        fxch st(1)
        faddp st(4), st             // r0 += a1 * b[4]
        faddp st(2), st             // r1 += a1 * b[5]
        faddp st(3), st             // r2 += a1 * b[6]
        fld dword ptr [ecx+8]       // a2
        fld dword ptr [edx+0x20]
        fmul st, st(1)
        fld dword ptr [edx+0x24]
        fmul st, st(2)
        fld dword ptr [edx+0x28]
        fmulp st(3), st
        fxch st(1)
        faddp st(4), st             // r0 += a2 * b[8]
        faddp st(2), st             // r1 += a2 * b[9]
        faddp st(3), st             // r2 += a2 * b[10]
        fxch st(1)                  // stack r0 r1 r2
        fstp dword ptr [ecx]
        fstp dword ptr [ecx+0x04]
        fstp dword ptr [ecx+0x08]
        add ecx, 0x10
        dec eax
        jne row_loop
        fld dword ptr [ecx-0x10]    // translation row += other->m[12..14]
        fadd dword ptr [edx+0x30]
        fld dword ptr [ecx-0x0c]
        fadd dword ptr [edx+0x34]
        fld dword ptr [ecx-0x08]
        fadd dword ptr [edx+0x38]
        fxch st(2)
        fstp dword ptr [ecx-0x10]
        fstp dword ptr [ecx-0x0c]
        fstp dword ptr [ecx-0x08]
    }
}

// FUNCTION: RALLYTROPHY 0x4b5670
// 2026-12-15 (iteration 232): RawMatrix is SceneTransform (include/unk_46c2c0.h); was `void RawMatrix::FromEuler(float rx,float ry,float rz)`.
void SceneTransform::FromEuler(float rx,float ry,float rz)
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
// 2026-12-15 (iteration 232): RawMatrix is SceneTransform (include/unk_46c2c0.h); was `void RawMatrix::FromAxisAngle(const Vec3& axis, float angle)`.
void SceneTransform::FromAxisAngle(const Vec3& axis, float angle)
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
// asm-kept: the original's hand-written inline assembly: `this`/parameter/local operands set up right before the
// X87Xform fxch/faddp st(5) schedule, results stored by name into the local (fstp [ebp-0x14]), then the C++ copy-out.
// FUNCTION: RALLYTROPHY 0x4b5850
// Row vector times a 3x3 rotation plus the translation row, returned by value. The original's asm takes the
// ADDRESS of the pointer parameter (`lea edx, mat` instead of `mov`), so it multiplies by stack words instead of
// *mat; kept as written. Matches as the original's own __asm block; the copy-out of r is compiler code.
// History: analysis/history/unk_4b5140.md
// 2026-12-15 (iteration 224): 0x4b5850 is Vec3::operator*(const SceneTransform&) (PtRot retired). With the reference parameter
// `lea edx, mat` is the natural spelling of the bug above: in inline asm a reference parameter names its pointer slot.
// SYMBOL: ??DVec3@@QBE?AV0@ABUSceneTransform@@@Z
#if 0
ScenePoint PtRot::Rot(const SceneTransform* mat)
#endif
Vec3 Vec3::operator*(const SceneTransform& mat) const
{
    ScenePoint r;
    __asm {
        mov ecx, this               // ecx = (x, y, z)
        lea edx, mat                // edx = &mat, not mat: the original's bug (see above)
        lea eax, r                  // unused: the results are stored into r by name
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+0x04]
        fld dword ptr [ecx]
        fmul dword ptr [edx+0x08]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [edx+0x30]
        fxch st(1)
        fadd dword ptr [edx+0x34]
        fxch st(2)
        fadd dword ptr [edx+0x38]
        fxch st(1)
        fstp r.x                    // r = (x, y, z) * rotation + translation
        fstp r.z
        fstp r.y
    }
    return r;
}
