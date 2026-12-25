#define STAGE_FULL_LAYOUT   // stage.h defines it too; the TU needs it before race.h
// Formerly src/unk_40c790.cpp.
// 2026-12-14 (iteration 175, type B): one TU with the former unk_4137c0.cpp (SceneSetup::FUN_004137c0 0x4137c0): its only caller in .text is inside this Stage body and FlareKeys 0x4f3000 is referenced only inside it
// (iteration 174). Blocker removed: TextureLoader was defined twice (unk_4758b0.h, unk_474c50.h; the old source renamed one copy), now once in include/texture_loader.h. The raw-offset SceneSetup view of the
// Stage stays a separate class (it does not redefine Stage). Appended at its address position (after StageScene::LoadEffect 0x410720..0x4110c0).
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "stage_cell.h"
#include "load_progress.h"
// Stage scene mesh scans and the object grid (0x40eb80-0x4110c0).
#include <windows.h>
// 2026-12-24 (iteration 345): the classes from here on are outside the precompiled part: StageScene::~StageScene 0x40eb80 stands behind the first
// function that needs it, as in the original, not behind the ctype guard.
#pragma hdrstop
#include "stage_scene.h"
#include "scene_object.h"
// Stage::Stage (0x40c9b0): loads a stage - track/stage config, the stage model (objects, lights,
// splits, checkpoints, signs), sky/sun, collision model, grid, AI path.
#include <new>
#include <vector>
#include <stdexcept>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "stage.h"
#include "col_model.h"                 // 2026-12-15 (iteration 239): ColHolder / ColModel (the collision blocks)
#include "model_triangle_cache.h"
#include "sprite_list.h"
#include "x87_cross.h"
// Stage::~Stage (0x40ebc0): releases all owned sub-objects. Layout: include/stage.h.
// Stage grid cell population (0x40f390).
#include "trail_queue.h"
#include "stage_grid.h"
#include "x87_xform.h"
// StageScene::LoadEffect (0x410720): picks the river/waterfall/water material effect for a mesh by name.
#include "car_particles.h"
#include "tex_scroller.h"
#include "water_animator.h"
#include "snow_fall.h"
#include "stage_water.h"
// Race scene setup (0x4137c0). Map: analysis/range-409690.md.
#include "sky.h"
#include "car_sounds.h"
#include <memory>
#include "rain_effect.h"
// 2026-12-24 (iteration 341): include/unk_4137c0.h (the FlareString stand-ins, no user left) is gone. Previous lines: commit 14e29c31.
#include "car.h"
#include "menu_screen.h"
#include "slot_menu.h"
#include "save_game.h"
#include "replay_files.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"
#include "city_light.h"
#include "model_file.h"
#include "light.h"
#include "fpu_control.h"
#include "race_scene.h"
#include "game_options.h"
#include "stage_base.h"
// 2026-12-23 (iteration 319): stage_record.h, unk_46eec0.h, unk_4af950.h and unk_4ba440.h: the constructor's real types.
// 2026-12-14 (TU audit part 2): merged translation unit (0x40c280..0x411110): the Stage module, formerly unk_40c280.cpp +
// unk_40c830.cpp + unk_40c9b0.cpp + unk_40ebc0.cpp + unk_40f390.cpp + unk_410720.cpp. Evidence: unk_40c830's pieces
// (0x40c830.., 0x40eb80, 0x410380..0x4110c0) surround Stage::Stage, Stage::~Stage, StageGrid and StageScene::LoadEffect in
// address order, and the loading-bar LoadSpan globals 0x508460..0x508494 (dynamically initialised by the _$E stubs
// 0x40c790..0x40c990, 7 objects) are read only from Stage::Stage and StageGrid::FillCells inside the range; they are
// file-statics now (include/load_progress.h lost its extern). Merge notes: stage.h's full layout applies to the whole TU
// (STAGE_FULL_LAYOUT is defined first), RoundF is one forceinline helper (three copies before), `#pragma optimize("a", off)`
// is restored after StageGrid::Build (it was the last item of unk_40f390.cpp), the _$E<n> SYMBOL numbers were renumbered
// to the merged compile's counter (same bytes). Measured: 50/50 as before; Stage::Stage 8647/4909, FillCells 2349/1694,
// Build 1716/12, LoadEffect 2107/1245 (before and after); reloccheck 0 definite.
// 2026-12-14 (TU split, iteration 172): the ctype<wchar_t>::id initialiser pairs inside the former merged unk_40c280.cpp (0x40c4c0, 0x40c4f0, 0x40c6c0, 0x40c750) show its head held
// 2026-12-14 (TU split, iteration 172): four small TUs (unk_40b8d0.cpp, unk_40c520.cpp, unk_40c6f0.cpp); the Stage body 0x40c790..0x4110c0 is pair-free and stays one file.



// 2026-12-15 (iteration 241): was `extern class GameView* DAT_0056b0c8;` (GameView is Game).
extern class Game* g_game;  // 0x56b0c8
// 2026-12-24 (iteration 344): GetText is declared by rallytrophy.h. Previous line: commit dcdc8784.
// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.
// 2026-12-24 (iteration 344): DebugLogStub (no use in this file) removed. Previous line: commit dcdc8784.
// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.

// Pointer vectors whose push_back stays the shared out-of-line insert(end(), 1, x) instance (0x4bc680).
// 2026-12-15 (iteration 221): StPtrVecIns, StEntryVec and StCell moved to include/stage.h (the cell is shared with other TUs); old lines:
#if 0
struct StPtrVecIns : std::vector<void*> {
    void Ins(iterator pos, unsigned int n, void* const& x);           // 0x4bc680
    void PushBack(void* const& x) { Ins(end(), 1, x); }
};
#endif
// 2026-12-23 (iteration 319): VEC retired: the Stage members are typed. Previous lines: commit 73a3db46.
// The sign/checkpoint list holds StSign*; its insert is the same folded instance (0x4bc680).
#if 0   // 2026-12-15 (iteration 226): phantom Ins (0x4bc680 is the real std::vector insert); pushes are push_back on the real vector type below. Old lines:
struct StSignVec : std::vector<StSign*> {
    void Ins(iterator pos, unsigned int n, StSign* const& x);         // 0x4bc680
    void PushBack(StSign* const& x) { Ins(end(), 1, x); }
};
struct StObjVec : std::vector<StSceneObj*> {
    void Ins(iterator pos, unsigned int n, StSceneObj* const& x);     // 0x4bc680
    void PushBack(StSceneObj* const& x) { Ins(end(), 1, x); }
};
#endif
#if 0 // 2026-12-15 (iteration 240): the signs are U40A7B0Owner (StSign retired)
typedef std::vector<StSign*> StSignVec;
#endif
// 2026-12-19 (iteration 273): U40A7B0Owner is StageSign (include/unk_40a7b0.h). Old line:
#if 0
typedef std::vector<U40A7B0Owner*> StSignVec;
#endif
// 2026-12-23 (iteration 319): StSignVec retired: the Stage member is typed. Previous lines: commit 73a3db46.
#if 0 // 2026-12-15 (iteration 239): the camera parts are Cameras (Stage::cameraZones, StSceneObj retired)
typedef std::vector<StSceneObj*> StObjVec;
#endif
// 2026-12-23 (iteration 319): StObjVec retired: the Stage member is typed. Previous lines: commit 73a3db46.
#if 0   // iteration 221: moved to include/stage.h
struct StEntryVec : std::vector<StGridEntry*> {
    void Ins(iterator pos, unsigned int n, StGridEntry* const& x);    // 0x4bc680
    void PushBack(StGridEntry* const& x) { Ins(end(), 1, x); }
};
#endif
// 2026-12-23 (iteration 319): VECT retired: the Stage members are typed. Previous lines: commit 73a3db46.
#include "config_type.h"
// 2026-12-23 (iteration 319): StNetRaces retired: StageRecordGameView (include/stage_record.h), as RaceSession::Run. Previous lines: commit 73a3db46.
// 2026-12-23 (iteration 319): StNetInfo retired: NetRace (include/unk_481390.h). Previous lines: commit 73a3db46.
// Path strings of this constructor. Early sites keep assign/append out of line and the destructor is the
// out-of-line string destructor (0x430720); the collision-model path (a later site) has its constructor's _Tidy
// and its appends expanded, with _Xlen (0x4bd00b) and _Grow (0x402980) as calls.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 323): StPath retired: Stage::InitEnvironment takes the std::string. Previous lines: commit 1a3dffb7.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 319): StPathLate retired: the path strings are std::string (the inline budget gives the expanded sites). Previous lines: commit 73a3db46.

// Error-message string: inline _Tidy stores, begin()/end() through the out-of-line _Freeze (0x414750), the stage
// module's range-replace helper (0x414550) and the out-of-line string destructor (0x430720). Caller arguments still
// need semantic confirmation: the PE pushes a format literal and object field where the helper expects a source range.
// std::logic_error as VC6 lays it out: exception("") out of line, the message copied with assign(x, 0, npos).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 319): StErrStr retired: the messages are std::string. Previous lines: commit 73a3db46.
// 2026-12-23 (iteration 319): StLogicError retired: the throws are std::logic_error. Previous lines: commit 73a3db46.

// The AI-path string is the fully expanded flavour: the copy constructor's assign(x, 0, npos) and the appends'
// _Grow are inline, with erase (0x408de0), _Tidy (0x402700), _Grow (0x402980), _Xlen (0x4bd00b), _Eos (0x402960)
// and _Copy (0x402ab0) as calls, like VC6's <xstring> bodies.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 319): StPathFull retired: the AI path is a std::string. Previous lines: commit 73a3db46.

// 2026-12-23 (iteration 319): StMeshMats retired: MeshNode, its chunks and their material. Previous lines: commit 73a3db46.
// 2026-12-15 (iteration 221): StCell moved to include/stage.h (Stage::Cell / CollectHandles are used from other TUs); old lines:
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
#ifdef RT_LAYOUT_CHECKS
typedef char StCellOffsetCheck[(offsetof(StCell, entries) == 0x60 && offsetof(StCell, colModels) == 0x80 && sizeof(StCell) == 0xb0) ? 1 : -1];
#endif
#endif
// 2026-12-24 (iteration 343): StF3 is retired (nothing uses it; it was a partial copy of Vec3). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): StMix is retired (nothing uses it). Previous lines: commit 8124cf5a.

static inline float SquaredLength3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return a * a + b * b + c * c;
}
// 2026-12-23 (iteration 325): __forceinline as the identical helper of the exact Stage::UpdateAnimal (src/unk_416f30.cpp): its two uses then take
// nothing from the inliner's budget in Stage::Stage (inlsim.py). Previous line: `static inline float Length3(const Vec3& v)`.
static __forceinline float Length3(const Vec3& v)
{
    float c = v.z, b = v.y, a = v.x;
    return (float)sqrt(a * a + b * b + c * c);
}
static inline void Scale(Vec3& v, float k)
{
    v.x = k * v.x;
    v.y = k * v.y;
    v.z = k * v.z;
}

static inline void SetStart(Vec3& s, float x, float y, float z)
{
    s.x = x;
    s.y = y;
    s.z = z;
}

// fakematch: 2026-12-23 (iteration 325): one use. The store has to go through the cache's own pointer: its alias edges put the stores before it ahead of
// `push a` of the first _itoa in Stage::Stage, as in the original. Belongs into TextureCacheState (include/texture_cache.h) beside SetDetail.
static inline void SetEnableAlpha(TextureCacheState& cache, int on) { cache.enableAlpha = on; }

static inline float SpanAt(const LoadSpan& phase, float t) { return t * phase.span + phase.start; }
// Loading-bar update of one phase: `done / total` of the phase's span.

// The scene-node subclasses of the stage models keep per-kind words behind the name (SceneNode ends at 0x124).
// 2026-12-23 (iteration 319): StNodeKind retired: the lights are ShadowObject / CityLight, the parts Camera. Previous lines: commit 73a3db46.

#if 0 // 2026-12-15 (iteration 237): the model-file object is ModelObject (its MeshList at +0x124, include/model_object.h)
struct StModelNode : SceneNode { StMeshList meshes; };   // model-file object: mesh list at +0x124 (SceneNode ends there)
#endif

// 2026-12-23 (iteration 323): NameOf (node name or "") retired: Stage::Stage reads the name with std::string::c_str(). Previous lines: commit 1a3dffb7.

static const int kTreeMinTriangles = 0x10;   // of ColModel::BuildTree, for the trees of the stage (2026-12-24, iteration 346; the name is ours)
static const float kCellMargin = 15.0f;   // 0x004e13b4

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}


#if 0 // 2026-12-23 (iteration 318): FillCells reads GridCell (include/unk_40fcc0.h), ColHolder::box, Checkpoint and NpfRec directly.
// A grid cell (a StageLoader, 0xb0 bytes) seen through its five own lists at 0x60..0xa0 (StageLoader::w0..w4). The
// original reads them with StageIntVec's inline Size(); std::vector's size() there stops the x/y strength reduction.
struct StGridCircle { BYTE pad[0x1c]; float x, y, z, radius; };   // list 2 objects: centre (x, z) and radius
struct StGridPoint30 { BYTE pad[0x30]; float x, y, z; };         // list 3 objects: position (x, z)
// 2026-12-24 (iteration 342): moved here from include/unk_40c280.h: nothing else used it any more.
struct StageIntVec {                       // std::vector<int> layout (0x10 bytes)
    std::allocator<int> allocator;
    int* first;                            // 0x04
    int* last;                             // 0x08
    int* end;                              // 0x0c
    int* Ucopy(int* f, int* l, int* d);    // 0x424320 (member, args on stack)
    void Ufill(int* d, unsigned int n, const int* x); // 0x424350
    void Destroy(int* f, int* l);          // 0x403130
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    StageIntVec(const std::allocator<int>& a = std::allocator<int>()) : allocator(a), first(0), last(0), end(0) {}
    ~StageIntVec() { operator delete(first); first = 0; last = 0; end = 0; }
};
struct CellLists { BYTE pad[0x60]; StageIntVec list[5]; };
#endif

// 2026-12-24 (iteration 345): defined behind LoadConfig, in the order of the original's data. Previous lines: commit 2ab26e6c.
extern ConfigKey g_waterfallKeys[4];   // 0x4f3b50
extern ConfigKey g_riverKeys[2];       // 0x4f3b70
extern ConfigKey g_lakeKeys[4];        // 0x4f3b80
extern char g_waterLoopPath[];         // 0x4f3ba0
// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.
// 2026-12-24 (iteration 344): _stricmp is declared by <string.h>. Previous line: commit dcdc8784.


#if 0 // 2026-12-22 (iteration 309): retired, LoadEffect reads Sprite::name. Old text:
static __forceinline const char* MatName(int* m)
{
    const char* n = (const char*)m[0x2a];
    if (!n) n = DAT_004e1344;
    return n;
}
#endif

#if 0 // 2026-12-22 (iteration 309): retired with LoadEffect's int* material (Sprite::SetColor). Old text:
static __forceinline void S4(int* m, int a, int b, int c, int d, int v) { m[a] = v; m[b] = v; m[c] = v; m[d] = v; }
static __forceinline void S2(int* m, int a, int b, int v) { m[a] = v; m[b] = v; }
#endif

// Compiler-generated $E initialisers and atexit registrations of these globals.
static LoadSpan g_loadSpanObjects(0.0f, 0.05f);  // 0x508490
static LoadSpan g_loadSpanBlocks(0.05f, 0.05f);  // 0x508488

// Keys of the flare ini (0x4f3000, 51 entries).
ConfigKey FlareKeys[51] = {
    { "GlowMap", CONFIG_STRING },
    { "GlowSize", CONFIG_FLOAT },
    { "NumberOfRings", CONFIG_INT },
    { "Ring00Map", CONFIG_STRING },
    { "Ring00SizeSharpness", CONFIG_VECTOR2 },
    { "Ring00ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring01Map", CONFIG_STRING },
    { "Ring01SizeSharpness", CONFIG_VECTOR2 },
    { "Ring01ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring02Map", CONFIG_STRING },
    { "Ring02SizeSharpness", CONFIG_VECTOR2 },
    { "Ring02ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring03Map", CONFIG_STRING },
    { "Ring03SizeSharpness", CONFIG_VECTOR2 },
    { "Ring03ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring04Map", CONFIG_STRING },
    { "Ring04SizeSharpness", CONFIG_VECTOR2 },
    { "Ring04ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring05Map", CONFIG_STRING },
    { "Ring05SizeSharpness", CONFIG_VECTOR2 },
    { "Ring05ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring06Map", CONFIG_STRING },
    { "Ring06SizeSharpness", CONFIG_VECTOR2 },
    { "Ring06ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring07Map", CONFIG_STRING },
    { "Ring07SizeSharpness", CONFIG_VECTOR2 },
    { "Ring07ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring08Map", CONFIG_STRING },
    { "Ring08SizeSharpness", CONFIG_VECTOR2 },
    { "Ring08ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring09Map", CONFIG_STRING },
    { "Ring09SizeSharpness", CONFIG_VECTOR2 },
    { "Ring09ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring10Map", CONFIG_STRING },
    { "Ring10SizeSharpness", CONFIG_VECTOR2 },
    { "Ring10ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring11Map", CONFIG_STRING },
    { "Ring11SizeSharpness", CONFIG_VECTOR2 },
    { "Ring11ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring12Map", CONFIG_STRING },
    { "Ring12SizeSharpness", CONFIG_VECTOR2 },
    { "Ring12ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring13Map", CONFIG_STRING },
    { "Ring13SizeSharpness", CONFIG_VECTOR2 },
    { "Ring13ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring14Map", CONFIG_STRING },
    { "Ring14SizeSharpness", CONFIG_VECTOR2 },
    { "Ring14ScaleLocRot", CONFIG_VECTOR3 },
    { "Ring15Map", CONFIG_STRING },
    { "Ring15SizeSharpness", CONFIG_VECTOR2 },
    { "Ring15ScaleLocRot", CONFIG_VECTOR3 },
};

// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.
// 2026-12-24 (iteration 344): _itoa is declared by <stdlib.h>. Previous line: commit dcdc8784.


// 2026-12-24 (iteration 340): FlareRect, StSceneState and Live() retired: StageScene has the real members (include/unk_40c830.h). Previous lines: commit a683ae03.


// The skid sprite's vector is read straight from this+offset: any struct view of it makes VC6 share this+0x1a0 across the function (213 -> 982 differing).
static __forceinline int& Bits(float& f) { return *(int*)&f; }   // the int bit pattern of a float member (the original copies them with integer moves)
#if 0 // 2026-12-18 (iteration 263): Stage::InitEnvironment sets each sprite colour through SetColor4 and writes the int fields plainly
static __forceinline void SetV3(float& x, float& y, float& z, float a, float b, float c) { x = a; y = b; z = c; }
static __forceinline void SetI(int& d, int v) { d = v; }
static __forceinline void SetF(float& d, float v) { d = v; }
#endif
// 2026-12-18 (iteration 263): a Sprite colour (r, g, b, a) through the engine's inline four-float setter, as Sprite::InitDefaults
// (src/unk_4a8560.cpp SetColor) and ParallelShadow::Create (src/unk_46fdf0.cpp SetColour) write them; by-value floats, so the
// arguments are loaded right to left (the original's fld 0x1c0 / 0x1bc / 0x1b8 order for the skid colour).
// 2026-12-18 (iteration 264): SetColor4 is the shared Sprite::SetColor (include/sprite.h). Old text:
#if 0
static inline void SetColor4(float* c, float r, float g, float b, float a) { c[0] = r; c[1] = g; c[2] = b; c[3] = a; }
#endif

// FUNCTION: RALLYTROPHY 0x40c790
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x40c7b0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x40c7e0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x40c800
// SYMBOL: _$E25


// Compiler-generated $E initialisers and atexit registrations of the loading-bar spans and of 11 unreferenced
// objects with an empty constructor and destructor.
static LoadSpan g_loadSpanColBlocks(0.1f, 0.1f);  // 0x508480
static LoadSpan g_loadSpanColModels(0.2f, 0.3f);  // 0x508478
static LoadSpan g_loadSpanColParts(0.5f, 0.3f);  // 0x508470
static LoadSpan g_loadSpanGridObjects(0.8f, 0.1f);  // 0x508468
static LoadSpan g_loadSpanNodes(0.9f, 0.1f);  // 0x508460
char g_stageNumberText[32];  // 0x508440: _itoa scratch buffer

// FUNCTION: RALLYTROPHY 0x40c830
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x40c850
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x40c880
// SYMBOL: _$E33

// FUNCTION: RALLYTROPHY 0x40c8a0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x40c8d0
// SYMBOL: _$E38

// FUNCTION: RALLYTROPHY 0x40c8f0
// SYMBOL: _$E40

// FUNCTION: RALLYTROPHY 0x40c920
// SYMBOL: _$E43

// FUNCTION: RALLYTROPHY 0x40c940
// SYMBOL: _$E45

// FUNCTION: RALLYTROPHY 0x40c970
// SYMBOL: _$E48

// FUNCTION: RALLYTROPHY 0x40c990
// SYMBOL: _$E50

