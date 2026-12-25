// Tyre marks SkidMarks (0x4741a0-0x474c4f, vtable 0x4e2014): one object per
// wheel, embedded in the Car at +0x2748. Map: analysis/range-4741a0.md.
// Formerly src/unk_4741a0.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "skid_marks.h"
#include "car_tyre_smoke.h"
#include "view_frustum.h"           // 2026-12-20 (iteration 283): ViewFrustum


// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed (also SkCopy, SkVertA, SkLink). Previous lines: commit a957b479.
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
// FUNCTION: RALLYTROPHY 0x4741a0
// This constructor has to be the first function emitted in the translation unit: the target clones the full epilogue
// at each `return` of the inlined string assign, and VC6 only does that for the first emitted function (with any
// function compiled before it the three returns merge into one shared epilogue, jmp 0x474406). SetQuality (0x474590)
// therefore sits after it in this file. See study/FINDINGS.md.
SkidMarks::SkidMarks()
{
    int q = g_detail.effects;
    quality = q;
    capacity = 0x80 >> (2 - q);
    cur = seg - 1;                 // one before seg[0]: the ring advances before it writes
    texture = 0;
    active = 0;
    linked = 0;
    head = -1;
    count = 0;
    prev = 0;
    fullWidth = 0.4f;
    width = 0.2f;
    lastLength = 0;
    markKind = 0;
    SceneNode::lightMask = 0; // 2026-12-15 (iteration 237): was unk8 (SkidMarks::id at 0x140 hides the base's)
// 2026-12-24 (iteration 340): typed members, and the name is assigned as a string (the raw walk and the stand-in SkStr: commit 14e29c31).
// 2026-12-15 (iteration 197): the per-vertex stores through `mark` as typed seg[i].v[j] members (position/normal/color/u/v/u2/v2)
// built 660 bytes against 696 (original) with the same store order, so the raw walk stays; cur = seg - 1 replaced this+0x90 (exact).
// 2026-12-24 (iteration 341): typed members are exact once the zero vectors go through the inline SetZero. Previous lines (raw walk): commit a8c87605.
    for (int i = 0; i < 128; i++) {
        seg[i].v[0].color = 0xffffffff;
        seg[i].v[1].color = 0xffffffff;
        seg[i].v[2].color = 0xffffffff;
        seg[i].v[3].color = 0xffffffff;
        SetZero(seg[i].v[0].position);
        SetZero(seg[i].v[0].normal);
        SetZero(seg[i].v[1].position);
        SetZero(seg[i].v[1].normal);
        SetZero(seg[i].v[2].position);
        SetZero(seg[i].v[2].normal);
        SetZero(seg[i].v[3].position);
        SetZero(seg[i].v[3].normal);
        seg[i].v[0].u = seg[i].v[0].v = 1.0f;
        seg[i].v[0].u2 = seg[i].v[0].v2 = 0;
        seg[i].v[1].u = seg[i].v[1].v = 0;
        seg[i].v[1].u2 = seg[i].v[1].v2 = 0;
        seg[i].v[2].u = seg[i].v[2].v = 0;
        seg[i].v[2].u2 = seg[i].v[2].v2 = 0;
        seg[i].v[3].u = seg[i].v[3].v = 1.0f;
        seg[i].v[3].u2 = seg[i].v[3].v2 = 0;
    }
    ownBounds.flags &= 0xfc; // 2026-12-15 (iteration 237): was flags (0xcc)
    SetBaked(1);
    name = "SkidMark"; // 2026-12-24 (iteration 341): std::string (its stand-in SkStr: commit a8c87605)
}

// FUNCTION: RALLYTROPHY 0x474520
SkidMarks::~SkidMarks()
{
}

// FUNCTION: RALLYTROPHY 0x474590
void SkidMarks::SetQuality(int q)
{
    quality = q;
    capacity = 0x80 >> (2 - q);
}

// FUNCTION: RALLYTROPHY 0x474460
// SYMBOL: ??_GSkidMarks@@UAEPAXI@Z
// SkidMarks scalar deleting destructor

