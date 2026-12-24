// Replay record list (0x4018f0-0x401b00), pointer holder and interpolated mesh set (0x401bb0-0x4021b0).
// 2026-12-14 (iteration 173): split off unk_4018f0.cpp: MeshSet + MeshSetLoader::Load + Interp (segment 0x401c01..0x402c80, pair 0x402c80 area).
#include "nullstr.h"
#include "unk_4018f0.h"
#include "unk_481390.h"
#include <math.h>
#include <vector>
// 2026-12-14: one TU with the old unk_401cf0.cpp (MeshSetLoader::Load 0x401cf0): the original places MeshSet::Interp 0x4021b0 after it
// (0x4018f0..0x401c30, 0x401cf0, 0x4021b0 interleave).
#include <string>
#include <stdexcept>
#include <string.h>
#include "unk_4af950.h"
#include "unk_401cf0.h"
#include "model_triangle_cache.h"
#include "debug_log.h"
#include "unk_4024f0.h"

// Error-message string of MeshSetLoader::Load: constructed with _Tidy (0x402700) as a call and assign(s, n)
// expanded (_Grow 0x402980 as a call, _Eos inline); appends expanded the same way with _Xlen (0x4bd00b).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 322): MsgStr and MsgError are retired, Load uses std::string / std::logic_error. Previous lines: commit 0ef44b3d.

// 2026-12-17 (iteration 254): MeshPoint is Vec3 (include/mesh_set.h); Load copies with Vec3::operator=, CopyPoint retired. Old text:
#if 0
// A MeshPoint gets a vertex position or normal component by component (the shape of Vec3::operator=).
static __forceinline void CopyPoint(MeshPoint& p, const Vec3& v)
{
    p.f[0] = v.x;
    p.f[1] = v.y;
    p.f[2] = v.z;
}
#endif

// FUNCTION: RALLYTROPHY 0x401c10
MeshSet::MeshSet()
{
    owner = 0;
    elems = 0;
    count = 0;
    frames = 0;
    loop = 0;
}

// FUNCTION: RALLYTROPHY 0x401c30
MeshSet::~MeshSet()
{
    if (elems != 0) {
        for (int i = 0; i < count; i++) {
            if (elems[i].a != 0)
                delete[] elems[i].a;
            if (elems[i].b != 0)
                delete[] elems[i].b;
        }
        delete[] elems;
    }
    if (owner != 0)
        delete owner;
}
// 2026-12-23 (iteration 322): the two reads of ModelFile::parts and of ModelObject::meshes go through these (inline sites).
static inline ModelObject* Part(const ModelFile* f, int i) { return f->parts[i]; }
static inline MeshNode* FirstMeshNode(ModelObject* o) { return o->meshes.At(0); }
// FUNCTION: RALLYTROPHY 0x401cf0
// Why it matches (2026-12-23): one MeshNode* `node` serves the first part and every frame part, and the subs loop has its own counter j. Both decide
// the order in which the webs of idx, the node and the counter are made, so their stack slots and the reload order at the latch.
// History: analysis/history/unk_401c10.md
void MeshSet::Load(ModelFile* file)
{
    frames = file->parts.size();
    if (frames != 0) {
        // 2026-12-21 (iteration 286): the first frame part is copied straight into owner and its position into tint with
        // Vec3::operator=, the original's copy shape (x and y loaded ahead of the stores, as at 0x401d62). The int* bit copies in
        // the original's store order (x, z, owner, y) were a fit to the register order, which follows from the same ecx / edx
        // choice as the ModelObject argument (see the attempt line): casts and placement retired, 6 -> 12 differing bytes.
        // Old lines (commit b870862):
#if 0
        ModelObject* first = new ModelObject(file->parts[0]);
        int* pv = (int*)&first->position;
        int px = pv[0];
        int py = pv[1];
#if 0 // 2026-12-17 (iteration 254): tint is a Vec3
        int* t = (int*)tint.f;
#endif
        int* t = (int*)&tint.x;
        t[0] = px;
        t[2] = pv[2];
        owner = first;
        t[1] = py;
        MeshNode* sl = first->meshes.At(0);
#endif
        owner = new ModelObject(Part(file, 0));
        position = owner->position;
        MeshNode* node = FirstMeshNode(owner);
        unsigned i;
        for (i = 0; i < node->chunks.size(); i++)
            count += node->chunks[i]->vertexCount;
        MeshElem* el = new MeshElem[count];
        elems = el;
        if (count > 0) {
            MeshElem* q = el;
            for (int n = count; n != 0; n--) {
#if 0 // 2026-12-17 (iteration 254): MeshPoint and MV are Vec3
                q->a = (MeshPoint*)new MV[frames];
                q->b = (MeshPoint*)new MV[frames];
#endif
                q->a = new Vec3[frames];
                q->b = new Vec3[frames];
                q++;
            }
        }
        MeshElem* e = el;
        for (i = 0; i < node->chunks.size(); i++) {
            MeshChunk* sb = node->chunks[i];
            SceneVertex* v = sb->vertices;
            int m = sb->vertexCount;
            for (; m > 0; m--) {
                e->dst = &v->position.x;
                e++;
                v++;
            }
        }
        for (int k = 0; k < frames; k++) {
            ModelObject* p = Part(file, k);
            const char* name = p->name.c_str();
            if (strnicmp(name, "frame", 5) == 0 && strlen(name) >= 7) {
                int idx = (name[5] - '0') * 10 + (name[6] - '0');
                if (idx < 0 || idx >= frames) {
                    std::string msg;
                    msg = "Invalid frame '";
                    msg += name;
                    msg += "'";
                    // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
                    throw std::runtime_error(msg);
                }
                node = FirstMeshNode(p);
                MeshElem* d = el;
                for (unsigned j = 0; j < node->chunks.size(); j++) {
                    MeshChunk* sb = node->chunks[j];
                    SceneVertex* vp = sb->vertices;
                    int m = sb->vertexCount;
                    for (; m > 0; m--) {
#if 0 // 2026-12-17 (iteration 254): MeshPoint is Vec3
                        CopyPoint(d->a[idx], vp->position);
                        CopyPoint(d->b[idx], vp->normal);
#endif
                        d->a[idx] = vp->position;
                        d->b[idx] = vp->normal;
                        d++;
                        vp++;
                    }
                }
            } else {
                DEBUG_LOG("error in name");
            }
        }
    }
}


