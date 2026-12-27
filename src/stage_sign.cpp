// 2026-12-14 (TU split, iteration 172): second TU of the split (0x40a640..0x40a850, pair 0x40b090): SceneXform::SceneXform, the owner-sync helpers and the prop-vs-cars physics step.
// Formerly src/unk_40a640.cpp.
// Small helpers 0x40a7b0-0x40b4e0 (owner sync, static float tables, slot release).
#include "stage.h"        // 2026-12-19 (iteration 274): the full Stage (StageSign::Step calls Stage::CollectNearPoint 0x4114c0)
#include <string>
#include <vector>
#include <windows.h>
#include "rallytrophy.h"
#include "race.h"
#include "car.h"   // 2026-12-19 (iteration 273): Car (StageSign::Step reads car->body / stageRef)
#include "bink_video.h"
#include "stage_sign.h"
#include "col_model.h"   // 2026-12-19 (iteration 274): ColHolder (the body box is its SceneBounds)
#include "scene_object.h"
#include "hud_layout.h"
#include "shared_tri_collector_query.h"
// Prop-vs-cars physics step (0x40a850).
#include "shared_tri_collector.h"

// 2026-12-23 (iteration 319): the UPod / UV3 / FUN_0040b0c0 stand-ins are retired (Step's vectors are Vec3, the call is Vec3::operator*).
// Previous lines: commit 73a3db46.

// Point times a 3x3 row-vector matrix (rows 0x10 apart) plus translation t, as hand-written x87 (inline assembler in the original).
inline void XformT(float* o, const float* p, const float* m, const float* t)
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

// 2026-12-22 (iteration 309): moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit (as Extend in
// src/unk_4581f0.cpp, but per field: the references give the original's order of the edge scaling).
static inline void ExtendAxis(const float& e, float& mn, float& mx)
{
    // 2026-12-23 (iteration 319): no bits / t copies (same bytes). Previous lines: commit 73a3db46.
    if (*(const unsigned int*)&e & 0x80000000) mn += e; else mx += e;
}

// Scales v by s (as in src/car_collision.cpp).
// 2026-12-24 (iteration 335): Scale() is retired, Step uses Vec3::operator*=. Previous lines: commit e8b2e06c.

// 2026-12-19 (iteration 272): SetFi is unused (U40A850Prop::Fn adds gravity with `c->force += g`).

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22


// Shared free list (vector at +0), reserved to 0x200 entries on first use; ctor 0x40b0f0.
// Compiler-generated $E initialiser, atexit registration and guarded destructor.
TriCollector SharedTriCollector::Shared;

// FUNCTION: RALLYTROPHY 0x40b0f0
// SYMBOL: ??0TriCollector@@QAE@XZ
// 2026-12-19 (iteration 274): TriCollector's inline constructor (include/unk_418570.h), emitted out of line for $E19 above (was
// U40A850Query::U40A850Query in src/unk_40b0c0.cpp).

// Inline free helpers pin their stores at source position (a flat store sinks below the EH-state store).
// 2026-12-15 (iteration 240): on U40A7B0Owner's ScenePoint / SceneTransform (were XformVec / XformMat of SceneXform).
// 2026-12-25 (iteration 361): SetX0 / SetZY / Diag / Rest is gone, the constructor clears pos and calls SceneTransform::SetIdentity (same bytes). Previous lines: commit a957b479.