// FUNCTION: RALLYTROPHY 0x474480
// SYMBOL: ??0SkidSegment@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x4744d0
// SYMBOL: ??1SkidSegment@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x4745c0
void SkidMarks::Reset()
{
    active = 0;
    linked = 0;
    head = -1;
    count = 0;
    cur = seg - 1;                 // one before seg[0]: the ring advances before it writes
    prev = 0;
    lastLength = 0;
    markKind = 0;
}

// FUNCTION: RALLYTROPHY 0x474600
// Keep the statement order `count--; head--; cur--; prev--;` (head-- first keeps head live in eax). Drops the current
// segment from the ring when it is no longer than the minimum mark length, then clears the state.
// History: analysis/history/skid_marks.md
void SkidMarks::Expire()
{
    if (active != 0 && lastLength <= 0.05f) {
        count--;
        head--;
        cur--;
        prev--;
        if (head < 0)
            head = capacity - 1;
        cur = &seg[head];
        prev = 0;
    }
    lastLength = 0;
    active = 0;
    linked = 0;
}

// Cross product through pointers; inline assembler in the original (the pointers are spilled into the dead argument slots).
inline void Cross(const Vec3* a, const Vec3* b, Vec3* out)
{
    __asm {
        mov ecx, a
        mov edx, b
        mov eax, out
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx]
        fxch st(2)
        fsubp st(5), st
        fsubp st(3), st
        fsubp st(1), st
        fxch st(2)
        fstp dword ptr [eax]
        fstp dword ptr [eax+4]
        fstp dword ptr [eax+8]
    }
}

inline void SkCopy(Vec3& d, const Vec3& r)
{
    d = r;
}

// Vertex k of a mark: tyre alpha byte and the v texture coordinate. The int index makes VC6 interleave the stores
// the way the original does (NOTES iteration 77).
inline void SkVertA(SkidSegment* s, int k, BYTE a)
{
    ((BYTE*)&s->v[k].color)[3] = a;
}

// Start of a continued mark: copy the previous segment's far edge, alpha and v.
inline void SkLink(SkidSegment* s, SkidSegment* p)
{
    s->start.x = p->end.x;
    int y = *(int*)&p->end.y; // fakematch: int copy loaded early, stored last (original sinks the a.y store)
    s->start.z = p->end.z;
    BYTE pa = ((BYTE*)&p->v[3].color)[3];
    float v = p->v[3].v;
    SkVertA(s, 0, pa);
    SkVertA(s, 1, pa);
    // 2026-12-24 (iteration 337): two plain stores (the chained form was tagged fakematch; same bytes). Previous lines: commit f36ec135.
    s->v[1].v = v;
    s->v[0].v = v;
    *(int*)&s->start.y = y;
}

