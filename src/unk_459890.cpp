// Car damage and contacts, first half (0x459890-0x45ad0f, stub 0x45ace0). Map: analysis/range-459890.md section 1.
// Work group W1: the contact append, ApplyWheel, the repair helpers and the damage getters. The Car members
// read their fields through CarDamageView (include/unk_459890.h); offsets from CarObject (unk_45e480.h).
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_46a8a0.h"
#include <math.h>
#include <string.h>
#include "unk_47c460.h"
#include "unk_477370.h"
#include "unk_459890.h"
#include <stdlib.h>

// ---- ProcessContacts draft: file-local types ----
// Car damage and contacts (0x459890-0x45ad0f). Map: analysis/range-459890.md section 1.
// Work group W2: ProcessContacts (0x459910). The Car fields are read through the raw view below.
// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in unk_479170.h).
#include "float_to_int.h"
#include "debug_log.h"
#include "x87_xform.h"
static const float kHitScale = 1.0f / 30.0f;
// 2026-12-15 (iteration 237): DentMesh is MeshModel (Dent = MeshModel::Push 0x4b9830, the same arguments) reached as the MeshNode of
// MeshList::At 0x4a6800 (DentMeshList); the owners' mesh lists are MeshList. Old text:
#if 0
struct DentMesh {
    void Dent(const float* point, float x, float y, float z); // 0x4b9830: x/y/z = the impulse (passed as a Vec3 by value)
};
struct DentMeshList {
    DentMesh* At(int index);           // 0x4a6800
};
#endif
// A scene object with a mesh list at +0x124 (the body, the hood and trunk parts).
#if 0 // 2026-12-15 (iteration 237): MeshList
    DentMeshList meshes;               // 0x124
#endif
// The Car body (Car+0x24).
// 2026-12-22 (iteration 311): retired: the body is a ModelObject (CarBody derives from it): f0a4 / f0b4 / centre were boundsA.a.y / b.z / c. Old text:
#if 0
struct HitBody {
    BYTE unk0[0x14];
    float pos[3];                      // 0x14
    float matrix[16];                  // 0x20
    BYTE unk60[0xa4 - 0x60];
    float f0a4;                        // 0xa4
    BYTE unka8[0xb4 - 0xa8];
    float f0b4;                        // 0xb4
    Vec3 centre;                       // 0xb8 (2026-12-22, iteration 310: was float[3])
    BYTE unkc4[0x124 - 0xc4];
#if 0 // 2026-12-15 (iteration 237): MeshList
    DentMeshList meshes;               // 0x124
#endif
    MeshList meshes;                   // 0x124
    MeshNode* Mesh(int i) { return meshes.At(i); } // 2026-12-15 (iteration 237): was DentMesh*
};
#endif
// The hood and trunk crash models (Car+0x1f68 / 0x1f6c).
// 2026-12-19 (iteration 273): retired: the parts are the Car's ModelObjects (Car::hoodCrash / trunkCrash): position, local and meshes are
// SceneNode / ModelObject members (same bytes). Old text:
#if 0
struct HitPart {
    BYTE unk0[0x14];
    float pos[3];                      // 0x14
    float matrix[16];                  // 0x20
    BYTE unk60[0x124 - 0x60];
#if 0 // 2026-12-15 (iteration 237): MeshList
    DentMeshList meshes;               // 0x124
#endif
    MeshList meshes;                   // 0x124
    MeshNode* Mesh(int i) { return meshes.At(i); } // 2026-12-15 (iteration 237): was DentMesh*
};
#endif
// Component-wise copy constructor (like ScenePoint, no destructor): the copies and the record cursors then follow
// the original (cursor based on pos.z, x/z/y store order).
struct HitVec {
    HitVec() {}
    HitVec(const float* p) { x = p[0]; y = p[1]; z = p[2]; }
    HitVec(const Vec3& v) { x = v.x; y = v.y; z = v.z; }
    HitVec(const HitVec& o) { x = o.x; y = o.y; z = o.z; }
    float x, y, z;
    HitVec operator-(const HitVec& o) const
    {
        HitVec d;
        d.x = x - o.x;
        d.y = y - o.y;
        d.z = z - o.z;
        return d;
    }
};
struct HitRec {                        // 0x28 bytes
    float strength;                    // 0x00
    HitVec pos;                        // 0x04: local point
    HitVec dir;                        // 0x10
    float f1c;                         // 0x1c: factor 0..1
    float f20;                         // 0x20: factor * 0.2
    float f24;                         // 0x24: factor * 0.7 + 0.1
};
// Limits a factor to 0..1, comparing the bits as an integer (as ClampChannel in src/unk_4aaca0.cpp).
// 2026-12-22 (iteration 309): replaces the eight written-out clamps of ProcessContacts. Previous lines: commit ce65cf7e.
// The mesh of a part (the body, the trunk and hood crash models).
// 2026-12-22 (iteration 311): was HitBody::Mesh / HitPart::Mesh; all three reads go through it.
inline MeshNode* PartMesh(ModelObject* part, int i) { return part->meshes.At(i); }

