// StageSign, a sign on the stage that cars can knock over, and its physics step.
#include "stage.h"        // Stage (StageSign::Step calls Stage::CollectNearSphere 0x4114c0)
#include <string>
#include <vector>
#include <windows.h>
#include "race.h"
#include "car.h"   // Car
#include "stage_sign.h"
#include "col_model.h"   // ColHolder: the body box is its SceneBounds
#include "scene_object.h"
#include "shared_tri_collector.h"
#include "x87_xform.h"

// Moves one coordinate of the lower or upper corner by the edge component e, chosen by e's sign bit.
// The parameters must be references for the match.
static inline void ExtendAxis(const float& e, float& mn, float& mx)
{
    if (*(const unsigned int*)&e & 0x80000000) mn += e; else mx += e;
}

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22

// The triangle collector that the physics steps share. Its hit list (at +0) is reserved to 0x200 entries by
// StageSign::StageSign; constructor 0x40b0f0.
TriCollector SharedTriCollector::Shared;

// FUNCTION: RALLYTROPHY 0x40b0f0
// SYMBOL: ??0TriCollector@@QAE@XZ
// The inline constructor of TriCollector, out of line for _$E19 above.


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
// History: analysis/history/unk_40a7b0.md
void StageSign::Reset()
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

inline Player* PlayerAt(RaceMode* mode, int i) { return mode->m_players[i]; }

// FUNCTION: RALLYTROPHY 0x40a850
// Runs one physics step of a sign; dt is in milliseconds. A contact with a car wakes it. An awake sign moves under
// gravity and air drag against the track triangles, and goes to sleep when it is slow or after 30 seconds.
// The spellings of `s`, `distSq`, `b` and the final tests, and the `CountHit` call, must stay for the match.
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
        // fakematch: 2026-12-25: boxA and boxB are read once each; without them 2080 bytes instead of 2098.
        float* boxA = &a->GetAttach()->box.min.x;
        float* boxB = &b->GetAttach()->box.min.x;
        if (!BoxesOverlap(boxA, boxB, a->local.m, b->local.m, &a->GetPosition().x, &b->GetPosition().x)) continue;
        car->hitCarOrSign = 1;
        if (it->ghosted != 0 || !a->CollideWith(b, 1)) continue;
        hits++;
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
        X87XformT(&mn.x, &lo.x, m.m, &a->GetPosition().x);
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
        // fakematch: 2026-12-24: the parentheses around x's square only are chosen for the bytes.
        float rad = (float)sqrt((s.x * s.x) + s.z * s.z + s.y * s.y);
        s += mn;
        SceneSphere sp; sp.center = s; sp.radius = rad;
        SharedTriCollector::Shared.Reset();
        Stage* st = stage;
        SharedTriCollector::Shared.SetSphere(&sp);
        SharedTriCollector::Shared.mn = mn;
        SharedTriCollector::Shared.mx = mx;
        st->CollectNearSphere(&SharedTriCollector::Shared, &sp);

        CarBody* c = body;
        c->SetTimeStep((float)dt * 0.001f);
        Vec3 g(0.0f, c->Mass() * -14.715f, 0.0f);
        c->force += g;
        Vec3 dir = c->GetVelocity();
        float speedSq = dir.SquaredLength();
        if (speedSq > 0.1f) {
            dir *= 1.0f / dir.Length();
            c->force += dir * -(speedSq * drag); // calls ScenePoint operator* at 0x40b0c0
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
