// 2026-12-14 (iteration 168): one TU with the former unk_417540.cpp (Stage::FUN_00417540 sits between PropStage::Reset
// 2026-12-14 (iteration 173): segment 0x416e61..0x4182d0 only; BoundsNode 0x4182e0.. moved to unk_4182e0.cpp.
// 0x417430 and NearSphere 0x417e60 in the original). Bytes identical (FUN_00417540 stays 2339 vs 2332, 1861 differing).
// Stage animals/props (0x416f30 group).
#include "nullstr.h"
#include "stage.h"             // 2026-12-15 (iteration 228): the full Stage; Load / Reset / NearSphere are its members (the PropStage view is gone)
#include "unk_416f30.h"
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): PropPath's shared std::string part
#include <stdlib.h>
#include <math.h>
#include "rallytrophy.h"
#include "unk_481390.h"
#include "unk_418570.h"
#include "scene_object.h"
// 0x417540: per-player update of the roaming animal (picks a path record near the player, walks it, drops a hit sphere).
#include "unk_417540.h"
#include "x87_cross.h"
#include "unk_4af950.h"             // ModelFile (Stage::Load)
#include "model_triangle_cache.h"    // MeshNode (the animal's mesh)
#include "unk_45e480.h"              // Car (2026-12-15, iteration 244: the player's car; its body is CarBody)

extern int DAT_00501454, DAT_00501458, DAT_0050131c;
extern char DAT_005084f4[];            // _itoa scratch buffer (stage number; only PropStage::Load uses it)
// 2026-12-15 (iteration 228): these stage-side stand-ins are gone: ModelBlob is ModelFile (include/unk_4af950.h), AnimalObj is MeshSetLoader
// (include/unk_401cf0.h), PropVirt a SceneNode, StageCheckpointLookup::Nearest Stage::NearestCheckpoint, MeshContainer::At MeshList::At (include/mesh_list.h).
#if 0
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

#endif
extern int DAT_004f6048;
extern float DAT_004e138c;

static __forceinline void Reserve(std::vector<void*>& v, unsigned n) { v.reserve(n); }

