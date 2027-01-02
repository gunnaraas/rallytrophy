// Tire marks (SkidMarks, vtable 0x4e2014): one object per wheel, embedded in the Car at +0x2748.
#include "race.h"
#include "rallytrophy.h"
#include "car_particles.h"
#include "skid_marks.h"
#include "car_tyre_smoke.h"
#include "view_frustum.h"
#include "view_depth.h"
#include "x87_cross.h"


// FUNCTION: RALLYTROPHY 0x4741a0
// History: analysis/history/skid_marks.md
// The constructor must stay the first function of this file for the match.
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
    SceneNode::lightMask = 0;
    for (int i = 0; i < 128; i++) {
        seg[i].v[0].color = 0xffffffff;
        seg[i].v[1].color = 0xffffffff;
        seg[i].v[2].color = 0xffffffff;
        seg[i].v[3].color = 0xffffffff;
        seg[i].v[0].position.Clear();
        seg[i].v[0].normal.Clear();
        seg[i].v[1].position.Clear();
        seg[i].v[1].normal.Clear();
        seg[i].v[2].position.Clear();
        seg[i].v[2].normal.Clear();
        seg[i].v[3].position.Clear();
        seg[i].v[3].normal.Clear();
        seg[i].v[0].u = seg[i].v[0].v = 1.0f;
        seg[i].v[0].u2 = seg[i].v[0].v2 = 0;
        seg[i].v[1].u = seg[i].v[1].v = 0;
        seg[i].v[1].u2 = seg[i].v[1].v2 = 0;
        seg[i].v[2].u = seg[i].v[2].v = 0;
        seg[i].v[2].u2 = seg[i].v[2].v2 = 0;
        seg[i].v[3].u = seg[i].v[3].v = 1.0f;
        seg[i].v[3].u2 = seg[i].v[3].v2 = 0;
    }
    ownBounds.flags &= 0xfc;
    SetBaked(1);
    name = "SkidMark";
}

// FUNCTION: RALLYTROPHY 0x474520
SkidMarks::~SkidMarks()
{
}

// Sets the number of marks from the effect detail: 32, 64 or 128 for q = 0, 1, 2.
// FUNCTION: RALLYTROPHY 0x474590
void SkidMarks::SetQuality(int q)
{
    quality = q;
    capacity = 0x80 >> (2 - q);
}

// FUNCTION: RALLYTROPHY 0x474460
// SYMBOL: ??_GSkidMarks@@UAEPAXI@Z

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

// Drops the current segment from the ring when the mark is no longer than 0.05, then closes the mark.
// `count`, `head`, `cur` and `prev` must be decremented in this order for the match.
// FUNCTION: RALLYTROPHY 0x474600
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

// Continues the tire mark to pos: stretches the current quad, or appends one when that quad is longer than 0.5 m, the
// kind changed or no mark is open. pos == 0 closes the current mark. axis is the surface normal, fallback the side
// direction for a mark shorter than 0.001, alpha runs from 0 to 1, newKind is the 1-based quarter of the texture.
// A new quad must be filled through `cur`, not through a local pointer, for the match.
// FUNCTION: RALLYTROPHY 0x4746b0
// History: analysis/history/skid_marks.md
void SkidMarks::AddSegment(Vec3* pos, Vec3* axis, Vec3* fallback, float alpha, int newKind)
{
    if (!pos) {
        Expire();
        return;
    }
    int isNew = 0;
    int moved = 1;
    if (active != 0 && markKind == newKind) {
        Vec3 t(cur->end);
        t -= cur->start;
        moved = t.SquaredLength() > 0.25f;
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
    cur->v[2].alpha = a;
    cur->v[3].alpha = a;
    cur->end = *pos;
    if (isNew) {
        if (active != 0) {
            cur->start = prev->end;
            cur->v[0].alpha = prev->v[3].alpha;
            cur->v[1].alpha = prev->v[3].alpha;
            cur->v[0].v = cur->v[1].v = prev->v[3].v;
            linked = 1;
        } else {
            cur->start = *pos;
            cur->v[0].alpha = a;
            cur->v[1].alpha = a;
            cur->v[0].v = 0;
            cur->v[1].v = 0;
            linked = 0;
        }
        float u = (float)(newKind - 1) * 0.25f;
        cur->v[1].u = cur->v[2].u = u;
        cur->v[0].u = cur->v[3].u = u + 0.25f;
    }
    SkidSegment* s = cur;
    Vec3 delta;
    Vec3 side;
    delta = s->end;
    delta -= s->start;
    float len = delta.Length();
    lastLength = len;
    if (len < 0.001f) {
        side = *fallback;
    } else {
        delta *= 1.0f / len;
        X87Cross(&side.x, &axis->x, &delta.x);
    }
    side *= width;
    s->v[0].position = s->start + side;
    s->v[1].position = s->start - side;
    s->v[2].position = s->end - side;
    s->v[3].position = s->end + side;
    s->v[2].v = s->v[3].v = s->v[0].v + len + len;
    if (linked) {
        SkidSegment* p = prev;
        p->v[2].position = s->v[1].position;
        p->v[3].position = s->v[0].position;
    }
    active = 1;
    markKind = newKind;
}

// FUNCTION: RALLYTROPHY 0x474c20
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x474c40
// SYMBOL: _$E22

// Culls each segment and draws its quad. Draws nothing at effect detail 0.
// `sphere.flags |= 1` must not become `= 1` for the match.
// FUNCTION: RALLYTROPHY 0x474a80
// History: analysis/history/skid_marks.md
void SkidMarks::Render(RenderDevice* device, Camera* camera)
{
    if (quality == 0)
        return;
    int n = capacity;
    if (count < n)
        n = count;
    const float* view = device->GetViewMatrix();
    ViewFrustum frustum;
    SceneBounds sphere;
    sphere.flags |= 1;
    sphere.radius = 0.75f;
    frustum.Init(device);
    SkidSegment* s = seg;
    for (int i = 0; i < n; i++, s++) {
        sphere.center = s->v->position;
        if (frustum.TestBounds(&sphere)) {
            float depth = ViewDepth(view, s->v->position);
            device->DrawQuad(s->v, texture, depth);
        }
    }
}
