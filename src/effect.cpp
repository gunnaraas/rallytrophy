// Effect base class and the shared sprite tables (0x478be0-0x47916f).
// Formerly src/unk_478be0.cpp.
// Map: analysis/range-478870.md.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "effect_tables.h"
#include <math.h>

// Shared lookup tables, filled by Effect::InitTables on first use. The
// elements have an empty ctor/dtor, so each array gets a static initialiser.
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
static int s_tablesReady; // 0x563ec0
Vec2 EffectTables::sinCos[1024];
Vec2 EffectTables::uv8x8[64];
Vec2 EffectTables::uv4x4a[16];
Vec2 EffectTables::uv4x4b[16];
Vec2 EffectTables::uv2x2a[4];

Vec2 EffectTables::uv2x2b[4];

// FUNCTION: RALLYTROPHY 0x478e80
Effect::Effect()
{
    texture = 0;
    particles = 0;
    lightMask = 0; // 2026-12-15 (iteration 237): SceneNode::id (was Effect::unk8)
    InitTables();
}

// FUNCTION: RALLYTROPHY 0x478ee0
// SYMBOL: ??_GEffect@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x478f00
Effect::~Effect()
{
    Clear();
}

// FUNCTION: RALLYTROPHY 0x478f50
void Effect::InitTables()
{
    if (s_tablesReady) {
        return;
    }
    s_tablesReady = 1;
    int k, i, j;
    for (k = 0; k < 1024; k++) {
        Vec2* e = &EffectTables::sinCos[k];
        // 2026-12-24 (iteration 345): the angle in two steps reads the shared literals 0x4e1358 and 0x4e1ec8; kInv1024 and kTwoPi are gone. Previous lines: commit e4b59d99.
        float turn = k * 6.2831855f;
        float a = turn / 1024.0f;
        e->x = (float)cos(a);
        e->y = (float)sin(a);
    }
    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            EffectTables::uv8x8[i * 8 + j].x = j * 0.125f;
            EffectTables::uv8x8[i * 8 + j].y = i * 0.125f;
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            EffectTables::uv4x4a[i * 4 + j].x = j * 0.25f;
            EffectTables::uv4x4a[i * 4 + j].y = i * 0.25f;
            EffectTables::uv4x4b[i * 4 + j].x = j * 0.03125f;
            EffectTables::uv4x4b[i * 4 + j].y = i * 0.03125f;
        }
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            EffectTables::uv2x2a[i * 2 + j].x = j * 0.0625f;
            EffectTables::uv2x2a[i * 2 + j].y = i * 0.0625f;
            EffectTables::uv2x2b[i * 2 + j].x = j * 0.125f;
            EffectTables::uv2x2b[i * 2 + j].y = i * 0.125f;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4790e0
void Effect::Clear()
{
    Particle* p = particles;
    // 2026-12-15 (iteration 237): boundsA.a / .b are the particle box (Effect::boxMin / boxMax with the SceneNode base)
    ownBounds.min.x = ownBounds.min.y = ownBounds.min.z = 0.0f;
    ownBounds.max.x = ownBounds.max.y = ownBounds.max.z = 0.0f;
    particles = 0;
    if (p) {
        Particle* head = g_particlePool.head;
        Particle* next;
        do {
            next = p->next;
            p->next = head;
            head = p;
            p = next;
        } while (next);
        g_particlePool.head = head;
    }
}

// Static initialisers of the six tables: wrapper, EH vector constructor
// iterator, atexit registration and the guarded destructor.

// FUNCTION: RALLYTROPHY 0x478be0
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x478bf0
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x478c10
// SYMBOL: _$E27

// FUNCTION: RALLYTROPHY 0x478c20
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x478c50
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x478c60
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x478c80
// SYMBOL: _$E32

// FUNCTION: RALLYTROPHY 0x478c90
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x478cc0
// SYMBOL: _$E38

// FUNCTION: RALLYTROPHY 0x478cd0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x478cf0
// SYMBOL: _$E37

// FUNCTION: RALLYTROPHY 0x478d00
// SYMBOL: _$E36

// FUNCTION: RALLYTROPHY 0x478d30
// SYMBOL: _$E43

// FUNCTION: RALLYTROPHY 0x478d40
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x478d60
// SYMBOL: _$E42

// FUNCTION: RALLYTROPHY 0x478d70
// SYMBOL: _$E41

// FUNCTION: RALLYTROPHY 0x478da0
// SYMBOL: _$E48

// FUNCTION: RALLYTROPHY 0x478db0
// SYMBOL: _$E45

// FUNCTION: RALLYTROPHY 0x478dd0
// SYMBOL: _$E47

// FUNCTION: RALLYTROPHY 0x478de0
// SYMBOL: _$E46

// FUNCTION: RALLYTROPHY 0x478e10
// SYMBOL: _$E53

// FUNCTION: RALLYTROPHY 0x478e20
// SYMBOL: _$E50

// FUNCTION: RALLYTROPHY 0x478e40
// SYMBOL: _$E52

// FUNCTION: RALLYTROPHY 0x478e50
// SYMBOL: _$E51

// Module end: the STL header statics guard and its atexit registration.

// FUNCTION: RALLYTROPHY 0x479140
// SYMBOL: _$E60

// FUNCTION: RALLYTROPHY 0x479160
// SYMBOL: _$E59