extern float DAT_004e1330, DAT_004e1404, DAT_004e1348, DAT_004e1400, DAT_004e13dc;
extern float DAT_004e13f4, DAT_004e13f8, DAT_004e138c;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// 2026-12-15 (iteration 231, reverted): AVec as `struct AVec : Vec3` (members pos / vec1384 / dir become Vec3 values, only `*=` and the
// Length sum order kept) removes the `(const Vec3&)DIR` casts but moves Stage::FUN_00417540 2334 -> 2339 bytes, 1802 -> 1829 differing: the
// members then copy through Vec3's user operator= (suspected cause, not isolated) where AVec's implicit copy moves ints. Kept as it was:
#if 0 // 2026-12-19 (iteration 272): moved to include/stage.h (the type of the Stage members animalSide / animalDir; ScenePoint operands added). Old text:
struct AVec {
    float x, y, z;
    void operator-=(const AVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void operator+=(const AVec& v)
    {
        x += v.x;
        y += v.y;
        z += v.z;
    }
    void operator*=(float k)
    {
        x = k * x;
        y = k * y;
        z = k * z;
    }
    float Length() const
    {
        float c = z, b = y, a = x;
        // 2026-12-15 (iteration 243): one expression; the original takes the fsqrt before it pops x / y / z. Old lines:
#if 0
        float s = a * a; s = b * b + s; s = c * c + s; // original: (x*x + y*y) + z*z
        return (float)sqrt(s);
#endif
        return (float)sqrt(a * a + b * b + c * c);
    }
};

#endif
// Locals of the update are Vec3-like objects with an empty destructor (cleanup states 0-8 in the original) and
// the hit sphere is a 16-byte object of the same kind; the direction scale returns a plain AVec (no state).
#if 0 // 2026-12-19 (iteration 272): moved to include/stage.h. Old text:
struct AnimVec : AVec { AnimVec() {} AnimVec(float x_, float y_, float z_) { x = x_; y = y_; z = z_; } ~AnimVec() {} AnimVec& operator=(const AVec& v) { x = v.x; y = v.y; z = v.z; return *this; }
    AnimVec(const Vec3& v) { x = v.x; y = v.y; z = v.z; } }; // 2026-12-15 (iteration 243): from the car body's position
#endif
// 2026-12-19 (iteration 275): AnimSphere is the SceneSphere (include/scene_object.h): UpdateAnimal stores it as the trace's
// sphere and passes it to Stage::CollectInSphere (SceneSphere*) as every other caller does; the centre's ScenePoint gives the
// empty-destructor EH state. Old line:
#if 0
struct AnimSphere { float x, y, z, r; ~AnimSphere() {} };
#endif
// 2026-12-15 (iteration 230): AnimDir retired: 0x40b0c0 is the real Vec3::operator*(float); FUN_00417540 writes
// `(Vec3&)a += (const Vec3&)DIR * k;` (full-expression temporary; AVec / AnimVec stay as the stand-ins of the members, the casts bridge
// them). Stage::FUN_00417540 unchanged (2334 bytes / 1802 differing, NONMATCHING as before), ehcheck unchanged. Old text:
#if 0
struct AnimDir { AVec Scale(float k) const; };          // 0x40b0c0 (Vec3::operator*(float)), hidden POD result
#endif
// 2026-12-19 (iteration 277): AnimTrace is the TriCollector (include/unk_418570.h; AnimTraceView below). Old text:
#if 0
struct AnimTrace {                                      // the hit collector at Stage + 0x13b8 (AnimalTrace layout)
    int alloc;
    void* first;                                        // 0x04
    void* last;                                         // 0x08
    void* end;                                          // 0x0c
    int pad10;
    AVec lo;                                            // 0x14
    AVec hi;                                            // 0x20
    // 2026-12-19 (iteration 275): the SceneSphere (previous line `AnimSphere* sphere;                                 // 0x2c`: commit 495f1c4).
    SceneSphere* sphere;                                // 0x2c
    int mode;                                           // 0x30
};
#endif

#if 0 // 2026-12-19 (iteration 272): unused (the records are StageProp). Old text:
struct E24 { float f[9]; };
struct V24 {
    int alloc; E24* first; E24* last; E24* end;
    unsigned int size() const { return (first == 0 ? 0 : (unsigned int)(last - first)); }
};
#endif

// Typed view of the Stage words the animal update touches (Stage itself is the partial class of unk_481390.h here).
#if 0 // 2026-12-15 (iteration 244): unused (w139c / w13a0 are floats). Old line:
union AnimWord { int i; float f; };       // zeroed as int, accumulated as float
#endif
#if 0 // 2026-12-19 (iteration 272): unused (the spawn log is read as Stage::saveBlock word pairs). Old line:
struct AnimHist { unsigned int idx; int time; };
#endif
// 2026-12-18 (iteration 271): UpdateAnimal reads record / elapsed / active / distance / phase / animal / replayMode / logCount / logCursor
// through the real Stage members (include/stage.h: animalRecord ... saveHead2); they stay here only as the view's layout.
#if 0 // 2026-12-19 (iteration 272): retired: UpdateAnimal reads the real Stage members (scene.animal* ini values, vec1378, animalSide / animalDir,
      // recs13a8 as StageProp, saveBlock as (record, time) word pairs); the trace has its own view below. Old text:
struct AnimStageView {
    BYTE pad0[0x234];
#if 0 // 2026-12-18 (iteration 271): named after the stage ini keys StageConfigLoader::LoadConfig 0x411600 stores there (include/unk_411600.h). Old line:
    float speedA, speedB, phaseScale, radius, fade, limScale;   // 0x234..0x248
#endif
    float speed[2];                       // 0x234: AnimalSpeed (speed[0] walking, speed[1] inside the scare distance)
    float animationSpeed;                 // 0x23c: AnimalAnimationSpeed (animation phase per unit walked, over speed[0])
    float activateDistance;               // 0x240: AnimalActivateDistance (spawns on a record within this distance of the player ...)
    float scareDistance;                  // 0x244: AnimalScareDistance (... and outside activateDistance - scareDistance)
    float probability;                    // 0x248: AnimalPropability (sic; chance per spawn, 1023 = always)
    BYTE pad1[0x136c - 0x24c];
#if 0 // 2026-12-18 (iteration 271): renamed (cur / ms; the uses in Stage::UpdateAnimal follow). Old lines:
    int cur;                              // 0x136c: current record index or -1
    int ms;                               // 0x1370
#endif
    int record;                           // 0x136c: index of the path record being walked, or -1
    int elapsed;                          // 0x1370: ms since the walk started
    int active;                           // 0x1374
    AVec pos;                             // 0x1378
#if 0 // 2026-12-18 (iteration 271): renamed. Old line:
    AVec vec1384;                         // 0x1384
#endif
    AVec side;                            // 0x1384: up x dir (the model's first row)
#if 0 // 2026-12-15 (iteration 243): an AnimVec (its operator= from a record point); bytes unchanged. Old line:
    AVec dir;                             // 0x1390
#endif
    AnimVec dir;                          // 0x1390
#if 0 // 2026-12-15 (iteration 244): plain floats (the zero stores are 0.0f; same bytes). Old line:
    AnimWord w139c, w13a0;                // 0x139c, 0x13a0
#endif
#if 0 // 2026-12-18 (iteration 271): renamed. Old line:
    float w139c, w13a0;                   // 0x139c: distance walked along the record, 0x13a0: animation phase (0..1)
#endif
    float distance, phase;                // 0x139c: distance walked along the record, 0x13a0: animation phase (0..1)
#if 0
    AnimalPart* animal;                   // 0x13a4
#endif
    MeshSet* animal;                      // 0x13a4 (2026-12-15, iteration 228: was AnimalPart*, a phantom class for MeshSet::Interp)
#if 0 // 2026-12-18 (iteration 271): renamed (the replay log of the spawns: Stage::SetReplayMode / Save / LoadSaveBlock, src/unk_416e70.cpp). Old lines:
    V24 recs;                             // 0x13a8: path records
    AnimTrace trace;                      // 0x13b8
    int mode;                             // 0x13ec
    int histCount;                        // 0x13f0
    int histCursor;                       // 0x13f4
    AnimHist hist[64];                    // 0x13f8
#endif
    V24 records;                          // 0x13a8: path records (Stage::recs13a8, StageProp)
    AnimTrace trace;                      // 0x13b8
    int replayMode;                       // 0x13ec: Stage::replayMode (1 = record the spawns, 2 = replay them)
    int logCount;                         // 0x13f0: Stage::saveHead (spawns logged; saved)
    int logCursor;                        // 0x13f4: Stage::saveHead2 (next spawn to replay)
    AnimHist log[64];                     // 0x13f8: Stage::saveBlock (record index, race time; saved)
};
#endif
#if 0 // 2026-12-19 (iteration 272): the view is retired except the trace (below); dir / pos are Stage::animalDir / vec1378. Old lines:
#define SV ((AnimStageView*)this)
#define DIR (SV->dir)
#define POS (SV->pos)
#endif
// 2026-12-19 (iteration 272): the view keeps only the ground trace at 0x13b8. Stage's own members there are a vector<void*> (ptrs13b8) and StQuery: a
// TriCollector member (what UpdateAnimal uses: hits.Erase, CollectInSphere, Cast) makes ~Stage 0x40ebc0 inline the hit vector's destructor
// (2012 B, 770 differing; the original calls the out-of-line ~vector 0x401bb0 at 0x40efcd, as for its other pointer vectors), so the
// Stage member stays as it is and the trace is reached through this view.
#if 0 // 2026-12-19 (iteration 277): the trace is the TriCollector (AnimTrace / AnimalTrace retired: hits = first / last, mn / mx = lo / hi, limit =
      // mode; Erase 0x484380 = TriVector::Erase, Cast 0x418b90 = TriCollector::Cast). The Stage member stays (see above; an out-of-line
      // ~TriCollector, which would keep ~Stage's call to 0x401bb0, changes Car::~Car 0x461a40 and ViewManager::~ViewManager 0x456620, which
      // inline the hit vector's destructor of their own TriCollectors). Old text:
struct AnimTraceView {
    BYTE pad0[0x13b8];
    AnimTrace trace;                                    // 0x13b8
};
#endif
struct AnimTraceView {
    BYTE pad0[0x13b8];
    TriCollector trace;                                 // 0x13b8
};
#define SV ((AnimTraceView*)this)
#if 0 // 2026-12-15 (iteration 244): typed index (same bytes). Old line:
#define REC(i) ((float*)((int)SV->recs.first + (i) * 0x24))
#endif
// 2026-12-18 (iteration 271): recs is records (previous line `#define REC(i) (SV->recs.first[i].f)`: commit da8e196).
#if 0 // 2026-12-19 (iteration 272): records are read as StageProp (`&recs13a8[i]`). Old line:
#define REC(i) (SV->records.first[i].f)
#endif

// Path strings of PropStage::Load: assign (0x4024f0) and append (0x403ba0) out of line, destructor 0x430720.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members and the destructor's TidyIn are the shared XStringRep
// (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of the real
// destructor called through a cast. Every function of this file identical (Stage::FUN_00417540 1480, raw insdiff unchanged).
struct PropPath : XStringRep {
    // 2026-12-15 (iteration 228): the source is Stage::name (StString, same layout), no longer a std::string view of it; old line:
#if 0
    PropPath(const std::string& x) : alloc(*(const std::allocator<char>*)&x) { Tidy(false); Assign(x, 0, std::string::npos); }
#endif
#if 0 // 2026-12-17 (iteration 261): XStringRep base, xstring's destructor shape. Old lines:
    PropPath(const StString& x) : alloc(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~PropPath() { ((std::string*)this)->~basic_string(); }
#endif
    PropPath(const StString& x) : XStringRep(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~PropPath() { TidyIn(true); }
    void Tidy(bool built);                                               // 0x402700
#if 0
    PropPath& Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
#endif
    PropPath& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    PropPath& Append(const char* s, unsigned int n);                     // 0x403ba0
    PropPath& operator+=(const char* s) { return Append(s, strlen(s)); }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
#if 0 // 2026-12-17 (iteration 261): XStringRep's. Old lines:
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
#endif
};

// Loop locals of PropStage::Load (both have empty destructors: cleanup states 2 and 3).
// 2026-12-06: the LoadProp/LoadVec3 twins (`struct LoadProp { float v[6]; float length; int checkpoint; int flag; ~LoadProp() {} };`,
// `struct LoadVec3 { float x, y, z; ~LoadVec3() {} };`) are now the real StageProp and ScenePoint; Load stays exact.
#if 0 // 2026-12-15 (iteration 228): Checkpoint (include/unk_481390.h)
struct LoadCheckpoint { BYTE pad[0x44]; int index; };
#endif
extern float DAT_004e138c;                                                    // 0.5f

/* FUNCTION: RALLYTROPHY 0x416f30 */
// Matched 2026-11-17. Levers: the 0.5f literal (not DAT_004e138c, which made VC6 fld the constant first) with the x
// sum in a local `sx`; operand order of the x/z midpoint sums; StageNearestCheckpoint (0x414dc0) and MeshAt (0x4a6800)
// are thiscall member calls; Ins through AppendProp (v->last); the sqrt assigned back into dx (`fstp st(2)` tail).
// 2026-12-04 rung 0: fixed 1 relocation target (_itoa buffer DAT_005084f4, not DAT_00508440).
// 2026-12-09: 0x417ee0 exact via PropPoint (forceinline op=) as StageProp::a/b.
// 2026-12-06: real StageProp/ScenePoint locals and props.push_back(prop) (the out-of-line insert 0x417ee0); still exact.
// Loads data/stage<N>.apf props, then models/animal_run.bmf.
void Stage::Load()
{
    owned13a4 = 0;
    if (DAT_00501454 == 0 && DAT_00501458 == 0 && DAT_0050131c != 0) {
        PropPath path(name);
        path += "data/stage";
        path += _itoa(stageCount, DAT_005084f4, 10);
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
                    StageProp prop;                       // two 12-byte reads: segment start and end
                    f.Read(&prop, 0xc);
                    f.Read(&prop.b, 0xc);
                    ScenePoint mid;
                    float sx = prop.b.x + prop.a.x;
                    mid.y = prop.a.y + prop.b.y;
                    mid.z = prop.b.z + prop.a.z;
                    mid.x = sx * 0.5f;
                    mid.y *= 0.5f;
                    mid.z *= 0.5f;
                    Checkpoint* cp = NearestCheckpoint(&mid, 0);
                    if (cp) {
                        float dx = prop.b.x - prop.a.x;
                        float dz = prop.b.z - prop.a.z;
                        prop.checkpoint = cp->index;
                        prop.flag = 1;
                        dx = (float)sqrt(dz * dz + dx * dx);
                        prop.length = dx;
                        recs13a8.push_back(prop);
                    }
                }
            }
            f.Close();
            PropPath model(name);
            model += "models/animal_run.bmf";
            PropPath tex(name);
            tex += "textures/";
            // 2026-12-15 (iteration 228): the model file is ModelFile; list98 is the same 0x14-byte list as List<Sprite*> (the class's own member would be
            // List<Sprite*>, but ~Stage 0x40ebc0 then builds 1974 bytes instead of 1975: the StList stand-in stays until src/unk_40c790.cpp's loop is adapted).
            // fakematch: 2026-12-15 (iteration 228) StList<StNodeD> stand-in cast, see the note above and analysis/NOTES.md iteration 228.
            // 2026-12-16 (iteration 246): ModelFile takes CarList<Sprite*>* (include/car_list.h); the stand-in cast was `(List<Sprite*>*)&list98`.
            ModelFile m(model.c_str(), tex.c_str(), &texCache, (CarList<Sprite*>*)&list98, 0);
            MeshSet* a = new MeshSet;
            owned13a4 = a;
            a->Load(&m);
            for (int k = 0; k < (int)m.objects.size(); k++) {
                SceneNode* o = (SceneNode*)m.objects[k];
                if (o)
                    delete o;
            }
            a->loop = 1;
            a->owner->id = 0x7f;
            MeshNode* mesh = a->owner->meshes.At(0);
            for (unsigned i = 0; i < mesh->chunks.size(); i++)
                mesh->chunks[i]->material->flags98 |= 4;
        }
    }
}


