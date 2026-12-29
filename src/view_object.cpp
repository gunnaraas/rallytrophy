#include "rallytrophy.h"
#include "view_object.h"

#ifdef RT_LAYOUT_CHECKS
typedef char CameraSizeCheck[sizeof(Camera) == 0x1cc ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x4b77b0
Camera::Camera()
{
    type = 3;
    nearPlane = 1;
    farPlane = 1000;
    fov = 1.5707964f;
    autoFov = hasPrevious = 0;
    basis.SetIdentity();
    previous.SetIdentity();
    flag = 1;
}

// FUNCTION: RALLYTROPHY 0x4b78e0
Camera::~Camera()
{
}

// FUNCTION: RALLYTROPHY 0x4b78c0
// SYMBOL: ??_GCamera@@UAEPAXI@Z

// LEAD (2026-12-25, iteration 350): basis.Row(1) / Row(2) as Vec3 instead of this view: UpdateBasis is 12 of 223 bytes off.

// asm-kept: the cross product is the original's hand-written x87 block (fsubp st(5) schedule; same as W7_CROSS).
// FUNCTION: RALLYTROPHY 0x4b78f0
// The basis for sprites that turn to the camera about the vertical: forward is minus the z row of world with y = 0 (minus the y row when the
// camera looks straight up or down), up is (0, 1, 0), right = up x forward, not normalised.
void Camera::UpdateBasis()
{
    MatrixRow& forward = basis.forward;
    MatrixRow& up = basis.up;
    basis.m[8] = -world.m[8];
    basis.m[10] = -world.m[10];
    up.x = 0;
    up.y = 1;
    up.z = 0;
    basis.m[9] = 0;
    if (forward.x * forward.x + forward.y * forward.y + forward.z * forward.z < 0.001f) {
        basis.m[8] = -world.m[4];
        basis.m[9] = 0;
        basis.m[10] = -world.m[6];
    }
    const float* cb = &forward.x;
    const float* ca = &up.x;
    float* cresult = &basis.m[0];
    // Preserve the original inline vector cross-product evaluation order.
    // cresult = ca x cb; no normalization is performed here.
    __asm {
        mov ecx, ca
        mov edx, cb
        mov eax, cresult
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
