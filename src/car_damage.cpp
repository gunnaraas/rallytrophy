// Car damage and contacts (0x459890-0x45ad0f). Map: analysis/range-459890.md section 1.
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include <math.h>
#include <string.h>
#include "car_particles.h"
#include "wheel_spray.h"
#include "car_damage.h"
#include <stdlib.h>

#include "float_to_int.h"
#include "debug_log.h"
#include "x87_xform.h"
static const float kHitScale = 1.0f / 30.0f;
// The mesh of a part (the body, the trunk and hood crash models).
inline MeshNode* PartMesh(ModelObject* part, int i) { return part->meshes.At(i); }

// Limits a factor to 0..1, comparing the bits as an integer (as ClampChannel in src/vid_image.cpp).
inline void Clamp01(float& x)
{
    if (*(int*)&x < 0) {
        x = 0.0f;
    } else if (*(int*)&x > 0x3f800000) {
        x = 1.0f;
    }
}
// Transforms the vector `in` by the 3x3 rows at `mat` and adds `trans` (body frame to world), as the inline
// matrix multiply of the original does (same macro as car_render.cpp).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
// The same multiply with the translation in the matrix itself (+0x30..0x38).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
// Inverts a rotation + translation matrix in place (inlined in the original).
static inline void InvertRigid(float* m)
{
    float x = m[0] * m[12];
    x = m[2] * m[14] + x;
    x = -(m[1] * m[13] + x);
    float y = m[4] * m[12];
    y = m[6] * m[14] + y;
    y = -(m[5] * m[13] + y);
    float z = m[8] * m[12];
    z = m[10] * m[14] + z;
    z = -(m[9] * m[13] + z);
    m[12] = x;
    m[13] = y;
    m[14] = z;
    float t = m[1];
    m[1] = m[4];
    m[4] = t;
    t = m[2];
    m[2] = m[8];
    m[8] = t;
    t = m[6];
    m[6] = m[9];
    m[9] = t;
}
inline float Brake(const Wheel& w) { return w.brakeDamage; }
inline float SteerDamage(const Wheel& w) { return w.steerDamage; }
inline void SetBrakeDamage(Wheel& w, float f) { w.brakeDamage = f; }
inline void SetSteerDamage(Wheel& w, float f) { w.steerDamage = f; }

// FUNCTION: RALLYTROPHY 0x459890
// Notes a contact of this step for ProcessContacts, at most 256: a = the point and b = the normal, both in the axes of the body,
// strength = the speed of the hit along the normal.
// The record vectors are assigned through the inline component-wise operator= of Vec3.
// History: analysis/history/car_damage.md
void Car::AddContact(Vec3* a, Vec3* b, float strength)
{
    if (contactCount < 0x100) {
        contacts[contactCount].strength = strength;
        contacts[contactCount].pos = *a;
        contacts[contactCount++].dir = *b;
    }
}

