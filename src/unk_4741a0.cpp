// Tyre marks SkidMarks (0x4741a0-0x474c4f, vtable 0x4e2014): one object per
// wheel, embedded in the Car at +0x2748. Map: analysis/range-4741a0.md.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4741a0.h"
#include "unk_479170.h"
#include "view_frustum.h"           // 2026-12-20 (iteration 283): ViewFrustum

extern int g_effectDetail; // render quality, 2 = high [0x501428]
extern float DAT_004e1b9c;

// std::string layout with _Grow(n, true) expanded inline, as the original constructor has it.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SkStr {
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);        // 0x402700
    void Copy(unsigned int n);    // 0x402ab0
    static void Xlen();           // 0x4bd00b
    static unsigned char& Rc(const char* u) { return ((unsigned char*)u)[-1]; }
    SkStr& Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (n > 0xfffffffd)
            Xlen();
        if (ptr != 0 && Rc(ptr) != 0 && Rc(ptr) != 255) {
            if (n == 0) {
                --Rc(ptr);
                ptr = 0;
                len = 0;
                res = 0;
                return *this;
            }
            Copy(n);
        } else if (n == 0) {
            if (ptr != 0) {
                if (Rc(ptr) != 0 && Rc(ptr) != 255)
                    --Rc(ptr);
                else
                    alloc.deallocate(ptr - 1, res + 2);
            }
            ptr = 0;
            len = 0;
            res = 0;
            return *this;
        } else if (res > 0x1f || res < n) {
            Tidy(true);
            Copy(n);
        }
        std::char_traits<char>::copy(ptr, s, n);
        len = n;
        ptr[n] = 0;
        return *this;
    }
};

// FUNCTION: RALLYTROPHY 0x4741a0
// This constructor has to be the first function emitted in the translation unit: the target clones the full epilogue
// at each `return` of the inlined string assign, and VC6 only does that for the first emitted function (with any
// function compiled before it the three returns merge into one shared epilogue, jmp 0x474406). SetQuality (0x474590)
// therefore sits after it in this file. See study/FINDINGS.md.
SkidMarks::SkidMarks()
{
    int q = g_effectDetail;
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
    id = 0;
    SceneNode::id = 0; // 2026-12-15 (iteration 237): was unk8 (SkidMarks::id at 0x140 hides the base's)
// 2026-12-15 (iteration 197): the per-vertex stores through `mark` as typed seg[i].v[j] members (position/normal/color/u/v/u2/v2)
// built 660 bytes against 696 (original) with the same store order, so the raw walk stays; cur = seg - 1 replaced this+0x90 (exact).
    BYTE* mark = (BYTE*)seg + 0x1c;
    for (int i = 0; i < 128; i++, mark += sizeof(SkidSeg)) {
        *(DWORD*)(mark + 0x14) = -1;
        *(DWORD*)(mark + 0x40) = -1;
        *(DWORD*)(mark + 0x6c) = -1;
        *(DWORD*)(mark + 0x98) = -1;
        *(float*)(mark - 0x4) = *(float*)(mark + 0x0) = *(float*)(mark + 0x4) = 0;
        *(float*)(mark + 0x8) = *(float*)(mark + 0xc) = *(float*)(mark + 0x10) = 0;
        *(float*)(mark + 0x28) = *(float*)(mark + 0x2c) = *(float*)(mark + 0x30) = 0;
        *(float*)(mark + 0x34) = *(float*)(mark + 0x38) = *(float*)(mark + 0x3c) = 0;
        *(float*)(mark + 0x54) = *(float*)(mark + 0x58) = *(float*)(mark + 0x5c) = 0;
        *(float*)(mark + 0x60) = *(float*)(mark + 0x64) = *(float*)(mark + 0x68) = 0;
        *(float*)(mark + 0x80) = *(float*)(mark + 0x84) = *(float*)(mark + 0x88) = 0;
        *(float*)(mark + 0x8c) = *(float*)(mark + 0x90) = *(float*)(mark + 0x94) = 0;
        *(float*)(mark + 0x18) = *(float*)(mark + 0x1c) = 1.0f;
        *(float*)(mark + 0x20) = *(float*)(mark + 0x24) = 0;
        *(float*)(mark + 0x44) = *(float*)(mark + 0x48) = 0;
        *(float*)(mark + 0x4c) = *(float*)(mark + 0x50) = 0;
        *(float*)(mark + 0x70) = *(float*)(mark + 0x74) = 0;
        *(float*)(mark + 0x78) = *(float*)(mark + 0x7c) = 0;
        *(float*)(mark + 0x9c) = *(float*)(mark + 0xa0) = 1.0f;
        *(float*)(mark + 0xa4) = *(float*)(mark + 0xa8) = 0;
    }
    boundsA.flags &= 0xfc; // 2026-12-15 (iteration 237): was flags (0xcc)
    SetFlag04(1);
    {
        SkStr* st = (SkStr*)&name; // 2026-12-15 (iteration 237): SceneNode::name through the SkStr stand-in (was nameStorage)
        const char* s = "SkidMark";
        unsigned int n = strlen(s);
        if (n > 0xfffffffd)
            SkStr::Xlen();
        if (st->ptr != 0 && SkStr::Rc(st->ptr) != 0 && SkStr::Rc(st->ptr) != 255) {
            if (n == 0) {
                --SkStr::Rc(st->ptr);
                st->ptr = 0;
                st->len = 0;
                st->res = 0;
                return;
            }
            st->Copy(n);
        } else if (n == 0) {
            if (st->ptr != 0) {
                if (SkStr::Rc(st->ptr) != 0 && SkStr::Rc(st->ptr) != 255)
                    --SkStr::Rc(st->ptr);
                else
                    st->alloc.deallocate(st->ptr - 1, st->res + 2);
            }
            st->ptr = 0;
            st->len = 0;
            st->res = 0;
            return;
        } else if (st->res > 0x1f || st->res < n) {
            st->Tidy(true);
            st->Copy(n);
        }
        std::char_traits<char>::copy(st->ptr, s, n);
        st->len = n;
        st->ptr[n] = 0;
    }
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
typedef void Generated_474460();

// FUNCTION: RALLYTROPHY 0x474480
// SYMBOL: ??0SkidSeg@@QAE@XZ
typedef void Generated_474480();

// FUNCTION: RALLYTROPHY 0x4744d0
// SYMBOL: ??1SkidSeg@@QAE@XZ
typedef void Generated_4744d0();

// FUNCTION: RALLYTROPHY 0x474520
SkidMarks::~SkidMarks()
{
}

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
    id = 0;
}

