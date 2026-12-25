#include <string>
// Formerly src/unk_4acd60.cpp.
#include <stdexcept>
#include <string.h>
#include <math.h>
#include "bitmap_ops.h"
#include "vid_image_convert.h"
#include "race.h"
#include "rallytrophy.h"

extern unsigned short g_wrappedText[];  // 0x577bcc

struct QuadPoints {
    Vec2 positions[2];
    Vec2 uvs[2];
    DWORD tint;
    float alpha;
    QuadPoints() {}
    void Init(DWORD c) { tint = c; alpha = 1.0f; }
    ~QuadPoints() {}
};

extern "C" size_t __cdecl wcslen(const unsigned short* s);   // wcslen

// Transform each coordinate separately into a float before subtracting the two
// world-space points. These stores are significant on the x87.
// World position of a box point: the point times the rotation rows of m, plus the translation t.
// asm-kept: the original's hand-written x87 block: nine products, then fxch st(2); faddp st(5); faddp st(3); faddp st(1), the same instructions at 224 places
// of the binary. VC6 compiles the plain C++ sums one at a time (faddp st(1) only; control compile 2026-12-24, iteration 344).
static __forceinline void BoxWorldPoint(Vec3* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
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
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

// FUNCTION: RALLYTROPHY 0x4ad1d0
// 2026-12-22 (iteration 304): 21 -> 0, exact, natural code. The scheduler's priority counts an instruction's later dependants, and an EH state marker is a
// scheduling barrier: with centerB declared after the sum, its state marker stood between the B copy and the A.z add and hid most of the later x87 writes
// from the x sum. Declared together, both markers come first, so the x sum outranks the y load and the B stores mix with the A.z add.
// Previous lines: commit f290d75b.
// History: analysis/history/boxes_overlap.md
int BoxesOverlap(float* boxA, float* boxB, float* matrixA, float* matrixB,
                 float* positionA, float* positionB)
{
    Vec3 worldA;
    Vec3 worldB;
    struct F3 { float x, y, z; } extentA, extentB;
    BoxWorldPoint(&worldA, boxA + 6, matrixA, positionA);
    BoxWorldPoint(&worldB, boxB + 6, matrixB, positionB);
    Vec3 delta;
    delta.x = worldA.x - worldB.x;
    delta.y = worldA.y - worldB.y;
    delta.z = worldA.z - worldB.z;
    float radius = boxA[9] + boxB[9];
    if (delta.z * delta.z + delta.y * delta.y + delta.x * delta.x > radius * radius) return 0;
    Vec3 axisA[3];
        Vec3 axisB[3];
        axisA[0].x = matrixA[0];
        axisA[0].y = matrixA[1];
        axisA[0].z = matrixA[2];
        axisA[1].x = matrixA[4];
        axisA[1].y = matrixA[5];
        axisA[1].z = matrixA[6];
        axisA[2].x = matrixA[8];
        axisA[2].y = matrixA[9];
        axisA[2].z = matrixA[10];
        axisB[0].x = matrixB[0];
        axisB[0].y = matrixB[1];
        axisB[0].z = matrixB[2];
        axisB[1].x = matrixB[4];
        axisB[1].y = matrixB[5];
        axisB[1].z = matrixB[6];
        axisB[2].x = matrixB[8];
        axisB[2].y = matrixB[9];
        axisB[2].z = matrixB[10];
        // 2026-12-22 (iteration 304): both centres declared first, then the copies, then the sums. Previous lines: commit f290d75b
        Vec3 centerA;
        Vec3 centerB;
        centerA.x = boxA[0]; centerA.y = boxA[1]; centerA.z = boxA[2];
        centerB.x = boxB[0]; centerB.y = boxB[1]; centerB.z = boxB[2];
        centerA.x += boxA[3];
        centerA.y += boxA[4];
        centerA.z += boxA[5];
        centerB.x += boxB[3];
        centerB.y += boxB[4];
        centerB.z += boxB[5];
        centerA.x *= 0.5f;
        centerA.y *= 0.5f;
        centerA.z *= 0.5f;
        centerB.x *= 0.5f;
        centerB.y *= 0.5f;
        centerB.z *= 0.5f;
        {
            BoxWorldPoint(&worldA, &centerA.x, matrixA, positionA);
            BoxWorldPoint(&worldB, &centerB.x, matrixB, positionB);
            delta.x = worldA.x - worldB.x;
            delta.y = worldA.y - worldB.y;
            delta.z = worldA.z - worldB.z;
        }
        extentA.x = boxA[3] - boxA[0];
        extentA.y = boxA[4] - boxA[1];
        extentA.z = boxA[5] - boxA[2];
        extentB.x = boxB[3] - boxB[0];
        extentB.y = boxB[4] - boxB[1];
        extentB.z = boxB[5] - boxB[2];
        struct F3 projected;
        float r[9];
        float a[9];
        { float ax = axisA[0].x, ay = axisA[0].y, az = axisA[0].z, bx = axisB[0].x; r[0] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[1] = axisB[1].z * axisA[0].z + axisB[1].y * axisA[0].y + axisB[1].x * axisA[0].x;
        { float bx = axisB[2].x; r[2] = axisA[0].y * axisB[2].y + (axisA[0].z * axisB[2].z + axisA[0].x * bx); }
        projected.x = axisA[0].z * delta.z + axisA[0].y * delta.y + axisA[0].x * delta.x;
        a[0] = fabs(r[0]);
        a[1] = fabs(r[1]);
        a[2] = fabs(r[2]);
        { float t = fabs(projected.x); float sm = a[2] * extentB.z + a[1] * extentB.y + a[0] * extentB.x + extentA.x; if (t > sm) return 0; }
        { float ax = axisA[1].x, ay = axisA[1].y, az = axisA[1].z, bx = axisB[0].x; r[3] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[4] = axisB[1].z * axisA[1].z + axisB[1].y * axisA[1].y + axisB[1].x * axisA[1].x;
        { float bx = axisB[2].x; r[5] = axisA[1].y * axisB[2].y + (axisA[1].z * axisB[2].z + axisA[1].x * bx); }
        projected.y = axisA[1].z * delta.z + axisA[1].y * delta.y + axisA[1].x * delta.x;
        a[3] = fabs(r[3]);
        a[4] = fabs(r[4]);
        a[5] = fabs(r[5]);
        { float t = fabs(projected.y); float sm = a[5] * extentB.z + a[4] * extentB.y + a[3] * extentB.x + extentA.y; if (t > sm) return 0; }
        { float ax = axisA[2].x, ay = axisA[2].y, az = axisA[2].z, bx = axisB[0].x; r[6] = ay * axisB[0].y + (az * axisB[0].z + ax * bx); }
        r[7] = axisB[1].z * axisA[2].z + axisB[1].y * axisA[2].y + axisB[1].x * axisA[2].x;
        { float bx = axisB[2].x; r[8] = axisA[2].y * axisB[2].y + (axisA[2].z * axisB[2].z + axisA[2].x * bx); }
        projected.z = axisA[2].z * delta.z + axisA[2].y * delta.y + axisA[2].x * delta.x;
        a[6] = fabs(r[6]);
        a[7] = fabs(r[7]);
        a[8] = fabs(r[8]);
        { float t = fabs(projected.z); float sm = a[8] * extentB.z + a[7] * extentB.y + a[6] * extentB.x + extentA.z; if (t > sm) return 0; }
        float pb0; { float dx = delta.x, dy = delta.y, dz = delta.z, bx = axisB[0].x; pb0 = dy * axisB[0].y + (dz * axisB[0].z + dx * bx); }
        { float t = fabs(pb0); float sm = a[6] * extentA.z + a[3] * extentA.y + a[0] * extentA.x + extentB.x; if (t > sm) return 0; }
        { float t = fabs(axisB[1].z * delta.z + axisB[1].y * delta.y + axisB[1].x * delta.x); float sm = a[7] * extentA.z + a[4] * extentA.y + a[1] * extentA.x + extentB.y; if (t > sm) return 0; }
        float pb2 = axisB[2].x * delta.x; pb2 = axisB[2].z * delta.z + pb2; pb2 = axisB[2].y * delta.y + pb2;
        { float t = fabs(pb2); float sm = a[8] * extentA.z + a[5] * extentA.y + a[2] * extentA.x + extentB.z; if (t > sm) return 0; }
        { float t = fabs(projected.z * r[3] - r[6] * projected.y); float ra = a[6] * extentA.y + a[3] * extentA.z; float rb = a[1] * extentB.z + a[2] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.z * r[4] - r[7] * projected.y); float ra = a[7] * extentA.y + a[4] * extentA.z; float rb = a[0] * extentB.z + a[2] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.z * r[5] - r[8] * projected.y); float ra = a[8] * extentA.y + a[5] * extentA.z; float rb = a[0] * extentB.y + a[1] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[6] * projected.x - projected.z * r[0]); float ra = a[6] * extentA.x + a[0] * extentA.z; float rb = a[4] * extentB.z + a[5] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[7] * projected.x - projected.z * r[1]); float ra = a[7] * extentA.x + a[1] * extentA.z; float rb = a[3] * extentB.z + a[5] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(r[8] * projected.x - projected.z * r[2]); float ra = a[8] * extentA.x + a[2] * extentA.z; float rb = a[3] * extentB.y + a[4] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[0] - r[3] * projected.x); float ra = a[3] * extentA.x + a[0] * extentA.y; float rb = a[7] * extentB.z + a[8] * extentB.y; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[1] - r[4] * projected.x); float ra = a[4] * extentA.x + a[1] * extentA.y; float rb = a[6] * extentB.z + a[8] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        { float t = fabs(projected.y * r[2] - r[5] * projected.x); float ra = a[5] * extentA.x + a[2] * extentA.y; float rb = a[6] * extentB.y + a[7] * extentB.x; float s = ra; s += rb; if (t > s) return 0; }
        return 1;
}
