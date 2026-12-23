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
static const float kHitScale = 1.0f / 30.0f;
extern int DAT_0050145c;               // damage enabled (0 in modes without damage)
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
struct DentOwner {
    BYTE unk0[0x124];
#if 0 // 2026-12-15 (iteration 237): MeshList
    DentMeshList meshes;               // 0x124
#endif
    MeshList meshes;                   // 0x124
};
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
struct HitPlayer {
    BYTE unk0[0x30];
    int noDamage;                      // 0x30
};
// Component-wise copy constructor (like ScenePoint, no destructor): the copies and the record cursors then follow
// the original (cursor based on pos.z, x/z/y store order).
struct HitVec {
    HitVec() {}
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
struct HitWheel {                      // 0x330 bytes, from Car+0x28
    BYTE unk0[0x14];
    HitVec pos;                        // 0x14
    BYTE unk20[0x2a0 - 0x20];
    float brakeDamage;                 // 0x2a0
    float steerDamage;                 // 0x2a4
    BYTE unk2a8[0x330 - 0x2a8];
    float Brake() const { return brakeDamage; }
    float Steer() const { return steerDamage; }
    // 2026-12-22 (iteration 309): setters beside the getters, used at the end of ProcessContacts' wheel loop.
    void SetBrake(float f) { brakeDamage = f; }
    void SetSteer(float f) { steerDamage = f; }
};
struct HitSpring {                     // 0x34 bytes, from Car+0xce8
    HitVec pos;                      // 0x00
    BYTE unkc[0x34 - 0xc];
};
struct HitLamp {                       // 0x10 bytes, from Car+0x1bcf0
    int* target;                       // 0x00
    int off;                           // 0x04
    int on;                            // 0x08
    BYTE state;                        // 0x0c
    BYTE unkd[3];
};
struct HitObject {
    BYTE unk0[0x38];
    int state;                         // 0x38
};
struct ContactView {
    BYTE unk0[0x24];
    ModelObject* body;                     // 0x24
    HitWheel wheel[4];                 // 0x28
    HitSpring spring[4];               // 0xce8
    BYTE unkdb8[0x1080 - 0xdb8];
    float hitMin;                      // 0x1080
    float hitMax;                      // 0x1084
    BYTE unk1088[0x133c - 0x1088];
    float brake;                       // 0x133c
    BYTE unk1340[0x1f68 - 0x1340];
#if 0 // 2026-12-19 (iteration 273): the Car's crash models are ModelObjects (Car::hoodCrash / trunkCrash, include/unk_45e480.h). Old lines:
    HitPart* hood;                     // 0x1f68
    HitPart* trunk;                    // 0x1f6c
#endif
    ModelObject* hood;                 // 0x1f68
    ModelObject* trunk;                // 0x1f6c
    BYTE unk1f70[0x1bcf0 - 0x1f70];
    HitLamp lamp[4];                   // 0x1bcf0
    HitObject* lampObject;             // 0x1bd30
    BYTE unk1bd34[0x1becc - 0x1bd34];
    HitPlayer* player;                 // 0x1becc
    BYTE unk1bed0[0x1befc - 0x1bed0];
    int replayMode;                    // 0x1befc
    BYTE unk1bf00[0x1c730 - 0x1bf00];
    int hitA;                          // 0x1c730
    int hitB;                          // 0x1c734
    BYTE unk1c738[0x1c73c - 0x1c738];
    float wheelDamage[4];              // 0x1c73c
    float zone74c;                     // 0x1c74c
    float zone750;                     // 0x1c750
    float zone754;                     // 0x1c754
    float zone758;                     // 0x1c758
    BYTE unk1c75c[0x1c910 - 0x1c75c];
    float maxStrength;                 // 0x1c910
    HitRec rec[0x100];                 // 0x1c914
    int count;                         // 0x1f114
    BYTE unk1f118[0x1f2c0 - 0x1f118];
    int hardHits;                      // 0x1f2c0
    int breaks;                        // 0x1f2c4
    BYTE unk1f2c8[4];
    int hardCount;                     // 0x1f2cc
    int softCount;                     // 0x1f2d0
    float lastPos[3];                  // 0x1f2d4
    float hardPos[3];                  // 0x1f2e0
    int hardVolume;                    // 0x1f2ec
    float softPos[3];                  // 0x1f2f0
    int softVolume;                    // 0x1f2fc
#if 0 // 2026-12-18 (iteration 265): phantom declaration (the function is Car::ApplyWheel 0x45a7a0; ProcessContacts calls it on this). Old line:
    void ApplyWheel(int n);            // 0x45a7a0
#endif
};
#define CV_OFFSET(m) ((int)&((ContactView*)0)->m)
typedef char ContactView_check1[CV_OFFSET(lamp) == 0x1bcf0 ? 1 : -1];
typedef char ContactView_check2[CV_OFFSET(rec) == 0x1c914 ? 1 : -1];
typedef char ContactView_check3[CV_OFFSET(count) == 0x1f114 ? 1 : -1];
typedef char ContactView_check4[CV_OFFSET(softVolume) == 0x1f2fc ? 1 : -1];
typedef char ContactView_check5[CV_OFFSET(zone74c) == 0x1c74c ? 1 : -1];
typedef char ContactView_check6[CV_OFFSET(spring) == 0xce8 ? 1 : -1];
typedef char ContactView_check7[CV_OFFSET(hood) == 0x1f68 ? 1 : -1];
typedef char ContactView_check8[CV_OFFSET(brake) == 0x133c ? 1 : -1];
// Transforms the vector `in` by the 3x3 rows at `mat` and adds `trans` (body frame to world), as the inline
// matrix multiply of the original does (same macro as unk_469630.cpp).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define BODY_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
    __asm mov ebx, trans \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]