extern unsigned int g_reciprocalSqrtTable[4096];  // 0x573bc0

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// FUNCTION: RALLYTROPHY 0x4021b0
// Why it matches: the original addresses only the idx normal key off a pointer variable (offset as base); the folded ternary is steering for that.
// History: analysis/history/unk_4018f0.md
void MeshSet::Interp(float t)
{
    if (owner == 0)
        return;
    ((int*)owner)[5] = ((int*)&position)[0];
    ((int*)owner)[6] = ((int*)&position)[1];
    ((int*)owner)[7] = ((int*)&position)[2];
    if (*(int*)&t < 0)
        t = 0.0f;
    else if (*(int*)&t > 0x3f800000)
        t = 1.0f;
    double x;
    float f;
    int prev, nxt, nxt2;
    x = (frames - 1) * t;
    float fr0 = (float)(x - floor(x));
    f = fr0;
    if (*(int*)&f < 0)
        f = 0.0f;
    else if (*(int*)&f > 0x3f800000)
        f = 1.0f;
    int idx = RoundF((float)floor(x));

    if (loop != 0) {
        x = frames * t;
        idx = RoundF((float)floor(x));
        if (idx == frames) {
            f = 0.0f;
            idx = 0;
        } else {
            f = (float)(x - floor(x));
        }
        prev = idx - 1;
        nxt = idx + 1;
        nxt2 = idx + 2;
        if (prev < 0)
            prev = frames - 1;
        if (nxt >= frames)
            nxt -= frames;
        if (nxt2 >= frames)
            nxt2 -= frames;
    } else {
        if (idx < 0)
            idx = 0;
        nxt2 = frames - 1; // the last frame doubles as the clamp limit
        if (idx >= nxt2) {
            idx = frames - 2;
            f = 1.0f;
        }
        if (idx < 1)
            prev = 0;
        else
            prev = idx - 1;
        nxt = idx + 1;
        if (nxt >= nxt2)
            nxt2 = nxt;
        else
            nxt2 = nxt + 1;
    }
    Vec3Slot sp;
    sp.x = f;
    sp.y = f * f;
    sp.z = f * f * f;
    MeshElem* e = elems;
    for (int k = count; k > 0; k--, e++) {
        // positions (a) then normals (b), each a Catmull-Rom spline over four keyframes
#if 0 // 2026-12-17 (iteration 254): MeshPoint is Vec3 (f[0..2] = x / y / z). Old text:
        const MeshPoint& p0 = e->a[prev];
        const MeshPoint& p2 = e->a[nxt];
        const MeshPoint& p3 = e->a[nxt2];
        const MeshPoint& p1 = e->a[idx];
        float* d = e->dst;
        d[0] = sp.Spline(p0.f[0], p1.f[0], p2.f[0], p3.f[0]);
        d[1] = sp.Spline(p0.f[1], p1.f[1], p2.f[1], p3.f[1]);
        d[2] = sp.Spline(p0.f[2], p1.f[2], p2.f[2], p3.f[2]);
        const MeshPoint& q0 = e->b[prev];
#if 0 // 2026-12-15 (iteration 228): MeshVec renamed MeshPoint (unk_4b83a0.h has a MeshVec)
        MeshVec* nb = e->b; // fakematch: a pointer local read twice is not copy-propagated, so the idx term addresses [idx*12 + b]
        const MeshVec& q1 = nb[nb ? idx : idx]; // fakematch: second (folded) read of nb, see above
#endif
        MeshPoint* nb = e->b; // fakematch: a pointer local read twice is not copy-propagated, so the idx term addresses [idx*12 + b]
        const MeshPoint& q1 = nb[nb ? idx : idx]; // fakematch: second (folded) read of nb, see above
        const MeshPoint& q2 = e->b[nxt];
        const MeshPoint& q3 = e->b[nxt2];
        d[3] = sp.Spline(q0.f[0], q1.f[0], q2.f[0], q3.f[0]);
        d[4] = sp.Spline(q0.f[1], q1.f[1], q2.f[1], q3.f[1]);
        d[5] = sp.Spline(q0.f[2], q1.f[2], q2.f[2], q3.f[2]);
#endif
        const Vec3& p0 = e->a[prev];
        const Vec3& p2 = e->a[nxt];
        const Vec3& p3 = e->a[nxt2];
        const Vec3& p1 = e->a[idx];
        float* d = e->dst;
        d[0] = sp.Spline(p0.x, p1.x, p2.x, p3.x);
        d[1] = sp.Spline(p0.y, p1.y, p2.y, p3.y);
        d[2] = sp.Spline(p0.z, p1.z, p2.z, p3.z);
        const Vec3& q0 = e->b[prev];
        Vec3* nb = e->b; // fakematch: a pointer local read twice is not copy-propagated, so the idx term addresses [idx*12 + b]
        const Vec3& q1 = nb[nb ? idx : idx]; // fakematch: second (folded) read of nb, see above
        const Vec3& q2 = e->b[nxt];
        const Vec3& q3 = e->b[nxt2];
        d[3] = sp.Spline(q0.x, q1.x, q2.x, q3.x);
        d[4] = sp.Spline(q0.y, q1.y, q2.y, q3.y);
        d[5] = sp.Spline(q0.z, q1.z, q2.z, q3.z);
        float* e2 = e->dst; float q = e2[5]*e2[5] + e2[4]*e2[4] + e2[3]*e2[3];
        int bits = *(int*)&q;
        int r = g_reciprocalSqrtTable[(bits >> 12) & 0xfff] + 0x3f800000 + (-(int)((bits * 2 + 0x81000001U) & 0xfe000000) >> 2);
        r &= 0x7fffffff;
        float inv = *(float*)&r;
        *(Vec3*)&e2[3] *= inv; // 2026-12-24 (iteration 338): the normal scaled as a Vec3
    }
}


