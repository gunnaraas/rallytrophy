#include "quat_includes.h"
#include <math.h>

// Conversion between quaternions and rotation matrices.
int g_nextAxis[3] = {1, 2, 0};  // 0x502430


// Makes the quaternion of the rotation part of a matrix (Shoemake's method: from the trace, or from the largest
// diagonal element).
// FUNCTION: RALLYTROPHY 0x4b5140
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

// Writes the rotation of the quaternion (x, y, z, w) into the 3 x 3 part of the matrix and leaves the rest.
// FUNCTION: RALLYTROPHY 0x4b5240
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
