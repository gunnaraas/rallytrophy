#include "quat_includes.h"
// Formerly src/unk_4b5140.cpp.
#include <math.h>

// Constants verified in the executable: 0x4e1348 = 1, 0x4e134c = 0,
// 0x4e138c = 0.5; DAT_00502430 is the cyclic index table {1, 2, 0}.
int g_nextAxis[3] = {1, 2, 0};  // 0x502430


// FUNCTION: RALLYTROPHY 0x4b5140
// 2026-12-15 (iteration 218): Mat4Src (int v[4]) is the body's orientation Quat (x, y, z, w); the old head was `void Mat4Src::Init(...)` with `float* q = (float*)v;`.
void Quat::Init(const SceneTransform* rot)
{
    const float* m = rot->m;
    float* q = &x;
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
    int j = g_nextAxis[i];
    int k = g_nextAxis[j];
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

// 2026-12-14 (TU boundary map): the matrix helpers from 0x4b5360 on moved to unk_4b5360.cpp; the original has a ctype<wchar_t>::id initialiser pair
// at 0x4b5320/0x4b5340 between 0x4b5240 and 0x4b5360, so they are two TUs (one pair per TU).