inline void Clamp01(float& x)
{
    if (*(int*)&x < 0) {
        x = 0.0f;
    } else if (*(int*)&x > 0x3f800000) {
        x = 1.0f;
    }
}
    // 2026-12-22 (iteration 309): setters beside the getters, used at the end of ProcessContacts' wheel loop.
#if 0 // 2026-12-19 (iteration 273): the Car's crash models are ModelObjects (Car::hoodCrash / trunkCrash, include/unk_45e480.h). Old lines:
    HitPart* hood;                     // 0x1f68
    HitPart* trunk;                    // 0x1f6c
#endif
#if 0 // 2026-12-18 (iteration 265): phantom declaration (the function is Car::ApplyWheel 0x45a7a0; ProcessContacts calls it on this). Old line:
    void ApplyWheel(int n);            // 0x45a7a0
#endif
// Transforms the vector `in` by the 3x3 rows at `mat` and adds `trans` (body frame to world), as the inline
// matrix multiply of the original does (same macro as unk_469630.cpp).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
// The same multiply with the translation in the matrix itself (+0x30..0x38).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
// A 4x4 matrix with an empty destructor (the part matrices below get EH states).
// 2026-12-19 (iteration 273): retired: the part matrices are SceneTransform (the same empty ctor / dtor and EH states). Old text:
#if 0
class PartMatrix {
public:
    PartMatrix() {}
    ~PartMatrix() {}
    float m[16];
};
#endif
// Inverts a rotation + translation matrix in place (inlined in the original).
static inline void InvertRigid(float* m)
{
    // 2026-12-22 (iteration 308): the rows are read from m directly and the z translation from m[14] (was six named copies a0..a9 and a parameter; previous lines: commit a913c86d).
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
// 2026-12-23 (iteration 319): the ContactView / HitWheel / HitSpring / HitLamp / HitObject / HitPlayer / DentOwner views and the BODY_TRANSFORM /
// MATRIX_TRANSFORM macros are retired: ProcessContacts reads Car members and calls X87XformT / X87Xform (include/x87_xform.h). The comments
// above the removed lines are kept. Previous lines: commit 73a3db46.
// The records at Car+0x1c914 (declared as EmptyBlock<0x28> in the header).
inline float Brake(const Wheel& w) { return w.brakeDamage; }
inline float SteerDamage(const Wheel& w) { return w.steerDamage; }
inline void SetBrakeDamage(Wheel& w, float f) { w.brakeDamage = f; }
inline void SetSteerDamage(Wheel& w, float f) { w.steerDamage = f; }
inline HitRec* Records(Car* c) { return (HitRec*)c->contacts; }
// original: FUN_00459910

// FUNCTION: RALLYTROPHY 0x459890
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// The record vectors are assigned through the inline component-wise operator= (DmgVec3, unk_459890.h).
// History: analysis/history/unk_459890.md
void Car::AddContact(Vec3* a, Vec3* b, float strength)
{
    if (contactCount < 0x100) {
        ((DmgContact&)contacts[contactCount]).strength = strength;
        ((DmgContact&)contacts[contactCount]).a = *a;
        ((DmgContact&)contacts[contactCount++]).b = *b;
    }
}

// FUNCTION: RALLYTROPHY 0x459910
// Turns the contacts collected in a step into dents of the body, trunk, hood and wheel meshes and into damage.
// 2026-12-23 (iteration 328): EXACT (92 -> 0 of 3722; x87check 0 of 63). Previous lines: commit 3c7de961.
// Traced: loop 2's cursor (priority 97) was coloured before the trunk / hood `part` webs (priority 90 each). Colouring a part web takes ebx in its block and splits the
// pooled 0 and 1.0f, after which ebx is free of charge for the cursor. So a part web needs priority 98 or more: one more web in the part's block adds 10. `local` as a
// reference of its own gives 100 (ebx cost 900 -> 0), and with it the trunk's `test ebx,ebx` and the wheel loop's registers.
// The four falloffs are one spelling now (they had been tuned one by one). Computed: the place of f1c among the factors follows the number mod 4 of the record pointer's
// temporary (2673, 2828, 3367, 3592 with `local` alone, i.e. 1 0 3 0); all four orders of the original need 2 more temporaries before the wheel loop. `position` as a reference is what gives the
// original's order (found among 8 spellings tried for that shift; its two temporaries are inferred, not traced).
// History: analysis/history/unk_459890.md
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
    // 2026-12-23 (iteration 323): 1.00 logs here (0x4535b0).
    DEBUG_LOG("damagehits: %i", contactCount);
    float lo = damageSpeedMin;
    float inv = 1.0f / (damageSpeedMax - lo);
    ModelObject* body = this->body;
    Vec3 centre;
    X87XformT(&centre.x, &body->boundsA.c.x, body->local.m, &body->position.x);

    // statistics and strength scaling per record
    for (i1 = 0; i1 < contactCount; i1++) {
        HitRec* r = &Records(this)[i1];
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
        Records(this)[i1].f1c = k;
        Records(this)[i1].f20 = k * 0.2f;
        Records(this)[i1].f24 = k * 0.7f + 0.1f;
    }

    // dents in the body mesh
    // 2026-12-23 (iteration 319): the mesh being dented, also for the trunk and the hood below.
    MeshNode* mesh = PartMesh(this->body, 0); // 2026-12-15 (iteration 237): MeshModel::Push (was DentMesh* / Dent)
    for (i2 = 0; i2 < contactCount; i2++) {
        HitRec* r = &Records(this)[i2];
        float fx = r->f1c;
        float fy = r->f20;
        float fz = r->f24;
        mesh->Push(&r->pos.x, fx, fy, fz);
        damageBody += fx * 0.005f;
        if ((rand() & 0xff) < 0x40) {
            damageGearbox += fx * 0.01f;
        }
    }
    Clamp01(damageBody);
    Clamp01(damageGearbox);

    // dents in the trunk and hood parts, in their own frame
#if 0 // 2026-12-19 (iteration 273): the parts are ModelObjects, inv2 a SceneTransform copied from the part's local matrix (same bytes). Old lines:
    HitPart* part = trunkCrash;
    if (part) {
        PartMatrix inv2;
        MeshNode* pm = part->Mesh(0); // 2026-12-15 (iteration 237): was DentMesh*
        inv2 = *(PartMatrix*)part->matrix;
        *(int*)&inv2.m[12] = *(int*)&part->pos[0];
        *(int*)&inv2.m[13] = *(int*)&part->pos[1];
        InvertRigid(inv2.m, part->pos[2]);
#endif
    // 2026-12-22 (iteration 308): each block tests the member and has its own `part`; position copied as floats. Previous lines: commit a913c86d.
    if (trunkCrash) {
        ModelObject* part = trunkCrash;
        SceneTransform inv2;
        mesh = PartMesh(part, 0);
        // fakematch: 2026-12-23 (iteration 328): `local` is read once; see the note above the function.
        const SceneTransform& local = part->local;
        const Vec3& position = part->position;
        inv2 = local;
        inv2.m[12] = position.x;
        inv2.m[13] = position.y;
        inv2.m[14] = position.z;
        InvertRigid(inv2.m);
        for (i3 = 0; i3 < contactCount; i3++) {
            HitRec* r = &Records(this)[i3];
            Vec3 point;
            X87Xform(&point.x, &r->pos.x, inv2.m);
            float fx = r->f1c;
            float fy = r->f20;
            float fz = r->f24;
            mesh->Push(&point.x, fx, fy, fz);
        }
    }
#if 0 // 2026-12-19 (iteration 273): as the trunk block above. Old lines:
    if (part) {
        PartMatrix inv2;
        MeshNode* pm = part->Mesh(0); // 2026-12-15 (iteration 237): was DentMesh*
        inv2 = *(PartMatrix*)part->matrix;
        *(int*)&inv2.m[12] = *(int*)&part->pos[0];
        *(int*)&inv2.m[13] = *(int*)&part->pos[1];
        InvertRigid(inv2.m, part->pos[2]);
#endif
    if (hoodCrash) {
        ModelObject* part = hoodCrash;
        SceneTransform inv2;
        mesh = PartMesh(part, 0);
        // fakematch: 2026-12-23 (iteration 328): `local` is read once; see the note above the function.
        const SceneTransform& local = part->local;
        const Vec3& position = part->position;
        inv2 = local;
        inv2.m[12] = position.x;
        inv2.m[13] = position.y;
        inv2.m[14] = position.z;
        InvertRigid(inv2.m);
        for (i4 = 0; i4 < contactCount; i4++) {
            HitRec* r = &Records(this)[i4];
            Vec3 point;
            X87Xform(&point.x, &r->pos.x, inv2.m);
            float fx = r->f1c;
            float fy = r->f20;
            float fz = r->f24;
            mesh->Push(&point.x, fx, fy, fz);
        }
    }

    // wheel damage and brake/steering damage
    float extra = 0.0f;
    if (brake > 0.5f) {
        extra = brake * 0.0002f;
    }
    for (w = 0; w < 4; w++) {
        if (wheelDamage[w] < 1.0f) {
            HitVec wp(spring[w].anchor);
            for (i5 = 0; i5 < contactCount; i5++) {
                HitRec* r = &Records(this)[i5];
                HitVec d = wp - r->pos;
                float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
                float rad = r->f24;
                float r2 = rad * rad;
                if (d2 < r2) {
                    float k = r->f1c;
                    float g = r->f20;
                    float g2 = g * g;
                    if (d2 > g2) {
                        float t = (r2 - d2) * (1.0f / (r2 - g2));
                        k = (3.0f - (t + t)) * r->f1c * t * t;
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
            HitVec wp(wheel[w].position);
            float b = SteerDamage(wheel[w]);
            for (i6 = 0; i6 < contactCount; i6++) {
                HitRec* r = &Records(this)[i6];
                HitVec d = wp - r->pos;
                float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
                float rad = r->f24 * 1.5f;
                float r2 = rad * rad;
                if (d2 < r2) {
                    float g = r->f20;
                    float g2 = g * g;
                    float k = r->f1c;
                    if (d2 > g2) {
                        float t = (r2 - d2) * (1.0f / (r2 - g2));
                        k = (3.0f - (t + t)) * r->f1c * t * t;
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

    // front zone
    if (damageEngine < 1.0f) {
        HitVec p;
        p.x = body->boundsA.c.x;
        p.y = 0.0f;
        p.z = body->boundsA.b.z - 0.25f;
        float acc = damageEngine;
        for (i7 = 0; i7 < contactCount; i7++) {
            HitRec* r = &Records(this)[i7];
            HitVec d = p - r->pos;
            float d2 = d.x * d.x; d2 = d.z * d.z + d2; d2 = d.y * d.y + d2;
            float rad = r->f24;
            float r2 = rad * rad;
            if (d2 < r2) {
                float g = r->f20;
                float g2 = g * g;
                float k = r->f1c;
                if (d2 > g2) {
                    float t = (r2 - d2) * (1.0f / (r2 - g2));
                    k = (3.0f - (t + t)) * r->f1c * t * t;
                }
                if ((rand() & 0x7f) < 0x23) {
                    acc += k * 0.03f;
                }
            }
        }
        damageEngine = acc;
        Clamp01(damageEngine);
    }
    // rear zone
    if (damageDriveshaft < 1.0f) {
        float acc = damageDriveshaft;
        for (i8 = 0; i8 < contactCount; i8++) {
            HitRec* r = &Records(this)[i8];
            const HitVec& p = r->pos;
            float dx = p.x;
            float dy = p.y - body->boundsA.a.y;
            float d2 = dx * dx + dy * dy;
            float rad = r->f24;
            float r2 = rad * rad;
            if (d2 < r2) {
                float g = r->f20;
                float g2 = g * g;
                float k = r->f1c;
                if (d2 > g2) {
                    float t = (r2 - d2) * (1.0f / (r2 - g2));
                    k = (3.0f - (t + t)) * r->f1c * t * t;
                }
                if ((rand() & 0x7f) < 0x40) {
                    acc += k * 0.03f;
                }
            }
        }
        damageDriveshaft = acc;
        Clamp01(damageDriveshaft);
    }
    ApplyWheel(0);
    ApplyWheel(1);
    ApplyWheel(2);
    ApplyWheel(3);

    // lamps and windows
    bool lamp0 = false;
    bool lamp1 = false;
    bool lamp2 = false;
    bool lamp3 = false;
    for (i9 = 0; i9 < contactCount; i9++) {
        float s = Records(this)[i9].strength;
        if (s > 10.0f) {
            float px = s * Records(this)[i9].dir.x;
            float py = s * Records(this)[i9].dir.y;
            float pz = s * Records(this)[i9].dir.z;
            if (pz < -10.0f) {
                lamp0 = true;
            } else if (pz > 10.0f) {
                lamp1 = true;
            }
            if (px > 10.0f) {
                lamp2 = true;
            } else if (px < -10.0f) {
                lamp3 = true;
            }
            if (s > 35.0f || fabs(py) > 20.0) {
                lamp3 = true;
                lamp2 = true;
                lamp1 = true;
                lamp0 = true;
            }
        }
        if (s > 25.0f) {
            if (rand() & 1) {
                hoodLoose = 1;
            } else {
                trunkLoose = 1;
            }
        } else if (s > 15.0f) {
            if (s * Records(this)[i9].dir.z < -15.0f) {
                hoodLoose = 1;
            }
            if (s * Records(this)[i9].dir.z > 15.0f) {
                trunkLoose = 1;
            }
        }
    }
    if (lamp0) {
        this->lamp0.state = 1;
    }
    if (lamp1) {
        this->lamp1.state = 1;
    }
    if (lamp2) {
        this->lamp2.state = 1;
    }
    if (lamp3) {
        this->lamp3.state = 1;
    }
    windowPos = centre;
    if (lamp0) {
        Texture** t = this->lamp0.target;
        if (t) {
            Texture* value = this->lamp0.on;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
            if (windowsMaterial) {
                windowsMaterial->effect = 0x11;
            }
        }
    }
    if (lamp1) {
        Texture** t = this->lamp1.target;
        if (t) {
            Texture* value = this->lamp1.on;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
        }
    }
    if (lamp2) {
        Texture** t = this->lamp2.target;
        if (t) {
            Texture* value = this->lamp2.on;
            if (*t != value) {
                windowBreaks++;
            }
            *t = value;
        }
    }
    if (lamp3) {
        Texture** t = this->lamp3.target;
        if (t) {
            Texture* value = this->lamp3.on;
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ApplyWheel(int n)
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
    if (lamp0.target) {
        *lamp0.target = lamp0.off;
    }
    if (windowsMaterial) {
        windowsMaterial->effect = 0;
    }
    if (lamp1.target) {
        *lamp1.target = lamp1.off;
    }
    if (lamp2.target) {
        *lamp2.target = lamp2.off;
    }
    if (lamp3.target) {
        *lamp3.target = lamp3.off;
    }
    lamp0.state = 0;
    lamp1.state = 0;
    lamp2.state = 0;
    lamp3.state = 0;
    trunkLoose = 0;
    hoodLoose = 0;
    damageLatch[0] = 0;
    RebuildLights();
}

// FUNCTION: RALLYTROPHY 0x45a980
// Volatile byte stores preserve the target's ordering before each target-pointer load.
void Car::RebuildLights()
{
    int i;
    MeshNode* mesh = body->meshes.At(0);
    // (tag removed 2026-12-24, iteration 344: the volatile went in iteration 340, a reference to the member is left) 2026-12-15 (iteration 217): the original re-reads Car::body for every AttachTo call; VC6 keeps the plain member in a register
    // across the calls, so they read it through a volatile reference (the old CarDamageView's `bodyV` union member did the same).
    // fakematch (resolved 2026-12-24, iteration 340): a plain reference to Car::body is enough, the volatile is gone. Previous line: commit 2e8ec187.
    CarBody* const& attachBody = body;
    noFrontLight = 0;
    ModelObject** g = &glow[5];
    LightRec* l = lightFrontLeft;
    for (i = 0; i < 3; i++) {
        if (l->light) {
            l->light->AttachTo(attachBody);
            l->mesh = mesh->Find(&l->light->position.x);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->off;
            }
        }
        if (l[3].light) {
            l[3].light->AttachTo(attachBody);
            l[3].mesh = mesh->Find(&l[3].light->position.x);
            *(volatile BYTE*)&l[3].broken = 0;
            Texture** t3 = l[3].target;
            if (t3) {
                *t3 = l[3].off;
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
            l->mesh = mesh->Find(&l->light->position.x);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->off;
            }
        }
        if (l[-2].light) {
            l[-2].light->AttachTo(attachBody);
            l[-2].mesh = mesh->Find(&l[-2].light->position.x);
            l[-2].broken = 0;
        }
        if (l[2].light) {
            l[2].light->AttachTo(attachBody);
            l[2].mesh = mesh->Find(&l[2].light->position.x);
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

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x45ab30
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::RepairGearbox()
{
    damageGearbox = 0;
    damageLatch[1] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab40
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::RepairEngine()
{
    damageEngine = 0;
    damageLatch[2] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab50
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::RepairDriveshaft()
{
    damageDriveshaft = 0;
    damageLatch[3] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab60
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ResetBrakeDamage()
{
    for (int i = 0; i < 4; i++) {
        wheel[i].brakeDamage = 0;
    }
    damageLatch[4] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab90
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ResetWheelDamage()
{
    for (int i = 0; i < 4; i++) {
        wheelDamage[i] = 0;
        ApplyWheel(i);
    }
    damageLatch[5] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abc0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ResetSteeringDamage()
{
    for (int i = 0; i < 4; i++) {
        wheel[i].steerDamage = 0;
    }
    damageLatch[6] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abf0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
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
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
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

// FUNCTION: RALLYTROPHY 0x45ace0
// SYMBOL: _$E23
typedef void Generated_45ace0();

// FUNCTION: RALLYTROPHY 0x45ad00
// SYMBOL: _$E22
typedef void Generated_45ad00();
