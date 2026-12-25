// Stage save block / mode setters (0x416e70..0x416ef0), split off unk_416240.cpp.
// Formerly src/unk_416f30.cpp.
// 2026-12-14 (iteration 173): segment 0x416e61..0x4182d0 (same TU as unk_416f30.cpp, pair 0x4182d0 area); kept apart.
#include "stage.h"
#include <vector>
#include "rallytrophy.h"
#include "stage_base.h"
#include "stage_zone_lookup.h"
#include "nullstr.h"
#include "debug_log.h"
#include "animal_path.h"
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): PropPath's shared std::string part
#include <stdlib.h>
#include <math.h>
#include "race.h"
#include "tri_collector.h"
#include "scene_object.h"
#include "animal_trace.h"
#include "x87_cross.h"
#include "model_file.h"             // ModelFile (Stage::Load)
#include "model_triangle_cache.h"    // MeshNode (the animal's mesh)
#include "car.h"              // Car (2026-12-15, iteration 244: the player's car; its body is CarBody)

// FUNCTION: RALLYTROPHY 0x416e70
// Writes the save block: version 0x204, the word at +0x13f0 and the 0x200 bytes at +0x13f8.
// 2026-12-15 (iteration 221): was S10Stage::Save; the object is the Stage (saveHead / saveBlock are Stage members now).
void Stage::Save(File* f)
{
    // 2026-12-24 (iteration 342): was version; the size of the block that follows. ReplayRace::Load 0x48f600 reads it as such.
    int size = 0x204;
    f->Write(&size, 4);
    f->Write(&animalLogCount, 4);
    f->Write(animalLog, 0x200);
}

// FUNCTION: RALLYTROPHY 0x416ec0
// Loads the save block (word + 0x80 words) written by S10Stage::Save.
void Stage::LoadSaveBlock(void* data)
{
    // 2026-12-15 (iteration 221): typed members (saveHead / saveBlock); old lines:
    //     int* s = (int*)data;
    //     int* b = (int*)this;
    //     b[0x13f0 / 4] = s[0];
    //     for (int i = 0; i < 0x80; i++) b[0x13f8 / 4 + i] = s[1 + i];
    int* s = (int*)data;
    animalLogCount = s[0];
    for (int i = 0; i < 0x80; i++) animalLog[i] = s[1 + i];
}

// FUNCTION: RALLYTROPHY 0x416ef0
// Sets the stage mode (+0x13ec); mode 1 also clears +0x13f0, modes 1 and 2 clear +0x13f4.
void Stage::SetReplayMode(int mode)
{
    // 2026-12-15 (iteration 221): typed members (replayMode / saveHead / saveHead2); old lines:
    //     int* b = (int*)this;
    //     b[0x13f4 / 4] = 0; b[0x13f0 / 4] = 0; (mode 1) / b[0x13f4 / 4] = 0; (mode 2) / b[0x13ec / 4] = mode;
    switch (mode) {
    case 1:
        animalLogCursor = 0;
        animalLogCount = 0;
        break;
    case 2:
        animalLogCursor = 0;
        break;
    }
    replayMode = mode;
}


// 2026-12-24 (units): from here on the former src/unk_416f30.cpp, the same object of the original (no ctype guard between them).
// 2026-12-14 (iteration 168): one TU with the former unk_417540.cpp (Stage::FUN_00417540 sits between PropStage::Reset
// 2026-12-14 (iteration 173): segment 0x416e61..0x4182d0 only; BoundsNode 0x4182e0.. moved to unk_4182e0.cpp.
// 0x417430 and NearSphere 0x417e60 in the original). Bytes identical (FUN_00417540 stays 2339 vs 2332, 1861 differing).
// Stage animals/props (0x416f30 group).
// 2026-12-15 (iteration 228): the full Stage; Load / Reset / NearSphere are its members (the PropStage view is gone)
// 0x417540: per-player update of the roaming animal (picks a path record near the player, walks it, drops a hit sphere).

char g_propStageNumberText[12];  // 0x5084f4: _itoa scratch buffer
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
extern int g_minSplitTriangles;  // 0x4f6048

// 2026-12-23 (iteration 319): Reserve(vector<void*>&, n) retired (its one use is groundTrace.hits.reserve). Previous line: commit 73a3db46.

