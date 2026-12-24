// Collision model helpers (0x419f00, 0x41b190-0x41b990).
// 2026-12-14 (TU merge): unk_419f30.cpp (ColModel ctor 0x419f30) and unk_41a890.cpp (ctor 0x41a890) merged in. Evidence: both sit between this file's 0x419f00 and 0x41b190 in the original's address order (interleave); no mutable object is shared. The two ColModel ctors now need `// SYMBOL:` markers; the duplicate V3D/LV/LT/LL definitions were dropped. Bytes identical (ColModel 0x419f30 still 2380 bytes / 761 differing).
// 2026-12-14 (TU split, iteration 172): the tail 0x41b7f0..0x41b990 (ColHolder, ColPtr) is a different TU (pair 0x41b7c0 ends this one at 0x41b730): moved to unk_41b7f0.cpp. The interleave above (0x419f30/0x41a890 between this file's functions) is within one segment and still holds.
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): CStr's shared std::string part
#include "unk_419f00.h"
#include <math.h>
// Collision model constructor (0x419f30): filters triangles of a source mesh, welds vertices, builds the edge table.
#include <stdexcept>
#include <string.h>
#include "unk_419f30.h"
#include "unk_414330.h"
#include "x87_cross.h"
// Collision model built from an axis-aligned box (0x41a890).
#include "unk_41a890.h"

