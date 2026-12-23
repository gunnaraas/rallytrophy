#define STAGE_FULL_LAYOUT   // stage.h defines it too; the TU needs it before unk_481390.h
// 2026-12-14 (iteration 175, type B): one TU with the former unk_4137c0.cpp (SceneSetup::FUN_004137c0 0x4137c0): its only caller in .text is inside this Stage body and FlareKeys 0x4f3000 is referenced only inside it
// (iteration 174). Blocker removed: TextureLoader was defined twice (unk_4758b0.h, unk_474c50.h; the old source renamed one copy), now once in include/texture_loader.h. The raw-offset SceneSetup view of the
// Stage stays a separate class (it does not redefine Stage). Appended at its address position (after StageScene::LoadEffect 0x410720..0x4110c0).
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_40c280.h"
#include "load_progress.h"
// Stage scene mesh scans and the object grid (0x40eb80-0x4110c0).
#include <windows.h>
#include "unk_40c830.h"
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
#include "unk_419f00.h"                 // 2026-12-15 (iteration 239): ColHolder / ColModel (the collision blocks)
#include "model_triangle_cache.h"
#include "unk_414330.h"
#include "x87_cross.h"
#include "debug_log.h"
// Stage::~Stage (0x40ebc0): releases all owned sub-objects. Layout: include/stage.h.
// Stage grid cell population (0x40f390).
#include "unk_40b560.h"
#include "unk_40fcc0.h"
#include "x87_xform.h"
// StageScene::LoadEffect (0x410720): picks the river/waterfall/water material effect for a mesh by name.
#include "unk_47c460.h"
#include "unk_476490.h"
#include "unk_46fa80.h"
#include "unk_474c50.h"
#include "unk_410720.h"
// Race scene setup (0x4137c0). Map: analysis/range-409690.md.
#include "unk_4758b0.h"
#include "unk_4666a0.h"
#include <memory>
#include "unk_472c90.h"
#include "unk_4137c0.h"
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


extern float DAT_004e138c;

extern float DAT_005012f8, DAT_004e139c, DAT_004e13c8, DAT_004e1348, DAT_004e134c;
extern float DAT_004e13c4, DAT_004e1390, DAT_004e138c;
extern char DAT_00508440[];            // _itoa scratch buffer
extern int DAT_0050141c, DAT_00501458;
// 2026-12-15 (iteration 241): was `extern class GameView* DAT_0056b0c8;` (GameView is Game).
extern class Game* DAT_0056b0c8;
extern const char* GetText(int index);   // text by index
extern void __cdecl FUN_004c11f4_vec(void* p, unsigned size, int count, void (*ctor)(), void (*dtor)());
extern unsigned short __cdecl SaveSceneControlWord();            // original: FUN_004a7da0
extern void __cdecl RestoreSceneControlWord(unsigned short word); // original: FUN_004a7d90
extern void DebugLogStub();
extern void FUN_00490ad0();
extern void FUN_0040c6f0();
extern void FUN_0040c700();
extern void FUN_00404cd0();
extern void FUN_00430720();
extern void FUN_0040c520();
extern void FUN_0040c5e0();
extern void FUN_004a8580();
extern void FUN_004a86d0();

// Pointer vectors whose push_back stays the shared out-of-line insert(end(), 1, x) instance (0x4bc680).
// 2026-12-15 (iteration 221): StPtrVecIns, StEntryVec and StCell moved to include/stage.h (the cell is shared with other TUs); old lines:
#if 0
struct StPtrVecIns : std::vector<void*> {
    void Ins(iterator pos, unsigned int n, void* const& x);           // 0x4bc680
    void PushBack(void* const& x) { Ins(end(), 1, x); }
};
#endif
#define VEC(m) (*(StPtrVecIns*)&(m))   // the member viewed as a pointer vector with the shared insert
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
typedef std::vector<StageSign*> StSignVec;
#if 0 // 2026-12-15 (iteration 239): the camera parts are Cameras (Stage::cameraZones, StSceneObj retired)
typedef std::vector<StSceneObj*> StObjVec;
#endif
typedef std::vector<Camera*> StObjVec;
#if 0   // iteration 221: moved to include/stage.h
struct StEntryVec : std::vector<StGridEntry*> {
    void Ins(iterator pos, unsigned int n, StGridEntry* const& x);    // 0x4bc680
    void PushBack(StGridEntry* const& x) { Ins(end(), 1, x); }
};
#endif
#define VECT(T, p, m) (*(T*)&(p)->m)   // a pointer vector viewed with its element type
#define RAW ((StStageRaw*)this)


struct StNetRaces { BYTE pad[0x3680]; struct { int stage; BYTE pad[0x5e4]; } race[1]; };   // GameView: per-race table of 0x5e8 bytes, stage number first
#if 0 // 2026-12-15 (iteration 239): ColModel::pad24 (include/unk_419f00.h)
struct StColTreeStats { BYTE pad[0x24]; int unk24; };   // StColTree: +0x24 is 0 when Build found degenerate triangles
#endif
struct StNetInfo { BYTE pad[0x28]; int raceIndex; int stage; };   // DAT_00501450 fields used here

