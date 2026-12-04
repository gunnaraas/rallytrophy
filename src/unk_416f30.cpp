// Stage animals/props (0x416f30 group).
#include "unk_416f30.h"
#include <string>
#include <stdlib.h>
#include <math.h>
#include "rallytrophy.h"
#include "unk_481390.h"
#include "unk_418570.h"
#include "scene_object.h"

#define AT_(T, off) (*(T*)((char*)this + (off)))
extern int DAT_00501454, DAT_00501458, DAT_0050131c;
extern char DAT_005084f4[];            // _itoa scratch buffer (stage number; only PropStage::Load uses it)
// Opaque stage-side helpers (not yet typed): checkpoint lookup 0x414dc0, ModelFile 0x4af950/0x4afe20,
// animal object 0x401c10/0x401cf0 and its mesh list (0x4a6800).
struct ModelBlob;
struct AnimalObj {                                                             // 0x20 bytes
    AnimalObj();                                                               // 0x401c10
    void Init(ModelBlob* m);                                                   // 0x401cf0
    int active;
    int pad[2];
    BYTE* model;
    BYTE pad10[0x10];
};
struct PropVirt { virtual ~PropVirt(); };                                      // scene object: slot 0 = deleting dtor
struct PropObjVec {                                                            // vector<object*> layout, no destructor
    int alloc;
    PropVirt** first;
    PropVirt** last;
    PropVirt** end;
    int Size() const { return first == 0 ? 0 : last - first; }
};
struct ModelBlob {                                                             // loaded .bmf (0x80 bytes)
    ModelBlob(const char* path, const char* dir, void* cache, void* mats, int flag); // 0x4af950
    ~ModelBlob();                                                              // 0x4afe20
    BYTE raw[0x48];
    PropObjVec objects;
    BYTE tail[0x80 - 0x58];
};
struct StageCheckpointLookup { void* Nearest(const float* pos, int flag); };                // 0x414dc0 (thiscall, ret 8)
struct MeshContainer { unsigned char* At(int i); };                                    // 0x4a6800 (thiscall, ret 4)

extern int DAT_004f6048;
extern float DAT_004e138c;

static __forceinline void Reserve(std::vector<void*>& v, unsigned n) { v.reserve(n); }

// FUNCTION: RALLYTROPHY 0x417430
// 2026-12-04: matched by writing the 0x1378 centre through a Vec3 view (cx/cy/cz are adjacent floats); the cy store then schedules before the ptrs load.
void PropStage::Reset()
{
    // fakematch: cx/cy/cz written through one 3-float view (a float* pair also works) put the cy store ahead of the
    // ptrs._First load as in the original; plain member stores in any order stay 16 bytes off.
    struct V { float x, y, z; }& c = *(V*)&cx;
    c.y = 0;
    f136c = -1;
    f1370 = 0;
    f1374 = 0;
    c.z = 0;
    c.x = 0;
    f139c = 0;
    Reserve(ptrs, 256);
    f13f4 = 0;
    for (unsigned i = 0; i < props.size(); i++)
        props[i].flag = 1;
}
// PE transcription preserves the original stack-spilled vector components and x87 evaluation order.
// NONMATCHING: RALLYTROPHY 0x417e60
// 124 vs 120 bytes: original loads p->x straight and copies y/z through int stack temps and spills dz; we int-copy x as well. Tried Vec3, POD copies, float locals (about 12 variants).
// 2026-12-03: 2-float struct copy of y,z gives 116 bytes but 13 insns differ (worse); dz store `fst [esp+8]` is dead and gets eliminated by every dead-store form tried.
// 2026-12-03 (overnight loop): ~27 more variants (x read from p[0] + {y,z} struct, 3-float struct, int copies, union/array/pointer-aliased dz stores, q.y = dz): 2-float struct = 116 bytes/13 insns; 3-float struct re-adds the x copy (126); only a volatile dz store reaches 120 bytes (28 differing, fakematch, not exact so not kept). Original frame has 3 slots with dz spilled into the y slot.
int PropStage::NearSphere(const float* p, float r)
{
    int hit = 0;
    if (f136c != -1) {
        struct V { float x, y, z; } q = *(const V*)p;
        float dx = q.x - cx;
        float dy = q.y - cy;
        float dz = q.z - cz;
        if (dx * dx + dy * dy + dz * dz <= r * r)
            hit = 1;
    }
    return hit;
}