// FUNCTION: RALLYTROPHY 0x417430
// The 0x1378 centre is written through a Vec3 view (cx/cy/cz are adjacent floats) so the cy store schedules before
// the ptrs load.
// History: analysis/history/unk_416f30.md
void Stage::Reset()
{
    // fakematch: cx/cy/cz written through one 3-float view (a float* pair also works) put the cy store ahead of the
    // ptrs._First load as in the original; plain member stores in any order stay 16 bytes off.
    ScenePoint& c = vec1378;
    c.y = 0;
    // 2026-12-18 (iteration 271): Stage's animal members named (previous lines `unk136c = -1;` / `unk1370 = 0;` / `unk1374 = 0;` / `unk139c = 0;`: commit da8e196).
    animalRecord = -1;
    animalTime = 0;
    animalActive = 0;
    c.z = 0;
    c.x = 0;
    animalDistance = 0;
    Reserve(ptrs13b8, 256);
    saveHead2 = 0;
    for (unsigned i = 0; i < recs13a8.size(); i++)
        recs13a8[i].flag = 1;
}

static __forceinline float Length3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return (float)sqrt(a * a + b * b + c * c);
}

static __forceinline void Scale(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = k * v.y;
    v.z = k * v.z;
}

// NONMATCHING: RALLYTROPHY 0x417540
// 2026-12-22 (iteration 312): 496 -> 7 differing (2332 of 2332 bytes), x87check 62/62, 0 differ. Stage::GetReplayMode() at every read
// (the compare then takes a register operand while webs are coloured: weight 0 for the constant 1, immediates as the original);
// obj->local.Row(n) at every row use. Open: two load orders only: local30 against r->a.x, and the zero store of animalDir.y against
// the y subtract (moving `animalDir.y = 0` after the difference stays refused: it reads as another result).
// LEAD, not merged: `animalDir.y = 0.0f` after `animalPhase = 0.0f` leaves only the first pair. It is probably the author's line (flatten the direction), undone by /Oa in the original
// binary, where y ends as r->b.y - r->a.y; to be merged, with that said beside it, only if the function goes exact. Traced (1073af90) for the first pair: both loads have height 203; r->a.x
// has 5 successors, three of them the stores of up[] (a pointer of unknown target against a local whose address is taken), local30's load 3: the original has at least 2 fewer or
// 2 more. up as Vec3 / RawVec3 / AVec / const, at 9 places, and 40 orders of the block: none.
// 2026-12-22 (iteration 311): 629 -> 496 differing (2329 of 2332 bytes), x87check 0 events differ. Open: (a) the constant 1 has two
// references (animalActive = 1, replayMode == 1), weight 1, so it takes edi (`@C` web from v1, allowed 8 only); the original uses the
// immediate at both, i.e. one reference / weight 0 there; (b) local30 and r->a.x load order (scheduler priority: 6 successors against 3);
// (c) the y / z loads of the two animalSide copies and fst against fstp / fld in the ov normalise.
// Tried 2026-10-30 night: int tests for rec[8], <=0 / !(<) guards, d > inner, dz*dz+dx*dx order (423->410), off, int idx, car decl position; original keeps idx in ebx and i in edi with no record-pointer strength reduction, ours spills idx and hoists edi, so the whole register map and frame (0x90 vs 0xa0) differ.
// Tried 2026-11-01 re-pass: spill of r2, int/unsigned i, px/pz load order and int-copy, local decl orders (car/idx/local30), indexed record pointer, Bal(1) sweep 1-10 at start (no effect, nothing inlined differently); all stay 409-413 insns differ (410 base) since the original has no hoisted record pointer and a different lo/hi/trace store order.
// 2026-11-13 pass: record loop via a vector-style V24::size() (first==0?0:last-first) fixes the register map (idx ebx, i edi, no hoisted base); r[2] read via int copy, DIR copied member-wise, local30 declared in the block, r0 pointer for the rec[8] test: 396 -> 369 insns differ, 2267 -> 2292 bytes. Left: floor/ph (original keeps a float ph temp, ours a double temp), dv/POS copies, x87 order in Length.
// 2256 vs 2332 bytes; the nine calls and the cleanup states (0, 3, 5, 8 stored; nine Vec3-like locals in the
// original's order: dv, lo, hi, sphere, a, b, n1, n2, down) match, and the record lerp / box / sample points are
// vector operations as in the original. Left: register allocation (the original keeps the record pointer in edi
// and the trace in edi later) and the frame layout.
// 2026-11-16 pass: POS/DIR/dv/lo/hi/sph copies as int-bit stores, dv -= POS, `a += Scale()`/`b += Scale()` (reads the returned pointer), rand compare flipped: 369 -> 297 insns differ, 2292 -> 2346 bytes (orig 2332).
// 2026-11-17 pass: plain float ph local instead of the dt alias (297 -> 295 insns). No effect: sph/box store order, helper for box updates, trace pointer forms. Original floors the unrounded st0 and keeps ph as a real float slot ([ebp+0x10], fst); ours spills a double temp (frame +8); floor-first (ae) gives 2333 bytes but 314 insns.
// 2026-11-17 pass 2: `int local30;` declared bare, `local30 = 0;` only in the else arm (ref-count slot order): 295 -> 279 insns, 2346 -> 2337 bytes. No effect: ph as inline Frac helper / address-taken / dt alias / `f=ph=expr` forms (all keep the double temp), px/pz/pz2 hoisted, car/local30 decl order, extra car refs.
// 2026-12-06 (vector sweep, not kept): V24 as std::vector<E24> (size() only) is byte-identical (1961); also indexing the records through vec[i] / E24& / vec.first[i] instead of F(0x13ac)+off: 1961 -> 1990, 2337 -> 2342 bytes.
// 2026-12-06 rung 10 (not kept, ~35 compiles): the original (and 1.00) store local30 = 0 right after `xor edi,edi` before the mode test, so `int local30 = 0;` at block top fixes hunk 1 (1961 -> 1901 bytes) but grows to 2346 bytes / 475 insns (base 2337 / 460); `float best = r2; best *= DAT_004e1330;` fixes the fld/fmul order of best (-6 insns); Length() as `(a*a + b*b) + c*c` -2. No effect: REC as typed E24 index, record test via r/r0/inline, px/pz as AVec POD copy (px/pz live in the n2 slots in the original, frame 0x90 vs ours 0x98), decl order of px/pz/r2/best/off, p inside the if, zero-store chain. Moving the 0x139c/0x13a0/0x1394 zero stores after the DIR copy matches the store order (460 -> 454) but would change DIR.y semantics: the original loads y before the zero store.
// 2026-12-08 iteration 92 (struct pass, ~62 compiles, insdiff --norm 462 -> 410, 2337 -> 2342 bytes, orig 2332): `int local30 = 0;` at block top; `F(0x13a0) = F(0x13a0) - (float)floor(F(0x13a0))` after the phase add (gives the real float ph slot [ebp+0x10] with fst/fst and the unrounded floor argument, -36 insns); `if (r[6] < f5)` without the f4 temp (-14); trace->sphere stored as F(0x13e4); `i++, off += 0x24` in the for header (-4); p declared inside the record test. No effect: moving the 1374/13ec compare (CSE of the constant 1 into edi remains: `!(F(0x13ec)-1)` or a bool store hides it, -12, steering not kept), local30 decl positions, sph store order, car as repeated expression (worse), Length() forms, f4 <= / > rate branch (compiler normalises), r0 index forms. Left: car/local30/px slots (original car lowest at ebp-0x90, ours frame 0x98), DIR copy via eax pointer, tail lo/hi/sphere schedule, POS.z += operand order. (Merge review 2026-12-08: `trace->sphere = &sph` kept typed instead of the raw F(0x13e4) store, and the compare written `r[6] < f5` (the agent's `!(f5 <= r[6])` differs for NaN); both cost nothing: 2339 bytes, insdiff --norm 410.)
// 2026-12-09 iteration 117 rung 2b (~48 compiles, insdiff --norm 380 -> 290, 2339 -> 2345 bytes, orig 2332): kept: obj+0x14..0x1c position copied as int bits (380 -> 360; an AVec copy from POS re-bases the whole function, 2248 bytes/553), ov/o2 pointers declared inside each branch so their lea is just in time (360 -> 306), o2 copied as ints (neutral), zero stores 139c/13a0 moved after the DIR statement (2349 -> 2345), lerp split as `(1-f4)*F238; rate += f4*F234` (-4), rate = F234/F238 as int-bit copies (-12). No effect: DIR via pointer/chained operator=/DirOf() helper (copy gets fused, 2311 bytes, or unchanged), call fence on hi.z / sph.r (float& accessors, At(), AddZ member, hi += AVec: lea edi,[esi+0x13b8] and the Erase argument loads still hoist into the lo/hi x87 chain), sph x/y/z stores after hi, `f4 <= F244` / `F244 >= f4` / `!(f4 > F244)` (VC6 normalises, lerp stays first and compares F244 against f4), off+0x20 / BYTE* record test. Left: lea/Erase hoist (+62/-53 bytes), DIR copy through eax from the first store, loop head registers, volatile members not tried (no member is reloaded where ours caches).
// Merge review 2026-12-09: the int-bit copies of rate and of the obj+0x14..0x1c position (380 -> 290 with them) are type
// puns (steering) and were NOT merged; the natural part (ov/o2 scoped per branch, the 0x139c/0x13a0 zero stores after
// the DIR copy, the split lerp) is merged: 2345 bytes, insdiff --norm 380 -> 320 lines.
// 2026-12-13 (iteration 130, rung 3b, ~52 compiles, insdiff --norm 535 -> 525 lines, 2345 -> 2339 bytes, orig 2332, 55 hunks vs 57): kept (natural): plain float ph local `ph = F13a0 + (...)/F234; F13a0 = ph - floor(ph)` (-6 bytes, +8 lines alone), record pointer r loaded after the time store (-4 lines), `float up[3] = {0,1,0}` declared before the 0x1394 zero store (-14 lines). Steered variant (scratch/steered.cpp, 512 lines, size unchanged): Erase(first, *(void* volatile*)&last) and a volatile store of hi.z keep the lea/arg loads behind the x87 chain and put the sph int stores right before the call, but the EH state store and sph store order still differ. No effect: px/py/pz decl permutations, REC via E24 indexing, lerp reorderings, DIR memberwise (2345) / r3-r0 subtract (2325 bytes, 541 lines, different code), POS += as scalar adds (2333 bytes but 563 lines), up[] positions. Left: Erase lea/arg hoist (+62/-53), AnimCross/DIR copy (+26/-36), POS.z += operand order.
// Merge review 2026-12-13: merged all three (2345 -> 2339 bytes, insdiff --norm 320 -> 307 by the merger's count; 312 without ph).
// ph checked against the original: it also keeps the sum on the FPU, stores it to a float temp and passes the unrounded
// value to floor; it additionally stores the sum to the member before the call (overwritten after it), which ph lacks.
// 2026-12-13 (iteration 137, rung 3b, ~6 compiles): the file-local AnimCross block replaced by the shared X87Cross(o, a, b) (output first) at both call kinds (record cross, obj cross x2): insdiff --norm 525 -> 501 lines, size unchanged (2339, 1862 differing bytes). No effect: o2/ov declaration order swapped (503), o3 local for the output (501). Left: same as it.130 (Erase lea/arg hoist, DIR copy, POS.z += order, obj+0x14 int-bit copy at the tail which is a pun and not kept).
// 2026-12-14 (iteration 149, rung 3b, ~38 compiles, no change kept: 2339 bytes, insdiff --norm 501): no effect (identical 501): r0 index forms (idx*0x24+base, int r0, flag temp), flag-test address spellings in the scan loop, px/pz decl order, extra initialised locals (lever s, 1-3), F244 compare spellings (VC6 normalises), trace pointer after Erase args, trace->mode/sphere store position, rate store after dv.z, dv.z/hi/lo statement order. Worse: r instead of r0 (510), REC(idx)[8] float test (539), `rate`/`f4` as double (523), e244 local/reference (507/515), `trace->lo = lo` struct copies (539), b2 inlined (519), rate as int copy (520), member-first ph forms: `F13a0 = ph = ...` adds the original's pre-floor member store but +12 bytes (2351, 504), `F13a0 += ...` (511). Left unchanged: original keeps rate in an int-copied slot and dv at ebp-0x44 (ours -0x40), compares `fld f4; fcomp F244` (ours reversed), Erase lea/arg hoist, DIR copy via lea eax.
// 2026-12-14 (iteration 161, rung 3b, ~35 compiles, insdiff --norm 501 -> 469 lines, 2339 bytes unchanged, orig 2332, 1862 -> 1861 differing): kept (natural): `AnimSphere sph;` declared at its first use after the lo/hi arithmetic (EH state 3 store now lands right before the Erase call as in the original, 501 -> 481), and `AnimVec down(0, DAT*DAT, 0)` built by a Vec3(x,y,z) constructor so its stores precede the state-8 store (481 -> 469). Steered variant not kept: SetColour(*(float*)&F(0x13a0, int)) gives the original's `mov eax,[mem]; push eax` argument (469 -> 458, 2336 bytes) but mixes int/float spellings of one member. No effect or worse: sph store order r,y,z,x; `AVec* dir` local for the DIR copy (copy fuses, 2316 bytes, 505 lines); a/b both copied before the y adds (524); up declared before `DIR *=` or before the cross (475); AVec up; down.x = down.z = 0; f4 <= F244 branch order (VC6 normalises); px/pz decl swap (px/pz still take a fresh slot: frame 0x9c vs 0x90, the original shares them with n2); float stores for the 0x139c/0x13a0 zeros (495); o2 as three float stores (463 lines but +8 bytes: fld/fstp instead of int copies); obj+0x14 as AVec copy from POS (2245 bytes, re-bases). Left: frame layout (px/pz slots, a/b rank, down vs n1/lo rank), Erase lea/arg hoist, DIR copy through eax, mov edi,1 CSE, SetColour argument load.
// 2026-12-15 (iteration 243, ~60 compiles): 2334 -> 2338 bytes (orig 2332), 1802 -> 1548 differing; frame 0x9c -> 0x90 and EH states 0-3, 8 at the original's slots. Kept (natural): the player position and the record point read as 12-byte AVec copies `pp` / `q` (member-wise, so VC6 drops the dead y / x,y stores; a float local cannot reuse a 12-byte slot, these share n2's and down's slots as in the original: frame 0x9c -> 0x94 -> 0x90); dv built by an AnimVec(const Vec3&) ctor from the car body's position (state 0 store after the copy, x forwarded into the subtract: exact block); lo = POS; hi = POS; then the box arithmetic with `lo.x -= ..` before `rad` (exact block, Erase args as the original); sph from POS members; `SV->trace.sphere` through this (the original stores it via esi); a = POS; b = POS; before both y adds (a/b slots and the forwarded a.y exact); `if (f4 <= fade) rate = speedB; else lerp` (the original's block order); `w13a0 += ..; w13a0 -= floor(w13a0)`; AVec::Length as one expression (fsqrt before the pops); 1023.0f as a literal (fld limScale first; the DAT is a pool constant); dir an AnimVec member; obj typed (ModelObject: boundsA.a.z / b.z, local.m rows, position); ov / o2 as AVec*. No effect / worse: DIR via AnimVec& / AVec& / AVec* / chained / SetUnitDir forceinline helper (copy fuses or re-bases, 1547-2008), dir.y zero after the subtract (same bytes but zeroes y in our build: behaviour change, not kept), Normalize() member (1620), ov Length() (1550, fuses), *(AVec*)obj->position = POS and POS = r3 block copies (re-base, 1587-1607), pos as AnimVec member, ph as `ph = w += ..` (fst member/ph swapped, 1563) or `w = ph = ..` (1531 at the time), hi.y = rad + hi.y / operator+= as v.x + x (VC6 normalises), sph store order, ms += dt, `up` declared before the cross (1550). Names: n1 / n2 / down renamed frontNormal / backNormal / ray (the three 12-byte locals tie in weight and VC6 breaks the tie by name, NOTES iteration 70; na/nb, front/back, hitA/hitB, normalFront/normalBack and down/drop/probe kept a swap): every frame slot now equals the original's (ehcheck --nonmatching: no [frame] hint left). Left: DIR / ov copies store x direct before the lea, ph fst order, POS += r0 operand order, register choices in the scan loop / mode-2 path / ms update. Car is incomplete in this TU (include/unk_45e480.h clashes with unk_4af950.h / unk_4843e0.h here), so `car` stays an int with the +0x24 body offset.
// 2026-12-15 (iteration 244, ~25 compiles): 2338 bytes (orig 2332), 1548 -> 1547 differing, insdiff --norm 431 -> 426. Kept: `car` is the real Car
// (include/unk_45e480.h now includes here; the body is Car::body: byte-identical, the +0x24 offset is gone); w139c / w13a0 plain floats instead of the
// AnimWord int/float union (the POS += y operand order became the original's); dir.y zeroed as 0.0f, cur assigned without the pun, REC(i) as a typed
// index (all three byte-identical). No effect: vec1384 as AnimVec; AVec operator+= as `x = x + v.x` or declared before -=; ph as `float ph = ..;
// w = ph; w = ph - floor(ph)` or `w = ph = ..` (all three spellings give the same fstp / int copy / fld instead of fst ph; fst w); 1, 2, 3, 5 block-scope
// typedefs at the top (no tie); `mode == 1u` (edi = 1 CSE stays). Worse: `up` declared after `active = 1` (1550 / 437); DIR copy through an AnimVec*
// (the copy fuses into the subtract: 2318 B / 1528 / 420, the original stores and reloads) or AVec* / `(AVec&)DIR =` (2350 B / 1966); pos copied from
// r[3..5] as floats (flips the y += order back: 1548 / 431). Left: DIR / ov copies store x before the lea, ph int copy (the +6 bytes), POS += x order,
// edi = 1 CSE, scan-loop base+off CSE, register choices in the mode-2 path.
// 2026-12-16 (iteration 248, ph block, ~25 compiles): 2338 -> 2332 bytes (= original), 1547 -> 1478 differing, insdiff --norm 241 -> 227. Kept (tagged fakematch at the site): `float step = ..; float ph = w + step; w += step; w = ph - floor(w);` gives the original's `fst ph; fst member; fstp qword; call floor; fsubr ph` (the second sum CSEs to the first, so the value stays on the x87 stack for the floor argument and the member store is `fst`). Same code with the sum written out twice instead of `step` (227). No effect (241, `fstp ph; int copy; fld ph`): `*pw` through a `float*` (245), `*(float*)&w` forms, `w -= floor(w)` after `ph = w + step` alone, `w = ph; w = ph - floor(ph)`, `w = ph; w = ph - floor(w)`, `double fl = floor(w = ph)`. Worse/other: `ph = w + e; w = ph - floor(ph)` with no member pre-store (228: fst ph; fstp w; fld ph), `w += e; float ph = w; w = ph - floor(ph)` (229: fst member before fst ph, order swapped), `w = (ph = ..) - floor(ph)` (235: fld st(0); fstp ph).
// 2026-12-16 (iteration 248): POS += r0 operand order, 3 more spellings (all 233, worse than 227): `POS.x = r[0] + POS.x; POS.y += ..`, `POS.k = POS.k + r[k]` x3, `POS.k += r[k]` x3 (scalar statements instead of AVec::operator+=). Left: DIR / ov copies store x before the lea, edi = 1 CSE, scan-loop base+off CSE, register choices.
// 2026-12-16 (iteration 248 merge): the redundant-second-sum form above was NOT merged — steering is allowed only in exact functions; it is recorded as the lead that reaches the original size (keep it in mind if the rest of the function goes exact).
// 2026-12-17 (iteration 255, ~90 compiles): 2338 -> 2332 bytes (= original), 1547 -> 1480 differing, raw insdiff 307 -> 293 lines, 156 -> 148 insns. Kept (natural): `w13a0 -= floorf(w13a0)` (math.h's float floor, one inline level: VC6 keeps the sum on the x87 stack, `fst ph; fst w13a0; fstp qword; call floor; fsubr ph` exactly as the original; `floor(float)` is the C++ overload that calls floorf, a second inline level that spills and int-copies the sum; this replaces iteration 248's redundant-second-sum fakematch); `(frontNormal.y + backNormal.y)` (fld backNormal.y; fadd frontNormal.y as the original); the ov normalise as `*ov *= 1 / ov->Length()` (identical bytes, the original's fld z/y/x reloads are AVec::Length). No effect / worse: `floor((double)w)` and `(float)(w - floor((double)w))` (1547 / 1996), `w = w - floor(w)` (2328 B, 1997), `ph = w + e; w = ph; w = ph - floor((double)ph)` (1547); POS += as scalar statements in four spellings (2344 B, 159 insns: r reloaded) and AVec::operator+= as `x = v.x + x` (identical: VC6 normalises; after floorf the x and y adds load r first, the original POS first); ov / o2 as AnimVec* (identical or 2340 B); `up` declared after `active = 1` (155 insns), DIR through an `AnimVec& dir` reference with dir.y zeroed through SV or the reference, with and without that `up` move (2303-2312 B: the copy fuses into the subtract); `float len = ov->Length()` (identical); reorder.py over the DIR block (no reorderable change) and the tail (lo.z / hi.y swap: 147 insns but 1583 bytes, not kept). Left: pos / ms / DIR scheduling (the original loads local30 first and stores ms before pos.y, so eax is free for the `lea eax,[esi+0x1390]` before the first dir store; ours stores dir.x through [esi+0x1390]), edi = 1 CSE, register rotation (ms update ebx/edi, lo/hi int copies eax/ecx/edx shifted by one), scan-loop base+off CSE, POS += x / y operand order, ov copy via an extra edx copy and fst z instead of fstp / fld.
// 2026-12-17 (iteration 261): PropPath (Stage::Load's path string, same TU) given <xstring>'s destructor shape through the shared XStringRep: this function unchanged (2332 B, 1480 differing, raw insdiff identical); it has no string, so the iteration-260 append lever has nothing to act on here.
// 2026-12-18 (iteration 271): named UpdateAnimal (previous line `void Stage::FUN_00417540(Player* player, int time, int dt)`: commit da8e196). Evidence:
// Stage::Load 0x416f30 loads models/animal_run.bmf into owned13a4 (the MeshSet this function animates with Interp) and the path
// records of data/stage<N>.apf it walks; the speeds / distances it reads are the stage ini's AnimalSpeed (0x234, two values),
// AnimalAnimationSpeed (0x23c), AnimalActivateDistance (0x240), AnimalScareDistance (0x244) and AnimalPropability (0x248)
// (StageConfigLoader::LoadConfig 0x411600, include/unk_411600.h); the spawn log at 0x13ec.. is the replay data (mode 1 records
// (record, time) pairs, mode 2 plays them back; Stage::SetReplayMode / Save). Called by ReplayRace::Update and GhostRace::Update.
// 2026-12-18 (iteration 271): the AnimStageView members are named after the stage ini keys and the replay log (see the view); every
// `SV->` use below follows (previous names speedA / speedB / phaseScale / radius / fade / limScale / cur / ms / w139c / w13a0 / vec1384 /
// recs / mode / histCount / histCursor / hist: commit da8e196).
// 2026-12-18 (iteration 271): the scalar words are read through the real Stage members (same types, identical bytes): cur / ms / active /
// w139c / w13a0 / animal / mode / histCount / histCursor are animalRecord / animalTime / animalActive / animalDistance / animalPhase /
// owned13a4 / replayMode / saveHead / saveHead2 (include/stage.h). The view stays for the members whose Stage types differ (pos ScenePoint,
// side / dir StVec3, records vector<StageProp>, the trace TriCollector parts, saveBlock int[0x80]) and the ini values inside StageScene.
// 2026-12-18 (iteration 271, ~12 compiles): 2332 / 1480 unchanged (names and real members only). Probe: 1-7 and 9 typedefs before the function
// (symbol count): identical, so the register rotations (ms update, lo/hi copies) are not a symbol-count tie.
// 2026-12-19 (iteration 272): the AnimStageView is retired (only the trace view is left, see AnimTraceView): the ini values are
// scene.animalSpeed .. animalPropability, the position Stage::vec1378 (ScenePoint operators; its `*= f5` written out per component), side /
// dir Stage::animalSide / animalDir (AnimVec), the records StageProp (`&recs13a8[i]`: a / b / length / flag; the scan loop indexes
// recs13a8[i] instead of the hand-made +0x24 byte offset and the raw `first + 0x20 + off` flag read) and the spawn log saveBlock's (record,
// time) word pairs. 2332 B, 1480 -> 1472 differing, raw insdiff 295 -> 223 -/+ lines (the typed scan loop). Every `SV->` / REC / POS / DIR
// line replaced in the body is in the previous text: 3ac94a9.
// 2026-12-19 (iteration 275, ~2 compiles): the hit sphere is the SceneSphere (AnimSphere in #if 0; centre + radius, the centre's ScenePoint
// gives the empty-destructor EH state: ehcheck --nonmatching same structure), the CollectInSphere cast of it is gone. 2332 / 1472 unchanged.
// 2026-12-19 (iteration 277, ~3 compiles): the trace typed TriCollector (AnimTrace / AnimalTrace retired): 2332 / 1472 unchanged, raw insdiff 221 -> 275 (the mn / mx float-array stores schedule the CollectInSphere push and registers differently from the AVec lo / hi). An out-of-line ~TriCollector to type the Stage member breaks Car::~Car / ViewManager::~ViewManager (NOTES iteration 277).
// 2026-12-22 (iteration 293, ~10 compiles): BEHAVIOUR FIX: `animalDir = *(AVec*)&r[3]` read the segment end three StageProp records
// further (+0x6c) since iteration 272 typed r as StageProp* (it was a float index); the original reads r+0xc (`mov edx,[edi+0xc]`):
// now `animalDir = r->b; animalDir -= r->a;` (AnimVec / AVec ScenePoint overloads, no casts): 1472 -> 1473 differing (2332 B), raw
// insdiff 275 -> 277 (kept as a behaviour fix). Checked: the branch sequence (every jcc / call / ret in order, same senses) and the
// EH structure equal the original's; the first hunk (jne target) is the idx block being 8 bytes longer (edi = 1 CSE: `mov edi,1` +
// `mov [active],edi` vs the original's immediate store, and the up[] stores placed early), made up in the tail. No gain now: `up`
// declared after `animalActive = 1` or right before the cross (raw 299), `animalActive = 1` after the cross (2334 B, 1599),
// animalSide copied as three member stores in both branches (2340 B, 1578), `animalDir.y = 0` after the phase zero store (raw 275,
// but VC6 then keeps it after the y subtract: y stays 0, a behaviour change; the original's zero store lands between the y load and
// its store, so its VC6 saw no alias there).
// 2026-12-22 (iteration 310): 1473 -> 629 differing, 2332 -> 2329 bytes (original 2332), masked diff 131 -> 82 lines, same x87 expressions. Whole copies of the record
// points (r->a after animalTime), Vec3 instead of AnimVec (Stage::animalSide / animalDir too, include/stage.h), corners assigned to the query, Scale / Length3 helpers
// (Vec3::Length() is worse), up[] declared before the cross product, half height written out. Open: ours keeps 1 in edi (original immediates), `animalDir.y = 0` lands
// early, the scan loop's flag is read before &p is formed in the original. Previous lines: commit 5acfd786.
void Stage::UpdateAnimal(Player* player, int time, int dt)
{
#if 0 // 2026-12-15 (iteration 244): Car is complete here (include/unk_45e480.h); the body is Car::body. Old line:
    int car = (int)player->car;
#endif
    Car* car = player->car;
    unsigned int idx = 0xffffffff;
    StageProp* r;
    float rate;
    float f4;
    float f5;

    if (animalRecord == -1) {
        unsigned int i = 0;
        int local30 = 0;
        if (GetReplayMode() == 2) {
            if (saveHead <= 0) goto tail;
            if (!(saveHead2 < saveHead)) saveHead2 = 0;
            int k = saveHead2;
            int tk = saveBlock[2 * k + 1];
            if (time + dt <= tk) goto tail;
            idx = saveBlock[2 * k];
            StageProp* r0 = &recs13a8[idx];
            if (r0->flag == 0) goto tail;
            local30 = (time - tk) + dt;
            saveHead2 = k + 1;
        } else {
#if 0 // 2026-12-15 (iteration 244): Car::body
            CarBody* body = *(CarBody**)(car + 0x24);
#endif
            CarBody* body = car->body;
            AVec pp;
            pp.x = body->position.x; pp.y = body->position.y; pp.z = body->position.z;
            float r2 = scene.animalActivateDistance * scene.animalActivateDistance;
            float best = r2; best *= DAT_004e1330;
            float dd = scene.animalActivateDistance - scene.animalScareDistance;
            float inner = dd * dd;
            for (; i < recs13a8.size(); i++) {
                // 2026-12-22 (iteration 311): the record reference is taken before the flag test (the original reads the flag, then forms &p).
                // Previous lines: commit 80d23ce6.
                StageProp& p = recs13a8[i];
                if (p.flag != 0) {
                    AVec q;
                    q.x = p.a.x; q.y = p.a.y; q.z = p.a.z;
                    float dx = q.x - pp.x;
                    float dz = q.z - pp.z;
                    float d = dz * dz + dx * dx;
                    if (d < r2 && d > inner && d < best) {
                        idx = i;
                        best = d;
                    }
                }
            }
        }        if (idx != 0xffffffff) {
            r = &recs13a8[idx];
            r->flag = 0;
            if (GetReplayMode() != 2) {
                int lim = RoundF(scene.animalPropability * 1023.0f);
                if ((rand() & 0x3ff) > lim) goto tail;
            }
            animalTime = local30;
            vec1378 = r->a;
#if 0 // 2026-12-15 (iteration 244): float stores (same bytes; the int puns are gone). Old lines:
            *(int*)&SV->dir.y = 0;
#endif
            // The binary does NOT flatten the direction: y is overwritten by the two lines below and ends as r->b.y - r->a.y. (iteration 311: the same store placed
            // after animalPhase = 0 gives the original's store order, because /Oa lets the `-=` overtake it, but then reads as y = 0: not kept.)
            animalDir.y = 0.0f;
#if 0 // 2026-12-22 (iteration 293): BEHAVIOUR FIX: since iteration 272 typed r as StageProp*, `&r[3]` steps three 0x24-byte records
      // (reads +0x6c); the original reads the segment end at r+0xc (`mov edx,[edi+0xc]`), i.e. r->b. Old lines:
            animalDir = *(AVec*)&r[3];
            animalDir -= *(AVec*)&r[0];
#endif
            animalDir = r->b;
            animalDir -= r->a;
#if 0 // 2026-12-15 (iteration 244): float words, cur assigned (same bytes). Old lines:
            SV->w139c.i = 0;
            SV->w13a0.i = 0;
            *(unsigned int*)&SV->cur = idx;
#endif
            animalDistance = 0.0f;
            animalPhase = 0.0f;
            animalRecord = idx;
            animalActive = 1;
            Scale(animalDir, DAT_004e1348 / Length3(animalDir));
            float up[3] = { 0.0f, 1.0f, 0.0f };
            X87Cross(&animalSide.x, up, &animalDir.x);
            if (GetReplayMode() == 1) {
                int n = saveHead;
                saveBlock[2 * n] = idx;
                saveBlock[2 * n + 1] = time;
                saveHead = n + 1;
            }
        }
    }
tail:
    int cur = animalRecord;
    if (-1 < cur && animalActive != 0) {
#if 0 // 2026-12-15 (iteration 244): Car::body
        CarBody* b2 = *(CarBody**)(car + 0x24);
#endif
        CarBody* b2 = car->body;
        Vec3 dv(b2->position);
        rate = scene.animalSpeed[0];
        dv -= vec1378;
        f4 = dv.x * dv.x;
        f4 = dv.z * dv.z + f4;
        f4 = dv.y * dv.y + f4;
        f4 = (float)sqrt(f4);
        if (f4 < scene.animalScareDistance + scene.animalScareDistance) {
            if (f4 <= scene.animalScareDistance) {
                rate = scene.animalSpeed[1];
            } else {
                f4 = f4 - scene.animalScareDistance;
                f4 = f4 / scene.animalScareDistance;
                rate = (DAT_004e1348 - f4) * scene.animalSpeed[1];
                rate += f4 * scene.animalSpeed[0];
            }
        }
        f5 = (float)dt * DAT_004e1400;
        // 2026-12-22 (iteration 311): the record is taken before the time step (the original's ebx / edi use). Previous lines: commit 80d23ce6.
        r = &recs13a8[cur];
        animalTime = animalTime + dt;
#if 0 // 2026-12-15 (iteration 244): float words (1548 -> 1547 differing: one POS += operand order now the original's). Old lines:
        SV->w13a0.f += (f5 * SV->phaseScale * rate) / SV->speedA;
        SV->w13a0.f -= (float)floor(SV->w13a0.f);
        f5 = f5 * rate + SV->w139c.f;
        SV->w139c.f = f5;
#endif
        animalPhase += (f5 * scene.animalAnimationSpeed * rate) / scene.animalSpeed[0];
#if 0 // 2026-12-17 (iteration 255): <math.h>'s floorf (the float overload floor(float) adds a second inline level: fstp ph / int copy / fld ph, +6 bytes). Old line:
        SV->w13a0 -= (float)floor(SV->w13a0);
#endif
        animalPhase -= floorf(animalPhase);
        f5 = f5 * rate + animalDistance;
        animalDistance = f5;
        if (r->length < f5) {
            animalActive = 0;
            animalRecord = -1;
            return;
        }
        f5 = f5 / r->length;
        vec1378 = r->b;
        vec1378 -= r->a;
        Scale(vec1378, f5);
        vec1378 += r->a;

        Vec3 lo;
        Vec3 hi;
        lo = vec1378;
        hi = vec1378;
        lo.x -= DAT_004e13dc;
        lo.y -= DAT_004e13f4 + DAT_004e13f4;
        lo.z -= DAT_004e13dc;
        hi.x += DAT_004e13dc;
        hi.y += DAT_004e13f4 + DAT_004e13f4;
        hi.z += DAT_004e13dc;
        // 2026-12-19 (iteration 275): the SceneSphere (centre + radius). Old lines:
#if 0
        AnimSphere sph;                // x y z radius
        sph.x = vec1378.x;
        sph.y = vec1378.y;
        sph.z = vec1378.z;
        sph.r = rad;
#endif
        SceneSphere sph;
        sph.center.x = vec1378.x;
        sph.center.y = vec1378.y;
        sph.center.z = vec1378.z;
        sph.radius = DAT_004e13f4 + DAT_004e13f4;
        // 2026-12-19 (iteration 277): the TriCollector (previous line `AnimTrace* trace = &SV->trace;`: commit f85f30c).
        TriCollector* trace = &SV->trace;
        // 2026-12-19 (iteration 277): the TriCollector (previous line `((AnimalTrace*)trace)->Erase(trace->first, trace->last);`: commit f85f30c).
        trace->hits.Erase(trace->hits.begin(), trace->hits.end());
        // 2026-12-19 (iteration 277): the TriCollector (previous line `trace->mode = 0xf;`: commit f85f30c).
        trace->limit = 0xf;
        // 2026-12-22 (iteration 308): TriCollector::SetSphere (same bytes; the box stays, lo / hi are AnimVec). Previous line: commit a913c86d.
        SV->trace.SetSphere(&sph);
        // 2026-12-19 (iteration 277): the TriCollector (previous lines `trace->lo.x = lo.x; trace->lo.y = lo.y; trace->lo.z = lo.z; trace->hi.x = hi.x; trace->hi.y = hi.y; trace->hi.z = hi.z;`: commit f85f30c).
        trace->mn = lo;
        trace->mx = hi;
#if 0 // 2026-12-15 (iteration 234): RaceScene is the Stage, CollectInSphere is a Stage member; old line:
        ((RaceScene*)this)->CollectInSphere((TriCollector*)trace, (S6Sphere*)&sph);
#endif
        // 2026-12-15 (iteration 234): AnimTrace / AnimSphere stay the stand-ins of TriCollector / S414Sphere (the sphere here has an empty dtor: EH state).
#if 0 // 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (include/unk_414330.h). Old line:
        CollectInSphere((TriCollector*)trace, (S414Sphere*)&sph);
#endif
        // 2026-12-19 (iteration 275): the sphere is the SceneSphere (previous line
        // `CollectInSphere((TriCollector*)trace, (SceneSphere*)&sph);`: commit 495f1c4).
        // 2026-12-19 (iteration 277): the TriCollector (previous line `CollectInSphere((TriCollector*)trace, &sph);`: commit f85f30c).
        CollectInSphere(trace, &sph);

        ModelObject* obj = owned13a4->owner;   // the animal's model part
        Vec3 a;
        Vec3 b;
        a = vec1378;
        b = vec1378;
        a.y += DAT_004e13f8;
        b.y += DAT_004e13f8;
        a += animalDir * obj->boundsA.b.z;
        b += animalDir * obj->boundsA.a.z;
        Vec3 frontNormal;
        Vec3 backNormal;
        // 2026-12-14 (iteration 189): -2.0f as the pooled literal (was the static DAT_004e13fc) so DAT_004e13f8 loads first as the original; sizes unchanged.
#if 0 // 2026-12-15 (iteration 243): renamed ray (n1 / n2 are frontNormal / backNormal: the name breaks the slot-order tie). Old line:
        AnimVec down(0.0f, DAT_004e13f8 * -2.0f, 0.0f); // -2.0f is the pooled literal DAT_004e13fc
#endif
        Vec3 ray(0.0f, DAT_004e13f8 * -2.0f, 0.0f); // -2.0f is the pooled literal DAT_004e13fc
        // 2026-12-19 (iteration 277): the TriCollector (previous lines `float h1 = ((AnimalTrace*)trace)->Cast(0.1f, &a.x, &ray.x, &frontNormal.x, 0); float h2 = ((AnimalTrace*)trace)->Cast(0.1f, &b.x, &ray.x, &backNormal.x, 0);`: commit f85f30c).
        float h1 = trace->Cast(0.1f, &a.x, &ray.x, &frontNormal.x, 0);
        float h2 = trace->Cast(0.1f, &b.x, &ray.x, &backNormal.x, 0);
#if 0 // 2026-12-15 (iteration 244): float word. Old line:
        (SV->animal)->Interp(SV->w13a0.f);
#endif
        owned13a4->Interp(animalPhase);

        if (h1 < DAT_004e1348 && h2 < DAT_004e1348) {
            // 2026-12-22 (iteration 312): the matrix rows are SceneTransform::Row(n) at every use (as iteration 311's "rows are read by reference"). Previous lines: commit 8b843699.
            obj->local.Row(2) = frontNormal;
            obj->local.Row(2) -= backNormal;
            // 2026-12-22 (iteration 311): each operand pointer is taken where it is first used, in both branches. Previous lines: commit 80d23ce6.
#if 0 // 2026-12-17 (iteration 255): the same AVec::Length() normalise as DIR's (the original's fld z / y / x reloads); identical bytes. Old lines:
            float q = ov->x * ov->x;
            q = ov->y * ov->y + q;
            q = ov->z * ov->z + q;
            *ov *= DAT_004e1348 / (float)sqrt(q);
#endif
            Scale(obj->local.Row(2), DAT_004e1348 / Length3(obj->local.Row(2)));
            obj->local.Row(0) = animalSide;
            X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
            obj->position = vec1378;
#if 0 // 2026-12-17 (iteration 255): operand order (the original loads backNormal.y first: fld [ebp-0x14]; fadd [ebp-0x74]). Old line:
            obj->position.y = (backNormal.y + frontNormal.y) * DAT_004e138c;
#endif
            obj->position.y = (frontNormal.y + backNormal.y) * DAT_004e138c;
            return;
        }
        obj->local.Row(2) = animalDir;
        obj->local.Row(0) = animalSide;
        X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
        obj->position = vec1378;
    }
}