// The same multiply with the translation in the matrix itself (+0x30..0x38).
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define MATRIX_TRANSFORM() \
    __asm mov ecx, in \
    __asm mov edx, mat \
    __asm mov eax, out \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+48] \
    __asm fxch st(1) \
    __asm fadd dword ptr [edx+52] \
    __asm fxch st(2) \
    __asm fadd dword ptr [edx+56] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]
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
// original: FUN_00459910

// FUNCTION: RALLYTROPHY 0x459890
// The record vectors are assigned through the inline component-wise operator= (DmgVec3, unk_459890.h).
// History: analysis/history/unk_459890.md
void Car::AddContact(Vec3* a, Vec3* b, float strength)
{
    CarDamageView* v = (CarDamageView*)this;
    if (v->contactCount < 0x100) {
        v->contacts[v->contactCount].strength = strength;
        v->contacts[v->contactCount].a = *a;
        v->contacts[v->contactCount++].b = *b;
    }
}

// NONMATCHING: RALLYTROPHY 0x459910
// Tried 2026-11-01 re-pass: fixed x87 sum association (InvertRigid chained with m0*m12 via locals, d2 as dx,dz,dy chain, wheel k as chained temp) and spilled this via volatile sv for the trunk loop bound: 490->409 insns differ; all x87 arithmetic order now equals the original, left is allocation/spill drift and ~24 stack-slot shifts.
// Tried 2026-10-31: the float constants are already literals (values checked against the exe); what remains is stack/register allocation, the record cursor register and trunk/hood x87 order.
// 3695 vs 3722 bytes; logic complete (every branch, constant and call in the original is present). Delaying the
// recs pointer, separating both PartMatrix lifetimes, using volatile translation reads and a by-reference Z, and
// reusing the body pointer reduced objcmp's differing-byte count from 3070 to 2722. Open: register/stack allocation,
// loop scheduling, trunk/hood inverse x87 order, and wheel-loop cursors.
// Applies the buffered contact records (AddContact, 0x459890) to the damage state: impact statistics, dents in the
// body, trunk and hood meshes, the four zone/wheel damages, broken lamps and the shatter flags.
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("damagehits: %i", v->count) after the noDamage early-out (1.00 position): no byte changes (3715/3035), not kept.
// 2026-12-05 (asm->inline-helper sweep): BODY_TRANSFORM as X87XformT with direct arguments: 3035 -> 2814 bytes but 3715 -> 3712 size (orig 3722) and insdiff 431 -> 538; MATRIX_TRANSFORM as X87Xform: 431 -> 433. Not kept.
// 2026-12-08 steering cleanup: removed `ContactView* volatile sv = v;` (trunk loop bound reads v->count): 3715/3035 -> 3711/2810 differing, no loss.
// 2026-12-08: `(ContactView*)this` overlay kept: Car lacks typed members for ~120 KB of fields (ContactView mirrors them with offset checks), no typed form without declaring all of them.
// 2026-12-09 (iteration 98, structural method, ~60 compiles + 60-permutation sweep): insdiff --norm 426 -> 199 lines, 2810 -> 1740 differing, 3711 -> 3703 (orig 3722). Levers: dropped the `recs` pointer local (v->rec[i] indexing, also for the trunk/hood loops), At(0) for the body mesh through a fresh v->body read, f0a4 through a fresh v->body read, and the transform pointer declarations in mat, trans, centreP, in, out order (body slot now -0x48 as in the original). Calls audit: DentMeshList::At/DentMesh::Dent/ContactView::ApplyWheel are names only (same 0x4a6800/0x4b9830/0x45a7a0 targets). No effect: !count / cnt local / merged early-out, InvertRigid taking the pos pointer, copy-construct of PartMatrix, dy forms, reading body via local or v->body for the other uses. Left: centre-address CSE temp is at -0x4c in ours vs -0x98 (deepest) in the original, early-out zero in eax not ecx, trunk/hood PartMatrix copy loads hoisted above the rep movs, wheel loop spills.
// Merge review 2026-12-09: the agent's one-use `HitBody* b2 = v->body` temp (199 lines, 1740) is steering; merged the plain `v->body->meshes.At(0)` (203 lines, 1743 differing, 3703 bytes; base 426 / 2810 / 3711).
// 2026-12-09 (iteration 119, rung 3b, ~45 compiles): no kept change (base 203 insdiff lines, 3703/3722). Tried: volatile count (all uses: 463 lines; loop 1 only: 197 but moves the loop-entry load, steering); Rec() accessor/while-loop/shared i for the first-loop count load (no effect, VC6 hoists the int load over the float stores; the original keeps it after them); InvertRigid with a pos pointer or tz local, Pos()/Mat() accessors, stores inside the helper (fld tz stays hoisted above the rep movs, original loads it after the m12/m13 stores); trunk/hood loop `mat` declared first (fixes the loop-head lea order, net 0 lines); Clamp01 returning float (197, size 3715, but keeps values on the x87 stack unlike the original's in-place clamp), by-reference form (no change); SetDamage/DmgPair/HitWheel* hw/DentPart helpers for the brake/steer stores (original fld/fstp pair not reproduced, int copies stay; any extra inline helper flips the function to a 343-line state); i/r register swap in the dent loop (v->rec[i] spellings, loop-scoped i, one shared i: no effect). Lead: the original loads count/tz after stores and keeps the wheel cursor in edi with the counter on the stack, i.e. its stores go through pointers VC6 cannot disambiguate.
// 2026-12-13 (iteration 136, rung 3b, ~50 compiles): kept (natural spelling only, insdiff --norm 430 -> 401 lines, 1743 -> 1692 differing, 3703 -> 3708 of 3722): lamp loop reads through v->rec[i9] instead of an HitRec* (the second s*dir[2] is recomputed after the hitB store as in the original, fixes 0x45a60x hunk) and the loop-1 f1c/f20/f24 stores written through v->rec[i1] (count reload moves to the loop tail as in the original; loop 1 now exact). Tried, no gain: v->rec[i] spelling in loops 2-8 (worse, 509-547 lines), float-store forms for brake/steerDamage (a, b stay int copies; original is fld/fstp, also Clamp01 by reference and float* store: worse), tz via pointer in InvertRigid (391 lines but reloads tz three times, not the original), null-test spellings of trunk/hood (original test ebx,ebx, ours cmp ebx,ecx), loop shapes and call-site spellings of loop 2 (register swap i/ptr stays), lastPos copy variants. Left: trunk/hood tz load hoisted above rep movs, loop-2 i/ptr registers, wheel store fld/fstp, scratch-register rotation in the tail.
// 2026-12-14 (iteration 148, rung 3b, ~125 compiles): kept (natural), insdiff --norm 401 -> 241 lines, 1692 -> 364 differing, 3708 -> 3722 bytes (size now equal): HitVec gets a component-wise copy constructor and operator-, HitRec pos/dir typed HitVec, the wheel and front-zone distances as `HitVec d = wp - r->pos` (front point a HitVec p with p.y = 0: the original keeps p.x/p.z in the wp/local slot at -0x54/-0x4c and negates pos.y with fchs), rear zone reads the body local (original reads [ebp-0x48] in the loop), HitWheel::Brake()/Steer() accessors (fld brakeDamage before fadd extra, lever q), wheel-1 k = f1c read before g, and the k product spellings re-tuned per loop (local-count reactor flips them; each now follows the original's fmul order except the rear zone). Tried, no gain: memcpy for the part matrix copy, declaration orders of the transform pointers (24 permutations), rear-zone dy first (right cursor base but y loaded first), every rear k spelling (A/F/G/I each flip another loop). Left: rear-zone cursor base and f1c order, spring cursor in ebx (original edx) and b/a copied with mov instead of fld/fstp in the wheel loop, dent-loop i/cursor register swap, trunk/hood tz/pos loads hoisted above rep movs and cmp ebx,ecx null test.
// Merge review 2026-12-14 (iteration 148): the rear-zone k product was put back to `(3 - 2t) * t * t * f1c` (the agent's `k * f1c * t; k * t` re-associates the product without evidence: the rear zone's fmul order still differs; 364 -> 365 differing). The other two k rewrites keep the same association.
// 2026-12-14 (iteration 149, rung 3b, ~75 compiles): kept (natural), insdiff --norm 241 -> 215 lines, 365 -> 322 differing, 3722 bytes (size equal): rear zone reads pos through `const HitVec& p = r->pos` (cursor now based on pos.x, rear zone exact; a `float rad` first also moves the base but hoists the f24 load); wheel-2 k split as `(3 - 2t) * f1c; k = k * t * t` (same association, fmul order now right and the rear zone keeps its order); `wp` copied before `b` (reorder.py, -2 bytes); one `mesh` variable reused for the body, trunk and hood meshes (original shares their slot, -22 bytes); HitBody/HitPart::Mesh(i) inline accessor (gives the original's `mov eax,[esi+0x24]; lea ecx,[eax+0x124]`). Tried, no gain: dent-loop i/cursor spellings (reference, v->rec[i2] everywhere, pointer arithmetic, while loop), trunk/hood copy forms (float stores, m[14] store, HitVec row copy, memcpy, memcpy operator=, PartMatrix::M() result stores, LoadInverse helper with reference or pointer: pos/tz loads stay hoisted above rep movs; the m[14] store is forwarded, so VC6 tracks inv2 as scalars), `(part = v->trunk) != 0`, DentPart inline helper (233, k orders flip), Clamp01(float&) on zones (no change) or on a/b (316), d2 `+=` forms and r2/d2 declaration order (no slot change), HitWheel&/HitWheel*/float& dmg references in the wheel loop (240-261), SetDamage member/SetFloat/PassFloat on the brake/steer stores (int copies stay). Lead: `float b = PassFloat(v->wheel[w].Steer())` (nested inline float return) gives the original's fld/fstp for b and fixes the wheel-2 k copy register (eax/ecx/edx rotation, lever l), but shifts every later scratch register by one (308 lines); the stores also need fld/fstp (two fewer int temps: total shift 3 = none), and no store spelling produced them: they seem to follow the IV allocation (original keeps the wheelDamage cursor in ecx and the spring cursor in edx over the tail, ours the spring cursor in ebx). Left: dent-loop i/cursor registers (edi/ebx swapped), trunk/hood pos/tz loads hoisted above rep movs, `cmp ebx,ecx` trunk null test, wheel tail (IV registers, fld/fstp copies), slot order of the wheel-1 d2/r2 pair.
// Merge review 2026-12-14 (iteration 149): merged without the shared `mesh` variable for the body/trunk/hood meshes (a variable reused only to share the original's stack slot is steering while not exact); the trunk/hood keep their own `pm` locals: 365 -> 344 differing (322 with the reuse). The rear-zone `const HitVec& p` alias, the wheel-2 k split (same association), the b/wp order and the Mesh(i) accessors (every HitBody/HitPart mesh read) were kept.
// 2026-12-14 (iteration 182, read-only pass, 0 compiles): not retried; history already records ~300 compiles of this family (iterations 98-149). Remaining 344 bytes by insdiff --norm: loop-2 i/ptr register swap (orig i=edi, cursor=ebx), trunk/hood `test ebx,ebx` vs `cmp ebx,ecx` and tz load hoisted above rep movs, stack-slot/scratch rotation in the tail; all already listed as tried above.
// 2026-12-17 (iteration 252, ~16 compiles): no kept change (3722 / 344). Frame map of the first hunk: the original's [ebp-0x14] is the v spill (live to the hood loop) shared with the wheel-1 d2, the a/b clamp temps and the lamp-loop s (26 refs); ours puts v at -0x30 below the trunk/hood pm slot (-0x1c, which the original has at -0x24) and the wheel-1 r2. Tried without effect (all 344): renaming v (cv, car, view, c, self, me), `ContactView* const v`, a `ContactView& c` reference, wheel-1 d2/r2 names (dist2/dd/distSq x r2/radSq/rr: not a name tie); float stores for inv2.m[12]/m[13] (fld/fstp, 3734 bytes / 2998) and SceneTransform for PartMatrix (same bytes as PartMatrix). Not retried: the shared `mesh` variable for the body/trunk/hood meshes (322, rejected as steering at the iteration-149 merge).
// 2026-12-17 (iteration 254, ~35 compiles): no kept change (3722 / 344). Slot model measured with probes (/FAs frame symbols): locals are packed by counted references, highest first, each into the newest compatible slot. b (7: def, `+=` 2, clamp 3, final read) outranks the v/this spill (5: entry store + 4 reloads around the trunk/hood rep movs), so b opens a slot and v joins it; the original's v shares the a / wheel-1 d2 / lamp s slot, so it was ranked before b. Probes (not kept, code changes): b's clamp removed (b 4) or cut to one read (b 5, the tie goes to v) -> v joins a/s at -0x14 and lo moves to the original's -0x20; b 6 -> unchanged; a 4 -> v joins s/b; b 9 -> v joins a; a third PartMatrix block (v 7) -> v joins a/s. So the original's v had >= 7 counted refs (or b <= 5) with the same final instructions. Natural forms tried, v stays with b in all: wp before a, b before a, b from steerDamage / a from brakeDamage directly, Clamp01(float&) on b (b's def becomes the original's fld/fstp and d2/r2 move to the original's groups, but 3720 bytes / 1130), PassFloat on b (same as Clamp01&), SetDamage(Clamp01(a), Clamp01(b)) by value (kept on the x87 stack, 1795), SetDamage with the clamps inside (2372), a/b at function scope, trunk/hood through a DentPart inline helper (356), trunk/hood loops as guarded do-while / while / `!= 0` guard (identical or worse), the noDamage `||` split into two returns (not cross-jumped, 3735). Lead: the source of two more counted v-spill references (reloads that cross-jumping merges later?) - not found.
// 2026-12-17 (iteration 256, math-level sweep): fabsf(py): no change.
// 2026-12-18 (iteration 265, ~14 compiles): 3722 / 344 unchanged. Kept (same bytes): the four ApplyWheel calls on this (Car::ApplyWheel), the
// phantom ContactView::ApplyWheel declaration retired. Probes, not kept: `#define v ((ContactView*)this)` (350; using `this` directly gives
// the v spill no extra counted references, v stays at -0x30), Clamp01(float&) on b, on a and b, or on all six clamp sites (3720 / 1130: b's
// def becomes the original's fld/fstp, v moves to -0x2c), float& Clamp01 + SetDamage(const float&, const float&) (3725 / 1775), SetDamage(a, b)
// by value (3727 / 1774, frame unchanged), the two final stores swapped (3727 / 1768: v then joins a's slot group as in the original - the
// a/b 7:7 tie follows the order of their last references, see UpdateWheelContact's vNew/pNew in src/unk_45ad10.cpp - but the wheel IV
// rebases to the steerDamage store). Lead: a natural form in which b's last reference precedes a's while the stores stay brake, steer.
// 2026-12-18 (iteration 266, 3 compiles): 3722 / 344 unchanged, no kept change. HitWheel::SetDamage(const float& brake, const float& steer)
// alone (no Clamp01): 3725 / 1775, the same as with the float& clamps (the reference binding is evaluated b first, but the wheel IV rebases:
// the stores become [edi+0x284] / [edi+0x288]). Inspection of Clamp01(float&) on b and a (3720 / 1130, recorded in 265): the clamp block then
// reloads the spring IV into ebx before the clamps, the original the wheelDamage IV into ecx (`mov ecx,[ebp-0x38]`), and the final stores
// stay int copies (original fld/fstp) - the store form follows that IV choice, not the store spelling. The UpdateWheelContact lever of this
// iteration (walk increments in the for statement) has no counterpart here: the wheel loop's cursors are compiler IVs.
// 2026-12-19 (iteration 273, ~6 compiles): 3722 / 344 unchanged. Kept (same bytes, EH same structure): the trunk / hood parts are the Car's
// ModelObjects (ContactView::hood / trunk typed ModelObject*, as Car::hoodCrash / trunkCrash): `part->meshes.At(0)`, `inv2 = part->local` into a
// SceneTransform, position.x / .y / .z; the HitPart view and PartMatrix are in dated `#if 0` blocks. Probes, not kept: the body as CarBody
// (`v->body->meshes.At(0)` gives `mov ecx,[esi+0x24]; add ecx,0x124` where the original has HitBody::Mesh's `mov eax; lea ecx,[eax+0x124]`:
// 347; boundsA.a.y / b.z / c are the f0a4 / f0b4 / centre fields), float copies of position.x / .y into inv2.m[12] / m[13] on the real types
// (3734 / 2998, as recorded for PartMatrix). x87check --sym: only the two final brake / steer stores differ (int copies vs fld / fstp).
// 2026-12-22 (iteration 307, ~9 variants): 3722 / 344 unchanged. Scheduler trace of the trunk block: the position.z load has priority 130048
// (height 92), the rep movs 120832, so z is loaded first; the original has it after the copy and the x / y loads. No gain: r->f1c.. passed to
// Push directly (worse), one shared i, HitRec& in loop 2, `!= NULL` null tests (identical), inv2 declared at the top or a second part local (worse).
// 2026-12-22 (iteration 308, ~350 variants): 344 -> 178 differing (3722 B). Kept, all natural: `if (v->trunk) { ModelObject* part = v->trunk; ..`
// (own `part` per block; the shared one tested first loaded position ahead of the rep movs), the translation copied as three plain floats (the int
// puns are gone), InvertRigid without the six named copies, trans before mat, in / mat / out in the transform loops. The trunk / hood load order now
// equals the original's. Open: (1) loop 2: the cursor web (priority 97) has edi 800 against ebx 900 and takes edi; the original needs ebx cheaper,
// i.e. the zero web's remaining register and the ebx-only neighbours the other way round; (2) `cmp ebx,ecx` against `test ebx,ebx`: the zero is
// still pooled in ecx after the clamps; (3) v's spill slot (-0x30, original -0x14). No gain: clamp helpers on the zones, null-test spellings,
// `continue` in loops 2 / 5 and the wheel loop, the block as one inline helper (same bytes), memcpy for the matrix, row dot helpers.
// 2026-12-22 (iteration 309, ~270 variants): 178 -> 156 differing (3722 B). Kept, natural: Clamp01(float&) at all eight clamps, and
// HitWheel::SetBrake / SetSteer for the two final stores: b's load and both stores are now fld / fstp as in the original (either one alone: 965 / 178).
// The factor order in the rear zone's `(3.0f - (t + t)) * t * t * r->f1c` depends on the number of local symbols: merging any two of i1..i9 or
// sharing `part` gives 150 (not kept, no evidence for one of them). Open as before: loop 2's cursor in edi (800) instead of ebx (900), the pooled
// zero at `if (v->trunk)`, v's slot (-0x2c, original -0x14); new to the list: the spring cursor of the wheel loop takes ebx, original edx. No effect on
// them: declaration places, shared indexes / records, getter / setter forms. SetDamage(Clamp01(a), Clamp01(b)) rebases the wheel cursor (1605 or more).
// 2026-12-22 (iteration 310): 156 -> 150 differing: the body centre is a Vec3 read through body (no centreP local). Previous lines: commit 5acfd786.
// Traced: the hit loop's cursor costs edi 800 (the body web, weight 8) and ebx 900 (the pooled 0, weight 6, and the pooled 1.0f, weight 3),
// so it takes edi; the original has ebx. It needs a body web of weight 10 or more, or the two constants together 7 or less. In every probe
// that met this the trunk test (`test ebx,ebx`) and the wheel loop's spring cursor (edx) came right too, but none kept 3722 bytes.
// 2026-12-22 (iteration 311, ~70 variants): LEAD, 92 differing, not merged (a variable shared for its slot, rejected at the iteration-149 merge while inexact): one `mesh` variable for the body, trunk and hood meshes
// (`mesh = part->meshes.At(0);` instead of `MeshNode* pm`) now puts every stack slot right, v's and the lamp flags' too; only the ebx / edi cause above is left.
// Traced: the address of body->centre (spilled at [ebp-0x98]) is a second edi-only neighbour of the cursor, of weight 0 and so not counted. One more
// counted use of it gives edi 1000 against ebx 900 and the cursor takes ebx (probe: d.x computed from body->centre.x in the front zone's loop; changes code).
void Car::ProcessContacts()
{
    ContactView* v = (ContactView*)this;
    int i1, i2, i3, i4, i5, i6, i7, i8, i9;
    int w;
    if (v->count == 0) {
        return;
    }
    if (DAT_0050145c == 0 || (v->replayMode != 2 && v->player->noDamage != 0)) {
        v->count = 0;
        return;
    }
    float lo = v->hitMin;
    float inv = 1.0f / (v->hitMax - lo);
    ModelObject* body = v->body;
    Vec3 centre;
    const float* trans = &body->position.x;
    const float* mat = body->local.m;
    const float* in = &body->boundsA.c.x;
    float* out = (float*)&centre;
    BODY_TRANSFORM();

    // statistics and strength scaling per record
    for (i1 = 0; i1 < v->count; i1++) {
        HitRec* r = &v->rec[i1];
        if (r->strength > 3.0f) {
            float s = (r->strength - 3.0f) * 0.05f;
            Clamp01(s);
            if (s > v->maxStrength) {
                v->maxStrength = s;
            }
        }
        if (r->strength > 15.0f) {
            v->hardHits++;
        }
        if (r->strength > 15.0f) {
            float f = kHitScale * r->strength * 127.0f;
            int vol = FloatToInt(f);
            if (vol > v->hardVolume) {
                if (vol > 0x7f) {
                    vol = 0x7f;
                } else if (vol < 0) {
                    vol = 0;
                }
                v->hardVolume = vol;
                v->hardCount++;
                v->hardPos[0] = centre.x;
                v->hardPos[1] = centre.y;
                v->hardPos[2] = centre.z;
            }
        } else if (r->strength > 6.0f) {
            float f = kHitScale * r->strength * 127.0f;
            int vol = FloatToInt(f);
            if (vol > v->softVolume) {
                if (vol > 0x7f) {
                    vol = 0x7f;
                } else if (vol < 0) {
                    vol = 0;
                }
                v->softVolume = vol;
                v->softCount++;
                v->softPos[0] = centre.x;
                v->softPos[1] = centre.y;
                v->softPos[2] = centre.z;
            }
        }
        float k = (r->strength - lo) * inv;
        Clamp01(k);
        v->rec[i1].f1c = k;
        v->rec[i1].f20 = k * 0.2f;
        v->rec[i1].f24 = k * 0.7f + 0.1f;
    }

    // dents in the body mesh
    MeshNode* mesh = PartMesh(v->body, 0); // 2026-12-15 (iteration 237): MeshModel::Push (was DentMesh* / Dent)
    for (i2 = 0; i2 < v->count; i2++) {
        HitRec* r = &v->rec[i2];
        float fx = r->f1c;
        float fy = r->f20;
        float fz = r->f24;
        mesh->Push(&r->pos.x, fx, fy, fz);
        v->zone74c += fx * 0.005f;
        if ((rand() & 0xff) < 0x40) {
            v->zone758 += fx * 0.01f;
        }
    }
    Clamp01(v->zone74c);
    Clamp01(v->zone758);

    // dents in the trunk and hood parts, in their own frame
#if 0 // 2026-12-19 (iteration 273): the parts are ModelObjects, inv2 a SceneTransform copied from the part's local matrix (same bytes). Old lines:
    HitPart* part = v->trunk;
    if (part) {
        PartMatrix inv2;
        MeshNode* pm = part->Mesh(0); // 2026-12-15 (iteration 237): was DentMesh*
        inv2 = *(PartMatrix*)part->matrix;
        *(int*)&inv2.m[12] = *(int*)&part->pos[0];
        *(int*)&inv2.m[13] = *(int*)&part->pos[1];
        InvertRigid(inv2.m, part->pos[2]);
#endif
    // 2026-12-22 (iteration 308): each block tests the member and has its own `part`; position copied as floats. Previous lines: commit a913c86d.
    if (v->trunk) {
        ModelObject* part = v->trunk;
        SceneTransform inv2;
        MeshNode* pm = PartMesh(part, 0);
        inv2 = part->local;
        inv2.m[12] = part->position.x;
        inv2.m[13] = part->position.y;
        inv2.m[14] = part->position.z;
        InvertRigid(inv2.m);
        for (i3 = 0; i3 < v->count; i3++) {
            HitRec* r = &v->rec[i3];
            Vec3 local;
            const float* in = &r->pos.x;
            const float* mat = inv2.m;
            float* out = (float*)&local;
            MATRIX_TRANSFORM();
            float fx = r->f1c;
            float fy = r->f20;
            float fz = r->f24;
            pm->Push((float*)&local, fx, fy, fz);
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
    if (v->hood) {
        ModelObject* part = v->hood;
        SceneTransform inv2;
        MeshNode* pm = PartMesh(part, 0);
        inv2 = part->local;
        inv2.m[12] = part->position.x;
        inv2.m[13] = part->position.y;
        inv2.m[14] = part->position.z;
        InvertRigid(inv2.m);
        for (i4 = 0; i4 < v->count; i4++) {
            HitRec* r = &v->rec[i4];
            Vec3 local;
            const float* in = &r->pos.x;
            const float* mat = inv2.m;
            float* out = (float*)&local;
            MATRIX_TRANSFORM();
            float fx = r->f1c;
            float fy = r->f20;
            float fz = r->f24;
            pm->Push((float*)&local, fx, fy, fz);
        }
    }

    // wheel damage and brake/steering damage
    float extra = 0.0f;
    if (v->brake > 0.5f) {
        extra = v->brake * 0.0002f;
    }
    for (w = 0; w < 4; w++) {
        if (v->wheelDamage[w] < 1.0f) {
            HitVec wp = v->spring[w].pos;
            for (i5 = 0; i5 < v->count; i5++) {
                HitRec* r = &v->rec[i5];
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
                    v->wheelDamage[w] += k * 0.02f;
                }
            }
            if (v->wheelDamage[w] > 1.0f) {
                v->wheelDamage[w] = 1.0f;
            }
        }
        if (v->wheel[w].Brake() < 1.0f) {
            float a = v->wheel[w].Brake() + extra;
            HitVec wp = v->wheel[w].pos;
            float b = v->wheel[w].Steer();
            for (i6 = 0; i6 < v->count; i6++) {
                HitRec* r = &v->rec[i6];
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
                        k = (3.0f - (t + t)) * r->f1c; k = k * t * t;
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
            v->wheel[w].SetBrake(a);
            v->wheel[w].SetSteer(b);
        }
    }

    // front zone
    if (v->zone750 < 1.0f) {
        HitVec p;
        p.x = body->boundsA.c.x;
        p.y = 0.0f;
        p.z = body->boundsA.b.z - 0.25f;
        float acc = v->zone750;
        for (i7 = 0; i7 < v->count; i7++) {
            HitRec* r = &v->rec[i7];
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
                    k = (3.0f - (t + t)); k = k * t * t; k = k * r->f1c;
                }
                if ((rand() & 0x7f) < 0x23) {
                    acc += k * 0.03f;
                }
            }
        }
        v->zone750 = acc;
        Clamp01(v->zone750);
    }
    // rear zone
    if (v->zone754 < 1.0f) {
        float acc = v->zone754;
        for (i8 = 0; i8 < v->count; i8++) {
            HitRec* r = &v->rec[i8];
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
                    k = (3.0f - (t + t)) * t * t * r->f1c;
                }
                if ((rand() & 0x7f) < 0x40) {
                    acc += k * 0.03f;
                }
            }
        }
        v->zone754 = acc;
        Clamp01(v->zone754);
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
    for (i9 = 0; i9 < v->count; i9++) {
        float s = v->rec[i9].strength;
        if (s > 10.0f) {
            float px = s * v->rec[i9].dir.x;
            float py = s * v->rec[i9].dir.y;
            float pz = s * v->rec[i9].dir.z;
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
                v->hitB = 1;
            } else {
                v->hitA = 1;
            }
        } else if (s > 15.0f) {
            if (s * v->rec[i9].dir.z < -15.0f) {
                v->hitB = 1;
            }
            if (s * v->rec[i9].dir.z > 15.0f) {
                v->hitA = 1;
            }
        }
    }
    if (lamp0) {
        v->lamp[0].state = 1;
    }
    if (lamp1) {
        v->lamp[1].state = 1;
    }
    if (lamp2) {
        v->lamp[2].state = 1;
    }
    if (lamp3) {
        v->lamp[3].state = 1;
    }
    v->lastPos[0] = centre.x;
    v->lastPos[1] = centre.y;
    v->lastPos[2] = centre.z;
    if (lamp0) {
        int* t = v->lamp[0].target;
        if (t) {
            int value = v->lamp[0].on;
            if (*t != value) {
                v->breaks++;
            }
            *t = value;
            if (v->lampObject) {
                v->lampObject->state = 0x11;
            }
        }
    }
    if (lamp1) {
        int* t = v->lamp[1].target;
        if (t) {
            int value = v->lamp[1].on;
            if (*t != value) {
                v->breaks++;
            }
            *t = value;
        }
    }
    if (lamp2) {
        int* t = v->lamp[2].target;
        if (t) {
            int value = v->lamp[2].on;
            if (*t != value) {
                v->breaks++;
            }
            *t = value;
        }
    }
    if (lamp3) {
        int* t = v->lamp[3].target;
        if (t) {
            int value = v->lamp[3].on;
            *t = value;
            if (value) {
                v->breaks++;
            }
            *t = value;
        }
    }
    v->count = 0;
}