static const float kBoundsHeight = 25.0f;   // 0x004e13f4
static const float kGroundProbe = 10.0f;   // 0x004e13f8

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

// Typed view of the Stage words the animal update touches (Stage itself is the partial class of race.h here).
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
// fakematch: 2026-12-24 (iteration 341): view of one Stage member; why it is not declared in Stage is told above.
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
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members and the destructor's TidyIn are the shared XStringRep
// (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of the real
// destructor called through a cast. Every function of this file identical (Stage::FUN_00417540 1480, raw insdiff unchanged).
// 2026-12-23 (iteration 323): PropPath retired: Stage::Load's paths are std::strings. Previous lines: commit 1a3dffb7.

// Loop locals of PropStage::Load (both have empty destructors: cleanup states 2 and 3).
// 2026-12-06: the LoadProp/LoadVec3 twins (`struct LoadProp { float v[6]; float length; int checkpoint; int flag; ~LoadProp() {} };`,
// `struct LoadVec3 { float x, y, z; ~LoadVec3() {} };`) are now the real StageProp and ScenePoint; Load stays exact.
#if 0 // 2026-12-15 (iteration 228): Checkpoint (include/unk_481390.h)
struct LoadCheckpoint { BYTE pad[0x44]; int index; };
#endif

// 2026-12-24 (iteration 337): the free helper Scale is gone: its four uses are Vec3::operator*=. Previous lines: commit f36ec135.

// fakematch: 2026-12-23 (iteration 323): one use. The two appends behind the file block stay calls only with one more inline site behind them (inlsim.py: 834 nodes
// without it, 889 with it; the function has 879).
static inline void SetLoop(MeshSet* set, int loop) { set->loop = loop; }

/* FUNCTION: RALLYTROPHY 0x416f30 */
// Matched 2026-11-17. Levers: the 0.5f literal (not DAT_004e138c, which made VC6 fld the constant first) with the x
// sum in a local `sx`; operand order of the x/z midpoint sums; StageNearestCheckpoint (0x414dc0) and MeshAt (0x4a6800)
// are thiscall member calls; Ins through AppendProp (v->last); the sqrt assigned back into dx (`fstp st(2)` tail).
// 2026-12-04 rung 0: fixed 1 relocation target (_itoa buffer DAT_005084f4, not DAT_00508440).
// 2026-12-09: 0x417ee0 exact via PropPoint (forceinline op=) as StageProp::a/b.
// 2026-12-06: real StageProp/ScenePoint locals and props.push_back(prop) (the out-of-line insert 0x417ee0); still exact.
// 2026-12-23 (iteration 323): exact on real std::strings, with the log call of the 1.00 build; the middle point in Vec3 operators (was component by component, with the
// lever `sx` above). Previous lines: commit 1a3dffb7.
// Loads data/stage<N>.apf props, then models/animal_run.bmf.
void Stage::Load()
{
    animalMesh = 0;
    if (!g_race.networkGame && !g_race.arcadeMode && g_options.wildlifeEnabled) {
        std::string path = name;
        path += "data/stage";
        path += _itoa(stageNumber, g_propStageNumberText, 10);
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
                    AnimalPath prop;                       // two 12-byte reads: segment start and end
                    f.Read(&prop, 0xc);
                    f.Read(&prop.b, 0xc);
                    Vec3 mid = prop.a;
                    mid += prop.b;
                    mid *= 0.5f;
                    Checkpoint* cp = NearestCheckpoint(&mid, 0);
                    if (cp) {
                        float dx = prop.b.x - prop.a.x;
                        float dz = prop.b.z - prop.a.z;
                        prop.checkpoint = cp->index;
                        prop.available = 1;
                        dx = (float)sqrt(dz * dz + dx * dx);
                        prop.length = dx;
                        animalPaths.push_back(prop);
                    } else {
                        DEBUG_LOG("cannot find nearest resetpoint for animal path %i", i);
                    }
                }
            }
            f.Close();
            std::string model = name;
            model += "models/animal_run.bmf";
            std::string tex = name;
            tex += "textures/";
            // 2026-12-15 (iteration 228): the model file is ModelFile; list98 is the same 0x14-byte list as List<Sprite*> (the class's own member would be
            // List<Sprite*>, but ~Stage 0x40ebc0 then builds 1974 bytes instead of 1975: the StList stand-in stays until src/unk_40c790.cpp's loop is adapted).
            // (tag removed 2026-12-24, iteration 344: the cast went in iteration 246, see the next line) 2026-12-15 (iteration 228) StList<StNodeD> stand-in cast, see the note above and analysis/NOTES.md iteration 228.
            // 2026-12-16 (iteration 246): ModelFile takes CarList<Sprite*>* (include/car_list.h); the stand-in cast was `(List<Sprite*>*)&list98`.
            ModelFile m(model.c_str(), tex.c_str(), &texCache, &stageMaterials, 0);
            MeshSet* a = new MeshSet;
            animalMesh = a;
            a->Load(&m);
            for (int k = 0; k < (int)m.objects.size(); k++) {
                delete m.objects[k];
            }
            SetLoop(a, 1);
            a->owner->id = 0x7f;
            MeshNode* mesh = a->owner->meshes.At(0);
            for (unsigned i = 0; i < mesh->chunks.size(); i++)
                mesh->chunks[i]->material->materialSources |= 4;
        }
    }
}


