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
struct CStr : XStringRep {
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
#endif
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
#if 0 // 2026-12-17 (iteration 261): BEHAVIOUR FIX (above). Old line:
    ~CStr() {}
#endif
    ~CStr() { TidyIn(true); }
};
#pragma comment(linker, "/alternatename:?Grow@CStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@CStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct ErrStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Assign(const CStr& x, unsigned int pos, unsigned int n);
    ErrStr(const CStr& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~ErrStr();
};
#pragma comment(linker, "/alternatename:?Assign@ErrStr@@QAEXABUCStr@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")
class ColLogicError : public std::exception {
public:
    ColLogicError(const CStr& s) : std::exception(""), str(s) {}
    virtual ~ColLogicError();
    ErrStr str;
};

extern "C" void fun_004bd000(void* p);
extern float DAT_004e134c, DAT_004e1348;
extern int DAT_00508504, DAT_00508508, DAT_0050850c;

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
// NONMATCHING: RALLYTROPHY 0x419f30
// SYMBOL: ??0ColModel@@QAE@PAXH@Z
// reason: logic complete; original uses an ebp frame and 2386 vs 2510 bytes (register allocation differs); throw type/ctor arity (orig takes 1 stack arg) unverified
// 2026-11-13 pass (490 -> 362 insns differ, 2234 -> 2307 bytes): edge insert unrolled x3 with top-tested search + id=e->id; tri cursor; ternary min/max; tr=(ColTriRaw*)tris+i with ti2; int-register vertex copy; unrolled final e[] fixup via tris member.
// Pass 2026-11-16 (L1): wverts stored after tris alloc via W local, p2/p3/p1 y,z int-bit copies, *to triOk cursor, srcT loaded inside the || test, V3D Sub returns used by X87Cross, DAT_005085xx update order 04,08,0c: 362 -> 350 insns, 2307 -> 2345 bytes (orig 2386); open: tri loop keeps this/tris base in stack slots in the original, tri filter cursor (orig edi=tp, ours tp+8), mesh reload from [ebp+8] after first test.
// Rung 10 2026-12-06 (Sonnet): 1932 -> 1442 differing bytes (2345 -> 2350 of 2386). Tri filter: remap stores read tp->a/b/c (orig [edi+4..0xc], not st[i]), `tp = VM->tris` loaded separately from st, p3 declared inside the second if and p1 after the p2 y/z bit copies (orig computes them lazily), edge 1 min/max as if (b < c) {..} else {..}, V/W locals for verts/wverts with nVerts cached in `nv`. Open: orig caches nVerts in edi (nVerts temp then wverts share edi, V on stack) while ours gives edi to V; orig keeps `table` in ebx and `this` in [ebp-0x10] in the edge loop; this ctor does not exist in 1.00 (v100.py: none).
// Tried 2026-11-01 re-pass: plain zeroing loops + no volatile mesh reload + volatile zero reg z improved 591->557 insns differ (2529->2489 bytes); memset, tri cursor, srcV hoist, z in loops, volatile p2.y/z all worse or equal; plateau far from 10 so no permuter.
// Tried 2026-10-31: memset zeroing, LV/LT/LL vector-ctor new[], volatile reload of the mesh param (VM), per-iteration verts reload, size CSE (630->591 insns); still differs: original keeps 0 in esi, frame 0x74 vs ours 0x80, and the tri-filter keeps p2.y/z in stack temps; Vec3-copy and EH-state variants all landed worse.
// 2026-12-08 (k2, size gap): re-deriving `tr = (ColTriRaw*)tris + i` after X87Cross in the normalise branch (orig reloads this->tris there, esi recomputed) 2350 -> 2389 bytes, 1442 -> 1393 differing; no effect: V/W as locals or members, nv via unsigned/copy/helper/const, nv in later loops, W declared early (orig keeps nVerts+wverts in edi, ours reloads [ebx] for the cookie and CSEs the size into a stack temp); worse: nVerts directly in new[] (1634), count as local loop counter (1540), tn temp pointer (1445). NOT MERGED (merge review 2026-12-08): the whole gain comes from the redundant `tr = (ColTriRaw*)tris + i;` re-assignment after X87Cross (steering in a non-exact function; without it 2350/1442; a named `float* n = tris[i].n` normal pointer gives 2410/1428). Lead: the original reloads this->tris after the cross product.
// 2026-12-09 (rung 2, w4): 2350 -> 2394 bytes (orig 2386), 1442 -> 1437 differing, insdiff --norm 380 -> 277 lines. Plain-code changes: loop counters scoped per loop (`{ int i; for ... }`, this/srcT frame slots now match the original at ebp-0x10/-0x14), srcT without the srcT0 copy, post-cross code reads `tris[i]` (TR) like the 0x41a890 sibling, normal via `float* n = tr->n` before the Sub calls, a/b/c and ia/ib/ic read in orders that fix the first-loop register order, u (dtor) / w (plain) swapped to the original's EH layout, edge insert `id = next; e->id = id; ... next++`, ColTriRaw.v ints. Open: tr lives in edi (orig esi, a copy `mov edi,esi` after the lea), b stays on the stack (orig ebx), nVerts/V/W in edi (orig nv edi, W edi), table in [ebp-0x3c] and this in [ebp-0x10] in the edge loop. No gain: pa/pb/pc as expressions, TR for SetTriple/radius/stores (worse, 380-520), *to=1 order, nv direct, W declared first.
// Merge review 2026-12-09: merged without the one-use `float* n = tr->n` alias before the Sub calls (steering; 277 -> 279 lines without it).
// 2026-12-09 (iteration 117, rung 2b): no gain, source unchanged (2394 vs 2386, 1433 differing, insdiff --norm 279). Tried ~45 compiles: a/b/c read straight from TR.v[] before `tr = &TR` in orders abc..cba (orig loads +0x28,+0x30,+0x2c = a,c,b into edi,eax,ebx; best 275-277 lines but 2396 bytes and 1516-1519 differing, ours puts a in ebx and tr in edi); declaration orders of a/b/c, ti2 removed, `id` declared outside EDGE, table/remap local copies, table const/EdgeEnt* (all identical output); edge search hi-first, while-form, id=next order, nested if/else (worse or equal); W size via nVerts member, unsigned, volatile nv, W/V order, W after tris (2386 bytes but wrong order, 1568 differing), verts/wverts stores after both news (the second new[] size stays CSE'd into a stack temp, `lea` + `mov [ebp-N],eax`, where the orig recomputes `mov eax,edi; shl 4; add 4`: that is the -16 byte hunk at line 142). Lead: orig keeps table in ebx and id in edi in the edge loop with tr in esi; ours has tr in edi, id in ebx and table on the stack.
// 2026-12-13 (iteration 135, rung 3b, ~60 compiles): 2394 -> 2389 bytes (orig 2386), 1433 -> 1268 differing, insdiff --norm 279 -> 134 lines. Plain changes: a/c/b read from TR.v[] before `tr = &TR` (so tr gets esi like the original), edge id stored through TR.e[K] (tris reloaded), edge insert `id = next; e->id = id; e->lo = LO; next++; e->hi = HI`. Together they gave the gain (each alone ~0). No gain: size-recompute for the W new[] (nVerts direct, nv copies, W before V, helpers; the -16 hunk), q via local ColVert* va (2386 bytes but 145 lines, wrong fld order), q via pa[] (worse, 181), cursor loop (622), a/b/c orders/unsigned, double kk, prefix-sum loop forms. Left: `float* n = tr->n` early (orig add esi,0x18 before first Sub) is steering; nVerts in edi for prefix loop; W size recompute; first EDGE jmp/reload tail.
// 2026-12-14 (iteration 146, rung 3b, ~30 compiles): 1268 -> 1242 differing, insdiff --norm 134 -> 124 lines, size 2389 (orig 2386). Natural change: the triOk cursor `to` replaced by `triOk[i] = 1` (drops the early ecx load of the cursor in the filter-loop preheader). No gain: `to` init in the for header / after st,tp / to++ at body end (128), triOk[i] store position, prefix-sum loop forms (while, cnt local, total-n), ey/ez int-copy interleave in the p3 block (scheduler output identical), W size via nVerts member / V via member / LW distinct type (2391, 216 lines) / forceinline NewV helper (138). Left: the -4 frame slot is the CSE'd `nv*16+4` of the second new[] (orig recomputes from edi, no spill); fsub vs int-copy scheduling in the p3/p1 distance blocks; *to-store scheduling after the remap stores.
// 2026-12-14 (iteration 153, rung 3b, ~40 compiles): 2389 -> 2380 bytes (orig 2386), 1242 -> 761 differing, insdiff --norm 264 -> 251 lines (match.py count). Natural changes: the first verts new[] reads the nVerts member while W keeps the nv copy (the second size stops being CSE'd into a stack temp: the -16 hunk is gone), the prefix-sum loop indexes remap[i] instead of a cur pointer. No gain: member-store group reversed (1254), nt copy for the nTris news, nv in the prefix loop, iz read after ey -= (1130-1269), p3 block int-copy/ex order (identical), q via pa[] (1028), q operand order (identical), TR.e[] in the e fixup (identical), filter loop tp = st + i (1849). Left: orig computes the W size after `xor eax,eax` (scheduling), `*triOk = 1` right after nTris++ (orig keeps the cursor store there), fld vert before fmul n in the plane-distance sum, edge-loop register ranks.
// 2026-12-14 (iteration 154, rung 3b, ~25 compiles): no byte gain (2380 vs 2386, 761 differing, insdiff --norm 251). Natural cleanup kept (identical output): ColTriRaw.v[] for the tris int stores/reads (no ti[k*16+N] raw offsets), `tr->n[1] = 1.0f`, ti2 alias dropped. No gain: `to` cursor with *to=1 after nTris++ (1637 differing), triOk[i]=1 reordered around nTris++/remap stores (identical or +3), q as const ColVert& (806), q operand order / single-expression sum (identical), wverts via &wverts[a] / reversed lea operands (identical), W local base (1238), table as EdgeEnt* (identical), nv after V (identical), while-form / swapped nVerts++ in the weld loop (identical / 767), iz read after ey -= in the first filter block (788). Left: cursor store timing, fld vert before fmul n, scratch register rotation (orig V size in edx, W size in eax; ours ecx/edx).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf: no change.
// 2026-12-17 (iteration 262, ~25 compiles): 761 -> 645 differing (2380 -> 2381 bytes, orig 2386), raw insdiff 278 lines: the plane distance is `tris[i].d = PlaneD(VP(&verts[a]), tris[i].n);`, the sibling 0x41a890's own spelling (old q lines in `#if 0`): the original flds the vertex before the normal. Same 645: TR.d =, VP(verts + a), VP(a + verts), n.Dot(vertex). Worse: q with tr->n[k] (1042), tr->n + tr->d (800), PlaneD(*(ScenePoint*)pa, ..) (1025), the centre copy as the sibling's `*(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c` (828, 2378 B) or from ((SceneSphere*)tr)->center (1014). Real `std::logic_error(std::string("missing collision model"))` message (ReadBatch lever): 2580/942, the logic_error copy expands fully inline (the original calls assign(str,0,npos)); with 10-16 trailing discarded inline calls (probe only) 2382/762 with the copy's assign a call but the temp's _Eos inline (original: _Eos call): CStr/ErrStr kept. Left: first EDGE (original reloads hi inside the search loop and next at the found-path join, jmp + 3-byte reload = the size gap), `add esi,0x18` before the first Sub, fsub/int-copy scheduling in the filter blocks, triOk cursor store, [a*16+verts] base/index order.
// 2026-12-18 (iteration 264, ~110 compiles): 645 -> 55 differing, 2381 -> 2386 bytes (the original size), raw insdiff 276 -> 44 lines; EH structure unchanged. (1) Filter blocks: `Vec3 d = *p2; d -= *p1; if (d.SquaredLength() > eps)` (Vec3, not the POD S414Vec3: with S414Vec3 d.x is copied too and d gets its own slot, 1791): d shares the Sub temporary's slot at ebp-0x48 and every filter-loop slot (triOk cursor -0x18, iy/iz gone) is the original's (645 -> 471). (2) Edge insert as the inline function EdgeId with `int id = 0;` set only on the match break and `if (id == 0)` after the loop: the empty-slot exit threads into the insert, `next` is reloaded on both paths, hi reloaded inside the loop (the size gap; 471 -> 59). Insert order `id = next; e->id = id; next++; e->lo; e->hi` fixes the third edge's store order (59 -> 55, the old order 59). Identical bytes (kept, readability): ColTri-typed `tris[i].v[k] = &wverts[x]`, Vec3* pa/pb/pc (no casts in X87Cross/SetTriple), EdgeEnt* table, `tris[i].c` centre source. Not kept: `float* n = tr->n;` before X87Cross (the sibling 0x41a890's spelling; 55 -> 26, the `add esi,0x18` hunk; a one-use temp in a NONMATCHING function). No threading (tried, 2381-2406 B): `id = e->id; if (id == 0)` with `if (!e->id) break` / `||` / for(;;e++) / while(e->id) loops, `if ((id = e->id) == 0)`, `int id = e->id; if (e->id == 0)`, if/else id arms, id assigned at the loop top (threads but id in ecx: 571), `TR.e[K] = e->id` after an e->id-only insert (threads, 2386 B, 570-574: the join reloads e->id), return-based EdgeId/FindEdge splits (467-552), ternary with a NewEdge helper (2400). No change: 1-8 file-scope and 1-5 block-scope typedefs (not a symbol-count tie), `&wverts[a]` / `a * 0x10 + wverts`, centre copy as a Vec3 / ColLocal / ScenePoint assignment (589-605), z-first copy (27), PlaneD(*pa) (854). Left (55): lea base/index order at wverts[a], pa/pb/pc and the PlaneD vertex ([a*16 + verts] in the original), the centre copy (original: centers in eax, two loads ahead of the stores), the `add esi,0x18` n pointer.
// 2026-12-18 (iteration 265, ~90 compiles): 55 -> 18 differing (2386 B, the original size). ColSrcMesh::verts is Vec3*
// (`&vb[ib]`, no `(Vec3*)(vb + i * 3)` casts: identical); the weld copies are Vec3 assignments from VM->verts[i] (with a
// `Vec3* s` local in between 55 -> 59: the PlaneD x-term operand tie flips; without it identical); the named normal pointer
// before X87Cross as the sibling 0x41a890 writes it (55 -> 22, the `add esi,0x18` hunk); wverts / verts through loop-body
// pointers wv / vv as the sibling's `ColVert* wv = wverts;` (22 -> 18: the wverts[a] and pa/pb/pc leas; wv alone 25, vv alone
// 23; `wv + a` / `vv + b` spellings identical). Not kept: a shared inline TriNormal(n, p0, p1, p2) helper for both
// constructors (cross hunk fixed in both, but the PlaneD x-term tie flips in both: 0x419f30 26, sibling 0 -> 6; plain or
// __forceinline, reference or pointer parameters); wv / vv declared together at the top (854 / 1362); PlaneD through vv
// (848, vv lives across the calls) or a fresh `ColVert* vs = verts;` (18, identical), `verts + a` (identical); centre copy as
// a Vec3 assignment (604 / 810), through tr->center (780), through a ColLocal* cs = centers (41: indexed stores) or
// &centers[i] (598), a ColLocal struct copy (586, +1 B). Tie probes: file-scope typedefs and unused locals change nothing;
// renames of a/b/c, pa/pb/pc, n, tr change nothing; ANY dead statement in this function (`int dead = a * 3;`, probe only)
// flips the sibling's PlaneD x-term (0 -> 6 for 1..64 statements) and moves this one 22-44: the commutative ties follow the
// code compiled before them, not the symbol count. Left (18): the PlaneD vertex lea ([verts + a*16], original [a*16 + verts])
// and the centre copy (original: centers in eax plus the offset, then a 12-byte block copy two loads ahead; ours the offset
// in eax and one load ahead: the original's shape is a compiler-generated struct copy, but no typed source for it found).
// 2026-12-18 (iteration 266, 2 compiles, nothing kept): centre copy as `centers[i] = *(ColLocal*)tr->center;` (a struct copy from the
// record's own centre): 2401 B / 811 (the cast also moves the frame); budget went to the shadow-context typing. Left (18) as above.
// 2026-12-21 (iteration 286, ~12 compiles, nothing kept: 18): the centre copy as the exact sibling 0x41a890 writes it, Vec3::operator=
// (`*(Vec3*)&centers[i] = *(const Vec3*)tris[i].c`, probe with the casts): the copy takes the original's shape (x and y loaded ahead
// of the first store), but with ecx / edx swapped, and `this` reaches the normalise join in ecx (radius branch `mov ecx,[ebp-0x10];
// xor eax,eax`, the normalise branch's `mov eax,ecx` gone): 2383 B / 600. The same ecx / edx swap as MeshSet::Load 0x401cf0's Vec3
// copy (iteration 286): the original's centre copy is that assignment, what is left is a register preference, not the copy form.
// Also measured: a ColLocal struct copy `centers[i] = *(const ColLocal*)tris[i].c` (2387 / 586: VC6's block copy copies the source
// pointer, `mov eax,esi`, and loads nothing ahead), `ColLocal* cs = centers; cs[i].x = ...` (41: centers loaded into eax first as
// in the original, but indexed stores), `ColLocal& cs = centers[i]` (598), the centre copy before PlaneD (599), the copy first in
// the loop body (737), PlaneD over a `const ColVert&` overload (`PlaneD(verts[a], n)`, no VP cast: 624, lea still [verts + a*16]),
// PlaneD's line removed (probe: the copy stays unhoisted, 843).
// 2026-12-22 (iteration 287, ~40 compiles, 18 unchanged): kept (same bytes): the normalisation as the sibling 0x41a890's
// `ColVec& m = tris[i].n; m *= ...` (old lines in #if 0). The centre copy: every form that names the destination (Vec3::operator=,
// a free __forceinline SetV / SetC with reference or pointer parameters, `ColLocal& ce = centers[i]`, `ColLocal* cs = centers`
// anywhere in the body plus the copy, `centers + i` / `i + centers`) flips `this` at the radius / normalise join to ecx (radius
// branch `mov ecx,[ebp-0x10]; xor eax,eax`): 598-604. Only the component stores keep the join in eax. `ColLocal* cs = centers;
// cs[i].x = ...` gives the original's in-place `mov eax,[eax+0x1c]` (41: indexed stores, one load ahead), as MeshSet::Load's named
// deref does (iteration 287 there); the original's `add eax,edx` (centers + offset into centers' register) and the two-ahead copy
// need a named destination, so the original must also have something that keeps the join in eax (not found). Same 600 with a
// source pointer variable, a `vs = verts` PlaneD variable or both; a POD struct copy is a block copy (586, `mov eax,esi`);
// tr->center as the source 808.
// 2026-12-22 (iteration 289, ~45 compiles, 18 unchanged): kept (same bytes, readability): `ColTri* tr = &tris[i]` (the record's own
// type, as the sibling's `ColTri* t`) instead of the ColTriRaw view (old lines in #if 0). Where the named-destination forms differ
// (Vec3::operator= as the sibling writes it, 604): after the join the original has this, centers and the destination in eax
// (centers loaded in place, `add eax,edx` adds the i*12 offset in edx), verts in ecx; with operator= the destination coalesces with
// the OFFSET instead (offset / verts / destination eax, this ecx, centers edx), so `this` leaves eax. The exact sibling 0x41a890 also
// adds offset-first (`mov eax,esi; add eax,ebx`). Probe without `pad24 = 0` (this reloaded after the join): still ecx (755), so the
// post-join code decides, not the branches. operator= also flips the weld loop's [eax+edi-0xc] stores to [edi+eax-0xc] (a tie in
// earlier code). Same 604 (not a tie): 1-6 dead int statements at the function top, before SetTriple, PlaneD or the edge table; 1-4
// extra no-op inline calls; a separate class with its own operator= (user, `{ Vec3 p; }`, `: Vec3`); `centers + i` / `i + centers`;
// `Vec3* cs = (Vec3*)centers` named at the copy, before PlaneD or declared at the function top; the radius branch through tris[i]
// (610); n via &tris[i].n.x; ColTri* tr; `pa = &VP(&verts[a])` before PlaneD (36 component / 604). Component forms: `(centers + i)->x`
// and a `(const Vec3*)` source 18; `tr->center[k]` 782; `vv = verts` before PlaneD 18; weld copies component-wise 1274 / 1279.
// A __forceinline helper taking the base, the index and the source (`*(Vec3*)&c[k] = v`: 604; component stores through the named
// base c: 45, centers in place but indexed stores, as the named `cs` of iteration 287).
// Corpus: a register-to-register copy loading two ahead occurs in 2 of 1508 exact functions, both member copies (Pair::Assign
// 0x424300 `a = o->a; b = o->b;`, StageConstructPair 0x40c4a0 `new (p) StagePair(v)`): the centre copy is a member operator= / copy.
// Lead: a source form where the strength-reduced i*12 offset is the SECOND operand of the destination add.
// 2026-12-22 (iteration 290, ~25 compiles, 18 unchanged): kept (same bytes in all seven ColModel functions and in the ten other
// TUs that include unk_419f00.h): ColModel::centers is Vec3* (every user: eh vector ctor / delete[] with the folded empty Vec3
// ctor 0x490ad0 / dtor 0x402c90 and element size 0xc, Vec3::operator= in the sibling 0x41a890, a 3-float point in Transform
// 0x41b270); `new Vec3[n]` replaces `(ColLocal*)new LL[n]`, the sibling's copy loses its destination cast. The component
// copy stays (18). Not the add order (all 604 with Vec3::operator=, offset still the add's first operand): a ColModel
// accessor `Vec3& Center(int)`, a vector-like `Vec3* Begin()` + `*(Begin() + (unsigned)k)`, a 4-byte wrapper member with
// operator[] (int, or unsigned through begin()), `(*&centers)[i]`, `centers[(unsigned)i]`, a byte-offset form, operator=
// returning void (scratch vec3.h). Worse: `Vec3(tr->c[0], ..)` temp (824, 2413 B), `Vec3(*(const Vec3*)tris[i].c)` (634),
// `((SceneSphere*)tr)->center` (812), a FinishTri(ColTri&, Vec3& centre, const ScenePoint&) helper for PlaneD + copy (645).
// Corpus: base-first `add` of a member base and a strength-reduced offset in memory appears only under std::vector::operator[]
// (T_56b0b4::ReleaseDevices / CreateEffects); raw member pointers give offset-first (CarRain::Render `&drops[i]`).
// 2026-12-22 (iteration 296, ~20 compiles, 18 unchanged, nothing kept): integer analogue of the refined naming rule (NOTES iteration
// 295) for the two reversed adds (PlaneD's `[verts + a*16]`, original `[a*16 + verts]`; the centre add offset-first, original
// centers-first). Both reversed adds pair a this-member pointer with an optimizer temp (the a*16 CSE in edi, the strength-reduced
// i*12 in [ebp-0x24]), and in both listings the two sites run opposite to each other, so a single rank flip would explain both.
// No naming moves either: the edge loop's `i` as one function-scope counter first named in the filter loop (older than centers;
// identical bytes, frame included); centers reached only through an inline accessor `CentresOf(this)` at the allocation and the
// copy (inline-only leaf, identical); typedef counts 9, 12, 15, 19, 23, 27, 31, 36, 41, 46, 51, 56, 60, 63 before the marker (all 18,
// 0x41a890 stays exact: no symbol-count tie). Rule 4 would predict the original's PlaneD order from `a` named after verts, but the
// operand there is the CSE temp, not `a` (the rule excludes optimizer temps, NOTES iteration 293). Re-measured: the sibling's
// operator= copy (`centers[i] = *(ScenePoint*)tris[i].c`, probe) 2383 / 604 (this to ecx at the join, add still offset-first).
ColModel::ColModel(void* meshp, int)
{
    ColSrcMesh* mesh = (ColSrcMesh*)meshp;
    int z = 0;
    root = (TriNode*)z;
    int srcT;
    if (mesh->nVerts == 0 || (srcT = mesh->nTris) == 0) {
        throw ColLogicError(CStr("missing collision model"));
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
            if (d.SquaredLength() > DAT_004e134c) {
                Vec3* p3 = &vb[ic];
                d = *p3;
                d -= *p2;
                if (d.SquaredLength() > DAT_004e134c) {
                    d = *p1;
                    d -= *p3;
                    if (d.SquaredLength() > DAT_004e134c) {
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
    int nv = nVerts;
    ColVert* V = verts = (ColVert*)new LV[nVerts];
    ColVert* W = wverts = (ColVert*)new LV[nv];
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
        if (tr->radius == DAT_004e134c) {
            tr->id = 0x13;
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
            float* n = &tr->n.x;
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
        centers[i].x = tris[i].c[0];
        centers[i].y = tris[i].c[1];
        centers[i].z = tris[i].c[2];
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
        ColTriRaw* q = (ColTriRaw*)tris + i;
        q->e[0] = (int)((char*)ints - 4 + q->e[0] * 4);
        q->e[1] = (int)((char*)ints - 4 + q->e[1] * 4);
        q->e[2] = (int)((char*)ints - 4 + q->e[2] * 4);
    }
    }
    delete table;
    delete remap;
    ClearInts();
    DAT_00508504 += nVerts;
    DAT_00508508 += nTris;
    DAT_0050850c += nInts;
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