// FUNCTION: RALLYTROPHY 0x40a680
// 2026-12-15 (iteration 240): was SceneXform::SceneXform (a view of this class; unk50 = m_target, m = mat).
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner::U40A7B0Owner()`,
// `m_target = 0;`, `unk4c = 0;`: commit bf7c959).
StageSign::StageSign()
{
    body = 0;
    pos.x = pos.y = pos.z = 0;
    mat.SetIdentity();
    drag = 0;
    // 2026-12-19 (iteration 274): the shared query is the TriCollector (previous line `U40A850Pool::Shared.v.reserve(0x200);`: commit 893319e).
    SharedTriCollector::Shared.hits.reserve(0x200);
}


// FUNCTION: RALLYTROPHY 0x40a7b0
// 2026-12-19 (iteration 273): previous lines `U40A7B0Owner::~U40A7B0Owner()`, `if (m_target) delete m_target;`: commit bf7c959.
StageSign::~StageSign()
{
    if (body) delete body;
}

// FUNCTION: RALLYTROPHY 0x40a7f0
// Position copy is an inline Vec3 operator= (x, y, z stores) and the matrix copy is an element loop over m[16].
// History: analysis/history/unk_40a7b0.md
// 2026-12-19 (iteration 273): previous lines `void U40A7B0Owner::Sync()`, `m_target->position = pos;`, `... m_target->local.m[i] = mat.m[i];`,
// `m_target->Reset();`, `m_54 = 0;`, `m_64 = 0;`: commit bf7c959 (m_target = body, m_54 = active, m_64 = time).
void StageSign::Sync()
{
    // 2026-12-15 (iteration 240): the body is the CarBody (was U40A7B0Target: pos / mat / Refresh).
    body->position = pos;
    for (int i = 0; i < 16; i++) body->local.m[i] = mat.m[i];
    body->Reset();
    active = 0;
    m_60 = 0;
    time = 0;
}

// FUNCTION: RALLYTROPHY 0x40a830
// 2026-12-19 (iteration 273): Stage::SetRace 0x4112a0 passes its race and itself (previous lines `void U40A7B0Owner::Set58(int a, int b)`,
// `m_58 = a;`, `m_5c = b;`: commit bf7c959).
void StageSign::SetRace(RaceMode* race, Stage* stage)
{
    this->race = race;
    this->stage = stage;
}

// 2026-12-22 (iteration 310): the race's player by index (StageSign::Step).
inline Player* PlayerAt(RaceMode* mode, int i) { return mode->m_players[i]; }

// FUNCTION: RALLYTROPHY 0x40a850
// One physics step of a knocked-over sign: contacts with the cars, then with the track triangles, gravity and air drag; it goes to sleep when it is
// slow or after 30 seconds.
// 2026-12-24 (iteration 335): EXACT. Two ties, both from stand-ins of ours:
// (1) dir's y / z squares: `dir *= 1.0f / dir.Length()` is the member Vec3::operator*= (the rule at RainEffect::Update), not a free Scale(Vec3&, float).
// (2) `fstp [g.y]` before the load of force.x (traced): g is built with its y, so its EH mark stands between that store and the load; the mass is read
// through Mass() (read directly, g.y stays on the x87 stack). The 81-entry scheduling window has to end right after the load of force.x, see the
// fakematch line at `rq`. The spellings of s, distSq, b and the final tests count together: single ones of them changed back are not exact.
// History: analysis/history/stage_sign.md
void StageSign::Step(int dt)
{
    time += dt;
    int hits = 0;
    for (int i = 0; i < race->CountPlayers(); i++) {
        Player* it = PlayerAt(race, i);
        if (!race->IsPlayerActive(it)) continue;
        if (PlayerAt(race, i)->GetKind() == 3) continue;
        if (PlayerAt(race, i)->GetKind() == 2) continue;
        Car* car = it->GetCar();
        CarBody* a = body;
        CarBody* b = car->body;
        Vec3 d = a->GetPosition(); d -= b->GetPosition();
        // 2026-12-24 (iteration 335): one expression. Previous lines: commit e8b2e06c.
        float distSq = d.y * d.y + (d.z * d.z + d.x * d.x);
        if (distSq > 1000.0f) continue;
        // 2026-12-19 (iteration 274): the boxes are the holders' SceneBounds (previous line `if (FUN_004ad1d0((float*)a->attach + 1,
        // (float*)b->attach + 1, a->local.m, b->local.m, &a->position.x, &b->position.x)) {`: commit 893319e).
        // 2026-12-22 (iteration 310): the holders are locals as in Car::CollideWithCar 0x458590 (box pointer locals: see the note above Step).
        ColHolder* holderA = a->GetAttach();
        ColHolder* holderB = b->GetAttach();
        // 2026-12-23 (iteration 319, merge): the original keeps boxA in a stack slot of its own (frame 0xc4; 0xc0 with the two addresses written in the call).
        // fakematch: 2026-12-25 (iteration 363, untagged until now): boxA and boxB are read once each; without them 2080 bytes instead of 2098.
        float* boxA = &holderA->box.min.x;
        float* boxB = &holderB->box.min.x;
        if (!BoxesOverlap(boxA, boxB, a->local.m, b->local.m, &a->GetPosition().x, &b->GetPosition().x)) continue;
        car->hitsApplied = 1;
        // 2026-12-19 (iteration 272): FUN_0041d7d0 is CarBody::CollideWith (previous line `if (it->flag48 == 0 && a->FUN_0041d7d0(b, 1)) {`: commit 3ac94a9).
        if (it->ghosted != 0 || !a->CollideWith(b, 1)) continue;
        hits++;
        // 2026-12-19 (iteration 274): Car::stageRef.hits (previous line `car->stageRef.unk14f4++;`: commit 893319e).
        // 2026-12-25 (iteration 355): CountHit: with the member written here the force sums below have the other operand order (6 bytes). Previous line: commit de751bd2.
        car->CountHit();
    }
    if (hits) {
        active = 1;
        time = 0;
    }
    if (active) {
        CarBody* a = body;
        Vec3 v0 = a->GetVelocity();
        Vec3 w0 = a->GetAngularVelocity();
        ColHolder* bx = a->GetAttach();
        SceneTransform& m = a->local;
        Vec3 lo = bx->box.min;
        Vec3 hi = bx->box.max;
        lo.x -= 0.1f; lo.y -= 0.1f; lo.z -= 0.1f;
        hi.x += 0.1f; hi.y += 0.1f; hi.z += 0.1f;
        Vec3 ax = m.Row(0);
        Vec3 ay = m.Row(1);
        Vec3 az = m.Row(2);
        Vec3 mn, mx, s;
        ax.x *= hi.x - lo.x;
        ax.y *= hi.x - lo.x;
        ax.z *= hi.x - lo.x;
        ay[0] *= hi.y - lo.y;
        ay[1] *= hi.y - lo.y;
        ay[2] *= hi.y - lo.y;
        az[0] *= hi.z - lo.z;
        az[1] *= hi.z - lo.z;
        az[2] *= hi.z - lo.z;
        XformT(&mn.x, &lo.x, m.m, &a->GetPosition().x);
        mx = mn;
        ExtendAxis(ax.x, mn.x, mx.x);
        ExtendAxis(ax.y, mn.y, mx.y);
        ExtendAxis(ax.z, mn.z, mx.z);
        ExtendAxis(ay.x, mn.x, mx.x);
        ExtendAxis(ay.y, mn.y, mx.y);
        ExtendAxis(ay.z, mn.z, mx.z);
        ExtendAxis(az.x, mn.x, mx.x);
        ExtendAxis(az.y, mn.y, mx.y);
        ExtendAxis(az.z, mn.z, mx.z);
        s.x = mx.x - mn.x;
        s.y = mx.y - mn.y;
        s.z = mx.z - mn.z;
        // 2026-12-24 (iteration 335): was one line per member. Previous lines: commit e8b2e06c.
        s *= 0.5f;
        // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): one expression; the parentheses around x's square leave the entry. Previous lines: commit 4b5812f9.
        // Was: 2026-12-24 (iteration 335): x's square is a step of its own: it leaves one x87 copy entry, so that the scheduling window
        // ends between the load and the store of force.x below (comment above Step). Previous lines: commit e8b2e06c.
        float rad = (float)sqrt((s.x * s.x) + s.z * s.z + s.y * s.y);
        s += mn;
        SceneSphere sp; sp.center = s; sp.radius = rad;
        // 2026-12-23 (iteration 324): TriCollector::Reset (was hits.Erase(begin, end) here and the limit store after SetSphere). Previous lines: commit 56a4a7e1.
        SharedTriCollector::Shared.Reset();
        Stage* st = stage;
        // 2026-12-22 (iteration 308): the query's setters, limit first as in Car::CollectNearbyGeometry (same score). Previous lines: commit a913c86d.
        SharedTriCollector::Shared.SetSphere(&sp);
        // 2026-12-22 (iteration 310): assigned here as in Car::CollectNearbyGeometry (through SetBox the second copy is an out-of-line call). Previous line: commit f0aa4e88.
        SharedTriCollector::Shared.mn = mn;
        SharedTriCollector::Shared.mx = mx;
        st->CollectNearPoint(&SharedTriCollector::Shared, &sp);

        CarBody* c = body;
        c->SetTimeStep((float)dt * 0.001f);
        // 2026-12-24 (iteration 335): the gravity vector is built with its y (was zero, then g.y assigned). Previous lines: commit e8b2e06c.
        Vec3 g(0.0f, c->Mass() * -14.715f, 0.0f);
        c->force += g;
        Vec3 dir = c->GetVelocity();
        float speedSq = dir.SquaredLength();
        if (speedSq > 0.1f) {
            dir *= 1.0f / dir.Length(); // 2026-12-24 (iteration 335): the member operator (was the free helper Scale).
            c->force += dir * -(speedSq * drag); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
        }
        c->Integrate();
        // 2026-12-19 (iteration 272): FUN_0041fc60 is CarBody::ResolveContacts (previous line `c->FUN_0041fc60(0, st);`: commit 3ac94a9).
        c->ResolveContacts(0, st);
        c->Integrate();
        // 2026-12-19 (iteration 275): CarBody::Collide / Respond (previous lines `if (c->FUN_0041ca70(&U40A850Pool::Shared, 0)) {`,
        // `c->FUN_0041ef60(0, st, 1);`: commit 495f1c4).
        if (c->Collide(&SharedTriCollector::Shared, 0)) {
            c->Respond(0, st, 1);
            c->Integrate();
        }
        c->IntegrateRotation();
        c->Damp(0.1f, 0.15f);
        float a1 = c->GetVelocity().x, a2 = c->GetVelocity().y;
        // 2026-12-23 (iteration 319): b / dv / dw are Vec3 (same bytes). Previous lines: commit 73a3db46.
        Vec3 b = c->GetAngularVelocity(); // 2026-12-24 (iteration 335): was copied per member. Previous lines: commit e8b2e06c.
        float a3 = c->GetVelocity().z;
        Vec3 dv; dv.x = a1 - v0.x; dv.y = a2 - v0.y; dv.z = a3 - v0.z;
        Vec3 dw; dw.x = b.x - w0.x; dw.y = b.y - w0.y; dw.z = b.z - w0.z;
        if (a1 * a1 + a2 * a2 + a3 * a3 < 0.001f && b.SquaredLength() < 0.001f &&
            dv.SquaredLength() < 0.001f &&
            dw.SquaredLength() < 0.001f)
            active = 0;
        if (30000 < time)
            active = 0;
    }
}