// FUNCTION: RALLYTROPHY 0x40c9b0
// Loads a stage: the track, object and collision models, the grid, start positions, signs and checkpoints, sprites, environment and AI path.
// 2026-12-23 (iteration 325): 8668 / 839 -> EXACT (8656). Four changes, each computed from a trace:
// - `texCache.deferred = 1` through a reference (SetDeferred): the scheduler then ranks the member stores before it above `push a` of _itoa(a, ...);
// - vec1c through SetStart, as the seven start positions;
// - the light's rows: m[8], m[10], then m[4..6], by element (five Row() sites less);
// - Length3 forced inline, as in the exact Stage::UpdateAnimal: 128 nodes less from the budget. The total before `ai += "data/stage"` is then 28471 (it has to be in
//   (28463, 28499] with the three appends expanding max_size), root's share 67 (below 69), and the total before the last c_str 34972 (in (34964, 35000]).
// The `node` local in the loop over blockObjs is the lead of iteration 324. No log call and no leftover of the 1.00 build is needed. Previous lines: commit f872774b.
// History: analysis/history/stage.md
Stage::Stage(int a, int b, int c, int d)
{
    char num[6];
    int i;
    unsigned int n;

    // Members with constructors are built by the compiler (see stage.h); only the plain fields are set up here.
    texCache.SetDetail(g_detail.track > 2 ? 2 : g_detail.track);

    loadingLabel = (LoadScreen*)c;
    positionalSounds = 0; positionalSoundCount = 0;
    waterfallLoaded = 0; waterfallTex[0] = 0; waterfallTex[1] = 0; river1Loaded = 0; river1Tex[0] = 0;
    river1Tex[1] = 0; river2Loaded = 0; river2Tex[0] = 0; river2Tex[1] = 0; lakeLoaded = 0;
    animalMesh = 0; replayMode = 0; animalLogCount = 0; trackLength = 0;   // 2026-12-15 (iteration 221): were query13c8.unk24 / unk28
    SetEnableAlpha(texCache, 1);                                // StTexCache + 0x14 (0xe8)
    trackNumber = a;
    stageNumber = b;

    // track directory: data/tracks/track<a>/ (the original pushes the first argument here)
    _itoa(a, g_stageNumberText, 10);
    std::string& root = name;
    root = "data/tracks/track";
    root += g_stageNumberText;
    root += "/";
    unsigned short fpcw = GetFpuControlWord();

    // stage config: <root>data/stage<N>.txt
    std::string cfg(root);
    cfg += "data/stage";
    cfg += _itoa(stageNumber, g_stageNumberText, 10);
    cfg += ".txt";
    LoadConfig(cfg.c_str());

// 2026-12-14 (iteration 189): 0x130 = DAT_005012f8 * the pooled literal 1.42 (was the static DAT_004e13cc: reloc order); LoadEffect's lake effect reads data/global/effects/lake.ini (was water.ini, a wrong string; the original pushes 0x4f5140). Sizes unchanged.
    viewRadius = g_renderOptions.drawDistance * 1.42f; // DAT_004e13cc: the pooled literal 1.42, on the right keeps the original's fld DAT_005012f8 first
    // start grid positions (7 starts)
    SetStart(starts[0], 0.0f, 5.0f, 3.0f);
    SetStart(starts[1], 1.5f, 5.0f, 3.0f);
    SetStart(starts[2], -1.5f, 5.0f, 1.0f);
    SetStart(starts[3], 1.5f, 5.0f, -1.0f);
    SetStart(starts[4], -1.5f, 5.0f, -3.0f);
    SetStart(starts[5], 1.5f, 5.0f, -5.0f);
    SetStart(starts[6], -1.5f, 5.0f, -7.0f);
    trackRecording = 0; resetPointCount = 0; resetPoints = 0; splitsPerLap = 0;
    sky = 0; weatherEffect = 0; particleSprites[0] = 0; particleSprites[1] = 0;
    skyObject = 0; carEnvTex = 0; SetStart(sunPosition, 0.0f, 1000.0f, 0.0f); gridCells = 0;

    // loading screen caption: "<name> - <text> <n>\n<text137>"
    std::string line;                                     // function-scope strings: destroyed at the end
    std::string text;
    NetRace* net = g_race.netRace;
    int race = net->m_rally;
    text += GetText(race + 0xb4);
    text += " - ";
    if (g_race.arcadeMode == 0) {
        text += GetText(0x1a);
        text += " ";
        int stageNumber = net->m_stageNumber;
        _itoa(stageNumber, num, 10);
        text += num;
    } else {
        text += GetText(0x2a);
        text += " ";
        text += GetText(0x1b);
        text += " ";
        int stageNumber = net->m_stageNumber;
        _itoa(stageNumber - g_game->trackSelect.rally[race - 1].firstArcade, num, 10);
        text += num;
    }
    text += "\n";
    line = text;
    line += GetText(0x137);
    loadingLabel->SetText(line.c_str());

    // model file names
    std::string stageModel(root);
    stageModel += "models/stage";
    stageModel += _itoa(stageNumber, g_stageNumberText, 10);
    stageModel += ".bmf";
    std::string texDir(root);
    texDir += "textures/";

    ModelFile mf1(stageModel.c_str(), texDir.c_str(), &texCache, &stageMaterials, 0);

    std::string skyModel(root);
    skyModel += "models/stage";
    skyModel += _itoa(stageNumber, g_stageNumberText, 10);
    skyModel += "sky.bmf";
    ModelFile mf2(skyModel.c_str(), texDir.c_str(), &texCache, &skyMaterials, 0);

    // sky / sun from the sky model
    for (int obj = 0; obj < (int)mf2.objects.size(); obj++) {
        SceneNode* p = mf2.objects[obj];
        if (stricmp(p->name.c_str(), "sky") == 0) {
            skyObject = p;
            (p)->lightMask = 0;
        } else {
            if (stricmp(p->name.c_str(), "sun") == 0) {
                Bits(sunPosition.x) = Bits(p->position.x);
                Bits(sunPosition.y) = Bits(p->position.y);
                Bits(sunPosition.z) = Bits(p->position.z);
            }
            if (p)
                delete p;
        }
    }
    for (SpriteList::Node* node = skyMaterials.m_head; node; ) {       // materials list of the sky model
        Sprite* m = node->data;
        node = node->next;
        m->materialSources = 0xf;
        m->unk14 = 0;
    }

    // stage objects (model 1, list at +0x48)
    for (i = 0; i < (int)mf1.objects.size(); i++) {
        SceneNode* node = mf1.objects[i];
        SceneNode* p = node;                       // the untyped handle the lists take by reference (lives in memory)
        if (node->type == 2) {
            if (((Light*)node)->kind == 1) {
                node->lightMask = 126;
                Light* light = (Light*)p;
                light->color.x = scene.lightColor.x;
                light->color.y = scene.lightColor.y;
                light->color.z = scene.lightColor.z;
                if (SquaredLength3(sunPosition) > 0.1f) {
                    float nx = -sunPosition.x;
                    float nz = -sunPosition.z;
                    float len = (float)sqrt(nx * nx + nz * nz);
                    if (len > 1e-5f) {
                        float dx = nx / len;
                        float dz = nz / len;
                        // 2026-12-24 (iteration 341): the row's y in a local: one inline site less, as StageScene's Color and Vec3 members (fogColor, fog) add two. Previous lines: commit 14e29c31.
                        // 2026-12-24 (iteration 344): read by element, as the row is written below: one Row() site less, which pays for SpanAt() in the
                        // colBlocks loop (the constructor's inline total was 35002 of 35000 before the last c_str()). Previous lines: commit dcdc8784.
                        float k = 1.0f - light->local.m[9] * light->local.m[9];
                        if (k <= 0.0f)
                            k = 0.0f;
                        float s = (float)sqrt(k);
                        // 2026-12-23 (iteration 325): single elements through m[], the direction before the up row, as in the exact suspension function
                        // 0x45ad40 (src/unk_45ad10.cpp, `w2->local.m[5] = ...; X87Cross(&w2->local.m[0], ...)`). Previous lines: commit f872774b.
                        light->local.m[8] = s * dx;
                        light->local.m[10] = s * dz;
                        light->local.m[4] = 0.0f;
                        light->local.m[5] = 1.0f;
                        light->local.m[6] = 0.0f;
                        X87Cross(&light->local.Row(0).x, &light->local.Row(1).x, &light->local.Row(2).x);
                        // 2026-12-24 (iteration 344): the row named once: with Vec2 for StageScene::shadowRange / shadowScale the inline total was 35043. Previous lines: commit dcdc8784.
                        Vec3& right = light->local.Row(0);
                        Scale(right, 1.0f / Length3(right));
                        X87Cross(&light->local.Row(1).x, &light->local.Row(2).x, &light->local.Row(0).x);
                        Vec3& up = light->local.Row(1);
                        Scale(up, 1.0f / Length3(up));
                    }
                }
            } else if (((Light*)node)->kind == 2 && node->parent != 0) {
                CityLight* light = new CityLight(node, &texCache, &cityGlowSprite, &cityFlareSprite);
                node->Detach(); // 2026-12-15 (iteration 237): SceneNode::Detach (was `((StShow*)node)->Show();`)
                preloadObjs.push_back(light);
                sceneObjs.push_back(light);
            }
        } else {
            node->lightMask = 1;
            if (p->type == 1) {
                ((ModelObject*)p)->TintVertices(&scene.meshTint.x); // 2026-12-15 (iteration 239): ModelObject::TintVertices 0x4a7b80 (was ((StSceneObj*)p)->Place)
                if ((p->flags & 0x80) != 0) {
                    MeshNode* mesh = ((ModelObject*)p)->meshes.At(0); // 2026-12-15 (iteration 237): was StModelNode
                    for (unsigned int k = 0; k < mesh->chunks.size(); k++) {
                        Sprite* e = mesh->chunks[k]->material;
                        e->diffuse[0] = 0.25f;
                        e->diffuse[1] = 0.25f;
                        e->diffuse[2] = 0.25f;
                    }
                }
            }
        }
        sceneObjs.push_back(p);
        loadingLabel->Draw(SpanAt(g_loadSpanObjects, (float)(i + 1) / (float)(int)mf1.objects.size()));
    }

    // model 1 list at +0x38
    for (i = 0; i < (int)mf1.blocks.size(); i++) {
        ModelObject* t = mf1.blocks[i];
        blockObjs.push_back(t);
        blockObjs[i]->TintVertices(&scene.meshTint.x);
        blockObjs[i]->SetBaked(1);
        blockObjs[i]->RebuildTriangleCache();
        blockObjs[i]->lightMask = 1;
        loadingLabel->Draw(SpanAt(g_loadSpanBlocks, (float)(i + 1) / (float)(int)mf1.blocks.size()));
    }

    // model 1 parts (+0x28): splits, starts, signs, checkpoints, plain objects
    int lodMask = (g_detail.track > 2) ? 0 : 0x40;
    for (i = 0; i < (int)mf1.parts.size(); ) {
        SceneNode* node = mf1.parts[i];
        SceneNode* p = node;
        if (node->type == 3) {
            Camera* part = (Camera*)p;   // 2026-12-15 (iteration 239): was `StSceneObj* part = (StSceneObj*)p;` (the type-3 parts are Cameras)
            cameraZones.push_back(part);   // 2026-12-15 (iteration 234): partObjs renamed cameraZones
            if (strnicmp(p->name.c_str(), "z", 1) == 0)
                part->autoFov = 1;       // 2026-12-15 (iteration 239): Camera::autoFov 0x130 (was ((StNodeKind*)part)->param130)
        } else if (node->type == 2) {
            // the == 1 block sits out of line after the loop (VC6: if (!x) A else B)
            // (2026-12-14: written == 1 first; its push is cross-jumped into the plain-object push below)
            if (((Light*)node)->kind == 1) {
                preloadObjs.push_back(p);
            } else if (((Light*)node)->kind == 2) {
                CityLight* light = new CityLight(node, &texCache, &cityGlowSprite, &cityFlareSprite);
                preloadObjs.push_back(light);
                sceneObjs.push_back(light);
                i++;
                continue;
            }
        } else if (strnicmp(p->name.c_str(), "split", 5) == 0) {
            AddSplit((PlaceObj*)p); // 2026-12-15 (iteration 237): Stage::AddSplit (was RAW->AddSplit(p))
        } else {
            int kind = p->name.length();   // "start" is 5 characters long
            if ((kind == 5 || kind == 7) && strnicmp(p->name.c_str(), "start", 5) == 0) {
                AddStart((PlaceObj*)p); // 2026-12-15 (iteration 237): Stage::AddStart (was RAW->AddStart(p))
                i++;
                continue;
            }
            if (strnicmp(p->name.c_str(), "sign_", 5) == 0) {
                // 2026-12-15 (iteration 240): U40A7B0Owner (was StSign: `*(ScenePoint*)s->pos = `, `memcpy(s->mat, ...)`, s->body, s->f4c).
                // 2026-12-19 (iteration 273): StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner* s = new U40A7B0Owner;`,
                // `s->m_target = new CarBody(...)`, `s->m_target->SetCollision2(...)`, `s->m_target->position = ...`, `s->unk4c = 1.45f;`: commit bf7c959).
                StageSign* s = new StageSign;
                s->pos = p->position;
                memcpy(&s->mat, &p->local, 0x40);
                Vec3 ext; ext.x = 250.0f; ext.y = 200.0f; ext.z = 250.0f;
                Vec3 c(p->ownBounds.center);
                c.y = p->ownBounds.min.y * 0.2f + p->ownBounds.max.y * 0.8f;
                s->body = new CarBody((const ModelObject*)p, 150.0f, &ext, &p->ownBounds.center);
                s->body->SetCollision2((ModelObject*)p);
                s->body->position = p->position;
                s->drag = 1.45f;
                s->Sync();
                signs.push_back(s);
            } else if (strnicmp(p->name.c_str(), "checkpoint", 10) == 0) {
                // 2026-12-15 (iteration 240): U40A7B0Owner (was StSign: `*(ScenePoint*)s->pos = `, `memcpy(s->mat, ...)`, s->body, s->f4c).
                // 2026-12-19 (iteration 273): StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner* s = new U40A7B0Owner;`,
                // `s->m_target = new CarBody(...)`, `s->m_target->SetCollision3(...)`, `s->m_target->position = ...`, `s->unk4c = 1.45f;`: commit bf7c959).
                StageSign* s = new StageSign;
                s->pos = p->position;
                memcpy(&s->mat, &p->local, 0x40);
                Vec3 ext; ext.x = 100.0f; ext.y = 100.0f; ext.z = 100.0f;
                s->body = new CarBody((const ModelObject*)p, 25.0f, &ext, &p->ownBounds.center);
                s->body->SetCollision3((ModelObject*)p);
                s->body->position = p->position;
                s->drag = 1.45f;
                s->Sync();
                signs.push_back(s);
            } else {
                if ((p->flags & lodMask) == 0)
                    preloadObjs.push_back(p);
            }
        }
        i++;
    }

    // grid from the model bounds
    gridMin = mf1.trackMin;
    gridMax = mf1.trackMax;
    cellSize = mf1.trackCellSize;
    gridCols = RoundF((gridMax.x - gridMin.x) / cellSize.x + 0.5f);
    gridRows = RoundF((gridMax.z - gridMin.z) / cellSize.z + 0.5f);
    gridMax.x = (float)gridCols * cellSize.x + gridMin.x;
    gridMax.z = (float)gridRows * cellSize.z + gridMin.z;
    gridSize = gridMax - gridMin;
    int cells = gridRows * gridCols;
    gridCells = new StageCell[cells];
    {
        Vec3 c(gridMin);
        c.x = cellSize.x * 0.5f + c.x;
        float z = cellSize.z * 0.5f + c.z;
        for (int r = 0; r < gridRows; r++) {
            float x = c.x;
            for (int cc = 0; cc < gridCols; cc++) {
                StageCell* cell = &gridCells[r * gridCols + cc];
                cell->x = x;
                cell->y = 0.0f;
                cell->z = z;
                x += cellSize.x;
            }
            z += cellSize.z;
        }
    }
    for (n = 0; n < blockObjs.size(); n++) {
        // 2026-12-15 (iteration 240): StageDerived (was `StGridEntry* e = new StGridEntry(VEC(blockObjs)[n]);`, node read as `(SceneNode*)e->d[1]`).
        StageDerived* e = new StageDerived(blockObjs[n]);
        gridEntries.push_back(e);
        // fakematch: 2026-12-23 (iteration 325): a local used once. The original's scratch registers from here on need e->node as a value of its own.
        SceneNode* node = e->node;
        StageCell* cell = Cell(&node->ownBounds.center.x);
        cell->nodes.push_back(e);
    }

    // collision model (c.bmf)
    std::string colModel(root);
    colModel += "models/stage";
    colModel += _itoa(stageNumber, g_stageNumberText, 10);
    colModel += "c.bmf";
    ModelFile mf3(colModel.c_str(), texDir.c_str(), 0, &colMaterials, 0);

    for (i = 0; i < (int)mf3.objects.size(); i++) {
        SceneNode* node = mf3.objects[i];
        colObjects.push_back(node);
    }
    for (i = 0; i < (int)mf3.blocks.size(); i++) {
        ModelObject* block = mf3.blocks[i];
        colBlocks.push_back(block);
        colBlocks[i]->SetBaked(1);
        loadingLabel->Draw(SpanAt(g_loadSpanColBlocks, (float)(i + 1) / (float)(int)mf3.blocks.size()));
    }
    for (n = 0; n < colBlocks.size(); n++) {
        ModelObject* o = colBlocks[n];
#if 0 // 2026-12-15 (iteration 239): ColHolder / ColModel (StColModel / StColTree retired)
        void* m = new StColModel(o, 0);         // the cell/collision lists hold the model pointer itself
        ((StColModel*)m)->Update();
        ((StColModel*)m)->tree->Build(0x10);
#endif
        ColHolder* m = new ColHolder(o, 0); // the cell/collision lists hold the model pointer itself
        m->Update();
        m->model->BuildTree(kTreeMinTriangles);
        colModels.push_back(m);
        StageCell* cell = Cell(&o->ownBounds.center.x);
        cell->colModels.push_back(m);
        if (o)
            delete o;
        // fakematch: 2026-12-24 (iteration 343): without SpanAt here the constructor's inline total is 34986 before the last c_str() (the limit is
        // 35000; name.length() above, now of a real std::string, brought it to 35015).
        // 2026-12-24 (iteration 344): SpanAt() again, as the other bars (see `float k` at the light's row); the fakematch above is settled. Previous line: commit dcdc8784.
        loadingLabel->Draw(SpanAt(g_loadSpanColModels, (float)((int)(n + 1)) / (float)colBlocks.size()));
    }
    for (i = 0; i < (int)mf3.parts.size(); i++) {
        ModelObject* p = mf3.parts[i];
        if (p->type == 1) {
            MeshNode* mesh = ((ModelObject*)p)->meshes.At(0); // 2026-12-15 (iteration 237): was StModelNode
            if (mesh->vertexCount == 0) {
                DebugLogStub("FATAL ERROR: collision mesh %s has no vertices.", p->name.c_str());
                // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
                throw std::runtime_error(std::string("collision mesh %s has no vertices", p->name.c_str()));
            }
            if (mesh->triangleCount == 0) {
                DebugLogStub("FATAL ERROR: collision mesh %s has no triangles.", p->name.c_str());
                throw std::runtime_error(std::string("collision mesh %s has no triangles", p->name.c_str()));
            }
            (p)->SetBaked(1);
            ColHolder* m = new ColHolder((ModelObject*)p, 0); // 2026-12-15 (iteration 239): was StColModel (m->tree was the StColTree view)
            m->Update();
            m->model->BuildTree(kTreeMinTriangles);
            if (m->model->valid == 0)            // 2026-12-15 (iteration 239): was ((StColTreeStats*)m->tree)->unk24
                DebugLogStub("ERROR: collision mesh %s has degenerate triangles.", p->name.c_str());
            StageCell* cell = Cell(&p->ownBounds.center.x);
            cell->colModels.push_back(m);
            colModels.push_back(m);
        }
        if (p)
            delete p;
        loadingLabel->Draw(SpanAt(g_loadSpanColParts, (float)(i + 1) / (float)(int)mf3.parts.size()));
    }

    // 2026-12-15 (iteration 234): F414b20 is Stage::LoadReset (StageResetLoader view retired); old line: RAW->F414b20();
    LoadReset();
    // 2026-12-15 (iteration 234): Stage::LoadSoundFiles (StStageRaw::F416260 retired); old line: RAW->F416260();
    LoadSoundFiles();
    Build();     // Stage::Build and Stage::FillCells, defined on their view class
    FillCells();
    ScanEffects();
    // 2026-12-15 (iteration 240): Stage::LoadSounds 0x415370; old line: RAW->F415370();
    LoadSounds();
    // 2026-12-15 (iteration 239): ModelCacheState takes the objects as ModelObject (the vector view was std::vector<void*>, the arguments void*)
    modelCache.Preload(*(std::vector<ModelObject*>*)&preloadObjs);
    for (n = 0; n < blockObjs.size(); n++)
        modelCache.Release(blockObjs[n]);
    modelCache.Release((ModelObject*)skyObject);
    SetFpuControlWord(fpcw);
    // 2026-12-15 (iteration 234): Stage::InitEnvironment (texDir's StPath and FlareString are both std::string stand-ins); old line:
    // RAW->SetTextures((const std::string*)&texDir);
    // 2026-12-21 (iteration 286): the cast goes with a header change (InitEnvironment / MissingText2 on `const StPath&`, measured byte-identical in a scratch copy; NOTES iteration 286).
    // 2026-12-21 (iteration 286): StPath (texDir's type) instead of FlareString -- the cast at Stage::Stage's call is retired; all 42 functions of src/unk_40c790.cpp and the 110 in the other stage.h TUs identical. Old line (commit b870862):
    // InitEnvironment(*(const FlareString*)&texDir);
    InitEnvironment(texDir);
    aiPath = new AiPath;
    if (d != 0) {
        std::string ai(root);
        ai += "data/stage";
        ai += _itoa(stageNumber, g_stageNumberText, 10);
        ai += ".ai";
        aiPath->Load(ai.c_str());
    }
    // 2026-12-15 (iteration 234): the real Stage members (StStageRaw::LoadAnimals / Finish were views of Stage::Load / Reset); old lines:
    // RAW->LoadAnimals();
    // RAW->Finish();
    Load();
    Reset();

}


// FUNCTION: RALLYTROPHY 0x40eb80
// SYMBOL: ??1StageScene@@QAE@XZ
// Out-of-line copy of the inline StageScene destructor (the unwind thunks of Stage's constructor and destructor call
// it); the ten empty-destructor members reproduce the original unwind state 9 for the member at 0x7c.
// 2026-12-24 (iteration 343): it is the implicit destructor of StageScene (include/unk_40c830.h) itself; the copy StageSceneOut is gone. Previous lines: commit 34835ac4.

// 2026-12-24 (iteration 343): the next three are vector members that Stage's constructor and destructor use; were Vec48::Clear, Vec24::Clear and DwordVec::Size in
// unk_414330.cpp. Previous lines: commit 34835ac4.
// FUNCTION: RALLYTROPHY 0x4143e0
// SYMBOL: ??1?$vector@UTrackPoint@@V?$allocator@UTrackPoint@@@std@@@std@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x414420
// SYMBOL: ??1?$vector@UAnimalPath@@V?$allocator@UAnimalPath@@@std@@@std@@QAE@XZ

// FUNCTION: RALLYTROPHY 0x414460
// SYMBOL: ?size@?$vector@PAUResetPoint@@V?$allocator@PAUResetPoint@@@std@@@std@@QBEIXZ