// Layout twin of std::vector<StageProp>: 0x417ee0 is its insert(pos, n, x), emitted out of line (the loader
// calls it), with _Construct (0x418220) and the per-element _Destroy (empty, folded to 0x402c90) as calls.
struct PropVec {
    char alloc;
    StageProp* first;
    StageProp* last;
    StageProp* end;
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    void Ins(StageProp* P, unsigned int M, const StageProp& X);  // 0x417ee0
};
// allocator.destroy(p): a thiscall on the element that the linker folded into the empty function 0x402c90.
struct PropElem : StageProp {
    void Destroy();                                              // never defined here
};
#define PROP_VEC(v) ((PropVec*)&(v))

// The in-class body of StageProp::operator= (inlined at two of the three copy loops).
static inline void CopyProp(StageProp* d, const StageProp* src)
{
    d->v[0] = src->v[0];
    d->v[1] = src->v[1];
    d->v[2] = src->v[2];
    d->v[3] = src->v[3];
    d->v[4] = src->v[4];
    d->v[5] = src->v[5];
    d->v[6] = src->v[6];
    int f = src->flag;
    *(int*)&d->v[7] = *(const int*)&src->v[7];
    d->flag = f;
}

// NONMATCHING: RALLYTROPHY 0x417ee0
// SYMBOL: ?Ins@PropVec@@QAEXPAUStageProp@@IABU2@@Z
// 797 vs 818 bytes: the three branches, calls and loops are in place. Open: M lives in esi (ours edi, swapped with
// last), and the two inlined element copies address the element from +0x14 (ours +0x8); a plain-order copy helper
// and a derived operator= twin did not change that.
// Tried 2026-10-30 night: cached last/M locals, M-first compares, int-typed/reordered/by-reference CopyProp bodies, P+M hoist, else-without-guard; none moved M/last registers or the +0x14 element base (int copies and reversed order made it worse); 3rd-loop lea base still differs.
// Tried 2026-11-01 re-pass (baseline 132 insns differ): S10Vec volatile first, self-pointer last, volatile M/X, sz local, M-first cmp, raw/ref/local-src/hoisted-flag/reversed/indexed copy loops, *F=X in last loop; best 99-103 only by changing byte count or structure (rejected); register swap M/last and the +0x14 copy base unchanged.
// Tried 2026-11-11: the real std::vector<T>::insert instance (as for 0x416a40) with a twin element type. It needs
// operator= inlined at two sites and called at the third (true with 6-7 copy statements, e.g. one 3- or 4-float
// sub-struct plus single floats; 9 single copies give two calls, two sub-structs none) and the element anchored at
// +0x14 (4-float sub-struct first). Best layouts still swap M and last (esi/edi), the same residual as this body.
// 2026-11-13 pass: third branch reads `last` once into a local (Oe, as the STL's _Oend): M/last swap fixed, 132 -> 94 insns differ, 797 -> 804 bytes. Left: third-loop copy_backward element copy (original biases pointers at +0x14, 5 insns less) and the P+M fill loop.
// Follow-up: the original calls operator= only at the last of its three sites (calls N C C C D F C C C =). Nine single
// copies (the layout its _Construct/operator= helpers show) give calls at both fill sites here; {3-float, 2-float
// sub-structs + singles} gives the original's pattern but different copy code. Not moved by: how the instance is
// forced (address-of, push_back, insert, resize), earlier fill/copy_backward/operator= uses, ten operator= shapes.
// 2026-11-20 (agent, ~33 compiles, not merged): real std::vector<Elem>::insert instance again. Only the element
// `struct { P4 a; float v[3]; Pr pr; }` (P4 = float[4], Pr = {float; int}; 36 bytes) with
// `operator=(o) { a = o.a; v[0..2] singly; pr = o.pr; }` gives the original's call pattern (N C C C D F C C C =,
// operator= out of line at the last site only) and the +0x14 element base, but 830 bytes / 423 differing: its inlined
// copy moves P4 through a pointer temp where the original loads the int pair first, then seven single floats. Nine
// singles: 2 calls (754); implicit operator=: rep movs (714). A compiled predecessor or moving the instance changes
// nothing for any shape. Next: an operator= spelling as cheap as that one that copies seven singles.
void PropVec::Ins(StageProp* P, unsigned int M, const StageProp& X)
{
    if ((unsigned int)(end - last) < M) {
        unsigned int N = Size() + (M < Size() ? Size() : M);
        int An = (int)N;
        if (An < 0)
            An = 0;
        StageProp* S = (StageProp*)operator new(An * sizeof(StageProp));
        StageProp* Q = S;
        StageProp* F;
        for (F = first; F != P; ++Q, ++F)
            ConstructProp(Q, F);
        StageProp* G = Q;
        for (unsigned int n = M; 0 < n; --n, ++G)
            ConstructProp(G, &X);
        StageProp* D = Q + M;
        for (F = P; F != last; ++D, ++F)
            ConstructProp(D, F);
        for (F = first; F != last; ++F)
            ((PropElem*)F)->Destroy();
        operator delete(first);
        end = S + N;
        last = S + Size() + M;
        first = S;
    } else if ((unsigned int)(last - P) < M) {
        StageProp* D = P + M;
        StageProp* F;
        for (F = P; F != last; ++D, ++F)
            ConstructProp(D, F);
        StageProp* G = last;
        for (unsigned int n = M - (last - P); 0 < n; --n, ++G)
            ConstructProp(G, &X);
        for (F = P; F != last; ++F)
            CopyProp(F, &X);
        last += M;
    } else if (0 < M) {
        StageProp* Oe = last;
        StageProp* D = Oe;
        StageProp* F;
        for (F = Oe - M; F != Oe; ++D, ++F)
            ConstructProp(D, F);
        StageProp* B = last;
        StageProp* E = last - M;
        while (E != P)
            CopyProp(--B, --E);
        for (F = P; F != P + M; ++F)
            *F = X;
        last += M;
    }
}