// Path strings of this constructor. Early sites keep assign/append out of line and the destructor is the
// out-of-line string destructor (0x430720); the collision-model path (a later site) has its constructor's _Tidy
// and its appends expanded, with _Xlen (0x4bd00b) and _Grow (0x402980) as calls.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StPath {
    StPath(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    StPath(const StString& x) : alloc(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~StPath();                                                          // 0x430720
    void Tidy(bool built);                                              // 0x402700
    StPath& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    StPath& Assign(const StPath& x, unsigned int pos, unsigned int n);   // 0x4024f0
    StPath& Append(const char* s, unsigned int n);                      // 0x403ba0
    StPath& operator+=(const char* s) { return Append(s, strlen(s)); }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
static inline int Bal(int a) { return a; }
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StPathLate {
    StPathLate(const StString& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~StPathLate();                                                      // 0x430720
    StPathLate& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    bool Grow(unsigned int n, bool trim);                               // 0x402980
    StPathLate& operator+=(const char* s)
    {
        unsigned int m = std::char_traits<char>::length(s);
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            std::char_traits<char>::copy(ptr + len, s, m);
            std::char_traits<char>::assign(ptr[len = n], char(0));
        }
        return *this;
    }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

void __cdecl StageLog(const char* fmt, ...);                 // 0x402c90: the release build's empty debug logger
// Error-message string: inline _Tidy stores, begin()/end() through the out-of-line _Freeze (0x414750), the stage
// module's range-replace helper (0x414550) and the out-of-line string destructor (0x430720). Caller arguments still
// need semantic confirmation: the PE pushes a format literal and object field where the helper expects a source range.
// std::logic_error as VC6 lays it out: exception("") out of line, the message copied with assign(x, 0, npos).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StErrStr {
    StErrStr(const StMsg& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~StErrStr();                                                        // 0x430720
    StErrStr& Assign(const StMsg& x, unsigned int pos, unsigned int n);  // 0x4024f0
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
class StLogicError : public std::exception {
public:
    StLogicError(const StMsg& s) : std::exception(""), str(s) {}
    virtual ~StLogicError();
    StErrStr str;
};

// The AI-path string is the fully expanded flavour: the copy constructor's assign(x, 0, npos) and the appends'
// _Grow are inline, with erase (0x408de0), _Tidy (0x402700), _Grow (0x402980), _Xlen (0x4bd00b), _Eos (0x402960)
// and _Copy (0x402ab0) as calls, like VC6's <xstring> bodies.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct StPathFull {
    StPathFull(const StString& x) : alloc(x.alloc)
    {
        ptr = 0; len = 0; res = 0;
        unsigned int n = x.len;
        if (std::string::npos < n)
            n = std::string::npos;
        if ((StString*)this == &x) {
            Erase(n, std::string::npos);
            Erase(0, 0);
        } else if (0 < n && n == x.len && Refcnt(x.c_str()) < 0xfe) {
            Tidy(true);
            ptr = (char*)x.c_str();
            len = x.len;
            res = x.res;
            ++Refcnt(ptr);
        } else if (Grow(n, true)) {
            memcpy(ptr, x.c_str(), n);
            ptr[len = n] = 0;
        }
    }
    ~StPathFull();                                                      // 0x430720
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Erase(unsigned int pos, unsigned int n);                       // 0x408de0
    void Tidy(bool built);                                              // 0x402700
    bool Grow(unsigned int n, bool trim);                               // 0x402980
    void Eos(unsigned int n);                                           // 0x402960
    void Copy(unsigned int n);                                          // 0x402ab0
    bool GrowInline(unsigned int n, bool trim)
    {
        if (0xfffffffd < n)
            std::_Xlen();
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 0xff) {
            if (n == 0) {
                --Refcnt(ptr);
                Tidy(false);
                return false;
            }
            Copy(n);
            return true;
        }
        if (n == 0) {
            if (trim)
                Tidy(true);
            else if (ptr != 0)
                Eos(0);
            return false;
        }
        if (res < n || trim && n < res)
            Copy(n);
        return true;
    }
    StPathFull& operator+=(const char* s) { return Append(s, std::char_traits<char>::length(s)); }
    StPathFull& Append(const char* s, unsigned int m)
    {
        if (std::string::npos - len <= m)
            std::_Xlen();
        unsigned int n;
        if (0 < m && GrowInline(n = len + m, false)) {
            std::char_traits<char>::copy(ptr + len, s, m);
            std::char_traits<char>::assign(ptr[len = n], char(0));
        }
        return *this;
    }
    static const char* NullStr();                                       // 0x414480: basic_string::_Nullstr out of line
    const char* c_str() const { return ptr == 0 ? NullStr() : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

struct StMeshMats { BYTE pad[0x30]; std::vector<BYTE**> mats; int vertCount; int triCount; };   // first mesh of an object: material slots at +0x30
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
typedef char StCellOffsetCheck[(offsetof(StCell, entries) == 0x60 && offsetof(StCell, colModels) == 0x80 && sizeof(StCell) == 0xb0) ? 1 : -1];
#endif
struct StF3 { StF3() {} ~StF3() {} float v[3]; };   // empty ctor/dtor: gives the original's EH state per vector local
struct StMix { StMix(const int* src) { a = src[0]; c = src[2]; } ~StMix() {} int a; float b; int c; };   // int/float/int copy of the sign's extent fields

static inline void Normalize(float* v)
{
    float inv = DAT_004e1348 / (float)sqrt(v[2] * v[2] + v[1] * v[1] + v[0] * v[0]);
    v[0] = inv * v[0];
    v[1] = inv * v[1];
    v[2] = inv * v[2];
}

static inline void SetStart(StStart& s, float x, float y, float z)
{
    s.position[0] = x;
    s.position[1] = y;
    s.position[2] = z;
}

// Loading-bar update of one phase: `done / total` of the phase's span.
static inline void Progress(LoadScreen* label, float done, float total, const LoadSpan& phase)
{
    label->Draw((done / total) * phase.span + phase.start);
}

// The scene-node subclasses of the stage models keep per-kind words behind the name (SceneNode ends at 0x124).
struct StNodeKind : SceneNode {
    int kind;       // +0x124: 1 = sun light, 2 = city light (type-2 nodes)
    int colB;       // +0x128: light colour, copied from the scene state
    int colA;       // +0x12c
    int param130;   // +0x130: light colour (type 2); set to 1 on parts whose name starts with "z" (type 3)
};

#if 0 // 2026-12-15 (iteration 237): the model-file object is ModelObject (its MeshList at +0x124, include/model_object.h)
struct StModelNode : SceneNode { StMeshList meshes; };   // model-file object: mesh list at +0x124 (SceneNode ends there)
#endif

static inline const char* NameOf(void* p)    // object name (std::string at +0x114), "" when empty
{
    const char* s = ((SceneNode*)p)->name.ptr;
    return s ? s : NullStr::Get();
}

extern float DAT_004e13b4;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}


// A grid cell (a StageLoader, 0xb0 bytes) seen through its five own lists at 0x60..0xa0 (StageLoader::w0..w4). The
// original reads them with StageIntVec's inline Size(); std::vector's size() there stops the x/y strength reduction.
struct StGridCircle { BYTE pad[0x1c]; float x, y, z, radius; };   // list 2 objects: centre (x, z) and radius
struct StGridPoint30 { BYTE pad[0x30]; float x, y, z; };         // list 3 objects: position (x, z)
struct CellLists { BYTE pad[0x60]; StageIntVec list[5]; };

extern ConfigKey DAT_004f3b50[];   // Fx1UVScale, Fx1UVSpeed, Fx2UVScale, Fx2UVSpeed (4)
extern ConfigKey DAT_004f3b70[];   // Fx1UVScale, Fx1UVSpeed (2)
extern ConfigKey DAT_004f3b80[];   // FxAnimSpeed, FxUVScale, Fx1UVSpeed, Fx2UVSpeed (4)
extern char DAT_004e1344[];
extern "C" int __cdecl FUN_004ce290(const char* a, const char* b);   // case-insensitive compare

#define LOADER ((TextureLoader*)((BYTE*)this + 0xd4))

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
static LoadSpan DAT_00508490(0.0f, 0.05f);
static LoadSpan DAT_00508488(0.05f, 0.05f);

// Keys of the flare ini (0x4f3000, 51 entries).
ConfigKey FlareKeys[51] = {
    { "GlowMap", 0 },
    { "GlowSize", 2 },
    { "NumberOfRings", 1 },
    { "Ring00Map", 0 },
    { "Ring00SizeSharpness", 3 },
    { "Ring00ScaleLocRot", 4 },
    { "Ring01Map", 0 },
    { "Ring01SizeSharpness", 3 },
    { "Ring01ScaleLocRot", 4 },
    { "Ring02Map", 0 },
    { "Ring02SizeSharpness", 3 },
    { "Ring02ScaleLocRot", 4 },
    { "Ring03Map", 0 },
    { "Ring03SizeSharpness", 3 },
    { "Ring03ScaleLocRot", 4 },
    { "Ring04Map", 0 },
    { "Ring04SizeSharpness", 3 },
    { "Ring04ScaleLocRot", 4 },
    { "Ring05Map", 0 },
    { "Ring05SizeSharpness", 3 },
    { "Ring05ScaleLocRot", 4 },
    { "Ring06Map", 0 },
    { "Ring06SizeSharpness", 3 },
    { "Ring06ScaleLocRot", 4 },
    { "Ring07Map", 0 },
    { "Ring07SizeSharpness", 3 },
    { "Ring07ScaleLocRot", 4 },
    { "Ring08Map", 0 },
    { "Ring08SizeSharpness", 3 },
    { "Ring08ScaleLocRot", 4 },
    { "Ring09Map", 0 },
    { "Ring09SizeSharpness", 3 },
    { "Ring09ScaleLocRot", 4 },
    { "Ring10Map", 0 },
    { "Ring10SizeSharpness", 3 },
    { "Ring10ScaleLocRot", 4 },
    { "Ring11Map", 0 },
    { "Ring11SizeSharpness", 3 },
    { "Ring11ScaleLocRot", 4 },
    { "Ring12Map", 0 },
    { "Ring12SizeSharpness", 3 },
    { "Ring12ScaleLocRot", 4 },
    { "Ring13Map", 0 },
    { "Ring13SizeSharpness", 3 },
    { "Ring13ScaleLocRot", 4 },
    { "Ring14Map", 0 },
    { "Ring14SizeSharpness", 3 },
    { "Ring14ScaleLocRot", 4 },
    { "Ring15Map", 0 },
    { "Ring15SizeSharpness", 3 },
    { "Ring15ScaleLocRot", 4 },
};

extern void __cdecl FUN_004bd00b(); // std::_Xlen
extern char* __cdecl FUN_004c1902(int value, char* buf, int radix); // _itoa

#define ATP(p, T, off) (*(T*)((char*)(p) + (off)))

struct FlareRect { float v[4]; ~FlareRect() {} };

// The bytes of Stage::scene (0x1a0..0x340) that the loaders read and write. StageScene (unk_40c830.h) only models the
// members the unwind map names, so these fields get a view; offsets are Stage offsets (iteration 191).
struct StSceneState {
    BYTE pad00[0x30];                  // 0x1b8..0x1c0: three floats copied to the skid sprite (read raw in SceneSetup, see SceneVec3)
    float placement[3];                // 0x1d0: the position every scene object is placed at (Place takes its address)
    int unk1dc, unk1e0, unk1e4;        // 0x1dc: read as ints into the first city light's material
    BYTE pad48[0x58 - 0x48];
    FlareRect flareRect;               // 0x1f8
    BYTE pad68[0x78 - 0x68];
    int hasFlares;                     // 0x218
    // 2026-12-18 (iteration 264): the flare-set name is a real std::string (Stage::InitEnvironment builds the path with operator+). Old line:
#if 0
    FlareString flarePath;             // 0x21c
#endif
    std::string flarePath;             // 0x21c
    int weather;                       // 0x22c: 1 = rain, 2 = snow
};
static __forceinline StSceneState& Live(StageScene& scene) { return *(StSceneState*)&scene; }


// The skid sprite's vector is read straight from this+offset: any struct view of it makes VC6 share this+0x1a0 across the function (213 -> 982 differing).
#define SceneVec3(self, off) (*(float*)((char*)(self) + (off)))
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
void Anchor40c790();

// FUNCTION: RALLYTROPHY 0x40c7b0
// SYMBOL: _$E20
void Anchor40c7b0();

// FUNCTION: RALLYTROPHY 0x40c7e0
// SYMBOL: _$E23
void Anchor40c7e0();

// FUNCTION: RALLYTROPHY 0x40c800
// SYMBOL: _$E25
void Anchor40c800();


// Compiler-generated $E initialisers and atexit registrations of the loading-bar spans and of 11 unreferenced
// objects with an empty constructor and destructor.
static LoadSpan DAT_00508480(0.1f, 0.1f);
static LoadSpan DAT_00508478(0.2f, 0.3f);
static LoadSpan DAT_00508470(0.5f, 0.3f);
static LoadSpan DAT_00508468(0.8f, 0.1f);
static LoadSpan DAT_00508460(0.9f, 0.1f);
ScenePoint g_unusedPoint0;
ScenePoint g_unusedPoint1;
ScenePoint g_unusedPoint2;
ScenePoint g_unusedPoint3;
ScenePoint g_unusedPoint4;
ScenePoint g_unusedPoint5;
ScenePoint g_unusedPoint6;
ScenePoint g_unusedPoint7;
ScenePoint g_unusedPoint8;
ScenePoint g_unusedPoint9;
ScenePoint g_unusedPoint10;

// FUNCTION: RALLYTROPHY 0x40c830
// SYMBOL: _$E28
void Anchor40c830();

// FUNCTION: RALLYTROPHY 0x40c850
// SYMBOL: _$E30
void Anchor40c850();

// FUNCTION: RALLYTROPHY 0x40c880
// SYMBOL: _$E33
void Anchor40c880();

// FUNCTION: RALLYTROPHY 0x40c8a0
// SYMBOL: _$E35
void Anchor40c8a0();

// FUNCTION: RALLYTROPHY 0x40c8d0
// SYMBOL: _$E38
void Anchor40c8d0();

// FUNCTION: RALLYTROPHY 0x40c8f0
// SYMBOL: _$E40
void Anchor40c8f0();

// FUNCTION: RALLYTROPHY 0x40c920
// SYMBOL: _$E43
void Anchor40c920();

// FUNCTION: RALLYTROPHY 0x40c940
// SYMBOL: _$E45
void Anchor40c940();

// FUNCTION: RALLYTROPHY 0x40c970
// SYMBOL: _$E48
void Anchor40c970();

// FUNCTION: RALLYTROPHY 0x40c990
// SYMBOL: _$E50
void Anchor40c990();

// NONMATCHING: RALLYTROPHY 0x40c9b0
// 8451 vs 8656 bytes; the call sequence is identical to the original (217 calls, four string flavours, the
// logger and the format helper at the error sites). Open: the 21 start-position stores are scheduled
// differently, the two sign branches' shared tail is kept in the checkpoint copy (the original keeps the sign_
// copy and jumps back), the plain-object push_back sits before the checkpoint block, and the frame layout.
// Tried 2026-10-30 night: idx/p in dead param slot a, StBody sized 0x284 (header), int copies of sign pos, dead c[] kept via volatile stores (2957->2656 diff lines); still differs: frame 0x250 vs 0x258 (lodMask is a byte at [ebp-0x44] in the original), start-store scheduling, body->pos copy addressing, sign tail merge.
// Tried 2026-11-01 re-pass: now 8636 vs 8656 bytes, 1115 insns differ; swapping idx/p scratch slot a->c (alloc byte stays at [ebp+0xb], original [ebp+0x13]) and moving/reordering the i/n/num declarations (10 variants) change nothing or worsen; original has i at [ebp-0x3c] below num[8] (-0x28) and the colModel string (-0x38) while ours puts i/n at -0x20/-0x24 above them, and num at -0x3c - slot assignment is not driven by declaration position; Bal sweeps pointless (call sequence already identical).
// Pass 2026-11-13: 1034 -> 972 insns differ, 8616 -> 8644 bytes (orig 8656): StVirt::Prepare takes 1 (push 1 at all three sites), PushBack args copied to a local, mf1.v38 loop as i++ then progress with repeated VEC(0x38)[i], net->stage read before idx*0x5e8 and idx = a, S414Vec3 struct copies for bounds[0..5] and s->body->pos; open: s/body reloaded from memory in the original (ours caches in esi/edi), label reloaded from this+0x1364 each time (using it helps bytes, not insns), p in edi in the v48/mf3.v28 loops, frame 0x258 vs 0x250.
// Pass 2026-11-16 (inline-budget check): 972 -> 967 insns differ, 8644 -> 8648 bytes. Not an inlining difference: the original has no inline push_back here (17 insert calls, ours 18; the missing one is the checkpoint tail, which the original cross-jumps into the sign_ tail via `jmp 0x40dc02`). Checkpoint test now `== 0` with the plain-object block as else (original layout: checkpoint falls through, plain is out of line). Shared-s single push (-67 bytes, 1000 insns) and (void*&)s pushes (s in memory like the original, 1033 insns) were worse; open: sign_ s at [ebp+0xc] with new-temp at [ebp-0x3c], cross-jump of the two sign tails.
// 2026-12-08: removed the volatile stores/pun on the dead sign copy c (now a typed StMix {int,float,int} local): 5252 -> 5245 differing, size 8649 unchanged.
// 2026-11-18 (kept: state B): float ext[3]/int c[3] -> StF3/StI3 locals with empty ctor/dtor (the original's EH states 63/64/67) and the cell array as `new StCell[cells]` (EH state 69): 8648 -> 8649 bytes (orig 8656), K 5273 -> 5263. Measured, NOT kept: C = B + colModel appends via real std::string::append through a cast (struct StAppender : std::string, LEVER15; lea order now as original) 8652 bytes, K 5276; D = C + ai-path appends the same way 8655, K 5286; E = D with plain c stores (no volatile) 8655, K 5279, EH sequence `...62,64,65,64,66,67,68,67,59,69,59,70,59,71,72,73,72,78,72,74,75,74,76,77,76,79,72,80,72,71,59` (only two 59 stores differ from the original; saved as scratch/stateE.cpp in the workspace). Failed: StPathLate as a real std::string subclass (extra base EH state + inline dtor, 8689 bytes = +34 gap; Bal(N) no effect), end Bal(1) sweep 0..10 (8655..8694), BYTE lodMask (K +8). Open: frame 0x258 vs 0x250, sign/checkpoint tail cross-jump direction.
// original: FUN_0040c9b0
// 2026-12-04 (merge): the FPU control-word pair is 16-bit (`unsigned short`, as defined at 0x4a7d90/0x4a7da0): 5263 -> 5252.
// 2026-12-06 (vector sweep, not kept): collision-block loop as `n < VEC(0x58).size()` and `total = VEC(0x58).size()` (std::vector view instead of the raw 0x5c/0x60 size): 5252 -> 5252 differing, 947 -> 933 insns, but 8649 -> 8643 bytes; total alone 5269. The original keeps the guard ahead of the loop (no rotation), which the raw form gives.
// 2026-12-05 (rung 10, debug-log lever: dead here): the 1.00 twin is at 0x40b330..0x40d338 (v100.py/v100log.py start at 0x40c120 is mid-function, so v100log lists 14 of 19 sites). 19 logger calls in 1.00; 3 survive in 1.01 as StageLog calls (the collision-mesh errors, already here); the 16 dropped ones are restored with DEBUG_LOG at their 1.00 positions and arguments. Result: 8649 vs 8656 bytes unchanged, 5252 -> 5253 differing bytes, insdiff output identical with and without the logs (2459 lines); single sites 1-5 give 5253, 6-19 give 5252. Macro spellings `if (0)`, `1 ? (void)0 :`, dead StageLog: same code (5252/5253); a live-looking guard: 9021 bytes. 1.00 has frame 0x22c and no SetProgress calls, so the 1.01 edit added the progress updates; frame 0x258 vs 0x250 stays open.
// 2026-12-05 (merge): kept the eleven size-neutral restored logs; the five that cost 1 byte ("- Loading track: %s", "Store Objects", "imp obj: %s", "Track blocks", "Name check") are left out until the extra byte is understood.
// 2026-12-09 (structure pass): insdiff 1249 -> 750 lines, 5245 -> 5250 differing bytes, 8649 -> 8628 bytes (orig 8656). BEHAVIOUR FIXES: the sky/sun loop walks mf2.v48 (was v28), the parts loop adds a start only when the name starts with "start" (`== 0`; was inverted), the mesh material slots are pointers to material pointers (double load at [ecx]; was single). Levers: Progress(label, done, total, phase) helper (the original computes size before ++i: inline argument order), label reloaded from this+0x1364 per call, StModelFile padded to 0x80 (frame spacing), p as a block-local void* (was a pun on the parameter slot), race index as its own local, unsigned sky-loop counter (-71 lines), collision-blocks loop as `n < VEC(0x58).size()` with n++ in the header and `void* m = new StColModel` (no conversion temp), StMeshMats typed vector for the material slots, StMsg(first,last) iterator-range ctor for the throw messages, ScenePoint grid copies, int light colour copies, Normalize helper for the light frame. Not kept: unsigned counters in the other five loops (+8..+98 lines), lodMask `<= 2` (same as `< 3`). Open: frame/slot layout (this at -0xec vs -0xe4), objects-loop i in memory in the original, track-blocks entry pointer in [ebp+0x10], throw reloads [p+0x118], sign/checkpoint tail cross-jump and EH order 64,59,66.
// 2026-12-13 (iteration 132, rung 3b, ~45 compiles): sign/checkpoint objects held as `void* s` (PushBack takes it by reference, as the original passes &s at [ebp+0xc] / [ebp-0x20]; typed StSign* made s a register-cached local and the body pointer was forwarded instead of reloaded): 8628 -> 8640 bytes, 5250 -> 5042 differing, insdiff --norm 1404 -> 1290 lines. Not kept: one shared tail after the sign/checkpoint branches (8574-8576 bytes, no line gain), parts loop on its own block-scoped index (1278 lines but p/index frame slots swap, 0 real bytes gained, saved as scratch/var_j1.cpp), function-scope p (+70..230 lines), signed sky-loop index (+68), p-as-StSceneObj* temp at the split push, kind 5/7 start test split (+53 bytes, no tail merge), start-store source order (12 permutations: same code, scheduling is fixed by the compiler). Open: i (index) is cached in edi across calls where the original keeps edi for p and reloads i from [ebp+0x10]; frame 0x25c vs 0x258 (ours has an extra 4-byte slot at -0x24 and the new-temp at -0x34 instead of -0x3c); sign->checkpoint tail jump direction; start-store scheduling.
// Merge review 2026-12-13: the `void* s` form casts to StSign* at every use (a pun that only makes s address-taken):
// steering in a non-exact function, NOT merged (lead saved); source unchanged (8628 bytes, 5250 differing).
// 2026-12-14 (iteration 151, rung 3b, ~70 compiles): insdiff --norm 1404 -> 908 lines, 5250 -> 5199 differing, 8628 -> 8636 bytes (orig 8656). Kept (natural): loops counted as `for (...; i++)` with Progress(..., i + 1, ...) (objects, mf1.v38, mf3.v38, mf3.v28: the original's lea edi,[i+1] / store-after-call shape, mf1.v38 loop now identical); the sign/checkpoint/plain arms share one trailing i++ (sign tail kept, checkpoint jumps back into it as in the original); typed pointer-vector views (StSignVec/StObjVec/StEntryVec, same folded insert) so s, part and e are pushed by reference from their own slots; track-block and release loops as `n < VEC(0x38).size()` (unrotated, as original); objects-loop light pushed through VEC(0x68) (StageLightVector alias removed); lodMask test on SceneNode::flags (byte test); StPathFull copy uses x.c_str() as VC6 assign does; `StAiPath* path` local (stored at [ebp+8], Load through it); `float* f` declared before k (no p copy); unk0/stageCount member stores. Not kept: parts loop with one header/trailing i++ (1031 lines, 8666 bytes), sky loop `for (int obj...; obj++)` (994 lines but 4950 differing bytes, 8645 bytes: only the head's ecx copy differs), own index per loop (no effect / worse), _itoa(unk0) (+5 lines), Progress(const int&) (+40), SceneTransform view for the light frame (+63), struct copy for the sign matrix. Open: p in edi in the objects/parts loops (ours in eax, reloads), kind-2 ==1 push cross-jumped with the light push instead of the lodMask push, start-store scheduling, frame 0x25c vs 0x258 (string slot order, part slot), collision-loop n/m param slots swapped.
// 2026-12-14 (iteration 152, rung 3b, ~80 compiles): insdiff --norm 908 -> 617 lines, 5199 -> 5131 differing, 8636 -> 8650 bytes (orig 8656), frame now 0x258 as original. Kept (natural): SetStart(start, x, y, z) helper for the seven start positions (stores now in the original order but for one 5.0 store and the 0x130 fstp); StPathLate _Tidy stores as res/len/ptr; sign/checkpoint position copies as ScenePoint assignments (pos copies identical); StMix built by a constructor from the extent fields (EH state after the copies, as original); grid block on the typed members vec164/vec170/vec188/unk194/unk198 (fild/fmul and address CSE now exact; the cell loop on typed members was worse, left as AT); StPathLate/StPathFull appends through std::char_traits<char>::length/copy/assign as <xstring> does (-150 lines in the appends and the ai-path tail; the extra inline locals also fixed the second Normalize x87 order). Not kept: sky loop as signed/header-increment/continue forms (8640 bytes, +20..+40 lines), parts loop with kind-2 (and split) folded into the trailing i++ (8651 bytes, 4583 differing but +53 lines: i becomes a loop register in edi) or a single header i++ (8661, +58), void* light (+86), per-site Normalize sum forms and alias locals (worse), block-scoped num (frame 0x250), light colour fields as a struct copy (+19). Open: p in edi in the objects/parts loops (ours eax; light takes edi), kind-2 ==1 push cross-jumped into the light push instead of the lodMask push, colModel ctor/first append registers (npos/len load order), num above colModel in the frame (-0x28 vs ours -0x40), track-block loop register rotation (eax vs ecx), sky loop counter in ecx.
// 2026-12-14 (iteration 153, rung 3b, ~85 compiles): insdiff --norm 617 -> 374 lines, 5131 -> 4901 differing, 8650 -> 8633 bytes (orig 8656; the gap grew because wrong extra reloads/temp stores were removed, see below). Kept (natural): `char num[6]` (an 8-byte array is 8-aligned and left a hole: frame layout now identical to the original, -245 bytes); objects and parts loops read the element as `SceneNode* node` with `void* p = node` as the pushed handle (the original keeps the node in edi across new/ctor/Show and reloads the address-taken p only after stores/calls; an address-taken p is always reloaded after a call, probe-checked), light ctor/Show take node, so light loses edi as in the original (objects-loop head, `mov eax,edx` copy and light code now identical); `float* f = (float*)p` taken right after the id store and used for the colour stores (one reload instead of three, as original); parts loop with one trailing i++, the == 1 push written first and the light branch ending in `i++; continue;` (no call sinking into the light push: the == 1 push is now cross-jumped into the plain-object push, the whole parts loop is identical); collision-object model as `void* m` like the collision-block loop (pushed from its own slot, no conversion temps: loop identical but the throw sites); StPathLate _Tidy stores back to ptr/len/res (bytes now match with the original frame). Not kept: signed sky counter in any form (for/while/header increment + continue/function i/int Count helper: never carries the counter in ecx, and the extra diamond temp shifts the scratch rotation of everything after: +63..+94 lines), StNodeVec view for the p pushes (+19 bytes, no cross-jump), node for the else-branch type test too (it follows a store, the original reloads p: +23), hoisted `int st` before the caption branch (+334), _itoa(net->stage - ...) without st (+338), real std::string::append / xstring-shaped append(s, length(s)) + _Eos for colModel (identical code), templated StPathLate, num[5] (same as 6), num[7..16]. Steered lead (not kept, one-use temp): `int st = net->stage; _itoa(st, num, 10);` in the first caption branch too: 374 -> 359 lines, 4896. Open (size -23): sky loop -15 (original: signed counter, `xor ecx,ecx` init and `mov ecx,eax` after both increments, i.e. the head's counter load hoisted into the predecessors; ours unsigned, `inc [mem]`), throw sites -12 (the original reloads [p+0x118] after StageLog; VC6 /Oa CSEs it across the call in ours and in probes), start-store scheduling, colModel ctor/first append and track-block loop scratch registers one step off (rotation), ai-path/colModel append lea operand order.
// Merge review 2026-12-14 (iteration 153): merged without the collision-object `void* m` (a void* with a cast at every use is a pun; StColModel* m gives 8647 bytes / 4909 differing, closer in size than the agent's 8633 / 4901), and the parts-loop 0x124 tests read through node like the rest of the typed reads (byte-identical). Kept `float* f = (float*)p` (the raw view taken from the untyped handle; from node it is 51 insdiff lines worse).
// 2026-12-14 (iteration 187, Stage TU, ~4 compiles, still 8647 bytes / 4909 differing, insdiff --norm 420 lines): no change from: StPathLate `len + m` and StPathFull `m + len` in the append Grow argument (the colModel/ai-path `lea [edi+ecx]` and `mov byte [eax+ecx],0` operand order is register-driven, not source order: identical code); NameOf reading a `const char*` field instead of IV (throw sites still CSE [p+0x118] across StageLog); StQuery `: mode(0x11)` initialiser (the 0x13e8 store still lands after the state-44 store). This function's TU context is unchanged by the 175/183 merges (it was always in this file).
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites: no change.
Stage::Stage(int a, int b, int c, int d)
{
    char num[6];
    int i;
    unsigned int n;

    // Members with constructors are built by the compiler (see stage.h); only the plain fields are set up here.
    texCache.SetDetail(DAT_0050141c > 2 ? 2 : DAT_0050141c);

    loadingLabel = c;
    sounds24d4 = 0; pointCount = 0;
    waterfallLoaded = 0; waterfallTex[0] = 0; waterfallTex[1] = 0; river1Loaded = 0; river1Tex[0] = 0;
    river1Tex[1] = 0; river2Loaded = 0; river2Tex[0] = 0; river2Tex[1] = 0; lakeLoaded = 0;
    owned13a4 = 0; replayMode = 0; saveHead = 0; unka00 = 0;   // 2026-12-15 (iteration 221): were query13c8.unk24 / unk28
    texCache.unk14 = 1;                                // StTexCache + 0x14 (0xe8)
    trackNumber = a;
    stageCount = b;

    // track directory: data/tracks/track<a>/ (the original pushes the first argument here)
    _itoa(a, DAT_00508440, 10);
    StString& root = name;
    root = "data/tracks/track";
    root += DAT_00508440;
    root += "/";
    unsigned short fpcw = SaveSceneControlWord();

    // stage config: <root>data/stage<N>.txt
    StPath cfg(root);
    cfg += "data/stage";
    cfg += _itoa(stageCount, DAT_00508440, 10);
    cfg += ".txt";
    RAW->LoadConfig(cfg.c_str());

// 2026-12-14 (iteration 189): 0x130 = DAT_005012f8 * the pooled literal 1.42 (was the static DAT_004e13cc: reloc order); LoadEffect's lake effect reads data/global/effects/lake.ini (was water.ini, a wrong string; the original pushes 0x4f5140). Sizes unchanged.
    unk130 = DAT_005012f8 * 1.42f; // DAT_004e13cc: the pooled literal 1.42, on the right keeps the original's fld DAT_005012f8 first
    // start grid positions (7 starts)
    SetStart(starts[0], 0.0f, 5.0f, 3.0f);
    SetStart(starts[1], 1.5f, 5.0f, 3.0f);
    SetStart(starts[2], -1.5f, 5.0f, 1.0f);
    SetStart(starts[3], 1.5f, 5.0f, -1.0f);
    SetStart(starts[4], -1.5f, 5.0f, -3.0f);
    SetStart(starts[5], 1.5f, 5.0f, -5.0f);
    SetStart(starts[6], -1.5f, 5.0f, -7.0f);
    trackRecording = 0; checkpointCount = 0; arra08 = 0; sectionCount = 0;
    sky = 0; obj6b0 = 0; sprite9dc = 0; sprite9e0 = 0;
    obj18 = 0; carEnvTex = 0; vec1c.x = 0.0f;
    vec1c.y = 1000.0f;
    vec1c.z = 0.0f; cells19c = 0;

    // loading screen caption: "<name> - <text> <n>\n<text137>"
    StPath line;                                     // function-scope strings: destroyed at the end
    StPath text;
    StNetInfo* net = (StNetInfo*)DAT_00501450;
    int race = net->raceIndex;
    text += GetText(race + 0xb4);
    text += " - ";
    if (DAT_00501458 == 0) {
        text += GetText(0x1a);
        text += " ";
        _itoa(net->stage, num, 10);
        text += num;
    } else {
        text += GetText(0x2a);
        text += " ";
        text += GetText(0x1b);
        text += " ";
        int st = net->stage; _itoa(st - ((StNetRaces*)DAT_0056b0c8)->race[race].stage, num, 10);
        text += num;
    }
    text += "\n";
    line.Assign(text, 0, std::string::npos);
    line += GetText(0x137);
    ((LoadScreen*)loadingLabel)->SetText(line.c_str());

    // model file names
    StPath stageModel(root);
    stageModel += "models/stage";
    stageModel += _itoa(stageCount, DAT_00508440, 10);
    stageModel += ".bmf";
    StPath texDir(root);
    texDir += "textures/";

    StModelFile mf1(stageModel.c_str(), texDir.c_str(), &texCache, &list98, 0);

    StPath skyModel(root);
    skyModel += "models/stage";
    skyModel += _itoa(stageCount, DAT_00508440, 10);
    skyModel += "sky.bmf";
    StModelFile mf2(skyModel.c_str(), texDir.c_str(), &texCache, &listc0, 0);

    // sky / sun from the sky model
    for (unsigned int obj = 0; obj < mf2.v48.size(); ) {
        void* p = mf2.v48[obj];
        if (_stricmp(NameOf(p), "sky") == 0) {
            obj++;
            obj18 = (SceneNode*)p;
            ((SceneNode*)p)->id = 0;
        } else {
            if (_stricmp(NameOf(p), "sun") == 0) {
                Bits(vec1c.x) = Bits(((SceneNode*)p)->position.x);
                Bits(vec1c.y) = Bits(((SceneNode*)p)->position.y);
                Bits(vec1c.z) = Bits(((SceneNode*)p)->position.z);
            }
            if (p)
                delete (StVirt*)p;
            obj++;
        }
    }
    for (void** node = (void**)listc0.head; node != 0; ) {       // materials list of the sky model
        Sprite* m = (Sprite*)node[2];
        node = (void**)*node;
        m->unk98 = 0xf;
        m->unk14 = 0;
    }

    // stage objects (model 1, list at +0x48)
    for (i = 0; i < (int)mf1.v48.size(); i++) {
        SceneNode* node = (SceneNode*)mf1.v48[i];
        void* p = node;                       // the untyped handle the lists take by reference (lives in memory)
        if (node->type == 2) {
            if (((StNodeKind*)node)->kind == 1) {
                float fz = vec1c.z, fy = vec1c.y, fx = vec1c.x;
                int c1 = Live(scene).unk1e0, c0 = Live(scene).unk1dc;
                node->id = 126;
                float* f = (float*)p;         // light object view: colour ints at 0x128.., frame floats at 0x20..
                ((StNodeKind*)f)->colA = c1;
                ((StNodeKind*)f)->colB = c0;
                ((StNodeKind*)f)->param130 = Live(scene).unk1e4;
                if (fz * fz + fy * fy + fx * fx > DAT_004e139c) {
                    float nx = -vec1c.x;
                    float nz = -vec1c.z;
                    float len = (float)sqrt(nx * nx + nz * nz);
                    if (len > DAT_004e13c8) {
                        float dx = nx / len;
                        float dz = nz / len;
                        float k = DAT_004e1348 - f[0x11] * f[0x11];
                        if (k <= DAT_004e134c)
                            k = DAT_004e134c;
                        float s = (float)sqrt(k);
                        f[0xd] = 1.0f;
                        f[0xe] = 0.0f;
                        f[0xc] = 0.0f;
                        f[0x10] = s * dx;
                        f[0x12] = s * dz;
                        X87Cross(&f[8], &f[0xc], &f[0x10]);
                        Normalize(&f[8]);
                        X87Cross(&f[0xc], &f[0x10], &f[8]);
                        Normalize(&f[0xc]);
                    }
                }
            } else if (((StNodeKind*)node)->kind == 2 && node->parent != 0) {
                StCityLight* light = new StCityLight(node, &texCache, &sprite6b4, &sprite788);
                node->Detach(); // 2026-12-15 (iteration 237): SceneNode::Detach (was `((StShow*)node)->Show();`)
                VEC(preloadObjs).PushBack(light);
                VEC(sceneObjs).PushBack(light);
            }
        } else {
            node->id = 1;
            if (((SceneNode*)p)->type == 1) {
                ((ModelObject*)p)->TintVertices(Live(scene).placement); // 2026-12-15 (iteration 239): ModelObject::TintVertices 0x4a7b80 (was ((StSceneObj*)p)->Place)
                if ((((SceneNode*)p)->flags & 0x80) != 0) {
                    StMeshMats* mesh = (StMeshMats*)((ModelObject*)p)->meshes.At(0); // 2026-12-15 (iteration 237): was StModelNode
                    for (unsigned int k = 0; k < mesh->mats.size(); k++) {
                        Sprite* e = (Sprite*)*mesh->mats[k];
                        Bits(e->unk40[0]) = 0x3e800000;   // 0.25f, copied as an int
                        Bits(e->unk40[1]) = 0x3e800000;
                        Bits(e->unk40[2]) = 0x3e800000;
                    }
                }
            }
        }
        VEC(sceneObjs).PushBack(p);
        Progress((LoadScreen*)loadingLabel, i + 1, (int)mf1.v48.size(), DAT_00508490);
    }

    // model 1 list at +0x38
    for (i = 0; i < (int)mf1.v38.size(); i++) {
        void* t = mf1.v38[i];
        VEC(blockObjs).PushBack(t);
        blockObjs.first[i]->TintVertices(Live(scene).placement);
        blockObjs.first[i]->SetFlag04(1);
        blockObjs.first[i]->RebuildTriangleCache();
        blockObjs.first[i]->id = 1;
        Progress((LoadScreen*)loadingLabel, i + 1, (int)mf1.v38.size(), DAT_00508488);
    }

    // model 1 parts (+0x28): splits, starts, signs, checkpoints, plain objects
    int lodMask = (DAT_0050141c > 2) ? 0 : 0x40;
    for (i = 0; i < (int)mf1.v28.size(); ) {
        SceneNode* node = (SceneNode*)mf1.v28[i];
        void* p = node;
        if (node->type == 3) {
            Camera* part = (Camera*)p;   // 2026-12-15 (iteration 239): was `StSceneObj* part = (StSceneObj*)p;` (the type-3 parts are Cameras)
            VECT(StObjVec, this, cameraZones).push_back(part);   // 2026-12-15 (iteration 234): partObjs renamed cameraZones
            if (_strnicmp(NameOf(p), "z", 1) == 0)
                part->autoFov = 1;       // 2026-12-15 (iteration 239): Camera::autoFov 0x130 (was ((StNodeKind*)part)->param130)
        } else if (node->type == 2) {
            // the == 1 block sits out of line after the loop (VC6: if (!x) A else B)
            // (2026-12-14: written == 1 first; its push is cross-jumped into the plain-object push below)
            if (((StNodeKind*)node)->kind == 1) {
                VEC(preloadObjs).PushBack(p);
            } else if (((StNodeKind*)node)->kind == 2) {
                StCityLight* light = new StCityLight(node, &texCache, &sprite6b4, &sprite788);
                VEC(preloadObjs).PushBack(light);
                VEC(sceneObjs).PushBack(light);
                i++;
                continue;
            }
        } else if (_strnicmp(NameOf(p), "split", 5) == 0) {
            AddSplit((PlaceObj*)p); // 2026-12-15 (iteration 237): Stage::AddSplit (was RAW->AddSplit(p))
        } else {
            int kind = ((SceneNode*)p)->name.length;   // "start" is 5 characters long
            if ((kind == 5 || kind == 7) && _strnicmp(NameOf(p), "start", 5) == 0) {
                AddStart((PlaceObj*)p); // 2026-12-15 (iteration 237): Stage::AddStart (was RAW->AddStart(p))
                i++;
                continue;
            }
            if (_strnicmp(NameOf(p), "sign_", 5) == 0) {
                // 2026-12-15 (iteration 240): U40A7B0Owner (was StSign: `*(ScenePoint*)s->pos = `, `memcpy(s->mat, ...)`, s->body, s->f4c).
                // 2026-12-19 (iteration 273): StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner* s = new U40A7B0Owner;`,
                // `s->m_target = new CarBody(...)`, `s->m_target->SetCollision2(...)`, `s->m_target->position = ...`, `s->unk4c = 1.45f;`: commit bf7c959).
                StageSign* s = new StageSign;
                s->pos = ((SceneNode*)p)->position;
                memcpy(&s->mat, &((SceneNode*)p)->local, 0x40);
                StF3 ext; ext.v[0] = 250.0f; ext.v[1] = 200.0f; ext.v[2] = 250.0f;
                StMix c((int*)&((SceneNode*)p)->boundsA.c);
                c.b = ((SceneNode*)p)->boundsA.a.y * DAT_004e13c4 + ((SceneNode*)p)->boundsA.b.y * DAT_004e1390;
                s->body = new CarBody((const ModelObject*)p, 150.0f, (const RawVec3*)ext.v, (const RawVec3*)&((SceneNode*)p)->boundsA.c);
                s->body->SetCollision2((ModelObject*)p);
                s->body->position = ((SceneNode*)p)->position;
                s->drag = 1.45f;
                s->Sync();
                VECT(StSignVec, this, signs).push_back(s);
            } else if (_strnicmp(NameOf(p), "checkpoint", 10) == 0) {
                // 2026-12-15 (iteration 240): U40A7B0Owner (was StSign: `*(ScenePoint*)s->pos = `, `memcpy(s->mat, ...)`, s->body, s->f4c).
                // 2026-12-19 (iteration 273): StageSign, m_target = body, unk4c = drag (previous lines `U40A7B0Owner* s = new U40A7B0Owner;`,
                // `s->m_target = new CarBody(...)`, `s->m_target->SetCollision3(...)`, `s->m_target->position = ...`, `s->unk4c = 1.45f;`: commit bf7c959).
                StageSign* s = new StageSign;
                s->pos = ((SceneNode*)p)->position;
                memcpy(&s->mat, &((SceneNode*)p)->local, 0x40);
                StF3 ext; ext.v[0] = 100.0f; ext.v[1] = 100.0f; ext.v[2] = 100.0f;
                s->body = new CarBody((const ModelObject*)p, 25.0f, (const RawVec3*)ext.v, (const RawVec3*)&((SceneNode*)p)->boundsA.c);
                s->body->SetCollision3((ModelObject*)p);
                s->body->position = ((SceneNode*)p)->position;
                s->drag = 1.45f;
                s->Sync();
                VECT(StSignVec, this, signs).push_back(s);
            } else {
                if ((((SceneNode*)p)->flags & lodMask) == 0)
                    VEC(preloadObjs).PushBack(p);
            }
        }
        i++;
    }

    // grid from the model bounds
    *(ScenePoint*)&vec164 = *(ScenePoint*)&mf1.bounds[0];
    *(ScenePoint*)&vec170 = *(ScenePoint*)&mf1.bounds[3];
    *(ScenePoint*)&vec188 = *(ScenePoint*)&mf1.bounds[6];
    gridCols = RoundF((vec170.x - vec164.x) / vec188.x + DAT_004e138c);
    gridRows = RoundF((vec170.z - vec164.z) / vec188.z + DAT_004e138c);
    vec170.x = (float)gridCols * vec188.x + vec164.x;
    vec170.z = (float)gridRows * vec188.z + vec164.z;
    *(ScenePoint*)&vec17c = *(ScenePoint*)&vec170 - *(ScenePoint*)&vec164;
    int cells = gridRows * gridCols;
    {
        cells19c = new StageLoader[cells];
    }
    {
        ScenePoint c(*(ScenePoint*)&vec164);
        c.x = vec188.x * DAT_004e138c + c.x;
        float z = vec188.z * DAT_004e138c + c.z;
        for (int r = 0; r < gridRows; r++) {
            float x = c.x;
            for (int cc = 0; cc < gridCols; cc++) {
                StageLoader* cell = &cells19c[r * gridCols + cc];
                cell->x = x;
                cell->y = 0.0f;
                cell->z = z;
                x += vec188.x;
            }
            z += vec188.z;
        }
    }
    DEBUG_LOG("Create track blocks");
    for (n = 0; n < VEC(blockObjs).size(); n++) {
        // 2026-12-15 (iteration 240): StageDerived (was `StGridEntry* e = new StGridEntry(VEC(blockObjs)[n]);`, node read as `(SceneNode*)e->d[1]`).
        StageDerived* e = new StageDerived(blockObjs.first[n]);
        VECT(StEntryVec, this, gridEntries).PushBack(e);
        StageLoader* cell = Cell((float*)&e->node->boundsA.c);
        cell->entries.PushBack(e);
    }

    // collision model (c.bmf)
    DEBUG_LOG("Import collision data");
    StPathLate colModel(root);
    colModel += "models/stage";
    colModel += _itoa(stageCount, DAT_00508440, 10);
    colModel += "c.bmf";
    StModelFile mf3(colModel.c_str(), texDir.c_str(), 0, &listac, 0);

    for (i = 0; i < (int)mf3.v48.size(); i++)
    { void* t = mf3.v48[i]; VEC(colObjs48).PushBack(t); }
    for (i = 0; i < (int)mf3.v38.size(); i++) {
        void* t3 = mf3.v38[i]; VEC(colBlocks).PushBack(t3);
        ((StVirt*)VEC(colBlocks)[i])->Prepare(1);
        Progress((LoadScreen*)loadingLabel, i + 1, (int)mf3.v38.size(), DAT_00508480);
    }
    DEBUG_LOG("Create collision blocks");
    for (n = 0; n < VEC(colBlocks).size(); n++) {
        void* o = VEC(colBlocks)[n];
#if 0 // 2026-12-15 (iteration 239): ColHolder / ColModel (StColModel / StColTree retired)
        void* m = new StColModel(o, 0);         // the cell/collision lists hold the model pointer itself
        ((StColModel*)m)->Update();
        ((StColModel*)m)->tree->Build(0x10);
#endif
        void* m = new ColHolder((ModelObject*)o, 0); // the cell/collision lists hold the model pointer itself
        ((ColHolder*)m)->Update();
        ((ColHolder*)m)->p->BuildTree(0x10);
        VEC(colModels).PushBack(m);
        StageLoader* cell = Cell((float*)&((SceneNode*)o)->boundsA.c);
        cell->colModels.PushBack(m);
        if (o)
            delete (StVirt*)o;
        Progress((LoadScreen*)loadingLabel, (int)(n + 1), VEC(colBlocks).size(), DAT_00508478);
    }
    DEBUG_LOG("Create collision objects");
    for (i = 0; i < (int)mf3.v28.size(); i++) {
        void* p = mf3.v28[i];
        if (((SceneNode*)p)->type == 1) {
            StMeshMats* mesh = (StMeshMats*)((ModelObject*)p)->meshes.At(0); // 2026-12-15 (iteration 237): was StModelNode
            if (mesh->vertCount == 0) {
                StageLog("FATAL ERROR: collision mesh %s has no vertices.", NameOf(p));
                throw StLogicError(StMsg("collision mesh %s has no vertices", NameOf(p)));
            }
            if (mesh->triCount == 0) {
                StageLog("FATAL ERROR: collision mesh %s has no triangles.", NameOf(p));
                throw StLogicError(StMsg("collision mesh %s has no triangles", NameOf(p)));
            }
            ((StVirt*)p)->Prepare(1);
            ColHolder* m = new ColHolder((ModelObject*)p, 0); // 2026-12-15 (iteration 239): was StColModel (m->tree was the StColTree view)
            m->Update();
            m->p->BuildTree(0x10);
            if (m->p->pad24 == 0)            // 2026-12-15 (iteration 239): was ((StColTreeStats*)m->tree)->unk24
                StageLog("ERROR: collision mesh %s has degenerate triangles.", NameOf(p));
            StageLoader* cell = Cell((float*)&((SceneNode*)p)->boundsA.c);
            cell->colModels.PushBack(m);
            VEC(colModels).PushBack(m);
        }
        if (p)
            delete (StVirt*)p;
        Progress((LoadScreen*)loadingLabel, i + 1, (int)mf3.v28.size(), DAT_00508470);
    }

    DEBUG_LOG("Load resetpoints");
    // 2026-12-15 (iteration 234): F414b20 is Stage::LoadReset (StageResetLoader view retired); old line: RAW->F414b20();
    LoadReset();
    // 2026-12-15 (iteration 234): Stage::LoadSoundFiles (StStageRaw::F416260 retired); old line: RAW->F416260();
    LoadSoundFiles();
    DEBUG_LOG("Build objects");
    RAW->Build();
    DEBUG_LOG("Build pvs");
    RAW->Fill();
    ScanEffects();
    // 2026-12-15 (iteration 240): Stage::LoadSounds 0x415370; old line: RAW->F415370();
    LoadSounds();
    DEBUG_LOG("Add objects to buffer");
    // 2026-12-15 (iteration 239): ModelCacheState takes the objects as ModelObject (the vector view was std::vector<void*>, the arguments void*)
    modelCache.Preload(*(std::vector<ModelObject*>*)&VEC(preloadObjs));
    for (n = 0; n < VEC(blockObjs).size(); n++)
        modelCache.Release(blockObjs.first[n]);
    modelCache.Release((ModelObject*)obj18);
    RestoreSceneControlWord(fpcw);
    DEBUG_LOG("init environment");
    // 2026-12-15 (iteration 234): Stage::InitEnvironment (texDir's StPath and FlareString are both std::string stand-ins); old line:
    // RAW->SetTextures((const std::string*)&texDir);
    // 2026-12-21 (iteration 286): the cast goes with a header change (InitEnvironment / MissingText2 on `const StPath&`, measured byte-identical in a scratch copy; NOTES iteration 286).
    // 2026-12-21 (iteration 286): StPath (texDir's type) instead of FlareString -- the cast at Stage::Stage's call is retired; all 42 functions of src/unk_40c790.cpp and the 110 in the other stage.h TUs identical. Old line (commit b870862):
    // InitEnvironment(*(const FlareString*)&texDir);
    InitEnvironment(texDir);
    AiPath* path = new AiPath;
    aiPath = path;
    if (d != 0) {
        StPathFull ai(root);
        ai += "data/stage";
        ai += _itoa(stageCount, DAT_00508440, 10);
        ai += ".ai";
        DEBUG_LOG("load aidata: %s", ai.c_str());
        path->Load(ai.c_str());
        DEBUG_LOG("aidata ok");
    }
    // 2026-12-15 (iteration 234): the real Stage members (StStageRaw::LoadAnimals / Finish were views of Stage::Load / Reset); old lines:
    // RAW->LoadAnimals();
    // RAW->Finish();
    Load();
    Reset();

}


// FUNCTION: RALLYTROPHY 0x40eb80
// SYMBOL: ??1StageSceneOut@@QAE@XZ
// Out-of-line copy of the inline StageScene destructor (the unwind thunks of Stage's constructor and destructor call
// it); the ten empty-destructor members reproduce the original unwind state 9 for the member at 0x7c.
class StageSceneOut {
public:
    ~StageSceneOut();
#if 0 // 2026-12-15 (iteration 219): the members are StageScene's now (unk_40c830.h)
    BYTE pad0[0x28 - 10];
    SceneDt dt0, dt1, dt2, dt3, dt4, dt5, dt6, dt7, dt8, dt9;
    BYTE pad28[0x7c - 0x28];
    SceneObj7c obj7c;
#endif
    BYTE pad0[8];
    SceneDt4 m08;
    SceneDt12 m0c, m18, m24, m30, m3c;
    SceneDt8 m48, m50;
    SceneDt16 m58;
    SceneDt20 m68;
    SceneObj7c obj7c;
};
StageSceneOut::~StageSceneOut()
{
}

// FUNCTION: RALLYTROPHY 0x40ebc0
// The body deletes the owned objects in the original's order; the member destruction that follows is generated
// from the layout in stage.h (states 41..0, StageScene's destructor inlined with states 42-51).
Stage::~Stage()
{
    delete[] cells19c;
    unsigned int i;
    for (i = 0; i < sceneObjs.Size(); i++) {
        SceneNode* e = sceneObjs.first[i];
        if (e)
            delete e;
    }
    for (i = 0; i < blockObjs.Size(); i++) {
        ModelObject* e = blockObjs.first[i];
        if (e)
            delete e;
    }
    for (i = 0; i < gridEntries.size(); i++) {
        SVirtual* e = gridEntries[i];
        if (e)
            delete e;
    }
    for (i = 0; i < objs144.size(); i++) {
        SVirtual* e = objs144[i];
        if (e)
            delete e;
    }
    for (i = 0; i < colModels.size(); i++) {
        delete colModels[i];
    }
    for (i = 0; i < signs.Size(); i++) {
        delete signs.first[i];
    }
    delete owned13a4;
    if (obj18)
        delete obj18;
    delete sky;
    if (obj6b0)
        delete obj6b0;
    // 2026-12-15 (iteration 229): list98 stays StList<StNodeD> (probes in analysis/NOTES.md iteration 229: List<Sprite*> gives 1974 bytes; ObjectList<Sprite*> makes ~Stage exact but breaks ModelFile::ReadMaterial).
    while (list98.head)
        list98.RemoveNodeDelete(list98.head);
    while (listac.head)
        listac.RemoveNodeDelete(listac.head);
    while (listc0.head)
        listc0.RemoveNodeDelete(listc0.head);
    delete sprite9e0;
    delete sprite9dc;
    delete[] arra08;
    delete aiPath;
    // 2026-12-15 (iteration 237): ambientTrack / ambient / ambientCount / eventSample were sound15f8 / sounds15fc / soundCount1600 / sample
    if (ambientTrack) {
        Sample* sample = ambientTrack->sample;
        DAT_0056b0b0->ReleaseSample(sample);
    }
    delete ambientTrack;
    for (int k = 0; k < ambientCount; k++) {
        DAT_0056b0b0->ReleaseSample(ambient[k].eventSample);
    }
    delete[] ambient;
    delete[] npfRecs;   // 2026-12-15 (iteration 234): was signs24c8
    delete[] sounds24d4;
}


// NONMATCHING: RALLYTROPHY 0x40f390
// reason: built 2370 vs 2340 bytes, frame 0x80 vs 0x78, 411 insns differ (844 insdiff lines); regalloc: orig keeps gx/gy in eax/edx and cell in ebx, ours gx in edi.
// 2026-12-08: removed the five `*(volatile float*)&diag` reads (plain diag): 2370 bytes / 2150 differing, identical to the volatile version (steering bought nothing).
// Tried 2026-10/11: decl order, this-> direct, pointer-walk/count-down loops, volatile g, cols/rows locals, rd at function scope, cell at function scope, diag sqrt operand orders (no effect).
// Residual: gx/cell slots swapped (orig gx -0x1c, cell -0x2c), diag prologue fld order, loop-2 obj spilled to its own slot (frame +8).
// 2026-11-17: `Vec3Slot p` declared at the top of the type-list loop body (before obj), not inside the != 2 arm: 521 -> 411 insns, invW/invH slots match.
// 2026-12-05 (math.h f-wrapper sweep): no gain: sqrtf at all three sites gives 674 -> 670 insdiff lines but 2148 -> 2149 bytes (size gap +30 unchanged); not kept.
// 2026-12-06 (vector sweep, not kept): the cell is a StageLoader (0xb0 bytes, std::vector<int> w0..w4 at 0x60..0xa0; the raw size/index forms match the original's size() shape). Any std::vector inline in this function (w0.size() in the loop heads only, or operator[] only) stops VC6 strength-reducing the inner x/y loops that the original strength-reduces: 2370 -> 2110..2145 bytes (orig 2340), 411 -> 606..624 insns. So the original did not call vector inlines here.
// 2026-12-06 (rung 10, Sonnet, ~60 compiles): 674 -> 628 insdiff --norm lines (bytes still 2370 vs 2340). Levers kept: `x1 > g->cols` / `y1 > g->rows` operand order (-30 lines) and `float dx = FV(c, 0); dx -= FV(obj, ..);` split subtraction in all five loops (-16; gives the original's fld c / fsub obj). Findings: the header-vector conversion does not apply here (FillCells touches no records48/records2c; GridPtrVec is Build-only); typed StageLoader/GridCell vectors (all five lists or loop 1 only) again lose the inner-loop strength reduction (2109..2142 bytes, 960-1050 lines) because VC6 then enregisters cell/obj/this instead of the original's cell(ebx)/x0(edi)/cell-ptr(esi): the real gap is register priority (orig keeps cell in ebx and gx in eax/[ebp-0x1c]; ours gx in edi, cell spilled). No effect: register/const BYTE* cell, address-taken gx, hoisted/reordered gx/gy/i decls, int i, alias cell copies, CellAt forceinline helper, obj/lim as function-scope variables, operand-swapped radius+obj sums, ch/cw diag forms. A `#define obj <elem->node expr>` in loop 2 (no named obj) gives 619 lines/2367 bytes but is a re-read hack, not kept.
// 2026-12-09 (rung 2, ~200 compiles): loop 2 d2 as `dx = FV(c,0)-p.x; dy = FV(c,8)-p.z; dx*dx+dy*dy` (the original's fld c/fsub p order) and loop-2 bounds order x0,y1,x1,y0 (24 orders tried per loop): 518 -> 504 insdiff --norm lines, 2150 -> 2091 differing, size 2370 -> 2367. No effect: cw/ch/diag operand forms, gx/cell/gy declaration forms and positions, struct {y,x} for gx/gy, volatile/address-taken gx, extra cell reads, p position (arm/function/cell scope: 627-666 lines). Cause left: the original keeps cell in ebx and gx in memory/eax, ours puts gx in edi (frame 0x80 vs 0x78; loop-2 obj in ebx then spilled).
// 2026-12-09 (iteration 120, rung 3b, ~75 compiles): diag as `float s = ch * ch; s += cw * cw; sqrt(s)` (accumulated form) fixes the diag prologue hunk: 504 -> 502 insdiff --norm lines, 2091 -> 2090 differing, size unchanged 2367 (kept, natural). Also with `lim = diag; lim *= K; lim += r;` in all five loops: 484 lines (diag-first fld order) but not kept (steering, no byte gain). Found: `x1 = x0 + nx * 2` (fewer gx refs) flips cell into ebx and g into edi/ecx (all x: 651 lines, subsets 482-733, best mask loops {2,3,5} 482 at 2371), so the cell/gx priority is count-sensitive, but g then leaves esi and the prologue differs; same for y1 = y0 + ny*2 (742-792). No effect: (void)cell refs, duplicated head tests (folded), gx/gy decl forms (in-loop, for-init), cell index operand order, volatile gx/gy/cell (610-750 worse), i++ once after if/else (616), lim operand order/double/after-loop square/volatile square, double ch/cw. Left: cell(ebx)/gx register choice with g kept in esi at entry; loop-2 lim fp block scheduled around the XformT arg setup (orig contiguous); else-arm i++ tail.
// 2026-12-14 (iteration 147, rung 3b, ~100 compiles): 771 -> 644 insdiff --norm lines, 2090 -> 1694 differing, size 2367 -> 2349 (gap +27 -> +9). Kept (natural): ch declared before cw (diag prologue fld order); 0.5f/1.0f/100.0f/25.0f literals for DAT_004e138c/1348/13d4/13d0 (exe values; lim's fld diag; fmul const); loop 1/2 obj typed SceneNode* (boundsA.c/.d, type, local.m, position: g->radius now loaded first); the five lists read as StageIntVec Size()/first[i] through the CellLists view (gx/cell slots -0x1c/-0x2c and esi=g at entry now as original); loop-2 `Vec3Slot p` declared right before X87XformT inside the != 2 arm (frame and the else arm's missing EH store as original, state-0 store placement). No gain: separate loop counters, one i++ after the if/else, int i, x0/x1/y0/y1 orders in loops 1/3, else-arm c forms (c + 0xc in loop, k index, CellLists step), RoundF as one __asm block/inline, margin as a plain float copy (+1 byte), this vs g, cell index forms, diag from g-> directly; real std::vector size() (StageLoader w0..w4) still loses the strength reduction (2142 bytes); retyping StageLoader::w0..w4 as StageIntVec breaks a matched ctor/dtor in unk_40c280.cpp. Left: register names in the list loops (orig cell ebx, i ecx, list begin esi, x0 edi; ours cell edi, i esi, begin ecx, x0 ebx), frame 0x7c vs 0x78, else-arm c init before the n test and n in a register.
// Merge review 2026-12-14 (iteration 147): merged as reported. CellLists is a second view of the StageLoader cell layout (pad[0x60] + StageIntVec list[5]); it replaces ten raw IV(cell, 0x64..0xa8) offsets. The clean fix (StageLoader::w0..w4 as StageIntVec) breaks a matched ctor/dtor in unk_40c280.cpp.
// 2026-12-14 (iteration 156, rung 3b, ~16 compiles): loop-2 arms written `if (obj->type == 2) { all-cells arm } else { transform arm }` (arm order swapped, same behaviour): size 2349 -> 2342 (gap +9 -> +2), differing 1694 -> 1682, insdiff --norm 644 -> 661 (arm layout now differs from the original, which has the != 2 arm first). Kept (natural). No gain: for-header i++ with no per-arm i++ (+20..+30 bytes), else loop as if(n>0)+do/while (+21), else loop with c in the for header (identical), named dist temp before InsertA (+12), `int ent = list[1].first[i]` local (626 lines but 2128 differing, not kept), cols*rows operand order. Left: i/cell/n register assignment in the list-2 loop (orig i edi, cell ebx, n spilled), InsertA arg evaluation order (orig loads obj then entry before the fsub).
// 2026-12-14 merge review: NOT kept: the swapped arms invert the original's block layout (the original lays out the != 2 arm first) and insdiff rose 644 -> 661; size alone does not justify it.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at all three sites: no change.
void StageGrid::FillCells()
{
    StageGrid* g = this;
    float invW = 1.0f / g->cellW;
    int mbits = *(int*)&DAT_004e13b4;
    float margin = *(float*)&mbits;
    int gy = 0, gx;
    float invH = 1.0f / g->cellH;
    float ch = g->cellH;
    float cw = g->cellW;
    float s = ch * ch;
    s += cw * cw;
    float diag = (float)sqrt(s);
    for (; gy < g->rows; gy++) {
        for (gx = 0; gx < g->cols; gx++) {
            CellLists* cell = (CellLists*)g->cells + (g->cols * gy + gx);
            unsigned int i;
            for (i = 0; i < cell->list[0].Size(); i++) {
                SceneNode* obj = ((GridNodeRef*)cell->list[0].first[i])->node;
                float r = g->radius + obj->boundsA.d;
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++) {
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = ((StageLoader*)c)->x; dx -= obj->boundsA.c.x;
                        float dy = ((StageLoader*)c)->z; dy -= obj->boundsA.c.z;
                        float d2 = dx * dx + dy * dy;
                        if (d2 < lim)
                            ((TimedLists*)(c + 0xc))->InsertB(cell->list[0].first[i], (float)sqrt(d2) - obj->boundsA.d);
                    }
                }
            }
            for (i = 0; i < cell->list[1].Size(); ) {
                SceneNode* obj = ((GridNodeRef*)cell->list[1].first[i])->node;
                if (obj->type != 2) {
                    float r = g->radius + obj->boundsA.d;
                    float rd = r + diag;
                    int nx = RoundF(rd * invW) + 1;
                    int ny = RoundF(rd * invH) + 1;
                    int x0 = gx - nx;
                    int y1 = gy + ny;
                    int x1 = nx + gx;
                    int y0 = gy - ny;
                    if (x0 < 0) x0 = 0;
                    if (x1 > g->cols) x1 = g->cols;
                    if (y0 < 0) y0 = 0;
                    if (y1 > g->rows) y1 = g->rows;
                    float lim = diag * 0.5f + r;
                    lim = lim * lim;
                    // 2026-12-22 (iteration 288): p is Vec3 (Vec3Slot is the spline parameter block). Previous line (commit 616d4ef): `Vec3Slot p;`.
                    Vec3 p;
                    X87XformT(&p.x, &obj->boundsA.c.x, obj->local.m, &obj->position.x);
                    int y, x;
                    for (y = y0; y < y1; y++) {
                        for (x = x0; x < x1; x++) {
                            BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                            float dx = ((StageLoader*)c)->x - p.x;
                            float dy = ((StageLoader*)c)->z - p.z;
                            float d2 = dx * dx + dy * dy;
                            if (d2 < lim)
                                ((TimedLists*)(c + 0xc))->InsertA(cell->list[1].first[i], (float)sqrt(d2) - obj->boundsA.d);
                        }
                    }
                    i++;
                } else {
                    int n = g->rows * g->cols;
                    BYTE* c = g->cells + 0xc;
                    for (; n > 0; n--) {
                        ((TimedLists*)c)->InsertA(cell->list[1].first[i], 0.0f);
                        c += 0xb0;
                    }
                    i++;
                }
            }
            for (i = 0; i < cell->list[2].Size(); i++) {
                int obj = cell->list[2].first[i];
                float r = margin + ((StGridCircle*)obj)->radius;
                int nx = RoundF((r + diag) * invW) + 1;
                int ny = RoundF((r + diag) * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + r;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = ((StageLoader*)c)->x; dx -= ((StGridCircle*)obj)->x;
                        float dy = ((StageLoader*)c)->z; dy -= ((StGridCircle*)obj)->z;
                        if (dx * dx + dy * dy < lim)
                            ((TimedLists*)(c + 0xc))->PushC(obj);
                    }
            }
            for (i = 0; i < cell->list[3].Size(); i++) {
                float rd = diag;
                int obj = cell->list[3].first[i];
                rd += 100.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + 100.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = ((StageLoader*)c)->x; dx -= ((StGridPoint30*)obj)->x;
                        float dy = ((StageLoader*)c)->z; dy -= ((StGridPoint30*)obj)->z;
                        if (dx * dx + dy * dy < lim)
                            ((TimedLists*)(c + 0xc))->PushD(obj);
                    }
            }
            for (i = 0; i < cell->list[4].Size(); i++) {
                float rd = diag;
                int obj = cell->list[4].first[i];
                rd += 25.0f;
                int nx = RoundF(rd * invW) + 1;
                int ny = RoundF(rd * invH) + 1;
                int x0 = gx - nx, x1 = nx + gx;
                int y0 = gy - ny, y1 = gy + ny;
                if (x0 < 0) x0 = 0;
                if (x1 > g->cols) x1 = g->cols;
                if (y0 < 0) y0 = 0;
                if (y1 > g->rows) y1 = g->rows;
                float lim = diag * 0.5f + 25.0f;
                lim = lim * lim;
                int y, x;
                for (y = y0; y < y1; y++)
                    for (x = x0; x < x1; x++) {
                        BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                        float dx = ((StageLoader*)c)->x; dx -= ((SceneNode*)obj)->position.x;
                        float dy = ((StageLoader*)c)->z; dy -= ((SceneNode*)obj)->position.z;
                        if (dx * dx + dy * dy < lim)
                            ((StageVecs5*)(c + 0xc))->InsertBack5(obj);
                    }
            }
        }
    }
}

