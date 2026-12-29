#pragma once
// The lights (from 0x4ba440).
#include <string>
#include "scene_object.h"
#include "mesh_chunk.h"

// Light hierarchy (SceneNode + 0x54 bytes, vtables 0x4e2a28 / 0x4e2a4c / 0x4e2a70): from 0x124 on the kind and the fields of a D3DLIGHT8.
// Three members with empty destructors (unwind states 1-3 of the ctor: this+0x128, +0x138, +0x148).
struct SceneColor { float v[4]; float& operator[](int i) { return v[i]; } ~SceneColor() {} }; // r, g, b, a
class Light : public SceneNode {
public:
    Light();                    // 0x4ba440
    void Reset();                      // 0x4ba4a0
    // Inline: 0x4ba5f0 stands behind the guard of light.cpp, and the three vtables share one deleting destructor (0x4ba600).
    virtual ~Light() {}                // 0x4ba5f0
    void SetColor(float r, float g, float b) { color.x = r; color.y = g; color.z = b; }
    // fakematch: 2026-12-28 (iteration 365): the setter is ours and serves Car::AttachStage only; with a plain store 20 bytes of it differ (no copy through the FPU).
    void SetIntensity(float value) { intensity = value; }
    int kind;                          // 0x124: 1 directional, 2 spot
    // The Stage copies its light colour here as one Vec3.
    Vec3 color;                        // 0x128
    float colorAlpha;                  // 0x134
    SceneColor specular;               // 0x138
    SceneColor ambient;                // 0x148
    float range, falloff, attenuation0, attenuation1, attenuation2, theta, phi, intensity;
};
class DirectionalLight : public Light {
public:
    DirectionalLight();                   // 0x4ba580
};
class SpotLight : public Light {
public:
    SpotLight();                    // 0x4ba5a0
};

#include "stage_animator.h"
