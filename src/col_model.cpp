// Collision model helpers (0x419f00, 0x41b190-0x41b990).
// Formerly src/unk_419f00.cpp.
// 2026-12-14 (TU merge): unk_419f30.cpp (ColModel ctor 0x419f30) and unk_41a890.cpp (ctor 0x41a890) merged in. Evidence: both sit between this file's 0x419f00 and 0x41b190 in the original's address order (interleave); no mutable object is shared. The two ColModel ctors now need `// SYMBOL:` markers; the duplicate V3D/LV/LT/LL definitions were dropped. Bytes identical (ColModel 0x419f30 still 2380 bytes / 761 differing).
// 2026-12-14 (TU split, iteration 172): the tail 0x41b7f0..0x41b990 (ColHolder, ColPtr) is a different TU (pair 0x41b7c0 ends this one at 0x41b730): moved to unk_41b7f0.cpp. The interleave above (0x419f30/0x41a890 between this file's functions) is within one segment and still holds.
#include <string>
#include "col_model.h"
#include <math.h>
// Collision model constructor (0x419f30): filters triangles of a source mesh, welds vertices, builds the edge table.
#include <stdexcept>
#include <string.h>
#include "mesh_model.h"
#include "sprite_list.h"
#include "x87_cross.h"
// Collision model built from an axis-aligned box (0x41a890).
#include "col_model_octahedron.h"

// 2026-12-24 (iteration 343): ColSrc is retired (nothing uses it). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 341): the throw is a std::runtime_error with a real std::string (ColString, ErrStr and ColLogicError are retired). Previous lines: commit 14e29c31.
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int g_colModelIntCount;  // 0x50850c
int g_colModelTriangleCount;  // 0x508508
int g_colModelVertexCount;  // 0x508504

