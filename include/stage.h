// Full layout of Stage (0x2534 bytes; ctor 0x40c9b0, dtor 0x40ebc0). The destructible members and their order come
// from the unwind maps of both functions (states 0-41 = members in declaration order); the member types are chosen so
// that VC6 generates the same destruction code as the original: see src/unk_40ebc0.cpp. Include this header first in
// the Stage TUs; it hides the partial declaration in unk_481390.h.
#ifndef STAGE_H
#define STAGE_H
#define STAGE_FULL_LAYOUT
#include "nullstr.h"
#include <memory>
#include <string>
#include <string.h>
#include <stddef.h>
#include <vector>
#include "unk_481390.h"
#include "rallytrophy.h"
#include "unk_40c9b0.h"
#include "unk_40c280.h"
#include "unk_40c830.h"
#include "model_object.h"
#include "unk_416f30.h"
#include "unk_401cf0.h"

// Owned objects (only their destructors matter here).
class SceneNode; class Sky; class WeatherEffect; class AiPath; class StageLoader;   // real classes (2026-12-15, iteration 193)
struct S10Zone; class File;   // 2026-12-15 (iteration 221): Stage::FindZone / Save
#include "unk_418570.h"           // 2026-12-15 (iteration 234): TriCollector (Stage::CollectNearPoint / CollectInSphere)
#include "unk_414330.h"           // 2026-12-15 (iteration 234): S414Sphere (the query sphere: Contains 0x414370)
// 2026-12-15 (iteration 221): StCell and its two pointer-vector helpers moved here from src/unk_40c790.cpp (struct StCell was only forward-declared in this header).
// 2026-12-15 (iteration 229): StPtrVecIns / StEntryVec moved to include/unk_40c280.h (the cell's members); old text:
#if 0
struct StPtrVecIns : std::vector<void*> {
    void Ins(iterator pos, unsigned int n, void* const& x);           // 0x4bc680
    void PushBack(void* const& x) { Ins(end(), 1, x); }
};
struct StEntryVec : std::vector<StGridEntry*> {
    void Ins(iterator pos, unsigned int n, StGridEntry* const& x);    // 0x4bc680
    void PushBack(StGridEntry* const& x) { Ins(end(), 1, x); }
};
#endif
// 2026-12-15 (iteration 229): StCell is StageLoader (include/unk_40c280.h: ctor 0x40c520, dtor 0x40c5e0; origin, TimedLists, entries, colModels); old text:
#if 0
struct StCell {                     // 0xb0 bytes, ctor 0x40c520, dtor 0x40c5e0
    float x, y, z;                  // +0x00 (cell origin; FillCells reads x and z)
    // 2026-12-15 (iteration 220): the cell's timed lists are a real member (Stage::CollectHandles reads them); old line:
#if 0
    BYTE d[0x60 - 12];              // +0x0c lists (TimedLists, five lists at 0x60..0xa0 are CellLists)
#endif
    TimedLists lists;               // +0x0c (0x50 bytes; five lists at 0x60..0xa0 are CellLists)
    BYTE d5c[4];
    StEntryVec entries;             // +0x60: grid entries of the track blocks that touch the cell
    BYTE d70[0x80 - 0x70];
    StPtrVecIns colModels;          // +0x80: collision models of the cell
    BYTE d90[0xb0 - 0x90];
    StCell(); ~StCell();
};
typedef char StCellOffsetCheck[(offsetof(StCell, entries) == 0x60 && offsetof(StCell, colModels) == 0x80 && sizeof(StCell) == 0xb0) ? 1 : -1];
#endif
class SVirtual { public: virtual ~SVirtual(); };   // slot 0 = scalar deleting dtor
class SBodyAttach { public: ~SBodyAttach(); };     // 0x41b990
// 2026-12-15 (iteration 220): SOwner40A7B0 gets the handle word at 0x50 (U40A7B0Owner::m_target), read by Stage::CollectHandles; old line:
#if 0
class SOwner40A7B0 { public: ~SOwner40A7B0(); };   // 0x40a7b0
#endif
// 2026-12-15 (iteration 234): SOwner40A7B0 is U40A7B0Owner (include/unk_40a7b0.h: dtor 0x40a7b0, Sync / Set58; the handle is m_target): Stage::signs
// holds U40A7B0Owner* (SyncElements / SetRace / StepElements, src/unk_411170.cpp). Old line:
#if 0
class SOwner40A7B0 { public: ~SOwner40A7B0(); BYTE pad[0x50]; int handle; };   // 0x40a7b0 (U40A7B0Owner: 0x50 is its m_target)
#endif
#include "unk_40a7b0.h"
class SOwnedSet { public: ~SOwnedSet(); };         // 0x401c30
// SSky (dtor 0x475a10) was the stand-in for Sky; Stage::sky is a Sky* since iteration 193.
// SAiPath (dtor 0x49f9e0) was the stand-in for AiPath; Stage::aiPath is an AiPath* since iteration 193.
// 2026-12-15 (iteration 237): StSoundSrc is SoundSource (0x70 bytes, dtor 0x49b6e0; Stage::ambientTrack) and StSound88 is AmbientSound (moved here
// from include/unk_414fe0.h; its word at 0x70 is the event's loaded sample, the one ~Stage releases). Old lines:
#if 0
struct StSoundSrc { Sample* sample; BYTE b[0x6c]; ~StSoundSrc(); };            // 0x70 bytes, dtor 0x49b6e0
struct StSound88 { BYTE b[0x70]; Sample* sample; BYTE c[0x14]; ~StSound88(); }; // 0x88 bytes, dtor 0x40f380
#endif
// One ambient sound event of the stage (0x88 bytes, dtor 0x40f380): a SoundSource plus its sample and random timing.
struct AmbientSound : public SoundSource {
    Sample* eventSample;               // 0x70: loaded by StageSoundLoader::LoadSounds, released by ~Stage
    int timer;                         // 0x74
    float minTime, maxTime;            // 0x78, 0x7c
    float minVol, maxVol;              // 0x80, 0x84
};
struct PlaceObj;
// 2026-12-15 (iteration 234): StSign2c is the .npf speech record NpfRec (moved here from src/unk_416240.cpp; Stage::LoadSoundFiles fills it). Old line:
#if 0
struct StSign2c { BYTE b[0x2c]; ~StSign2c(); };                                 // 0x2c bytes, dtor 0x40b480
#endif
struct NpfRec {            // 0x2c bytes: 4 speech ids, two Vector3 at 0x14 and 0x20 (array through the EH iterators)
    char id[4];
    char pad4[0x10];
    float pointA[3];       // 0x14
    float pointB[3];       // 0x20
    NpfRec() {}
    ~NpfRec();             // 0x40b480
};

