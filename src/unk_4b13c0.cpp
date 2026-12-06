// BMF model chunk readers (0x4b13c0-0x4b1af0).
#include "unk_4b13c0.h"
#include "unk_4ba440.h"
#include "view_object.h"
#include "unk_481390.h"
#include <string.h>

struct V3 { float x, y, z; };
struct NegSrc { float* Negate(float* out) const; }; // 0x4203b0 Vec3::operator-

// FUNCTION: RALLYTROPHY 0x4b13c0
// Was: NONMATCHING, original copies the 3rd vector through a stack EntryVec3 with fld/fst and has one EH state; ours 773 vs 626 bytes
// Tried 2026-10-30 night: ~20 variants (199->4 insns, size 626 now equal): Bal(1) x3 at end for inline budget (first three string compares out of line), EntryVec3 a/b/c declared up front (EH state 3), ReadVertices/ReadBatch/ReadBatchSmall as (file, e) members, unsigned loop test, f[9]=f[10]=s; still differs: VC6 emits `fstp [e+0xc]` (c.x) early instead of after the f[0] store, shifting 4 store/reg insns; volatile stores, store reorders and permute -r 20 did not move it.
// Tried 2026-11-01 re-pass: 19 more variants (f[0..5] store reorders, volatile on single stores, int-temp copy, c.x/c.y/c.z read orders, c=*pc); source store order is ignored, stays at 4 insns (volatile f[0] or f[1] gives 7-8, volatile pc->x 20); permute -r 40 best also 4.
// Tried 2026-11-01 structural pass: ~180 variants (volatile on every single store and every pair of the 11 f[] stores in two orders, all 24 group orders of a/s/b/c stores, inline SetM(f,a,s,b,c) helper, chained c.x=cx=pc->x, plain float c copies, scoped pc, flag tests before stores, int temps for c.y/c.z); only source order "a, s, b, c" keeps 4; volatile f[2] puts fstp in place but moves add esp/f[1]/f[2] (6). VC6's scheduler places the fstp of the live x87 c.x independently of source order once the int-mov stores are fixed; no source construct found that delays it.
// Tried 2026-11-16 (round 19): 10 more variants (c.x/cx assigned after int copies, before them, c.y/c.z as float copies, f[3] stored last or in order, all-float cx/cy/cz temps); all 4 insns (or worse, 58), nothing kept.
// 2026-11-18: double cx = pc->x with c.x/f[3] via (float)cx, in 9 placements (f[3] in place/last/after flag test, int copies before c.x, pc/f declared in other orders, f[0..2] stored before pc read): all stay at 8 raw insdiff lines, fstp [e+0xc] still early; early f stores 69-178. Nothing kept.
// 2026-12-04 (rung 10): exact. 1.00 witness found by hand at 0x4acb50 (v100.py says "none"): it stores the third vector by re-reading the reader's static buffer, i.e. a plain field-wise copy that VC6 forwards; in 1.01 only x can stay live (on the x87 stack). The entry's first 0x30 bytes are a SceneBounds (same fields ModelFile::ReadMesh fills), and storing through its typed ScenePoint members (inline operator=) instead of a raw float* keeps the forwarded fstp at its source position. Centre/min stay Vector3 block copies, max is a ScenePoint; no Bal(1) inline-budget filler is needed any more.
SceneEntry* ModelLoader::ReadMesh(File* file, unsigned int size)
{
    SceneEntry* e = new SceneEntry;
    int start = FUN_004a5fc0(file);
    Vector3 center, min;
    ScenePoint max;
    int flags = FUN_004af230(file);
    center = *FUN_004af4b0(file);
    float radius = FUN_004af490(file);
    min = *FUN_004af4b0(file);
    max = *(ScenePoint*)FUN_004af4b0(file);
    SceneBounds* bounds = (SceneBounds*)e; // EntryBase: the entry starts with its bounds
    bounds->c = *(ScenePoint*)&center;
    bounds->d = bounds->e = radius;
    bounds->a = *(ScenePoint*)&min;
    bounds->b = max;
    if (flags & 1)
        bounds->flags |= 1;
    if (flags & 2)
        bounds->flags |= 2;
    while ((unsigned)(FUN_004a5fc0(file) - start) < size) {
        ModelNamedValue* n = FUN_004af560(file);
        if (n->name.compare("VERTEXLIST") == 0)
            ReadVertices(file, e);
        else if (n->name.compare("POLYLIST") == 0)
            ReadPolys(file, e);
        else if (n->name.compare("BATCH") == 0)
            ReadBatch(file, e);
        else if (n->name.compare("BATCH2") == 0)
            ReadBatchSmall(file, e);
        else
            FUN_004af710(file, (ModelChunk*)n);
    }
    return e;
}