// FUNCTION: RALLYTROPHY 0x4182e0
BoundsNode::BoundsNode()
{
    left = 0;
    right = 0;
    count = 0;
    indices = 0;
}

// FUNCTION: RALLYTROPHY 0x418300
// The empty-destructor local shifts the unwind state of the child deletes to 1, as in the original.
BoundsNode::~BoundsNode()
{
    NodeTag0 g;
    if (left)
        delete left;
    if (right)
        delete right;
}

// Moves the triangles whose selected vertex lies above the box midpoint on `axis` to the front.
// FUNCTION: RALLYTROPHY 0x418370
// Was: 187 vs 189 bytes (now 189, 8 differing bytes), 14 insns differ (was 188, 68): original reads max/min as axis*4 offsets (shared lea) and runs the loop as guarded do-while with n and tris spilled. Tried do-while, hoisted tris/count, ushort shift local.
// 2026-12-03: guarded index loop (`if (i > 0)` around `for (j < i)`), `int idx`, `Tri* tris` hoisted before the guard, int shift
// give the original's body and spill layout; left: original loads indices into ecx and copies to edi/esi (+2 bytes), count/shift swap edx/eax. ~250 variants.
// 2026-12-04 loop: declaring `short* src = indices;` BEFORE `short* dst = indices;` closed the size gap (187 -> 189, 126 -> 18 differing bytes); all 120 orderings of the five top locals tried, none beat 18 (edx/eax swap and edi/esi copy order remain).
// 2026-12-04 i2: counted loop `for (int j = 0; left; left--, j++)` with `int left = i;` fixed the edx/eax swap (18 -> 8 differing bytes); left: `mov edi,ecx` sits after `and ebx,0xffff` in the original (~60 more variants).
// 2026-12-04 rung 10: exact. No hand-walked pointers at all: one `short* idxs = indices;` and a plain swap of idxs[j] with idxs[n]
// (VC6 strength-reduces both into the esi/edi pointers itself and then copies them after the hoisted `and ebx,0xffff`).
int BoundsNode::PartitionAxis(int axis, const TriMesh* mesh)
{
    int sh = axis * 4;
    float mid = (max[axis] + min[axis]) * DAT_004e138c;
    int n = 0;
    int i = count;
    Tri* tris = mesh->tris;
    if (i > 0) {
        short* idxs = indices;
        int left = i;
        for (int j = 0; left; left--, j++) {
            int idx = idxs[j];
            const Tri& t = tris[idx];
            const TVert* v = t.v[(t.sel >> sh) & 3];
            if ((&v->x)[axis] > mid) {
                idxs[j] = idxs[n];
                idxs[n] = idx;
                n++;
            }
        }
    }
    return n;
}


