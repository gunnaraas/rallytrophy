// Small helpers 0x40a7b0-0x40b4e0 (owner sync, static float tables, slot release).
#include "unk_40a7b0.h"
#include "rallytrophy.h"
#include "scene_object.h"
#include "hud_layout.h"
#include "unk_40a850_query.h"


// FUNCTION: RALLYTROPHY 0x40a7b0
U40A7B0Owner::~U40A7B0Owner()
{
    if (m_target) delete m_target;
}

// FUNCTION: RALLYTROPHY 0x40a7f0
// Was: NONMATCHING, 9 bytes.
// Only the scheduling of the y store differs (original stores z before y; 4 bytes reordered).
// 2026-12-03: 25+ forms (local temps, order permutations, __forceinline setter, pos as a 3-float struct copy) all worse than 9 bytes.
// 2026-12-04 (rung 7): ~28 more forms (z-before-y orders with float/int temps, float* pairs, V3 struct views, pointer locals) all >= 10 bytes; no gain.
// 2026-12-04 (loop): CopyPos(d, s) forceinline/inline helper, an inline Target::Place(pos, mat) member, a free forceinline Place(t, p, m) (mat first: 33), a `U40A7B0Target* t` local: 15 bytes or worse; the original's x, z, then y-after-lea order is not reached.
// 2026-12-04 (rung 10): exact. Two things together: the position copy is an inline Vec3 operator= (x, y, z member stores; alone it sinks the y store past the rep movs) AND the matrix copy is an element loop over m[16] rather than a struct assignment (alone: no change). Standalone bench, 60 variants.
void U40A7B0Owner::Sync()
{
    m_target->pos = pos;
    for (int i = 0; i < 16; i++) m_target->mat.m[i] = mat.m[i];
    m_target->Refresh();
    m_54 = 0;
    m_60 = 0;
    m_64 = 0;
}

// FUNCTION: RALLYTROPHY 0x40a830
void U40A7B0Owner::Set58(int a, int b)
{
    m_58 = a;
    m_5c = b;
}

// FUNCTION: RALLYTROPHY 0x40b0c0
// SYMBOL: ??DScenePoint@@QBE?AU0@M@Z
ScenePoint ScenePoint::operator*(float scale) const
{
    return ScenePoint(scale * x, scale * y, scale * z);
}

// FUNCTION: RALLYTROPHY 0x40b0f0
U40A850Query::U40A850Query()
{
    mode = 0x11;
}

// Compiler-generated $E initialiser and atexit registration of this global.
HudVec2 DAT_005083d8(512.0f, 100.0f);
HudVec2 DAT_005083d0(64.0f, 64.0f);

// FUNCTION: RALLYTROPHY 0x40b120
// SYMBOL: _$E18
void Anchor40b120();

// FUNCTION: RALLYTROPHY 0x40b140
// SYMBOL: _$E20
void Anchor40b140();

// FUNCTION: RALLYTROPHY 0x40b170
// SYMBOL: _$E23
void Anchor40b170();

// FUNCTION: RALLYTROPHY 0x40b190
// SYMBOL: _$E25
void Anchor40b190();

HudVec2 DAT_005082d0[32] = {
    HudVec2(0.0f, 0.0f),
    HudVec2(0.25f, 0.0f),
    HudVec2(0.5f, 0.0f),
    HudVec2(0.75f, 0.0f),
    HudVec2(0.0f, 0.25f),
    HudVec2(0.25f, 0.25f),
    HudVec2(0.5f, 0.25f),
    HudVec2(0.75f, 0.25f),
    HudVec2(0.0f, 0.5f),
    HudVec2(0.25f, 0.5f),
    HudVec2(0.5f, 0.5f),
    HudVec2(0.75f, 0.5f),
    HudVec2(0.0f, 0.75f),
    HudVec2(0.25f, 0.75f),
    HudVec2(0.0f, 0.0f),
    HudVec2(0.0f, 0.0f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f)
};

// FUNCTION: RALLYTROPHY 0x40b1c0
// SYMBOL: _$E28
void Anchor40b1c0();

// FUNCTION: RALLYTROPHY 0x40b450
// SYMBOL: _$E30
void Anchor40b450();

// FUNCTION: RALLYTROPHY 0x40b480
U40B480::~U40B480()
{
    int i = 0;
    do {
        if (slot[i] != -1) DAT_0056b0b0->ReleaseSpeech(slot[i]);
        i++;
    } while (i < 4);
}

// FUNCTION: RALLYTROPHY 0x40b4e0
U40B4E0::U40B4E0()
{
    for (int i=0;i<4;i++) e4[i].v=-1;
    Init();
}
