// Tyre marks SkidMarks (0x4741a0-0x474c4f, vtable 0x4e2014): one object per
// wheel, embedded in the Car at +0x2748. Map: analysis/range-4741a0.md.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_4741a0.h"
#include "unk_479170.h"

extern int DAT_00501428; // render quality, 2 = high
extern float DAT_004e1b9c;

// std::string layout with _Grow(n, true) expanded inline, as the original constructor has it.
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
    int q = DAT_00501428;
    quality = q;
    capacity = 0x80 >> (2 - q);
    cur = (SkidSeg*)((BYTE*)this + 0x90);
    texture = 0;
    active = 0;
    linked = 0;
    head = -1;
    count = 0;
    prev = 0;
    unk144 = 0.4f;
    width = 0.2f;
    lastLength = 0;
    id = 0;
    unk8 = 0;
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
    flags &= 0xfc;
    SetFlag04(1);
    {
        SkStr* st = (SkStr*)nameStorage;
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
    cur = (SkidSeg*)((BYTE*)this + 0x90);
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

__forceinline void SkVertV(SkidSeg* s, int k, float v)
{
    s->v[k].v = v;
}

__forceinline void SkVert(SkidSeg* s, int k, BYTE a, float v)
{
    SkVertA(s, k, a);
    SkVertV(s, k, v);
}

// Start of a continued mark: copy the previous segment's far edge, alpha and v.
__forceinline void SkLink(SkidSeg* s, SkidSeg* p)
{
    s->a.x = p->b.x;
    s->a.y = p->b.y;
    s->a.z = p->b.z;
    BYTE pa = ((BYTE*)&p->v[3].color)[3];
    float v = p->v[3].v;
    SkVert(s, 0, pa, v);
    SkVert(s, 1, pa, v);
}

// NONMATCHING: RALLYTROPHY 0x4746b0
// 955 vs 972 bytes, 607 differing bytes. Keep componentwise scaling: REA target evidence
// ev_67f3ea7db45baa110e290e5d865f5e9d6c3f59005a093d7d924247edaa3d24f2 has no 0x40b0c0 scale-helper call.
// Ring-advance, corner-base CSE, and Cross/Scale argument homes remain different (PE observations).
// Tried 2026-10-30 night: 30+ variants; local width + __forceinline SkCopy(dst, a+side) (copies straight from the call's eax pointer) took 90->58 insns; still differs: ebx kept as zero reg in the original (ours hoists lea ebx,&s->b / xor edx later), inv/side scale fld order, fst/fstp pair order, p->b copy scheduling.
// Tried 2026-10-31 re-pass: 18 more variants (volatile zero reg zz for isNew/linked/v, componentwise delta, scale order permutations, double reciprocal, volatile cur/width, pos copied via Vec3 local, local pointer to s->b, side decl moved into branch); none beat 58 insns differ (several worse, up to 82); mesh volatile/WORD idioms do not apply (no mesh pointers). Still 58 insns, too far for permute.py.
// Tried 2026-11-13: `Vec3 side;` declared before `delta -= s->a` (55 -> 42 insns, 970 -> 966 bytes; side no longer gets the byte EH-state store). No effect: store-order swaps of v[0].v/v[1].v, pragma optimize s/t/g/y/a, `Z = 0` zero-register local (constant folded, worse 52), inv-scale forms, side before delta (62).
// 2026-11-15 r17: 42 -> 29 insns, 966 -> 972 bytes (size now exact): x87-kept double inv/w (double inv = 1.0f/len, ix copy for delta.x, double w, wx copy for side.x) give the original fld/fmul st,st(1) scaling; Cross args via a Vec3* pd local (delta pointer evaluated first). Open: zero register ebx (xor before isNew cmp), lea ebx,&s->b placed at the delta ctor not the b stores, fst/fstp order of v[0]/v[1].v copy; ~40 zero-reg/CSE variants no effect.
// 2026-11-17: 29 -> 24 insns (size 972): u stores as v[1]=v[2], v[0]=v[3]; v[2].v=v[3].v order. No effect: SkCopy/local ref for s->b, v[0]/v[1].v order, pv local, `!= zero` local, delta componentwise. Open: zero reg ebx (xor after b stores, before isNew cmp).
// 2026-11-18: ebx-pointer (&s->b hoisted to first b store) beats the zero reg (3 zero stores). No effect/worse: s->b = *pos (198), cur->b stores (55), delta from cur->b (61) or componentwise (78), b+-side componentwise (136), chained linked=v1=v0=0, linked-first order. v[0].v = v[1].v = p->v[3].v gives the original fst 0x64 / fstp 0x38 order but score stays 49.
// 2026-12-04 rung 6: 42 more variants, all 167 bytes / 24 insns or worse. Opaque zero locals (pos==0, !pos, id!=id, alpha!=alpha, count&0) are folded to immediates like literals, so no zero register; per-scope/per-use Z, memset zeros, linked-first, act local, bool isNew, b-store/alpha-store order, u store order: no effect or worse (up to 986 bytes). Context: predecessor Expire() is compiled (no naked function in this TU), so the naked-predecessor effect does not apply.
// 2026-12-05 (rung 10): 167 -> 49 bytes (size 972, 14 insn lines; both `if (isNew)` arms left). Evidence: 1.00 inlines Expire and has the same mid-function `xor ebx,ebx`, so the zero register is the compiler's constant, placed wherever ebx is free; it only needed ebx not to hold &s->b early. Levers: alpha stores and the b copy go through `cur` (SkCopy(cur->b, *pos) after the alpha stores) with `SkidSeg* s = cur` declared after them (the lea for &s->b then sits at the delta copy, ebx serves as copy temp and zero); `Vec3 delta; Vec3 side; SkCopy(delta, s->b);` gives the x/y loads through esi and z through ebx. No effect/worse: ring-advance orders (2 x 60 sweep, current order best), head local, struct assignment, Vec3(x,y,z) ctor, second pointer local. Open: store scheduling in the two arms; 36 SkCopy orders + 15 per-field orders reach 37-43 with no clean pattern (else arm wants A0, x, A1, Z0, y/z, Z1 emitted; linked arm stores a.y last after fst v[1]/fstp v[0]).
// 2026-12-08 (w3, ~27 compiles): still 28 bytes. No effect/worse: linked-arm orders (x,z,pa,A0,A1,v,y and 5 more), s->a = p->b / *pos struct copies (976 bytes, 586+), alpha-v0-first else order, px/py/pz or Vec3 pp locals for pos (worse), float zero local for v=0.
// 2026-12-08 (e2, ~75 compiles): 28 -> 20 bytes (972). Lever: int-indexed vertex helpers (SkVertA/SkVertV/SkVert, NOTES 77) and the linked arm as SkLink(s, prev) with the natural a.x/a.y/a.z order, then alpha+v per vertex; else arm order A0, x, A1, v0, y, z, v1 through SkVertA/SkVertV. Left: linked arm still stores a.y before the alpha pair (original last); else arm x store after both alpha stores and loads. No effect/worse: float locals for the loaded fields (592), y float temp stored last (48), seg[head] indexed helper (592), hoisting p, per-arm orders with y last (30+).
// 2026-12-08 (q4 rung 7, ~55 compiles): still 20 bytes (972). No effect/worse: linked arm with a.y last (loaded early or late, SkA(s, 1, y) int-indexed, SkB(p, k) indexed source loads, float locals x/y/z/v: 30-41, locals 573+), v1-then-v0 order (SkVertV(1) before (0), matches the original fst/fstp but 21 because a.y stays early), SkCopy(s->a, p->b) / const Vec3& b forms (21), indexed a.x/y/z stores in both arms (20), else-arm orders with helpers (A0 x y z A1 V0 V1 21, 6 more 21-31). Lead: both original arms sink the a.y store (linked: after the v stores; else: y and z after A1, v0, loads before A1), no natural form found.
// Appends one tyre-mark quad at pos; pos == 0 closes the current mark.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf: 49 -> 51 bytes; not kept.
// 2026-12-06 (rung 10, CullSphere/inline-member lever): 49 -> 28 bytes (972). The 0xb8..0xcc culling-sphere block is not touched here (0xb8/0xbc are SkidSeg v[3].u/v), so the lever is the store groups: inline members (Vec3::Set, EffectVertex::SetAlpha/Alpha(), SkidSeg::Begin/SetAlphaV in 7 body orders) reached 41 at best, a free SkStart helper 54; the else arm ignores every member/helper form. Per-statement sweeps (210 else orders, 420 linked orders, 44 float-local v copies) found the kept plain order: a.x first, then the alpha pair, then a.y/a.z, with v[0].v = 0 before a.y in the else arm. Left: linked arm fst/fstp issued right after a.x (original after the alpha pair) and a.y stored last; else arm stores alpha1 before the y/z loads, so y loads into eax (original keeps a in al and reuses edx).
// 2026-12-08 (r5 rung 9, ~80 compiles): still 20 bytes (972). 1.00 witness (function starts at 0x46eae0; v100.py's 0x46ec00 is mid-function): the only source change is Expire() inlined in 1.00 (declared inline there); with `inline` on Expire our source gives the 1.00 bytes except the same 12 arm lines (ring advance with esi as zero register reproduced exactly), and both builds have byte-identical arms, so the arm schedule is stable across register contexts. Arm analysis: original y (and z in the else arm) is loaded early into edx and stored late; else order A0 x y z A1 v0 v1 gives the original registers (y edx, z ecx; 21 bytes) but stores y/z before A1/v0; a later A1 frees eax and y takes it. No effect/worse: alpha byte via Rgba struct cast, char*, or a union {DWORD color; struct {BYTE cb,cg,cr,ca;};} member (plain union stores let loads pass the alpha stores but y still loads late), 36-form else sweep (helper/cast/union alpha x helper/plain v x 2 orders: 20-31), y-last linked orders (21-39), float y temp (41, x87), Pod3 struct copies (587+), by-value Vec3/float SkStart helper (not inlined / x87), const Vec3& SkStart helper (50), prev-> direct (564+), int a (20).
// 2026-12-08 (rung 5, tools/reorder.py -r 60 -s 11, ~200 behaviour-preserving orders): search space exhausted, no order beats the source (20).
// 2026-12-09 (iteration 115, rung 1b, ~2 compiles): still 20 bytes (972), 10 insdiff lines. Else arm with `Vec3 pp = *pos` copy between the A0/x and A1 stores to force y/z loads early: 56 lines, worse. Levers (a)-(d) judged not applicable: no member the original re-loads (the diff is store scheduling of A1/v/y only), no call or inline-result store in the arms, no x87 sums involved, no helper budget effect (arms byte-identical across contexts per 12-08 r5).
// 2026-12-13 (iteration 126, rung 3b, ~58 compiles): still 20 bytes (972), 10 insdiff lines; source unchanged. Steered best (scratch/best_steered.cpp, 9->10 bytes, 2 insdiff lines, NOT exact): linked arm as `s->a.x=; int y = *(int*)&p->b.y; s->a.z=; A0; A1; s->v[0].v = s->v[1].v = v; *(int*)&s->a.y = y;` is exact for the linked arm (y loaded early into an int local, stored last, chained v stores); else arm `A0; x; int y (pun); z; A1; v0=0; y; v1=0` leaves only the z store (original stores z after y). Else arm with both y and z as int locals makes the arm exact but newId-1 temp then takes eax not edx (23 bytes, 44 lines, register cascade). No effect/worse: DWORD-pun yy/zz outside order (34), z-only local (20/24), struct YZ copy (12/6), z via pointer (18/24), outer-scope y/z decl, u-computation forms, linked z local, natural chain-only forms (21/8, 30/12).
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
            s->a.x = pos->x;
            SkVertA(s, 1, a);
            SkVertV(s, 0, 0);
            s->a.y = pos->y;
            s->a.z = pos->z;
            SkVertV(s, 1, 0);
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
    SkidFrustum frustum;
    SkidSphere sphere;
    sphere.flag = 1;
    sphere.radius = 0.75f;
    frustum.Init(device);
    SkidSeg* s = seg;
    for (int i = 0; i < n; i++, s++) {
        EffectVertex* quad = s->v;
        const Vec3& q = quad->position;
        sphere.center[0] = q.x;
        sphere.center[1] = q.y;
        sphere.center[2] = q.z;
        if (frustum.Test(&sphere)) {
            float depth = view[6] * quad->position.y + view[2] * quad->position.x + view[10] * quad->position.z;
            depth += view[14];
            device->DrawQuad(quad, texture, depth);
        }
    }
}