// FUNCTION: RALLYTROPHY 0x459910
// Turns the contacts collected in a step into dents of the body, trunk, hood and wheel meshes and into damage.
// Exact. What makes it match: `local` as a reference of its own in the trunk and hood blocks (110 bytes without it),
// `part->position` read directly (18 bytes differ through a reference) and one spelling for the four falloffs.
// History: analysis/history/car_damage.md
void Car::ProcessContacts()
{
    int i1, i2, i3, i4, i5, i6, i7, i8, i9;
    int w;
    if (contactCount == 0) {
        return;
    }
    if (g_race.damageEnabled == 0 || (replayMode != 2 && player->finished != 0)) {
        contactCount = 0;
        return;
    }
    // 1.00 logs here (0x4535b0).
    DEBUG_LOG("damagehits: %i", contactCount);
    float lo = damageSpeedMin;
    float inv = 1.0f / (damageSpeedMax - lo);
    ModelObject* body = this->body;
    Vec3 centre;
    X87XformT(&centre.x, &body->ownBounds.center.x, body->local.m, &body->position.x);

    // Per contact: counters and sounds, then its share of damageSpeedMin..damageSpeedMax (0..1) and the radii of the dent.
    for (i1 = 0; i1 < contactCount; i1++) {
        DamageContact* r = &contacts[i1];
        if (r->strength > 3.0f) {
            float s = (r->strength - 3.0f) * 0.05f;
            Clamp01(s);
            if (s > maxStrength) {
                maxStrength = s;
            }
        }
        if (r->strength > 15.0f) {
            hardHits++;
        }
        if (r->strength > 15.0f) {
            float f = kHitScale * r->strength * 127.0f;
            int vol = FloatToInt(f);
            if (vol > hardVolume) {
                if (vol > 0x7f) {
                    vol = 0x7f;
                } else if (vol < 0) {
                    vol = 0;
                }
                hardVolume = vol;
                hardCount++;
                hardPos = centre;
            }
        } else if (r->strength > 6.0f) {
            float f = kHitScale * r->strength * 127.0f;
            int vol = FloatToInt(f);
            if (vol > softVolume) {
                if (vol > 0x7f) {
                    vol = 0x7f;
                } else if (vol < 0) {
                    vol = 0;
                }
                softVolume = vol;
                softCount++;
                softPos = centre;
            }
        }
        float k = (r->strength - lo) * inv;
        Clamp01(k);
        contacts[i1].amount = k;
        contacts[i1].innerRadius = k * 0.2f;
        contacts[i1].outerRadius = k * 0.7f + 0.1f;
    }

    // dents in the body mesh
    // The mesh being dented, also for the trunk and the hood below.
    MeshNode* mesh = PartMesh(this->body, 0);
    for (i2 = 0; i2 < contactCount; i2++) {
        DamageContact* r = &contacts[i2];
        float fx = r->amount;
        float fy = r->innerRadius;
        float fz = r->outerRadius;
        mesh->Push(r->pos, fx, fy, fz);
        damageBody += fx * 0.005f;
        if ((rand() & 0xff) < 0x40) {
            damageGearbox += fx * 0.01f;
        }
    }
    Clamp01(damageBody);
    Clamp01(damageGearbox);

    // dents in the trunk and hood parts, in their own frame
    if (trunkCrash) {
        ModelObject* part = trunkCrash;
        SceneTransform inv2;
        mesh = PartMesh(part, 0);
        // fakematch: 2026-12-23 (iteration 328): `local` is read once; see the note above the function.
        const SceneTransform& local = part->local;
        inv2 = local;
        inv2.m[12] = part->position.x;
        inv2.m[13] = part->position.y;
        inv2.m[14] = part->position.z;
        InvertRigid(inv2.m);
        for (i3 = 0; i3 < contactCount; i3++) {
            DamageContact* r = &contacts[i3];
            Vec3 point;
            X87Xform(&point.x, &r->pos.x, inv2.m);
            float fx = r->amount;
            float fy = r->innerRadius;
            float fz = r->outerRadius;
            mesh->Push(point, fx, fy, fz);
        }
    }
    if (hoodCrash) {
        ModelObject* part = hoodCrash;
        SceneTransform inv2;
        mesh = PartMesh(part, 0);
        // fakematch: 2026-12-23 (iteration 328): `local` is read once; see the note above the function.
        const SceneTransform& local = part->local;
        inv2 = local;
        inv2.m[12] = part->position.x;
        inv2.m[13] = part->position.y;
        inv2.m[14] = part->position.z;
        InvertRigid(inv2.m);
        for (i4 = 0; i4 < contactCount; i4++) {
            DamageContact* r = &contacts[i4];
            Vec3 point;
            X87Xform(&point.x, &r->pos.x, inv2.m);
            float fx = r->amount;
            float fy = r->innerRadius;
            float fz = r->outerRadius;
            mesh->Push(point, fx, fy, fz);
        }
    }

    // Suspension (wheelDamage), brakes and steering of each wheel. A contact counts fully inside its inner radius and falls off smoothly
    // to 0 at the outer radius, here and in the two parts below. Braking wears the brakes a little on every call with a contact.
    // The steering is only damaged while the brake of the wheel is not fully broken.
    float extra = 0.0f;
    if (brake > 0.5f) {
        extra = brake * 0.0002f;
    }
    for (w = 0; w < 4; w++) {
        if (wheelDamage[w] < 1.0f) {
            Vec3 wp(spring[w].anchor);
            for (i5 = 0; i5 < contactCount; i5++) {
                DamageContact* r = &contacts[i5];
                Vec3 d(wp);
                d -= r->pos;
                float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
                float rad = r->outerRadius;
                float r2 = rad * rad;
                if (d2 < r2) {
                    float k = r->amount;
                    float g = r->innerRadius;
                    float g2 = g * g;
                    if (d2 > g2) {
                        float t = (r2 - d2) * (1.0f / (r2 - g2));
                        k = (3.0f - (t + t)) * r->amount * t * t;
                    }
                    wheelDamage[w] += k * 0.02f;
                }
            }
            if (wheelDamage[w] > 1.0f) {
                wheelDamage[w] = 1.0f;
            }
        }
        if (Brake(wheel[w]) < 1.0f) {
            float a = Brake(wheel[w]) + extra;
            Vec3 wp(wheel[w].position);
            float b = SteerDamage(wheel[w]);
            for (i6 = 0; i6 < contactCount; i6++) {
                DamageContact* r = &contacts[i6];
                Vec3 d(wp);
                d -= r->pos;
                float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
                float rad = r->outerRadius * 1.5f;
                float r2 = rad * rad;
                if (d2 < r2) {
                    float g = r->innerRadius;
                    float g2 = g * g;
                    float k = r->amount;
                    if (d2 > g2) {
                        float t = (r2 - d2) * (1.0f / (r2 - g2));
                        k = (3.0f - (t + t)) * r->amount * t * t;
                    }
                    if ((rand() & 0x7f) < 0x28) {
                        b += k * 0.03f;
                    }
                    if ((rand() & 0x7f) < 0x32) {
                        a += k * 0.02f;
                    }
                }
            }
            Clamp01(b);
            Clamp01(a);
            SetBrakeDamage(wheel[w], a);
            SetSteerDamage(wheel[w], b);
        }
    }

    // engine: contacts near the middle of the front, 0.25 m behind the end of the body's box
    if (damageEngine < 1.0f) {
        Vec3 p;
        p.x = body->ownBounds.center.x;
        p.y = 0.0f;
        p.z = body->ownBounds.max.z - 0.25f;
        float acc = damageEngine;
        for (i7 = 0; i7 < contactCount; i7++) {
            DamageContact* r = &contacts[i7];
            Vec3 d(p);
            d -= r->pos;
            float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
            float rad = r->outerRadius;
            float r2 = rad * rad;
            if (d2 < r2) {
                float g = r->innerRadius;
                float g2 = g * g;
                float k = r->amount;
                if (d2 > g2) {
                    float t = (r2 - d2) * (1.0f / (r2 - g2));
                    k = (3.0f - (t + t)) * r->amount * t * t;
                }
                if ((rand() & 0x7f) < 0x23) {
                    acc += k * 0.03f;
                }
            }
        }
        damageEngine = acc;
        Clamp01(damageEngine);
    }
    // driveshaft: contacts near the middle line of the underside, over the whole length of the car (z is not used)
    if (damageDriveshaft < 1.0f) {
        float acc = damageDriveshaft;
        for (i8 = 0; i8 < contactCount; i8++) {
            DamageContact* r = &contacts[i8];
            // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference; r->pos.x and r->pos.y give 12 differing bytes.
            const Vec3& p = r->pos;
            float dx = p.x;
            float dy = p.y - body->ownBounds.min.y;
            float d2 = dx * dx + dy * dy;
            float rad = r->outerRadius;
            float r2 = rad * rad;
            if (d2 < r2) {
                float g = r->innerRadius;
                float g2 = g * g;
                float k = r->amount;
                if (d2 > g2) {
                    float t = (r2 - d2) * (1.0f / (r2 - g2));
                    k = (3.0f - (t + t)) * r->amount * t * t;
                }
                if ((rand() & 0x7f) < 0x40) {
                    acc += k * 0.03f;
                }
            }
        }
        damageDriveshaft = acc;
        Clamp01(damageDriveshaft);
    }
    ApplyWheelDamage(0);
    ApplyWheelDamage(1);
    ApplyWheelDamage(2);
    ApplyWheelDamage(3);

    // windows, and whether the hood and trunk come loose; dir points into the car, so a hit on the front has a negative z
    bool breakFront = false;
    bool breakBack = false;
    bool breakLeft = false;
    bool breakRight = false;
    for (i9 = 0; i9 < contactCount; i9++) {
        float s = contacts[i9].strength;
        if (s > 10.0f) {
            float px = s * contacts[i9].dir.x;
            float py = s * contacts[i9].dir.y;
            float pz = s * contacts[i9].dir.z;
            if (pz < -10.0f) {
                breakFront = true;
            } else if (pz > 10.0f) {
                breakBack = true;
            }
            if (px > 10.0f) {
                breakLeft = true;
            } else if (px < -10.0f) {
                breakRight = true;
            }
            if (s > 35.0f || fabs(py) > 20.0) {
                breakRight = true;
                breakLeft = true;
                breakBack = true;
                breakFront = true;
            }
        }
        if (s > 25.0f) {
            if (rand() & 1) {
                hoodLoose = 1;
            } else {
                trunkLoose = 1;
            }
        } else if (s > 15.0f) {
            if (s * contacts[i9].dir.z < -15.0f) {
                hoodLoose = 1;
            }
            if (s * contacts[i9].dir.z > 15.0f) {
                trunkLoose = 1;
            }
        }
    }
    if (breakFront) {
        this->windowFront.broken = 1;
    }
    if (breakBack) {
        this->windowBack.broken = 1;
    }
    if (breakLeft) {
        this->windowLeft.broken = 1;
    }
    if (breakRight) {
        this->windowRight.broken = 1;
    }
    windowPos = centre;
    if (breakFront) {
        Texture** t = this->windowFront.target;
        if (t) {
            Texture* value = this->windowFront.damaged;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
            if (windowsMaterial) {
                windowsMaterial->effect = 0x11;
            }
        }
    }
    if (breakBack) {
        Texture** t = this->windowBack.target;
        if (t) {
            Texture* value = this->windowBack.damaged;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
        }
    }
    if (breakLeft) {
        Texture** t = this->windowLeft.target;
        if (t) {
            Texture* value = this->windowLeft.damaged;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
        }
    }
    if (breakRight) {
        Texture** t = this->windowRight.target;
        if (t) {
            // Unlike the other three this window counts as newly broken at every hard hit.
            Texture* value = this->windowRight.damaged;
            *t = value;
            if (value) {
                windowBreaks++;
            }
            *t = value;
        }
    }
    contactCount = 0;
}