extern "C" void fun_004bd000(void* p);
extern float DAT_004e1348;
struct ColSrc { int f[11]; char flag; };
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): BEHAVIOUR FIX: the destructor is std::string's (`~basic_string() {_Tidy(true); }`, the shared
// XStringRep's TidyIn): the empty one never freed the "missing collision model" temporary of the throw. Old lines:
#if 0
struct CStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
#endif
struct ColString : XStringRep {
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
#endif
    ColString(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
#if 0 // 2026-12-17 (iteration 261): BEHAVIOUR FIX (above). Old line:
    ~CStr() {}
#endif
    ~ColString() { TidyIn(true); }
};
#pragma comment(linker, "/alternatename:?Grow@ColString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@ColString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct ErrStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Assign(const ColString& x, unsigned int pos, unsigned int n);
    ErrStr(const ColString& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~ErrStr();
};
#pragma comment(linker, "/alternatename:?Assign@ErrStr@@QAEXABUColString@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")
class ColLogicError : public std::exception {
public:
    ColLogicError(const ColString& s) : std::exception(""), str(s) {}
    virtual ~ColLogicError();
    ErrStr str;
};

extern "C" void fun_004bd000(void* p);
extern float DAT_004e134c, DAT_004e1348;
extern int g_colModelVertexCount, g_colModelTriangleCount, g_colModelIntCount;  // 0x508504, 0x508508, 0x50850c

// Raw view of a ColTri (0x40 bytes).
struct ColTriRaw {
    float center[3], radius;     // 0x00 (bounding sphere)
    short id;                    // 0x10
    short pad12;
    int pad14;
    float n[3];                  // 0x18
    float d;                     // 0x24
    int v[3];                    // 0x28
    int e[3];                    // 0x34
};
// 2026-12-15 (iteration 230): V3D / DV3 retired (the Sub calls are Vec3::operator- 0x414330; both sites write the operator as temporaries inside X87Cross( ... ), exact; ehcheck finding of iteration 219 gone):
#if 0
struct V3D { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330, returns its out pointer
struct DV3 { float v[3]; ~DV3() {} };
#endif
struct EdgeEnt { int lo, hi, id; };

// Local element types with user ctor+dtor so new[] goes through the EH vector-ctor helper.
struct LV { int pad; float x, y, z; LV() {} ~LV() {} };
struct LT { char pad[0x40]; LT() {} ~LT() {} };
// 2026-12-22 (iteration 290): LL retired: the centres are allocated as Vec3 (include/unk_419f00.h, ColModel::centers).
// Old line (commit a82c2e9):
#if 0
struct LL { float x, y, z; LL() {} ~LL() {} };
#endif

// tris[i] re-read through this->tris (the original reloads it after SetTriple/Sub/X87Cross).
#define TR (((ColTriRaw*)tris)[i])
// Edge-table insert, unrolled three times in the original (no k loop).
// 2026-12-18 (iteration 264): the insert is the inline function EdgeId (below); the macro is unused. Old lines:
#if 0
#define EDGE(K, LO, HI) { \
            EdgeEnt* e = (EdgeEnt*)(table + remap[LO] * 3); \
            int id; \
            while (1) { if (e->id == 0) break; if (e->lo == LO && e->hi == HI) break; e++; } \
            id = e->id; if (id == 0) { id = next; e->id = id; e->lo = LO; next++; e->hi = HI; } \
            TR.e[K] = id; }
#endif

extern float DAT_004e1348, DAT_004e138c;
struct P3 { float x, y, z; P3() {} ~P3() {} P3 operator-(const P3& o) const; }; // operator- is 0x414330
// Triangle layout inside ColModel::tris: vertex pointers at 0x28, edge-int pointers at 0x34.
struct CT { char p0[0x28]; TVert* v[3]; int* e[3]; };
// Local element types with user ctor+dtor so new[] goes through the EH vector-ctor helper (0x4c11f4).
#define VP(v) (*(ScenePoint*)&(v)->x)
#define T(k) (((CT*)tris)[k])

// 2026-12-18 (iteration 264): edge-table lookup/insert for one triangle edge (lo < hi), returns the edge id (1-based).
// `id` is set only on the match path (0 otherwise), and the insert tests `id`: VC6 then threads the search loop's
// empty-slot exit straight into the insert (the original's `je` past the found-path test) and reloads `next` on both
// paths; the old `id = e->id; if (id == 0)` form joined both exits at the found test (5 bytes short, `next` hoisted).
static inline int EdgeId(EdgeEnt* e, int lo, int hi, int& next)
{
    int id = 0;
    while (1) {
        if (e->id == 0) break;
        if (e->lo == lo && e->hi == hi) { id = e->id; break; }
        e++;
    }
    if (id == 0) { id = next; e->id = id; next++; e->lo = lo; e->hi = hi; }
    return id;
}
static __forceinline float PlaneD(const ScenePoint& a, const ColVec& n) { return a.z * n.z + a.y * n.y + a.x * n.x; }

// FUNCTION: RALLYTROPHY 0x419f00
// SYMBOL: ??HScenePoint@@QBE?AU0@ABU0@@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??HVec3@@QBE?AV0@ABV0@@Z
ScenePoint ScenePoint::operator+(const ScenePoint& other) const
{
    return ScenePoint(x + other.x, y + other.y, z + other.z);
}
// FUNCTION: RALLYTROPHY 0x419f30
// SYMBOL: ??0ColModel@@QAE@PAXH@Z
// 2026-12-22 (iteration 302): exact (18 -> 0). The two address adds (PlaneD's vertex, the centre) are ordered by the numbers of
// their temps, and those count the distinct expressions before them (NOTES iterations 300-302). What moved them: the squared length's
// float conversion (EdgeLengthSq, +1); V and W read back from the members after the allocations (+2 for the centres); and
// `tris[i].` reads (the sibling 0x41a890's spelling) in the edge and edge-pointer loops, which push the numbers one block of 32 up.
// The centre is copied whole, as in the sibling 0x41a890.
// 2026-12-22 (iteration 302): ehcheck, open: the state 0 funclet calls ~CStr, the original std::string's destructor 0x430720 (seen now that
// the function is exact; an out-of-line ~CStr aliased to it breaks the match, 4 bytes).
// fakematch: 2026-12-22 (iteration 302): EdgeLengthSq is Vec3::SquaredLength with an explicit float conversion of the sum (as Vec3::Length
// has). The original probably has it in the class; there it changes no other function except StageConfigLoader::LoadConfig 0x411600
// (exact -> 3 bytes, a register tie), so it is a file-local helper here.
// History: analysis/history/unk_419f00.md
// 2026-12-23 (iteration 332): ehcheck finding gone. The local std::string stand-in CStr is renamed ColString: under the name CStr its destructor
// resolved to the real char* wrapper's (0x4bc8b0); it is std::string's (0x430720), as in iteration 231 (VidString). Previous lines: commit b86f1ed4.
static inline float EdgeLengthSq(const Vec3& v) { return (float)(v.x * v.x + v.y * v.y + v.z * v.z); }

ColModel::ColModel(void* meshp, int)
{
    ColSrcMesh* mesh = (ColSrcMesh*)meshp;
    int z = 0;
    root = (TriNode*)z;
    int srcT;
    if (mesh->nVerts == 0 || (srcT = mesh->nTris) == 0) {
        throw ColLogicError(ColString("missing collision model"));
    }
#define VM mesh
    pad24 = 1;
    nVerts = z;
    nTris = z;
    int* remap = new int[mesh->nVerts];
    int* triOk = new int[srcT];
    memset(remap, 0, mesh->nVerts * 4);
    memset(triOk, 0, srcT * 4);
    ColSrcTri* st = VM->tris;
    ColSrcTri* tp = VM->tris;
    { int i;
    for (i = 0; i < srcT; i++, tp++) {
        if (tp->obj->kind < 0x11) {
            int ic = tp->c, ia = tp->a, ib = tp->b;
            // 2026-12-18 (iteration 265): ColSrcMesh::verts is a Vec3* (include/unk_419f30.h): `&vb[ib]` replaces the
            // `(Vec3*)(vb + ib * 3)` casts. Previous lines: commit 2bc50c0 (`float* vb = VM->verts;`).
            Vec3* vb = VM->verts;
            // 2026-12-18 (iteration 264): the edge vectors are one Vec3 d (copy, -=, SquaredLength). d shares the first Sub
            // temporary's 12-byte slot (ebp-0x48, y/z at -0x44/-0x40 as in the original), VC6 forwards d.x from p2 and copies
            // y/z with integer moves: the int iy/iz bit copies are gone (645 -> 471). Previous lines: commit 26f2d14 (`int iy = ((int*)p2)[1]`).
            Vec3* p2 = &vb[ib];
            Vec3 d = *p2;
            Vec3* p1 = &vb[ia];
            d -= *p1;
            if (EdgeLengthSq(d) > DAT_004e134c) {
                Vec3* p3 = &vb[ic];
                d = *p3;
                d -= *p2;
                if (EdgeLengthSq(d) > DAT_004e134c) {
                    d = *p1;
                    d -= *p3;
                    if (EdgeLengthSq(d) > DAT_004e134c) {
                        nTris++;
                        triOk[i] = 1;
                        remap[tp->a] = 1;
                        remap[tp->b] = 1;
                        remap[tp->c] = 1;
                    }
                }
            }
        }
    }
    }
    int next = 1;
    { int i;
    for (i = 0; i < VM->nVerts; i++) {
        if (remap[i] != 0) {
            remap[i] = next++;
            nVerts++;
        }
    }
    }
    // 2026-12-22 (iteration 302): V and W are read back from the members. Previous lines: commit 00cef655 (`ColVert* V = verts = ...`).
    verts = (ColVert*)new LV[nVerts];
    ColVert* V = verts;
    wverts = (ColVert*)new LV[nVerts];
    ColVert* W = wverts;
    tris = (ColTri*)new LT[nTris];
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
    centers = (ColLocal*)new LL[nTris];
#endif
    centers = new Vec3[nTris];
    { int i;
    for (i = 0; i < VM->nVerts; i++) {
        int id = remap[i];
        if (id != 0) {
            // 2026-12-18 (iteration 265): the vertex copies are Vec3 assignments (the sibling 0x41a890's own wverts copy
            // `VP(&wverts[i]) = VP(&V[i])`), read straight from VM->verts[i]: same bytes as the int bit copies, no int casts.
            // Previous lines: commit 2bc50c0 (`float* s = VM->verts + i * 3; int* si = (int*)s; ... li[0] = si[0]; ...`).
            ColVert* lv = &V[id - 1];
            VP(lv) = VM->verts[i];
            lv->pad = 0;
            VP(&W[id - 1]) = VP(lv);
            W[id - 1].pad = 0;
        }
    }
    }
    ColTriRaw* t = (ColTriRaw*)tris;
    int k = 0;
    { int i;
    for (i = 0; i < srcT; i++) {
        if (triOk[i] != 0) {
            t[k].v[0] = remap[st[i].a] - 1;
            t[k].v[1] = remap[st[i].b] - 1;
            t[k].v[2] = remap[st[i].c] - 1;
            t[k].id = (short)st[i].obj->kind;
            k++;
        }
    }
    }
    delete triOk;
    memset(remap, 0, nVerts * 4);
    { int i;
    for (i = 0; i < nTris; i++) {
        int a = t[i].v[0], b = t[i].v[1], c = t[i].v[2];
        int m1 = a < b ? a : b;
        int m2 = b < c ? b : c;
        if (c < a) a = c;
        remap[m1]++;
        remap[m2]++;
        remap[a]++;
    }
    }
    int total = 0;
    { int i;
    for (i = 0; i < nVerts; i++) {
        int n = remap[i];
        remap[i] = total;
        total += n;
    }
    }
    // the prefix sums stay in `remap` (original keeps the base pointer in a separate local)
    EdgeEnt* table = new EdgeEnt[total];
    memset(table, 0, total * sizeof(EdgeEnt));
    next = 1;
    { int i;
    for (i = 0; i < nTris; i++) {
        int a = TR.v[0]; int c = TR.v[2]; int b = TR.v[1];
        // 2026-12-22 (iteration 289): tr is the triangle record's own type ColTri (as the exact sibling 0x41a890's
        // `ColTri* t = &tris[i];`), not the ColTriRaw view: same bytes. The a / b / c reads keep TR (the v slots still hold
        // vertex indices here). Old line (commit bb307e9):
#if 0
        ColTriRaw* tr = &TR;
#endif
        ColTri* tr = &tris[i];
        // 2026-12-18 (iteration 264): typed stores (ColTri::v are ColVert*), Vec3 vertex pointers, table as EdgeEnt[], the
        // centre copy from tris[i].c, the edge inserts through EdgeId: identical bytes except EdgeId (see there). Previous
        // lines: commit 26f2d14 (`tr->v[k] = (int)((char*)wverts + a * 0x10)`, float* pa/pb/pc, EDGE(K, LO, HI)).
        // 2026-12-18 (iteration 265): the world and local vertex arrays through loop-body pointers wv / vv (the sibling 0x41a890
        // writes `ColVert* wv = wverts;` before its vertex stores): the four leas then take the original's [a*16 + base]
        // order (22 -> 18). Previous lines: commit 2bc50c0 (`tris[i].v[0] = &wverts[a];`, `&VP(&verts[b])`).
        ColVert* wv = wverts;
        tris[i].v[0] = &wv[a];
        tris[i].v[1] = &wv[b];
        tris[i].v[2] = &wv[c];
        ColVert* vv = verts;
        Vec3* pb = &VP(&vv[b]);
        Vec3* pc = &VP(&vv[c]);
        Vec3* pa = &VP(&vv[a]);
        ((SceneSphere*)tr)->SetTriple(pa, pb, pc);
        // 2026-12-22 (iteration 302): radius, id and the normal pointer through tris[i], as in 0x41a890. Previous lines: commit 00cef655 (`tr->`).
        if (tris[i].radius == DAT_004e134c) {
            tris[i].id = 0x13;
            pad24 = 0;
#if 0 // 2026-12-22 (iteration 289): the ColTriRaw view's n[3]; old lines (commit bb307e9):
            tr->n[0] = 0;
            tr->n[1] = 1.0f;
            tr->n[2] = 0;
#endif
            tr->n.x = 0;
            tr->n.y = 1.0f;
            tr->n.z = 0;
        } else {
            // 2026-12-18 (iteration 265): the normal pointer is named before the cross product, as in the exact sibling 0x41a890
            // (`float* n = &tris[i].n.x;`, load-bearing there: 33 differing bytes without it, measured). The original stores
            // it to X87Cross's output home before the first operator- call (`add esi,0x18; mov [ebp-0x30],esi`): 55 -> 22.
            // Previous line: commit 2bc50c0 (`X87Cross(tr->n, ...)`).
#if 0 // 2026-12-22 (iteration 289): old line (commit bb307e9):
            float* n = tr->n;
#endif
            float* n = &tris[i].n.x;
            X87Cross(n, &((const Vec3&)(*pb - *pa)).x, &((const Vec3&)(*pc - *pa)).x);
            // 2026-12-22 (iteration 287): the normalisation as the exact sibling 0x41a890 writes it (`ColVec& m = tris[i].n;
            // m *= ...`, typed ColTri::n instead of the ColTriRaw view): same bytes, same sum order (x87check: only the
            // PlaneD address operand order differs, as before). Old lines (commit b6aa6b0):
#if 0
            float kk = DAT_004e1348 / (float)sqrt(TR.n[2] * TR.n[2] + TR.n[1] * TR.n[1] + TR.n[0] * TR.n[0]);
            TR.n[0] = kk * TR.n[0];
            TR.n[1] = kk * TR.n[1];
            TR.n[2] = kk * TR.n[2];
#endif
            ColVec& m = tris[i].n;
            m *= DAT_004e1348 / (float)sqrt(m.z * m.z + m.y * m.y + m.x * m.x);
        }
        // 2026-12-17 (iteration 262): the plane distance through PlaneD, as the sibling 0x41a890 writes it (the original flds the
        // vertex before the normal: 761 -> 645 differing). Old lines:
#if 0
        float q = verts[a].z * TR.n[2];
        q = verts[a].y * TR.n[1] + q;
        q = verts[a].x * TR.n[0] + q;
        TR.d = q;
#endif
        tris[i].d = PlaneD(VP(&verts[a]), tris[i].n);
        // 2026-12-22 (iteration 302): the whole-vector copy of the sibling 0x41a890. Previous lines: commit 00cef655 (x, y, z one by one).
        centers[i] = *(ScenePoint*)tris[i].c;
        int e0lo, e0hi;
        if (a < b) { e0lo = a; e0hi = b; } else { e0lo = b; e0hi = a; }
        int e1lo, e1hi;
        if (b < c) { e1lo = b; e1hi = c; } else { e1lo = c; e1hi = b; }
        int e2lo, e2hi;
        if (c < a) { e2lo = c; e2hi = a; } else { e2lo = a; e2hi = c; }
        TR.e[0] = EdgeId(&table[remap[e0lo]], e0lo, e0hi, next);
        TR.e[1] = EdgeId(&table[remap[e1lo]], e1lo, e1hi, next);
        TR.e[2] = EdgeId(&table[remap[e2lo]], e2lo, e2hi, next);
    }
    }
    nInts = next - 1;
    ints = new int[nInts];
    { int i;
    for (i = 0; i < nTris; i++) {
        // 2026-12-22 (iteration 302): edge ids (1-based) to pointers into ints. Previous lines: commit 00cef655 (char* arithmetic through a ColTriRaw* q).
        TR.e[0] = (int)&ints[TR.e[0] - 1];
        TR.e[1] = (int)&ints[TR.e[1] - 1];
        TR.e[2] = (int)&ints[TR.e[2] - 1];
    }
    }
    delete table;
    delete remap;
    ClearInts();
    g_colModelVertexCount += nVerts;
    g_colModelTriangleCount += nTris;
    g_colModelIntCount += nInts;
    ComputeSel();
}


// 2026-12-15 (iteration 219): ehcheck: the original's state 8 destroys the object at ebp-0x30 (the e2 slot) with the state store after the first Sub; here e1 (-0x3c) is the ScenePoint. e2 as ScenePoint / e1 as V3D moves the store before the first Sub (145 bytes differ). Left.
// 2026-12-15 (iteration 230): resolved: `X87Cross(n, &((const Vec3&)(p1 - p0)).x, &((const Vec3&)(p2 - p0)).x);` - the right argument runs first and lives across the second operator call (state 8 at the e2 slot), the left one has no state; exact, ehcheck 0 definite.
// FUNCTION: RALLYTROPHY 0x41a890
// SYMBOL: ??0ColModel@@QAE@PAXHH@Z
// Why it matches (2026-12-09): after the SetTriple call every access goes through tris[i] (not t), so t dies and VC6 reuses esi for the n pointer; the SetTriple args read tris[i].v[k]; p1 is declared before p0 (load order); e2 is declared before p1 and the Sub temporaries sit in a {} block (e1 destructor state ends before the normalisation); this puts e2/e1 in the original frame slots.
// History: analysis/history/unk_41a890.md
ColModel::ColModel(void* mesh, int a, int b)
{
    float* p = (float*)mesh;
    root = 0;
    pad24 = 1;
    if (b == 0) {
        nVerts = 8;
        nTris = 12;
        nInts = 18;
        ColVert* V = (ColVert*)new LV[8]; verts = V;
        wverts = (ColVert*)new LV[8];
        ColTri* TT = (ColTri*)new LT[12]; tris = TT;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
        centers = (ColLocal*)new LL[12];
#endif
        centers = new Vec3[12];
        float* vf = (float*)V;
        vf[1] = vf[0xd] = vf[0x11] = vf[0x1d] = p[0];
        vf[5] = vf[9] = vf[0x15] = vf[0x19] = p[3];
        vf[2] = vf[6] = vf[0x12] = vf[0x16] = p[4];
        vf[10] = vf[0xe] = vf[0x1a] = vf[0x1e] = p[1];
        vf[3] = vf[7] = vf[0xb] = vf[0xf] = p[5];
        vf[0x13] = vf[0x17] = vf[0x1b] = vf[0x1f] = p[2];
        for (int i = 0; i < 8; i++) {
            VP(&wverts[i]) = VP(&V[i]);
        }
        int* ip = new int[18]; ints = ip;
        ColVert* wv = wverts;
    T(0).v[0] = (TVert*)(wv + 0);
    T(0).v[1] = (TVert*)(wv + 3);
    T(0).v[2] = (TVert*)(wv + 2);
    T(0).e[0] = ip + 0;
    T(0).e[1] = ip + 4;
    T(0).e[2] = ip + 12;
    T(1).v[0] = (TVert*)(wv + 0);
    T(1).v[1] = (TVert*)(wv + 2);
    T(1).v[2] = (TVert*)(wv + 1);
    T(1).e[0] = ip + 12;
    T(1).e[1] = ip + 1;
    T(1).e[2] = ip + 4;
    T(2).v[0] = (TVert*)(wv + 4);
    T(2).v[1] = (TVert*)(wv + 5);
    T(2).v[2] = (TVert*)(wv + 6);
    T(2).e[0] = ip + 6;
    T(2).e[1] = ip + 2;
    T(2).e[2] = ip + 13;
    T(3).v[0] = (TVert*)(wv + 4);
    T(3).v[1] = (TVert*)(wv + 6);
    T(3).v[2] = (TVert*)(wv + 7);
    T(3).e[0] = ip + 13;
    T(3).e[1] = ip + 7;
    T(3).e[2] = ip + 3;
    T(4).v[0] = (TVert*)(wv + 0);
    T(4).v[1] = (TVert*)(wv + 1);
    T(4).v[2] = (TVert*)(wv + 5);
    T(4).e[0] = ip + 4;
    T(4).e[1] = ip + 9;
    T(4).e[2] = ip + 14;
    T(5).v[0] = (TVert*)(wv + 0);
    T(5).v[1] = (TVert*)(wv + 5);
    T(5).v[2] = (TVert*)(wv + 4);
    T(5).e[0] = ip + 14;
    T(5).e[1] = ip + 6;
    T(5).e[2] = ip + 8;
    T(6).v[0] = (TVert*)(wv + 7);
    T(6).v[1] = (TVert*)(wv + 6);
    T(6).v[2] = (TVert*)(wv + 2);
    T(6).e[0] = ip + 7;
    T(6).e[1] = ip + 11;
    T(6).e[2] = ip + 15;
    T(7).v[0] = (TVert*)(wv + 7);
    T(7).v[1] = (TVert*)(wv + 2);
    T(7).v[2] = (TVert*)(wv + 3);
    T(7).e[0] = ip + 15;
    T(7).e[1] = ip + 5;
    T(7).e[2] = ip + 10;
    T(8).v[0] = (TVert*)(wv + 5);
    T(8).v[1] = (TVert*)(wv + 1);
    T(8).v[2] = (TVert*)(wv + 2);
    T(8).e[0] = ip + 9;
    T(8).e[1] = ip + 1;
    T(8).e[2] = ip + 16;
    T(9).v[0] = (TVert*)(wv + 5);
    T(9).v[1] = (TVert*)(wv + 2);
    T(9).v[2] = (TVert*)(wv + 6);
    T(9).e[0] = ip + 16;
    T(9).e[1] = ip + 11;
    T(9).e[2] = ip + 2;
    T(10).v[0] = (TVert*)(wv + 0);
    T(10).v[1] = (TVert*)(wv + 4);
    T(10).v[2] = (TVert*)(wv + 7);
    T(10).e[0] = ip + 8;
    T(10).e[1] = ip + 3;
    T(10).e[2] = ip + 17;
    T(11).v[0] = (TVert*)(wv + 0);
    T(11).v[1] = (TVert*)(wv + 7);
    T(11).v[2] = (TVert*)(wv + 3);
    T(11).e[0] = ip + 17;
    T(11).e[1] = ip + 10;
    T(11).e[2] = ip + 0;
    }
    else {
        nVerts = 6;
        nTris = 8;
        nInts = 12;
        ColVert* V = (ColVert*)new LV[6]; verts = V;
        wverts = (ColVert*)new LV[6];
        ColTri* TT = (ColTri*)new LT[8]; tris = TT;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
        centers = (ColLocal*)new LL[8];
#endif
        centers = new Vec3[8];
        float* vf = (float*)V;
        vf[1] = vf[9] = vf[0x11] = p[0];
        vf[5] = vf[0xd] = vf[0x15] = p[3];
        vf[2] = vf[6] = p[4];
        vf[10] = vf[0xe] = vf[0x12] = vf[0x16] = p[1];
        vf[0xb] = vf[0xf] = p[5];
        vf[0x13] = vf[0x17] = p[2];
        float m = p[2]; m += p[5]; m *= DAT_004e138c;
        vf[7] = m;
        vf[3] = m;
        for (int i = 0; i < 6; i++) {
            VP(&wverts[i]) = VP(&V[i]);
        }
        int* ip = new int[12]; ints = ip;
        ColVert* wv = wverts;
    T(0).v[0] = (TVert*)(wv + 0);
    T(0).v[1] = (TVert*)(wv + 1);
    T(0).v[2] = (TVert*)(wv + 5);
    T(0).e[0] = ip + 0;
    T(0).e[1] = ip + 1;
    T(0).e[2] = ip + 9;
    T(1).v[0] = (TVert*)(wv + 0);
    T(1).v[1] = (TVert*)(wv + 5);
    T(1).v[2] = (TVert*)(wv + 4);
    T(1).e[0] = ip + 9;
    T(1).e[1] = ip + 2;
    T(1).e[2] = ip + 3;
    T(2).v[0] = (TVert*)(wv + 1);
    T(2).v[1] = (TVert*)(wv + 0);
    T(2).v[2] = (TVert*)(wv + 2);
    T(2).e[0] = ip + 0;
    T(2).e[1] = ip + 4;
    T(2).e[2] = ip + 10;
    T(3).v[0] = (TVert*)(wv + 1);
    T(3).v[1] = (TVert*)(wv + 2);
    T(3).v[2] = (TVert*)(wv + 3);
    T(3).e[0] = ip + 10;
    T(3).e[1] = ip + 5;
    T(3).e[2] = ip + 6;
    T(4).v[0] = (TVert*)(wv + 3);
    T(4).v[1] = (TVert*)(wv + 2);
    T(4).v[2] = (TVert*)(wv + 4);
    T(4).e[0] = ip + 5;
    T(4).e[1] = ip + 7;
    T(4).e[2] = ip + 11;
    T(5).v[0] = (TVert*)(wv + 3);
    T(5).v[1] = (TVert*)(wv + 4);
    T(5).v[2] = (TVert*)(wv + 5);
    T(5).e[0] = ip + 11;
    T(5).e[1] = ip + 2;
    T(5).e[2] = ip + 8;
    T(6).v[0] = (TVert*)(wv + 1);
    T(6).v[1] = (TVert*)(wv + 3);
    T(6).v[2] = (TVert*)(wv + 5);
    T(6).e[0] = ip + 6;
    T(6).e[1] = ip + 8;
    T(6).e[2] = ip + 1;
    T(7).v[0] = (TVert*)(wv + 0);
    T(7).v[1] = (TVert*)(wv + 4);
    T(7).v[2] = (TVert*)(wv + 2);
    T(7).e[0] = ip + 3;
    T(7).e[1] = ip + 7;
    T(7).e[2] = ip + 4;
    }
    for (int i = 0; i < nTris; i++) {
        ColTri* t = &tris[i];
        t->id = 0;
        ((SceneSphere*)t)->SetTriple(&VP(tris[i].v[0]), &VP(tris[i].v[1]), &VP(tris[i].v[2]));
        ScenePoint& p1 = VP(t->v[1]);
        ScenePoint& p0 = VP(t->v[0]);
        ScenePoint& p2 = VP(t->v[2]);
        float* n = &tris[i].n.x;
        X87Cross(n, &((const Vec3&)(p1 - p0)).x, &((const Vec3&)(p2 - p0)).x);
        ColVec& m = tris[i].n;
        m *= DAT_004e1348 / (float)sqrt(m.z * m.z + m.y * m.y + m.x * m.x);
        tris[i].d = PlaneD(VP(tris[i].v[0]), tris[i].n);
#if 0 // 2026-12-22 (iteration 290): the destination is the Vec3 centre itself (no cast). Old line (commit a82c2e9):
        *(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c;
#endif
        centers[i] = *(ScenePoint*)tris[i].c;
    }
    ClearInts();
}


// FUNCTION: RALLYTROPHY 0x41b190
ColModel::~ColModel()
{
    if (verts) delete[] verts;
    if (wverts) delete[] wverts;
    if (tris) delete[] tris;
    delete[] ints;
    if (centers) delete[] centers;
    if (root) {
        root->Dtor();
        fun_004bd000(root);
    }
}

// FUNCTION: RALLYTROPHY 0x41b250
void ColModel::ClearInts()
{
    int* p = ints;
    int n = nInts;
    if (0 < n) {
        for (; n != 0; n--) *p++ = 0;
    }
}

// point * M (rows at stride 16, translation at +48) into result, a hand-written x87 block in the original.
inline void ColTransform(float* result, const float* point, const float* matrix)
{
    __asm mov ecx, point
    __asm mov edx, matrix
    __asm mov eax, result
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+16]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+20]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+24]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+32]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+36]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+40]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fxch st(2)
    __asm fadd dword ptr [edx+48]
    __asm fxch st(1)
    __asm fadd dword ptr [edx+52]
    __asm fxch st(2)
    __asm fadd dword ptr [edx+56]
    __asm fxch st(1)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+8]
    __asm fstp dword ptr [eax+4]
}