// FUNCTION: RALLYTROPHY 0x45a7a0
void Car::ApplyWheel(int n)
{
    CarDamageView* v = (CarDamageView*)this;
    float base, b, c;
    if (n < 2) {
        base = v->frontConst[v->setup];
        b = v->frontBump[v->setup];
        c = v->frontRebound[v->setup];
    } else {
        base = v->rearConst[v->setup];
        b = v->rearBump[v->setup];
        c = v->rearRebound[v->setup];
    }
    float d = wheelDamage[n];
    v->spring[n].a = (1.0f - d * 0.45f) * base;
    float k = 1.0f - d * 0.96f;
    v->spring[n].b = k * b;
    v->spring[n].c = k * c;
}

// FUNCTION: RALLYTROPHY 0x45a850
void Car::RepairAll()
{
    RepairBody();
    ResetZone1();
    ResetZone2();
    ResetZone3();
    ResetBrakeDamage();
    ResetWheelDamage();
    ResetSteeringDamage();
    finished = 0;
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
    if (marker) {
        marker->unk38 = 0;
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
    hitA = 0;
    hitB = 0;
    damageLatch[0] = 0;
    RebuildLights();
}

// FUNCTION: RALLYTROPHY 0x45a980
// Volatile byte stores preserve the target's ordering before each target-pointer load.
void Car::RebuildLights()
{
    int i;
    MeshNode* mesh = body->meshes.At(0);
    // fakematch: 2026-12-15 (iteration 217): the original re-reads Car::body for every AttachTo call; VC6 keeps the plain member in a register
    // across the calls, so they read it through a volatile reference (the old CarDamageView's `bodyV` union member did the same).
    CarBody* volatile& attachBody = body;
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
void Car::ResetZone1()
{
    CarDamageView* v = (CarDamageView*)this;
    v->zone1 = 0;
    damageLatch[1] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab40
void Car::ResetZone2()
{
    CarDamageView* v = (CarDamageView*)this;
    v->zone2 = 0;
    damageLatch[2] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab50
void Car::ResetZone3()
{
    CarDamageView* v = (CarDamageView*)this;
    v->zone3 = 0;
    damageLatch[3] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab60
void Car::ResetBrakeDamage()
{
    CarDamageView* v = (CarDamageView*)this;
    for (int i = 0; i < 4; i++) {
        v->wheel[i].brakeDamage = 0;
    }
    damageLatch[4] = 0;
}

// FUNCTION: RALLYTROPHY 0x45ab90
void Car::ResetWheelDamage()
{
    CarDamageView* v = (CarDamageView*)this;
    for (int i = 0; i < 4; i++) {
        wheelDamage[i] = 0;
        ApplyWheel(i);
    }
    damageLatch[5] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abc0
void Car::ResetSteeringDamage()
{
    CarDamageView* v = (CarDamageView*)this;
    for (int i = 0; i < 4; i++) {
        v->wheel[i].steer = 0;
    }
    damageLatch[6] = 0;
}

// FUNCTION: RALLYTROPHY 0x45abf0
float Car::GetBrakeDamage()
{
    CarDamageView* v = (CarDamageView*)this;
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += v->wheel[i].brakeDamage;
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
    CarDamageView* v = (CarDamageView*)this;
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
    CarDamageView* v = (CarDamageView*)this;
    float sum = 0;
    for (int i = 0; i < 4; i++) {
        sum += v->wheel[i].steer;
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