// FUNCTION: RALLYTROPHY 0x45a7a0
// Weakens the spring of wheel n by its damage: the spring constant by up to 45 %, the two damper rates by up to 96 %.
void Car::ApplyWheelDamage(int n)
{
    float base, b, c;
    if (n < 2) {
        base = frontConst[setup[2]];
        b = frontBump[setup[2]];
        c = frontRebound[setup[2]];
    } else {
        base = rearConst[setup[2]];
        b = rearBump[setup[2]];
        c = rearRebound[setup[2]];
    }
    float d = wheelDamage[n];
    spring[n].springConst = (1.0f - d * 0.45f) * base;
    float k = 1.0f - d * 0.96f;
    spring[n].bump = k * b;
    spring[n].rebound = k * c;
}

// FUNCTION: RALLYTROPHY 0x45a850
void Car::RepairAll()
{
    RepairBody();
    RepairGearbox();
    RepairEngine();
    RepairDriveshaft();
    ResetBrakeDamage();
    ResetWheelDamage();
    ResetSteeringDamage();
    wrecked = 0;
}

// FUNCTION: RALLYTROPHY 0x45a890
// Takes the dents out of the body, hood and trunk and makes windows and lamps intact.
void Car::RepairBody()
{
    damageBody = 0;
    body->meshes.At(0)->Repair();
    if (trunkCrash) {
        trunkCrash->meshes.At(0)->Repair();
    }
    if (hoodCrash) {
        hoodCrash->meshes.At(0)->Repair();
    }
    if (windowFront.target) {
        *windowFront.target = windowFront.intact;
    }
    if (windowsMaterial) {
        windowsMaterial->effect = 0;
    }
    if (windowBack.target) {
        *windowBack.target = windowBack.intact;
    }
    if (windowLeft.target) {
        *windowLeft.target = windowLeft.intact;
    }
    if (windowRight.target) {
        *windowRight.target = windowRight.intact;
    }
    windowFront.broken = 0;
    windowBack.broken = 0;
    windowLeft.broken = 0;
    windowRight.broken = 0;
    trunkLoose = 0;
    hoodLoose = 0;
    damageLatch[0] = 0;
    RebuildLights();
}