// Zeroes a vector.
static inline void Clear(Vec3& v)
{
    v.x = v.y = v.z = 0.0f;
}

// FUNCTION: RALLYTROPHY 0x417430
// The 0x1378 centre is written through a Vec3 view (cx/cy/cz are adjacent floats) so the cy store schedules before
// the ptrs load.
// History: analysis/history/stage_animals.md
void Stage::Reset()
{
    // 2026-12-24 (iteration 338): the centre cleared as a whole vector at its place; the 3-float view (fakematch) is resolved. Previous lines: commit 4b5812f9.
    // 2026-12-18 (iteration 271): Stage's animal members named (previous lines `unk136c = -1;` / `unk1370 = 0;` / `unk1374 = 0;` / `unk139c = 0;`: commit da8e196).
    animalRecord = -1;
    animalTime = 0;
    animalActive = 0;
    Clear(animalPosition);
    animalDistance = 0;
    // 2026-12-23 (iteration 319): the collector's hit list (Stage::groundTrace). Previous line: `Reserve(ptrs13b8, 256);` (commit 73a3db46).
    // 2026-12-23 (iteration 323): through the collector's Reserve: reserve() one inline level down leaves its size() a call, as in the original. Previous line: commit 1a3dffb7.
    groundTrace.Reserve(256);
    animalLogCursor = 0;
    for (unsigned i = 0; i < animalPaths.size(); i++)
        animalPaths[i].available = 1;
}

static __forceinline float Length3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return (float)sqrt(a * a + b * b + c * c);
}