// FUNCTION: RALLYTROPHY 0x4b1640
// Was: NONMATCHING, the matrix rep movs is issued 8 instructions earlier than in the original (613/613, 53 bytes)
// Was: store/load scheduling of the record copies differs (592 vs 613 bytes)
// Tried 2026-10-30 night: float locals for v (fld/fstp stores), ScenePoint struct copy for position, store reorders, flag branch flip, 14 variants (49->38 insns); still differs: new size 0x17c vs 0x178 (ShadowObject empty-dtor members pad sizeof by 4 in unk_4ba440.h) and VC6 keeps a 0 in esi instead of immediates.
// Tried 2026-10-31 re-pass: placement new(operator new(0x178)) fixes the push size but adds a stray temp store (45 insns); volatile zero stores/Assign arg, z-local, float vs direct v.x/y/z, store reorders (38->35 with volatile w[0x16]=0, kept); still differs: VC6 keeps 0 in esi (cmp edi,esi / push esi) where the original uses test edi,edi + immediates + xor eax for 3 stores, and the ShadowObject size 0x17c vs 0x178.
// 2026-11-11: sizeof(ShadowObject) fixed to 0x178 (its three empty-destructor members now sit at 0x128/0x138/0x148
// as in the unwind table instead of padding the class), and the three position words are cleared with memset, which
// keeps the other zeros immediate as in the original: 251 -> 159 bytes. 2026-11-12: a three-step loop instead of
// memset gives the original's local xor + direct stores and the exact size (613/613, 143 bytes). Left: the original
// stores them 0x58, 0x54, 0x50 (ours ascending) and schedules the record copies differently.
// The copies are now loops too (position pair, two vectors at 0xa0/0xac): 143 -> 112 bytes, 613/613. The original
// unrolls the position pair and interleaves it with the other copies; ours keeps that pair as a real loop.
// 1680 orders of explicit pairs + loops were worse (29 insns).
// 2026-11-16 (round 21): copies unrolled as plain stores (zero loop kept for xor eax) with a hill-climbed statement order; 25 -> 20 insns differ, 112 -> 80 bytes, 613/613. Left: original schedules loads/stores of 0x54..0x5c position triple differently (stores 0x18,0x1c,0x14 first) and test edi,edi + immediate pushes instead of zero kept in esi.
// 2026-11-18: F11 chains (w[5]=w[0x2e]=, w[6]=w[0x2f]=, w[7]=w[0x30]=), explicit 18/1c/14 position stores, descending/w[0x16-i] zero loops: all worse (603-616 bytes, 84-259 differing); w[0x2f]=w[6] neutral (80). Kept 80.
// 2026-11-18: hand Assign -> real std::string::assign(x)/assign(x,0,npos)/operator= on a derived LStr (Grow/Eos alternatename), N=0..14 Bal(1): N<=1 788 bytes, N>=2 613 bytes and the SAME 80 differing bytes (string site is not the cause; assign(c_str,size) worse 674). Kept the old form.
// 2026-12-04 (rung 7): all raw w[] offsets replaced by typed ShadowObject/SceneNode/ModelPartRecord members (BITS word copies keep the integer moves); 80 -> 78 differing, 613/613, 30 statement-swap variants, same remaining diff.
// 2026-12-04 (rung 9): 1.00 witness: 1.00 clears local.m[12..14] after the matrix rep movs (like ReadView) and reads bounds.c back from position; 1.01 clears them before the copy, with a local xor eax zero. VC6 does that for memcpy through a SceneTransform& local (/Oa: the copy is not seen to overlap the clear); a known-dest memcpy keeps the clear after, and a clear written before the copy puts 0 in esi for the whole tail. Natural sibling order (position, copy, zero chain, bounds.c, position field-wise, a, b, d) with no BITS copies: 78 -> 53, 613/613. ~1900 compiles (120 orders x 7 copy spellings, zero chain/loop/memset/helper forms, copy loops, field orders, head literals). Left: the original issues the rep movs after c.x/pos.x/a.x/c.y/pos.y (8 insns later than ours).
// 2026-12-04 (rung 10, second pass): ~290 more variants, none below 53: block (Vector3) / operator= / field-wise forms for each of the five vector copies (243 combos), memcpy direct or through the reference at every position among the tail statements (clear-before-copy forms 242-261), bounds.c read back from position. The 1.00 code inlines the file readers and Attach, so the 1.00 -> 1.01 change may be inlining context only, not an edit of this tail. Left: same rep movs, 8 instructions early.
// 2026-12-05 (rung 10): exact. The reference was on the wrong side: a plain memcpy into o->local and the translation clear through a ScenePoint& (not the copy through a SceneTransform&). Evidence: block signatures of the tail (which loads/stores VC6's scheduler lets pass the rep movs) showed that with the direct copy the c/position/a stores do pass it and only the clear is held back; making the clear the access VC6 cannot see overlapping releases it too. ~35 compiles; the same form in ReadView is worse (46, its clear stays after the copy).
void ModelLoader::ReadLight(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    int type = FUN_004af230(file);
    ShadowObject* o;
    if (type == 0)
        o = new ShadowObject;
    else if (type == 1)
        o = new ShadowObjectB;
    else
        o = new ShadowCaster;
    Vector3 v = *FUN_004af4b0(file);
    float vx = v.x, vy = v.y, vz = v.z;
    float a = FUN_004af490(file);
    FUN_004af230(file);
    FUN_004af490(file);
    FUN_004af490(file);
    int flag = FUN_004af230(file);
    FUN_004af490(file);
    float b = FUN_004af490(file);
    float c = FUN_004af490(file);
    float d = FUN_004af490(file);
    o->q128.a = vx;
    o->q128.b = vy;
    o->q128.d = 0;
    o->q128.c = vz;
    o->f174 = a;
    o->f170 = d;
    o->f16c = c;
    if (flag)
        o->f158 = b;
    else
        o->f158 = 10000.0f;
    ((ModelRecordString*)&o->name)->Assign(*(std::string*)rec, 0, std::string::npos);
    o->position = *(ScenePoint*)&rec->first;
    memcpy(&o->local, &rec->transform, sizeof(SceneTransform));
    // The translation row is cleared through a reference: under /Oa VC6 does not see it overlap the copy and
    // issues the clear first, as the 1.01 code does, so the copied translation survives (1.00 cleared it after).
    ScenePoint& translation = *(ScenePoint*)&o->local.m[12];
    translation.x = translation.y = translation.z = 0;
    o->boundsA.c = *(ScenePoint*)&rec->first;
    o->position.x = rec->first.x;
    o->position.y = rec->first.y;
    o->position.z = rec->first.z;
    o->boundsA.a = *(ScenePoint*)&rec->fourth;
    o->boundsA.b = *(ScenePoint*)&rec->fifth;
    o->boundsA.d = rec->scalar;
    o->boundsA.flags &= ~3;
    Attach(o, rec->value);
}