// FUNCTION: RALLYTROPHY 0x474600
// Keep the statement order `count--; head--; cur--; prev--;` (head-- first keeps head live in eax). Drops the current
// segment from the ring when it is no longer than the minimum mark length, then clears the state.
// History: analysis/history/unk_4741a0.md
void SkidMarks::Expire()
{
    if (active != 0 && lastLength <= DAT_004e1b9c) {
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

__forceinline void SkCopy(Vec3& d, const Vec3& r)
{
    d.x = r.x;
    d.y = r.y;
    d.z = r.z;
}

// Vertex k of a mark: tyre alpha byte and the v texture coordinate. The int index makes VC6 interleave the stores
// the way the original does (NOTES iteration 77).
__forceinline void SkVertA(SkidSeg* s, int k, BYTE a)
{
    ((BYTE*)&s->v[k].color)[3] = a;
}

// Start of a continued mark: copy the previous segment's far edge, alpha and v.
__forceinline void SkLink(SkidSeg* s, SkidSeg* p)
{
    s->a.x = p->b.x;
    int y = *(int*)&p->b.y; // fakematch: int copy loaded early, stored last (original sinks the a.y store)
    s->a.z = p->b.z;
    BYTE pa = ((BYTE*)&p->v[3].color)[3];
    float v = p->v[3].v;
    SkVertA(s, 0, pa);
    SkVertA(s, 1, pa);
    // 2026-12-24 (iteration 337): two plain stores (the chained form was tagged fakematch; same bytes). Previous lines: commit f36ec135.
    s->v[1].v = v;
    s->v[0].v = v;
    *(int*)&s->a.y = y;
}

// FUNCTION: RALLYTROPHY 0x4746b0
// Matches through int copies of the a.y (and a.z) fields: VC6 loads them early and stores them late, as the
// original does; the scratch registers of later temps follow the count of such locals (x, y, z in the else arm).
// Appends one tyre-mark quad at pos; pos == 0 closes the current mark.
// History: analysis/history/unk_4741a0.md
void SkidMarks::AddSegment(Vec3* pos, Vec3* axis, Vec3* fallback, float alpha, int newId)
{
    if (!pos) {
        Expire();
        return;
    }
    int isNew = 0;
    int moved = 1;
    if (active != 0 && id == newId) {
        Vec3 t(cur->b);
        t -= cur->a;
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
    SkCopy(cur->b, *pos);
    SkidSeg* s = cur;
    if (isNew) {
        if (active != 0) {
            SkLink(s, prev);
            linked = 1;
        } else {
            SkVertA(s, 0, a);
            // fakematch: int copies load y/z before the alpha store and store them after v[0].v; the extra x
            // local keeps the later scratch-register rotation (newId - 1 in edx) in step with the original.
            int x = *(int*)&pos->x;
            *(int*)&s->a.x = x;
            int y = *(int*)&pos->y;
            int z = *(int*)&pos->z;
            SkVertA(s, 1, a);
            s->v[0].v = 0;
            *(int*)&s->a.y = y;
            *(int*)&s->a.z = z;
            s->v[1].v = 0;
            linked = 0;
        }
        float u = (float)(newId - 1) * 0.25f;
        s->v[1].u = s->v[2].u = u;
        s->v[0].u = s->v[3].u = u + 0.25f;
    }
    Vec3 delta;
    Vec3 side;
    SkCopy(delta, s->b);
    delta -= s->a;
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
        double inv = 1.0f / len;
        double ix = inv;
        delta.x = ix * delta.x;
        delta.y *= inv;
        delta.z *= inv;
        Vec3* pd = &delta;
        Cross(axis, pd, &side);
    }
    double w = width;
    double wx = w;
    side.x *= wx;
    side.y *= w;
    side.z *= w;
    SkCopy(s->v[0].position, s->a + side);
    SkCopy(s->v[1].position, s->a - side);
    SkCopy(s->v[2].position, s->b - side);
    SkCopy(s->v[3].position, s->b + side);
    s->v[2].v = s->v[3].v = s->v[0].v + len + len;
    if (linked) {
        SkidSeg* p = prev;
        p->v[2].position.x = s->v[1].position.x;
        p->v[2].position.y = s->v[1].position.y;
        p->v[2].position.z = s->v[1].position.z;
        p->v[3].position.x = s->v[0].position.x;
        p->v[3].position.y = s->v[0].position.y;
        p->v[3].position.z = s->v[0].position.z;
    }
    active = 1;
    id = newId;
}

// FUNCTION: RALLYTROPHY 0x474c20
// SYMBOL: _$E23
typedef void Generated_474c20();

// FUNCTION: RALLYTROPHY 0x474c40
// SYMBOL: _$E22
typedef void Generated_474c40();

// FUNCTION: RALLYTROPHY 0x474a80
// Cull each segment and submit its quad with depth accumulated in target y,x,z order.
// The depth terms read `quad->position.` at each use instead of the `q` reference (the sphere copy keeps `q`).
// History: analysis/history/unk_4741a0.md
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
    // src/unk_46e880.cpp, `boundsA.flags |= 1` after the SceneBounds constructor): `= 1` re-associates
    // the depth sum below to (z + y) + x (13 bytes).
    sphere.flags |= 1;
    sphere.d = 0.75f;
    frustum.Init(device);
    SkidSeg* s = seg;
    for (int i = 0; i < n; i++, s++) {
        EffectVertex* quad = s->v;
        const Vec3& q = quad->position;
#if 0 // 2026-12-20 (iteration 283): see above. Old lines (6fad110):
        sphere.center[0] = q.x;
        sphere.center[1] = q.y;
        sphere.center[2] = q.z;
        if (frustum.Test(&sphere)) {
#endif
        sphere.c.x = q.x;
        sphere.c.y = q.y;
        sphere.c.z = q.z;
        if (frustum.TestBounds(&sphere)) {
            float depth = view[6] * quad->position.y + view[2] * quad->position.x + view[10] * quad->position.z;
            depth += view[14];
            device->DrawQuad(quad, texture, depth);
        }
    }
}
