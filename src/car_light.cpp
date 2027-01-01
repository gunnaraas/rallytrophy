// CarLight: the glow sprites of a car's lights.
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "car_light.h"
#include <math.h>

// The quad that every light draws.
static SceneVertex s_quad[4];  // 0x509420, 0x2c bytes per vertex


// FUNCTION: RALLYTROPHY 0x46e880
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x46e890
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x46e8b0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x46e8c0
// SYMBOL: _$E19

// Also resets the shared glow quad (zero normals and second uv set, white color).
// FUNCTION: RALLYTROPHY 0x46e8e0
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

#include "float_to_int.h"
#include "view_depth.h"

// Draws the glow quad when the light is in front of the camera and faces it. Its brightness is
// cos(angle to the camera) ^ exponent * scale + bias, limited to 1. Nothing is drawn below 0.001.
// FUNCTION: RALLYTROPHY 0x46ea20
// History: analysis/history/car_light.md
void CarLight::Render(RenderDevice* device, Camera* camera)
{
    Vec3 v;
    v = Position();
    v -= camera->world.Row(3);
    float nearPlane = camera->nearPlane;
    float forwardDistance = v.Dot(camera->Forward());
    if (forwardDistance > nearPlane) {
        v *= 1.0f / v.Length();
        float t = Forward().Dot(-v);
        if (*(unsigned*)&t & 0x80000000) {
            return;
        }
        if (*(int*)&t < 0) {
            t = 0.0f;
        } else if (*(int*)&t > 0x3f800000) {
            t = 1.0f;
        }
        float e = exponent;
        float a = (float)pow(t, e) * scale + bias;
        if (*(int*)&a < 0) {
            return;
        }
        if (*(int*)&a > 0x3f800000) {
            a = 1.0f;
        } else if (a <= 0.001f) {
            return;
        }
        // fakematch: 2026-12-28: t is used again for the depth; with a local of its own 19 bytes differ.
        t = ViewDepth(device->GetViewMatrix(), world.Row(3));
        float n = camera->nearPlane;
        if (*(int*)&t > *(int*)&n && (n = camera->farPlane, *(int*)&t < *(int*)&n)) {
            t -= size;
            n = camera->nearPlane;
            if (*(int*)&t <= *(int*)&n) {
                t = n;
            }
            // `r`, `u` and the chained copy of the center must stay whole vectors for the match.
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
            device->DrawQuad(s_quad, texture, t);
        } else {
            return;
        }
    } else {
        return;
    }
}


// FUNCTION: RALLYTROPHY 0x46ee90
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x46eeb0
// SYMBOL: _$E27