static inline void ReleaseSample(const SoundSource* source)
{
    if (source) {
        Sample* sample = source->sample;
        g_soundSystem->ReleaseSample(sample);
    }
}
static inline void ReleaseEvent(const AmbientSound& event) { g_soundSystem->ReleaseSample(event.eventSample); }
// FUNCTION: RALLYTROPHY 0x40ebc0
// The body deletes the owned objects in the original's order; the member destruction that follows is generated
// from the layout in stage.h (states 41..0, StageScene's destructor inlined with states 42-51).
Stage::~Stage()
{
    delete[] gridCells;
    unsigned int i;
    for (i = 0; i < sceneObjs.size(); i++) {
        delete sceneObjs[i];
    }
    for (i = 0; i < blockObjs.size(); i++) {
        delete blockObjs[i];
    }
    for (i = 0; i < gridEntries.size(); i++) {
        delete gridEntries[i];
    }
    for (i = 0; i < objectEntries.size(); i++) {
        delete objectEntries[i];
    }
    for (i = 0; i < colModels.size(); i++) {
        delete colModels[i];
    }
    for (i = 0; i < signs.size(); i++) {
        delete signs[i];
    }
    delete animalMesh;
    delete skyObject;
    delete sky;
    delete weatherEffect;
    // 2026-12-15 (iteration 229): list98 stays StList<StNodeD> (probes in analysis/NOTES.md iteration 229: List<Sprite*> gives 1974 bytes; ObjectList<Sprite*> makes ~Stage exact but breaks ModelFile::ReadMaterial).
    stageMaterials.DeleteAll();
    colMaterials.DeleteAll();
    skyMaterials.DeleteAll();
    // fakematch: 2026-12-24 (iteration 343): the two tests supply inline-budget nodes (List::DeleteAll costs 14 nodes more than the old view); any 2 to 4 of the deletes do.
    if (particleSprites[1]) {
        delete particleSprites[1];
    }
    if (particleSprites[0]) {
        delete particleSprites[0];
    }
    delete[] resetPoints;
    delete aiPath;
    // 2026-12-15 (iteration 237): ambientTrack / ambient / ambientCount / eventSample were sound15f8 / sounds15fc / soundCount1600 / sample
    ReleaseSample(ambientTrack);
    delete ambientTrack;
    for (int k = 0; k < ambientCount; k++) {
        ReleaseEvent(ambient[k]);
    }
    delete[] ambient;
    delete[] paceNotes;   // 2026-12-15 (iteration 234): was signs24c8
    delete[] positionalSounds;
}


// FUNCTION: RALLYTROPHY 0x40f390
// 2026-12-23 (iteration 318): EXACT (2349 / 1693 -> 2340 / 0). Real types throughout: GridCell is the whole 0xb0-byte cell with typed vectors, loop 2 declares its bounds like the
// other loops, i steps in the for header, no alias of `this`. Previous lines: commit 66df2da8.
// Enters every object, collision model, reset point and speech record of each cell into the timed lists of all cells within its radius.
// History: analysis/history/stage.md
void Stage::FillCells()
{
    float invW = 1.0f / cellSize.x;
    // fakematch: 2026-12-23 (iteration 318): the original copies the margin as a word; a plain float copy (`float margin = DAT_004e13b4;`) means the same and differs in 1 byte.
    int mbits = *(int*)&kCellMargin;
    float margin = *(float*)&mbits;
    int gy = 0, gx;
    float invH = 1.0f / cellSize.z;
    float ch = cellSize.z;
    float cw = cellSize.x;
    float s = ch * ch;
    s += cw * cw;
    float diag = (float)sqrt(s);
    for (; gy < gridRows; gy++) {
        for (gx = 0; gx < gridCols; gx++) {
            StageCell* cell = &gridCells[gridCols * gy + gx];
            unsigned int i;
            for (i = 0; i < cell->nodes.size(); i++) {
                SceneNode* obj = cell->nodes[i]->node;
                float r = viewRadius + obj->ownBounds.radius;
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++) {
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->ownBounds.center.x;
                        float dy = c->z; dy -= obj->ownBounds.center.z;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < lim)
                            c->lists.InsertBlock((int)cell->nodes[i], (float)sqrt(d2) - obj->ownBounds.radius);
                    }
                }
            }
            for (i = 0; i < cell->refs.size(); i++) {
                SceneNode* obj = cell->refs[i]->node;
                if (obj->type != 2) {
                    float r = viewRadius + obj->ownBounds.radius;
                    int nx = RoundF((r + diag) * invW) + 1;
                    int ny = RoundF((r + diag) * invH) + 1;
                    int x0 = gx - nx, x1 = nx + gx;
                    int y0 = gy - ny, y1 = gy + ny;
                    if (x0 < 0) x0 = 0;
                    if (x1 > gridCols) x1 = gridCols;
                    if (y0 < 0) y0 = 0;
                    if (y1 > gridRows) y1 = gridRows;
                    float lim = diag * 0.5f + r;
                    lim = lim * lim;
                    // 2026-12-22 (iteration 288): p is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot p;`.
                    Vec3 p;
                    X87XformT(&p.x, &obj->ownBounds.center.x, obj->local.m, &obj->position.x);
                    int y, x;
                    for (y = y0; y < y1; y++) {
                        for (x = x0; x < x1; x++) {
                            StageCell* c = &gridCells[gridCols * y + x];
                            float dx = c->x - p.x;
                            float dy = c->z - p.z;
                            float d2 = dx * dx + dy * dy;
                            if (d2 < lim)
                                c->lists.InsertObject((int)cell->refs[i], (float)sqrt(d2) - obj->ownBounds.radius);
                        }
                    }
                } else {
                    for (int k = 0; k < gridRows * gridCols; k++)
                        gridCells[k].lists.InsertObject((int)cell->refs[i], 0.0f);
                }
            }
            for (i = 0; i < cell->colModels.size(); i++) {
                ColHolder* obj = cell->colModels[i];
                float r = margin + obj->box.radius;
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->box.center.x;
                        float dy = c->z; dy -= obj->box.center.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddColModel((int)obj);
                    }
            }
            for (i = 0; i < cell->resetPoints.size(); i++) {
                float rd = diag;
                ResetPoint* obj = cell->resetPoints[i];
                rd += 100.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + 100.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->position.x;
                        float dy = c->z; dy -= obj->position.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddResetPoint((int)obj);
                    }
            }
            for (i = 0; i < cell->paceNotes.size(); i++) {
                float rd = diag;
                PaceNote* obj = cell->paceNotes[i];
                rd += 25.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > gridCols) x1 = gridCols;
                if (y0 < 0) y0 = 0;
                if (y1 > gridRows) y1 = gridRows;
                float lim = diag * 0.5f + 25.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        StageCell* c = &gridCells[gridCols * y + x];
                        float dx = c->x; dx -= obj->position.x;
                        float dy = c->z; dy -= obj->position.z;
                        if (dx * dx + dy * dy < lim)
                            c->lists.AddPaceNote((int)obj);
                    }
            }
        }
    }
}
// Stage object-grid build (0x40fcc0).
#if 0   // 2026-12-15 (iteration 226): phantom view of ModelObject (RebuildTriangleCache 0x4a6d30, include/model_object.h); the call goes through the real class
struct ModelObj { void Refresh(); };               // original: FUN_004a6d30
#endif

// Hand-written x87 block (inline assembler in the original): c * 3x3 rows of m + t -> o.
inline void XformT(float* o, const float* c, const float* m, const float* t)
{
    __asm {
        mov ecx, c
        mov edx, m
        mov eax, o
        mov ebx, t
        fld dword ptr [ecx]
        fmul dword ptr [edx]
        fld dword ptr [ecx]
        fmul dword ptr [edx+4]
        fld dword ptr [ecx]
        fmul dword ptr [edx+8]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x10]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x14]
        fld dword ptr [ecx+4]
        fmul dword ptr [edx+0x18]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x20]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x24]
        fld dword ptr [ecx+8]
        fmul dword ptr [edx+0x28]
        fxch st(2)
        faddp st(5), st
        faddp st(3), st
        faddp st(1), st
        fxch st(2)
        fadd dword ptr [ebx]
        fxch st(1)
        fadd dword ptr [ebx+4]
        fxch st(2)
        fadd dword ptr [ebx+8]
        fxch st(1)
        fstp dword ptr [eax]
        fstp dword ptr [eax+8]
        fstp dword ptr [eax+4]
    }
}

#if 0 // 2026-12-23 (iteration 318): unused since Build pushes with push_back; GridPtrVec retired.
// VC6 std::vector<int>::insert(end(), 1, x) with the unreachable arms folded away (see StageInsert in unk_40c280.cpp).
static __forceinline void GridInsert(GridPtrVec* v, int* P, const int& X)
{
    if ((unsigned int)(v->end - v->last) < 1) {
        unsigned int s = v->Size();
        int n = v->Size() + (1 < s ? v->Size() : 1);
        int* b = v->allocator.allocate(n, (void*)0);
        int* q = v->Ucopy(v->first, P, b);
        v->Ufill(q, 1, &X);
        v->Ucopy(P, v->last, q + 1);
        v->Destroy(v->first, v->last);
        GridFree(v->first);
        v->end = b + n;
        v->last = b + v->Size() + 1;
        v->first = b;
    } else if ((unsigned int)(v->last - P) < 1) {
        v->Ucopy(P, P, P + 1);
        v->Ufill(v->last, 1 - (v->last - P), &X);
        int* e = v->last;
        for (int* p = P; p != e; ++p)
            *p = X;
        v->last = e + 1;
    } else {
        v->Ucopy(v->last - 1, v->last, v->last);
        int* f = v->last;
        int* d = f;
        f = f - 1;
        for (; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + 1; ++p)
            *p = X;
        v->last += 1;
    }
}
#endif

// FUNCTION: RALLYTROPHY 0x40fcc0
// 2026-12-23 (iteration 324): 6 -> EXACT. One counter for all four loops, SpanAt() as in Stage::Stage for the bar, and the two progress values that
// the 1.00 build still uses (see the fakematch line). TRACED: the `records` read of loop 4 needs a number 0 mod 4 and that of loop 3 must not
// be 0 mod 4 (975 and 919 before); the new inline sites settle that together with the budget. Previous lines: commit 56a4a7e1.
// History: analysis/history/stage.md
void Stage::Build()
{
    // fakematch: 2026-12-23 (iteration 324): `total` and `first` are unused here. The 1.00 build (0x40e4b0) computes both at these two places
    // and draws one bar over both loops: (i + 1) / total, then (i + 1 + first) / total. 1.01 has a phase per loop; without the leftovers the
    // inline budget is larger and one size() that the original calls is expanded in the last push_back.
    int total = preloadObjs.size() + gridEntries.size();
    int i;
    for (i = 0; i < preloadObjs.size(); i++) {
        SceneNode* o = preloadObjs[i];
        unsigned int fl = o->flags;
        if ((fl & 0x10) == 0) {
            if (o->type != 2 && o->type != 5)
                o->SetBaked(1);
            if (o->type == 1)
                ((ModelObject*)o)->RebuildTriangleCache();
        }
        Vec3 p;
        XformT(&p.x, &o->ownBounds.center.x, o->local.m, &o->position.x);
        StageCell* cell = Cell(&p.x);
        int attached = 0;
        if ((fl & 0x20) == 0 && o->type != 2 && !cell->nodes.empty()) {
            SceneNode* f = cell->nodes.front()->node;
            Vec3 d;
            XformT(&d.x, &f->ownBounds.center.x, f->local.m, &f->position.x);
            d.x -= p.x;
            d.y -= p.y;
            d.z -= p.z;
            float len = d.z * d.z + d.y * d.y + d.x * d.x;
            float rr = f->ownBounds.radius + o->ownBounds.radius;
            float r2 = rr * rr;
            if (len < r2) {
                o->AttachTo(f);
                attached = 1;
            }
        }
        // 2026-12-23 (iteration 318): `== 0` (was `!attached`, commit 66df2da8): 2 caller nodes keep the inline budget of the pushes.
        // 2026-12-23 (iteration 324): `!attached` again, the two nodes are not needed any more.
        if (!attached) {
            StageBase* made = new StageBase(o);   // 2026-12-15 (iteration 240): was `GridRef* made = new GridRef(o);`
            cell->refs.push_back(made);
            objectEntries.push_back(made);
        }
        loadingLabel->Draw(SpanAt(g_loadSpanGridObjects, (float)(i + 1) / (float)preloadObjs.size()));
    }
    float first = preloadObjs.size();
    for (i = 0; i < gridEntries.size(); i++) {
        gridEntries[i]->node->UpdateBounds();
        loadingLabel->Draw(SpanAt(g_loadSpanNodes, (float)(i + 1) / (float)gridEntries.size()));
    }
    for (i = 0; i < resetPointCount; i++) {
        ResetPoint* rec = &resetPoints[i];
        Cell(&rec->position.x)->resetPoints.push_back(rec);
    }
    for (i = 0; i < paceNoteCount; i++) {
        PaceNote* rec = &paceNotes[i];
        Cell(&rec->position.x)->paceNotes.push_back(rec);
    }
}
#if 0 // 2026-12-16 (iteration 249): the body before the for-loop cleanup (same bytes)
void StageGrid::Build()
{
    unsigned int i = 0;
    while (1) {
        if (i >= objs.size())
            break;
        {
        SceneNode* o = objs[i];
        unsigned int fl = o->flags;
        if ((fl & 0x10) == 0) {
            if (o->type != 2 && o->type != 5)
                o->SetBaked(1);
            if (o->type == 1)
                ((ModelObject*)o)->RebuildTriangleCache();
        }
        ScenePoint p;
        XformT(&p.x, &o->boundsA.c.x, o->local.m, &o->position.x);
        GridCell* cell = Cell(&p.x);
        int attached = 0;
        if ((fl & 0x20) == 0 && o->type != 2 && !cell->nodes.empty()) {
            SceneNode* f = cell->nodes.front()->node;
            ScenePoint d;
            XformT(&d.x, &f->boundsA.c.x, f->local.m, &f->position.x);
            d.x -= p.x;
            d.y -= p.y;
            d.z -= p.z;
            float len = d.z * d.z + d.y * d.y + d.x * d.x;
            float rr = f->boundsA.d + o->boundsA.d;
            float r2 = rr * rr;
            if (len < r2) {
                o->AttachTo(f);
                attached = 1;
            }
        }
        if (!attached) {
            StageBase* made = new StageBase(o);   // 2026-12-15 (iteration 240): was `GridRef* made = new GridRef(o);`
            GridRefVec* r = &cell->refs;
            r->Ins(r->end(), 1, made);
            GridRefVec* a = &allRefs;
            a->Ins(a->end(), 1, made);
        }
        label->Draw((float)(int)(i + 1) / (float)objs.size() * DAT_00508468.span + DAT_00508468.start);
        }
        i++;
    }
    unsigned int k;
    i = 0;
    while (1) {
        if (i >= nodes.size())
            break;
        nodes[i]->node->Slot3();
        unsigned int n = nodes.size();
        label->Draw((float)(int)++i / (float)n * DAT_00508460.span + DAT_00508460.start);
    }
    for (k = 0; (int)k < count48; k++) {
        BYTE* rec = records48 + k * 0x48;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x30));
        GridPtrVec* v = &c->records48;
        GridInsert(v, v->last, x);
    }
    for (k = 0; (int)k < count2c; k++) {
        BYTE* rec = records2c + k * 0x2c;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x14));
        GridPtrVec* v = &c->records2c;
        GridInsert(v, v->last, x);
    }
}
#endif
// 2026-12-23 (iteration 317): the pragma pair around StageGrid::Build (optimize "a" off / on) is retired. Previous lines: commit ee7ce195.