// 2026-12-24 (units): from here on the former src/unk_4024f0.cpp, the same object of the original (no ctype guard between them).
// VC6 <string>/<stdexcept> instantiations at the start of the image (see include/unk_4024f0.h).

template class std::basic_string<char>;

// FUNCTION: RALLYTROPHY 0x4024f0
// SYMBOL: ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z
// std::string::assign(const string&, pos, n)
typedef void Inst_4024f0();

// FUNCTION: RALLYTROPHY 0x402700
// SYMBOL: ?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z
// std::string::_Tidy(bool)
typedef void Inst_402700();

// FUNCTION: RALLYTROPHY 0x402960
// SYMBOL: ?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z
// std::string::_Eos(size_t)
typedef void Inst_402960();

// FUNCTION: RALLYTROPHY 0x402980
// SYMBOL: ?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z
// std::string::_Grow(size_t, bool)
typedef void Inst_402980();

// FUNCTION: RALLYTROPHY 0x402ab0
// SYMBOL: ?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z
// std::string::_Copy(size_t)
typedef void Inst_402ab0();

// FUNCTION: RALLYTROPHY 0x402bd0
// SYMBOL: ?_Split@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
// std::string::_Split()
typedef void Inst_402bd0();

// FUNCTION: RALLYTROPHY 0x402aa0
// SYMBOL: ?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ
// std::string::max_size()
typedef void Inst_402aa0();

// 2026-12-24 (iteration 343): runtime_error, as the ThrowInfo records of the image say (was std::logic_error, UseLogicError). Previous lines: commit 34835ac4.
// Forces the implicit std::runtime_error members into this object.
void UseRuntimeError(const std::runtime_error& e, std::runtime_error* p)
{
    std::runtime_error copy(e);
    delete p;
    throw copy;
}

// FUNCTION: RALLYTROPHY 0x402750
// SYMBOL: ??1runtime_error@std@@UAE@XZ
// std::runtime_error::~runtime_error
typedef void Inst_402750();

// FUNCTION: RALLYTROPHY 0x4027d0
// SYMBOL: ??_Gruntime_error@std@@UAEPAXI@Z
// std::runtime_error scalar deleting destructor
typedef void Inst_4027d0();

// FUNCTION: RALLYTROPHY 0x4027f0
// SYMBOL: ??0runtime_error@std@@QAE@ABV01@@Z
// std::runtime_error copy constructor
typedef void Inst_4027f0();