// Empty-destructor value members (unwind through 0x402c90; arrays through the EH vector iterators with 0x490ad0).
struct StVec3 { float x, y, z; ~StVec3() {} };
struct StVec2 { StVec2() {} ~StVec2() {} float x, y; };
// 2026-12-19 (iteration 272): the vector class of the roaming animal (Stage::UpdateAnimal 0x417540; was file-local in src/unk_416f30.cpp):
// in-place operators and the length in the original's z / y / x reload order; ScenePoint operands for the animal's centre (vec1378) and
// the path records' points. AnimVec adds the empty destructor (the update's locals: cleanup states; Stage::animalSide / animalDir).
struct AVec {
    float x, y, z;
    void operator-=(const AVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void operator-=(const ScenePoint& v)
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
        return (float)sqrt(a * a + b * b + c * c);
    }
};
struct AnimVec : AVec {
    AnimVec() {}
    AnimVec(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    AnimVec(const Vec3& v) { x = v.x; y = v.y; z = v.z; }
    ~AnimVec() {}
    AnimVec& operator=(const AVec& v) { x = v.x; y = v.y; z = v.z; return *this; }
    AnimVec& operator=(const ScenePoint& v) { x = v.x; y = v.y; z = v.z; return *this; }
};
struct StE10 { StE10() {} ~StE10() {} BYTE b[0x10]; };
// 2026-12-15 (iteration 237): StE48 is the split / checkpoint gate record PlaceRec (moved here from src/unk_414fe0.cpp, where Stage::AddSplit
// 0x4150b0 fills it; Stage::LoadReset 0x414b20 reads the checkpoint array of the same records). Old line:
#if 0
struct StE48 { StE48() {} ~StE48() {} BYTE b[0x48]; };
#endif
struct PlaceVec {
    float x, y, z;
    void operator-=(const PlaceVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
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
        return (float)sqrt(a * a + b * b + c * c);
    }
};

// One 0x48-byte placed record: a segment from start to end, its frame and radius (empty ctor / dtor: the Stage's EH states).
struct PlaceRec {
    PlaceRec() {}
    ~PlaceRec() {}
    PlaceVec start;                    // 0x00
    PlaceVec end;                      // 0x0c
    PlaceVec pos;                      // 0x18
    PlaceVec side;                     // 0x24
    PlaceVec dir;                      // 0x30
    float length;                      // 0x3c
    float radius, radius2;             // 0x40, 0x44
};
struct StStart { StStart() {} ~StStart() {} float position[3]; };
// Records with a virtual destructor: the inlined vector destructor calls their scalar deleting dtor (0x4147a0) directly.
// fakematch: 2026-12-19 (iteration 277): StRecord24 is unused (its only user, recs13a8, is std::vector<StageProp> since iteration 272;
// the 0x4147a0 records are TrackPoint): retired; with StageScene::elasticity and Stage::bodyFriction / roughness / sparks typed it settles
// the LoadConfig 0x411600 symbol-count tie (see NOTES iteration 277). Old line:
#if 0
struct StRecord24 { void Destroy(int flag); BYTE b[0x24]; };
#endif
// 2026-12-15 (iteration 234): StRecord48 is TrackPoint (include/unk_414750.h; Stage::trackPoints at 0x9f0, Stage::AddPoint 0x4149d0); old line:
#if 0
struct StRecord48 { void Destroy(int flag); BYTE b[0x48]; };
#endif
// Sound sample holder (0x2c bytes; ctor 0x40c6f0, dtor 0x40c700 = SampleHolder's).
// 2026-12-15 (iteration 229): StSample is SampleHolder (include/unk_40c280.h: ctor 0x40c6f0, dtor 0x40c700, 0x2c bytes); old line:
#if 0
struct StSample { StSample() : sample(0) {} ~StSample(); void* sample; BYTE pad[0x28]; };
#endif

// Collision query block: only its constructor (mode = 0x11) shows in Stage's constructor.
struct StQuery {
    StQuery() { mode = 0x11; }
#if 0 // 2026-12-19 (iteration 272): TriCollector's fields after its hit vector (the vector is Stage::ptrs13b8 at 0x13b8): Stage::UpdateAnimal writes the
      // box (mn / mx at Stage + 0x13cc / 0x13d8) and the sphere (0x13e4) of its ground trace here. Old line:
    BYTE pad[0x20];
#endif
    // fakematch: 2026-12-19 (iteration 272): the four real fields replace the pad (+3 declarations) for the LoadConfig 0x411600 symbol-count
    // tie (the StageScene animal members and the stage.h AVec / AnimVec moved it; typedef probes in src/unk_411170.cpp: exact at +1, +3).
    Tri* head;                                    // +0x00 (Stage + 0x13c8)
    float mn[3], mx[3];                           // +0x04, +0x10: the query box
    SceneSphere* sphere;                          // +0x1c: the swept sphere
    int mode;                                     // +0x20 (Stage + 0x13e8)
    // 2026-12-15 (iteration 221): unk24 / unk28 (Stage + 0x13ec / 0x13f0) are the Stage's replay mode and save head (Stage::SetReplayMode / Save); old line:
#if 0
    int unk24, unk28;
#endif
};

// 2026-12-15 (iteration 193): obj18 SceneNode*, cells19c StCell*, sky Sky*, obj6b0 WeatherEffect* (Rain/Snow), aiPath AiPath* now use the real classes (forward-declared above; the stand-ins SVirtual/SSky/SAiPath stay for the other members). StString stays: a `struct StString : TmpString` (base dtor does the Tidy) raised Stage::Stage 4909 -> 6505 differing bytes.
// std::string layout whose destructor is the out-of-line _Tidy(true) (0x402700).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StString {
    StString(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    StString(const StString& x) : alloc(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }   // npos read at the assign call
    StString(const StString& x, unsigned int pos, unsigned int n) : alloc(x.alloc) { Tidy(false); Assign(x, pos, n); }
    ~StString() { Tidy(true); }
    void Tidy(bool built);                       // 0x402700, out of line in both directions
    StString& Assign(const char* s, unsigned int n);                   // 0x404ba0
    StString& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    StString& Append(const char* s, unsigned int n);                   // 0x403ba0
    StString& operator=(const char* s) { return Assign(s, strlen(s)); }
    StString& operator+=(const char* s) { return Append(s, strlen(s)); }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// std::vector<T> layout with the VC6 constructor (allocator temporary copied by value).
template <class T> struct StVecBase {
    StVecBase(const std::allocator<T>& a = std::allocator<T>()) : alloc(a) { first = 0; last = 0; end = 0; }
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    // 2026-12-23 (iteration 319): the members users call, so that they need no vector view; push_back goes to the real std::vector (its shared insert(end(), 1, x) instance 0x4bc680).
    unsigned int size() const { return ((const std::vector<T>*)this)->size(); }
    T& operator[](unsigned int i) { return (*(std::vector<T>*)this)[i]; }
    void push_back(const T& x) { ((std::vector<T>*)this)->push_back(x); }
    std::allocator<T> alloc;
    T* first;
    T* last;
    T* end;
};
// ~vector stays a call (0x401bb0).
// 2026-12-23 (iteration 319): derives from std::vector (was StVecBase<T*>). Previous line: commit 73a3db46.
template <class T> struct StPtrVecOut : std::vector<T*> { ~StPtrVecOut(); };
// 2026-12-15 (iteration 228): the same out-of-line ~vector (0x401bb0) on a real std::vector, for Stage::Reset (reserve) at 0x13b8.
template <class T> struct StPtrVec : std::vector<T*> { ~StPtrVec(); };
// 2026-12-23 (iteration 319): the collector at Stage + 0x13b8 is one object (was StPtrVec<void> ptrs13b8 + StQuery query13c8): the layout of TriCollector
// (include/unk_40b560.h), whose own type as the member makes ~Stage inexact (74 insdiff lines). fakematch: StHitVec, which keeps ~Stage 0x40ebc0 exact.
// std::vector<Tri*> with its destructor as a call (0x401bb0); one constructor level, as the original expands it inside TriCollector's.
struct StHitVec {
    StHitVec(const std::allocator<Tri*>& a = std::allocator<Tri*>()) : alloc(a) { first = 0; last = 0; end = 0; }
    ~StHitVec();                                  // 0x401bb0
    void reserve(unsigned int n) { ((std::vector<Tri*>*)this)->reserve(n); }
    std::allocator<Tri*> alloc;
    Tri** first;
    Tri** last;
    Tri** end;
};
struct StTriCollector {
    StTriCollector() { mode = 0x11; }
    StHitVec hits;                                // +0x00 (Stage + 0x13b8)
    Tri* head;                                    // +0x10
    Vec3 mn, mx;                                  // +0x14, +0x20: the query box
    SceneSphere* sphere;                          // +0x2c: the swept sphere
    int mode;                                     // +0x30 (Stage + 0x13e8)
};
// ~vector inlined with _Destroy as a call (0x403130).
// 2026-12-23 (iteration 319): a std::vector now (was StVecBase with its own deallocate). fakematch: the empty Destroy call only adds an inline site, which
// keeps ~Stage 0x40ebc0 exact (a plain std::vector leaves 81 insdiff lines). Previous lines: commit 73a3db46.
template <class T> struct StVecD : std::vector<T> {
    ~StVecD() { Destroy(begin(), end()); }
    void Destroy(T*, T*) {}
};
// ~vector inlined, elements destroyed through their scalar deleting dtor with flag 0.
template <class T> struct StRecVec : StVecBase<T> {
    static void Destroy(T* f, T* l)
    {
        for (; f != l; ++f)
            f->Destroy(0);
    }
    ~StRecVec() { Destroy(first, last); operator delete(first); first = 0; last = 0; end = 0; }
};

// 2026-12-15 (iteration 234): the track point records (0x48 bytes, TrackPoint of include/unk_414750.h): the vector's destructor destroys them through
// their scalar deleting destructor 0x4147a0 (as StRecord48 did); the insert is the out-of-line 0x416a40 (TrackVec::Insert, retired with TrackOwner).
#include "unk_414750.h"
struct TrackPointVec : StRecVec<TrackPoint> {
    void Insert(TrackPoint* pos, unsigned n, const TrackPoint* val); // 0x416a40
    void push_back(const TrackPoint& x) { Insert(last, 1, &x); }
};

// The game's intrusive list (0x14 bytes). A node with a user destructor is deleted through its scalar deleting
// destructor (0x49ada0, list at 0x98); plain nodes go to operator delete (lists at 0xac, 0xc0).
struct StNode {
    ~StNode() {}
    static void Free(StNode* n) { delete n; }
    StNode* next; StNode* prev; void* data;
};
struct StNodeD {
    void Delete(int flag);                       // the node's scalar deleting destructor (0x49ada0)
    static void Free(StNodeD* n) { if (n) n->Delete(1); }
    StNodeD* next; StNodeD* prev; void* data;
};
template <class N> struct StList {
    StList() { head = tail = freeList = 0; count = 0; freeCount = 0; }
    ~StList()
    {
        while (head)
            RemoveNode(head);
        N* n = freeList;
        while (n) {
            N* next = n->next;
            N::Free(n);
            n = next;
        }
        freeList = 0;
    }
    void RemoveNode(N* n);        // 0x414490: unlinks and recycles the node
    void RemoveNodeDelete(N* n);  // 0x4144e0: deletes the node's data, then unlinks
    N* head;
    N* tail;
    N* freeList;
    int count;
    int freeCount;
};

// 2026-12-15 (iteration 229): StCell is StageLoader and StSample is SampleHolder; the declarations that named them, old lines:
#if 0
class SceneNode; class Sky; class WeatherEffect; class AiPath; struct StCell;   // real classes (2026-12-15, iteration 193)
    void CollectHandles(StCell* cell, GrowArray* out); // 0x410f70: the cell's timed lists, then the handles of the signs
    StCell* Cell(float* pos);              // 0x411080: the grid cell holding pos
    StSample* SoundForRoll(int i);         // 0x416240: surface sound slot i (0..15) or null
    StCell* cells19c;                     // 0x19c: grid cells (0xb0 bytes each)
    StSample samples1608[16];               // 0x1608
    StSample samples18c8[16];               // 0x18c8
    StSample samples1b88[16];               // 0x1b88
    StSample samples1e48[16];               // 0x1e48
    StSample samples2108[16];               // 0x2108
#endif
class Stage {
public:
    Checkpoint* GetCheckpoint(int index);
    Stage(int a, int b, int c, int d);  // 0x40c9b0
    ~Stage();                          // 0x40ebc0
    void ReloadModels(int a);
    void SyncElements();
    void SetRace(class RaceMode* race);
    void LoadSaveBlock(void* data);     // 0x416ec0
    void SetReplayMode(int mode);       // 0x416ef0
    int GetReplayMode() const { return replayMode; }   // 2026-12-22 (iteration 312)
    // 2026-12-18 (iteration 271): FUN_00417540 is UpdateAnimal (previous line `void FUN_00417540(class Player* player, int time, int dt); // 0x417540`: commit da8e196).
    void UpdateAnimal(class Player* player, int time, int dt); // 0x417540: the roaming animal (spawn near the player, walk its path record)
    Checkpoint* NearestCheckpoint(Vec3* position, int flag); // nearest checkpoint
    void StepElements(int dt);
    void UpdateAmbient(int dt);         // 0x4160c0: advance the stage by dt ms
    void PlayAll();               // 0x416010: begin the race loop
    void StopAll();               // 0x416050: end the race loop
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void CollectVisible(class ViewManager* view, class DrawContext* context); // 0x411170
#endif
    void CollectVisible(class Camera* view, class DrawContext* context); // 0x411170
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void RenderSky(class RaceDeviceSlots* device, class ViewManager* view); // 0x411350
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void RenderSky(class RaceDeviceSlots* device, class Camera* view); // 0x411350
#endif
    void RenderSky(class RenderDevice* device, class Camera* view); // 0x411350
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void UpdateWeather(class RaceDeviceSlots* device, class ViewManager* view, class DrawContext* context, float dt); // 0x411460
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void UpdateWeather(class RaceDeviceSlots* device, class Camera* view, class DrawContext* context, float dt); // 0x411460
#endif
    void UpdateWeather(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411460
#if 0 // 2026-12-15 (iteration 236): the view is the Camera
    void UpdateSky(class RaceDeviceSlots* device, class ViewManager* view, class DrawContext* context, float dt); // 0x411490
#endif
#if 0 // 2026-12-19 (iteration 276): the device is the RenderDevice (the RaceDeviceSlots view of include/unk_481390.h). Old line:
    void UpdateSky(class RaceDeviceSlots* device, class Camera* view, class DrawContext* context, float dt); // 0x411490
#endif
    void UpdateSky(class RenderDevice* device, class Camera* view, class DrawContext* context, float dt); // 0x411490
    // 2026-12-15 (iteration 220): these five were StageScene / StageView members; their `this` is the Stage (callers: Stage::Stage 0x40c9b0 calls Scan at 0x40e6a2 and the cell lookup,
    // CollectVisible 0x411170 calls Cell then CollectHandles with the cell).
    void ScanEffects();                    // 0x410380: LoadEffect for every mesh effect of the block and type-1 scene objects
    void LoadEffect(int* p);               // 0x410720: river / waterfall / water effect of one mesh chunk (p = the MeshChunk, read as words)
    void CollectHandles(StageLoader* cell, GrowArray* out); // 0x410f70: the cell's timed lists, then the handles of the signs
    StageLoader* Cell(float* pos);              // 0x411080: the grid cell holding pos
    void CellCoords(float* pos, int* x, int* z); // 0x4110c0: grid column / row of pos, clamped
    SampleHolder* SoundForRoll(int i);         // 0x416240: surface sound slot i (0..15) or null
    S10Zone* FindZone(float* p);           // 0x416980: nearest zone to p in its cell (XZ distance < 1000)
    void Save(File* f);                    // 0x416e70: version, saveHead and saveBlock
    // 2026-12-15 (iteration 228): not declared in the partial Stage of unk_481390.h (no other TU calls them): three more declarations there flip LoadConfig 0x411600 (6 bytes).
    // 2026-12-15 (iteration 228): the PropStage view is retired: these were its methods; `this` is the Stage (Load / Reset / NearSphere, src/unk_416f30.cpp).
    void Load();                           // 0x416f30: stage<N>.apf path records and the roaming animal
    void Reset();                          // 0x417430
    int NearSphere(const float* p, float r); // 0x417e60
    // 2026-12-15 (iteration 234): the RaceScene view (include/unk_411170.h) is retired: these are its methods, `this` is the Stage (src/unk_411170.cpp).
#if 0 // 2026-12-19 (iteration 274): the sphere is the SceneSphere (S414Sphere retired, include/unk_414330.h). Old lines:
    void CollectNearPoint(TriCollector* out, S414Sphere* pos);  // 0x4114c0: collision meshes of pos's cell whose sphere contains pos
    void CollectInSphere(TriCollector* out, S414Sphere* sph);   // 0x411520: collision meshes of the cell whose sphere touches sph (XZ)
#endif
    void CollectNearPoint(TriCollector* out, SceneSphere* pos);  // 0x4114c0: collision meshes of pos's cell whose sphere contains pos
    void CollectInSphere(TriCollector* out, SceneSphere* sph);   // 0x411520: collision meshes of the cell whose sphere touches sph (XZ)
    void AddPoint();                       // 0x4149d0: appends a track point when the recorded body moved > 10 units
#if 0 // 2026-12-15 (iteration 236): ZoneInfo is the Camera
    ZoneInfo* FindCameraZone(const float* p); // 0x414870: the camera zone whose view cone holds p (ZoneStage::FindZone, view retired)
#endif
    Camera* FindCameraZone(const float* p); // 0x414870: the camera zone whose view cone holds p (ZoneStage::FindZone, view retired)
    void LoadReset();                      // 0x414b20: data/reset<N>.bin into the checkpoint records (StageResetLoader view retired)
    void LoadSoundFiles();                 // 0x416260: stage<N>.npf speech records and stage<N>.spf positional sounds (StageSoundLoader view retired)
    void LoadSounds();                     // 0x415370: ambient / event sounds and the surface sound sets (2026-12-15, iteration 240: was StageSoundLoader::LoadSounds)
    // 2026-12-21 (iteration 286): StPath (texDir's type) instead of FlareString -- the cast at Stage::Stage's call is retired; all 42 functions of src/unk_40c790.cpp and the 110 in the other stage.h TUs identical. Old line (commit b870862):
    // void InitEnvironment(const class FlareString& dir);
    void InitEnvironment(const struct StPath& dir); // 0x4137c0: flares / sky, weather effect, skid sprite, car environment map (SceneSetup view retired)
    // 2026-12-15 (iteration 237): the StageSounds view (include/unk_414fe0.h) is retired: these were its methods (src/unk_414fe0.cpp), `this` is the Stage.
    void AddStart(PlaceObj* o);            // 0x414fe0: a "start" object's position into starts[digit]
    void AddSplit(PlaceObj* o);            // 0x4150b0: a "split" object's gate into splits[number]
    SampleHolder* GetRollSound(int i);     // 0x4161c0: samples1608[i] (i in 0..15) or null
    SampleHolder* GetGroundSound(int i);   // 0x4161e0: samples18c8[i]
    SampleHolder* GetSlideSound(int i);    // 0x416200: samples1b88[i]
    SampleHolder* GetBrakeSound(int i);    // 0x416220: samples1e48[i]

    int trackNumber;                               // 0x000: track number
    int stageCount;                         // 0x004: stage number
    StString name;                          // 0x008: track directory (std::string layout)
    SceneNode* obj18;                       // 0x018
    StVec3 vec1c;                           // 0x01c
    StPtrVecOut<SceneNode> sceneObjs;          // 0x028: scene objects (model parts of type 1, lights, ...); ScanEffects reads the type-1 ones as ModelObject
    StPtrVecOut<ModelObject> blockObjs;        // 0x038: the track block models (mf1.v38 parts; placed, SetFlag04(1), triangle cache rebuilt in Stage::Stage)
    // 2026-12-15 (iteration 220): both were StPtrVecOut<SVirtual>; old lines:
#if 0
    StPtrVecOut<SVirtual> sceneObjs;           // 0x028
    StPtrVecOut<SVirtual> blockObjs;           // 0x038
#endif
    // 2026-12-23 (iteration 319): typed elements for 0x048..0x068, 0x134..0x154. Previous lines: commit 73a3db46.
    StPtrVecOut<SceneNode> colObjs48;          // 0x048
    StVecD<ModelObject*> colBlocks;            // 0x058
    StVecD<SceneNode*> preloadObjs;                  // 0x068
#if 0 // 2026-12-15 (iteration 234): the type-3 parts of model 1 are the camera zones (ZoneInfo, include/unk_414750.h; Stage::FindCameraZone 0x414870)
    StVecD<int> partObjs;                     // 0x078
#endif
#if 0 // 2026-12-15 (iteration 236): ZoneInfo is the Camera
    StVecD<ZoneInfo*> cameraZones;            // 0x078: the type-3 (camera) parts of model 1 (Stage::Stage), scanned by FindCameraZone
#endif
    StVecD<Camera*> cameraZones;              // 0x078: the type-3 (camera) parts of model 1 (Stage::Stage), scanned by FindCameraZone
#if 0 // 2026-12-15 (iteration 234): U40A7B0Owner (see SOwner40A7B0 above)
    StVecD<SOwner40A7B0*> signs;         // 0x088
#endif
#if 0 // 2026-12-19 (iteration 273): U40A7B0Owner is StageSign (Set58 = SetRace, m_target = body; Step = the former U40A850Prop::Fn). Old line:
    StVecD<U40A7B0Owner*> signs;         // 0x088: the props / signs (U40A7B0Owner: Sync, Set58, m_target = the handle CollectHandles adds)
#endif
    StVecD<StageSign*> signs;            // 0x088: the signs and checkpoints (StageSign: Sync, SetRace, Step; body = the handle CollectHandles adds)
    StList<StNodeD> list98;                 // 0x098
    StList<StNode> listac;                  // 0x0ac
    StList<StNode> listc0;                  // 0x0c0
    StTexCache texCache;                    // 0x0d4
    StModelCache modelCache;                // 0x0f4
    float unk130;                           // 0x130
    std::vector<StageDerived*> gridEntries;     // 0x134
    std::vector<StageBase*> objs144;        // 0x144
    std::vector<ColHolder*> colModels;    // 0x154
    StVec3 vec164;                          // 0x164
    StVec3 vec170;                          // 0x170
    StVec3 vec17c;                          // 0x17c
    StVec3 vec188;                          // 0x188
    int gridCols;                             // 0x194
    int gridRows;                             // 0x198
    StageLoader* cells19c;                     // 0x19c: grid cells (0xb0 bytes each)
    StageScene scene;                       // 0x1a0 (0x1a0 bytes; its destructor is inlined here)
    BYTE pad340[0x38c - 0x340];
    StVec2 vec2s[20];                       // 0x38c
#if 0 // 2026-12-19 (iteration 277): the stage ini's per-surface BodyFriction / Roughness / Sparks values (StageConfigLoader, include/unk_411600.h;
      // CarBody::Respond 0x41ef60 reads bodyFriction[tri->id] as the contact grip and keeps the strongest friction work where sparks[] is set). Old line:
    BYTE pad42c[0x65c - 0x42c];
#endif
    float bodyFriction[20];                 // 0x42c: BodyFriction per surface (R0-R4, T0-T9, S0-S4)
    float roughness[20];                    // 0x47c: Roughness per surface
    int sparks[20];                         // 0x4cc: Sparks per surface (friction sparks on)
    // fakematch: 2026-12-19 (iteration 277): the rest of the per-surface block typed (Splash / Skidmark / Effect1 / Effect2, StageConfigLoader
    // include/unk_411600.h) for the LoadConfig 0x411600 symbol-count tie (NOTES iteration 277); was `BYTE pad51c[0x65c - 0x51c];`.
    int splash[20];                         // 0x51c: Splash per surface
    int skidmark[20];                       // 0x56c: Skidmark per surface
    int effect1[20];                        // 0x5bc: Effect1 per surface
    int effect2[20];                        // 0x60c: Effect2 per surface
    StE10 e10[4];                           // 0x65c
    int unk69c[4];                          // 0x69c
    Sky* sky;                               // 0x6ac
    WeatherEffect* obj6b0;                       // 0x6b0
    Sprite sprite6b4;                       // 0x6b4
    Sprite sprite788;                       // 0x788
    int waterfallLoaded;                    // 0x85c: waterfall_1/2.tga loaded (StageScene::LoadEffect)
    Texture* waterfallTex[2];               // 0x860
    int river1Loaded;                       // 0x868
    Texture* river1Tex[2];                  // 0x86c
    int river2Loaded;                       // 0x874
    Texture* river2Tex[2];                  // 0x878
    int lakeLoaded;                         // 0x880
    Texture* lakeFrames[0x20];              // 0x884: water_loop frames
    Texture* lakeTex;                       // 0x904: the first frame, the lake material's texture
    Sprite sprites908[1];                   // 0x908
    Sprite* sprite9dc;                      // 0x9dc
    Sprite* sprite9e0;                      // 0x9e0
    Texture* carEnvTex;                     // 0x9e4: CarBodyEnv<stage>.tga (SceneSetup)
    // 2026-12-15 (iteration 234): the track recorder (TrackOwner view retired, include/unk_414750.h): CollectVisible 0x411170 calls AddPoint 0x4149d0 while
    // 0x9e8 is set; AddPoint reads the body of the object at 0x9ec and appends to the TrackPoint vector at 0x9f0. Old lines:
#if 0
    int unk9e8;                             // 0x9e8
    int unk9ec;                             // 0x9ec
    StRecVec<StRecord48> recs9f0;           // 0x9f0
#endif
    int trackRecording;                     // 0x9e8: CollectVisible adds a track point each frame while set
    TrackObj* trackObj;                     // 0x9ec: the recorded object (its body at +0x24)
    TrackPointVec trackPoints;              // 0x9f0
    int unka00;                             // 0xa00
    int checkpointCount;                             // 0xa04
#if 0 // 2026-12-15 (iteration 237): the records are PlaceRec (Stage::AddSplit fills e48, Stage::LoadReset allocates arra08)
    StE48* arra08;                          // 0xa08
    StE48 e48[32];                          // 0xa0c
#endif
    PlaceRec* arra08;                       // 0xa08: checkpoint gates of data/reset<N>.bin
    PlaceRec splits[32];                    // 0xa0c: split gates, indexed by the number in the "splitNN" name
    int sectionCount;                            // 0x130c: splits per section
    StStart starts[7];                      // 0x1310
    int loadingLabel;                            // 0x1364: loading label
    AiPath* aiPath;                           // 0x1368
#if 0 // 2026-12-18 (iteration 271): the roaming animal's state (Stage::UpdateAnimal 0x417540, Load, Reset, NearSphere, CollectVisible). Old lines:
    int unk136c;                            // 0x136c
    int unk1370;                            // 0x1370
    int unk1374;                            // 0x1374
#endif
    int animalRecord;                       // 0x136c: index of the path record (recs13a8) the animal walks, -1 = none
    int animalTime;                         // 0x1370: ms since the walk started
    int animalActive;                       // 0x1374: drawn (CollectVisible) and walking
#if 0
    StVec3 vec1378;                         // 0x1378
#endif
    ScenePoint vec1378;                     // 0x1378: the roaming animal's centre (Stage::Load / Reset / NearSphere)
#if 0 // 2026-12-18 (iteration 271): the roaming animal's state (Stage::UpdateAnimal 0x417540). Old lines:
    StVec3 vec1384;                         // 0x1384
    StVec3 vec1390;                         // 0x1390
    int unk139c;                            // 0x139c
    int unk13a0;                            // 0x13a0
#endif
#if 0 // 2026-12-19 (iteration 272): AnimVec (UpdateAnimal's operators; empty destructor as StVec3's). Old lines:
    StVec3 animalSide;                      // 0x1384: up x animalDir (the model's first row)
    StVec3 animalDir;                       // 0x1390: unit direction of the walked record
#endif
    // 2026-12-22 (iteration 310): Vec3 (AnimVec was a leftover; previous lines: commit 5acfd786)
    Vec3    animalSide;                     // 0x1384: up x animalDir (the model's first row)
    Vec3    animalDir;                      // 0x1390: unit direction of the walked record
    float animalDistance;                   // 0x139c: distance walked along the record
    float animalPhase;                      // 0x13a0: animation phase (0..1, MeshSet::Interp)
#if 0
    SOwnedSet* owned13a4;                   // 0x13a4
#endif
    MeshSet* owned13a4;                     // 0x13a4: the roaming animal (PropStage::Load); was an SOwnedSet, whose destructor 0x401c30 is MeshSet's
#if 0
    StRecVec<StRecord24> recs13a8;          // 0x13a8
#endif
    std::vector<StageProp> recs13a8;          // 0x13a8
#if 0
    StPtrVecOut<void> ptrs13b8;             // 0x13b8
#endif
    StTriCollector groundTrace;              // 0x13b8: 2026-12-23 (iteration 319): was `StPtrVec<void> ptrs13b8;` (0x13b8) and the next line
    // StQuery query13c8;                      // 0x13c8: its constructor stores mode 0x11 at 0x13e8
    // 2026-12-15 (iteration 221): the save block of Stage::Save / LoadSaveBlock (S10Stage view retired); old line:
#if 0
    BYTE pad13f4[0x15f8 - 0x13f4];
#endif
    int replayMode;                         // 0x13ec: Stage::SetReplayMode (was query13c8.unk24)
    int saveHead;                           // 0x13f0: saved first (4 bytes) (was query13c8.unk28)
    int saveHead2;                          // 0x13f4
    int saveBlock[0x80];                    // 0x13f8: saved second (0x200 bytes)
#if 0 // 2026-12-15 (iteration 237): the stage's looping background sound and its ambient events (StageSounds view retired)
    StSoundSrc* sound15f8;                  // 0x15f8
    StSound88* sounds15fc;                  // 0x15fc
    int soundCount1600;                     // 0x1600
#endif
    SoundSource* ambientTrack;              // 0x15f8: the stage's looping background sound
    AmbientSound* ambient;                  // 0x15fc: array of ambientCount events
    int ambientCount;                       // 0x1600
    int unk1604;                            // 0x1604
    SampleHolder samples1608[16];               // 0x1608
    SampleHolder samples18c8[16];               // 0x18c8
    SampleHolder samples1b88[16];               // 0x1b88
    SampleHolder samples1e48[16];               // 0x1e48
    SampleHolder samples2108[16];               // 0x2108
    std::string names23c8[16];              // 0x23c8
#if 0 // 2026-12-15 (iteration 234): the .npf speech records (Stage::LoadSoundFiles 0x416260; StageSoundLoader view retired)
    StSign2c* signs24c8;                    // 0x24c8
    int signCount;                            // 0x24cc
#endif
    NpfRec* npfRecs;                        // 0x24c8: speech records of stage<N>.npf
    int npfCount;                           // 0x24cc
    int pointCount;                            // 0x24d0
#if 0 // 2026-12-15 (iteration 234): the positional sounds of stage<N>.spf are SoundSource (Stage::LoadSoundFiles)
    StSoundSrc* sounds24d4;                 // 0x24d4
#endif
    SoundSource* sounds24d4;                // 0x24d4: pointCount positional sounds (stage<N>.spf)
    StVec3 vec24d8;                         // 0x24d8: speech thresholds
    int aiBaseTimes[10];                        // 0x24e4
    int aiTimeSpread[10];                        // 0x250c
};
// 2026-12-14 (iteration 191): the named blob at 0x85c..0x908 keeps every offset (compile-time check).
#include <stddef.h>
typedef char StageOffsetCheck[(offsetof(Stage, waterfallLoaded) == 0x85c && offsetof(Stage, lakeFrames) == 0x884
                               && offsetof(Stage, lakeTex) == 0x904 && offsetof(Stage, sprites908) == 0x908
                               && offsetof(Stage, carEnvTex) == 0x9e4) ? 1 : -1];
#endif