// FUNCTION: RALLYTROPHY 0x418430
// Matched 2026-12-03: early `return false` first (separate xor al,al tails), `while (1)` with plain ++/compares, and
// ScenePoint ext declared then assigned (`ext = max; ext -= min;`: x subtract first, y/z dword-copied) with `axis = 1` before `ext.x = ext.y`.
bool BoundsNode::Split(const TriMesh* mesh)
{
    if (count < DAT_004f6048)
        return false;
    ScenePoint ext;
    ext = *(const ScenePoint*)max;
    ext -= *(const ScenePoint*)min;
    int axis = 0;
    if (ext.y > ext.x) {
        axis = 1;
        ext.x = ext.y;
    }
    if (ext.z > ext.x)
        axis = 2;
    int tries = 0;
    int n;
    while (1) {
        n = PartitionAxis(axis, mesh);
        if (n > 1 && n < count - 1)
            break;
        axis++;
        if (axis > 2)
            axis = 0;
        tries++;
        if (tries >= 3)
            return false;
    }
    left = new BoundsNode;
    right = new BoundsNode;
    left->indices = indices;
    left->count = n;
    right->indices = indices + n;
    right->count = count - n;
    return true;
}



// FUNCTION: RALLYTROPHY 0x418220
void __cdecl ConstructProp(StageProp* dst, const StageProp* src)
{
    if (dst) {
        dst->v[0] = src->v[0];
        dst->v[1] = src->v[1];
        dst->v[2] = src->v[2];
        dst->v[3] = src->v[3];
        dst->v[4] = src->v[4];
        dst->v[5] = src->v[5];
        dst->v[6] = src->v[6];
        dst->v[7] = src->v[7];
        dst->flag = src->flag;
    }
}

// FUNCTION: RALLYTROPHY 0x418270
// SYMBOL: ??4StageProp@@QAEAAU0@ABU0@@Z
StageProp& StageProp::operator=(const StageProp& s)
{
    const StageProp* src = &s;
    v[0] = src->v[0];
    v[1] = src->v[1];
    v[2] = src->v[2];
    v[3] = src->v[3];
    v[4] = src->v[4];
    v[5] = src->v[5];
    v[6] = src->v[6];
    int f = src->flag;
    *(int*)&v[7] = *(const int*)&src->v[7];
    flag = f;
    return *this;
}