// FUNCTION: RALLYTROPHY 0x4b18b0
// Was: 243/243 bytes, 16 differ: VC6 issues the first position y store before the Attach arg setup (built: after the zero stores); source order variants did not move it.
// 2026-12-03: plain float fov local fixed the fov store (24 -> 16); ~30 variants of position/memcpy/zero order, ScenePoint temps, early value load left the y store unchanged.
// 2026-12-04: ~170 more variants (BITS per-field copies in all 6 orders x both copies, zero-store forms, early value local, const-ref ScenePoint) all stay at 16; copy1 y-store scheduling is not reachable by source order.
// 2026-12-04 (rung 10): 1.00 witness found by hand at 0x4ad230 (v100.py says "none"; Attach is inlined there): 1.00 also has the first y store ahead of the zero stores (two adjacent `mov [ebx+0x18],edx`), so this is source shape, not a 1.01 edit. 96 variants, all 16 or worse: position via ScenePoint copy / forceinline SetPos(const Vector3&) / by-value helper / field-wise, matrix via memcpy / SceneTransform or Matrix struct assignment / forceinline helper (all 16), memcpy through a SceneTransform& (34), zero chain or helper, zeros after the second position (53-95). Left: the same single store, 4 instructions late.
// 2026-12-04 (rung 10, second pass): ~130 more variants, all 16 or worse: SceneNode*-typed forceinline helpers (SetPos/SetLocal/ClearPos/whole-setup, each site and combined), the setup nested in Attach's argument expression, pointer/by-value/constructor setters, Vector3 block copies or memcpy for either position copy (37-89), all 24 statement orders with or without an early value local, zero stores separate/loop/memset. Notes: plain field-wise copies let VC6 delete the first position copy outright (228 bytes), so the original went through an inline operator=(const&); with Attach(view, 0) the y store moves ahead of the zero stores, so its slot follows the argument load. Left: the same single store, 4 instructions late.
// 2026-12-06 (rung 10, last mile): exact. The ReadLight form: translation cleared through a ScenePoint& after a plain memcpy, and the second position copy field-wise (the first stays an operator= copy). A 636-variant grid over which of position/source/translation/local/transform go through a reference, copy spelling, clear chain vs separate stores and copy forms found 4 exact forms; this is the simplest.
void ModelLoader::ReadView(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    ViewObject* view = new ViewObject;
    view->nearPlane = FUN_004af490(file);
    view->farPlane = FUN_004af490(file);
    float fov = FUN_004af490(file);
    view->fov = fov;
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    memcpy(&view->local, &rec->transform, sizeof(view->local));
    // As in ReadLight: the translation clear goes through a reference so VC6 issues it ahead of the copy.
    ScenePoint& translation = *(ScenePoint*)&view->local.m[12];
    translation.x = translation.y = translation.z = 0;
    view->position.x = rec->first.x;
    view->position.y = rec->first.y;
    view->position.z = rec->first.z;
    Attach(view, rec->value);
}

// FUNCTION: RALLYTROPHY 0x4b19b0
void ModelLoader::ReadView2(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    ViewObject* view = new ViewObject;
    view->nearPlane = FUN_004af490(file);
    view->farPlane = FUN_004af490(file);
    view->fov = FUN_004af490(file);
    view->flag = FUN_004af230(file) != 0;
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    *(ScenePoint*)&view->local.m[0] = *(ScenePoint*)rec->transform.m[0];
    *(ScenePoint*)&view->local.m[4] = *(ScenePoint*)rec->transform.m[2];
    *(ScenePoint*)&view->local.m[8] = (ScenePoint&)-*(Vec3*)rec->transform.m[1];
    view->local.m[12] = view->local.m[13] = view->local.m[14] = 0;
    view->position = *(ScenePoint*)&rec->first;
    Attach(view, rec->value);
}