// 2026-12-25 (iteration 350): ColTriRaw is retired. While the constructor 0x419f30 builds the model, a triangle's vertex and edge slots hold numbers
// (vertex index, 1-based edge id); it turns them into pointers at the end. Previous lines: commit 136fa465.
// 2026-12-15 (iteration 230): V3D / DV3 retired (the Sub calls are Vec3::operator- 0x414330; both sites write the operator as temporaries inside X87Cross( ... ), exact; ehcheck finding of iteration 219 gone):
#if 0
struct V3D { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330, returns its out pointer
struct DV3 { float v[3]; ~DV3() {} };
#endif
struct EdgeEnt { int lo, hi, id; };

// 2026-12-25 (iteration 350): the element types LV / LT / CT / P3 are retired: the arrays are new TVert[] / new Tri[]. Previous lines: commit 136fa465.
// 2026-12-22 (iteration 290): LL retired: the centres are allocated as Vec3 (include/unk_419f00.h, ColModel::centers).
// Old line (commit a82c2e9):
#if 0
struct LL { float x, y, z; LL() {} ~LL() {} };
#endif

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
// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
static inline float PlaneD(const Vec3& a, const Vec3& n) { return a.z * n.z + a.y * n.y + a.x * n.x; }

// FUNCTION: RALLYTROPHY 0x419f00
// SYMBOL: ??HScenePoint@@QBE?AU0@ABU0@@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??HVec3@@QBE?AV0@ABV0@@Z
Vec3 Vec3::operator+(const Vec3& other) const
{
    return Vec3(x + other.x, y + other.y, z + other.z);
}
// FUNCTION: RALLYTROPHY 0x419f30
// SYMBOL: ??0ColModel@@QAE@PAUMeshModel@@H@Z
// 2026-12-22 (iteration 302): exact (18 -> 0). The two address adds (PlaneD's vertex, the centre) are ordered by the numbers of
// their temps, and those count the distinct expressions before them (NOTES iterations 300-302). What moved them: the squared length's
// float conversion (EdgeLengthSq, +1); V and W read back from the members after the allocations (+2 for the centres); and
// `tris[i].` reads (the sibling 0x41a890's spelling) in the edge and edge-pointer loops, which push the numbers one block of 32 up.
// The centre is copied whole, as in the sibling 0x41a890.
// 2026-12-22 (iteration 302): ehcheck, open: the state 0 funclet calls ~CStr, the original std::string's destructor 0x430720 (seen now that
// the function is exact; an out-of-line ~CStr aliased to it breaks the match, 4 bytes).
// 2026-12-25 (iteration 358): EdgeLengthSq is Vec3::Dot of the edge with itself (its explicit float conversion is the one the helper had; SquaredLength has none). Previous lines: commit 0f928b69.
// History: analysis/history/col_model.md
// 2026-12-23 (iteration 332): ehcheck finding gone. The local std::string stand-in CStr is renamed ColString: under the name CStr its destructor
// resolved to the real char* wrapper's (0x4bc8b0); it is std::string's (0x430720), as in iteration 231 (VidString). Previous lines: commit b86f1ed4.

ColModel::ColModel(MeshModel* mesh, int)
{
    int z = 0;
    root = (BoundsTree*)z;
    int srcT;
    if (mesh->vertexCount == 0 || (srcT = mesh->triangleCount) == 0) {
        throw std::runtime_error(std::string("missing collision model"));
    }
    valid = 1;
    nVerts = z;
    nTris = z;
    int* remap = new int[mesh->vertexCount];
    int* triOk = new int[srcT];
    memset(remap, 0, mesh->vertexCount * 4);
    memset(triOk, 0, srcT * 4);
    ColSrcTri* st = mesh->triangles;
    ColSrcTri* tp = mesh->triangles;
    { int i;
    for (i = 0; i < srcT; i++, tp++) {
        if (tp->obj->surfaceId < 0x11) {
            int ic = tp->c, ia = tp->a, ib = tp->b;
            // 2026-12-18 (iteration 265): ColSrcMesh::verts is a Vec3* (include/unk_419f30.h): `&vb[ib]` replaces the
            // `(Vec3*)(vb + ib * 3)` casts. Previous lines: commit 2bc50c0 (`float* vb = VM->verts;`).
            Vec3* vb = mesh->vertices;
            // 2026-12-18 (iteration 264): the edge vectors are one Vec3 d (copy, -=, SquaredLength). d shares the first Sub
            // temporary's 12-byte slot (ebp-0x48, y/z at -0x44/-0x40 as in the original), VC6 forwards d.x from p2 and copies
            // y/z with integer moves: the int iy/iz bit copies are gone (645 -> 471). Previous lines: commit 26f2d14 (`int iy = ((int*)p2)[1]`).
            Vec3* p2 = &vb[ib];
            Vec3 d = *p2;
            Vec3* p1 = &vb[ia];
            d -= *p1;
            if (d.Dot(d) > 0.0f) {
                Vec3* p3 = &vb[ic];
                d = *p3;
                d -= *p2;
                if (d.Dot(d) > 0.0f) {
                    d = *p1;
                    d -= *p3;
                    if (d.Dot(d) > 0.0f) {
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
    for (i = 0; i < mesh->vertexCount; i++) {
        if (remap[i] != 0) {
            remap[i] = next++;
            nVerts++;
        }
    }
    }
    // 2026-12-22 (iteration 302): V and W are read back from the members. Previous lines: commit 00cef655 (`ColVert* V = verts = ...`).
    verts = new TVert[nVerts];
    TVert* V = verts;
    wverts = new TVert[nVerts];
    TVert* W = wverts;
    tris = new Tri[nTris];
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
    centers = (ColLocal*)new LL[nTris];
#endif
    centers = new Vec3[nTris];
    { int i;
    for (i = 0; i < mesh->vertexCount; i++) {
        int id = remap[i];
        if (id != 0) {
            // 2026-12-18 (iteration 265): the vertex copies are Vec3 assignments (the sibling 0x41a890's own wverts copy
            // `VP(&wverts[i]) = VP(&V[i])`), read straight from VM->verts[i]: same bytes as the int bit copies, no int casts.
            // Previous lines: commit 2bc50c0 (`float* s = VM->verts + i * 3; int* si = (int*)s; ... li[0] = si[0]; ...`).
            TVert* lv = &V[id - 1];
            lv->position = mesh->vertices[i];
            lv->pad = 0;
            W[id - 1].position = lv->position;
            W[id - 1].pad = 0;
        }
    }
    }
    Tri* t = tris;
    int k = 0;
    { int i;
    for (i = 0; i < srcT; i++) {
        if (triOk[i] != 0) {
            t[k].v[0] = (TVert*)(remap[st[i].a] - 1);
            t[k].v[1] = (TVert*)(remap[st[i].b] - 1);
            t[k].v[2] = (TVert*)(remap[st[i].c] - 1);
            t[k].surfaceId = (short)st[i].obj->surfaceId;
            k++;
        }
    }
    }
    delete triOk;
    memset(remap, 0, nVerts * 4);
    { int i;
    for (i = 0; i < nTris; i++) {
        int a = (int)t[i].v[0], b = (int)t[i].v[1], c = (int)t[i].v[2];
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
        int a = (int)tris[i].v[0]; int c = (int)tris[i].v[2]; int b = (int)tris[i].v[1];
        // 2026-12-22 (iteration 289): tr is the triangle record's own type ColTri (as the exact sibling 0x41a890's
        // `ColTri* t = &tris[i];`), not the ColTriRaw view: same bytes. The a / b / c reads keep TR (the v slots still hold
        // vertex indices here). Old line (commit bb307e9):
#if 0
        ColTriRaw* tr = &TR;
#endif
        Tri* tr = &tris[i];
        // 2026-12-18 (iteration 264): typed stores (ColTri::v are ColVert*), Vec3 vertex pointers, table as EdgeEnt[], the
        // centre copy from tris[i].c, the edge inserts through EdgeId: identical bytes except EdgeId (see there). Previous
        // lines: commit 26f2d14 (`tr->v[k] = (int)((char*)wverts + a * 0x10)`, float* pa/pb/pc, EDGE(K, LO, HI)).
        // 2026-12-18 (iteration 265): the world and local vertex arrays through loop-body pointers wv / vv (the sibling 0x41a890
        // writes `ColVert* wv = wverts;` before its vertex stores): the four leas then take the original's [a*16 + base]
        // order (22 -> 18). Previous lines: commit 2bc50c0 (`tris[i].v[0] = &wverts[a];`, `&VP(&verts[b])`).
        tris[i].v[0] = &wverts[a];
        tris[i].v[1] = &wverts[b];
        tris[i].v[2] = &wverts[c];
        Vec3* pb = &verts[b].position;
        Vec3* pc = &verts[c].position;
        Vec3* pa = &verts[a].position;
        tr->circle.SetTriple(pa, pb, pc);
        // 2026-12-22 (iteration 302): radius, id and the normal pointer through tris[i], as in 0x41a890. Previous lines: commit 00cef655 (`tr->`).
        if (tris[i].circle.radius == 0.0f) {
            tris[i].surfaceId = 0x13;
            valid = 0;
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
            // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; &tris[i].n.x as the argument gives 33 differing bytes.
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
            // 2026-12-24 (iteration 341): the normal scaled by element, without ColVec::operator*=: one inline site less, which the real std::string
            // of the throw above needs. Previous lines: commit 14e29c31.
            float k = 1.0f / (float)sqrt(tris[i].n.z * tris[i].n.z + tris[i].n.y * tris[i].n.y + tris[i].n.x * tris[i].n.x);
            tris[i].n.x = k * tris[i].n.x;
            tris[i].n.y = k * tris[i].n.y;
            tris[i].n.z = k * tris[i].n.z;
        }
        // 2026-12-17 (iteration 262): the plane distance through PlaneD, as the sibling 0x41a890 writes it (the original flds the
        // vertex before the normal: 761 -> 645 differing). Old lines:
#if 0
        float q = verts[a].z * TR.n[2];
        q = verts[a].y * TR.n[1] + q;
        q = verts[a].x * TR.n[0] + q;
        TR.d = q;
#endif
        tris[i].d = PlaneD(verts[a].position, tris[i].n);
        // 2026-12-22 (iteration 302): the whole-vector copy of the sibling 0x41a890. Previous lines: commit 00cef655 (x, y, z one by one).
        centers[i] = tris[i].circle.center;
        int e0lo, e0hi;
        if (a < b) { e0lo = a; e0hi = b; } else { e0lo = b; e0hi = a; }
        int e1lo, e1hi;
        if (b < c) { e1lo = b; e1hi = c; } else { e1lo = c; e1hi = b; }
        int e2lo, e2hi;
        if (c < a) { e2lo = c; e2hi = a; } else { e2lo = a; e2hi = c; }
        tris[i].e[0] = (int*)EdgeId(&table[remap[e0lo]], e0lo, e0hi, next);
        tris[i].e[1] = (int*)EdgeId(&table[remap[e1lo]], e1lo, e1hi, next);
        tris[i].e[2] = (int*)EdgeId(&table[remap[e2lo]], e2lo, e2hi, next);
    }
    }
    nInts = next - 1;
    ints = new int[nInts];
    { int i;
    for (i = 0; i < nTris; i++) {
        // 2026-12-22 (iteration 302): edge ids (1-based) to pointers into ints. Previous lines: commit 00cef655 (char* arithmetic through a ColTriRaw* q).
        tris[i].e[0] = &ints[(int)tris[i].e[0] - 1];
        tris[i].e[1] = &ints[(int)tris[i].e[1] - 1];
        tris[i].e[2] = &ints[(int)tris[i].e[2] - 1];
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
// SYMBOL: ??0ColModel@@QAE@PAUMeshModel@@HH@Z
// Why it matches (2026-12-09): after the SetTriple call every access goes through tris[i] (not t), so t dies and VC6 reuses esi for the n pointer; the SetTriple args read tris[i].v[k]; p1 is declared before p0 (load order); e2 is declared before p1 and the Sub temporaries sit in a {} block (e1 destructor state ends before the normalisation); this puts e2/e1 in the original frame slots.
// History: analysis/history/unk_41a890.md
ColModel::ColModel(MeshModel* mesh, int a, int b)
{
    const Vec3& lo = mesh->bounds.min;
    const Vec3& hi = mesh->bounds.max;
    root = 0;
    valid = 1;
    if (b == 0) {
        nVerts = 8;
        nTris = 12;
        nInts = 18;
        TVert* V = new TVert[8]; verts = V;
        wverts = new TVert[8];
        Tri* TT = new Tri[12]; tris = TT;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
        centers = (ColLocal*)new LL[12];
#endif
        centers = new Vec3[12];
        V[0].position.x = V[3].position.x = V[4].position.x = V[7].position.x = lo.x;
        V[1].position.x = V[2].position.x = V[5].position.x = V[6].position.x = hi.x;
        V[0].position.y = V[1].position.y = V[4].position.y = V[5].position.y = hi.y;
        V[2].position.y = V[3].position.y = V[6].position.y = V[7].position.y = lo.y;
        V[0].position.z = V[1].position.z = V[2].position.z = V[3].position.z = hi.z;
        V[4].position.z = V[5].position.z = V[6].position.z = V[7].position.z = lo.z;
        for (int i = 0; i < 8; i++) {
            wverts[i].position = V[i].position;
        }
        int* ip = new int[18]; ints = ip;
        TVert* wv = wverts;
    tris[0].v[0] = wv + 0;
    tris[0].v[1] = wv + 3;
    tris[0].v[2] = wv + 2;
    tris[0].e[0] = ip + 0;
    tris[0].e[1] = ip + 4;
    tris[0].e[2] = ip + 12;
    tris[1].v[0] = wv + 0;
    tris[1].v[1] = wv + 2;
    tris[1].v[2] = wv + 1;
    tris[1].e[0] = ip + 12;
    tris[1].e[1] = ip + 1;
    tris[1].e[2] = ip + 4;
    tris[2].v[0] = wv + 4;
    tris[2].v[1] = wv + 5;
    tris[2].v[2] = wv + 6;
    tris[2].e[0] = ip + 6;
    tris[2].e[1] = ip + 2;
    tris[2].e[2] = ip + 13;
    tris[3].v[0] = wv + 4;
    tris[3].v[1] = wv + 6;
    tris[3].v[2] = wv + 7;
    tris[3].e[0] = ip + 13;
    tris[3].e[1] = ip + 7;
    tris[3].e[2] = ip + 3;
    tris[4].v[0] = wv + 0;
    tris[4].v[1] = wv + 1;
    tris[4].v[2] = wv + 5;
    tris[4].e[0] = ip + 4;
    tris[4].e[1] = ip + 9;
    tris[4].e[2] = ip + 14;
    tris[5].v[0] = wv + 0;
    tris[5].v[1] = wv + 5;
    tris[5].v[2] = wv + 4;
    tris[5].e[0] = ip + 14;
    tris[5].e[1] = ip + 6;
    tris[5].e[2] = ip + 8;
    tris[6].v[0] = wv + 7;
    tris[6].v[1] = wv + 6;
    tris[6].v[2] = wv + 2;
    tris[6].e[0] = ip + 7;
    tris[6].e[1] = ip + 11;
    tris[6].e[2] = ip + 15;
    tris[7].v[0] = wv + 7;
    tris[7].v[1] = wv + 2;
    tris[7].v[2] = wv + 3;
    tris[7].e[0] = ip + 15;
    tris[7].e[1] = ip + 5;
    tris[7].e[2] = ip + 10;
    tris[8].v[0] = wv + 5;
    tris[8].v[1] = wv + 1;
    tris[8].v[2] = wv + 2;
    tris[8].e[0] = ip + 9;
    tris[8].e[1] = ip + 1;
    tris[8].e[2] = ip + 16;
    tris[9].v[0] = wv + 5;
    tris[9].v[1] = wv + 2;
    tris[9].v[2] = wv + 6;
    tris[9].e[0] = ip + 16;
    tris[9].e[1] = ip + 11;
    tris[9].e[2] = ip + 2;
    tris[10].v[0] = wv + 0;
    tris[10].v[1] = wv + 4;
    tris[10].v[2] = wv + 7;
    tris[10].e[0] = ip + 8;
    tris[10].e[1] = ip + 3;
    tris[10].e[2] = ip + 17;
    tris[11].v[0] = wv + 0;
    tris[11].v[1] = wv + 7;
    tris[11].v[2] = wv + 3;
    tris[11].e[0] = ip + 17;
    tris[11].e[1] = ip + 10;
    tris[11].e[2] = ip + 0;
    }
    else {
        nVerts = 6;
        nTris = 8;
        nInts = 12;
        TVert* V = new TVert[6]; verts = V;
        wverts = new TVert[6];
        Tri* TT = new Tri[8]; tris = TT;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
        centers = (ColLocal*)new LL[8];
#endif
        centers = new Vec3[8];
        V[0].position.x = V[2].position.x = V[4].position.x = lo.x;
        V[1].position.x = V[3].position.x = V[5].position.x = hi.x;
        V[0].position.y = V[1].position.y = hi.y;
        V[2].position.y = V[3].position.y = V[4].position.y = V[5].position.y = lo.y;
        V[2].position.z = V[3].position.z = hi.z;
        V[4].position.z = V[5].position.z = lo.z;
        float m = lo.z; m += hi.z; m *= 0.5f;
        V[1].position.z = m;
        V[0].position.z = m;
        for (int i = 0; i < 6; i++) {
            wverts[i].position = V[i].position;
        }
        int* ip = new int[12]; ints = ip;
        TVert* wv = wverts;
    tris[0].v[0] = wv + 0;
    tris[0].v[1] = wv + 1;
    tris[0].v[2] = wv + 5;
    tris[0].e[0] = ip + 0;
    tris[0].e[1] = ip + 1;
    tris[0].e[2] = ip + 9;
    tris[1].v[0] = wv + 0;
    tris[1].v[1] = wv + 5;
    tris[1].v[2] = wv + 4;
    tris[1].e[0] = ip + 9;
    tris[1].e[1] = ip + 2;
    tris[1].e[2] = ip + 3;
    tris[2].v[0] = wv + 1;
    tris[2].v[1] = wv + 0;
    tris[2].v[2] = wv + 2;
    tris[2].e[0] = ip + 0;
    tris[2].e[1] = ip + 4;
    tris[2].e[2] = ip + 10;
    tris[3].v[0] = wv + 1;
    tris[3].v[1] = wv + 2;
    tris[3].v[2] = wv + 3;
    tris[3].e[0] = ip + 10;
    tris[3].e[1] = ip + 5;
    tris[3].e[2] = ip + 6;
    tris[4].v[0] = wv + 3;
    tris[4].v[1] = wv + 2;
    tris[4].v[2] = wv + 4;
    tris[4].e[0] = ip + 5;
    tris[4].e[1] = ip + 7;
    tris[4].e[2] = ip + 11;
    tris[5].v[0] = wv + 3;
    tris[5].v[1] = wv + 4;
    tris[5].v[2] = wv + 5;
    tris[5].e[0] = ip + 11;
    tris[5].e[1] = ip + 2;
    tris[5].e[2] = ip + 8;
    tris[6].v[0] = wv + 1;
    tris[6].v[1] = wv + 3;
    tris[6].v[2] = wv + 5;
    tris[6].e[0] = ip + 6;
    tris[6].e[1] = ip + 8;
    tris[6].e[2] = ip + 1;
    tris[7].v[0] = wv + 0;
    tris[7].v[1] = wv + 4;
    tris[7].v[2] = wv + 2;
    tris[7].e[0] = ip + 3;
    tris[7].e[1] = ip + 7;
    tris[7].e[2] = ip + 4;
    }
    for (int i = 0; i < nTris; i++) {
        Tri* t = &tris[i];
        t->surfaceId = 0;
        t->circle.SetTriple(&tris[i].v[0]->position, &tris[i].v[1]->position, &tris[i].v[2]->position);
        Vec3& p1 = t->v[1]->position;
        Vec3& p0 = t->v[0]->position;
        Vec3& p2 = t->v[2]->position;
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; &tris[i].n.x as the argument gives 33 differing bytes.
        float* n = &tris[i].n.x;
        X87Cross(n, &((const Vec3&)(p1 - p0)).x, &((const Vec3&)(p2 - p0)).x);
        Vec3& m = tris[i].n;
        m *= 1.0f / m.Length();
        tris[i].d = PlaneD(tris[i].v[0]->position, tris[i].n);
#if 0 // 2026-12-22 (iteration 290): the destination is the Vec3 centre itself (no cast). Old line (commit a82c2e9):
        *(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c;
#endif
        centers[i] = tris[i].circle.center;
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
    delete root;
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

// cresult = ca x cb.
// asm-kept: the original's hand-written x87 block: six products, then fxch st(2); fsubp st(5); fsubp st(3); fsubp st(1), the same instructions at 57 places
// of the binary, and no fsubp st(5) anywhere else in it. VC6 compiles the plain C++ differences one at a time (fsubp st(1) only; control compile 2026-12-24, iteration 344).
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
// History: analysis/history/col_model.md
void ColModel::Transform(const SceneTransform& m, const Vec3& t)
{
    float M[16] = { m.m[0], m.m[1], m.m[2], 0.0f, m.m[4], m.m[5], m.m[6], 0.0f, m.m[8], m.m[9], m.m[10], 0.0f, t.x, t.y, t.z, 1.0f };
    int n = nVerts;
    TVert* d = wverts;
    TVert* s = verts;
    for (int k = n; k != 0; k--) {
        {
            ColTransform(&d->position.x, &s->position.x, M);
            s++;
            d++;
        }
    }
    Tri* tr = tris;
#if 0 // 2026-12-22 (iteration 290): ColModel::centers is Vec3*. Old line (commit a82c2e9):
    ColLocal* c = centers;
#endif
    Vec3* c = centers;
    for (int i = nTris; i != 0; i--) {
        TVert** v = tr->v;
        Vec3 e1 = v[1]->position;
        e1 -= v[0]->position;
        Vec3 e2 = v[2]->position;
        e2 -= v[0]->position;
        ColCross(&e1.x, &e2.x, &tr->n.x);
        Vec3* q = &tr->n;
        {
            float c = q->z, b = q->y, a = q->x;
            float len = (float)sqrt(a * a + b * b + c * c);
            *q *= 1.0f / len;
        }
        tr->d = PlaneD(tr->v[0]->position, tr->n);
        ColTransform(&tr->circle.center.x, &c->x, M);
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
        lo = t->v[0]->position.c; \
        hi = t->v[0]->position.c; \
        if (lo > t->v[1]->position.c) { \
            mini = 1; \
            lo = t->v[1]->position.c; \
        } else { \
            if (t->v[1]->position.c > hi) { hi = t->v[1]->position.c; maxi = 1; } \
        } \
        if (lo > t->v[2]->position.c) { \
            mini = 2; \
        } else { \
            if (t->v[2]->position.c > hi) maxi = 2; \
        } \
    }

// FUNCTION: RALLYTROPHY 0x41b590
// Counted `for (int i = nTris; i != 0; i--)` with `t++`; read vertices as t->v[k] at each use; `maxy << 2`, not `maxy
// * 4`. In AXIS clear mini/maxi before the loads (spills minz to the stack like the original).
// History: analysis/history/col_model.md
void ColModel::ComputeSel()
{
    Tri* t = tris;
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
// 2026-12-25 (iteration 350): ColModel and TriMesh are one class now, the cast is gone. Previous lines: commit 136fa465.
void ColModel::BuildTree(int minTris)
{
    if (nTris >= minTris) {
        root = new BoundsTree;
        if (!root->Build(this)) {
            delete root;
            root = 0;
        }
    }
}