// FUNCTION: RALLYTROPHY 0x417540
// 2026-12-23 (iteration 315): EXACT (7 -> 0 of 2332). The up axis is a Vec3 temporary: the scheduler gave the load of r->a.x two more out-edges than the load of local30 (three
// possible-alias edges to the stores of a named up[]); with a temporary there are none, and local30 is loaded first. The zero of animalDir.y stands after animalPhase (see the line).
// Previous lines: commit c9eaac7c.
// The roaming animal: picks the path record nearest to a car that comes close (or the replay's record), walks the animal along it and scares it off.
// History: analysis/history/stage_animals.md
void Stage::UpdateAnimal(Player* player, int time, int dt)
{
#if 0 // 2026-12-15 (iteration 244): Car is complete here (include/unk_45e480.h); the body is Car::body. Old line:
    int car = (int)player->car;
#endif
    Car* car = player->car;
    unsigned int idx = 0xffffffff;
    AnimalPath* r;
    float rate;
    float f4;
    float f5;

    if (animalRecord == -1) {
        unsigned int i = 0;
        int local30 = 0;
        if (GetReplayMode() == 2) {
            if (animalLogCount <= 0) goto tail;
            if (!(animalLogCursor < animalLogCount)) animalLogCursor = 0;
            int k = animalLogCursor;
            int tk = animalLog[2 * k + 1];
            if (time + dt <= tk) goto tail;
            idx = animalLog[2 * k];
            AnimalPath* r0 = &animalPaths[idx];
            if (r0->available == 0) goto tail;
            local30 = (time - tk) + dt;
            animalLogCursor = k + 1;
        } else {
#if 0 // 2026-12-15 (iteration 244): Car::body
            CarBody* body = *(CarBody**)(car + 0x24);
#endif
            CarBody* body = car->body;
            AVec pp;
            pp.x = body->position.x; pp.y = body->position.y; pp.z = body->position.z;
            float r2 = scene.animalActivateDistance * scene.animalActivateDistance;
            float best = r2; best *= 10.0f;
            float dd = scene.animalActivateDistance - scene.animalScareDistance;
            float inner = dd * dd;
            for (; i < animalPaths.size(); i++) {
                // 2026-12-22 (iteration 311): the record reference is taken before the flag test (the original reads the flag, then forms &p).
                // Previous lines: commit 80d23ce6.
                AnimalPath& p = animalPaths[i];
                if (p.available != 0) {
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
            r = &animalPaths[idx];
            r->available = 0;
            if (GetReplayMode() != 2) {
                int lim = RoundF(scene.animalPropability * 1023.0f);
                if ((rand() & 0x3ff) > lim) goto tail;
            }
            animalTime = local30;
            animalPosition = r->a;
#if 0 // 2026-12-15 (iteration 244): float stores (same bytes; the int puns are gone). Old lines:
            *(int*)&SV->dir.y = 0;
#endif
            // The binary does NOT flatten the direction: y is overwritten by the two lines below and ends as r->b.y - r->a.y. (iteration 311: the same store placed
            // after animalPhase = 0 gives the original's store order, because /Oa lets the `-=` overtake it, but then reads as y = 0: not kept.)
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
            // (tag removed 2026-12-24, iteration 344: this is the author's plain line; the note is about what the compiler made of it) 2026-12-23 (iteration 315): reads as "flatten the direction", probably the author's line, but the binary does NOT do it: /Oa lets the y of `animalDir -= r->a`
            // above be stored after this zero (fsub at 0x417775, zero at 0x41777e, fstp at 0x417787), so y ends as r->b.y - r->a.y. A port must keep that y.
            animalDir.y = 0.0f;
            animalRecord = idx;
            animalActive = 1;
            animalDir *= 1.0f / Length3(animalDir);
            // 2026-12-23 (iteration 315): the up axis is a temporary, as the operands of X87Cross in src/unk_419f00.cpp: a named local can be reached through r for VC6, so its
            // three stores held back the load of r->a.x. Previous lines (a float up[3] local): commit c9eaac7c.
            X87Cross(&animalSide.x, &((const Vec3&)Vec3(0.0f, 1.0f, 0.0f)).x, &animalDir.x);
            if (GetReplayMode() == 1) {
                int n = animalLogCount;
                animalLog[2 * n] = idx;
                animalLog[2 * n + 1] = time;
                animalLogCount = n + 1;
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
        dv -= animalPosition;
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
                rate = (1.0f - f4) * scene.animalSpeed[1];
                rate += f4 * scene.animalSpeed[0];
            }
        }
        // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e1400: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
        f5 = (float)dt / 1000.0f;
        // 2026-12-22 (iteration 311): the record is taken before the time step (the original's ebx / edi use). Previous lines: commit 80d23ce6.
        r = &animalPaths[cur];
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
        animalPosition = r->b;
        animalPosition -= r->a;
        animalPosition *= f5;
        animalPosition += r->a;

        Vec3 lo;
        Vec3 hi;
        lo = animalPosition;
        hi = animalPosition;
        lo.x -= 3.0f;
        lo.y -= kBoundsHeight + kBoundsHeight;
        lo.z -= 3.0f;
        hi.x += 3.0f;
        hi.y += kBoundsHeight + kBoundsHeight;
        hi.z += 3.0f;
        // 2026-12-19 (iteration 275): the SceneSphere (centre + radius). Old lines:
#if 0
        AnimSphere sph;                // x y z radius
        sph.x = vec1378.x;
        sph.y = vec1378.y;
        sph.z = vec1378.z;
        sph.r = rad;
#endif
        SceneSphere sph;
        sph.center.x = animalPosition.x;
        sph.center.y = animalPosition.y;
        sph.center.z = animalPosition.z;
        sph.radius = kBoundsHeight + kBoundsHeight;
        // 2026-12-19 (iteration 277): the TriCollector (previous line `AnimTrace* trace = &SV->trace;`: commit f85f30c).
        TriCollector* trace = &SV->trace;
        // 2026-12-19 (iteration 277): the TriCollector (previous line `((AnimalTrace*)trace)->Erase(trace->first, trace->last);`: commit f85f30c).
        trace->hits.clear(); // 2026-12-23 (iteration 323): was TriVector::Erase(begin(), end()), commit 553a0dce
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

        ModelObject* obj = animalMesh->owner;   // the animal's model part
        Vec3 a;
        Vec3 b;
        a = animalPosition;
        b = animalPosition;
        a.y += kGroundProbe;
        b.y += kGroundProbe;
        a += animalDir * obj->boundsA.b.z;
        b += animalDir * obj->boundsA.a.z;
        Vec3 frontNormal;
        Vec3 backNormal;
        // 2026-12-14 (iteration 189): -2.0f as the pooled literal (was the static DAT_004e13fc) so DAT_004e13f8 loads first as the original; sizes unchanged.
#if 0 // 2026-12-15 (iteration 243): renamed ray (n1 / n2 are frontNormal / backNormal: the name breaks the slot-order tie). Old line:
        AnimVec down(0.0f, DAT_004e13f8 * -2.0f, 0.0f); // -2.0f is the pooled literal DAT_004e13fc
#endif
        Vec3 ray(0.0f, kGroundProbe * -2.0f, 0.0f); // -2.0f is the pooled literal DAT_004e13fc
        // 2026-12-19 (iteration 277): the TriCollector (previous lines `float h1 = ((AnimalTrace*)trace)->Cast(0.1f, &a.x, &ray.x, &frontNormal.x, 0); float h2 = ((AnimalTrace*)trace)->Cast(0.1f, &b.x, &ray.x, &backNormal.x, 0);`: commit f85f30c).
        float h1 = trace->Cast(0.1f, &a.x, &ray.x, &frontNormal.x, 0);
        float h2 = trace->Cast(0.1f, &b.x, &ray.x, &backNormal.x, 0);
#if 0 // 2026-12-15 (iteration 244): float word. Old line:
        (SV->animal)->Interp(SV->w13a0.f);
#endif
        animalMesh->Interp(animalPhase);

        if (h1 < 1.0f && h2 < 1.0f) {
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
            obj->local.Row(2) *= 1.0f / Length3(obj->local.Row(2));
            obj->local.Row(0) = animalSide;
            X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
            obj->position = animalPosition;
#if 0 // 2026-12-17 (iteration 255): operand order (the original loads backNormal.y first: fld [ebp-0x14]; fadd [ebp-0x74]). Old line:
            obj->position.y = (backNormal.y + frontNormal.y) * DAT_004e138c;
#endif
            obj->position.y = (frontNormal.y + backNormal.y) * 0.5f;
            return;
        }
        obj->local.Row(2) = animalDir;
        obj->local.Row(0) = animalSide;
        X87Cross(&obj->local.Row(1).x, &obj->local.Row(2).x, &obj->local.Row(0).x);
        obj->position = animalPosition;
    }
}


// PE transcription preserves the original stack-spilled vector components and x87 evaluation order.
// FUNCTION: RALLYTROPHY 0x417e60
// ScenePoint declared then assigned, `d -= centre`; the named `float sq = d.SquaredLength();` keeps the dead dz
// store.
// History: analysis/history/stage_animals.md
int Stage::NearSphere(const float* p, float r)
{
    int hit = 0;
    // 2026-12-18 (iteration 271): unk136c is animalRecord (previous condition `unk136c != -1`: commit da8e196).
    if (animalRecord != -1) {
        Vec3 d;
        d = *(const Vec3*)p;
        d -= animalPosition;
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
// SYMBOL: ?insert@?$vector@UAnimalPath@@V?$allocator@UAnimalPath@@@std@@@std@@QAEXPAUAnimalPath@@IABU3@@Z
// History: analysis/history/stage_animals.md



// FUNCTION: RALLYTROPHY 0x418220
// SYMBOL: ?_Construct@std@@YAXPAUAnimalPath@@ABU2@@Z
// Placement copy through the implicit copy constructor (real template instance, or hand copy under `if (dst)`).
// History: analysis/history/stage_animals.md

// FUNCTION: RALLYTROPHY 0x418270
// SYMBOL: ??4AnimalPath@@QAEAAU0@ABU0@@Z
// StageProp's implicit operator= (ScenePoint::operator= inlined, then the length/checkpoint/flag tail).
// History: analysis/history/stage_animals.md
