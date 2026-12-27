// Collision model helpers (0x419f00, 0x41b190-0x41b990).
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

// Definitions without initialiser, in the original's order (with a precompiled header the compiler lays them out from
// the last to the first).
int g_colModelIntCount;  // 0x50850c
int g_colModelTriangleCount;  // 0x508508
int g_colModelVertexCount;  // 0x508504

// While the constructor 0x419f30 builds the model, a triangle's vertex and edge slots hold numbers (vertex index,
// 1-based edge id); it turns them into pointers at the end.
struct EdgeEnt { int lo, hi, id; };

// Edge-table insert, unrolled three times in the original (no k loop).

// Edge-table lookup/insert for one triangle edge (lo < hi), returns the edge id (1-based). `id` is set only on the
// match path (0 otherwise) and the insert tests `id`: VC6 then threads the search loop's empty-slot exit straight into
// the insert (the original's `je` past the found-path test) and reloads `next` on both paths.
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
static inline float PlaneD(const Vec3& a, const Vec3& n) { return a.z * n.z + a.y * n.y + a.x * n.x; }

// FUNCTION: RALLYTROPHY 0x419f00
// SYMBOL: ??HScenePoint@@QBE?AU0@ABU0@@Z
// ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??HVec3@@QBE?AV0@ABV0@@Z
Vec3 Vec3::operator+(const Vec3& other) const
{
    return Vec3(x + other.x, y + other.y, z + other.z);
}
// FUNCTION: RALLYTROPHY 0x419f30
// SYMBOL: ??0ColModel@@QAE@PAUMeshModel@@H@Z
// Exact. The two address adds (PlaneD's vertex, the centre) are ordered by the numbers of their temps, which count the
// distinct expressions before them. What matters: the squared length's float conversion, V and W read back from the
// members after the allocations, and `tris[i].` reads in the edge and edge-pointer loops. The centre is copied whole,
// as in the sibling 0x41a890.
// History: analysis/history/col_model.md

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
            Vec3* vb = mesh->vertices;
            // The edge vectors are one Vec3 d (copy, -=, SquaredLength): d shares the first Sub temporary's 12-byte slot
            // (ebp-0x48), VC6 forwards d.x from p2 and copies y/z with integer moves.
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
    // V and W are read back from the members.
    verts = new TVert[nVerts];
    TVert* V = verts;
    wverts = new TVert[nVerts];
    TVert* W = wverts;
    tris = new Tri[nTris];
    centers = new Vec3[nTris];
    { int i;
    for (i = 0; i < mesh->vertexCount; i++) {
        int id = remap[i];
        if (id != 0) {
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
        Tri* tr = &tris[i];
        tris[i].v[0] = &wverts[a];
        tris[i].v[1] = &wverts[b];
        tris[i].v[2] = &wverts[c];
        Vec3* pb = &verts[b].position;
        Vec3* pc = &verts[c].position;
        Vec3* pa = &verts[a].position;
        tr->circle.SetTriple(pa, pb, pc);
        // Radius, id and the normal pointer through tris[i], as in 0x41a890.
        if (tris[i].circle.radius == 0.0f) {
            tris[i].surfaceId = 0x13;
            valid = 0;
            tr->n.x = 0;
            tr->n.y = 1.0f;
            tr->n.z = 0;
        } else {
            // fakematch: 2026-12-25 (iteration 361, untagged until now): the pointer is read once; &tris[i].n.x as the argument gives 33 differing bytes.
            float* n = &tris[i].n.x;
            X87Cross(n, &((const Vec3&)(*pb - *pa)).x, &((const Vec3&)(*pc - *pa)).x);
            // The normal is scaled by element: one inline site less than operator*=, which the real std::string of the
            // throw above needs.
            float k = 1.0f / (float)sqrt(tris[i].n.z * tris[i].n.z + tris[i].n.y * tris[i].n.y + tris[i].n.x * tris[i].n.x);
            tris[i].n.x = k * tris[i].n.x;
            tris[i].n.y = k * tris[i].n.y;
            tris[i].n.z = k * tris[i].n.z;
        }
        // The plane distance through PlaneD, as the sibling 0x41a890 writes it (the original flds the vertex before the
        // normal).
        tris[i].d = PlaneD(verts[a].position, tris[i].n);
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
        // Edge ids (1-based) to pointers into ints.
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


// `X87Cross(n, &(p1 - p0).x, &(p2 - p0).x)`: the right argument runs first and lives across the second operator call
// (state 8 at the e2 slot), the left one has no state.
// FUNCTION: RALLYTROPHY 0x41a890
// SYMBOL: ??0ColModel@@QAE@PAUMeshModel@@HH@Z
// Why it matches: after the SetTriple call every access goes through tris[i] (not t), so t dies and VC6 reuses esi for the n pointer; the SetTriple args read tris[i].v[k]; p1 is declared before p0 (load order); e2 is declared before p1 and the Sub temporaries sit in a {} block (e1 destructor state ends before the normalisation); this puts e2/e1 in the original frame slots.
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