// FUNCTION: RALLYTROPHY 0x410380
// Loads the effects of every mesh holder (blockObjs, then the type-1 holders of sceneObjs).
// Holding sceneObjs[i] in a reference keeps the original's dead lea.
// 2026-12-15 (iteration 220): was StageView::ScanEffects (vecB / vecA); old comment lines:
// Loads the effects of every mesh holder (vecB, then the type-1 holders of vecA).
// The mesh effect list is a real std::vector<int*>; holding vecA[i] in a reference keeps the original's dead lea.
// vecA/vecB must stay hand types: std::vector members would break Stage::~Stage and Stage::Stage.
// (iteration 220: the mesh chunk list is MeshModel::chunks, a vector<MeshChunk*>; sceneObjs / blockObjs are typed Stage members now.)
// History: analysis/history/unk_40c830.md
void Stage::ScanEffects()
{
    unsigned int i, j;
    MeshNode* mesh;
    for (i = 0; i < blockObjs.size(); i++) {
        mesh = blockObjs[i]->meshes.At(0);
        if (mesh) {
            for (j = 0; j < mesh->chunks.size(); j++)
                LoadEffect(mesh->chunks[j]);
        }
    }
    for (i = 0; i < sceneObjs.size(); i++) {
        SceneNode*& h = sceneObjs[i];
        if (h->type == 1) {
            mesh = ((ModelObject*)sceneObjs[i])->meshes.At(0);
            if (mesh) {
                for (j = 0; j < mesh->chunks.size(); j++)
                    LoadEffect(mesh->chunks[j]);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4104c0
// SYMBOL: _$E61

// FUNCTION: RALLYTROPHY 0x4104f0
// SYMBOL: _$E64

// FUNCTION: RALLYTROPHY 0x410580
// SYMBOL: _$E76

// FUNCTION: RALLYTROPHY 0x4105b0
// SYMBOL: _$E79

// FUNCTION: RALLYTROPHY 0x410640
// SYMBOL: _$E91

// FUNCTION: RALLYTROPHY 0x410670
// SYMBOL: _$E94

// FUNCTION: RALLYTROPHY 0x410700
// SYMBOL: _$E106
// 2026-12-24 (iteration 345): these eleven own the eleven empty initialisers (g_unusedPoint0..10 are gone: the original has no room for them, and
// 0x5083e8..0x50843f holds exactly eleven objects). Order: with a precompiled header the compiler lays .bss out from the last to the first.
// Previous lines: commit e4b59d99.
Vec2 g_waterfallScale1;  // 0x508438
Vec2 g_waterfallScale2;  // 0x508430
Vec2 g_waterfallSpeed1;  // 0x508428
Vec2 g_waterfallSpeed2;  // 0x508420
Vec2 g_river1Scale;  // 0x508418
Vec2 g_river1Speed;  // 0x508410
Vec2 g_river2Scale;  // 0x508408
Vec2 g_river2Speed;  // 0x508400
Vec2 g_waterScale;  // 0x5083f8
Vec2 g_waterSpeed1;  // 0x5083f0
Vec2 g_waterSpeed2;  // 0x5083e8
float g_waterAnimationRate;  // 0x5083e0

// FUNCTION: RALLYTROPHY 0x410470
// SYMBOL: _$E54

// FUNCTION: RALLYTROPHY 0x410480
// SYMBOL: _$E56

// FUNCTION: RALLYTROPHY 0x4104b0
// SYMBOL: _$E59

// FUNCTION: RALLYTROPHY 0x410500
// SYMBOL: _$E66

// FUNCTION: RALLYTROPHY 0x410530
// SYMBOL: _$E69

// FUNCTION: RALLYTROPHY 0x410540
// SYMBOL: _$E71

// FUNCTION: RALLYTROPHY 0x410570
// SYMBOL: _$E74

// FUNCTION: RALLYTROPHY 0x4105c0
// SYMBOL: _$E81

// FUNCTION: RALLYTROPHY 0x4105f0
// SYMBOL: _$E84

// FUNCTION: RALLYTROPHY 0x410600
// SYMBOL: _$E86

// FUNCTION: RALLYTROPHY 0x410630
// SYMBOL: _$E89

// FUNCTION: RALLYTROPHY 0x410680
// SYMBOL: _$E96

// FUNCTION: RALLYTROPHY 0x4106b0
// SYMBOL: _$E99

// FUNCTION: RALLYTROPHY 0x4106c0
// SYMBOL: _$E101

// FUNCTION: RALLYTROPHY 0x4106f0
// SYMBOL: _$E104

// original: FUN_00410720
// FUNCTION: RALLYTROPHY 0x410720
// 2026-12-22 (iteration 310): exact. The name tests read the material through the mesh (`mesh->material->name`) and the local `m` is taken after them. That load
// stands in front of `kind == 2` while VC6 threads jumps (c2 0x10708fa7: only a target block whose first instruction is the compare is threaded) and is dropped later as
// a repeated load; so the arms jump to the join. Each branch stores its own animator into mesh->obj (no shared STORE label), one order of the material fields in all four
// branches (unk38 last, as it already was for the lake), lakeLoaded set before the strlen. Previous lines: commit 5acfd786.
// History: analysis/history/stage.md
void Stage::LoadEffect(MeshChunk* mesh)
{
    Stage& st = *this;
    // 2026-12-15 (iteration 220): was `Stage& st = *(Stage*)this;                         // the effect loader is called on the whole Stage (this is its scene base's owner)`; Stage::LoadEffect now.
#if 0
    Stage& st = *(Stage*)this;                         // the effect loader is called on the whole Stage (this is its scene base's owner)
#endif
    int kind = mesh->material->effectKind;
    if (stricmp("waterfall_1", mesh->material->name.c_str()) == 0) kind = 2;
    else if (stricmp("waterfall_2", mesh->material->name.c_str()) == 0) kind = 3;
    else if (stricmp("water", mesh->material->name.c_str()) == 0) kind = 6;

    Sprite* m = mesh->material;

    if (kind == 2 || kind == 3) {
        if (st.waterfallLoaded == 0) {
            st.waterfallTex[0] = texCache.Load("data/global/effects/waterfall_1.tga", 0x40);
            st.waterfallTex[1] = texCache.Load("data/global/effects/waterfall_2.tga", 0x40);
            st.waterfallLoaded = 1;
            Config cfg;
            cfg.Define(g_waterfallKeys, 4);
            cfg.Load("data/global/effects/waterfall.ini", true, false, 0);
            { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_waterfallScale1.x = v.x; g_waterfallScale1.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx2UVScale"); g_waterfallScale2.x = v.x; g_waterfallScale2.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_waterfallSpeed1.x = v.x; g_waterfallSpeed1.y = v.y; }
            { const Vec2& v = cfg.GetVector2("Fx2UVSpeed"); g_waterfallSpeed2.x = v.x; g_waterfallSpeed2.y = v.y; }
        }
        m->materialSources = 0xf;
        Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
        m->flags = 2;
        m->srcBlend = 5;
        m->destBlend = 6;
        m->alphaOp = 4;
        m->zBias = 0;
        Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
        m->effect = 0xf;
        m->texture = st.waterfallTex[0];
        m->texture2 = st.waterfallTex[1];
        float sx, sy, vx, vy;
        if (kind == 2) {
            sx = g_waterfallScale1.x; sy = g_waterfallScale1.y;
            vx = g_waterfallSpeed1.x; vy = g_waterfallSpeed1.y;
        } else {
            sx = g_waterfallScale2.x; sy = g_waterfallScale2.y;
            vx = g_waterfallSpeed2.x; vy = g_waterfallSpeed2.y;
        }
        mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
    } else {
        if (kind == 4) {
            if (st.river1Loaded == 0) {
                st.river1Tex[0] = texCache.Load("data/global/effects/river1_1.tga", 0x40);
                st.river1Tex[1] = texCache.Load("data/global/effects/river1_2.tga", 0x40);
                st.river1Loaded = 1;
                Config cfg;
                cfg.Define(g_riverKeys, 2);
                cfg.Load("data/global/effects/river1.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_river1Scale.x = v.x; g_river1Scale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_river1Speed.x = v.x; g_river1Speed.y = v.y; }
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
            m->effect = 0xf;
            m->texture = st.river1Tex[0];
            m->texture2 = st.river1Tex[1];
            float sx, sy, vx, vy;
            sx = g_river1Scale.x; sy = g_river1Scale.y; vx = g_river1Speed.x; vy = g_river1Speed.y;
            mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
        } else if (kind == 5) {
            if (st.river2Loaded == 0) {
                st.river2Tex[0] = texCache.Load("data/global/effects/river2_1.tga", 0x40);
                st.river2Tex[1] = texCache.Load("data/global/effects/river2_2.tga", 0x40);
                st.river2Loaded = 1;
                Config cfg;
                cfg.Define(g_riverKeys, 2);
                cfg.Load("data/global/effects/river2.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("Fx1UVScale"); g_river2Scale.x = v.x; g_river2Scale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_river2Speed.x = v.x; g_river2Speed.y = v.y; }
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 0.0f, 0.0f, 0.0f, 0.5f);
            m->effect = 0xf;
            m->texture = st.river2Tex[0];
            m->texture2 = st.river2Tex[1];
            float sx, sy, vx, vy;
            sx = g_river2Scale.x; sy = g_river2Scale.y; vx = g_river2Speed.x; vy = g_river2Speed.y;
            mesh->animator = new TexScroller(mesh, sx, sy, vx, vy);
        } else if (kind == 6) {
            if (st.lakeLoaded == 0) {
                st.lakeLoaded = 1;
                int len = strlen(g_waterLoopPath);
                Texture** slot = st.lakeFrames;
                for (int i = 0; i < 0x20; i++) {
                    int lo = i % 10;
                    g_waterLoopPath[len - 6] = (char)(i / 10) + '0';
                    g_waterLoopPath[len - 5] = (char)lo + '0';
                    slot[i] = texCache.Load(g_waterLoopPath, 0x40);
                }
                st.lakeTex = st.lakeFrames[0];
                Config cfg;
                cfg.Define(g_lakeKeys, 4);
                cfg.Load("data/global/effects/lake.ini", true, false, 0);
                { const Vec2& v = cfg.GetVector2("FxUVScale"); g_waterScale.x = v.x; g_waterScale.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx1UVSpeed"); g_waterSpeed1.x = v.x; g_waterSpeed1.y = v.y; }
                { const Vec2& v = cfg.GetVector2("Fx2UVSpeed"); g_waterSpeed2.x = v.x; g_waterSpeed2.y = v.y; }
                g_waterAnimationRate = cfg.GetFloat("FxAnimSpeed");
            }
            m->materialSources = 0xf;
            Sprite::SetColor(m->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
            m->flags = 2;
            m->srcBlend = 5;
            m->destBlend = 6;
            m->alphaOp = 4;
            m->zBias = 0;
            Sprite::SetColor(m->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
            m->effect = 0x18;
            m->texture2 = st.lakeTex;
            mesh->animator = new WaterAnimator(mesh, this, g_waterAnimationRate,
                                          (Vec2*)&g_waterScale, (Vec2*)&g_waterSpeed1, (Vec2*)&g_waterSpeed2);
        }
    }
}


// FUNCTION: RALLYTROPHY 0x410f70
// Appends the handle of every owner (plus the stage's timed lists) to `out`.
// Index through a reference to the member (`first[i]`) to keep the per-iteration re-read of `first`.
// History: analysis/history/unk_40c830.md
void Stage::CollectHandles(StageCell* cell, DrawContext* out)
{
    cell->lists.Collect(out);
    // 2026-12-15 (iteration 234): signs holds U40A7B0Owner* (was SOwner40A7B0*, its `handle` is m_target).
    // 2026-12-19 (iteration 273): StageSign, m_target = body (previous line `U40A7B0Owner**& first = signs.first;`: commit bf7c959).
    for (unsigned int i = 0; i < signs.size(); i++) {
#if 0 // 2026-12-19 (iteration 273): m_target is body. Old line:
        CarBody* handle = first[i]->m_target;   // 2026-12-15 (iteration 240): was `U40A7B0Target* handle`
#endif
        CarBody* handle = signs[i]->body;   // 2026-12-15 (iteration 240): was `U40A7B0Target* handle`
        if (handle != 0)
            out->roots.Add(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x411080
StageCell* Stage::Cell(float* pos)
{
    int x, z;
    CellCoords(pos, &x, &z);
    return gridCells + z * gridCols + x;
}



// FUNCTION: RALLYTROPHY 0x4110c0
void Stage::CellCoords(float* pos, int* x, int* z)
{
    int cx = RoundF((pos[0] - gridMin.x) / cellSize.x - 0.5f);
    int cz = RoundF((pos[2] - gridMin.z) / cellSize.z - 0.5f);
    if (cx < 0)
        cx = 0;
    else if (cx >= gridCols)
        cx = gridCols - 1;
    if (cz < 0)
        cz = 0;
    else if (cz >= gridRows)
        cz = gridRows - 1;
    *x = cx;
    *z = cz;
}


// A sprite colour with alpha stored first. All other colours go through Sprite::SetColor (r, g, b, a).
// fakematch: 2026-12-23 (iteration 330): one use (the skid colour). The order alpha, r, g, b is the original's there (see InitEnvironment's note).
static __forceinline void SetTint(float* c, float r, float g, float b, float a) { c[3] = a; c[0] = r; c[1] = g; c[2] = b; }


// FUNCTION: RALLYTROPHY 0x414550
// SYMBOL: ?replace@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PAD0PBD1@Z
// string::replace(iterator, iterator, const char*, const char*), the instance Stage::InitEnvironment (above) calls.

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 348): StageLog was DebugLogStub (include/rallytrophy.h): the original's body is one of the inline ones (0x402c90). Previous lines: commit 136fa465.

// FUNCTION: RALLYTROPHY 0x4144e0
// SYMBOL: ?DeleteNode@?$List@PAVSprite@@@@QAEXPAUNode@1@@Z
// 2026-12-24 (iteration 343): the List's member (include/list.h). Previous lines: commit 8124cf5a.


// 2026-12-24 (units): from here on the former src/unk_411170.cpp, the same object of the original (no ctype guard between them).


// Race scene small methods (0x411170-0x411520).
// 2026-12-15 (iteration 234): these are Stage members (the RaceScene view is retired, include/unk_411170.h): `this` is the
// Stage built by 0x40c9b0 (obj18 at 0x18, signs at 0x88, texCache 0xd4, modelCache 0xf4, sky 0x6ac, the weather effect 0x6b0,
// 0x9e8 / 0x1374 / 0x13a4 as in Stage::Stage and Stage::Reset), and the callers already call them as Stage:: (unk_464ab0,
// unk_459230, unk_491fb0, the RaceMode files). Old include lines:
#if 0
#include <windows.h>
#include <string.h>
#pragma intrinsic(memcpy)
#include "race.h"
#include "race_scene.h"
#endif
#pragma intrinsic(memcpy)
// Sky
// WeatherEffect
#if 0 // 2026-12-19 (iteration 273): U40A850Prop is StageSign (include/unk_40a7b0.h, through stage.h); nothing else of the header is used here. Old line:
#include "shared_tri_collector.h"             // U40A850Prop (Stage::StepElements)
#endif


// FUNCTION: RALLYTROPHY 0x411170
// 2026-12-24 (iteration 341): no argument casts left: CollectHandles and Sky::Update take the DrawContext. Previous lines: commit 14e29c31.
// 2026-12-15 (iteration 236): the view is the Camera (the mirror passes its own camera); was `CollectHandles(Cell(view->pos), ...)`.
void Stage::CollectVisible(Camera* view, DrawContext* context)
{
    CollectHandles(Cell(&view->position.x), context);
    // 2026-12-18 (iteration 271): unk1374 is animalActive (previous line `if (unk1374 != 0)`: commit da8e196).
    if (animalActive != 0)
        context->roots.Add(animalMesh->owner);
    if (trackRecording != 0)
        AddPoint();
}
// FUNCTION: RALLYTROPHY 0x411260
// elems is a real std::vector<U40A7B0Owner*>; plain `i < elems.size()` / elems[i] is exact.
// 2026-12-15 (iteration 234): elems is Stage::signs (StVecD<U40A7B0Owner*>: Size() / first[i], same code); Finish is Stage::Reset.
// History: analysis/history/unk_411170.md
// 2026-12-23 (iteration 319): signs is a std::vector (size() / signs[i] here, in SetRace and StepElements; was Size() / first[i]). Previous lines: commit 73a3db46.
void Stage::SyncElements()
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->Sync();
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4112a0
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 273): Set58 is StageSign::SetRace(RaceMode*, Stage*) (previous line `signs.first[i]->Set58((int)race, (int)this);`:
// commit bf7c959).
void Stage::SetRace(RaceMode* race)
{
    for (unsigned int i = 0; i < signs.size(); i++)
        signs[i]->SetRace(race, this);
}

// FUNCTION: RALLYTROPHY 0x4112e0
// Exact with std::vector elems and plain `i < elems.size()`.
// History: analysis/history/unk_411170.md
void Stage::StepElements(int a)
{
    for (unsigned int i = 0; i < signs.size(); i++)
#if 0 // 2026-12-19 (iteration 273): the view's Fn is StageSign::Step. Old line:
        ((U40A850Prop*)signs.first[i])->Fn(a);   // 2026-12-15 (iteration 234): the prop view of the owner (was the S6Elem view)
#endif
        signs[i]->Step(a);
}

// FUNCTION: RALLYTROPHY 0x411320
void Stage::ReloadModels(int a)
{
#if 0 // 2026-12-15 (iteration 239): modelCache is the ModelCacheState itself
    ((ModelRoot*)&modelCache)->Reload(a);  // 2026-12-15 (iteration 234): StModelCache / ModelRoot are both ModelCacheState stand-ins (Reload 0x4ae1f0)
#endif
    modelCache.Reload((RenderDevice*)a);
    texCache.Upload((RenderDevice*)a);
}

// fakematch: 2026-12-15 (iteration 234): the original reads the projection through float-returning accessors (the retired S6View's
// Get124 / Get128 / Get12c: fld/fstp onto the argument slots); MirrorView (unk_481390.h) declares none, a header change there moves
// the symbol-count reactors. Delete these when MirrorView gets its accessors.
// 2026-12-15 (iteration 236): resolved: MirrorView is the Camera (include/view_object.h), whose NearPlane / FarPlane / Fov getters
// RenderSky now calls; the file-static helpers are retired:
#if 0
static inline float NearPlane(MirrorView* v) { return v->nearPlane; }
static inline float FarPlane(MirrorView* v) { return v->farPlane; }
static inline float Fov(MirrorView* v) { return v->fov; }
#endif

// FUNCTION: RALLYTROPHY 0x411350
// 2026-12-19 (iteration 276): the device is the RenderDevice (RaceDeviceSlots view): SetClear = vf51 (0xcc), Slot42 = vf42 (0xa8),
// Slot32 = vf32 (0x80); the `device` casts are gone. The three old definitions follow, disabled (previous commit bed2c18).
void Stage::RenderSky(RenderDevice* device, Camera* view)
{
    skyObject->position.x = view->position.x;
    skyObject->position.y = view->position.y;
    skyObject->position.z = view->position.z;
    float saved = view->farPlane;
    view->farPlane = 3000.0f;
    device->SetPerspective(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    SceneNode* obj = skyObject;
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->SetDepthFunc(DEPTH_ALWAYS);
    obj->UpdateWorldTransforms(0);
    obj->Render(device, view);
    if (sky != 0)
        sky->Render(device, view);
    device->Flush(3);
    view->farPlane = saved;
    device->SetPerspective(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    device->SetRenderState(RS_DEPTH_WRITE, 1);
    device->SetDepthFunc(DEPTH_LESS_EQUAL);
}

// FUNCTION: RALLYTROPHY 0x411460
void Stage::UpdateWeather(RenderDevice* device, Camera* view, DrawContext* context, float dt)
{
    if (weatherEffect != 0)
        weatherEffect->Update(device, view, (int)context, (int)this, dt);
}

// FUNCTION: RALLYTROPHY 0x411490
void Stage::UpdateSky(RenderDevice* device, Camera* view, DrawContext* context, float dt)
{
    if (sky != 0)
        sky->Update(device, view, context, dt);
}

#if 0 // 2026-12-19 (iteration 276): the RaceDeviceSlots definitions (markers dropped: they stay with the new definitions above)
void Stage::RenderSky(RaceDeviceSlots* device, Camera* view)
{
    obj18->position.x = view->position.x;
    obj18->position.y = view->position.y;
    obj18->position.z = view->position.z;
    float saved = view->farPlane;
    view->farPlane = 3000.0f;
    device->SetClear(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    SceneNode* obj = obj18;
    device->SetRenderState(RS_DEPTH_WRITE, 0);
    device->Slot42(8);
    obj->Slot1(0);
    obj->Render(device, view);
    if (sky != 0)
        sky->Render(device, view);
    device->Slot32(3);
    view->farPlane = saved;
    device->SetClear(view->Fov(), 1.0f, view->NearPlane(), view->FarPlane(), 1);
    device->SetRenderState(RS_DEPTH_WRITE, 1);
    device->Slot42(4);
}

void Stage::UpdateWeather(RaceDeviceSlots* device, Camera* view, DrawContext* context, float dt)
{
    if (obj6b0 != 0)
        obj6b0->Update(device, view, (int)context, (int)this, dt);
}

void Stage::UpdateSky(RaceDeviceSlots* device, Camera* view, DrawContext* context, float dt)
{
    if (sky != 0)
        sky->Update(device, view, context, dt);
}
#endif

// FUNCTION: RALLYTROPHY 0x4114c0
// S6Inner stays a std::vector<S6Item*>; changing it to avoid the volatile Item() would break 0x411520, which shares
// S6Inner.
// 2026-12-24 (iteration 344): S6Item is ColHolder (Stage::FillCells pushes it) and S6Inner the cell's TimedLists; the volatile read is gone from both
// functions. Previous lines: commit dcdc8784.
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 274): the sphere is the SceneSphere (previous lines `void Stage::CollectNearPoint(TriCollector* out, S414Sphere* pos)`,
// `S6Inner* in = (S6Inner*)&Cell((float*)pos)->lists;`: commit 893319e).
void Stage::CollectNearPoint(TriCollector* out, SceneSphere* pos)
{
    NearbyLists& lists = Cell(&pos->center.x)->lists;
    for (int i = 0; i < (int)lists.colModels.size(); i++) {
        ColHolder* holder = (ColHolder*)lists.colModels[i];
        if (pos->Contains(holder->box.center, holder->box.radius)) {
            ColModel* mesh = holder->model;
            out->Gather(mesh);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x411520
// History: analysis/history/unk_411170.md
// 2026-12-19 (iteration 274): the sphere is the SceneSphere (previous lines `void Stage::CollectInSphere(TriCollector* out, S414Sphere* sph)`,
// `S6Inner* in = (S6Inner*)&Cell((float*)sph)->lists;`, `d.x = sph->x;`, `d.z = sph->z;`, `d.y = sph->y;`, `float r = sph->r;`: commit 893319e).
// 2026-12-24 (iteration 339): the delta is a Vec3; the stand-in S6Delta is gone, which also keeps LoadConfig 0x411600 on its symbol-count tie
// (include/model_object.h and scene_object.h gained declarations). Previous lines: commit 0d22901a
void Stage::CollectInSphere(TriCollector* out, SceneSphere* sph)
{
    NearbyLists& lists = Cell(&sph->center.x)->lists;
    for (int i = 0; i < (int)lists.colModels.size(); i++) {
        ColHolder* holder = (ColHolder*)lists.colModels[i];
        Vec3 d;
        d = sph->center;
        d.x -= holder->box.center.x;
        d.y -= holder->box.center.y;
        d.z -= holder->box.center.z;
        float dist2 = d.z * d.z + d.x * d.x;
        float r = sph->radius;
        r += holder->box.radius;
        if (dist2 <= r * r) {
            ColModel* mesh = holder->model;
            out->Gather(mesh);
        }
    }
}

// Stage config parser (0x411600): reads the stage ini into the Stage object, then data/stagetimes<N>.ini.
// Field offsets are raw (the Stage class is declared elsewhere, see race.h).


// 2026-12-24 (iteration 341): include/unk_411600.h is gone: StageConfigLoader was the Stage. Previous lines: commit 14e29c31.

enum { STAGE_INI_KEY_COUNT = 0x11d, STAGE_TIMES_KEY_COUNT = 0x1a,   // entries of the two tables
       SPLIT_KEY_DIGIT = 8, FTC_SPLIT_KEY_DIGIT = 11 };              // place of the digit in "CPUSplit0" and "CPUFTCSplit0"
extern ConfigKey g_stageIniKeys[];     // 0x11d keys [0x4f3198]
extern ConfigKey g_stageTimesKeys[];     // 0x1a keys [0x4f3a80]
extern float g_cpuGapsNovice, g_cpuGapsIntermediate, g_cpuGapsExpert;  // 0x50150c, 0x501510, 0x501514
extern char g_cpuSplitKey[];          // "CPUSplit0": the digit at [8] is patched in the loop [0x4f3bd8]
extern char g_cpuFtcSplitKey[];          // "CPUFTCSplit0": digit at [11] [0x4f3bc8]
// 2026-12-24 (iteration 341): Raw4 retired: Stage::splashColor is ConfigVector4. Previous lines: commit 14e29c31.

// Float member copy of a config vector (as Copy3 in LoadCarIni); the CP macros copy as ints.
static __forceinline void Set4(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
// Member copies of config vectors.
// 2026-12-24 (iteration 344): Config::GetVector2 / GetVector3 return Vec2 / Vec3: the overloads for the other types, and SetColor, are gone. Previous lines: commit dcdc8784.
static inline void CopyVector(Vec2& d, const Vec2& s) { d.x = s.x; d.y = s.y; }
// 2026-12-24 (iteration 343): SndStr, NameStr and XS were the std::string, the CP2 / CP3 macros CopyVector. Previous lines: commit 8124cf5a.

// Road surfaces, by the letter and digit of their keys in the stage ini.
enum StageSurface {
    SURFACE_R0, SURFACE_R1, SURFACE_R2, SURFACE_R3, SURFACE_R4,
    SURFACE_T0, SURFACE_T1, SURFACE_T2, SURFACE_T3, SURFACE_T4, SURFACE_T5, SURFACE_T6, SURFACE_T7, SURFACE_T8, SURFACE_T9,
    SURFACE_S0, SURFACE_S1, SURFACE_S2, SURFACE_S3, SURFACE_S4,
    SURFACE_COUNT
};
// FUNCTION: RALLYTROPHY 0x411600
// Why it matches: the sun colours are copied with the float Copy3 helper and the static one is scaled through a
// `float* w` (LoadCarIni 0x462350 does the same with its wiper angles): VC6 then issues the static x load after
// the first dynamic store, as the original. The FTC default splits `q = v; q = q * G; q = q * 1000` (fld v first);
// the split times are indexed off this, buf is char[8], v is declared once per branch (see the 2026-12-09 lines).
// 2026-12-24 (units): now with CopyVector for Copy3, Vec3::operator*= for `w` and std::string. The symbol-count tie below is still there:
// it was settled by removing unused declarations, and any change of the number of symbols in front can bring it back.
// 2026-12-22 (iteration 308): the symbol-count tie, traced and predicted for all 64 residues of two header states (128 of 128):
//  - c2 keeps the constant webs (here nearly all of them string literals) in 64 buckets keyed by symbol number mod 64 (0x10727f41). 277 of them are
//    freed bucket by bucket, newest first; web numbers are reused last in, first out, so the bucket order decides the numbers of all later webs.
//  - t.n and t.p of each AppS tail are webs with one reference. They are deleted in ascending web number and become scratch loads; the
//    higher number of the pair gets its register first.
//  - The original picks p first in "data/stagetimes" and buf but n first in ".ini". Three equal expansions with different results mean the
//    original sat on the same tie, so no spelling of AppS can fix it: a form with a fixed order would treat all three alike.
//  - Conditions: with w0..w4 the numbers of the five t.n webs and w5..w8 of the t.p webs (creation order): w0 < w5, w1 < w6, w2 > w8.
// 2026-12-24 (iteration 340): SndStr, NameStr and XS can be std::string: with inline functions for the vector copies (instead of the CP macros), the
// ForceRange pairs typed and SetColor for the two window / particle colours all calls are right and 3 bytes differ, the tie above (".ini").
// History: analysis/history/unk_411170.md
// 2026-12-24 (iteration 341): a Stage method (was StageConfigLoader::LoadConfig, a copy of the Stage with 40 typed words for the symbol count).
// fakematch: 2026-12-24 (iteration 341): where the gap factor is applied with `time *= gap` the compiler loads the time first, as the original does;
// in the first two cases of the FTC loop it loads the gap first, which is the plain product. The original's own spelling is not known.
// 2026-12-24 (iteration 343): the strings are std::string; 6 bytes differ, only the tie above: exact with 5, 45, 46 or 57 more symbols before the function.
// 2026-12-24 (iteration 344): EXACT with Vec2 / Vec3 for the config vectors. Two conditions, both traced:
// - inline budget: 7473 nodes, and 7456 to 7582 give the original's calls. Vec3's constructor and operator= cost more than the stand-in's; the colours are written
//   with Set4 directly (was SetColor) and the four Vec2 values of the scene by component.
// - the symbol-count tie: exact when the symbol number of the first string literal mod 64 is 15, 16, 30 or 35. Settled by real cleanup: SceneDt4, SceneDt8, S6Item,
//   S6Inner and the declarations that only carry a marker or repeat a header. Taking one of the 42 marker declarations out of its `#if 0` adds one symbol.
// 2026-12-24 (iteration 345): the water tables lie behind this function now, as in the original; exact with 7, 12, 56 or 57 more symbols in front (scan of 0..63).
void Stage::LoadConfig(const char* path)
{
    Vec3 fog;
    Config cfg;
    cfg.Define(g_stageIniKeys, STAGE_INI_KEY_COUNT);
    cfg.Load(path, true, false, 0);
    const Vec2& animalSpeed = cfg.GetVector2("AnimalSpeed");
    scene.animalSpeed[0] = animalSpeed.x;
    scene.animalSpeed[1] = animalSpeed.y;
    scene.animalAnimationSpeed = cfg.GetFloat("AnimalAnimationSpeed");
    scene.animalActivateDistance = cfg.GetFloat("AnimalActivateDistance");
    scene.animalScareDistance = cfg.GetFloat("AnimalScareDistance");
    scene.animalPropability = cfg.GetFloat("AnimalPropability");
    scene.weatherEffect = cfg.GetInt("WeatherEffect");
    scene.fogMode = cfg.GetInt("FogMode");
    const Vec2& fogRange = cfg.GetVector2("FogRange");
    scene.fog.x = fogRange.x;
    scene.fog.y = fogRange.y;
    scene.fog.z = cfg.GetFloat("FogDensity");
    fog = cfg.GetVector3("FogColor");
    scene.fogColor.a = 0;
    scene.fogColor.r = (char)RoundF(fog.x);
    scene.fogColor.g = (char)RoundF(fog.y);
    scene.fogColor.b = (char)RoundF(fog.z);
    scene.driveLightIntensity = cfg.GetFloat("DriveLightIntensity");
    scene.skidMarkColor = cfg.GetVector3("SkidMarkColor");
    scene.skidMarkColor *= 0.003921569f;
    scene.ambientColor = cfg.GetVector3("AmbientColor");
    scene.ambientColor *= 0.003921569f;
    scene.meshTint = cfg.GetVector3("SunColorStatic");
    scene.lightColor = cfg.GetVector3("SunColorDynamic");
    scene.meshTint *= 0.003921569f;
    scene.lightColor *= 0.003921569f;
    const Vec2& shadowRange = cfg.GetVector2("ShadowRange");
    scene.shadowRange.x = shadowRange.x;
    scene.shadowRange.y = shadowRange.y;
    const Vec2& shadowScale = cfg.GetVector2("ShadowScale");
    scene.shadowScale.x = shadowScale.x;
    scene.shadowScale.y = shadowScale.y;
    ConfigVector4 col;
    col = cfg.GetVector4("ParticleColor");
    Set4(scene.particleColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    col = cfg.GetVector4("InteriorWindowColor");
    Set4(scene.interiorWindowColor.v, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    scene.lensFlare = cfg.GetInt("LensFlare");
    scene.lensFlareSettings = cfg.GetString("LensFlareSettings");
    scene.flareAlphaScale = cfg.GetFloat("FlareAlphaScale");
    splashColor[0] = cfg.GetVector4("SplashColor1");
    splashColor[1] = cfg.GetVector4("SplashColor2");
    splashColor[2] = cfg.GetVector4("SplashColor3");
    splashColor[3] = cfg.GetVector4("SplashColor4");
    splashRate[0] = cfg.GetFloat("SplashRate1");
    splashRate[1] = cfg.GetFloat("SplashRate2");
    splashRate[2] = cfg.GetFloat("SplashRate3");
    splashRate[3] = cfg.GetFloat("SplashRate4");
    scene.dynamics[SURFACE_R0] = cfg.GetInt("R0Dynamics");
    scene.dynamics[SURFACE_R1] = cfg.GetInt("R1Dynamics");
    scene.dynamics[SURFACE_R2] = cfg.GetInt("R2Dynamics");
    scene.dynamics[SURFACE_R3] = cfg.GetInt("R3Dynamics");
    scene.dynamics[SURFACE_R4] = cfg.GetInt("R4Dynamics");
    scene.dynamics[SURFACE_T0] = cfg.GetInt("T0Dynamics");
    scene.dynamics[SURFACE_T1] = cfg.GetInt("T1Dynamics");
    scene.dynamics[SURFACE_T2] = cfg.GetInt("T2Dynamics");
    scene.dynamics[SURFACE_T3] = cfg.GetInt("T3Dynamics");
    scene.dynamics[SURFACE_T4] = cfg.GetInt("T4Dynamics");
    scene.dynamics[SURFACE_T5] = cfg.GetInt("T5Dynamics");
    scene.dynamics[SURFACE_T6] = cfg.GetInt("T6Dynamics");
    scene.dynamics[SURFACE_T7] = cfg.GetInt("T7Dynamics");
    scene.dynamics[SURFACE_T8] = cfg.GetInt("T8Dynamics");
    scene.dynamics[SURFACE_T9] = cfg.GetInt("T9Dynamics");
    scene.dynamics[SURFACE_S0] = cfg.GetInt("S0Dynamics");
    scene.dynamics[SURFACE_S1] = cfg.GetInt("S1Dynamics");
    scene.dynamics[SURFACE_S2] = cfg.GetInt("S2Dynamics");
    scene.dynamics[SURFACE_S3] = cfg.GetInt("S3Dynamics");
    scene.dynamics[SURFACE_S4] = cfg.GetInt("S4Dynamics");
    scene.elasticity[SURFACE_R0] = cfg.GetFloat("R0Elasticity");
    scene.elasticity[SURFACE_R1] = cfg.GetFloat("R1Elasticity");
    scene.elasticity[SURFACE_R2] = cfg.GetFloat("R2Elasticity");
    scene.elasticity[SURFACE_R3] = cfg.GetFloat("R3Elasticity");
    scene.elasticity[SURFACE_R4] = cfg.GetFloat("R4Elasticity");
    scene.elasticity[SURFACE_T0] = cfg.GetFloat("T0Elasticity");
    scene.elasticity[SURFACE_T1] = cfg.GetFloat("T1Elasticity");
    scene.elasticity[SURFACE_T2] = cfg.GetFloat("T2Elasticity");
    scene.elasticity[SURFACE_T3] = cfg.GetFloat("T3Elasticity");
    scene.elasticity[SURFACE_T4] = cfg.GetFloat("T4Elasticity");
    scene.elasticity[SURFACE_T5] = cfg.GetFloat("T5Elasticity");
    scene.elasticity[SURFACE_T6] = cfg.GetFloat("T6Elasticity");
    scene.elasticity[SURFACE_T7] = cfg.GetFloat("T7Elasticity");
    scene.elasticity[SURFACE_T8] = cfg.GetFloat("T8Elasticity");
    scene.elasticity[SURFACE_T9] = cfg.GetFloat("T9Elasticity");
    scene.elasticity[SURFACE_S0] = cfg.GetFloat("S0Elasticity");
    scene.elasticity[SURFACE_S1] = cfg.GetFloat("S1Elasticity");
    scene.elasticity[SURFACE_S2] = cfg.GetFloat("S2Elasticity");
    scene.elasticity[SURFACE_S3] = cfg.GetFloat("S3Elasticity");
    scene.elasticity[SURFACE_S4] = cfg.GetFloat("S4Elasticity");
    bodyFriction[SURFACE_R0] = cfg.GetFloat("R0BodyFriction");
    bodyFriction[SURFACE_R1] = cfg.GetFloat("R1BodyFriction");
    bodyFriction[SURFACE_R2] = cfg.GetFloat("R2BodyFriction");
    bodyFriction[SURFACE_R3] = cfg.GetFloat("R3BodyFriction");
    bodyFriction[SURFACE_R4] = cfg.GetFloat("R4BodyFriction");
    bodyFriction[SURFACE_T0] = cfg.GetFloat("T0BodyFriction");
    bodyFriction[SURFACE_T1] = cfg.GetFloat("T1BodyFriction");
    bodyFriction[SURFACE_T2] = cfg.GetFloat("T2BodyFriction");
    bodyFriction[SURFACE_T3] = cfg.GetFloat("T3BodyFriction");
    bodyFriction[SURFACE_T4] = cfg.GetFloat("T4BodyFriction");
    bodyFriction[SURFACE_T5] = cfg.GetFloat("T5BodyFriction");
    bodyFriction[SURFACE_T6] = cfg.GetFloat("T6BodyFriction");
    bodyFriction[SURFACE_T7] = cfg.GetFloat("T7BodyFriction");
    bodyFriction[SURFACE_T8] = cfg.GetFloat("T8BodyFriction");
    bodyFriction[SURFACE_T9] = cfg.GetFloat("T9BodyFriction");
    bodyFriction[SURFACE_S0] = cfg.GetFloat("S0BodyFriction");
    bodyFriction[SURFACE_S1] = cfg.GetFloat("S1BodyFriction");
    bodyFriction[SURFACE_S2] = cfg.GetFloat("S2BodyFriction");
    bodyFriction[SURFACE_S3] = cfg.GetFloat("S3BodyFriction");
    bodyFriction[SURFACE_S4] = cfg.GetFloat("S4BodyFriction");
    roughness[SURFACE_R0] = cfg.GetFloat("R0Roughness");
    roughness[SURFACE_R1] = cfg.GetFloat("R1Roughness");
    roughness[SURFACE_R2] = cfg.GetFloat("R2Roughness");
    roughness[SURFACE_R3] = cfg.GetFloat("R3Roughness");
    roughness[SURFACE_R4] = cfg.GetFloat("R4Roughness");
    roughness[SURFACE_T0] = cfg.GetFloat("T0Roughness");
    roughness[SURFACE_T1] = cfg.GetFloat("T1Roughness");
    roughness[SURFACE_T2] = cfg.GetFloat("T2Roughness");
    roughness[SURFACE_T3] = cfg.GetFloat("T3Roughness");
    roughness[SURFACE_T4] = cfg.GetFloat("T4Roughness");
    roughness[SURFACE_T5] = cfg.GetFloat("T5Roughness");
    roughness[SURFACE_T6] = cfg.GetFloat("T6Roughness");
    roughness[SURFACE_T7] = cfg.GetFloat("T7Roughness");
    roughness[SURFACE_T8] = cfg.GetFloat("T8Roughness");
    roughness[SURFACE_T9] = cfg.GetFloat("T9Roughness");
    roughness[SURFACE_S0] = cfg.GetFloat("S0Roughness");
    roughness[SURFACE_S1] = cfg.GetFloat("S1Roughness");
    roughness[SURFACE_S2] = cfg.GetFloat("S2Roughness");
    roughness[SURFACE_S3] = cfg.GetFloat("S3Roughness");
    roughness[SURFACE_S4] = cfg.GetFloat("S4Roughness");
    sparks[SURFACE_R0] = cfg.GetInt("R0Sparks");
    sparks[SURFACE_R1] = cfg.GetInt("R1Sparks");
    sparks[SURFACE_R2] = cfg.GetInt("R2Sparks");
    sparks[SURFACE_R3] = cfg.GetInt("R3Sparks");
    sparks[SURFACE_R4] = cfg.GetInt("R4Sparks");
    sparks[SURFACE_T0] = cfg.GetInt("T0Sparks");
    sparks[SURFACE_T1] = cfg.GetInt("T1Sparks");
    sparks[SURFACE_T2] = cfg.GetInt("T2Sparks");
    sparks[SURFACE_T3] = cfg.GetInt("T3Sparks");
    sparks[SURFACE_T4] = cfg.GetInt("T4Sparks");
    sparks[SURFACE_T5] = cfg.GetInt("T5Sparks");
    sparks[SURFACE_T6] = cfg.GetInt("T6Sparks");
    sparks[SURFACE_T7] = cfg.GetInt("T7Sparks");
    sparks[SURFACE_T8] = cfg.GetInt("T8Sparks");
    sparks[SURFACE_T9] = cfg.GetInt("T9Sparks");
    sparks[SURFACE_S0] = cfg.GetInt("S0Sparks");
    sparks[SURFACE_S1] = cfg.GetInt("S1Sparks");
    sparks[SURFACE_S2] = cfg.GetInt("S2Sparks");
    sparks[SURFACE_S3] = cfg.GetInt("S3Sparks");
    sparks[SURFACE_S4] = cfg.GetInt("S4Sparks");
    splash[SURFACE_R0] = cfg.GetInt("R0Splash");
    splash[SURFACE_R1] = cfg.GetInt("R1Splash");
    splash[SURFACE_R2] = cfg.GetInt("R2Splash");
    splash[SURFACE_R3] = cfg.GetInt("R3Splash");
    splash[SURFACE_R4] = cfg.GetInt("R4Splash");
    splash[SURFACE_T0] = cfg.GetInt("T0Splash");
    splash[SURFACE_T1] = cfg.GetInt("T1Splash");
    splash[SURFACE_T2] = cfg.GetInt("T2Splash");
    splash[SURFACE_T3] = cfg.GetInt("T3Splash");
    splash[SURFACE_T4] = cfg.GetInt("T4Splash");
    splash[SURFACE_T5] = cfg.GetInt("T5Splash");
    splash[SURFACE_T6] = cfg.GetInt("T6Splash");
    splash[SURFACE_T7] = cfg.GetInt("T7Splash");
    splash[SURFACE_T8] = cfg.GetInt("T8Splash");
    splash[SURFACE_T9] = cfg.GetInt("T9Splash");
    splash[SURFACE_S0] = cfg.GetInt("S0Splash");
    splash[SURFACE_S1] = cfg.GetInt("S1Splash");
    splash[SURFACE_S2] = cfg.GetInt("S2Splash");
    splash[SURFACE_S3] = cfg.GetInt("S3Splash");
    splash[SURFACE_S4] = cfg.GetInt("S4Splash");
    skidmark[SURFACE_R0] = cfg.GetInt("R0Skidmark");
    skidmark[SURFACE_R1] = cfg.GetInt("R1Skidmark");
    skidmark[SURFACE_R2] = cfg.GetInt("R2Skidmark");
    skidmark[SURFACE_R3] = cfg.GetInt("R3Skidmark");
    skidmark[SURFACE_R4] = cfg.GetInt("R4Skidmark");
    skidmark[SURFACE_T0] = cfg.GetInt("T0Skidmark");
    skidmark[SURFACE_T1] = cfg.GetInt("T1Skidmark");
    skidmark[SURFACE_T2] = cfg.GetInt("T2Skidmark");
    skidmark[SURFACE_T3] = cfg.GetInt("T3Skidmark");
    skidmark[SURFACE_T4] = cfg.GetInt("T4Skidmark");
    skidmark[SURFACE_T5] = cfg.GetInt("T5Skidmark");
    skidmark[SURFACE_T6] = cfg.GetInt("T6Skidmark");
    skidmark[SURFACE_T7] = cfg.GetInt("T7Skidmark");
    skidmark[SURFACE_T8] = cfg.GetInt("T8Skidmark");
    skidmark[SURFACE_T9] = cfg.GetInt("T9Skidmark");
    skidmark[SURFACE_S0] = cfg.GetInt("S0Skidmark");
    skidmark[SURFACE_S1] = cfg.GetInt("S1Skidmark");
    skidmark[SURFACE_S2] = cfg.GetInt("S2Skidmark");
    skidmark[SURFACE_S3] = cfg.GetInt("S3Skidmark");
    skidmark[SURFACE_S4] = cfg.GetInt("S4Skidmark");
    effect1[SURFACE_R0] = cfg.GetInt("R0Effect1");
    effect1[SURFACE_R1] = cfg.GetInt("R1Effect1");
    effect1[SURFACE_R2] = cfg.GetInt("R2Effect1");
    effect1[SURFACE_R3] = cfg.GetInt("R3Effect1");
    effect1[SURFACE_R4] = cfg.GetInt("R4Effect1");
    effect1[SURFACE_T0] = cfg.GetInt("T0Effect1");
    effect1[SURFACE_T1] = cfg.GetInt("T1Effect1");
    effect1[SURFACE_T2] = cfg.GetInt("T2Effect1");
    effect1[SURFACE_T3] = cfg.GetInt("T3Effect1");
    effect1[SURFACE_T4] = cfg.GetInt("T4Effect1");
    effect1[SURFACE_T5] = cfg.GetInt("T5Effect1");
    effect1[SURFACE_T6] = cfg.GetInt("T6Effect1");
    effect1[SURFACE_T7] = cfg.GetInt("T7Effect1");
    effect1[SURFACE_T8] = cfg.GetInt("T8Effect1");
    effect1[SURFACE_T9] = cfg.GetInt("T9Effect1");
    effect1[SURFACE_S0] = cfg.GetInt("S0Effect1");
    effect1[SURFACE_S1] = cfg.GetInt("S1Effect1");
    effect1[SURFACE_S2] = cfg.GetInt("S2Effect1");
    effect1[SURFACE_S3] = cfg.GetInt("S3Effect1");
    effect1[SURFACE_S4] = cfg.GetInt("S4Effect1");
    effect2[SURFACE_R0] = cfg.GetInt("R0Effect2");
    effect2[SURFACE_R1] = cfg.GetInt("R1Effect2");
    effect2[SURFACE_R2] = cfg.GetInt("R2Effect2");
    effect2[SURFACE_R3] = cfg.GetInt("R3Effect2");
    effect2[SURFACE_R4] = cfg.GetInt("R4Effect2");
    effect2[SURFACE_T0] = cfg.GetInt("T0Effect2");
    effect2[SURFACE_T1] = cfg.GetInt("T1Effect2");
    effect2[SURFACE_T2] = cfg.GetInt("T2Effect2");
    effect2[SURFACE_T3] = cfg.GetInt("T3Effect2");
    effect2[SURFACE_T4] = cfg.GetInt("T4Effect2");
    effect2[SURFACE_T5] = cfg.GetInt("T5Effect2");
    effect2[SURFACE_T6] = cfg.GetInt("T6Effect2");
    effect2[SURFACE_T7] = cfg.GetInt("T7Effect2");
    effect2[SURFACE_T8] = cfg.GetInt("T8Effect2");
    effect2[SURFACE_T9] = cfg.GetInt("T9Effect2");
    effect2[SURFACE_S0] = cfg.GetInt("S0Effect2");
    effect2[SURFACE_S1] = cfg.GetInt("S1Effect2");
    effect2[SURFACE_S2] = cfg.GetInt("S2Effect2");
    effect2[SURFACE_S3] = cfg.GetInt("S3Effect2");
    effect2[SURFACE_S4] = cfg.GetInt("S4Effect2");
    reset[SURFACE_R0] = cfg.GetInt("R0Reset");
    reset[SURFACE_R1] = cfg.GetInt("R1Reset");
    reset[SURFACE_R2] = cfg.GetInt("R2Reset");
    reset[SURFACE_R3] = cfg.GetInt("R3Reset");
    reset[SURFACE_R4] = cfg.GetInt("R4Reset");
    reset[SURFACE_T0] = cfg.GetInt("T0Reset");
    reset[SURFACE_T1] = cfg.GetInt("T1Reset");
    reset[SURFACE_T2] = cfg.GetInt("T2Reset");
    reset[SURFACE_T3] = cfg.GetInt("T3Reset");
    reset[SURFACE_T4] = cfg.GetInt("T4Reset");
    reset[SURFACE_T5] = cfg.GetInt("T5Reset");
    reset[SURFACE_T6] = cfg.GetInt("T6Reset");
    reset[SURFACE_T7] = cfg.GetInt("T7Reset");
    reset[SURFACE_T8] = cfg.GetInt("T8Reset");
    reset[SURFACE_T9] = cfg.GetInt("T9Reset");
    reset[SURFACE_S0] = cfg.GetInt("S0Reset");
    reset[SURFACE_S1] = cfg.GetInt("S1Reset");
    reset[SURFACE_S2] = cfg.GetInt("S2Reset");
    reset[SURFACE_S3] = cfg.GetInt("S3Reset");
    reset[SURFACE_S4] = cfg.GetInt("S4Reset");
    CopyVector(forceRange[SURFACE_R0], cfg.GetVector2("R0ForceRange"));
    CopyVector(forceRange[SURFACE_R1], cfg.GetVector2("R1ForceRange"));
    CopyVector(forceRange[SURFACE_R2], cfg.GetVector2("R2ForceRange"));
    CopyVector(forceRange[SURFACE_R3], cfg.GetVector2("R3ForceRange"));
    CopyVector(forceRange[SURFACE_R4], cfg.GetVector2("R4ForceRange"));
    CopyVector(forceRange[SURFACE_T0], cfg.GetVector2("T0ForceRange"));
    CopyVector(forceRange[SURFACE_T1], cfg.GetVector2("T1ForceRange"));
    CopyVector(forceRange[SURFACE_T2], cfg.GetVector2("T2ForceRange"));
    CopyVector(forceRange[SURFACE_T3], cfg.GetVector2("T3ForceRange"));
    CopyVector(forceRange[SURFACE_T4], cfg.GetVector2("T4ForceRange"));
    CopyVector(forceRange[SURFACE_T5], cfg.GetVector2("T5ForceRange"));
    CopyVector(forceRange[SURFACE_T6], cfg.GetVector2("T6ForceRange"));
    CopyVector(forceRange[SURFACE_T7], cfg.GetVector2("T7ForceRange"));
    CopyVector(forceRange[SURFACE_T8], cfg.GetVector2("T8ForceRange"));
    CopyVector(forceRange[SURFACE_T9], cfg.GetVector2("T9ForceRange"));
    CopyVector(forceRange[SURFACE_S0], cfg.GetVector2("S0ForceRange"));
    CopyVector(forceRange[SURFACE_S1], cfg.GetVector2("S1ForceRange"));
    CopyVector(forceRange[SURFACE_S2], cfg.GetVector2("S2ForceRange"));
    CopyVector(forceRange[SURFACE_S3], cfg.GetVector2("S3ForceRange"));
    CopyVector(forceRange[SURFACE_S4], cfg.GetVector2("S4ForceRange"));
    surfaceSounds[SURFACE_R0] = cfg.GetString("R0Sound");
    surfaceSounds[SURFACE_R1] = cfg.GetString("R1Sound");
    surfaceSounds[SURFACE_R2] = cfg.GetString("R2Sound");
    surfaceSounds[SURFACE_R3] = cfg.GetString("R3Sound");
    surfaceSounds[SURFACE_R4] = cfg.GetString("R4Sound");
    surfaceSounds[SURFACE_T0] = cfg.GetString("T0Sound");
    surfaceSounds[SURFACE_T1] = cfg.GetString("T1Sound");
    surfaceSounds[SURFACE_T2] = cfg.GetString("T2Sound");
    surfaceSounds[SURFACE_T3] = cfg.GetString("T3Sound");
    surfaceSounds[SURFACE_T4] = cfg.GetString("T4Sound");
    surfaceSounds[SURFACE_T5] = cfg.GetString("T5Sound");
    surfaceSounds[SURFACE_T6] = cfg.GetString("T6Sound");
    surfaceSounds[SURFACE_T7] = cfg.GetString("T7Sound");
    surfaceSounds[SURFACE_T8] = cfg.GetString("T8Sound");
    surfaceSounds[SURFACE_T9] = cfg.GetString("T9Sound");
    cfg.Close();
    char buf[8];
    itoa(stageNumber, buf, 10);
    std::string timesPath(name);
    timesPath += "data/stagetimes";
    timesPath += buf;
    timesPath += ".ini";
    cfg.Define(g_stageTimesKeys, STAGE_TIMES_KEY_COUNT);
    cfg.Load(timesPath.c_str(), true, false, 0);
    int level = g_options.difficulty;
    if (g_race.gameMode == MODE_TIME_TRIAL || g_race.networkGame != 0)
        level = DIFFICULTY_INTERMEDIATE;
    int i;
    if (g_race.ftcRace) {
        switch (level) {
        case DIFFICULTY_NOVICE: commentTimes = cfg.GetVector3("CommentTimesFTCNovice"); break;
        case DIFFICULTY_EXPERT: commentTimes = cfg.GetVector3("CommentTimesFTCExpert"); break;
        default: commentTimes = cfg.GetVector3("CommentTimesFTCIntermediate"); break;
        }
        Vec3 v;
        for (i = 0; i < 10; i++) {
            g_cpuFtcSplitKey[FTC_SPLIT_KEY_DIGIT] = (char)(i + '0');
            // 2026-12-24 (iteration 348): bug fix, the patched name itself (0x4f3bc8, below 0x4f3bd8). A literal "CPUFTCSplit0" / "CPUSplit0" stood here, so the
            // linked program would have read split 0 ten times; match.py and reloccheck.py cannot see it, the text is the same.
            v = cfg.GetVector3(g_cpuFtcSplitKey);
            switch (level) {
            case DIFFICULTY_NOVICE:
                aiBaseTimes[i] = RoundF(v.x * 1000.0f);
                aiTimeSpread[i] = RoundF(v.x * g_cpuGapsNovice * 1000.0f);
                break;
            case DIFFICULTY_EXPERT:
                aiBaseTimes[i] = RoundF(v.z * 1000.0f);
                aiTimeSpread[i] = RoundF(v.z * g_cpuGapsExpert * 1000.0f);
                break;
            default:
                aiBaseTimes[i] = RoundF(v.y * 1000.0f);
                { float time = v.y; time *= g_cpuGapsIntermediate; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            }
        }
    } else {
        switch (level) {
        case DIFFICULTY_NOVICE: commentTimes = cfg.GetVector3("CommentTimesNovice"); break;
        case DIFFICULTY_EXPERT: commentTimes = cfg.GetVector3("CommentTimesExpert"); break;
        default: commentTimes = cfg.GetVector3("CommentTimesIntermediate"); break;
        }
        Vec3 v;
        for (i = 0; i < 10; i++) {
            g_cpuSplitKey[SPLIT_KEY_DIGIT] = (char)(i + '0');
            v = cfg.GetVector3(g_cpuSplitKey);
            switch (level) {
            case DIFFICULTY_NOVICE:
                aiBaseTimes[i] = RoundF(v.x * 1000.0f);
                { float time = v.x; time *= g_cpuGapsNovice; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            case DIFFICULTY_EXPERT:
                aiBaseTimes[i] = RoundF(v.z * 1000.0f);
                { float time = v.z; time *= g_cpuGapsExpert; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            default:
                aiBaseTimes[i] = RoundF(v.y * 1000.0f);
                { float time = v.y; time *= g_cpuGapsIntermediate; aiTimeSpread[i] = RoundF(time * 1000.0f); }
                break;
            }
        }
    }
    cfg.Close();
}

// NONMATCHING: RALLYTROPHY 0x4137c0
// 2026-11-17: sprite int stores via SetI (pins them in source order against the fstp copies; only works for
// pointer-reloaded bases, `this`-based SetI is a no-op and adding many SetI sites changes unrelated codegen): 9 hunks left.
// Round 2: `lp = ptr; if (lp == 0) lp = ""` + loc floats in locals: size 2910, 132 insns. `this`-based SetI via self ptr, tail const order: no effect.
// 2942 vs 2914 bytes; frame is 0x24 larger (original shares stack slots between the ini-scope locals and the
// CarBodyEnv number buffer) and the ring-key array initialisation order differs; flow, calls and strings match
// Tried 2026-10-30 night: msg path c_str in a local, SetV3 forceinline (fld c,b,a order), re-lea loader; 342->314; still 0x24 bigger frame (num[32] not sharing slots with ini-scope arrays: block/hoist/int[8]/volatile pad all failed), key-array init order and EH-state placement differ.
// Re-pass 2026-11-01: 13 variants (num[32] in nested block/top/mid scope, key arrays reordered/resized, skid block, Vector2/3 order, volatile sky, layer decl order): none below 314 insns differ (base); VC6 does not overlap num with the if-scope arrays, frame stays 0x24 larger; too far (724 diff lines) for permute.
// 2026-11-10 (after /YX: built 2878 vs 2914, now 36 bytes short): ring digits via char/int locals or separate stores, path c_str hoisted/removed/hand-written, c_str as `ptr == 0 ? "" : ptr`: no real change. Original keeps the divisor 10 in edi and pushes AssignTmp's npos/0 between the two digit stores; its c_str stores "" first and overwrites when ptr is set.
// 2026-11-13 pass: 251 -> 198 insns differ (2878 -> 2879 bytes): ring digits via t/o char locals, c_str as `lp = ""; if (ptr) lp = ptr` locals (path, layer), Add() `n > 0` (jbe), `if (x != 0) switch`, sprite rect floats via SetF (fld/fstp). Open: fstp/int-store interleave (SetV3, sprites), EH state-store placement, tail register roles.
// 2026-11-16 pass: 198 -> 147 insns differ (2879 -> 2899 bytes): skid is FlareStringInl (both string dtors inline as the original), sprite a addressed through the member (reloaded, as 0x9dc), Load result stored after the skid-state block, FlareStringBase::Add copies into a `char* d = ptr + len` local.
// 2026-12-06 (rung 10, Sonnet): `FlareString msg("Invalid storage file: ")` via a __forceinline const char* ctor (and __forceinline Assign) puts the EH state store after the inlined Assign as in the original: frame/key arrays/first 200 insns now equal; AddLayer's loc floats passed as loc.values[i] directly (no l0/l1/l2 float locals): int pushes like the original. 108 -> 100 diff lines, still 2910 vs 2914. Tried and no gain: ctor-with-TmpString form of skid (plain and xstring-style default-arg allocator), skid in its own block, interleaved plain float stores instead of SetV3 (worse), size/loc as declare-then-assign (worse), Sky* local for AddLayer (much worse). Open: skid's state-7 store is after MissingText2 in the original and its allocator temp byte is read from [esp+0x28] (dead layer slot) not [esp+0x13]; size copy keeps size.x in edi in ours; skid-field int stores interleave with the fstp copies in the original.
// 2026-12-08 (rung 8, /Op check): the original is NOT /Op. It has 10 fstp / 9 fld, all plain copies (GetFloat result, SetV3, sprite rect) with no fstp-temp + mov-int round trips, same counts as the normal build; `#pragma optimize("p", on)` builds 2914 bytes but turns the float copies into fstp [temp]/mov reg pairs (4 fstp / 3 fld) and raises the --norm instruction diff 102 -> 219 lines (the 1267-byte figure was a size-alignment artifact). Pragma not kept.
// 2026-12-09 (rung 2, size gap): size now EXACT (2892 -> 2914), insdiff --norm 66 -> 38, differing 1800 -> 254. Levers: local ConfigCopy2/ConfigCopy3 (inline copy constructor) for the size/loc copies, so the five AddLayer arguments are reloaded from the stack as in the original instead of kept in edi/edx/ecx (a copy ctor on the shared ConfigVector types gets the same code but breaks SnowFall::SnowFall and 0x4a2440); `char num[20]` (any size 17-20 or 5-8 gives the original frame, 32 broke the slot reuse); `FlareString layer(path)` via an inline ctor puts layer's EH state store after the assign. Tried, no gain: float locals for the AddLayer args (fld/fstp pushes), forceinline ini block, layer/rings/glowSize/key-array/i declaration moves, SetV3/plain/interleaved skid stores. Open: skid-field int stores interleave with the fstp copies, sprite fstp/int store order, tail register roles (ecx/edx).
// Merge review 2026-12-09: merged char num[20] and the FlareString(const TmpString&) ctor (2901 bytes, insdiff 66 -> 64). NOT merged: the file-local ConfigCopy2/ConfigCopy3 types with an inline copy ctor (2914 = size, 254 differing, 38 lines) are types invented to steer. Lead: the original's config vector copies behave as if the class had an inline copy ctor, but giving the shared ConfigVector2/3 one breaks SnowFall::SnowFall and FUN_004a2440 (exact): find the original's real type split (ScenePoint for loc is worse: 118).
// 2026-12-13 (iteration 124, rung 3b, ~45 compiles): ring-key digit stores as separate map/size/loc statements (the chained size=loc=map form stored in the wrong order: 1442 -> 1438 differing, insdiff 66 unchanged). Steered variant (scratch/steered_inl2d.cpp, not kept): file-local V2n/V3n with ~dtor and an inline copy ctor from ConfigVector2/3 for size/loc = size EXACT 2914, 250 differing, 40 lines (invented types). Tried, no gain: skid int/V3 store order (first/mid/last/plain, 958-964 first, 908 first: scheduler gives the same or worse), key-array chain permutations, layer/config/path declaration orders, layer.Assign form, rings/glowSize/sky hoisted to function top (slot allocation unchanged), env declared before the skid stores, sprite b 0x68 store position. Open: rings slot is 0x48 in ours vs 0x38 in the original (temps shared at 0x3c/0x40 there), skid fstp/int store interleave, 76c/840 -1 stores hoisted above 714-720, 74c/820 via edx not eax.
// 2026-12-13 (iteration 128, rung 3b, ~66 compiles): lead V2n/V3n re-applied: 2914, 250 differing, 38 lines (kept out: invented types). On top of it, volatile stores as scheduling barriers (lever k) cut it to 204 differing / 34 lines at best (scratch/best_steered_v2n_vol.cpp: volatile 0x730 and 0x820 stores keep 714-720/76c/840 order, volatile sprite-b 0x64 store); skid fstp/int interleave (volatile 964/974/etc, plain interleaved stores: 261+), 0xb kept in edx for 74c/820 (it is hoisted via eax above the skid dtor test) and sprite a's push 0xd4 position (volatile sprite ints: no effect) are still open, as are the env/num slot order (num above the AssignTmp temp in the original; num at function scope: size 2905) and rings/glowSize slots. Env/sprite as ctor-built objects not tried beyond V2n/V3n. Not exact.
// 2026-12-14 (iteration 146, rung 3b, ~40 compiles): size/loc copied field-wise from the GetVector2/3 references (`ConfigVector2 size = { s2.values[0], s2.values[1] }`, plain aggregate init, natural): size now EXACT 2914 (was 2901), differing 1438 -> 250, insdiff --norm 64 -> 38; the AddLayer args are reloaded from the stack as in the original without invented copy-ctor types. Tried, no gain: const-reference/pointer/memcpy/block/declaration-order/reverse-order copies, forceinline Cp2/Cp3 helpers (49 lines), tail store groups in a forceinline helper or permuted (-1 and 0xb stores), skid/sprite int store moves. Open: skid fstp/int interleave and push ebx/lea placement, sprite push 0xd4 and fstp positions, 76c/840 and 74c/820 (0xb in edx) tail scheduling.
// 2026-12-14 (iteration 147, rung 3b, ~120 compiles): tail store-order search (random moves of the 76c/840 -1 and 74c/820 0xb stores among the tail stores, plain independent stores, natural): insdiff --norm 38 -> 32, differing 250 -> 213 (size stays EXACT 2914). Tried, no gain: skid ints/SetF/plain/SetI interleave orders (A-D: 261+), sprite a 70..24 plain/after new b (p1-p4: worse), rc field-wise/3-field/direct/double (much worse), unsigned ~0u -1 stores, 0xb copied from 74c. Open: skid fstp/int interleave and push ebx/lea placement, sprite b push 0xd4 and fstp 0x60-0x68 positions.
// 2026-12-14 (iteration 187, Stage TU, ~2 compiles): re-measured in the merged TU (here since iteration 175): 213 differing, insdiff --norm 86 lines, same as before the merge. Plain skid stores instead of SetV3: 224 (worse, as pre-merge). Left (unchanged by the merge): frame slots (rings [esp+0x38] in the original vs ours 0x48; new-temp/glowSize/size copy 0x3c vs 0x38; num 0x5c vs 0x4c; the original packs rings below the shared temps), skid/sprite fstp/int interleave, tail -1/0xb scheduling.
// 2026-12-15 (iteration 234): Stage member (was SceneSetup::FUN_004137c0 with `Stage& st = *(Stage*)this`; Stage::Stage calls it after its
// "init environment" log line, the StStageRaw::SetTextures view is retired): flares / sky, weather, skid sprite, car environment map.
// 2026-12-17 (iteration 252, ~55 compiles): frame layout now equal to the original: `char num[4]` at function scope (was `char num[20]`
// in its own block) and `FlareString layer(path)` through a FlareString copy constructor (copies path's allocator byte, as the original
// does at [esp+0x28]; include/unk_4137c0.h): 213 -> 183 differing, raw insdiff 94 -> 34 lines (--norm 86 -> 32), every [esp+N] operand and EH frame
// offset equal (ehcheck --nonmatching: same structure, no frame hints). Probes: num[4] in its own block joins the rings slot group
// (2896 B), num[8] joins it too (227), num[8]/[20] at function scope 2905 B; renaming rings/glowSize/size changes nothing (no name tie).
// Tried, no gain (scheduling only): skid colour through a 4-float SetV4 helper with the w = 0 store, typed scene.skidMarkColor
// (955: shares this+0x1a0 with the Live(scene) view), sprite9dc unk60[3]/unk70 as plain stores (183 / 199), b->texture through a
// reference helper (no change), tail stores in the original's emitted order (220) and chained `= -1` / `= 0xb` stores (220-232).
// Open (4 hunks, all scheduling): skid fstp 968/96c/970 placed right after the flds (original interleaves them with the 974/978/984/97c
// int stores; `mov esi,2` and env's `push ebx; lea ecx` come later there), sprite9dc `push 0xd4` before the unk70 stores, b->texture
// store before the first fstp, tail -1 stores 76c/840 and the env.ptr test after the 714..720 stores.
// 2026-12-17 (iteration 254, 4 compiles): NullStr fallbacks (lead from MeshSet::Load): the ring layer name as `layer.c_str()` (the ternary;
// was a one-use lp with an if-form fallback): identical bytes, kept. The error-path pp as a ternary 183 -> 186, as `path.c_str()` in the
// MissingText2 call 1939 (2902 B): the original stores _Nullstr first and overwrites it (the kept default-first form). Still 183.
// 2026-12-17 (iteration 262, ~12 compiles): the throw's message as a real std::string (`std::string msg(...); throw std::logic_error(msg + pp)`,
// no `*(std::string*)&MissingText2(...)` cast): 2867 B / 1971 differing; the real constructor calls assign(s, n) where the original
// expands it (around _Grow / _Eos calls) and the logic_error copy is called out of line. Inline budget: with the function cut after
// the throw the assign expands (and _Eos too), so the code after the throw spends more expansions in ours. Whole function on real
// std::string (dir / path / layer / skid / env, flarePath typed std::string, `"..." + flarePath`, `dir + "SkidMark1.tga"`, `+=`,
// `throw std::logic_error(std::string("Invalid storage file: ") + path.c_str())`, the right-to-left argument order gives the
// original's c_str-before-msg order): 2489 B / 2068, the original's call list except where ours calls and the original expands
// (the throw's assign and logic_error string copy, the `path = "..."` assign, the late `env += ...` appends);
// the same with the SetI / SetF / Bits sprite helpers as plain stores: 3361 B / 2388 (now everything expands, appends included);
// with Sprite's SpriteColor members (SPRITE_EH_LAYOUT, inline operator float*) 2581 B / 2063. Ballast probe (Bal(1) x K at the
// end, not kept): K = 20 gives the original's calls through the throw and the loop (2910 B / 802), the late appends then call
// _Eos where the original expands it. So the original spends about 20 inline expansions after the throw that our sprite / scene
// helpers do not reproduce; the lead is the original's real per-field accessors (Sprite colour members, scene fields), after
// which the real strings can replace the FlareString stand-ins here. Stand-ins kept (183).
// 2026-12-18 (iteration 263, ~95 compiles): 183 -> 63 differing (2914 B), raw insdiff 88 -> 72 lines, call list unchanged. Every
// sprite colour goes through one inline four-float setter (SetColor4, the Sprite::InitDefaults / ParallelShadow::Create shape) and
// the int fields are plain stores, per sprite texture -> ints (0x98, 0x9c, 0x18, 0x1c) -> colours; the two glow sprites (0x6b4 /
// 0x788) get the same sequence (colour 0x60, 0xb8 = -1, 0x18, 0x1c, 0x98, colour 0x70, 0x9c, 0x3c). That fixes the env `push ebx;
// lea ecx` placement, particles a's whole block and the tail store order. Inline budget: these are real expansions too; the 26
// SetI / SetF sites and SetV3 cost more than the 12 setters (the setter with the old SetI sites kept: 2875 B, the logic_error
// string copy becomes an out-of-line copy-ctor call). Not kept: skid colour from a typed scene member (scene.skidMarkColor.x 947,
// an StSceneState float[3] view 1013: VC6 copies x as an int, mov edx), unk60[3] = 0 + SetV3 (70-107), other skid / particles-b
// / glow orders (63-174), the glow sequence through an inline InitGlow(Sprite&) (2920 B / 275), sky->direction through
// Vec3::operator= (only measured with the budget broken). Left (63): skid fstp 968/96c/970 one int store apart (original: two,
// 974 first), particles b's 0x6c (w) store hoisted above 0x98 / 0x9c, the glow constants 0xb / 1 in ecx / edx (original edx / ecx,
// 0xb loaded before the 0x724 stores).
// 2026-12-18 (iteration 264, ~25 compiles): the colour setter is the shared Sprite::SetColor (include/sprite.h; same bytes). With the
// budget spent by the 12 setters, the iteration-262 real-string retry now holds: the throw's message is a real std::string
// (`std::string msg("Invalid storage file: "); throw std::logic_error(msg + pp);`, the MissingText2 cast gone), and the flare block is
// real std::string (flarePath typed std::string in the StSceneState view, `path = "data/global/flares/" + flarePath`, `path = "..."`,
// `std::string layer(path)`, `layer += glow / map`, `layer = path`, pp = path.c_str(); FlarePath and FlareString's Assign / Eos /
// Append / const char* and copy ctors retired): identical bytes, 63, the original's call list (previous lines: commit 26f2d14). Not
// kept: skid / env on std::string too (dir `const std::string&` in stage.h, `skid = dir + "SkidMark1.tga"`, `env += num`): 2911 B /
// 799; with env.append(...) 2913 / 763: the first env append calls _Eos where the original expands it, and every lever that frees
// budget (one setter fewer, Live() as casts, Sprite::SetColor __forceinline) expands the CarBodyEnv temporary's _Tidy (0x742) first
// (2912 / 888, 2936 / 900, 2939 / 916); `=` vs `assign`, `+=` vs `append` at any of the sites: no change. So skid / env stay
// FlareStringInl + MissingText2 for now. Scheduling: particles b colour before the ints, or 0x1c after it: no change (63).
// 2026-12-21 (iteration 286, ~8 compiles, nothing kept: 63): glow constants: `sprite6b4.unk3c = 1;` first in its block gives the
// original's registers (0xb in edx, 1 in ecx) but loads 1 first and stores 0x6f0 before 0x74c (90); unk3c at the other positions of
// sprite6b4 / sprite788 (after the colour 161, 2-4: 90-93, before unk9c 68, sprite788 first 79, both first 161). x87check --sym
// --resolve --locals and relocset: no difference. The texDir cast at the call in Stage::Stage needs include/: stage.h declares the
// parameter as FlareString. Header prototype (scratch copy): `InitEnvironment(const struct StPath& dir)` in stage.h,
// `MissingText2(const struct StPath& prefix, const char* name)` in unk_4137c0.h, `InitEnvironment(texDir)` and this definition
// on `const StPath&`: all 42 functions of this file (relocation counts too) and the 110 of the twelve other stage.h TUs identical
// (NOTES iteration 286). A real std::string parameter needs texDir, i.e. Stage::name, as std::string (iteration 262: ~Stage breaks).
// 2026-12-21 (iteration 286): parameter was `const FlareString& dir` (commit b870862); StPath is the caller's texDir type.
// 2026-12-22 (iteration 297, ~13 compiles, nothing kept: 63): all three hunks are scheduling / register ties, so the window lever
// (iteration 296) and the paren count tie (StageGrid::Build) were probed: `path.assign(..)`, `layer.append(glow)`, `layer.assign(path)`,
// `layer.append(map)`, the sky direction through a `Vec3&`, the skid Load through the written-out loader cast, the snow case without
// its break: 63 each; 1-3 paren pairs around a colour argument: 63 (no float arithmetic in the function, so no paren count);
// `ConfigVector2 size = { (s2.values[0]), (s2.values[1]) }` copies through fld / fstp (86); the switch without its `weather != 0`
// guard 1310, digits as `'0' + i / 10` 1607 (code changes). Observation: the skid hunk and the particles-b hunk are the same
// w-store question in opposite directions (the original hoists unk70.w 0x984 above y / z, ours hoists b->unk60.w 0x6c above
// unk98..unk1c).
// 2026-12-22 (iteration 305, scheduler replay, not kept, still 63): particles b's unk70 as four plain stores alone gives 44: with SetColor on both of b's
// arrays unk60[i] and unk70[i] count as the same c[i], so b+0x6c gets an edge to b+0x7c, one more level of height, and is hoisted above 0x98 / 0x9c.
// Every consistent choice is worse (insdiff lines, base 30: b 34, all pointers' unk70 44, non-zero colours 46, all unk60 667, all 982), so the original's
// colour setter probably has another form. Also open: the skid w stores (hoisted in the original), the glow constants 0xb / 1 (1 coloured first).
// 2026-12-22 (iteration 306, ~55 header variants of Sprite::SetColor, none kept: 63): every setter that writes through a pointer
// or reference to the colour (float*, float(&)[4], a four-float struct with a Set member, fields r g b a, sub-setters) compiles to
// the same 63; the alias key is the offset inside the pointee. A Sprite member per colour (this->unk60[3]) removes all the edges
// (238: the skid block needs them). Constructor / temporary forms are not inlined away (1990-2434), const float& arguments 163,
// other store orders in the setter 94-1116 (r, g, b, a is right). Scheduler model: no grouping of same-offset edges gives the
// original's skid order (974, 968, 978, 984, 96c, ...), so there are edges or nodes there that this source does not produce.
// 2026-12-23 (iteration 316, nothing kept: 63): traced first (hooks 10725b42, 107330fd). The constant webs -1 (eax), 0xb (ecx), 1 (edx) all
// have priority 18 (9 webs in the tail block x 2 references) and second key 0; a full tie is coloured in the order of first use. No third
// reference of 1 exists (same instruction set as the original), so 1 must be USED before 0xb. All 3360 orders of the glow fields with
// -1, 1, 0xb first used in that sequence (same order in both sprites): registers as the original, best 24 differing lines against 30 but
// 105 differing bytes against 63 (e.g. both `unk98 = 0xb` after `unk3c = 1`: the 0xb stores then come after the stores of 1). Not kept.
// 2026-12-23 (iteration 325, 15 variants, nothing kept: 63): the colours as three floats plus a separate alpha (alpha after or before, float* or Vec3&) or alpha first inside
// the setter, for all colours, only unk60 or only unk70: 32 to 50 differing lines against 30 (closest: rgb then alpha for unk60, 32, which puts particles b's 0x6c in place but
// moves the skid's 0x974 and the glow sprites' 0x720).
// 2026-12-23 (iteration 329, 55 variants): 63 -> 27: the second particle sprite through sprite9e0 instead of a local. Open, both traced:
// (1) Skid colour. Replaying the scheduler without the three x87 copy entries (op 162) of the colour arguments gives exactly the original's
// order (974 968 978 984 96c 97c esi 970 980). The entries come from forwarding a parameter with one definition and one use. scene.skidMarkColor
// loads y and z without them, but x becomes an int copy unless another store stands between its load and its store. A setter that writes alpha
// first, for unk60 of the skid only, gives the original's bytes here (12 differing lines left, all from (2)); used for both particle sprites too it
// moves sprite9dc's 0x6c. Not kept: one use, and the function is not exact.
// (2) Registers of 0xb / 1. This corrects iteration 316: a full tie goes to the highest web NUMBER, not to the first use. The numbers are reused
// from freed webs, last in first out. Condition: number(-1) > number(1) > number(0xb); ours are 96, 60, 95 (-1, 1, 0xb). They depend on the webs
// of the code before, not on the order of the glow fields. 20 neutral spellings upstream shift all three but never swap the last two.
// 2026-12-23 (iteration 330, 48 variants): 27 -> 18 (18 raw lines, 22 before). skid and env are real std::string (`skid = dir + "SkidMark1.tga"`,
// `env += num`; FlareStringInl / MissingText2 before, which iteration 264 could not replace), the skid colour is read from scene.skidMarkColor, weather and
// the flare path are read from StageScene, and every unk60 goes through SetTint. Previous lines: commit 5ddc1e21. With Sprite::SetColor for the
// skid the real strings give 82 raw lines. LEAD: SetTint for the skid's unk60 only: 12 raw lines, all from the 0xb / 1 registers; the other four
// unk60 have alpha last in the original (0x6c, 0x720, 0x7f4: the other 6 lines).
// Registers of 0xb / 1, replayed from the trace (all 304 new / free events right): the trio takes its numbers in the order -1, 0xb, 1 from one batch
// of webs freed together, highest first, so 1 gets the lowest. The original's 1 > 0xb needs that batch to END at 0xb, so that 1 takes the top of the batch
// freed before. No single added or removed web does that; the smallest changes found need three. Field orders and locals cannot do it.
// 2026-12-23 (iteration 330, merge review): 27 -> 6. Merged: SetTint for the skid's unk60 only (the LEAD above), not for all five. The original stores alpha
// first there and last at the other four, so this is the order its instructions show. Four plain assignments in that order give 150 raw lines.
// 2026-12-23 (iteration 331, 443 forms, nothing kept: 6): the trio's web numbers are 103, 102, 99 (-1, 0xb, 1; traced). Sixteen neutral forms before the glow
// block (named or inlined results, member or local sky, a digits pointer, a reference to the skid colour, locals for the effects and textures) give the
// same bytes one by one; 14 traced: each moves all three numbers together or not at all. 384 random mixes of the 14: 12 raw lines (as now), 72 or 130.
// The other 43 forms tried singly (field and declaration order, references, loader as a local) are 14 to 607.
// 2026-12-23 (iteration 333, 22 compiles, code unchanged: 6): traced: the tail block's pieces of the constants -1 / 0xb / 1 tie (priority 18) and get their web numbers in
// the order of first use in the block (103 / 102 / 97); the original needs 1 used before 0xb. sprite6b4.unk3c = 1 before unk98 = 0xb gives the original's registers but moves
// the load of 1 and the 0x6f0 store up (6 raw lines, now 12). Sprite's int fields as unsigned / long: same bytes. Glow helper, Sprite& and loop: 80 raw lines or more.
// 2026-12-23 (iteration 335, 24 forms, code unchanged: 6), traced (scheduler graph and web numbers). (1) Order: every int store of the two glow sprites has one successor (the
// branch) and priority 3072, so they are issued in source order: 0x18, 0x1c, 0x98, 0x9c, 0x3c is the original's source order, and 1 is first used after 0xb. The earlier lead
// (1 used first) is closed. (2) Registers: the numbers of -1 / 0xb / 1 (103 / 102 / 97) come from the webs freed by the second region split (rings, 10, -1, _Nullstr, 1, &texCache).
// Replayed (a model, not compiled): 1 to 15 extra webs made with the locals and freed before that split or after the block, or 1 to 6 neighbouring webs or any one symbol removed, never
// give 1 a number between the other two. Two of those six not split there would, and so would some sets of 2 or more webs freed there. No source for either found.
// Setters for the ints (blend pair, 0x98 / 0x9c, depth = 1, all five) shift the inline budget: 108 to 630 lines (now 12); chained 0x3c / 0x98: 24.
// 2026-12-24 (iteration 336, still 6), traced and replayed. The third region split pops -1 / 0xb / 1 as the 4th, 5th and 6th of the seven web numbers that the second split
// freed; a batch is popped in descending order, so 1 always gets the lowest, whatever the numbers are (64 file symbol counts moved the numbers, never the order).
// The original's order needs 0xb on the LOWEST number of that batch. The smallest way found: `rings` has no register web (it lives in memory) and the web of 10 reuses a low
// number (23). Checked with a diagnostic (the address of `rings` stored in a global, 20 or 33 file typedefs, chained digit stores): -1 / 0xb / 1 = 97 / 23 / 36 and the
// original's registers. No natural source for it found: `rings` through an inlined int& or int*, a const int&, an array of one, long, declared outside, while / break loops: a web.
// Neutral: the real type TextureCacheState for the loader.
// 2026-12-24 (iteration 336, follow-up, still 6): inline budget computed (inlsim.py): with these 55 inline sites the original's calls need a body of 1943 to 1973 nodes; this one has
// 1945, so `glow`, `map`, `msg`, `pp` and `sk` could go (before the direct digits the body was too small: _Eos of `env += num` became a call). The skid colour through
// Sprite::SetColor gives another store order also inside its window (1967 to 1997). One helper for both glow sprites: 20 raw lines, one for both particle sprites: 32, both with
// the original's calls. None of 24 mixes of string and glow forms changes the six webs of the second split, so 0xb and 1 keep the wrong registers.
// 2026-12-24 (iteration 337, code unchanged): second witness. The 1.00 build has this function at 0x411f00 (2911 bytes; tools/v100.py did not find it). It differs from 1.01 only in
// three places: Config::Load takes two arguments, RainEffect is 0x5c bytes, and the first append of env calls _Eos instead of expanding it. The ring loop, the limit in memory and
// edx = 0xb / ecx = 1 are the same. This text with the two-argument Load gives the 1.00 code too, except for the same 6 bytes (0xb / 1). Inline budget: that text has 1941 nodes, this
// one 1945, and the _Eos call flips between 1942 and 1943 (inlsim.py), so with the same 55 inline sites the original has 1943 to 1946 nodes here: a filter for new spellings.
// 2026-12-24 (iteration 338, code unchanged: 6). CORRECTION to iteration 336, whose "`rings` lives in memory" is not the original's cause. Its slot [esp+0x38] is shared with the throw's const char*
// temporary. Compiled: a `rings` whose address is taken (dead `if (0) f(&rings)`) gets a slot of its own ([esp+0x58]) and other slots move; in a block of its own the frame is 8 bytes smaller;
// volatile is compared in memory (`cmp esi,[esp+0x38]`); in a struct with the glow or ring size 393 lines or more. None of these is the original.
// The condition, counted again: the third split leaves seven numbers, taken from the top (39, 113, 109, 100, 99, 97, 23); -1 / 0xb / 1 get the 4th to 6th. The original needs 0xb on the last one:
// two numbers fewer, or two more pieces taken before -1. The 33 forms traced here with otherwise equal code all keep seven and three (loader through a local or an inline getter, `rings` as
// a class, union, const or reference, do-while, sky / size / digit locals). The loop or one ring in an inline helper with Stage* changes both counts, but also the frame (379 / 275 lines).
// 2026-12-24 (iteration 340, still 6): real types (SetTint and the ConfigVector copies stay). The loader is Stage::texCache with its real type (TextureLoader is a typedef of TextureCacheState), the scene fields are
// StageScene's own members (particleColor, lensFlare, lensFlareSettings; the StSceneState view, FlareRect and Live() are retired) and the ring digits are a const table (kDigits).
// These forms alone are too small for VC6's inline budget (1930 nodes): the original needs two more call sites (one before the strings, one between env's last append and its
// c_str) and 1943 to 1946 nodes, which the getters HasLensFlare, GetWeatherEffect and GetParticleColor give (1946). With the two-argument Config::Load of 1.00 the same text has
// 1942 nodes and gives the 1.00 code (0x411f00) except for the same registers of 0xb / 1 and the size of RainEffect: _Eos is a call there, as in the original.
// Open: the web numbers (traced: seven freed, three pieces before -1, as in iteration 338). The real types and the other forms traced here with equal code keep seven and three.
// With a copy constructor in the config vectors the loop is the same code, but 69 nodes are missing. `num` as a local of an inlined append helper: frame 4 bytes smaller.
// `for (n < 1)` over sprites908 (a real array of one: Stage::Stage builds it with the vector iterator) is removed by the compiler but leaves block borders: 48 lines or more.
// The skid colour through (const Vec3&, float) copies ints: 30 lines.
// 2026-12-24 (iteration 342, code unchanged: 6), traced with the inline budget forced (analysis/leads/initenvironment_342_model/), so a form is judged by its code alone:
// (1) With Config::GetVector3 returning the real Vec3 (`Vec3 loc = config.GetVector3(locKey);`, one more inline call, its copy constructor) the function needs none of the three getters
// (HasLensFlare, GetWeatherEffect, GetParticleColor): 1895 nodes, inside the 1893 to 1896 that both builds need. Same 6 bytes. Lead: initenvironment_342_config_vec3.patch;
// not merged: three other functions flip (LoadConfig, SetupDlgProc, operator+ 0x408fd0). `ConfigVector2 size = config.GetVector2(..)` needs a copy constructor too, but is then about 45 nodes short.
// (2) The registers: the split when `i` gets esi always frees 10, -1, _Nullstr, 1, &texCache and `rings` (plus one dead piece of `rings`); 1 takes the number just below 0xb's from that batch. By
// the number rules (worked out by hand, not compiled) the original's order follows if the piece of `rings` made by the first split dies at once (fewer than 2 references; here it has 3). In all 33 traced forms
// with otherwise equal code `rings` is still in that batch.
// (3) Ruled out with the budget forced: digit, texture cache and local-variable forms and 26 mixes (6 bytes at best); one glow helper 20 lines, a blend pair setter 28; the skid block as a loop over
// sprites908 48 (its block border moves the Load call and the skid stores); the ring loop or one ring in an inline helper (no size gives the original's calls); region numbering as in functions of 100 blocks: 146.
// 2026-12-24 (iteration 344, still 6): (1) above is merged: Config::GetVector2 / GetVector3 return Vec2 / Vec3 and the three getters are gone. operator+, SetupDlgProc and LoadConfig are exact.
// 2026-12-24 (iteration 344, code unchanged): the 6 bytes do not depend on the amount of code in front (the wrap of temporaries' numbers at 1024, NOTES 344): 0 to 1016 more temporaries and
// 0 to 129 more own symbols, with the node count held, give the same 6 bytes. Only the number of webs freed by the second split counts, as in (2).
// 2026-12-24 (iteration 345, code unchanged: 6): the body was written again from the machine code of both builds without looking at this text; it came out as the same function (same 6 bytes with the
// inline budget forced). Diagnosis with a patched compiler, no source form known: with this text, changing the priority of one web gives the original only if 0xb's last web drops below 18.
// LEAD: `surfaceId = -1` of the two glow sprites after materialSources (or after flags) is 57 (68) bytes off, but then the original comes out exactly when the constant 2 gets priority 60 or 65
// instead of 69, or the new Sky pointer 72 instead of 66 (two webs that compete at 69 / 66). So look for a form with that order that takes 4 off the 2 or adds 6 to the pointer; about 25 forms tried.
// 2026-12-24 (iteration 348, about 100 forms, code unchanged: 6), traced with the inline budget forced. surfaceId = -1 directly behind materialSources, or behind the ambient colour, gives the original
// byte for byte as soon as the web of the new Sky is coloured before the web of the constant 2 (diagnosis: a patched priority, 72 for 66); surfaceId first never does. The flare sprites of
// Car::LoadTextures (exact) set surfaceId behind materialSources too, but behind the flags and the emissive colour: that order leaves 9 bytes here. Priorities: 2 = 69 = 133 - 64, Sky = 66 = 74 - 8;
// a block adds (webs in it) x (weights), a block the web only passes through takes its number of webs off. Enough, by that rule (not compiled): one more web in the block of `sky->direction` (74), or three
// more in the blocks between the skid sprite and the second particle sprite. A texture kept in a local is such a web: carEnvTex 68 (one step), the skid texture 70 (wrong way). Not a web: Sky or its
// direction through a local, reference, chained assignment or inline setter, rings copied to a second local, const rings. Lead: analysis/leads/initenvironment_348_surfaceid_after_sources.patch.
// 2026-12-24 (iteration 348, second part, 57 more forms, nearly all on that lead, code unchanged: 6). The rule holds: with the flare folder's name in a pointer variable the block of `sky->direction` gets one more web, Sky
// is 74 and -1 / 1 / 0xb take eax / ecx / edx as in the original; but the pointer is then loaded from memory (306 lines), which the original does not do. The same code with other priorities came only from
// carEnvTex through an inline setter or a named texture (2 = 68, two short). All else with equal code keeps 69 / 66: one shared texture cache reference or pointer at all uses, inline members of Sky
// (reference, chained, accessor), five forms of Vec3::operator=, the folder as array or local, path.assign, long rings, `i` declared outside, wrappers of GetInt, Load and `new`, one-trip loops.
// 2026-12-25 (iteration 355, code unchanged: 6): class changes on the lead of iteration 348, about 75 forms and some 440 pairs of them, inline budget forced: colour members with constructor / destructor,
// member or reference setters, setters and getters of Stage, StageScene, Sky, Sprite and Vec3, inline Load and SetBase wrappers. None reaches Sky >= 2 (a tie is enough: Sky wins it); with equal code
// the best is 68 / 66, from a Stage setter for carEnvTex alone. As far as traced, a setter's parameter adds a web only where it takes the result of Load, and only the Load of carEnvTex lies in the blocks that count for 2.
// Why Sky is 66 and not 70: in a function of fewer than 100 blocks c2 (0x107223d5) walks each web from its first definition; the null path of `new Sky` is a second definition that joins a region
// already walked, so its piece is always split off and does not count. With the rule for 100 blocks or more it counts (70), but the code of this source is then 2087 bytes off (patched compiler), so the original very likely had fewer than 100 blocks too.
// The ring keys' digits. 2026-12-24 (iteration 340): a const table: 0x4e13b8 lies in .rdata among this file's float constants, while the string literals (also the other files'
// "0123456789") lie in .data.
static const char kDigits[] = "0123456789";

void Stage::InitEnvironment(const std::string& dir)
{
#if 0 // 2026-12-15 (iteration 234): `this` is the Stage
    Stage& st = *(Stage*)this;                         // SceneSetup is Stage's own setup step (raw-offset view per iteration 175)
#endif
    // 2026-12-18 (iteration 264): path, layer and the throw message are real std::string (were FlareString stand-ins; commit 26f2d14).
    if (scene.lensFlare) {
        char mapKey[10] = "Ring00Map";
        char sizeKey[20] = "Ring00SizeSharpness";
        char locKey[18] = "Ring00ScaleLocRot";
        std::string path;
        path = "data/global/flares/" + scene.lensFlareSettings;
        Config config;
        config.Define(FlareKeys, 0x33);
        if (!config.Load(path.c_str(), true, false, 0)) {
            // 2026-12-24 (iteration 336): without the locals pp and msg. Previous lines: commit 8f43c1f6.
            throw std::runtime_error(std::string("Invalid storage file: ") + path.c_str());
        }
        // 2026-12-24 (iteration 336): the Sky through the member, without a local. Previous lines: commit 8f43c1f6.
        this->sky = new Sky;
        this->sky->direction = sunPosition;
        int rings = config.GetInt("NumberOfRings");
        path = "data/global/flares/";
        // 2026-12-17 (iteration 252): was `FlareString layer(*(TmpString*)&path);` (default allocator temp at [esp+0x13]); the original
        // copies path's allocator byte ([esp+0x28] = path) before Tidy(false) + assign: std::string's copy constructor.
        std::string layer(path);
        // 2026-12-24 (iteration 336): without the locals glow, and map in the loop. Previous lines: commit 8f43c1f6.
        const char* glowMap = config.GetString("GlowMap");
        layer += glowMap;
        float glowSize = config.GetFloat("GlowSize");
        this->sky->SetBase(layer.c_str(), &texCache, glowSize);
        for (int i = 0; i < rings; i++) {
            // 2026-12-24 (iteration 336): the digits written straight into each key (the spelling of src/unk_441370.cpp and src/unk_445e80.cpp),
            // without locals. Previous lines: commit 8f43c1f6.
            mapKey[4] = kDigits[i / 10];
            mapKey[5] = kDigits[i % 10];
            sizeKey[4] = kDigits[i / 10];
            sizeKey[5] = kDigits[i % 10];
            locKey[4] = kDigits[i / 10];
            locKey[5] = kDigits[i % 10];
            layer = path;
            const char* map = config.GetString(mapKey);
            layer += map;
            Vec2 size = config.GetVector2(sizeKey);
            Vec3 loc = config.GetVector3(locKey);
            // 2026-12-17 (iteration 254): was `const char* lp = layer.ptr; if (lp == 0) lp = NullStr::Get();` passed as lp; layer.c_str() (the
            // ternary) gives identical bytes. The pp fallback above stays in its default-first form (ternary 186, path.c_str() 1939 differing).
            this->sky->AddLayer(layer.c_str(), &texCache, size.x, size.y, loc.x, loc.y, loc.z);
        }
    }
    if (scene.weatherEffect != WEATHER_NONE) switch (scene.weatherEffect) {
    case WEATHER_RAIN:
        weatherEffect = new RainEffect(&texCache, 0x400, 0x200);
        break;
    case WEATHER_SNOW:
        weatherEffect = new SnowFall(&texCache, 0x1000);
        break;
    }
    std::string skid;
    skid = dir + "SkidMark1.tga";
    // 2026-12-18 (iteration 263): the sprite blocks below (skid, particles a / b, the two glow sprites) are written per sprite as
    // texture, int fields, then each colour through SetColor4; they were per-field SetI / SetF / SetV3 / Bits stores in a
    // search-derived order (see src/unk_40c790.cpp at commit 0795377, lines 1905-2005 of that version): 183 -> 63 differing.
    // 2026-12-24 (iteration 336): without the locals sk. Previous lines: commit 8f43c1f6.
    skidSprites[0].texture = texCache.Load(skid.c_str(), 0x40);
    skidSprites[0].alphaOp = 4;
    skidSprites[0].materialSources = 0xd;
    skidSprites[0].flags = 2;
    skidSprites[0].srcBlend = 5;
    skidSprites[0].destBlend = 6;
    SetTint(skidSprites[0].emissive, scene.skidMarkColor.x, scene.skidMarkColor.y, scene.skidMarkColor.z, 0);
    Sprite::SetColor(skidSprites[0].ambient, 0, 0, 0, 0);
    Sprite::SetColor(skidSprites[0].specular, 0, 0, 0, 0);
    Sprite::SetColor(skidSprites[0].diffuse, 0, 0, 0, 1.0f);
    skidSprites[0].zBias = 0xf;

    std::string env;
    env = dir + "CarBodyEnv";
#if 0 // 2026-12-17 (iteration 252): num in its own block, 20 bytes (shared the msg/loc slot group, so the CarBodyEnv temporary
      // went to the layer slot and the rings / statement-temporary slot groups swapped)
    {
        char num[20];
        _itoa(stageCount, num, 10);
        env.Add(num);
    }
#endif
    // 2026-12-17 (iteration 252): the original's frame has a 4-byte slot of its own for num ([esp+0x5c], between the msg/loc
    // group and layer): a 4-byte buffer at function scope (a block-local one joins another slot group).
    char num[4];
    _itoa(stageNumber, num, 10);
    env += num;
    env += ".tga";
    carEnvTex = texCache.Load(env.c_str(), 0x40);
    env = name;
    env += "textures/particles.tga";
    SceneColor rc = scene.particleColor;
    // 2026-12-24 (iteration 344): sprite9dc / sprite9e0 are an array (dirt, smoke). With Vec2 `size` copy-constructed the inline budget needs 1915 to 1918 nodes for both builds:
    // the array gives 38 more, the names of the two maps above 10 (1916). Previous lines: commit dcdc8784.
    particleSprites[0] = new Sprite;
    particleSprites[0]->texture = texCache.Load(env.c_str(), 0x40);
    particleSprites[0]->materialSources = 0xd;
    particleSprites[0]->flags = 2;
    particleSprites[0]->srcBlend = 5;
    particleSprites[0]->destBlend = 2;
    Sprite::SetColor(particleSprites[0]->emissive, rc.v[0], rc.v[1], rc.v[2], 0);
    Sprite::SetColor(particleSprites[0]->ambient, 0, 0, 0, 0);
    particleSprites[0]->alphaOp = 4;
    // 2026-12-23 (iteration 329): the second particle sprite is written through the member like sprite9dc (was a local `Sprite* b`). Previous
    // lines: commit d1a538c5.
    particleSprites[1] = new Sprite;
    particleSprites[1]->texture = particleSprites[0]->texture;
    particleSprites[1]->materialSources = 0xd;
    particleSprites[1]->flags = 2;
    particleSprites[1]->srcBlend = 5;
    particleSprites[1]->destBlend = 6;
    Sprite::SetColor(particleSprites[1]->emissive, rc.v[0], rc.v[1], rc.v[2], 0);
    Sprite::SetColor(particleSprites[1]->ambient, 0, 0, 0, 0);
    particleSprites[1]->alphaOp = 4;
    Sprite::SetColor(cityGlowSprite.emissive, 0, 0, 0, 0);
    cityGlowSprite.surfaceId = -1;
    cityGlowSprite.srcBlend = 2;
    cityGlowSprite.destBlend = 2;
    cityGlowSprite.materialSources = 0xb;
    Sprite::SetColor(cityGlowSprite.ambient, 0, 0, 0, 0);
    cityGlowSprite.flags = 2;
    cityGlowSprite.fogColorMode = 1;
    Sprite::SetColor(cityFlareSprite.emissive, 0, 0, 0, 0);
    cityFlareSprite.surfaceId = -1;
    cityFlareSprite.srcBlend = 2;
    cityFlareSprite.destBlend = 2;
    cityFlareSprite.materialSources = 0xb;
    Sprite::SetColor(cityFlareSprite.ambient, 0, 0, 0, 0);
    cityFlareSprite.flags = 2;
    cityFlareSprite.fogColorMode = 1;
}

// The key tables of LoadConfig (0x4f3198, 0x4f3a80).
ConfigKey g_stageIniKeys[285] = {   // 0x4f3198
    { "AnimalSpeed", CONFIG_VECTOR2 },
    { "AnimalAnimationSpeed", CONFIG_FLOAT },
    { "AnimalPropability", CONFIG_FLOAT },
    { "AnimalActivateDistance", CONFIG_FLOAT },
    { "AnimalScareDistance", CONFIG_FLOAT },
    { "FlareAlphaScale", CONFIG_FLOAT },
    { "LensFlare", CONFIG_INT },
    { "LensFlareSettings", CONFIG_STRING },
    { "WeatherEffect", CONFIG_INT },
    { "FogMode", CONFIG_INT },
    { "FogColor", CONFIG_VECTOR3 },
    { "FogRange", CONFIG_VECTOR2 },
    { "FogDensity", CONFIG_FLOAT },
    { "DriveLightIntensity", CONFIG_FLOAT },
    { "AmbientColor", CONFIG_VECTOR3 },
    { "SunColorStatic", CONFIG_VECTOR3 },
    { "SunColorDynamic", CONFIG_VECTOR3 },
    { "ShadowRange", CONFIG_VECTOR2 },
    { "ShadowScale", CONFIG_VECTOR2 },
    { "ParticleColor", CONFIG_VECTOR4 },
    { "SkidMarkColor", CONFIG_VECTOR3 },
    { "InteriorWindowColor", CONFIG_VECTOR4 },
    { "SplashRate1", CONFIG_FLOAT },
    { "SplashRate2", CONFIG_FLOAT },
    { "SplashRate3", CONFIG_FLOAT },
    { "SplashRate4", CONFIG_FLOAT },
    { "SplashColor1", CONFIG_VECTOR4 },
    { "SplashColor2", CONFIG_VECTOR4 },
    { "SplashColor3", CONFIG_VECTOR4 },
    { "SplashColor4", CONFIG_VECTOR4 },
    { "R0Dynamics", CONFIG_INT },
    { "R0Elasticity", CONFIG_FLOAT },
    { "R0BodyFriction", CONFIG_FLOAT },
    { "R0Roughness", CONFIG_FLOAT },
    { "R0Sparks", CONFIG_INT },
    { "R0Splash", CONFIG_INT },
    { "R0Skidmark", CONFIG_INT },
    { "R0Effect1", CONFIG_INT },
    { "R0Effect2", CONFIG_INT },
    { "R0Damage", CONFIG_FLOAT },
    { "R0Reset", CONFIG_INT },
    { "R0ForceRange", CONFIG_VECTOR2 },
    { "R1Dynamics", CONFIG_INT },
    { "R1Elasticity", CONFIG_FLOAT },
    { "R1BodyFriction", CONFIG_FLOAT },
    { "R1Roughness", CONFIG_FLOAT },
    { "R1Sparks", CONFIG_INT },
    { "R1Splash", CONFIG_INT },
    { "R1Skidmark", CONFIG_INT },
    { "R1Effect1", CONFIG_INT },
    { "R1Effect2", CONFIG_INT },
    { "R1Damage", CONFIG_FLOAT },
    { "R1Reset", CONFIG_INT },
    { "R1ForceRange", CONFIG_VECTOR2 },
    { "R2Dynamics", CONFIG_INT },
    { "R2Elasticity", CONFIG_FLOAT },
    { "R2BodyFriction", CONFIG_FLOAT },
    { "R2Roughness", CONFIG_FLOAT },
    { "R2Sparks", CONFIG_INT },
    { "R2Splash", CONFIG_INT },
    { "R2Skidmark", CONFIG_INT },
    { "R2Effect1", CONFIG_INT },
    { "R2Effect2", CONFIG_INT },
    { "R2Damage", CONFIG_FLOAT },
    { "R2Reset", CONFIG_INT },
    { "R2ForceRange", CONFIG_VECTOR2 },
    { "R3Dynamics", CONFIG_INT },
    { "R3Elasticity", CONFIG_FLOAT },
    { "R3BodyFriction", CONFIG_FLOAT },
    { "R3Roughness", CONFIG_FLOAT },
    { "R3Sparks", CONFIG_INT },
    { "R3Splash", CONFIG_INT },
    { "R3Skidmark", CONFIG_INT },
    { "R3Effect1", CONFIG_INT },
    { "R3Effect2", CONFIG_INT },
    { "R3Damage", CONFIG_FLOAT },
    { "R3Reset", CONFIG_INT },
    { "R3ForceRange", CONFIG_VECTOR2 },
    { "R4Dynamics", CONFIG_INT },
    { "R4Elasticity", CONFIG_FLOAT },
    { "R4BodyFriction", CONFIG_FLOAT },
    { "R4Roughness", CONFIG_FLOAT },
    { "R4Sparks", CONFIG_INT },
    { "R4Splash", CONFIG_INT },
    { "R4Skidmark", CONFIG_INT },
    { "R4Effect1", CONFIG_INT },
    { "R4Effect2", CONFIG_INT },
    { "R4Damage", CONFIG_FLOAT },
    { "R4Reset", CONFIG_INT },
    { "R4ForceRange", CONFIG_VECTOR2 },
    { "T0Dynamics", CONFIG_INT },
    { "T0Elasticity", CONFIG_FLOAT },
    { "T0BodyFriction", CONFIG_FLOAT },
    { "T0Roughness", CONFIG_FLOAT },
    { "T0Sparks", CONFIG_INT },
    { "T0Splash", CONFIG_INT },
    { "T0Skidmark", CONFIG_INT },
    { "T0Effect1", CONFIG_INT },
    { "T0Effect2", CONFIG_INT },
    { "T0Damage", CONFIG_FLOAT },
    { "T0Reset", CONFIG_INT },
    { "T0ForceRange", CONFIG_VECTOR2 },
    { "T1Dynamics", CONFIG_INT },
    { "T1Elasticity", CONFIG_FLOAT },
    { "T1BodyFriction", CONFIG_FLOAT },
    { "T1Roughness", CONFIG_FLOAT },
    { "T1Sparks", CONFIG_INT },
    { "T1Splash", CONFIG_INT },
    { "T1Skidmark", CONFIG_INT },
    { "T1Effect1", CONFIG_INT },
    { "T1Effect2", CONFIG_INT },
    { "T1Damage", CONFIG_FLOAT },
    { "T1Reset", CONFIG_INT },
    { "T1ForceRange", CONFIG_VECTOR2 },
    { "T2Dynamics", CONFIG_INT },
    { "T2Elasticity", CONFIG_FLOAT },
    { "T2BodyFriction", CONFIG_FLOAT },
    { "T2Roughness", CONFIG_FLOAT },
    { "T2Sparks", CONFIG_INT },
    { "T2Splash", CONFIG_INT },
    { "T2Skidmark", CONFIG_INT },
    { "T2Effect1", CONFIG_INT },
    { "T2Effect2", CONFIG_INT },
    { "T2Damage", CONFIG_FLOAT },
    { "T2Reset", CONFIG_INT },
    { "T2ForceRange", CONFIG_VECTOR2 },
    { "T3Dynamics", CONFIG_INT },
    { "T3Elasticity", CONFIG_FLOAT },
    { "T3BodyFriction", CONFIG_FLOAT },
    { "T3Roughness", CONFIG_FLOAT },
    { "T3Sparks", CONFIG_INT },
    { "T3Splash", CONFIG_INT },
    { "T3Skidmark", CONFIG_INT },
    { "T3Effect1", CONFIG_INT },
    { "T3Effect2", CONFIG_INT },
    { "T3Damage", CONFIG_FLOAT },
    { "T3Reset", CONFIG_INT },
    { "T3ForceRange", CONFIG_VECTOR2 },
    { "T4Dynamics", CONFIG_INT },
    { "T4Elasticity", CONFIG_FLOAT },
    { "T4BodyFriction", CONFIG_FLOAT },
    { "T4Roughness", CONFIG_FLOAT },
    { "T4Sparks", CONFIG_INT },
    { "T4Splash", CONFIG_INT },
    { "T4Skidmark", CONFIG_INT },
    { "T4Effect1", CONFIG_INT },
    { "T4Effect2", CONFIG_INT },
    { "T4Damage", CONFIG_FLOAT },
    { "T4Reset", CONFIG_INT },
    { "T4ForceRange", CONFIG_VECTOR2 },
    { "T5Dynamics", CONFIG_INT },
    { "T5Elasticity", CONFIG_FLOAT },
    { "T5BodyFriction", CONFIG_FLOAT },
    { "T5Roughness", CONFIG_FLOAT },
    { "T5Sparks", CONFIG_INT },
    { "T5Splash", CONFIG_INT },
    { "T5Skidmark", CONFIG_INT },
    { "T5Effect1", CONFIG_INT },
    { "T5Effect2", CONFIG_INT },
    { "T5Damage", CONFIG_FLOAT },
    { "T5Reset", CONFIG_INT },
    { "T5ForceRange", CONFIG_VECTOR2 },
    { "T6Dynamics", CONFIG_INT },
    { "T6Elasticity", CONFIG_FLOAT },
    { "T6BodyFriction", CONFIG_FLOAT },
    { "T6Roughness", CONFIG_FLOAT },
    { "T6Sparks", CONFIG_INT },
    { "T6Splash", CONFIG_INT },
    { "T6Skidmark", CONFIG_INT },
    { "T6Effect1", CONFIG_INT },
    { "T6Effect2", CONFIG_INT },
    { "T6Damage", CONFIG_FLOAT },
    { "T6Reset", CONFIG_INT },
    { "T6ForceRange", CONFIG_VECTOR2 },
    { "T7Dynamics", CONFIG_INT },
    { "T7Elasticity", CONFIG_FLOAT },
    { "T7BodyFriction", CONFIG_FLOAT },
    { "T7Roughness", CONFIG_FLOAT },
    { "T7Sparks", CONFIG_INT },
    { "T7Splash", CONFIG_INT },
    { "T7Skidmark", CONFIG_INT },
    { "T7Effect1", CONFIG_INT },
    { "T7Effect2", CONFIG_INT },
    { "T7Damage", CONFIG_FLOAT },
    { "T7Reset", CONFIG_INT },
    { "T7ForceRange", CONFIG_VECTOR2 },
    { "T8Dynamics", CONFIG_INT },
    { "T8Elasticity", CONFIG_FLOAT },
    { "T8BodyFriction", CONFIG_FLOAT },
    { "T8Roughness", CONFIG_FLOAT },
    { "T8Sparks", CONFIG_INT },
    { "T8Splash", CONFIG_INT },
    { "T8Skidmark", CONFIG_INT },
    { "T8Effect1", CONFIG_INT },
    { "T8Effect2", CONFIG_INT },
    { "T8Damage", CONFIG_FLOAT },
    { "T8Reset", CONFIG_INT },
    { "T8ForceRange", CONFIG_VECTOR2 },
    { "T9Dynamics", CONFIG_INT },
    { "T9Elasticity", CONFIG_FLOAT },
    { "T9BodyFriction", CONFIG_FLOAT },
    { "T9Roughness", CONFIG_FLOAT },
    { "T9Sparks", CONFIG_INT },
    { "T9Splash", CONFIG_INT },
    { "T9Skidmark", CONFIG_INT },
    { "T9Effect1", CONFIG_INT },
    { "T9Effect2", CONFIG_INT },
    { "T9Damage", CONFIG_FLOAT },
    { "T9Reset", CONFIG_INT },
    { "T9ForceRange", CONFIG_VECTOR2 },
    { "S0Dynamics", CONFIG_INT },
    { "S0Elasticity", CONFIG_FLOAT },
    { "S0BodyFriction", CONFIG_FLOAT },
    { "S0Roughness", CONFIG_FLOAT },
    { "S0Sparks", CONFIG_INT },
    { "S0Splash", CONFIG_INT },
    { "S0Skidmark", CONFIG_INT },
    { "S0Effect1", CONFIG_INT },
    { "S0Effect2", CONFIG_INT },
    { "S0Damage", CONFIG_FLOAT },
    { "S0Reset", CONFIG_INT },
    { "S0ForceRange", CONFIG_VECTOR2 },
    { "S1Dynamics", CONFIG_INT },
    { "S1Elasticity", CONFIG_FLOAT },
    { "S1BodyFriction", CONFIG_FLOAT },
    { "S1Roughness", CONFIG_FLOAT },
    { "S1Sparks", CONFIG_INT },
    { "S1Splash", CONFIG_INT },
    { "S1Skidmark", CONFIG_INT },
    { "S1Effect1", CONFIG_INT },
    { "S1Effect2", CONFIG_INT },
    { "S1Damage", CONFIG_FLOAT },
    { "S1Reset", CONFIG_INT },
    { "S1ForceRange", CONFIG_VECTOR2 },
    { "S2Dynamics", CONFIG_INT },
    { "S2Elasticity", CONFIG_FLOAT },
    { "S2BodyFriction", CONFIG_FLOAT },
    { "S2Roughness", CONFIG_FLOAT },
    { "S2Sparks", CONFIG_INT },
    { "S2Splash", CONFIG_INT },
    { "S2Skidmark", CONFIG_INT },
    { "S2Effect1", CONFIG_INT },
    { "S2Effect2", CONFIG_INT },
    { "S2Damage", CONFIG_FLOAT },
    { "S2Reset", CONFIG_INT },
    { "S2ForceRange", CONFIG_VECTOR2 },
    { "S3Dynamics", CONFIG_INT },
    { "S3Elasticity", CONFIG_FLOAT },
    { "S3BodyFriction", CONFIG_FLOAT },
    { "S3Roughness", CONFIG_FLOAT },
    { "S3Sparks", CONFIG_INT },
    { "S3Splash", CONFIG_INT },
    { "S3Skidmark", CONFIG_INT },
    { "S3Effect1", CONFIG_INT },
    { "S3Effect2", CONFIG_INT },
    { "S3Damage", CONFIG_FLOAT },
    { "S3Reset", CONFIG_INT },
    { "S3ForceRange", CONFIG_VECTOR2 },
    { "S4Dynamics", CONFIG_INT },
    { "S4Elasticity", CONFIG_FLOAT },
    { "S4BodyFriction", CONFIG_FLOAT },
    { "S4Roughness", CONFIG_FLOAT },
    { "S4Sparks", CONFIG_INT },
    { "S4Splash", CONFIG_INT },
    { "S4Skidmark", CONFIG_INT },
    { "S4Effect1", CONFIG_INT },
    { "S4Effect2", CONFIG_INT },
    { "S4Damage", CONFIG_FLOAT },
    { "S4Reset", CONFIG_INT },
    { "S4ForceRange", CONFIG_VECTOR2 },
    { "R0Sound", CONFIG_STRING },
    { "R1Sound", CONFIG_STRING },
    { "R2Sound", CONFIG_STRING },
    { "R3Sound", CONFIG_STRING },
    { "R4Sound", CONFIG_STRING },
    { "T0Sound", CONFIG_STRING },
    { "T1Sound", CONFIG_STRING },
    { "T2Sound", CONFIG_STRING },
    { "T3Sound", CONFIG_STRING },
    { "T4Sound", CONFIG_STRING },
    { "T5Sound", CONFIG_STRING },
    { "T6Sound", CONFIG_STRING },
    { "T7Sound", CONFIG_STRING },
    { "T8Sound", CONFIG_STRING },
    { "T9Sound", CONFIG_STRING },
};
ConfigKey g_stageTimesKeys[26] = {   // 0x4f3a80
    { "CommentTimesNovice", CONFIG_VECTOR3 },
    { "CommentTimesIntermediate", CONFIG_VECTOR3 },
    { "CommentTimesExpert", CONFIG_VECTOR3 },
    { "CommentTimesFTCNovice", CONFIG_VECTOR3 },
    { "CommentTimesFTCIntermediate", CONFIG_VECTOR3 },
    { "CommentTimesFTCExpert", CONFIG_VECTOR3 },
    { "CPUSplit0", CONFIG_VECTOR3 },
    { "CPUSplit1", CONFIG_VECTOR3 },
    { "CPUSplit2", CONFIG_VECTOR3 },
    { "CPUSplit3", CONFIG_VECTOR3 },
    { "CPUSplit4", CONFIG_VECTOR3 },
    { "CPUSplit5", CONFIG_VECTOR3 },
    { "CPUSplit6", CONFIG_VECTOR3 },
    { "CPUSplit7", CONFIG_VECTOR3 },
    { "CPUSplit8", CONFIG_VECTOR3 },
    { "CPUSplit9", CONFIG_VECTOR3 },
    { "CPUFTCSplit0", CONFIG_VECTOR3 },
    { "CPUFTCSplit1", CONFIG_VECTOR3 },
    { "CPUFTCSplit2", CONFIG_VECTOR3 },
    { "CPUFTCSplit3", CONFIG_VECTOR3 },
    { "CPUFTCSplit4", CONFIG_VECTOR3 },
    { "CPUFTCSplit5", CONFIG_VECTOR3 },
    { "CPUFTCSplit6", CONFIG_VECTOR3 },
    { "CPUFTCSplit7", CONFIG_VECTOR3 },
    { "CPUFTCSplit8", CONFIG_VECTOR3 },
    { "CPUFTCSplit9", CONFIG_VECTOR3 },
};
ConfigKey g_waterfallKeys[4] = {   // 0x4f3b50
    { "Fx1UVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
    { "Fx2UVScale", CONFIG_VECTOR2 },
    { "Fx2UVSpeed", CONFIG_VECTOR2 },
};
ConfigKey g_riverKeys[2] = {   // 0x4f3b70
    { "Fx1UVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
};
ConfigKey g_lakeKeys[4] = {   // 0x4f3b80
    { "FxAnimSpeed", CONFIG_FLOAT },
    { "FxUVScale", CONFIG_VECTOR2 },
    { "Fx1UVSpeed", CONFIG_VECTOR2 },
    { "Fx2UVSpeed", CONFIG_VECTOR2 },
};
char g_waterLoopPath[] = "data/global/effects/water_loop1000.tga";  // 0x4f3ba0: the last two digits are patched in place
// 2026-12-24 (iteration 341): the two key names whose digit LoadConfig patches follow the tables in the original (were only declared).
char g_cpuFtcSplitKey[] = "CPUFTCSplit0";   // 0x4f3bc8
char g_cpuSplitKey[] = "CPUSplit0";         // 0x4f3bd8


// 2026-12-24 (units): from here on the former src/unk_414330.cpp, the same object of the original (no ctype guard between them).

// 2026-12-24 (iteration 340): Holder6b0 was the Stage (obj6b0, its weather effect). Previous lines: commit a8c87605.

// FUNCTION: RALLYTROPHY 0x414330
// SYMBOL: ??GScenePoint@@QBE?AU0@ABU0@@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??GVec3@@QBE?AV0@ABV0@@Z
// ScenePoint::operator- (twin of operator+ at 0x419f00): the dead zero store is VC6's return-value flag for an
// object with a dtor.
// History: analysis/history/unk_414330.md
Vec3 Vec3::operator-(const Vec3& other) const
{
    return Vec3(x - other.x, y - other.y, z - other.z);
}

// FUNCTION: RALLYTROPHY 0x414360
Sprite* Stage::WeatherMaterial()
{
    Sprite* material = 0;
    WeatherEffect* weather = weatherEffect;
    if (weather) {
        material = weather->material;
    }
    return material;
}

// FUNCTION: RALLYTROPHY 0x414370
// 2026-12-24 (iteration 341): the centre is copied as a Vec3 (was two dword copies into a local struct). Previous lines: commit a8c87605.
// 2026-12-19 (iteration 274): S414Sphere is the SceneSphere (previous lines `int S414Sphere::Contains(const float* p, float extra) const`,
// `float rr = extra + r;`, `*(int*)&c.y = *(int*)&y;`, `float dx = x - p[0];`, `*(int*)&c.z = *(int*)&z;`: commit 893319e).
int SceneSphere::Contains(const Vec3& p, float extra) const
{
    float rr = extra + radius;
    float rr2 = rr * rr;
    Vec3 d(center);
    d -= p;
    float d2 = d.x * d.x + d.y * d.y + d.z * d.z;
    return *(int*)&d2 <= *(int*)&rr2;
}

// 2026-12-24 (iteration 343): 0x4143e0, 0x414420 and 0x414460 are vector members emitted by unk_40c790.cpp (their markers are there). Previous lines: commit 34835ac4.

// FUNCTION: RALLYTROPHY 0x414480
// SYMBOL: ?_Nullstr@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@CAPBDXZ
// std::string::_Nullstr(), emitted by this file; its static is the zero byte at 0x4e1344.
// 2026-12-24 (iteration 348): was a second copy of it, StringNullstr(). Previous lines: commit 136fa465.

// 2026-12-24 (iteration 343): 0x4144e0 is marked in src/unk_40c790.cpp, whose object emits the instance (include/list.h). Previous lines: commit 8124cf5a.


// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).


// 2026-12-24 (units): from here on the former src/unk_414750.cpp, the same object of the original (no ctype guard between them).
// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// 2026-12-14 (iteration 173): segment 0x40c771..0x4147e0 only (Freeze 0x414750, CpRecord 0x4147a0); the rest moved to unk_4147f0.cpp / unk_414870.cpp.

// FUNCTION: RALLYTROPHY 0x4147a0
// SYMBOL: ??_GCpRecord@@UAEPAXI@Z
CpRecord::CpRecord() {}  // forces vtable + scalar deleting dtor emission
CpRecord::~CpRecord() {}  // original: folded into 0x402c90

// FUNCTION: RALLYTROPHY 0x414750
// SYMBOL: ?_Freeze@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXXZ
// std::string::_Freeze(), with _Grow(_Len) expanded inline; the Stage code calls it out of line from begin()/end().
// 2026-12-15 (iteration 222): was the FreezeStringData::Freeze copy below (a std::string view); now the <xstring> member itself.
// Explicit instantiation, as in src/unk_4024f0.cpp: emits the out-of-line _Freeze (and the other members, as COMDATs).
// 2026-12-24 (iteration 344): the lines that forced every member of std::string are gone: the original's unit emits only what its own code uses. Previous lines: commit ae1c7ca7.

#if 0 // 2026-12-15 (iteration 222): replaced by the explicit instantiation of std::string::_Freeze above
void FreezeStringData::Freeze()
{
    char* p = data;
    if (p && p[-1] != 0 && p[-1] != -1) {
        unsigned int n = length;
        if (n > 0xfffffffd) Xlen();
        if (n == 0) {
            --p[-1];
            data = (char*)n;
            length = n;
            capacity = n;
        } else {
            Copy(n);
        }
    }
    if (data) data[-1] = -1;
}
#endif
