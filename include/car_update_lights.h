/* Car::UpdateLights (0x45de90): the light records of the car and the damage they take. Map:
 * analysis/range-459890.md section 4. Include after race.h; Car only gets the method declaration.
 * The fields are read through the raw views below (offsets from CarObject in car.h). */
// Formerly include/unk_45de90.h.
#ifndef CAR_UPDATE_LIGHTS_H
#define CAR_UPDATE_LIGHTS_H

// 2026-12-15 (iteration 215): CarLight derives from SceneNode now (include/unk_46e880.h), so UpdateLights reads Car::LightRec (CarLight* light,
// broken, mesh, target, on) and Car::glow (ModelObject*) and calls SceneNode::Detach 0x4b2b90 (this view's Show); LightSprite and LightsRec
// follow, disabled, with their member lines verbatim.
#if 0
// A light sprite (LightRec::light, the glow objects at Car+0x1be9c): Show 0x4b2b90, flags byte at +0xc.
struct LightSprite {
    void Show();                       // 0x4b2b90
    BYTE unk0[0xc];
    BYTE flags;                        // 0x0c
};

// One light record (0x1c bytes, 12 per car at Car+0x1bd40: 3 front left, 3 front right, 2 rear, 2 brake,
// 2 reverse). Same layout as LightRec in car.h.
struct LightsRec {
    LightSprite* light;                // 0x00
    BYTE dead;                         // 0x04
    BYTE unk5[3];
    float* target;                     // 0x08: the mesh value that breaks the light above 0.3
    int* out;                          // 0x0c: set to `value` when the light breaks
    int unk10;
    int unk14;
    int value;                         // 0x18
};
#endif

// 2026-12-15 (iteration 214): body / gear / brake / noFrontLight / broken / lightPos of the view are Car members now (CarBody::pos / rot / box / boxB,
// Drivetrain::gear, Car::brake / noFrontLight / lightBreaks / lightPos); the old LightsBody and LightsCar follow, disabled, with their member lines verbatim.
#if 0
// The car body (Car+0x24): position at +0x14, matrix rows at +0x20, light inputs at +0xa4...
struct LightsBody {
    BYTE unk0[0x14];
    float pos[3];                      // 0x14
    float m[12];                       // 0x20 (rows 0x10 apart)
    BYTE unk50[0xa4 - 0x50];
    float unka4;                       // 0xa4
    float rearZ;                       // 0xa8
    BYTE unkac[4];
    float unkb0;                       // 0xb0
    float frontZ;                       // 0xb4
};

// The Car as UpdateLights sees it.
struct LightsCar {
    BYTE unk0[0x24];
    LightsBody* body;                  // 0x24
    BYTE unk28[0xf8c - 0x28];
    int gear;                        // 0xf8c: -1 = reverse gear
    BYTE unkf90[0x133c - 0xf90];
    float brake;                          // 0x133c: > 0 when braking
    BYTE unk1340[0x1bd40 - 0x1340];
    LightsRec rec[12];                 // 0x1bd40
    int* sprite1be90;                     // 0x1be90
    int lightsLit;                      // 0x1be94
    int lightsBraking;                     // 0x1be98
    LightSprite* glow0;                // 0x1be9c
    LightSprite* glow1;                // 0x1bea0
    LightSprite* glowL[3];             // 0x1bea4
    LightSprite* glowR[3];             // 0x1beb0
    BYTE unk1bebc[0x1c738 - 0x1bebc];
    int noFrontLight;                  // 0x1c738
    BYTE unk1c73c[0x1f2c8 - 0x1c73c];
    int broken;                        // 0x1f2c8: count of broken lights
    BYTE unk1f2cc[0x1f300 - 0x1f2cc];
    Vec3 lightPos;                     // 0x1f300: position of the last broken light
};

#endif

// 2026-12-15 (iteration 215): the light records and glows are Car members (see above); the view keeps only the sprite pointer at 0x1be90
// (Car::sprite1be90 is a Sprite*; UpdateLights writes Car::lightsLit / lightsBraking into its first dword, an int vs the Sprite's Texture*,
// not retyped). The previous view follows, disabled, with its member lines verbatim.
#if 0
// The Car as UpdateLights sees it (what is left of the view: the light records, the sprite pointers and the glows).
struct LightsCar {
    BYTE unk0[0x1bd40];
    LightsRec rec[12];                 // 0x1bd40
    int* sprite1be90;                     // 0x1be90
    int lightsLit;                      // 0x1be94
    int lightsBraking;                     // 0x1be98
    LightSprite* glow0;                // 0x1be9c
    LightSprite* glow1;                // 0x1bea0
    LightSprite* glowL[3];             // 0x1bea4
    LightSprite* glowR[3];             // 0x1beb0
};
#endif

// The Car as UpdateLights sees it: the sprite pointer at 0x1be90, written through its first dword.
// 2026-12-24 (iteration 343): LightsCar is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

// 2026-12-15 (iteration 211): LightsCar stays. LightRec (unk_45e480.h) has `CarLight* light`, `BYTE flag`, `int mesh`, `int unkc` where
// LightsRec reads LightSprite*, dead, float* target (the mesh value above 0.3) and int* out; Car+0x1c738 (noFrontLight) is padding
// (unk1c738[4]) and the glows at 0x1be9c..0x1bebc are ModelObject* glow[8] elements, not LightSprite*.
// 2026-12-15 (iteration 213): LightRec is now `CarLight* light, BYTE broken, float* mesh, Texture** target, Texture* off, int unk14, Texture* on`
// (`mesh` at +0x08 is MeshModel::Find(position) = the float this view calls target; `target` at +0x0c is the view's `out`; `on` at +0x18 its
// `value`). The view stays because Show 0x4b2b90 (SceneNode::Detach) and the flags byte at +0x0c are SceneNode members and CarLight derives from
// EffectBase here (a CarLight : SceneNode change moves CullSphere bounds / position[] / unk8, i.e. the exact CarLight TU unk_46e880.cpp).
// 2026-12-15 (iteration 215): CarLight : SceneNode landed (CarLight::Render exact through SceneTransform::translation()); the records, glows and
// flags are Car / SceneNode members now and only the sprite pointer view is left (see above).
#endif