// FUNCTION: RALLYTROPHY 0x45a980
// Fastens all lamps and glow parts to the body again and makes the lamps intact (see AttachLights 0x4646c0).
// Volatile byte stores preserve the target's ordering before each target-pointer load.
void Car::RebuildLights()
{
    int i;
    MeshNode* mesh = body->meshes.At(0);
    // The original re-reads Car::body for every AttachTo call; VC6 keeps a plain member in a register across the
    // calls, so it is read through a reference.
    CarBody* const& attachBody = body;
    // fakematch: 2026-12-25 (iteration 359, untagged until now): the volatile stores of `broken` below; with plain stores 24 of 421 bytes differ.
    noFrontLight = 0;
    ModelObject** g = &glow[5];
    LightRec* l = lightFrontLeft;
    for (i = 0; i < 3; i++) {
        if (l->light) {
            l->light->AttachTo(attachBody);
            l->damage = mesh->Find(l->light->position);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->intact;
            }
        }
        if (l[3].light) {
            l[3].light->AttachTo(attachBody);
            l[3].damage = mesh->Find(l[3].light->position);
            *(volatile BYTE*)&l[3].broken = 0;
            Texture** t3 = l[3].target;
            if (t3) {
                *t3 = l[3].intact;
            }
        }
        if (g[-3]) {
            g[-3]->AttachTo(attachBody);
        }
        if (g[0]) {
            g[0]->AttachTo(attachBody);
        }
        g++;
        l++;
    }
    l = lightBrake;
    for (i = 0; i < 2; i++) {
        if (l->light) {
            l->light->AttachTo(attachBody);
            l->damage = mesh->Find(l->light->position);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->intact;
            }
        }
        if (l[-2].light) {
            l[-2].light->AttachTo(attachBody);
            l[-2].damage = mesh->Find(l[-2].light->position);
            l[-2].broken = 0;
        }
        if (l[2].light) {
            l[2].light->AttachTo(attachBody);
            l[2].damage = mesh->Find(l[2].light->position);
            l[2].broken = 0;
        }
        l++;
    }
    if (glow[0]) {
        glow[0]->AttachTo(attachBody);
    }
    if (glow[1]) {
        glow[1]->AttachTo(attachBody);
    }
}

