// StageSign and the prop-vs-cars physics step (0x40a640..0x40a850, pair 0x40b090), with small helpers 0x40a7b0-0x40b4e0.
#include "stage.h"        // Stage (StageSign::Step calls Stage::CollectNearPoint 0x4114c0)
#include <string>
#include <vector>
#include <windows.h>
#include "rallytrophy.h"
#include "race.h"
#include "car.h"   // Car (StageSign::Step reads car->body / stageRef)
#include "bink_video.h"
#include "stage_sign.h"
#include "col_model.h"   // ColHolder (the body box is its SceneBounds)
#include "scene_object.h"
#include "hud_layout.h"
#include "shared_tri_collector_query.h"
// Prop-vs-cars physics step (0x40a850).
#include "shared_tri_collector.h"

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

// Moves one coordinate of the lower or upper corner by the edge component e, by e's sign bit (per field: the references give
// the original's order of the edge scaling).
static inline void ExtendAxis(const float& e, float& mn, float& mx)
{
    if (*(const unsigned int*)&e & 0x80000000) mn += e; else mx += e;
}

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22

// Shared free list (vector at +0), reserved to 0x200 entries on first use; ctor 0x40b0f0.
// Compiler-generated $E initialiser, atexit registration and guarded destructor.
TriCollector SharedTriCollector::Shared;

// FUNCTION: RALLYTROPHY 0x40b0f0
// SYMBOL: ??0TriCollector@@QAE@XZ
// TriCollector's inline constructor, emitted out of line for $E19 above.

// Inline free helpers pin their stores at source position (a flat store sinks below the EH-state store).

// FUNCTION: RALLYTROPHY 0x40a680
StageSign::StageSign()
{
    body = 0;
    pos.x = pos.y = pos.z = 0;
    mat.SetIdentity();
    drag = 0;
    SharedTriCollector::Shared.hits.reserve(0x200);
}

// FUNCTION: RALLYTROPHY 0x40a7b0
StageSign::~StageSign()
{
    if (body) delete body;
}

// FUNCTION: RALLYTROPHY 0x40a7f0
// Position copy is an inline Vec3 operator= (x, y, z stores) and the matrix copy is an element loop over m[16].
// History: analysis/history/unk_40a7b0.md
void StageSign::Sync()
{
    body->position = pos;
    for (int i = 0; i < 16; i++) body->local.m[i] = mat.m[i];
    body->Reset();
    active = 0;
    m_60 = 0;
    time = 0;
}

// FUNCTION: RALLYTROPHY 0x40a830
// Stage::SetRace 0x4112a0 passes its race and itself.
void StageSign::SetRace(RaceMode* race, Stage* stage)
{
    this->race = race;
    this->stage = stage;
}

// The race's player by index (StageSign::Step).
inline Player* PlayerAt(RaceMode* mode, int i) { return mode->m_players[i]; }

// FUNCTION: RALLYTROPHY 0x40a850
// One physics step of a knocked-over sign: contacts with the cars, then with the track triangles, gravity and air drag; it goes to sleep when it is
// slow or after 30 seconds.
// Two ties decide the bytes:
// (1) dir's y / z squares: `dir *= 1.0f / dir.Length()` is the member Vec3::operator*=, not a free scale function.
// (2) `fstp [g.y]` before the load of force.x: g is built with its y, so its EH mark stands between that store and the load; the
// mass is read through Mass() (read directly, g.y stays on the x87 stack). The 81-entry scheduling window has to end right
// after the load of force.x, see the fakematch line at `rad`. The spellings of s, distSq, b and the final tests count
// together: single ones of them changed back are not exact.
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
        float distSq = d.y * d.y + (d.z * d.z + d.x * d.x);
        if (distSq > 1000.0f) continue;
        // The holders are locals as in Car::CollideWithCar 0x458590.
        ColHolder* holderA = a->GetAttach();
        ColHolder* holderB = b->GetAttach();
        // The original keeps boxA in a stack slot of its own (frame 0xc4; 0xc0 with the two addresses written in the call).
        // fakematch: 2026-12-25 (iteration 363, untagged until now): boxA and boxB are read once each; without them 2080 bytes instead of 2098.
        float* boxA = &holderA->box.min.x;
        float* boxB = &holderB->box.min.x;
        if (!BoxesOverlap(boxA, boxB, a->local.m, b->local.m, &a->GetPosition().x, &b->GetPosition().x)) continue;
        car->hitsApplied = 1;
        if (it->ghosted != 0 || !a->CollideWith(b, 1)) continue;
        hits++;
        // CountHit: with the member written here the force sums below have the other operand order (6 bytes).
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
        s *= 0.5f;
        // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): one expression; the parentheses around x's square leave the entry.
        float rad = (float)sqrt((s.x * s.x) + s.z * s.z + s.y * s.y);
        s += mn;
        SceneSphere sp; sp.center = s; sp.radius = rad;
        SharedTriCollector::Shared.Reset();
        Stage* st = stage;
        SharedTriCollector::Shared.SetSphere(&sp);
        // Assigned here as in Car::CollectNearbyGeometry (through SetBox the second copy is an out-of-line call).
        SharedTriCollector::Shared.mn = mn;
        SharedTriCollector::Shared.mx = mx;
        st->CollectNearPoint(&SharedTriCollector::Shared, &sp);

        CarBody* c = body;
        c->SetTimeStep((float)dt * 0.001f);
        Vec3 g(0.0f, c->Mass() * -14.715f, 0.0f);
        c->force += g;
        Vec3 dir = c->GetVelocity();
        float speedSq = dir.SquaredLength();
        if (speedSq > 0.1f) {
            dir *= 1.0f / dir.Length();
            c->force += dir * -(speedSq * drag); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
        }
        c->Integrate();
        c->ResolveContacts(0, st);
        c->Integrate();
        if (c->Collide(&SharedTriCollector::Shared, 0)) {
            c->Respond(0, st, 1);
            c->Integrate();
        }
        c->IntegrateRotation();
        c->Damp(0.1f, 0.15f);
        float a1 = c->GetVelocity().x, a2 = c->GetVelocity().y;
        Vec3 b = c->GetAngularVelocity();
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
