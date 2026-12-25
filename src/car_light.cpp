// CarLight (0x46e880-0x46eebf): glow sprites of the car lights and their static quad.
// Formerly src/unk_46e880.cpp.
// Map: analysis/range-46d830.md section 5.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "car_light.h"
#include <math.h>

// The quad every light draws (original: 0x509420, 0x2c bytes per vertex).
static SceneVertex s_quad[4];

// Static initialiser of s_quad: wrapper (CRT table entry), vector constructor, atexit registration
// and vector destructor thunk.

// FUNCTION: RALLYTROPHY 0x46e880
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x46e890
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x46e8b0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x46e8c0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x46e8e0
// Also resets the shared glow quad (zero normals/second uv set, white colour).
// Fields 0xb8..0xcc are a culling-sphere sub-object set via inline members (`bounds.SetSphere(1.0f)`); flags via a
// BYTE& SetBitOn helper.
// 2026-12-15 (iteration 215): CarLight is a SceneNode: the sub-object is SceneNode::boundsA (SetOriginSphere(1.0f), then a plain
// `boundsA.flags |= 1` among the colour stores) and unk8 is SceneNode::id.
// History: analysis/history/car_light.md
CarLight::CarLight()
{
    exponent = 1.0f;
    size = 1.0f;
    scale = 1.0f;
    texture = 0;
    mirror = 0;
    ownBounds.SetOriginSphere(1.0f);
    s_quad[0].color = 0xffffffff;
    ownBounds.flags |= 1;
    s_quad[1].color = 0xffffffff;
    s_quad[2].color = 0xffffffff;
    s_quad[3].color = 0xffffffff;
    lightMask = 0;
    s_quad[0].normal.x = 0.0f;
    s_quad[0].normal.y = 0.0f;
    s_quad[0].normal.z = 0.0f;
    s_quad[1].normal.x = 0.0f;
    s_quad[1].normal.y = 0.0f;
    s_quad[1].normal.z = 0.0f;
    s_quad[2].normal.x = 0.0f;
    s_quad[2].normal.y = 0.0f;
    s_quad[2].normal.z = 0.0f;
    s_quad[3].normal.x = 0.0f;
    s_quad[3].normal.y = 0.0f;
    s_quad[3].normal.z = 0.0f;
    s_quad[0].v2 = 0.0f;
    s_quad[0].u2 = 0.0f;
    s_quad[1].v2 = 0.0f;
    s_quad[1].u2 = 0.0f;
    s_quad[2].v2 = 0.0f;
    s_quad[2].u2 = 0.0f;
    s_quad[3].v2 = 0.0f;
    s_quad[3].u2 = 0.0f;
}


// FUNCTION: RALLYTROPHY 0x46e9d0
// SYMBOL: ??_GCarLight@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x46e9f0
CarLight::~CarLight()
{
}

// FUNCTION: RALLYTROPHY 0x46ea00
void CarLight::SetSize(float s)
{
    ownBounds.originRadius = ownBounds.radius = size = s;
}

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"




inline float Dot(const Vec3& a, const Vec3& b) { return (a.y * b.y + a.z * b.z) + b.x * a.x; }
// FUNCTION: RALLYTROPHY 0x46ea20
// Matches (steered): r through a local reference fixes the quad[0] y/z operand order, ta blocks fix the
// `+= u` operand order, and a volatile quad[0].z store holds the quad[3].y int copy after it.
// fakematch (resolved 2026-12-24, iteration 338): none of the three is needed any more; ScaleVec and SV3 are gone. Previous lines: commit 4b5812f9.
// Draws the glow quad when the light is in front of the camera and faces it.
// 2026-12-15 (iteration 215): on SceneNode the light's position is the world matrix row 3, read through SceneTransform::translation()
// (as ModelObject::Draw 0x4a73d0's camera offset, src/model_triangle_cache.cpp); `world.m[12..14]` or Position() there flip the Dot x term
// (`fld [eax]` before `[esi+0x80]`, 6 bytes; the term's own spelling never moved it).
// History: analysis/history/car_light.md
void CarLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 v;
    v = world.translation();
    v -= camera->world.translation();
    float nearPlane = camera->nearPlane;
    float forwardDistance = v.x * camera->Forward().x + v.y * camera->Forward().y
                          + v.z * camera->Forward().z;
    if (forwardDistance > nearPlane) {
        float inv = 1.0f / (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        // fakematch: 2026-12-25 (iteration 361, untagged until now): zz and yy are read once each; `v *= inv` gives 1122 bytes instead of 1124.
        float zz = v.z;
        float yy = v.y;
        v.x = inv * v.x;
        v.y = yy * inv;
        v.z = zz * inv;
        float t = Dot(-v, Forward());
        float& facing = t;
        if (*(unsigned*)&facing & 0x80000000) {
            return;
        }
        if (*(int*)&facing < 0) {
            facing = 0.0f;
        } else if (*(int*)&facing > 0x3f800000) {
            facing = 1.0f;
        }
        float e = exponent;
        float a = (float)pow(facing, e) * scale + bias;
        if (*(int*)&a < 0) {
            return;
        }
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
            return;
        }
        const float* m = device->GetViewMatrix();
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the double and the cast to float; as one float sum 1126 bytes instead of 1124.
        double d2 = world.translation().z * m[10];
        t = (float)(d2 + world.translation().y * m[6]) + world.translation().x * m[2] + m[14];
        float& depth = t;
        float n = camera->nearPlane;
        if (*(int*)&depth > *(int*)&n && (n = camera->farPlane, *(int*)&depth < *(int*)&n)) {
            t = depth - size;
            float& z = t;
            n = camera->nearPlane;
            if (*(int*)&z <= *(int*)&n) {
                z = n;
            }
            // 2026-12-24 (iteration 338): whole vectors, and the four corners start as one chained copy of the centre: exact only together, all the
            // fakematch lines of this block are resolved (r by reference, k2, the ta blocks, the volatile store). Previous lines: commit 4b5812f9.
            Vec3 r = Right();
            Vec3 u = Up();
            r *= size;
            u *= size;
            Vec3 p(Position());
            DWORD g = FloatToInt(a * 255.0f) & 0xff;
            g = g | (g << 8);
            DWORD col = g;
            col |= col << 16;
            s_quad[0].color = col;
            s_quad[1].color = col;
            s_quad[2].color = col;
            s_quad[3].color = col;
            s_quad[0].position = s_quad[1].position = s_quad[2].position = s_quad[3].position = p;
            s_quad[0].position += r;
            s_quad[0].position += u;
            s_quad[1].position -= r;
            s_quad[1].position += u;
            s_quad[2].position -= r;
            s_quad[2].position -= u;
            s_quad[3].position += r;
            s_quad[3].position -= u;
            s_quad[0].v = 0.0f;
            s_quad[1].v = 0.0f;
            s_quad[2].v = 1.0f;
            s_quad[3].v = 1.0f;
            if (mirror == 0) {
                s_quad[0].u = 0.0f;
                s_quad[1].u = 1.0f;
                s_quad[2].u = 1.0f;
                s_quad[3].u = 0.0f;
            } else {
                s_quad[0].u = 1.0f;
                s_quad[1].u = 0.0f;
                s_quad[2].u = 0.0f;
                s_quad[3].u = 1.0f;
            }
            device->DrawQuad(s_quad, texture, z);
        } else {
            return;
        }
    } else {
        return;
    }
}

// Module end: static initialiser pieces of s_quad and the STL guard stub.

// FUNCTION: RALLYTROPHY 0x46ee90
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x46eeb0
// SYMBOL: _$E27