inline void ColCross(const float* ca, const float* cb, float* cresult)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

// FUNCTION: RALLYTROPHY 0x41b270
// Typed ColTri members (v, n, d, c); the sqrt result needs the named float `len`.
// History: analysis/history/unk_419f00.md
void ColModel::Transform(float* m, float* t)
{
    float M[16] = { m[0], m[1], m[2], 0.0f, m[4], m[5], m[6], 0.0f, m[8], m[9], m[10], 0.0f, t[0], t[1], t[2], 1.0f };
    int n = nVerts;
    ColVert* d = wverts;
    ColVert* s = verts;
    for (int k = n; k != 0; k--) {
        {
            ColTransform(&d->x, &s->x, M);
            s++;
            d++;
        }
    }
    ColTri* tr = tris;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
    ColLocal* c = centers;
#endif
    Vec3* c = centers;
    for (int i = nTris; i != 0; i--) {
        ColVert** v = tr->v;
        float* p1 = &v[1]->x;
        ColVec e1 = { p1[0], p1[1], p1[2] };
        e1 -= *(ColVec*)&v[0]->x;
        ColVec e2 = *(ColVec*)&v[2]->x;
        e2 -= *(ColVec*)&v[0]->x;
        ColCross(&e1.x, &e2.x, &tr->n.x);
        ColVec* q = &tr->n;
        {
            float c = q->z, b = q->y, a = q->x;
            float len = (float)sqrt(a * a + b * b + c * c);
            *q *= DAT_004e1348 / len;
        }
        tr->d = tr->n.Dot(*(ColVec*)&tr->v[0]->x);
        ColTransform(tr->c, &c->x, M);
        tr++;
        c++;
    }
}