// PE transcription preserves the original stack-spilled vector components and x87 evaluation order.
// FUNCTION: RALLYTROPHY 0x417e60
// ScenePoint declared then assigned, `d -= centre`; the named `float sq = d.SquaredLength();` keeps the dead dz
// store.
// History: analysis/history/unk_416f30.md
int Stage::NearSphere(const float* p, float r)
{
    int hit = 0;
    // 2026-12-18 (iteration 271): unk136c is animalRecord (previous condition `unk136c != -1`: commit da8e196).
    if (animalRecord != -1) {
        ScenePoint d;
        d = *(const ScenePoint*)p;
        d -= vec1378;
        float sq = d.SquaredLength();
        if (sq <= r * r)
            hit = 1;
    }
    return hit;
}

// FUNCTION: RALLYTROPHY 0x417ee0
// Exact (2026-12-09): StageProp's points are PropPoint (ScenePoint + a __forceinline operator=), so the inlined
// StageProp::operator= copies a/b singly instead of calling ScenePoint::operator= twice per site. The call
// pattern and all 818 bytes then match; the dtor call resolves to the folded empty function 0x402c90.
// fakematch: the __forceinline PropPoint::operator= (plain ScenePoint::operator= is not inlined at that depth).
// SYMBOL: ?insert@?$vector@UStageProp@@V?$allocator@UStageProp@@@std@@@std@@QAEXPAUStageProp@@IABU3@@Z
// History: analysis/history/unk_416f30.md
typedef void (std::vector<StageProp>::*PropInsert)(StageProp*, unsigned int, const StageProp&);



// FUNCTION: RALLYTROPHY 0x418220
// SYMBOL: ?_Construct@std@@YAXPAUStageProp@@ABU2@@Z
// Placement copy through the implicit copy constructor (real template instance, or hand copy under `if (dst)`).
// History: analysis/history/unk_416f30.md
typedef void Generated_418220();

// FUNCTION: RALLYTROPHY 0x418270
// SYMBOL: ??4StageProp@@QAEAAU0@ABU0@@Z
// StageProp's implicit operator= (ScenePoint::operator= inlined, then the length/checkpoint/flag tail).
// History: analysis/history/unk_416f30.md
typedef void Generated_418270();
PropInsert g_propInsert_417ee0 = &std::vector<StageProp>::insert; // the address-of forces the out-of-line instance