// Path strings of PropStage::Load: assign (0x4024f0) and append (0x403ba0) out of line, destructor 0x430720.
struct PropPath {
    PropPath(const std::string& x) : alloc(*(const std::allocator<char>*)&x) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~PropPath() { ((std::string*)this)->~basic_string(); }
    void Tidy(bool built);                                               // 0x402700
    PropPath& Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    PropPath& Append(const char* s, unsigned int n);                     // 0x403ba0
    PropPath& operator+=(const char* s) { return Append(s, strlen(s)); }
    const char* c_str() const { return ptr == 0 ? "" : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// Loop locals of PropStage::Load (both have empty destructors: cleanup states 2 and 3).
struct LoadProp { float v[6]; float length; int checkpoint; int flag; ~LoadProp() {} };   // StageProp layout
struct LoadVec3 { float x, y, z; ~LoadVec3() {} };
struct LoadCheckpoint { BYTE pad[0x44]; int index; };
extern float DAT_004e138c;                                                    // 0.5f

static __forceinline void AppendProp(PropVec* v, const StageProp& p) { StageProp* e = v->last; v->Ins(e, 1, p); }
/* FUNCTION: RALLYTROPHY 0x416f30 */
// Matched 2026-11-17. Levers: the 0.5f literal (not DAT_004e138c, which made VC6 fld the constant first) with the x
// sum in a local `sx`; operand order of the x/z midpoint sums; StageNearestCheckpoint (0x414dc0) and MeshAt (0x4a6800)
// are thiscall member calls; Ins through AppendProp (v->last); the sqrt assigned back into dx (`fstp st(2)` tail).
// 2026-12-04 rung 0: fixed 1 relocation target (_itoa buffer DAT_005084f4, not DAT_00508440).
// Loads data/stage<N>.apf props, then models/animal_run.bmf.
void PropStage::Load()
{
    AT_(void*, 0x13a4) = 0;
    if (DAT_00501454 == 0 && DAT_00501458 == 0 && DAT_0050131c != 0) {
        PropPath path(AT_(std::string, 8));
        path += "data/stage";
        path += _itoa(AT_(int, 4), DAT_005084f4, 10);
        path += ".apf";
        if (!File::Exists(path.c_str()))
            return;
        {
            File f(path.c_str(), 0x81);
            int magic, ver;
            f.Read(&magic, 4);
            f.Read(&ver, 4);
            if (magic == 0x2122 && ver == 100) {
                int count;
                f.Read(&count, 4);
                for (int i = 0; i < count; i++) {
                    LoadProp prop;                       // two 12-byte reads: segment start and end
                    f.Read(&prop, 0xc);
                    f.Read(&prop.v[3], 0xc);
                    LoadVec3 mid;
                    float sx = prop.v[3] + prop.v[0];
                    mid.y = prop.v[1] + prop.v[4];
                    mid.z = prop.v[5] + prop.v[2];
                    mid.x = sx * 0.5f;
                    mid.y *= 0.5f;
                    mid.z *= 0.5f;
                    LoadCheckpoint* cp = (LoadCheckpoint*)((StageCheckpointLookup*)this)->Nearest(&mid.x, 0);
                    if (cp) {
                        float dx = prop.v[3] - prop.v[0];
                        float dz = prop.v[5] - prop.v[2];
                        prop.checkpoint = cp->index;
                        prop.flag = 1;
                        dx = (float)sqrt(dz * dz + dx * dx);
                        prop.length = dx;
                        AppendProp(PROP_VEC(props), *(const StageProp*)&prop);
                    }
                }
            }
            f.Close();
            PropPath model(AT_(std::string, 8));
            model += "models/animal_run.bmf";
            PropPath tex(AT_(std::string, 8));
            tex += "textures/";
            ModelBlob m(model.c_str(), tex.c_str(), &AT_(BYTE, 0xd4), &AT_(BYTE, 0x98), 0);
            AnimalObj* a = new AnimalObj;
            AT_(AnimalObj*, 0x13a4) = a;
            a->Init(&m);
            for (int k = 0; k < m.objects.Size(); k++) {
                PropVirt* o = m.objects.first[k];
                if (o)
                    delete o;
            }
            a->active = 1;
            *(int*)(a->model + 8) = 0x7f;
            BYTE* mesh = ((MeshContainer*)(a->model + 0x124))->At(0);
            std::vector<int**>& parts = *(std::vector<int**>*)(mesh + 0x30);
            for (unsigned i = 0; i < parts.size(); i++)
                *(unsigned*)((BYTE*)*(*(int*** volatile*)((BYTE*)&parts + 4))[i] + 0x98) |= 4;
        }
    }
}