// FUNCTION: RALLYTROPHY 0x41b530
void ColModel::FreeVerts()
{
    if (verts) delete[] verts;
    if (centers) delete[] centers;
    verts = 0;
    centers = 0;
}

// One axis of the selector: index (0-2) of the vertex with the smallest and the largest coordinate c.
#define AXIS(c, mini, maxi) \
    { \
        mini = 0; \
        maxi = 0; \
        lo = t->v[0]->c; \
        hi = t->v[0]->c; \
        if (lo > t->v[1]->c) { \
            mini = 1; \
            lo = t->v[1]->c; \
        } else { \
            if (t->v[1]->c > hi) { hi = t->v[1]->c; maxi = 1; } \
        } \
        if (lo > t->v[2]->c) { \
            mini = 2; \
        } else { \
            if (t->v[2]->c > hi) maxi = 2; \
        } \
    }

// FUNCTION: RALLYTROPHY 0x41b590
// Counted `for (int i = nTris; i != 0; i--)` with `t++`; read vertices as t->v[k] at each use; `maxy << 2`, not `maxy
// * 4`. In AXIS clear mini/maxi before the loads (spills minz to the stack like the original).
// History: analysis/history/unk_419f00.md
void ColModel::ComputeSel()
{
    ColTri* t = tris;
    for (int i = nTris; i != 0; i--) {
        int minx, miny, maxx, maxy;
        int minz, maxz;
        float lo, hi;
        AXIS(x, minx, maxx)
        maxx = maxx << 2 | minx;
        AXIS(y, miny, maxy)
        maxx |= (maxy << 2 | miny) << 4;
        AXIS(z, minz, maxz)
        t->sel = (unsigned short)(unsigned char)(maxz << 2 | minz) << 8 | maxx;
        t++;
    }
}

// FUNCTION: RALLYTROPHY 0x41b730
void ColModel::BuildTree(int minTris)
{
    if (nTris >= minTris) {
        root = new ColNode;
        if (!root->Build((TriMesh*)this)) {
            if (root) {
                root->Dtor();
                fun_004bd000(root);
            }
            root = 0;
        }
    }
}
