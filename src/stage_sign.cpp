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

#if 0 // 2026-12-19 (iteration 274): Step's sphere is the SceneSphere (centre + radius; its ScenePoint keeps the EH state). Old line:
struct USph { float x, y, z, r; USph() {} ~USph() {} };
#endif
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

// 2026-12-19 (iteration 272): SetFi is unused (U40A850Prop::Fn adds gravity with `c->force += g`). Old line:
#if 0
inline void SetFi(float* f, int x, float y, int z) { *(int*)&f[0] = x; f[1] = y; *(int*)&f[2] = z; }
#endif

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22


// Shared free list (vector at +0), reserved to 0x200 entries on first use; ctor 0x40b0f0.
// Compiler-generated $E initialiser, atexit registration and guarded destructor.
#if 0 // 2026-12-19 (iteration 274): the shared query is the TriCollector (include/unk_40a850.h). Old line:
U40A850Query U40A850Pool::Shared;
#endif
TriCollector SharedTriCollector::Shared;

// FUNCTION: RALLYTROPHY 0x40b0f0
// SYMBOL: ??0TriCollector@@QAE@XZ
// 2026-12-19 (iteration 274): TriCollector's inline constructor (include/unk_418570.h), emitted out of line for $E19 above (was
// U40A850Query::U40A850Query in src/unk_40b0c0.cpp).

// Inline free helpers pin their stores at source position (a flat store sinks below the EH-state store).
// 2026-12-15 (iteration 240): on U40A7B0Owner's ScenePoint / SceneTransform (were XformVec / XformMat of SceneXform). Old text:
#if 0
static inline void SetX0(XformVec& v) { v.v[0] = 0; }
static inline void SetZY(XformVec& v) { v.v[2] = 0; v.v[1] = 0; }
static inline void Diag(XformMat& m) { m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f; }
static inline void Rest(XformMat& m)
{
    m.m[0][3] = 0; m.m[0][2] = 0; m.m[0][1] = 0;
    m.m[1][3] = 0; m.m[1][2] = 0; m.m[1][0] = 0;
    m.m[2][3] = 0; m.m[2][1] = 0; m.m[2][0] = 0;
    m.m[3][2] = 0; m.m[3][1] = 0; m.m[3][0] = 0;
}
#endif
static inline void SetX0(Vec3& v) { v.x = 0; }
static inline void SetZY(Vec3& v) { v.z = 0; v.y = 0; }
static inline void Diag(SceneTransform& m) { m.m[0] = m.m[5] = m.m[10] = m.m[15] = 1.0f; }
static inline void Rest(SceneTransform& m)
{
    m.m[3] = 0; m.m[2] = 0; m.m[1] = 0;
    m.m[7] = 0; m.m[6] = 0; m.m[4] = 0;
    m.m[11] = 0; m.m[9] = 0; m.m[8] = 0;
    m.m[14] = 0; m.m[13] = 0; m.m[12] = 0;
}