// Stage object-grid build (0x40fcc0).


struct GridRefPad;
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

#pragma optimize("a", off)
// NONMATCHING: RALLYTROPHY 0x40fcc0
// 1720 vs 1716 bytes: logic, calls and x87 blocks match; inline-asm helper argument stack slots and the loop-invariant ebx=0 register differ.
// Tried 2026-10-30 night: 292->187 via `float r2 = rr*rr; if (len < r2)` and local GridPtrVec* r/a for the two Ins calls; loop forms/goto/declaration order/pragma flags (a,g,w,t,y,s) no effect; still differs: original loops are unrotated (head test once, i/ebx=0 in regs) and GridInsert block layout/slots.
// Tried 2026-11-01 re-pass: ~25 variants (while/for-header/goto loop heads, volatile zero local for the ebx=0 compare, i/made/attached/ScenePoint/r,a declaration order, self pointer, ++i in progress expr, volatile flags, len-after-r2); none below 187 insns differ; still differs: loop-head layout (original unrotated, i in ecx, ebx=0 live) and GridInsert block layout.
// 2026-11-13 pass: 187 -> 87 insns differ (1722 -> 1709 bytes): loops as `while (1)` + break (unrotated), `++k` in progress expr, GridInsert std::max(1,s) order, e/P!=f/last=e+1 forms, per-loop v=&c->records..; left: ecx/eax regs for nodeFirst[k]->node, branch-3 `mov ecx,eax; add eax,-4` vs lea.
// 2026-11-17: 92 -> 84 insns (1709 -> 1710 bytes): k shares i (one loop var), allRefs.Ins direct, GridInsert f=last;--f. Left: i/made slot swap (made outranks i), orig `mov ebx,eax` nodeFirst copy, `add eax,-4` vs lea/sub (VC6 normalizes += -1 forms), j*0x48 operand order.
// 2026-11-18: 21 -> 19 insdiff --norm lines: first-loop body wrapped in { } with `i++` after the closing brace (store lands after the ScenePoint dtor state reset, fixes H3). Failed: add -4 vs sub -4 (f-1, f+=-1, char/unsigned casts, M param, helper Adv, lea forms: VC6 always emits sub/lea), nodeFirst copy ebx (local nf, helper Front, g/n locals), Slot3 element reg (n/g locals), allRefs.Ins via local a/e (worse), made declared inside block (no change norm, raw worse).
// 2026-11-18 round 2: real std::vector<int>::insert(end(),1,x) / push_back / std::copy_backward(P, last-M, last) / CB() helper / M param / static const 1: all keep `lea eax,[ecx-4]` or `sub eax,4` (real insert: 501 lines, push_back 316). `add eax,-4` appears in matched RecPool::Grow only for the Ucopy(last-M,..) call argument.
// 2026-12-06 (rung 10, Sonnet): 19 -> 2 insdiff --norm hunks (1714 -> 1716 bytes = original size, 1200 -> 29 differing bytes). Levers: the three hand twin pairs (objFirst/objLast, cell and grid nodeFirst/nodeLast) are real std::vector members (header), so `i >= objs.size()`, `!cell->nodes.empty()`, `nodes.front()->node` give the original's size()/empty() shapes and the `mov ebx,eax` copy; refs/allRefs are a GridRefVec (std::vector<GridRef*> + out-of-line Ins 0x4bc680) used as `GridRefVec* r = &cell->refs; r->Ins(r->end(), 1, made)` and the same through a local `a` for allRefs (local this pointers give the original's lea-ecx-before-push-1 order); second loop `unsigned int n = nodes.size();` before `++i` in the progress expression. Only left: both GridInsert `last - 1` sites emit `sub eax,4` where the original has `add eax,-4` (re-tried f--, f -= 1, &f[-1], f + (-1), char/int casts, d - 1, real std::copy_backward: no change).
// 2026-12-06 rung 10 corpus pass (~45 compiles, still 29 bytes): every in-place form of `f = last - 1` (f += -1, f + -1, unsigned/int M variables, GridInsert taking `unsigned M` like the real insert(P, M, X), char* arithmetic, own copy_backward template, forceinline Minus/Back helpers) compiles to `sub eax,4`; forms that name the source separately (d - 1, last - 1 into a new variable) give `lea eax,[ecx-4]` (478 differing bytes). The corpus shows `add reg,-4` only as the pushed ARGUMENT `last - 1` of the _Ucopy call (RecSlot/HashPool/TimedLists vectors), never for a loop-entry pointer; real vector<int> copy_backward (TimedLists::PushC 0x40b560) emits lea. VC6 insert reads _Last directly: `_Ucopy(_Last - _M, _Last, _Last); copy_backward(_P, _Last - _M, _Last); fill(_P, _P + _M, _X); _Last += _M;`.
// 2026-12-08 (z1, ~55 compiles, 29 -> 12 differing bytes at 1716): loop 1 var i, loop 2 reuses i (store to home), loops 3/4 share ONE other var `k` (i/k split fixes loops 3-4 register style and i/made/rec slot sharing); made declared in its block; GridFrac inline helper (no effect). Left: fild temp slot (orig [ebp-0x14], ours -0x34 / i home -0x10), `push ecx` vs fidiv order in loop 2, two `add eax,-4` vs `sub eax,4`. Failed: loop-2 own var q/k (loops 3-4 register style flips, 360+), int done locals, j/m ints (39). (Merge 2026-12-08: the no-effect GridFrac helper was dropped, still 12.)
// 2026-12-08 (a2, ~12 compiles, still 12 at 1716): function-scope int temp t/u for the fild value (t = i + 1 / t = ++i, one or two vars), function-scope n, `++i;` before the division (34), (float)(int)n / int n / inline nodes.size() / (i + 1) in loop 2 (773-826, size drops): no change in the fild slot or push ecx order.
// 2026-12-08 (q5, rung 7, ~5 compiles, still 12 at 1716): LoadSpan-typed forceinline Frac(int done, int total, const LoadSpan&) for both progress expressions (size 1704, 1168 differing: inlined param slots reshuffle registers); named int d1/d2 for the fild value (no change). fild temp [ebp-0x14] vs ours and `push ecx` order and two `add eax,-4` remain.
// 2026-12-08 (q5 pass 2, ~60 more compiles, still 12 at 1716): findings: original fild temp [ebp-0x14] shares the slot of the XformT/Slot3 argument temps and loop-3 x; ours is a late compiler temp (-0x34; loop 2 uses the i home). Progress expression forms (start-first, span-first, reciprocal, parenthesised, (int)n, implicit n, const n, int n, i+1 then i++): same 12 or 350-900 worse. Scopes: made at body/function scope (35/51), temp/done int locals at function/block scope (folded away by VC6), blocks around loop 1/2/both, k inside loops, i/k declaration order: no change. `add eax,-4`: negative int variable, static const -1, unsigned M, (int)f - 4, f--, &last[-1], last-1 first (467): no change; GridPtrVec/GridInsert retyped to BYTE** elements (records are BYTE* addresses): still 12.
// 2026-12-09 (slot pass, ~14 compiles, still 12 at 1716): the original's loop 2 var is a pure register (esi, no home store) so its fild temp is [ebp-0x14]; a separate `q` for loop 2 fixes both loop-2 hunks (fild slot and push ecx order) but loop 4 then loads the records2c base straight into eax (orig: via esi), 362+ bytes and size 1714, for any k/i/q/m mix in loops 3-4. SetProgress after the block's closing brace: EH-state store moves (worse).
// 2026-12-09 (rung 5, brute force, ~330 compiles, still 12 at 1716): permute.py 2 seeds x 40 rounds, declorder.py (nothing to permute), reorder.py (source order already best), 11 hand variants (Slot3 temp, loop-4 while form, unsigned/int loop compares, 0x2c*k operand order, len term order, bool attached, record decl order, nodes.size() inline): none below 12.
// 2026-12-09 (rung 6, context, ~105 compiles, still 12 at 1716, FillCells unchanged 2091): not a symbol-table reactor: 0..30 unused typedefs at file top, after the last include, and 0..30 external dummy functions before Build change no byte. Also no effect: pragma optimize a/w/on/removed, GridInsert inline/extern forceinline/template, naked function before Build or before FillCells, extra function after Build; only `static` (non-inline) GridInsert changes it (1562 bytes, size 1015).
// 2026-12-13 (iteration 126, rung 3b, ~80 compiles, still 12 at 1716, FillCells unchanged 2090): `add eax,-4` occurs in the whole exe only at these two sites plus 22 `push eax; push eax; add eax,-4; push eax` Ucopy(last - M) arguments; every other insert's loop entry is `mov edx,[esi+8]; lea eax,[edx-4]; mov ecx,edx` (temp in edx, d copied after). With unsigned M: `d = last; f = last - M` / for-init / std::copy_backward / own CopyBack(F,X,L) arg orders / retyped d / register / (void) refs / split --d;--f all give `mov ecx,[esi+8]; lea eax,[ecx-4]` (load lands in d, 467); `f = last - M; d = f + M` and CopyBack(P, last - M, M) put the load in f but emit `sub eax,4; lea ecx,[eax+4]` (368); in-place f -= M / f += -M / f = f + (0 - M) / (unsigned)-1: sub. Fild slot: loop-2 q (block or function scope, any i/q/k decl order) puts q's home with cell at -0x34 and loop 1's temp follows it (orig: both at -0x14 with x); q + i for loops 3-4 fixes all slots except the fild temps but moves the register base from loop 4 to loop 3 (371); records2c base spellings (i lever) do not move it; a function-scope address-taken int x shared by the fild and loops 3-4 grows the frame (789+).
// original: FUN_0040fcc0
// 2026-12-13 (iteration 131, rung 3b, ~50 compiles + probes, 12 -> 8 at 1716, insdiff --norm 6 -> 4, FillCells unchanged 2090): kept (natural): a function-scope `done` count used as the loop-1 progress value (`done = i + 1;` before SetProgress) and as the loop-2 counter, with i back for loops 3-4 (drops k). This fixes loop 2's push ecx order and keeps loop 4's register records base (the lead's q-only form moved it to loop 3, 371; `done + 1` then `done++` in loop 2 brings that back, 371). Left: both filds at -0x34 (done's home and loop 1's codegen temp share the cell/new-temp slot; orig -0x14 with f/x), two `sub eax,4`. Probes (scratch/probe): a fild home or int->float codegen temp (count 2) joins the LAST-created compatible slot in simple functions, but in an EH loop it gets a new slot; here only the cell slot is compatible, so the loop-1 memory locals in -0x30..-0x14 block it. No effect on the slot: done int/unsigned, declared before/after i or in one declarator, statement vs in-expression `done = i + 1`, SetProgress outside the block (EH store moves, 62), for-form loop 2, `++done;` statement, cell function-scope and reused in loops 3-4, new via inline helper; done shared with loop-3 x grows the frame (1745). add -4: probes show `add eax,-4` is VC6's `lea eax,[eax-4]` peephole (pushed Ucopy argument: CSE temp dies into the new value); the original needs the reloaded last in an anonymous temp copied to d BEFORE f = temp - 1; every form tried (named t, char*/unsigned t, const ref, VecEnd() inline returns, (d = last) - 1, f = d - 1, d = last; f = last - 1) puts the load in d (lea, 463-467) or keeps f in place (sub).
// original: FUN_0040fcc0
// Merge review 2026-12-13: the shared `unsigned int done` (progress value in loop 1 via `done = i + 1`, loop-2 counter)
// is a reuse chosen for the slot (the loop-1 assignment is a one-use temp): steering in a non-exact function, NOT
// merged; saved as a lead (8 bytes). Source unchanged (12 bytes).
// 2026-12-14 (iteration 148, rung 3b, ~60 compiles, still 12 at 1716, FillCells unchanged 2349): FillCells-style typing does not apply: records48/2c as StageIntVec (CellLists list[3]/[4] or cast) changes Size() semantics, 1782 bytes. add -4: original loads last into eax, copies to ecx, then `add eax,-4` (anonymous temp as f base); tried GridInsert with unsigned M (f -= M, f - M, f + (0 - M), char* M*4, (int)M), integer-add form (unsigned)f + 0xfffffffc (VC6 canonicalises to sub), inline copy_backward helper GCB(F,L,X) in all 6 parameter orders / by-pointer getters GLast()/GLastM() / std::copy_backward / const ref to last (all load into ecx + lea, 465-467). Left: two `add eax,-4`, fild/push ecx order (done lead, 8 bytes, unchanged).
// 2026-12-14 (iteration 187, Stage TU, re-measure only): still 12 bytes at 1716, insdiff --norm 3 hunks (two `add eax,-4`, loop-2 `push ecx` before fidiv). Build was in this TU before the 175/183 merges, and the rung-6 context probes (typedefs, dummy functions, pragmas) changed no byte, so the merge angle does not apply; no form left untried in the recorded history.
// 2026-12-15 (iteration 228, rung 1, ~10 compiles): still 12 at 1716. A separate register-only loop-2 counter `q` plus `i` for loops 3-4 fixes BOTH fild slots and the loop-2 push ecx order, but swaps the loop-3/4 base forms (loop 3 gets `mov ebx,[a08]; mov eax,[iv]; add eax,ebx`, loop 4 the folded add): 1716/371, 26 insns; q + k for loops 3-4: only loop 4's `mov esi,[0x24c8]; mov eax,[iv]; add eax,esi` folds (1714/362, 3 hunks with the two add -4). In both: base/offset operand order and real element types (loop 3 Checkpoint* = Stage::arra08 with Cell(&cp->position.x); loop 4 an NpfRec-shaped 0x2c record, pointA at 0x14) change nothing. Header note: StageGrid is a Stage view (count48/records48 = checkpointCount/arra08, records2c/count2c = the .npf NpfRec array at 0x24c8/0x24cc).
// 2026-12-16 (iteration 249, ~45 compiles): still 12 at 1716 (same four hunks). Kept (neutral, same bytes): plain for loops for loops 1 and 2 (no while(1)/break,
// no inner block with i++ after it: the for form keeps the unrotated head and the EH-state store order) and `int i` / `int k` with uncast `(float)(i + 1)` /
// `(float)++i` / `k < count48` (the old body is in `#if 0` below the function). Tried: the natural four-loop form with its own loop-2 counter (`int j`, for
// loop, `(float)(j + 1)`) is the iteration-228 q variant, 371 (loop-2 push order right, both filds at -0x34, loop-3/4 base forms swapped); j/k for loops 3-4
// 381, j declared at the top 371, loop-2 `++j` in the expression 397; loop-variable names (j/q/a/m, k/i/b) change no byte; the TU's own inline
// Progress(label, done, total, phase) (Stage::Stage's helper) for both draws: 817 (float args) / 471 (int args); f or cell declared at the loop-body top: no change,
// d there: 1693. StageGrid -> Stage member conversion not attempted: Build reads Stage's preloadObjs (StVecD<int>), gridEntries/objs144, loadingLabel (int) and
// npfRecs, which need retyping first, and declaring Build in stage.h moves LoadConfig's symbol count (unk_411170.cpp includes stage.h).
// 2026-12-22 (iteration 297, ~30 compiles, nothing kept: 12): NEW, the loop-3 / loop-4 base forms (folded `mov eax,[base]; add
// eax,[iv]` vs `mov reg,[base]; mov eax,[iv]; add eax,reg`) are a COUNT TIE on redundant float parentheses, period 4 and
// independent of where the pairs sit: this source + 1 or 3 pairs (the Draw fraction `((float)++i / (float)n) * span`, the len sum)
// folds loop 4 (1714 B / 356), + 4 pairs is 12 again. The iteration-228 loop-2 counter (`int q; for (q = 0; q < nodes.size(); )
// { nodes[q]..; (float)++q .. }`, loops 3-4 on i) fixes loop 2's `push ecx` but flips both loops (371); q + 3 pairs (Draw
// fractions, nested, or `(d.z * d.z) + (d.y * d.y) + (d.x * d.x)`, the parenthesised-product style of exact CarEmitterB::Render
// 0x479530; also 7, 11 .. 31 pairs) gives 8 (1716 B, raw insdiff 12 lines, x87check 0 differing): only the two fild temps
// (-0x34 vs -0x14) and the two `sub eax,4` are left. Not kept: parentheses picked for a count residue are steering in a
// non-exact function (lead: w1-scratch/leads/stagegrid_q_parens_8bytes.cpp of the iteration-297 session). Do not move the
// count: declarations (`for (int q ..)`, `int i, q;`), `!x` / `== 0`, `d.x = d.x - p.x`, a paren around a leaf. GridInsert
// `int* d = v->last; int* f = d - 1;` at residues 0-3: 463-603 (load lands in d). Residues 3 .. 31: fild slots and sub unchanged.
// 2026-12-22 (iteration 302, c2 slot rule, NOTES): the first loop's fild temp has 2 references and is placed last (-0x34); the original's
// -0x14 is the slot right after the 3-reference group (made, this), so it needs 3 counted references. No natural source found.
void StageGrid::Build()
{
    int i;
    for (i = 0; i < objs.size(); i++) {
        SceneNode* o = objs[i];
        unsigned int fl = o->flags;
        if ((fl & 0x10) == 0) {
            if (o->type != 2 && o->type != 5)
                o->SetFlag04(1);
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
        label->Draw((float)(i + 1) / (float)objs.size() * DAT_00508468.span + DAT_00508468.start);
    }
    int k;
    for (i = 0; i < nodes.size(); ) {
        nodes[i]->node->Slot3();
        unsigned int n = nodes.size();
        label->Draw((float)++i / (float)n * DAT_00508460.span + DAT_00508460.start);
    }
    for (k = 0; k < count48; k++) {
        BYTE* rec = records48 + k * 0x48;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x30));
        GridPtrVec* v = &c->records48;
        GridInsert(v, v->last, x);
    }
    for (k = 0; k < count2c; k++) {
        BYTE* rec = records2c + k * 0x2c;
        int x = (int)rec;
        GridCell* c = Cell((float*)(rec + 0x14));
        GridPtrVec* v = &c->records2c;
        GridInsert(v, v->last, x);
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
                o->SetFlag04(1);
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
#pragma optimize("a", on)   // the pragma above covers StageGrid::Build only (it was at the end of the old file)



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
    for (i = 0; i < blockObjs.Size(); i++) {
        mesh = blockObjs.first[i]->meshes.At(0);
        if (mesh) {
            for (j = 0; j < mesh->chunks.size(); j++)
                LoadEffect((int*)mesh->chunks[j]);
        }
    }
    for (i = 0; i < sceneObjs.Size(); i++) {
        SceneNode*& h = sceneObjs.first[i];
        if (h->type == 1) {
            mesh = ((ModelObject*)sceneObjs.first[i])->meshes.At(0);
            if (mesh) {
                for (j = 0; j < mesh->chunks.size(); j++)
                    LoadEffect((int*)mesh->chunks[j]);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x410470
// SYMBOL: _$E53
void Anchor410470();

// FUNCTION: RALLYTROPHY 0x410480
// SYMBOL: _$E55
void Anchor410480();

// FUNCTION: RALLYTROPHY 0x4104b0
// SYMBOL: _$E58
void Anchor4104b0();

// FUNCTION: RALLYTROPHY 0x4104c0
// SYMBOL: _$E60
void Anchor4104c0();

// FUNCTION: RALLYTROPHY 0x4104f0
// SYMBOL: _$E63
void Anchor4104f0();

// FUNCTION: RALLYTROPHY 0x410500
// SYMBOL: _$E65
void Anchor410500();

// FUNCTION: RALLYTROPHY 0x410530
// SYMBOL: _$E68
void Anchor410530();

// FUNCTION: RALLYTROPHY 0x410540
// SYMBOL: _$E70
void Anchor410540();

// FUNCTION: RALLYTROPHY 0x410570
// SYMBOL: _$E73
void Anchor410570();

// FUNCTION: RALLYTROPHY 0x410580
// SYMBOL: _$E75
void Anchor410580();

// FUNCTION: RALLYTROPHY 0x4105b0
// SYMBOL: _$E78
void Anchor4105b0();

// FUNCTION: RALLYTROPHY 0x4105c0
// SYMBOL: _$E80
void Anchor4105c0();

// FUNCTION: RALLYTROPHY 0x4105f0
// SYMBOL: _$E83
void Anchor4105f0();

// FUNCTION: RALLYTROPHY 0x410600
// SYMBOL: _$E85
void Anchor410600();

// FUNCTION: RALLYTROPHY 0x410630
// SYMBOL: _$E88
void Anchor410630();

// FUNCTION: RALLYTROPHY 0x410640
// SYMBOL: _$E90
void Anchor410640();

// FUNCTION: RALLYTROPHY 0x410670
// SYMBOL: _$E93
void Anchor410670();

// FUNCTION: RALLYTROPHY 0x410680
// SYMBOL: _$E95
void Anchor410680();

// FUNCTION: RALLYTROPHY 0x4106b0
// SYMBOL: _$E98
void Anchor4106b0();

// FUNCTION: RALLYTROPHY 0x4106c0
// SYMBOL: _$E100
void Anchor4106c0();

// FUNCTION: RALLYTROPHY 0x4106f0
// SYMBOL: _$E103
void Anchor4106f0();

// FUNCTION: RALLYTROPHY 0x410700
// SYMBOL: _$E105
void Anchor410700();

// original: FUN_00410720
// NONMATCHING: RALLYTROPHY 0x410720
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("loading lake textures") at the top of the water-texture block (1.00 position): no byte changes (2112/895), not kept.
// Merge review 2026-12-09: merged the waterfall-first arm order only (else-if chain kept, plain return kept): 2101 bytes, insdiff 472 -> 305. NOT merged: plain ifs for the name tests (95 lines with the field-pointer read, 126 without) run compares the original skips (it jumps to the join after a match), and the `const char** pn` field-pointer read in MatName is a one-use pun (steering; 259 with the else-if chain).
// Tried 2026-10-30 night: p reads via volatile pointer (PV) + kindv re-read in waterfall block gave 167->126; kind still not in edi (any non-volatile kind folds the cascade), 2-3 block store order/ push 0x30 placement and Vec2 copy order differ.
// Tried 2026-11-01 re-pass: kind re-read as local in waterfall cmp, shared goto STORE tail for the 3 TexScroller blocks (126->106); address-taken/volatile-ptr kind, volatile-store kind, water-block tail variants no help; still differs: kind not in edi in prologue/cascade, 2/3-river store order (zero stores sit before ds loads in original), water block own store tail merges here, name-string ctor Vec2 copy order.
// 2026-11-16 r26: water loop `int lo = i % 10;` first + `slot[i] =` (idiom: remainder before quotient, no slot++) 106->89 insns, loop now exact; reorder.py found nothing; river2 local texture loads, kind0/kindv init orders (3+3 variants) worse.
// 2026-11-17 (89 insns, unchanged): hunks are a consequence of kind not in edi (ours puts const 5 in edi in river2); no lever: store-group helpers (Z4/F2/Z2/T/O4), early t0/t1 loads, kind re-read/reassign/merged with kind0, m[] group reorders, (kind^5)==0 all 89-104.
// 2026-11-18: H2/H1 retried: `register int kind`, split decl/assign, `kind = kindv; kindv = kind`, switch(kind) all 192/192/193/499 vs baseline 192 (no gain); H3 not reached.
// 2026-11-18 round 2: S1/S2/S4 __forceinline store-group helpers (1.0 x4, 0xf x2, zero x4, zero x2; water 3 groups; waterfall left flat, helpers there +2) 192 -> 166 (raw 172); source order of independent stores is ignored by VC6 (all 120 permutations equal); remaining = kind-in-edi, m[0]/m[1] load + 0xf reg (ecx vs eax), water/waterfall tail merge.
// 2026-11-18 water-tail pass (30 compiles): the two tails are not identical in the original (A: reload,store; B: reload,xor,store) so VC6 cannot merge them; ours merges the water store into the shared STORE tail. Direct PV[5]=new, p[5]=, typed/volatile store casts, StageAnimator* w, MkW forceinline helper, return/goto END in arm, explicit if(w)/else store 0 (+11..+33 bytes, epilogue duplicated), hand-expanded operator new, own PV[5]=new per scroller site (+33): all 172 raw/-17 or worse. Gap unchanged.
// 2026-11-18 LEVER8: one variable `kind` (init m[0x2f], stored to kindv, re-assigned `kind = kindv` inside each waterfall/water arm and again after the waterfall load block) puts kind in edi like the original; PV = plain p (param is already a stack slot). 2111/911 -> 2112/895 bytes (2110/890 with `kind==2` at the sx select but gap 18).
// 2026-12-08 (iteration 81, j6, ~45 compiles): call and store counts equal the original (46 calls, 83 [esi] stores), so no missing statement; the 16-byte gap is the water block's private tail pair (A: reload,store,jmp END; B: reload,xor,store,jmp END) which ours merges into the shared STORE tail: cross-jump runs after register allocation and merges when regs match (ours ecx, original water ecx / shared edx), and the shared reg flips with the register rotation after the river/waterfall texture loads (original loads tex1/tex2 late into eax/ecx with 0xf in ecx; ours hoists tex2 into edx and 0xf into eax). No effect: return/volatile/typed store on the water arm, kind in an int[1] or ref-helper (threads the cascade, +55), kind==2 at the sx select (2110/890, kept), kind reassign moved/removed (+45), tex-load source positions, sx/vx order in the arms, ternary cascade.
// 2026-12-08 steering cleanup: removed volatile `namep` (raw 0xa8 pointer, now m[0x2a] re-read like the other m[] fields) and `volatile int kindv` (plain `kind = 2/3/6`): 2110/890 differing -> 2101/1281. The kindv spill bought the cascade-join reload and ~390 bytes; restore if the rest ever matches.
// 2026-12-08 natural-form pass (4 compiles): MatName(m) forceinline helper for the name-or-default read + else-if cascade: 1281 -> 1278; a break-out cascade gave the same; kind stays unspilled (cascade still threaded).
// 2026-12-08 (iteration 85, n5, ~20 compiles): waterfall block moved last under `if (kind != 2 && kind != 3) { 4/5/6 chain } else { waterfall }` (the original lays the river/water blocks out first, waterfall last, with cmp 2/3 je W): 2101/1278 -> 2107/1260. Kind still threaded through the cascade (arm kind=2 falls straight into the waterfall block) where the original joins and reloads edi from [esp+0x10]; no effect: forceinline EffectKind() helper with single or multiple returns (2098..2143), goto KIND join, struct/int[1]/unsigned/long kind, copy `k2 = kind`. Only volatile blocks the threading.
// 2026-12-09 (iteration 102, w6, ~80 compiles): insdiff --norm 472 -> 95 (2107 -> 2155 bytes, 1260 -> 1261 differing). Two levers: (1) MatName reads the name through a field pointer (`const char** pn`, `*pn ? *pn : default`): VC6 no longer keeps m[0x2a] in edi across the three compares and reloads it per arm like the original (alone 472 -> 313 with else-if); (2) the cascade as three plain ifs and the waterfall block first in source (`if (kind == 2 || kind == 3)`): the layout now matches the original (waterfall block physically last, EH states waterfall 0/1, river1 2/3, river2 4/5, water 6/7). Left: arm 1/2 fall through into the next test (original jmps to the join, but any else-if/goto/do-while/ternary/forceinline-cascade threads the compare away again, 313-318), water arm A/B tails duplicate the epilogue instead of `jmp END` (return/goto END in the arm: no effect), zero-store group scheduling in the river/waterfall blocks. `(unsigned)(kind - 2) > 1` in the else-if form gives 87 but changes the compare shape and the EH state order: not kept. Switch forms 388-497.
// 2026-12-14 (iteration 146, rung 3b, ~42 compiles): insdiff --norm 305 -> 97 (2101 -> 2155 bytes, 1278 -> 1261 differing): cascade back to plain ifs (waterfall-first layout) and MatName reads the name twice through a file-local typed view (MatNameView, no local: VC6 reloads it per compare like the original); GetVector2 results copied by typed fields instead of the EffectUV pun (same code). No effect: else-if with the view (261), flat or reordered river store groups (97-117), tex loads before/after stores, water arm goto END/return variants (A/B tails still clone the epilogue, the +27 bytes), y-before-x or by-value Vec2 copies. Left: arms 1/2 fall into the next compare instead of jmp to the join, river tex-load/0xf register rotation, water tail epilogue clones.
// Merge review 2026-12-14 (iteration 146): kept only the typed ConfigVector2 field copies (de-pun of *(EffectUV*)&): 2101 -> 2107 bytes, 1278 -> 1246 differing, 306 lines. NOT merged again: plain ifs for the name tests (the original jumps to the join after a match; see the 2026-12-09 review) and the MatNameView double read (2167 bytes / 1077 / 259 lines with the else-if chain; a pun view, steering while not exact); the water-arm `return;` is kept.
// 2026-12-14 (iteration 154, rung 3b, ~42 compiles): MatName as `n = name; if (!n) n = default; return n;` and river1 texture loads moved after the tail stores: insdiff --norm 431 -> 412 lines, 1246 -> 1245 differing (2107 bytes unchanged). No effect or worse: C-style `else kind = m[0x2f]` (2098/1298), `!call` tests, double-read MatName via m[] (same as base), field-pointer volatile read (2167/1097/348, steering), river/waterfall TexScroller args read directly (2046..2095, +20 lines), river2 loads late (1253), reversed river tail stores (1239 bytes but 429 lines), waterfall loads late/mid (2159 / same), water m[1] moves, kind==3 selector, unsigned kind. Left: kind not in edi (name reload per compare), arms 1/2 fall into the next compare, water tail epilogue clones.
// 2026-12-22 (iteration 309): the mesh and its material are the real DynamicMesh and Sprite (was int* words: m[0x18] = 0x3f800000 ...): the colours through
// Sprite::SetColor, the name through std::string::c_str(), which re-reads it at each compare as in the original. 2107 -> 2129 B (original 2128), insdiff 366 -> 281 lines.
// The waterfall branch is first in the source (its EH state is 0). Open: the original's first two arms jump to the join before the `kind == 2 || kind == 3` test; VC6
// threads our first arm into the waterfall block, which moves that block up (about 170 of the 281 lines). 120 forms of the kind test (helpers, copies, enum, switch,
// predicates): none stops it. Plain ifs for the three name tests do, but run compares the original skips. Previous lines: commit 2a5c8915.
#define PV p
void Stage::LoadEffect(int* p)
{
    Stage& st = *this;
    // 2026-12-15 (iteration 220): was `Stage& st = *(Stage*)this;                         // the effect loader is called on the whole Stage (this is its scene base's owner)`; Stage::LoadEffect now.
#if 0
    Stage& st = *(Stage*)this;                         // the effect loader is called on the whole Stage (this is its scene base's owner)
#endif
    DynamicMesh* mesh = (DynamicMesh*)p;
    Sprite* m = mesh->material;
    int kind = m->unkbc;
    if (FUN_004ce290("waterfall_1", m->name.c_str()) == 0) kind = 2;
    else if (FUN_004ce290("waterfall_2", m->name.c_str()) == 0) kind = 3;
    else if (FUN_004ce290("water", m->name.c_str()) == 0) kind = 6;

    TexScroller* s;

    if (kind == 2 || kind == 3) {
        if (st.waterfallLoaded == 0) {
            st.waterfallTex[0] = LOADER->Load("data/global/effects/waterfall_1.tga", 0x40);
            st.waterfallTex[1] = LOADER->Load("data/global/effects/waterfall_2.tga", 0x40);
            st.waterfallLoaded = 1;
            Config cfg;
            cfg.Define(DAT_004f3b50, 4);
            cfg.Load("data/global/effects/waterfall.ini", true, false, 0);
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508438.x = v.values[0]; DAT_00508438.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVScale"); DAT_00508430.x = v.values[0]; DAT_00508430.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508428.x = v.values[0]; DAT_00508428.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_00508420.x = v.values[0]; DAT_00508420.y = v.values[1]; }
        }
        Sprite::SetColor(m->unk60, 1.0f, 1.0f, 1.0f, 1.0f);
        m->unk98 = 0xf;
        m->unk38 = 0xf;
        Sprite::SetColor(m->unk70, 0.0f, 0.0f, 0.0f, 0.0f);
        Sprite::SetColor(m->unk40, 0.0f, 0.0f, 0.0f, 0.5f);
        m->unk9c = 2;
        m->unk18 = 5;
        m->unk1c = 6;
        m->unk24 = 4;
        m->unka0 = 0;
        m->texture = st.waterfallTex[0];
        m->texture2 = st.waterfallTex[1];
        float sx, sy, vx, vy;
        if (kind == 2) {
            sx = DAT_00508438.x; sy = DAT_00508438.y;
            vx = DAT_00508428.x; vy = DAT_00508428.y;
        } else {
            sx = DAT_00508430.x; sy = DAT_00508430.y;
            vx = DAT_00508420.x; vy = DAT_00508420.y;
        }
        s = new TexScroller(mesh, sx, sy, vx, vy);
        goto STORE;
    } else {
        if (kind == 4) {
            if (st.river1Loaded == 0) {
                st.river1Tex[0] = LOADER->Load("data/global/effects/river1_1.tga", 0x40);
                st.river1Tex[1] = LOADER->Load("data/global/effects/river1_2.tga", 0x40);
                st.river1Loaded = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river1.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508418.x = v.values[0]; DAT_00508418.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508410.x = v.values[0]; DAT_00508410.y = v.values[1]; }
            }
            Sprite::SetColor(m->unk60, 1.0f, 1.0f, 1.0f, 1.0f);
            m->unk98 = 0xf;
            m->unk38 = 0xf;
            Sprite::SetColor(m->unk70, 0.0f, 0.0f, 0.0f, 0.0f);
            Sprite::SetColor(m->unk40, 0.0f, 0.0f, 0.0f, 0.5f);
            m->unk9c = 2;
            m->unk18 = 5;
            m->unk1c = 6;
            m->unk24 = 4;
            m->unka0 = 0;
            m->texture = st.river1Tex[0];
            m->texture2 = st.river1Tex[1];
            float sx, sy, vx, vy;
            sx = DAT_00508418.x; sy = DAT_00508418.y; vx = DAT_00508410.x; vy = DAT_00508410.y;
            s = new TexScroller(mesh, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 5) {
            if (st.river2Loaded == 0) {
                st.river2Tex[0] = LOADER->Load("data/global/effects/river2_1.tga", 0x40);
                st.river2Tex[1] = LOADER->Load("data/global/effects/river2_2.tga", 0x40);
                st.river2Loaded = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river2.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508408.x = v.values[0]; DAT_00508408.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508400.x = v.values[0]; DAT_00508400.y = v.values[1]; }
            }
            Sprite::SetColor(m->unk60, 1.0f, 1.0f, 1.0f, 1.0f);
            m->unk98 = 0xf;
            m->unk38 = 0xf;
            Sprite::SetColor(m->unk70, 0.0f, 0.0f, 0.0f, 0.0f);
            Sprite::SetColor(m->unk40, 0.0f, 0.0f, 0.0f, 0.5f);
            m->unk9c = 2;
            m->unk18 = 5;
            m->unk1c = 6;
            m->unk24 = 4;
            m->unka0 = 0;
            m->texture = st.river2Tex[0];
            m->texture2 = st.river2Tex[1];
            float sx, sy, vx, vy;
            sx = DAT_00508408.x; sy = DAT_00508408.y; vx = DAT_00508400.x; vy = DAT_00508400.y;
            s = new TexScroller(mesh, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 6) {
            if (st.lakeLoaded == 0) {
                int len = strlen(DAT_004f3ba0);
                st.lakeLoaded = 1;
                Texture** slot = st.lakeFrames;
                for (int i = 0; i < 0x20; i++) {
                    int lo = i % 10;
                    DAT_004f3ba0[len - 6] = (char)(i / 10) + '0';
                    DAT_004f3ba0[len - 5] = (char)lo + '0';
                    slot[i] = LOADER->Load(DAT_004f3ba0, 0x40);
                }
                st.lakeTex = st.lakeFrames[0];
                Config cfg;
                cfg.Define(DAT_004f3b80, 4);
                cfg.Load("data/global/effects/lake.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("FxUVScale"); DAT_005083f8.x = v.values[0]; DAT_005083f8.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_005083f0.x = v.values[0]; DAT_005083f0.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_005083e8.x = v.values[0]; DAT_005083e8.y = v.values[1]; }
                DAT_005083e0 = cfg.GetFloat("FxAnimSpeed");
            }
            Sprite::SetColor(m->unk60, 1.0f, 1.0f, 1.0f, 1.0f);
            Sprite::SetColor(m->unk70, 0.0f, 0.0f, 0.0f, 0.0f);
            Sprite::SetColor(m->unk40, 1.0f, 1.0f, 1.0f, 1.0f);
            m->unk98 = 0xf;
            m->unk9c = 2;
            m->unk18 = 5;
            m->unk1c = 6;
            m->unk24 = 4;
            m->unka0 = 0;
            m->unk38 = 0x18;
            m->texture2 = st.lakeTex;
            WaterAnimator* w = new WaterAnimator(mesh, (WaterOwner*)this, DAT_005083e0,
                                                 (Vec2*)&DAT_005083f8, (Vec2*)&DAT_005083f0, (Vec2*)&DAT_005083e8);
            PV[5] = (int)w;
            return;
        }
    }
    return;
STORE:
    PV[5] = (int)s;
}


// FUNCTION: RALLYTROPHY 0x410f70
// Appends the handle of every owner (plus the stage's timed lists) to `out`.
// Index through a reference to the member (`first[i]`) to keep the per-iteration re-read of `first`.
// History: analysis/history/unk_40c830.md
void Stage::CollectHandles(StageLoader* cell, GrowArray* out)
{
    cell->lists.Collect(out);
    // 2026-12-15 (iteration 234): signs holds U40A7B0Owner* (was SOwner40A7B0*, its `handle` is m_target).
    // 2026-12-19 (iteration 273): StageSign, m_target = body (previous line `U40A7B0Owner**& first = signs.first;`: commit bf7c959).
    StageSign**& first = signs.first;
    for (unsigned int i = 0; i < signs.Size(); i++) {
#if 0 // 2026-12-19 (iteration 273): m_target is body. Old line:
        CarBody* handle = first[i]->m_target;   // 2026-12-15 (iteration 240): was `U40A7B0Target* handle`
#endif
        CarBody* handle = first[i]->body;   // 2026-12-15 (iteration 240): was `U40A7B0Target* handle`
        if (handle != 0)
            out->Add((int)handle);
    }
}

// FUNCTION: RALLYTROPHY 0x411080
StageLoader* Stage::Cell(float* pos)
{
    int x, z;
    CellCoords(pos, &x, &z);
    return cells19c + z * gridCols + x;
}



// FUNCTION: RALLYTROPHY 0x4110c0
void Stage::CellCoords(float* pos, int* x, int* z)
{
    int cx = RoundF((pos[0] - vec164.x) / vec188.x - DAT_004e138c);
    int cz = RoundF((pos[2] - vec164.z) / vec188.z - DAT_004e138c);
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
void Stage::InitEnvironment(const StPath& dir)
{
#if 0 // 2026-12-15 (iteration 234): `this` is the Stage
    Stage& st = *(Stage*)this;                         // SceneSetup is Stage's own setup step (raw-offset view per iteration 175)
#endif
    // 2026-12-18 (iteration 264): path, layer and the throw message are real std::string (were FlareString stand-ins; commit 26f2d14).
    if (Live(scene).hasFlares != 0) {
        char mapKey[10] = "Ring00Map";
        char sizeKey[20] = "Ring00SizeSharpness";
        char locKey[18] = "Ring00ScaleLocRot";
        std::string path;
        path = "data/global/flares/" + Live(scene).flarePath;
        Config config;
        config.Define(FlareKeys, 0x33);
        if (!config.Load(path.c_str(), true, false, 0)) {
            const char* pp = path.c_str();
            std::string msg("Invalid storage file: ");
            throw std::logic_error(msg + pp);
        }
        Sky* sky = new Sky;
        this->sky = sky;   // the member (the local `sky` is the new Sky)
        sky->direction = *(Vec3*)&vec1c;
        int rings = config.GetInt("NumberOfRings");
        path = "data/global/flares/";
        // 2026-12-17 (iteration 252): was `FlareString layer(*(TmpString*)&path);` (default allocator temp at [esp+0x13]); the original
        // copies path's allocator byte ([esp+0x28] = path) before Tidy(false) + assign: std::string's copy constructor.
        std::string layer(path);
        const char* glow = config.GetString("GlowMap");
        layer += glow;
        float glowSize = config.GetFloat("GlowSize");
        sky->SetBase(layer.c_str(), (TextureLoader*)&texCache, glowSize);
        for (int i = 0; i < rings; i++) {
            char t = "0123456789"[i / 10];
            char o = "0123456789"[i % 10];
            mapKey[4] = t; sizeKey[4] = t; locKey[4] = t;
            mapKey[5] = o; sizeKey[5] = o; locKey[5] = o;
            layer = path;
            const char* map = config.GetString(mapKey);
            layer += map;
            const ConfigVector2& s2 = config.GetVector2(sizeKey);
            ConfigVector2 size = { s2.values[0], s2.values[1] };
            const ConfigVector3& l3 = config.GetVector3(locKey);
            ConfigVector3 loc = { l3.values[0], l3.values[1], l3.values[2] };
            // 2026-12-17 (iteration 254): was `const char* lp = layer.ptr; if (lp == 0) lp = NullStr::Get();` passed as lp; layer.c_str() (the
            // ternary) gives identical bytes. The pp fallback above stays in its default-first form (ternary 186, path.c_str() 1939 differing).
            this->sky->AddLayer(layer.c_str(), (TextureLoader*)&texCache, size.values[0], size.values[1], loc.values[0], loc.values[1], loc.values[2]);
        }
    }
    if (Live(scene).weather != 0) switch (Live(scene).weather) {
    case 1:
        obj6b0 = new RainEffect((TextureLoader*)&texCache, 0x400, 0x200);
        break;
    case 2:
        obj6b0 = new SnowFall((TextureLoader*)&texCache, 0x1000);
        break;
    }
#define loader ((TextureLoader*)&texCache)
    FlareStringInl skid;
    skid.AssignTmp(MissingText2(dir, "SkidMark1.tga"), 0, std::string::npos);
    Texture* sk = loader->Load(skid.c_str(), 0x40);
    // 2026-12-18 (iteration 263): the sprite blocks below (skid, particles a / b, the two glow sprites) are written per sprite as
    // texture, int fields, then each colour through SetColor4; they were per-field SetI / SetF / SetV3 / Bits stores in a
    // search-derived order (see src/unk_40c790.cpp at commit 0795377, lines 1905-2005 of that version): 183 -> 63 differing.
    sprites908[0].texture = sk;
    sprites908[0].unk24 = 4;
    sprites908[0].unk98 = 0xd;
    sprites908[0].unk9c = 2;
    sprites908[0].unk18 = 5;
    sprites908[0].unk1c = 6;
    Sprite::SetColor(sprites908[0].unk60, SceneVec3(this, 0x1b8), SceneVec3(this, 0x1bc), SceneVec3(this, 0x1c0), 0);
    Sprite::SetColor(sprites908[0].unk70, 0, 0, 0, 0);
    Sprite::SetColor(sprites908[0].unk50, 0, 0, 0, 0);
    Sprite::SetColor(sprites908[0].unk40, 0, 0, 0, 1.0f);
    sprites908[0].unka0 = 0xf;

    FlareStringInl env;
    env.AssignTmp(MissingText2(dir, "CarBodyEnv"), 0, std::string::npos);
#if 0 // 2026-12-17 (iteration 252): num in its own block, 20 bytes (shared the msg/loc slot group, so the CarBodyEnv temporary
      // went to the layer slot and the rings / statement-temporary slot groups swapped)
    {
        char num[20];
        FUN_004c1902(stageCount, num, 10);
        env.Add(num);
    }
#endif
    // 2026-12-17 (iteration 252): the original's frame has a 4-byte slot of its own for num ([esp+0x5c], between the msg/loc
    // group and layer): a 4-byte buffer at function scope (a block-local one joins another slot group).
    char num[4];
    FUN_004c1902(stageCount, num, 10);
    env.Add(num);
    env.Add(".tga");
    carEnvTex = loader->Load(env.c_str(), 0x40);
    env.AssignTmp(*(TmpString*)&name, 0, std::string::npos);
    env.Add("textures/particles.tga");
    FlareRect rc = Live(scene).flareRect;
    sprite9dc = new Sprite;
    sprite9dc->texture = loader->Load(env.c_str(), 0x40);
    sprite9dc->unk98 = 0xd;
    sprite9dc->unk9c = 2;
    sprite9dc->unk18 = 5;
    sprite9dc->unk1c = 2;
    Sprite::SetColor(sprite9dc->unk60, rc.v[0], rc.v[1], rc.v[2], 0);
    Sprite::SetColor(sprite9dc->unk70, 0, 0, 0, 0);
    sprite9dc->unk24 = 4;
    Sprite* b = new Sprite;
    b->texture = sprite9dc->texture;
    b->unk98 = 0xd;
    b->unk9c = 2;
    b->unk18 = 5;
    b->unk1c = 6;
    Sprite::SetColor(b->unk60, rc.v[0], rc.v[1], rc.v[2], 0);
    sprite9e0 = b;
    Sprite::SetColor(b->unk70, 0, 0, 0, 0);
    b->unk24 = 4;
    Sprite::SetColor(sprite6b4.unk60, 0, 0, 0, 0);
    sprite6b4.unkb8 = -1;
    sprite6b4.unk18 = 2;
    sprite6b4.unk1c = 2;
    sprite6b4.unk98 = 0xb;
    Sprite::SetColor(sprite6b4.unk70, 0, 0, 0, 0);
    sprite6b4.unk9c = 2;
    sprite6b4.unk3c = 1;
    Sprite::SetColor(sprite788.unk60, 0, 0, 0, 0);
    sprite788.unkb8 = -1;
    sprite788.unk18 = 2;
    sprite788.unk1c = 2;
    sprite788.unk98 = 0xb;
    Sprite::SetColor(sprite788.unk70, 0, 0, 0, 0);
    sprite788.unk9c = 2;
    sprite788.unk3c = 1;
#undef loader
}