// FUNCTION: RALLYTROPHY 0x45ab30
void Car::RepairGearbox()
{
    damageGearbox = 0;
    damageLatch[1] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab40
void Car::RepairEngine()
{
    damageEngine = 0;
    damageLatch[2] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab50
void Car::RepairDriveshaft()
{
    damageDriveshaft = 0;
    damageLatch[3] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab60
void Car::ResetBrakeDamage()
{
    for (int i = 0; i < 4; i++) {
        wheel[i].brakeDamage = 0;
    }
    damageLatch[4] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab90
void Car::ResetWheelDamage()
{
    for (int i = 0; i < 4; i++) {
        wheelDamage[i] = 0;
        ApplyWheelDamage(i);
    }
    damageLatch[5] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abc0
void Car::ResetSteeringDamage()
{
    for (int i = 0; i < 4; i++) {
        wheel[i].steerDamage = 0;
    }
    damageLatch[6] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abf0
// The brake damage of the car, 0..1: half the sum of the four wheels, so two broken brakes give 1. The next two do the same.
float Car::GetBrakeDamage()
{
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += wheel[i].brakeDamage;
    }
    sum *= 0.5f;
    int bits = *(int*)&sum;
    if (bits < 0) {
        return 0.0f;
    }
    if (bits > 0x3f800000) {
        return 1.0f;
    }
    return sum;
}

// FUNCTION: RALLYTROPHY 0x45ac40
float Car::GetWheelDamage()
{
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += wheelDamage[i];
    }
    sum *= 0.5f;
    int bits = *(int*)&sum;
    if (bits < 0) {
        return 0.0f;
    }
    if (bits > 0x3f800000) {
        return 1.0f;
    }
    return sum;
}

// FUNCTION: RALLYTROPHY 0x45ac90
float Car::GetSteeringDamage()
{
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += wheel[i].steerDamage;
    }
    sum *= 0.5f;
    int bits = *(int*)&sum;
    if (bits < 0) {
        return 0.0f;
    }
    if (bits > 0x3f800000) {
        return 1.0f;
    }
    return sum;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x45ace0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x45ad00
// SYMBOL: _$E22