// FUNCTION: RALLYTROPHY 0x40a680
// 2026-12-15 (iteration 240): was SceneXform::SceneXform (a view of this class; unk50 = m_target, m = mat).
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner::U40A7B0Owner()`,
// `m_target = 0;`, `unk4c = 0;`: commit bf7c959).
StageSign::StageSign()
{
    SetX0(pos);
    Diag(mat);
    SetZY(pos);
    body = 0;
    Rest(mat);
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
        float* boxA = &holderA->box.min.x;
        float* boxB = &holderB->box.min.x;
        if (!BoxesOverlap(boxA, boxB, a->local.m, b->local.m, &a->GetPosition().x, &b->GetPosition().x)) continue;
        car->hitsApplied = 1;
        // 2026-12-19 (iteration 272): FUN_0041d7d0 is CarBody::CollideWith (previous line `if (it->flag48 == 0 && a->FUN_0041d7d0(b, 1)) {`: commit 3ac94a9).
        if (it->ghosted != 0 || !a->CollideWith(b, 1)) continue;
        hits++;
        // 2026-12-19 (iteration 274): Car::stageRef.hits (previous line `car->stageRef.unk14f4++;`: commit 893319e).
        // 2026-12-25 (iteration 355): CountHit: with the member written here the force sums below have the other operand order (6 bytes). Previous line: commit 97095b5e.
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
#if 0 // 2026-12-19 (iteration 274): the box is the holder's SceneBounds (U40A850Box retired, include/unk_40a850.h). Old lines:
        U40A850Box* bx = (U40A850Box*)a->attach;
        float* m = a->local.m;
        Vec3 lo = *(Vec3*)bx->lo;
        Vec3 hi = *(Vec3*)bx->hi;
#endif
#if 0 // 2026-12-20 (iteration 282): the body matrix as its SceneTransform (rows through SceneTransform::Row; bytes identical). Old line (f3876b9):
        float* m = a->local.m;
#endif
        ColHolder* bx = a->GetAttach();
        SceneTransform& m = a->local;
        Vec3 lo = bx->box.min;
        Vec3 hi = bx->box.max;
        lo.x -= 0.1f; lo.y -= 0.1f; lo.z -= 0.1f;
        hi.x += 0.1f; hi.y += 0.1f; hi.z += 0.1f;
#if 0 // 2026-12-20 (iteration 282): the box axes are the matrix rows 0 / 1 / 2 (SceneTransform::Row). Old lines (f3876b9):
        Vec3 ax = *(Vec3*)m;
        Vec3 ay = *(Vec3*)(m + 4);
        Vec3 az = *(Vec3*)(m + 8);
#endif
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
#if 0 // 2026-12-20 (iteration 282): m is the SceneTransform. Old line (f3876b9):
        XformT(&mn.x, &lo.x, m, &a->position.x);
#endif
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
#if 0 // 2026-12-17 (iteration 256, math-level sweep): sqrtf (one inline level) 1657 -> 1656 differing. Old line:
        float rad = (float)sqrt(rq);
#endif
        float rad = (float)sqrt((s.x * s.x) + s.z * s.z + s.y * s.y);
        s += mn;
#if 0 // 2026-12-19 (iteration 274): the query is the TriCollector, the sphere the SceneSphere, the call Stage::CollectNearPoint. Old lines:
        USph sp; sp.x = s.x; sp.y = s.y; sp.z = s.z; sp.r = rad;
        U40A850Pool::Shared.v.Erase(U40A850Pool::Shared.v.begin(), U40A850Pool::Shared.v.end());
        U40A850Stage* st = (U40A850Stage*)stage; // the Stage through the 0x4114c0 view (U40A850Query / USph, include/shared_tri_collector.h)
        U40A850Pool::Shared.sphere = &sp;
        U40A850Pool::Shared.maxX = mx.x;
        U40A850Pool::Shared.minY = mn.y;
        U40A850Pool::Shared.minZ = mn.z;
        U40A850Pool::Shared.mode = 0x11;
        U40A850Pool::Shared.minX = mn.x;
        U40A850Pool::Shared.maxY = mx.y;
        U40A850Pool::Shared.maxZ = mx.z;
        st->Collect(&U40A850Pool::Shared, &sp.x);
#endif
        SceneSphere sp; sp.center = s; sp.radius = rad;
        // 2026-12-23 (iteration 324): TriCollector::Reset (was hits.Erase(begin, end) here and the limit store after SetSphere). Previous lines: commit 56a4a7e1.
        SharedTriCollector::Shared.Reset();
        Stage* st = stage;
#if 0 // 2026-12-22 (iteration 292): the box corners stored mn[0..2] then mx[0..2] (the original's store order: --resolve --hidden
      // showed mn[0] / mx[0] swapped). Old lines (ed21027):
        U40A850Pool::Shared.sphere = &sp;
        U40A850Pool::Shared.mx[0] = mx.x;
        U40A850Pool::Shared.mn[1] = mn.y;
        U40A850Pool::Shared.mn[2] = mn.z;
        U40A850Pool::Shared.limit = 0x11;
        U40A850Pool::Shared.mn[0] = mn.x;
        U40A850Pool::Shared.mx[1] = mx.y;
        U40A850Pool::Shared.mx[2] = mx.z;
#endif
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
#if 0 // 2026-12-19 (iteration 272): the gravity add is the Vec3 operator+= (VC6 folds the zero x / z terms to the original's int self-copies). Old line:
        SetFi(&c->force.x, *(int*)&c->force.x, c->force.y + g.y, *(int*)&c->force.z);
#endif
        c->force += g;
        Vec3 dir = c->GetVelocity();
        float speedSq = dir.SquaredLength();
        if (speedSq > 0.1f) {
            dir *= 1.0f / dir.Length(); // 2026-12-24 (iteration 335): the member operator (was the free helper Scale).
#if 0 // 2026-12-19 (iteration 273): k is StageSign::drag. Old line:
            ScenePoint r = dir * -(speedSq * k); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
#endif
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