// FUNCTION: RALLYTROPHY 0x4746b0
// Matches through int copies of the a.y (and a.z) fields: VC6 loads them early and stores them late, as the
// original does; the scratch registers of later temps follow the count of such locals (x, y, z in the else arm).
// Appends one tyre-mark quad at pos; pos == 0 closes the current mark.
// History: analysis/history/skid_marks.md
void SkidMarks::AddSegment(Vec3* pos, Vec3* axis, Vec3* fallback, float alpha, int newId)
{
    if (!pos) {
        Expire();
        return;
    }
    int isNew = 0;
    int moved = 1;
    if (active != 0 && markKind == newId) {
        Vec3 t(cur->end);
        t -= cur->start;
        moved = t.x * t.x + t.y * t.y + t.z * t.z > 0.25f;
    }
    if (moved) {
        prev = cur;
        isNew = 1;
        count++;
        cur++;
        head++;
        if (head >= capacity) {
            head = 0;
            cur = &seg[0];
        }
    }
    BYTE a = FloatToInt(alpha * 255.0f);
    ((BYTE*)&cur->v[2].color)[3] = a;
    ((BYTE*)&cur->v[3].color)[3] = a;
    SkCopy(cur->end, *pos);
    SkidSegment* s = cur;
    if (isNew) {
        if (active != 0) {
            SkLink(s, prev);
            linked = 1;
        } else {
            SkVertA(s, 0, a);
            // fakematch: int copies load y/z before the alpha store and store them after v[0].v; the extra x
            // local keeps the later scratch-register rotation (newId - 1 in edx) in step with the original.
            int x = *(int*)&pos->x;
            *(int*)&s->start.x = x;
            int y = *(int*)&pos->y;
            int z = *(int*)&pos->z;
            SkVertA(s, 1, a);
            s->v[0].v = 0;
            *(int*)&s->start.y = y;
            *(int*)&s->start.z = z;
            s->v[1].v = 0;
            linked = 0;
        }
        float u = (float)(newId - 1) * 0.25f;
        s->v[1].u = s->v[2].u = u;
        s->v[0].u = s->v[3].u = u + 0.25f;
    }
    Vec3 delta;
    Vec3 side;
    SkCopy(delta, s->end);
    delta -= s->start;
    float q = delta.y * delta.y;
    q = delta.x * delta.x + q;
    q = delta.z * delta.z + q;
    float len = (float)sqrt(q);
    lastLength = len;
    if (len < 0.001f) {
        side.x = fallback->x;
        side.y = fallback->y;
        side.z = fallback->z;
    } else {
        // fakematch: 2026-12-25 (iteration 361, untagged until now): inv twice, as a double and a float; `delta *= 1.0f / len` gives 332 differing bytes.
        double inv = 1.0f / len;
        float ix = inv;
        delta.x = ix * delta.x;
        delta.y *= inv;
        delta.z *= inv;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; &delta as the argument gives 4 differing bytes.
        Vec3* pd = &delta;
        Cross(axis, pd, &side);
    }
    // fakematch: 2026-12-25 (iteration 361, untagged until now): width twice, as two doubles; `side *= width` gives 223 differing bytes.
    double w = width;
    double wx = w;
    side.x *= wx;
    side.y *= w;
    side.z *= w;
    SkCopy(s->v[0].position, s->start + side);
    SkCopy(s->v[1].position, s->start - side);
    SkCopy(s->v[2].position, s->end - side);
    SkCopy(s->v[3].position, s->end + side);
    s->v[2].v = s->v[3].v = s->v[0].v + len + len;
    if (linked) {
        SkidSegment* p = prev;
        p->v[2].position = s->v[1].position;
        p->v[3].position = s->v[0].position;
    }
    active = 1;
    markKind = newId;
}

// FUNCTION: RALLYTROPHY 0x474c20
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x474c40
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x474a80
// Cull each segment and submit its quad with depth accumulated in target y,x,z order.
// The depth terms read `quad->position.` at each use instead of the `q` reference (the sphere copy keeps `q`).
// History: analysis/history/skid_marks.md
void SkidMarks::Render(RenderDevice* device, Camera* camera)
{
    if (quality == 0)
        return;
    int n = capacity;
    if (count < n)
        n = count;
    const float* view = device->GetViewMatrix();
    // 2026-12-20 (iteration 283): ViewFrustum and its SceneBounds argument (were the SkidFrustum / SkidSphere views). Old lines (6fad110):
#if 0
    SkidFrustum frustum;
    SkidSphere sphere;
    sphere.flag = 1;
    sphere.radius = 0.75f;
    frustum.Init(device);
#endif
    ViewFrustum frustum;
    SceneBounds sphere;
    // The bit is set as `|= 1` over the constructor's 0 (the spelling of the exact CarLight::CarLight 0x46e8e0,
    // src/car_light.cpp, `boundsA.flags |= 1` after the SceneBounds constructor): `= 1` re-associates
    // the depth sum below to (z + y) + x (13 bytes).
    sphere.flags |= 1;
    sphere.radius = 0.75f;
    frustum.Init(device);
    SkidSegment* s = seg;
    for (int i = 0; i < n; i++, s++) {
        SceneVertex* quad = s->v;
        // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference is read once; `sphere.center = quad->position` gives 6 differing bytes.
        const Vec3& q = quad->position;
#if 0 // 2026-12-20 (iteration 283): see above. Old lines (6fad110):
        sphere.center[0] = q.x;
        sphere.center[1] = q.y;
        sphere.center[2] = q.z;
        if (frustum.Test(&sphere)) {
#endif
        sphere.center = q;
        if (frustum.TestBounds(&sphere)) {
            float depth = view[6] * quad->position.y + view[2] * quad->position.x + view[10] * quad->position.z;
            depth += view[14];
            device->DrawQuad(quad, texture, depth);
        }
    }
}
