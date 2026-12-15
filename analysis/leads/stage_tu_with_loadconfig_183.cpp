#define STAGE_FULL_LAYOUT   // stage.h defines it too; the TU needs it before unk_481390.h
// 2026-12-14 (iteration 175, type B): one TU with the former unk_4137c0.cpp (SceneSetup::FUN_004137c0 0x4137c0): its only caller in .text is inside this Stage body and FlareKeys 0x4f3000 is referenced only inside it
// (iteration 174). Blocker removed: TextureLoader was defined twice (unk_4758b0.h, unk_474c50.h; the old source renamed one copy), now once in include/texture_loader.h. The raw-offset SceneSetup view of the
// Stage stays a separate class (it does not redefine Stage). Appended at its address position (after StageScene::LoadEffect 0x410720..0x4110c0).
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
#include "unk_411170.h"
#include "unk_411600.h"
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

extern float DAT_005012f8, DAT_004e13cc, DAT_004e139c, DAT_004e13c8, DAT_004e1348, DAT_004e134c;
extern float DAT_004e13c4, DAT_004e1390, DAT_004e138c;
extern char DAT_00508440[];            // _itoa scratch buffer
extern int DAT_0050141c, DAT_00501458;
extern class GameView* DAT_0056b0c8;
extern const char* FUN_00405380(int index);   // text by index
extern void __cdecl FUN_004c11f4_vec(void* p, unsigned size, int count, void (*ctor)(), void (*dtor)());
extern unsigned short __cdecl SaveSceneControlWord();            // original: FUN_004a7da0
extern void __cdecl RestoreSceneControlWord(unsigned short word); // original: FUN_004a7d90
extern void FUN_00402c90();
extern void FUN_00490ad0();
extern void FUN_0040c6f0();
extern void FUN_0040c700();
extern void FUN_00404cd0();
extern void FUN_00430720();
extern void FUN_0040c520();
extern void FUN_0040c5e0();
extern void FUN_004a8580();
extern void FUN_004a86d0();

#define AT(T, off) (*(T*)((BYTE*)this + (off)))
#define IV(p, o) (*(int*)((BYTE*)(p) + (o)))
#define FV(p, o) (*(float*)((BYTE*)(p) + (o)))
// Pointer vectors whose push_back stays the shared out-of-line insert(end(), 1, x) instance (0x4bc680).
struct StPtrVecIns : std::vector<void*> {
    void Ins(iterator pos, unsigned int n, void* const& x);           // 0x4bc680
    void PushBack(void* const& x) { Ins(end(), 1, x); }
};
#define VEC(off) (*(StPtrVecIns*)((BYTE*)this + (off)))
// The sign/checkpoint list holds StSign*; its insert is the same folded instance (0x4bc680).
struct StSignVec : std::vector<StSign*> {
    void Ins(iterator pos, unsigned int n, StSign* const& x);         // 0x4bc680
    void PushBack(StSign* const& x) { Ins(end(), 1, x); }
};
struct StObjVec : std::vector<StSceneObj*> {
    void Ins(iterator pos, unsigned int n, StSceneObj* const& x);     // 0x4bc680
    void PushBack(StSceneObj* const& x) { Ins(end(), 1, x); }
};
struct StEntryVec : std::vector<StGridEntry*> {
    void Ins(iterator pos, unsigned int n, StGridEntry* const& x);    // 0x4bc680
    void PushBack(StGridEntry* const& x) { Ins(end(), 1, x); }
};
#define VECP(p, off) (*(StPtrVecIns*)((BYTE*)(p) + (off)))
#define VECT(T, p, off) (*(T*)((BYTE*)(p) + (off)))   // a pointer vector viewed with its element type
#define RAW ((StStageRaw*)this)


struct StNetInfo { BYTE pad[0x28]; int raceIndex; int stage; };   // DAT_00501450 fields used here

// Path strings of this constructor. Early sites keep assign/append out of line and the destructor is the
// out-of-line string destructor (0x430720); the collision-model path (a later site) has its constructor's _Tidy
// and its appends expanded, with _Xlen (0x4bd00b) and _Grow (0x402980) as calls.
struct StPath {
    StPath(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    StPath(const StString& x) : alloc(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
    ~StPath();                                                          // 0x430720
    void Tidy(bool built);                                              // 0x402700
    StPath& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    StPath& Assign(const StPath& x, unsigned int pos, unsigned int n);   // 0x4024f0
    StPath& Append(const char* s, unsigned int n);                      // 0x403ba0
    StPath& operator+=(const char* s) { return Append(s, strlen(s)); }
    const char* c_str() const { return ptr == 0 ? "" : ptr; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
static inline int Bal(int a) { return a; }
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
    const char* c_str() const { return ptr == 0 ? "" : ptr; }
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

struct StMeshMats { BYTE pad[0x30]; std::vector<BYTE**> mats; };   // first mesh of an object: material slots at +0x30
struct StCell { BYTE d[0xb0]; StCell(); ~StCell(); };   // 0x40c520 / 0x40c5e0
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
static inline void Progress(LoadingLabel* label, float done, float total, const LoadSpan& phase)
{
    label->SetProgress((done / total) * phase.span + phase.start);
}

static inline const char* NameOf(void* p)    // object name (std::string at +0x114), "" when empty
{
    const char* s = (const char*)IV(p, 0x118);
    return s ? s : "";
}

extern float DAT_004e13b4;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

#define FV(p, o) (*(float*)((BYTE*)(p) + (o)))
#define IV(p, o) (*(int*)((BYTE*)(p) + (o)))

// A grid cell (a StageLoader, 0xb0 bytes) seen through its five own lists at 0x60..0xa0 (StageLoader::w0..w4). The
// original reads them with StageIntVec's inline Size(); std::vector's size() there stops the x/y strength reduction.
struct CellLists { BYTE pad[0x60]; StageIntVec list[5]; };

extern ConfigKey DAT_004f3b50[];   // Fx1UVScale, Fx1UVSpeed, Fx2UVScale, Fx2UVSpeed (4)
extern ConfigKey DAT_004f3b70[];   // Fx1UVScale, Fx1UVSpeed (2)
extern ConfigKey DAT_004f3b80[];   // FxAnimSpeed, FxUVScale, Fx1UVSpeed, Fx2UVSpeed (4)
extern char DAT_004e1344[];
extern "C" int __cdecl FUN_004ce290(const char* a, const char* b);   // case-insensitive compare

#define LOADER ((TextureLoader*)((BYTE*)this + 0xd4))
#define AT(T, o) (*(T*)((BYTE*)this + (o)))

static __forceinline const char* MatName(int* m)
{
    const char* n = (const char*)m[0x2a];
    if (!n) n = DAT_004e1344;
    return n;
}

static __forceinline void S4(int* m, int a, int b, int c, int d, int v) { m[a] = v; m[b] = v; m[c] = v; m[d] = v; }
static __forceinline void S2(int* m, int a, int b, int v) { m[a] = v; m[b] = v; }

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

#undef AT
#define AT(T, off) (*(T*)((char*)this + (off)))
#define ATP(p, T, off) (*(T*)((char*)(p) + (off)))

struct FlareRect { float v[4]; ~FlareRect() {} };


static __forceinline void SetV3(float& x, float& y, float& z, float a, float b, float c) { x = a; y = b; z = c; }
static __forceinline void SetI(int& d, int v) { d = v; }
static __forceinline void SetF(float& d, float v) { d = v; }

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
Stage::Stage(int a, int b, int c, int d)
{
    char num[6];
    int i;
    unsigned int n;

    // Members with constructors are built by the compiler (see stage.h); only the plain fields are set up here.
    AT(StTexCache, 0xd4).SetDetail(DAT_0050141c > 2 ? 2 : DAT_0050141c);

    AT(int, 0x1364) = c;
    AT(int, 0x24d4) = 0; AT(int, 0x24d0) = 0;
    AT(int, 0x85c) = 0; AT(int, 0x860) = 0; AT(int, 0x864) = 0; AT(int, 0x868) = 0; AT(int, 0x86c) = 0;
    AT(int, 0x870) = 0; AT(int, 0x874) = 0; AT(int, 0x878) = 0; AT(int, 0x87c) = 0; AT(int, 0x880) = 0;
    AT(int, 0x13a4) = 0; AT(int, 0x13ec) = 0; AT(int, 0x13f0) = 0; AT(int, 0xa00) = 0;
    AT(int, 0xe8) = 1;
    unk0 = a;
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

    AT(float, 0x130) = DAT_005012f8 * DAT_004e13cc;
    // start grid positions (7 starts)
    SetStart(starts[0], 0.0f, 5.0f, 3.0f);
    SetStart(starts[1], 1.5f, 5.0f, 3.0f);
    SetStart(starts[2], -1.5f, 5.0f, 1.0f);
    SetStart(starts[3], 1.5f, 5.0f, -1.0f);
    SetStart(starts[4], -1.5f, 5.0f, -3.0f);
    SetStart(starts[5], 1.5f, 5.0f, -5.0f);
    SetStart(starts[6], -1.5f, 5.0f, -7.0f);
    AT(int, 0x9e8) = 0; AT(int, 0xa04) = 0; AT(int, 0xa08) = 0; AT(int, 0x130c) = 0;
    AT(int, 0x6ac) = 0; AT(int, 0x6b0) = 0; AT(int, 0x9dc) = 0; AT(int, 0x9e0) = 0;
    AT(int, 0x18) = 0; AT(int, 0x9e4) = 0; AT(int, 0x1c) = 0;
    AT(float, 0x20) = 1000.0f;
    AT(int, 0x24) = 0; AT(int, 0x19c) = 0;

    // loading screen caption: "<name> - <text> <n>\n<text137>"
    StPath line;                                     // function-scope strings: destroyed at the end
    StPath text;
    StNetInfo* net = (StNetInfo*)DAT_00501450;
    int race = net->raceIndex;
    text += FUN_00405380(race + 0xb4);
    text += " - ";
    if (DAT_00501458 == 0) {
        text += FUN_00405380(0x1a);
        text += " ";
        _itoa(net->stage, num, 10);
        text += num;
    } else {
        text += FUN_00405380(0x2a);
        text += " ";
        text += FUN_00405380(0x1b);
        text += " ";
        int st = net->stage; _itoa(st - IV((BYTE*)DAT_0056b0c8, 0x3680 + race * 0x5e8), num, 10);
        text += num;
    }
    text += "\n";
    line.Assign(text, 0, std::string::npos);
    line += FUN_00405380(0x137);
    ((LoadingLabel*)AT(int, 0x1364))->SetText(line.c_str());

    // model file names
    StPath stageModel(root);
    stageModel += "models/stage";
    stageModel += _itoa(stageCount, DAT_00508440, 10);
    stageModel += ".bmf";
    StPath texDir(root);
    texDir += "textures/";

    StModelFile mf1(stageModel.c_str(), texDir.c_str(), &AT(StTexCache, 0xd4), &AT(BYTE, 0x98), 0);

    StPath skyModel(root);
    skyModel += "models/stage";
    skyModel += _itoa(stageCount, DAT_00508440, 10);
    skyModel += "sky.bmf";
    StModelFile mf2(skyModel.c_str(), texDir.c_str(), &AT(StTexCache, 0xd4), &AT(BYTE, 0xc0), 0);

    // sky / sun from the sky model
    for (unsigned int obj = 0; obj < mf2.v48.size(); ) {
        void* p = mf2.v48[obj];
        if (_stricmp(NameOf(p), "sky") == 0) {
            obj++;
            AT(void*, 0x18) = p;
            IV(p, 0x8) = 0;
        } else {
            if (_stricmp(NameOf(p), "sun") == 0) {
                AT(int, 0x1c) = IV(p, 0x14);
                AT(int, 0x20) = IV(p, 0x18);
                AT(int, 0x24) = IV(p, 0x1c);
            }
            if (p)
                delete (StVirt*)p;
            obj++;
        }
    }
    for (void** node = (void**)AT(void*, 0xc0); node != 0; ) {       // materials list of the sky model
        BYTE* m = (BYTE*)node[2];
        node = (void**)*node;
        IV(m, 0x98) = 0xf;
        IV(m, 0x14) = 0;
    }

    // stage objects (model 1, list at +0x48)
    for (i = 0; i < (int)mf1.v48.size(); i++) {
        SceneNode* node = (SceneNode*)mf1.v48[i];
        void* p = node;                       // the untyped handle the lists take by reference (lives in memory)
        if (node->type == 2) {
            if (IV(node, 0x124) == 1) {
                float fz = AT(float, 0x24), fy = AT(float, 0x20), fx = AT(float, 0x1c);
                int c1 = AT(int, 0x1e0), c0 = AT(int, 0x1dc);
                node->id = 126;
                float* f = (float*)p;         // light object view: colour ints at 0x128.., frame floats at 0x20..
                IV(f, 0x12c) = c1;
                IV(f, 0x128) = c0;
                IV(f, 0x130) = AT(int, 0x1e4);
                if (fz * fz + fy * fy + fx * fx > DAT_004e139c) {
                    float nx = -AT(float, 0x1c);
                    float nz = -AT(float, 0x24);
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
            } else if (IV(node, 0x124) == 2 && node->parent != 0) {
                StCityLight* light = new StCityLight(node, &AT(StTexCache, 0xd4), &AT(Sprite, 0x6b4), &AT(Sprite, 0x788));
                ((StShow*)node)->Show();
                VEC(0x68).PushBack(light);
                VEC(0x28).PushBack(light);
            }
        } else {
            node->id = 1;
            if (IV(p, 4) == 1) {
                ((StSceneObj*)p)->Place(&AT(float, 0x1d0));
                if ((IV(p, 0xc) & 0x80) != 0) {
                    StMeshMats* mesh = (StMeshMats*)((StMeshList*)((BYTE*)p + 0x124))->At(0);
                    for (unsigned int k = 0; k < mesh->mats.size(); k++) {
                        BYTE* e = *mesh->mats[k];
                        IV(e, 0x40) = 0x3e800000;
                        IV(e, 0x44) = 0x3e800000;
                        IV(e, 0x48) = 0x3e800000;
                    }
                }
            }
        }
        VEC(0x28).PushBack(p);
        Progress((LoadingLabel*)AT(int, 0x1364), i + 1, (int)mf1.v48.size(), DAT_00508490);
    }

    // model 1 list at +0x38
    for (i = 0; i < (int)mf1.v38.size(); i++) {
        void* t = mf1.v38[i];
        VEC(0x38).PushBack(t);
        ((StSceneObj*)VEC(0x38)[i])->Place(&AT(float, 0x1d0));
        ((StVirt*)VEC(0x38)[i])->Prepare(1);
        ((StSceneObj2*)VEC(0x38)[i])->Refresh();
        IV(VEC(0x38)[i], 8) = 1;
        Progress((LoadingLabel*)AT(int, 0x1364), i + 1, (int)mf1.v38.size(), DAT_00508488);
    }

    // model 1 parts (+0x28): splits, starts, signs, checkpoints, plain objects
    int lodMask = (DAT_0050141c > 2) ? 0 : 0x40;
    for (i = 0; i < (int)mf1.v28.size(); ) {
        SceneNode* node = (SceneNode*)mf1.v28[i];
        void* p = node;
        if (node->type == 3) {
            StSceneObj* part = (StSceneObj*)p;
            VECT(StObjVec, this, 0x78).PushBack(part);
            if (_strnicmp(NameOf(p), "z", 1) == 0)
                IV(part, 0x130) = 1;
        } else if (node->type == 2) {
            // the == 1 block sits out of line after the loop (VC6: if (!x) A else B)
            // (2026-12-14: written == 1 first; its push is cross-jumped into the plain-object push below)
            if (IV(node, 0x124) == 1) {
                VEC(0x68).PushBack(p);
            } else if (IV(node, 0x124) == 2) {
                StCityLight* light = new StCityLight(node, &AT(StTexCache, 0xd4), &AT(Sprite, 0x6b4), &AT(Sprite, 0x788));
                VEC(0x68).PushBack(light);
                VEC(0x28).PushBack(light);
                i++;
                continue;
            }
        } else if (_strnicmp(NameOf(p), "split", 5) == 0) {
            RAW->AddSplit(p);
        } else {
            int kind = IV(p, 0x11c);
            if ((kind == 5 || kind == 7) && _strnicmp(NameOf(p), "start", 5) == 0) {
                RAW->AddStart(p);
                i++;
                continue;
            }
            if (_strnicmp(NameOf(p), "sign_", 5) == 0) {
                StSign* s = new StSign;
                *(ScenePoint*)s->pos = *(ScenePoint*)((BYTE*)p + 0x14);
                memcpy(s->mat, (BYTE*)p + 0x20, 0x40);
                StF3 ext; ext.v[0] = 250.0f; ext.v[1] = 200.0f; ext.v[2] = 250.0f;
                StMix c((int*)((BYTE*)p + 0xb8));
                c.b = FV(p, 0xa4) * DAT_004e13c4 + FV(p, 0xb0) * DAT_004e1390;
                s->body = new StBody(p, 150.0f, ext.v, (float*)((BYTE*)p + 0xb8));
                s->body->SetCollision2(p);
                *(ScenePoint*)s->body->pos = *(ScenePoint*)((BYTE*)p + 0x14);
                s->f4c = 1.45f;
                s->Sync();
                VECT(StSignVec, this, 0x88).PushBack(s);
            } else if (_strnicmp(NameOf(p), "checkpoint", 10) == 0) {
                StSign* s = new StSign;
                *(ScenePoint*)s->pos = *(ScenePoint*)((BYTE*)p + 0x14);
                memcpy(s->mat, (BYTE*)p + 0x20, 0x40);
                StF3 ext; ext.v[0] = 100.0f; ext.v[1] = 100.0f; ext.v[2] = 100.0f;
                s->body = new StBody(p, 25.0f, ext.v, (float*)((BYTE*)p + 0xb8));
                s->body->SetCollision3(p);
                *(ScenePoint*)s->body->pos = *(ScenePoint*)((BYTE*)p + 0x14);
                s->f4c = 1.45f;
                s->Sync();
                VECT(StSignVec, this, 0x88).PushBack(s);
            } else {
                if ((((SceneNode*)p)->flags & lodMask) == 0)
                    VEC(0x68).PushBack(p);
            }
        }
        i++;
    }

    // grid from the model bounds
    *(ScenePoint*)&vec164 = *(ScenePoint*)&mf1.bounds[0];
    *(ScenePoint*)&vec170 = *(ScenePoint*)&mf1.bounds[3];
    *(ScenePoint*)&vec188 = *(ScenePoint*)&mf1.bounds[6];
    unk194 = RoundF((vec170.x - vec164.x) / vec188.x + DAT_004e138c);
    unk198 = RoundF((vec170.z - vec164.z) / vec188.z + DAT_004e138c);
    vec170.x = (float)unk194 * vec188.x + vec164.x;
    vec170.z = (float)unk198 * vec188.z + vec164.z;
    *(ScenePoint*)&vec17c = *(ScenePoint*)&vec170 - *(ScenePoint*)&vec164;
    int cells = AT(int, 0x198) * AT(int, 0x194);
    {
        AT(StCell*, 0x19c) = new StCell[cells];
    }
    {
        ScenePoint c(*(ScenePoint*)&AT(float, 0x164));
        c.x = AT(float, 0x188) * DAT_004e138c + c.x;
        float z = AT(float, 0x190) * DAT_004e138c + c.z;
        for (int r = 0; r < AT(int, 0x198); r++) {
            float x = c.x;
            for (int cc = 0; cc < AT(int, 0x194); cc++) {
                StCell* cell = &AT(StCell*, 0x19c)[r * AT(int, 0x194) + cc];
                FV(cell, 0) = x;
                FV(cell, 4) = 0.0f;
                FV(cell, 8) = z;
                x += AT(float, 0x188);
            }
            z += AT(float, 0x190);
        }
    }
    DEBUG_LOG("Create track blocks");
    for (n = 0; n < VEC(0x38).size(); n++) {
        StGridEntry* e = new StGridEntry(VEC(0x38)[n]);
        VECT(StEntryVec, this, 0x134).PushBack(e);
        void* cell = RAW->Cell((float*)((BYTE*)e->d[1] + 0xb8));
        VECT(StEntryVec, cell, 0x60).PushBack(e);
    }

    // collision model (c.bmf)
    DEBUG_LOG("Import collision data");
    StPathLate colModel(root);
    colModel += "models/stage";
    colModel += _itoa(stageCount, DAT_00508440, 10);
    colModel += "c.bmf";
    StModelFile mf3(colModel.c_str(), texDir.c_str(), 0, &AT(BYTE, 0xac), 0);

    for (i = 0; i < (int)mf3.v48.size(); i++)
    { void* t = mf3.v48[i]; VEC(0x48).PushBack(t); }
    for (i = 0; i < (int)mf3.v38.size(); i++) {
        void* t3 = mf3.v38[i]; VEC(0x58).PushBack(t3);
        ((StVirt*)VEC(0x58)[i])->Prepare(1);
        Progress((LoadingLabel*)AT(int, 0x1364), i + 1, (int)mf3.v38.size(), DAT_00508480);
    }
    DEBUG_LOG("Create collision blocks");
    for (n = 0; n < VEC(0x58).size(); n++) {
        void* o = VEC(0x58)[n];
        void* m = new StColModel(o, 0);         // the cell/collision lists hold the model pointer itself
        ((StColModel*)m)->Update();
        ((StColModel*)m)->tree->Build(0x10);
        VEC(0x154).PushBack(m);
        void* cell = RAW->Cell((float*)((BYTE*)o + 0xb8));
        VECP(cell, 0x80).PushBack(m);
        if (o)
            delete (StVirt*)o;
        Progress((LoadingLabel*)AT(int, 0x1364), (int)(n + 1), VEC(0x58).size(), DAT_00508478);
    }
    DEBUG_LOG("Create collision objects");
    for (i = 0; i < (int)mf3.v28.size(); i++) {
        void* p = mf3.v28[i];
        if (IV(p, 4) == 1) {
            BYTE* mesh = (BYTE*)((StMeshList*)((BYTE*)p + 0x124))->At(0);
            if (IV(mesh, 0x40) == 0) {
                StageLog("FATAL ERROR: collision mesh %s has no vertices.", NameOf(p));
                throw StLogicError(StMsg("collision mesh %s has no vertices", NameOf(p)));
            }
            if (IV(mesh, 0x44) == 0) {
                StageLog("FATAL ERROR: collision mesh %s has no triangles.", NameOf(p));
                throw StLogicError(StMsg("collision mesh %s has no triangles", NameOf(p)));
            }
            ((StVirt*)p)->Prepare(1);
            StColModel* m = new StColModel(p, 0);
            m->Update();
            m->tree->Build(0x10);
            if (IV(m->tree, 0x24) == 0)
                StageLog("ERROR: collision mesh %s has degenerate triangles.", NameOf(p));
            void* cell = RAW->Cell((float*)((BYTE*)p + 0xb8));
            VECP(cell, 0x80).PushBack(m);
            VEC(0x154).PushBack(m);
        }
        if (p)
            delete (StVirt*)p;
        Progress((LoadingLabel*)AT(int, 0x1364), i + 1, (int)mf3.v28.size(), DAT_00508470);
    }

    DEBUG_LOG("Load resetpoints");
    RAW->F414b20();
    RAW->F416260();
    DEBUG_LOG("Build objects");
    RAW->Build();
    DEBUG_LOG("Build pvs");
    RAW->Fill();
    RAW->ScanEffects();
    RAW->F415370();
    DEBUG_LOG("Add objects to buffer");
    AT(StModelCache, 0xf4).Preload(*(std::vector<void*>*)&VEC(0x68));
    for (n = 0; n < VEC(0x38).size(); n++)
        AT(StModelCache, 0xf4).Release(VEC(0x38)[n]);
    AT(StModelCache, 0xf4).Release(AT(void*, 0x18));
    RestoreSceneControlWord(fpcw);
    DEBUG_LOG("init environment");
    RAW->SetTextures((const std::string*)&texDir);
    StAiPath* path = new StAiPath;
    AT(StAiPath*, 0x1368) = path;
    if (d != 0) {
        StPathFull ai(root);
        ai += "data/stage";
        ai += _itoa(stageCount, DAT_00508440, 10);
        ai += ".ai";
        DEBUG_LOG("load aidata: %s", ai.c_str());
        path->Load(ai.c_str());
        DEBUG_LOG("aidata ok");
    }
    RAW->LoadAnimals();
    RAW->Finish();

}


// FUNCTION: RALLYTROPHY 0x40eb80
// SYMBOL: ??1StageSceneOut@@QAE@XZ
// Out-of-line copy of the inline StageScene destructor (the unwind thunks of Stage's constructor and destructor call
// it); the ten empty-destructor members reproduce the original unwind state 9 for the member at 0x7c.
class StageSceneOut {
public:
    ~StageSceneOut();
    BYTE pad0[0x28 - 10];
    SceneDt dt0, dt1, dt2, dt3, dt4, dt5, dt6, dt7, dt8, dt9;
    BYTE pad28[0x7c - 0x28];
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
    for (i = 0; i < objs28.Size(); i++) {
        SVirtual* e = objs28.first[i];
        if (e)
            delete e;
    }
    for (i = 0; i < objs38.Size(); i++) {
        SVirtual* e = objs38.first[i];
        if (e)
            delete e;
    }
    for (i = 0; i < objs134.size(); i++) {
        SVirtual* e = objs134[i];
        if (e)
            delete e;
    }
    for (i = 0; i < objs144.size(); i++) {
        SVirtual* e = objs144[i];
        if (e)
            delete e;
    }
    for (i = 0; i < attach154.size(); i++) {
        delete attach154[i];
    }
    for (i = 0; i < owners88.Size(); i++) {
        delete owners88.first[i];
    }
    delete owned13a4;
    if (obj18)
        delete obj18;
    delete sky;
    if (obj6b0)
        delete obj6b0;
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
    if (sound15f8) {
        Sample* sample = sound15f8->sample;
        DAT_0056b0b0->ReleaseSample(sample);
    }
    delete sound15f8;
    for (int k = 0; k < soundCount1600; k++) {
        DAT_0056b0b0->ReleaseSample(sounds15fc[k].sample);
    }
    delete[] sounds15fc;
    delete[] signs24c8;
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
                        float dx = FV(c, 0); dx -= obj->boundsA.c.x;
                        float dy = FV(c, 8); dy -= obj->boundsA.c.z;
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
                    Vec3Slot p;
                    X87XformT(&p.x, &obj->boundsA.c.x, obj->local.m, &obj->position.x);
                    int y, x;
                    for (y = y0; y < y1; y++) {
                        for (x = x0; x < x1; x++) {
                            BYTE* c = g->cells + (g->cols * y + x) * 0xb0;
                            float dx = FV(c, 0) - p.x;
                            float dy = FV(c, 8) - p.z;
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
                float r = margin + FV(obj, 0x28);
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
                        float dx = FV(c, 0); dx -= FV(obj, 0x1c);
                        float dy = FV(c, 8); dy -= FV(obj, 0x24);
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
                        float dx = FV(c, 0); dx -= FV(obj, 0x30);
                        float dy = FV(c, 8); dy -= FV(obj, 0x38);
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
                        float dx = FV(c, 0); dx -= FV(obj, 0x14);
                        float dy = FV(c, 8); dy -= FV(obj, 0x1c);
                        if (dx * dx + dy * dy < lim)
                            ((StageVecs5*)(c + 0xc))->InsertBack5(obj);
                    }
            }
        }
    }
}

// Stage object-grid build (0x40fcc0).


struct GridRefPad;
struct ModelObj { void Refresh(); };               // original: FUN_004a6d30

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
                ((ModelObj*)o)->Refresh();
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
            GridRef* made = new GridRef(o);
            GridRefVec* r = &cell->refs;
            r->Ins(r->end(), 1, made);
            GridRefVec* a = &allRefs;
            a->Ins(a->end(), 1, made);
        }
        label->SetProgress((float)(int)(i + 1) / (float)objs.size() * DAT_00508468.span + DAT_00508468.start);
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
        label->SetProgress((float)(int)++i / (float)n * DAT_00508460.span + DAT_00508460.start);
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
#pragma optimize("a", on)   // the pragma above covers StageGrid::Build only (it was at the end of the old file)



// FUNCTION: RALLYTROPHY 0x410380
// Loads the effects of every mesh holder (vecB, then the type-1 holders of vecA).
// The mesh effect list is a real std::vector<int*>; holding vecA[i] in a reference keeps the original's dead lea.
// vecA/vecB must stay hand types: std::vector members would break Stage::~Stage and Stage::Stage.
// History: analysis/history/unk_40c830.md
void StageScene::ScanEffects()
{
    unsigned int i, j;
    SceneMesh* mesh;
    for (i = 0; i < vecB.Size(); i++) {
        mesh = vecB[i]->meshes.At(0);
        if (mesh) {
            for (j = 0; j < mesh->fx.size(); j++)
                LoadEffect(mesh->fx[j]);
        }
    }
    for (i = 0; i < vecA.Size(); i++) {
        SceneHolder*& h = vecA[i];
        if (h->type == 1) {
            mesh = vecA[i]->meshes.At(0);
            if (mesh) {
                for (j = 0; j < mesh->fx.size(); j++)
                    LoadEffect(mesh->fx[j]);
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
#define PV p
void StageScene::LoadEffect(int* p)
{
    int* m = (int*)p[0];                               // the mesh's material
    int kind = m[0x2f];
    if (FUN_004ce290("waterfall_1", MatName(m)) == 0) kind = 2;
    else if (FUN_004ce290("waterfall_2", MatName(m)) == 0) kind = 3;
    else if (FUN_004ce290("water", MatName(m)) == 0) kind = 6;

    TexScroller* s;

    if (kind == 2 || kind == 3) {
        if (AT(int, 0x85c) == 0) {
            AT(Texture*, 0x860) = LOADER->Load("data/global/effects/waterfall_1.tga", 0x40);
            AT(Texture*, 0x864) = LOADER->Load("data/global/effects/waterfall_2.tga", 0x40);
            AT(int, 0x85c) = 1;
            Config cfg;
            cfg.Define(DAT_004f3b50, 4);
            cfg.Load("data/global/effects/waterfall.ini", true, false, 0);
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508438.x = v.values[0]; DAT_00508438.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVScale"); DAT_00508430.x = v.values[0]; DAT_00508430.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508428.x = v.values[0]; DAT_00508428.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_00508420.x = v.values[0]; DAT_00508420.y = v.values[1]; }
        }
        m[0x18] = 0x3f800000; m[0x19] = 0x3f800000; m[0x1a] = 0x3f800000; m[0x1b] = 0x3f800000;
        m[0x26] = 0xf; m[0x1c] = 0; m[0x1d] = 0; m[0xe] = 0xf;
        m[0x1e] = 0; m[0x1f] = 0; m[0x10] = 0; m[0x11] = 0;
        m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
        m[0] = AT(int, 0x860);
        m[1] = AT(int, 0x864);
        float sx, sy, vx, vy;
        if (kind == 2) {
            sx = DAT_00508438.x; sy = DAT_00508438.y;
            vx = DAT_00508428.x; vy = DAT_00508428.y;
        } else {
            sx = DAT_00508430.x; sy = DAT_00508430.y;
            vx = DAT_00508420.x; vy = DAT_00508420.y;
        }
        s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
        goto STORE;
    } else {
        if (kind == 4) {
            if (AT(int, 0x868) == 0) {
                AT(Texture*, 0x86c) = LOADER->Load("data/global/effects/river1_1.tga", 0x40);
                AT(Texture*, 0x870) = LOADER->Load("data/global/effects/river1_2.tga", 0x40);
                AT(int, 0x868) = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river1.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508418.x = v.values[0]; DAT_00508418.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508410.x = v.values[0]; DAT_00508410.y = v.values[1]; }
            }
            S4(m, 0x18, 0x19, 0x1a, 0x1b, 0x3f800000);
            S2(m, 0x26, 0xe, 0xf);
            S4(m, 0x1c, 0x1d, 0x10, 0x11, 0);
            S2(m, 0x1e, 0x1f, 0);
            m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
            m[0] = AT(int, 0x86c);
            m[1] = AT(int, 0x870);
            float sx, sy, vx, vy;
            sx = DAT_00508418.x; sy = DAT_00508418.y; vx = DAT_00508410.x; vy = DAT_00508410.y;
            s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 5) {
            if (AT(int, 0x874) == 0) {
                AT(Texture*, 0x878) = LOADER->Load("data/global/effects/river2_1.tga", 0x40);
                AT(Texture*, 0x87c) = LOADER->Load("data/global/effects/river2_2.tga", 0x40);
                AT(int, 0x874) = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river2.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508408.x = v.values[0]; DAT_00508408.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508400.x = v.values[0]; DAT_00508400.y = v.values[1]; }
            }
            S4(m, 0x18, 0x19, 0x1a, 0x1b, 0x3f800000);
            S2(m, 0x26, 0xe, 0xf);
            S4(m, 0x1c, 0x1d, 0x10, 0x11, 0);
            m[0] = AT(int, 0x878);
            m[1] = AT(int, 0x87c);
            S2(m, 0x1e, 0x1f, 0);
            m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
            float sx, sy, vx, vy;
            sx = DAT_00508408.x; sy = DAT_00508408.y; vx = DAT_00508400.x; vy = DAT_00508400.y;
            s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 6) {
            if (AT(int, 0x880) == 0) {
                int len = strlen(DAT_004f3ba0);
                AT(int, 0x880) = 1;
                Texture** slot = (Texture**)((BYTE*)this + 0x884);
                for (int i = 0; i < 0x20; i++) {
                    int lo = i % 10;
                    DAT_004f3ba0[len - 6] = (char)(i / 10) + '0';
                    DAT_004f3ba0[len - 5] = (char)lo + '0';
                    slot[i] = LOADER->Load(DAT_004f3ba0, 0x40);
                }
                AT(int, 0x904) = AT(int, 0x884);
                Config cfg;
                cfg.Define(DAT_004f3b80, 4);
                cfg.Load("data/global/effects/water.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("FxUVScale"); DAT_005083f8.x = v.values[0]; DAT_005083f8.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_005083f0.x = v.values[0]; DAT_005083f0.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_005083e8.x = v.values[0]; DAT_005083e8.y = v.values[1]; }
                DAT_005083e0 = cfg.GetFloat("FxAnimSpeed");
            }
            S4(m, 0x19, 0x18, 0x1a, 0x1b, 0x3f800000);
            S4(m, 0x1d, 0x1c, 0x1e, 0x1f, 0);
            S4(m, 0x11, 0x10, 0x12, 0x13, 0x3f800000);
            m[0x26] = 0xf; m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0xe] = 0x18;
            m[1] = AT(int, 0x904);
            WaterAnimator* w = new WaterAnimator((DynamicMesh*)PV, (WaterOwner*)this, DAT_005083e0,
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
void StageScene::CollectHandles(SceneStage* s, GrowArray* out)
{
    s->lists.Collect(out);
    SceneHandleOwner**& first = vecH.first;
    for (unsigned int i = 0; i < vecH.Size(); i++) {
        int handle = first[i]->handle;
        if (handle != 0)
            out->Add(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x411080
int StageScene::CellIndex(float* pos)
{
    int x, z;
    CellCoords(pos, &x, &z);
    return (int)(cells + (z * cols + x) * 0xb0);
}



// FUNCTION: RALLYTROPHY 0x4110c0
void StageScene::CellCoords(float* pos, int* x, int* z)
{
    int cx = RoundF((pos[0] - originX) / cellW - DAT_004e138c);
    int cz = RoundF((pos[2] - originZ) / cellH - DAT_004e138c);
    if (cx < 0)
        cx = 0;
    else if (cx >= cols)
        cx = cols - 1;
    if (cz < 0)
        cz = 0;
    else if (cz >= rows)
        cz = rows - 1;
    *x = cx;
    *z = cz;
}


// Race scene small methods (0x411170-0x411520).
#pragma intrinsic(memcpy)


// FUNCTION: RALLYTROPHY 0x411170
void RaceScene::FUN_00411170(float* view, S6Ctx* ctx)
{
    Visit(Cell(view + 5), ctx);
    if (hasHandle != 0)
        ctx->Add(handle->value);
    if (needsRefresh != 0)
        Refresh();
}
// FUNCTION: RALLYTROPHY 0x411260
// elems is a real std::vector<U40A7B0Owner*>; plain `i < elems.size()` / elems[i] is exact.
// History: analysis/history/unk_411170.md
void RaceScene::FUN_00411260()
{
    for (unsigned int i = 0; i < elems.size(); i++)
        elems[i]->Sync();
    Finish();
}

// FUNCTION: RALLYTROPHY 0x4112a0
// History: analysis/history/unk_411170.md
void RaceScene::FUN_004112a0(void* race)
{
    for (unsigned int i = 0; i < elems.size(); i++)
        elems[i]->Set58((int)race, (int)this);
}

// FUNCTION: RALLYTROPHY 0x4112e0
// Exact with std::vector elems and plain `i < elems.size()`.
// History: analysis/history/unk_411170.md
void RaceScene::FUN_004112e0(int a)
{
    for (unsigned int i = 0; i < elems.size(); i++)
        ((S6Elem*)elems[i])->Fn(a);
}

// FUNCTION: RALLYTROPHY 0x411320
void RaceScene::FUN_00411320(int a)
{
    modelRoot.Reload(a);
    modelTextures.Upload(a);
}

// FUNCTION: RALLYTROPHY 0x411350
void RaceScene::FUN_00411350(S6Device* dev, S6View* view)
{
    object->x = view->x;
    object->y = view->y;
    object->z = view->z;
    float saved = view->unk128;
    view->unk128 = 3000.0f;
    dev->vcc(view->Get12c(), 1.0f, view->Get124(), view->Get128(), 1);
    S6Object* obj = object;
    dev->v84(5, 0);
    dev->va8(8);
    obj->v4(0);
    obj->v14(dev, view);
    if (sky != 0)
        sky->Render((SkyDevice*)dev, (Camera*)view);
    dev->v80(3);
    view->unk128 = saved;
    dev->vcc(view->Get12c(), 1.0f, view->Get124(), view->Get128(), 1);
    dev->v84(5, 1);
    dev->va8(4);
}

// FUNCTION: RALLYTROPHY 0x411460
void RaceScene::FUN_00411460(int a, int b, int c, int d)
{
    if (hook != 0)
        hook->v4(a, b, c, this, d);
}

// FUNCTION: RALLYTROPHY 0x411490
void RaceScene::FUN_00411490(SkyDevice* dev, Camera* cam, SkyWorld* world, float dt)
{
    if (sky != 0)
        sky->Update(dev, cam, world, dt);
}

// FUNCTION: RALLYTROPHY 0x4114c0
// S6Inner stays a std::vector<S6Item*>; changing it to avoid the volatile Item() would break 0x411520, which shares
// S6Inner.
// History: analysis/history/unk_411170.md
void RaceScene::FUN_004114c0(S6Collector* out, S6Pos* pos)
{
    S6Inner* in = &Cell((float*)pos)->in;
    for (int i = 0; i < in->Size(); i++) {
        S6Item* it = in->Item(i);
        if (pos->Near(&it->x, it->r))
            out->Add(it->id);
    }
}

struct S6Delta : U40Empty { float x, y, z; };

// FUNCTION: RALLYTROPHY 0x411520
// History: analysis/history/unk_411170.md
void RaceScene::FUN_00411520(S6Collector* out, S6Sphere* sph)
{
    S6Inner* in = &Cell((float*)sph)->in;
    for (int i = 0; i < in->Size(); i++) {
        S6Item* it = in->Item(i);
        S6Delta d;
        d.x = sph->x;
        d.z = sph->z;
        d.y = sph->y;
        d.x -= it->x;
        d.y -= it->y;
        d.z -= it->z;
        float dist2 = d.z * d.z + d.x * d.x;
        float r = sph->r;
        r += it->r;
        if (dist2 <= r * r)
            out->Add(it->id);
    }
}

// Stage config parser (0x411600): reads the stage ini into the Stage object, then data/stagetimes<N>.ini.
// Field offsets are raw (the Stage class is declared elsewhere, see unk_481390.h).

extern ConfigKey DAT_004f3198[];     // 0x11d keys
extern ConfigKey DAT_004f3a80[];     // 0x1a keys
extern float DAT_004e13a8, DAT_004e13a0, DAT_0050150c, DAT_00501510, DAT_00501514;
extern int DAT_00501464, DAT_00501460, DAT_0050132c;
extern char DAT_004f3bd8[];          // "CPUSplit0": the digit at [8] is patched in the loop
extern char DAT_004f3bc8[];          // "CPUFTCSplit0": digit at [11]

struct Raw2 { int a, b; };
struct Raw3 { int a, b, c; };
struct Raw4 { int a, b, c, d; };


// Float member copy of a config vector (as Copy3 in LoadCarIni); the CP macros copy as ints.
static inline void Copy3(float* d, const ConfigVector3& c) { d[0] = c.values[0]; d[1] = c.values[1]; d[2] = c.values[2]; }
static __forceinline void Set4(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
// Only used for the ForceRange pairs below.
#define FLD(T, o) (*(T*)((unsigned char*)this + (o)))
// Member copies of config vectors as ints (the original moves them through integer registers).
#define CP2(m, e) { r_ = (const int*)&(e); ((int*)&(m))[0] = r_[0]; ((int*)&(m))[1] = r_[1]; }
#define CP3(m, e) { r_ = (const int*)&(e); ((int*)&(m))[0] = r_[0]; ((int*)&(m))[1] = r_[1]; ((int*)&(m))[2] = r_[2]; }
// Left raw: typing the ForceRange pairs (forceRange[20][2] in the header, offset 0x38c) flips LoadConfig's split-time operand order.
#define CP2o(o, e) { r_ = (const int*)&(e); FLD(int, o) = r_[0]; FLD(int, (o) + 4) = r_[1]; }

// Sound-name assigns of R0-T6: the original calls std::string::_Grow out of line but copies and terminates inline.
struct SndStr {
    char al;
    char* p;
    unsigned n, r;
    bool Grow(unsigned n, bool trim);
};
#pragma comment(linker, "/alternatename:?Grow@SndStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
static __forceinline void SetSnd(std::string& d, const char* s)
{
    SndStr& t = (SndStr&)d;
    unsigned n = strlen(s);
    if (t.Grow(n, true)) {
        memcpy(t.p, s, n);
        char* e = t.p;
        t.n = n;
        e[n] = 0;
    }
}

static __forceinline void AppS(std::string& d, const char* s)
{
    SndStr& t = (SndStr&)d;
    unsigned n = strlen(s);
    if (std::string::npos - t.n <= n)
        std::_Xlen();
    unsigned m;
    if (0 < n && t.Grow(m = t.n + n, false)) {
        char* d2 = t.p + t.n;
        std::char_traits<char>::copy(d2, s, n);
        t.p[t.n = m] = 0;
    }
}

// A copy of the stage name: the constructor zeroes the members inline and calls assign(x, 0, npos) out of line.
struct NameStr {
    std::allocator<char> al;
    char* p;
    unsigned n, r;
    NameStr(const std::string& x) : al(*(const std::allocator<char>*)&x)
    {
        p = 0, n = 0, r = 0;
        Assign(x, 0, std::string::npos);
    }
    ~NameStr() { typedef std::string S; ((S*)this)->~S(); }
    void Assign(const std::string& x, unsigned pos, unsigned cnt);
    operator std::string&() { return *(std::string*)this; }
};
#pragma comment(linker, "/alternatename:?Assign@NameStr@@QAEXABV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")

// assign(const char*) with _Grow expanded but _Eos left as a call (T7-T9Sound).
struct XS : std::string {
    void EosX(unsigned n);
    unsigned MaxSz() const;
    void TidyX(bool b);
    void CopyX(unsigned n);
    static unsigned char& Rc(const char* u) { return ((unsigned char*)u)[-1]; }
    void Asg(const char* s)
    {
        SndStr& t = *(SndStr*)this;
        unsigned n = strlen(s);
        if (MaxSz() < n)
            std::_Xlen();
        bool ok;
        if (t.p != 0 && Rc(t.p) != 0 && Rc(t.p) != 255) {
            if (n == 0) {
                --Rc(t.p), TidyX(false);
                ok = false;
            } else {
                CopyX(n);
                ok = true;
            }
        } else if (n == 0) {
            TidyX(true);
            ok = false;
        } else {
            if (31 < t.r || t.r < n) {
                TidyX(true);
                CopyX(n);
            }
            ok = true;
        }
        if (ok) {
            memcpy(t.p, s, n);
            EosX(n);
        }
    }
};
#pragma comment(linker, "/alternatename:?MaxSz@XS@@QBEIXZ=?max_size@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?TidyX@XS@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?CopyX@XS@@QAEXI@Z=?_Copy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?EosX@XS@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")

// FUNCTION: RALLYTROPHY 0x411600
// Why it matches: the sun colours are copied with the float Copy3 helper and the static one is scaled through a
// `float* w` (LoadCarIni 0x462350 does the same with its wiper angles): VC6 then issues the static x load after
// the first dynamic store, as the original. The FTC default splits `q = v; q = q * G; q = q * 1000` (fld v first);
// the split times are indexed off this, buf is char[8], v is declared once per branch (see the 2026-12-09 lines).
// History: analysis/history/unk_411170.md
void StageConfigLoader::LoadConfig(const char* path)
{
    const int* r_;
    ConfigVector3 fog;
    Config cfg;
    cfg.Define(DAT_004f3198, 0x11d);
    cfg.Load(path, true, false, 0);
    CP2(animalSpeed, cfg.GetVector2("AnimalSpeed"));
    animalAnimationSpeed = cfg.GetFloat("AnimalAnimationSpeed");
    animalActivateDistance = cfg.GetFloat("AnimalActivateDistance");
    animalScareDistance = cfg.GetFloat("AnimalScareDistance");
    animalPropability = cfg.GetFloat("AnimalPropability");
    weatherEffect = cfg.GetInt("WeatherEffect");
    fogMode = cfg.GetInt("FogMode");
    CP2(fogRange, cfg.GetVector2("FogRange"));
    fogDensity = cfg.GetFloat("FogDensity");
    fog = cfg.GetVector3("FogColor");
    fogA = 0;
    fogR = (char)RoundF(fog.values[0]);
    fogG = (char)RoundF(fog.values[1]);
    fogB = (char)RoundF(fog.values[2]);
    driveLightIntensity = cfg.GetFloat("DriveLightIntensity");
    CP3(skidMarkColor, cfg.GetVector3("SkidMarkColor"));
    skidMarkColor[0] *= 0.003921569f;
    skidMarkColor[1] *= 0.003921569f;
    skidMarkColor[2] *= 0.003921569f;
    CP3(ambientColor, cfg.GetVector3("AmbientColor"));
    ambientColor[0] *= 0.003921569f;
    ambientColor[1] *= 0.003921569f;
    ambientColor[2] *= 0.003921569f;
    Copy3(sunColorStatic, cfg.GetVector3("SunColorStatic"));
    Copy3(sunColorDynamic, cfg.GetVector3("SunColorDynamic"));
    float* w = sunColorStatic;
    w[0] *= 0.003921569f;
    w[1] *= 0.003921569f;
    w[2] *= 0.003921569f;
    sunColorDynamic[0] *= 0.003921569f;
    sunColorDynamic[1] *= 0.003921569f;
    sunColorDynamic[2] *= 0.003921569f;
    CP2(shadowRange, cfg.GetVector2("ShadowRange"));
    CP2(shadowScale, cfg.GetVector2("ShadowScale"));
    ConfigVector4 col;
    col = cfg.GetVector4("ParticleColor");
    Set4(particleColor, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    col = cfg.GetVector4("InteriorWindowColor");
    Set4(interiorWindowColor, col.values[0] * 0.003921569f, col.values[1] * 0.003921569f, col.values[2] * 0.003921569f, col.values[3] * 0.003921569f);
    lensFlare = cfg.GetInt("LensFlare");
    SetSnd(lensFlareSettings, cfg.GetString("LensFlareSettings"));
    flareAlphaScale = cfg.GetFloat("FlareAlphaScale");
    *(Raw4*)splashColor[0] = *(Raw4*)&cfg.GetVector4("SplashColor1");
    *(Raw4*)splashColor[1] = *(Raw4*)&cfg.GetVector4("SplashColor2");
    *(Raw4*)splashColor[2] = *(Raw4*)&cfg.GetVector4("SplashColor3");
    *(Raw4*)splashColor[3] = *(Raw4*)&cfg.GetVector4("SplashColor4");
    splashRate[0] = cfg.GetFloat("SplashRate1");
    splashRate[1] = cfg.GetFloat("SplashRate2");
    splashRate[2] = cfg.GetFloat("SplashRate3");
    splashRate[3] = cfg.GetFloat("SplashRate4");
    dynamics[0] = cfg.GetInt("R0Dynamics");
    dynamics[1] = cfg.GetInt("R1Dynamics");
    dynamics[2] = cfg.GetInt("R2Dynamics");
    dynamics[3] = cfg.GetInt("R3Dynamics");
    dynamics[4] = cfg.GetInt("R4Dynamics");
    dynamics[5] = cfg.GetInt("T0Dynamics");
    dynamics[6] = cfg.GetInt("T1Dynamics");
    dynamics[7] = cfg.GetInt("T2Dynamics");
    dynamics[8] = cfg.GetInt("T3Dynamics");
    dynamics[9] = cfg.GetInt("T4Dynamics");
    dynamics[10] = cfg.GetInt("T5Dynamics");
    dynamics[11] = cfg.GetInt("T6Dynamics");
    dynamics[12] = cfg.GetInt("T7Dynamics");
    dynamics[13] = cfg.GetInt("T8Dynamics");
    dynamics[14] = cfg.GetInt("T9Dynamics");
    dynamics[15] = cfg.GetInt("S0Dynamics");
    dynamics[16] = cfg.GetInt("S1Dynamics");
    dynamics[17] = cfg.GetInt("S2Dynamics");
    dynamics[18] = cfg.GetInt("S3Dynamics");
    dynamics[19] = cfg.GetInt("S4Dynamics");
    elasticity[0] = cfg.GetFloat("R0Elasticity");
    elasticity[1] = cfg.GetFloat("R1Elasticity");
    elasticity[2] = cfg.GetFloat("R2Elasticity");
    elasticity[3] = cfg.GetFloat("R3Elasticity");
    elasticity[4] = cfg.GetFloat("R4Elasticity");
    elasticity[5] = cfg.GetFloat("T0Elasticity");
    elasticity[6] = cfg.GetFloat("T1Elasticity");
    elasticity[7] = cfg.GetFloat("T2Elasticity");
    elasticity[8] = cfg.GetFloat("T3Elasticity");
    elasticity[9] = cfg.GetFloat("T4Elasticity");
    elasticity[10] = cfg.GetFloat("T5Elasticity");
    elasticity[11] = cfg.GetFloat("T6Elasticity");
    elasticity[12] = cfg.GetFloat("T7Elasticity");
    elasticity[13] = cfg.GetFloat("T8Elasticity");
    elasticity[14] = cfg.GetFloat("T9Elasticity");
    elasticity[15] = cfg.GetFloat("S0Elasticity");
    elasticity[16] = cfg.GetFloat("S1Elasticity");
    elasticity[17] = cfg.GetFloat("S2Elasticity");
    elasticity[18] = cfg.GetFloat("S3Elasticity");
    elasticity[19] = cfg.GetFloat("S4Elasticity");
    bodyFriction[0] = cfg.GetFloat("R0BodyFriction");
    bodyFriction[1] = cfg.GetFloat("R1BodyFriction");
    bodyFriction[2] = cfg.GetFloat("R2BodyFriction");
    bodyFriction[3] = cfg.GetFloat("R3BodyFriction");
    bodyFriction[4] = cfg.GetFloat("R4BodyFriction");
    bodyFriction[5] = cfg.GetFloat("T0BodyFriction");
    bodyFriction[6] = cfg.GetFloat("T1BodyFriction");
    bodyFriction[7] = cfg.GetFloat("T2BodyFriction");
    bodyFriction[8] = cfg.GetFloat("T3BodyFriction");
    bodyFriction[9] = cfg.GetFloat("T4BodyFriction");
    bodyFriction[10] = cfg.GetFloat("T5BodyFriction");
    bodyFriction[11] = cfg.GetFloat("T6BodyFriction");
    bodyFriction[12] = cfg.GetFloat("T7BodyFriction");
    bodyFriction[13] = cfg.GetFloat("T8BodyFriction");
    bodyFriction[14] = cfg.GetFloat("T9BodyFriction");
    bodyFriction[15] = cfg.GetFloat("S0BodyFriction");
    bodyFriction[16] = cfg.GetFloat("S1BodyFriction");
    bodyFriction[17] = cfg.GetFloat("S2BodyFriction");
    bodyFriction[18] = cfg.GetFloat("S3BodyFriction");
    bodyFriction[19] = cfg.GetFloat("S4BodyFriction");
    roughness[0] = cfg.GetFloat("R0Roughness");
    roughness[1] = cfg.GetFloat("R1Roughness");
    roughness[2] = cfg.GetFloat("R2Roughness");
    roughness[3] = cfg.GetFloat("R3Roughness");
    roughness[4] = cfg.GetFloat("R4Roughness");
    roughness[5] = cfg.GetFloat("T0Roughness");
    roughness[6] = cfg.GetFloat("T1Roughness");
    roughness[7] = cfg.GetFloat("T2Roughness");
    roughness[8] = cfg.GetFloat("T3Roughness");
    roughness[9] = cfg.GetFloat("T4Roughness");
    roughness[10] = cfg.GetFloat("T5Roughness");
    roughness[11] = cfg.GetFloat("T6Roughness");
    roughness[12] = cfg.GetFloat("T7Roughness");
    roughness[13] = cfg.GetFloat("T8Roughness");
    roughness[14] = cfg.GetFloat("T9Roughness");
    roughness[15] = cfg.GetFloat("S0Roughness");
    roughness[16] = cfg.GetFloat("S1Roughness");
    roughness[17] = cfg.GetFloat("S2Roughness");
    roughness[18] = cfg.GetFloat("S3Roughness");
    roughness[19] = cfg.GetFloat("S4Roughness");
    sparks[0] = cfg.GetInt("R0Sparks");
    sparks[1] = cfg.GetInt("R1Sparks");
    sparks[2] = cfg.GetInt("R2Sparks");
    sparks[3] = cfg.GetInt("R3Sparks");
    sparks[4] = cfg.GetInt("R4Sparks");
    sparks[5] = cfg.GetInt("T0Sparks");
    sparks[6] = cfg.GetInt("T1Sparks");
    sparks[7] = cfg.GetInt("T2Sparks");
    sparks[8] = cfg.GetInt("T3Sparks");
    sparks[9] = cfg.GetInt("T4Sparks");
    sparks[10] = cfg.GetInt("T5Sparks");
    sparks[11] = cfg.GetInt("T6Sparks");
    sparks[12] = cfg.GetInt("T7Sparks");
    sparks[13] = cfg.GetInt("T8Sparks");
    sparks[14] = cfg.GetInt("T9Sparks");
    sparks[15] = cfg.GetInt("S0Sparks");
    sparks[16] = cfg.GetInt("S1Sparks");
    sparks[17] = cfg.GetInt("S2Sparks");
    sparks[18] = cfg.GetInt("S3Sparks");
    sparks[19] = cfg.GetInt("S4Sparks");
    splash[0] = cfg.GetInt("R0Splash");
    splash[1] = cfg.GetInt("R1Splash");
    splash[2] = cfg.GetInt("R2Splash");
    splash[3] = cfg.GetInt("R3Splash");
    splash[4] = cfg.GetInt("R4Splash");
    splash[5] = cfg.GetInt("T0Splash");
    splash[6] = cfg.GetInt("T1Splash");
    splash[7] = cfg.GetInt("T2Splash");
    splash[8] = cfg.GetInt("T3Splash");
    splash[9] = cfg.GetInt("T4Splash");
    splash[10] = cfg.GetInt("T5Splash");
    splash[11] = cfg.GetInt("T6Splash");
    splash[12] = cfg.GetInt("T7Splash");
    splash[13] = cfg.GetInt("T8Splash");
    splash[14] = cfg.GetInt("T9Splash");
    splash[15] = cfg.GetInt("S0Splash");
    splash[16] = cfg.GetInt("S1Splash");
    splash[17] = cfg.GetInt("S2Splash");
    splash[18] = cfg.GetInt("S3Splash");
    splash[19] = cfg.GetInt("S4Splash");
    skidmark[0] = cfg.GetInt("R0Skidmark");
    skidmark[1] = cfg.GetInt("R1Skidmark");
    skidmark[2] = cfg.GetInt("R2Skidmark");
    skidmark[3] = cfg.GetInt("R3Skidmark");
    skidmark[4] = cfg.GetInt("R4Skidmark");
    skidmark[5] = cfg.GetInt("T0Skidmark");
    skidmark[6] = cfg.GetInt("T1Skidmark");
    skidmark[7] = cfg.GetInt("T2Skidmark");
    skidmark[8] = cfg.GetInt("T3Skidmark");
    skidmark[9] = cfg.GetInt("T4Skidmark");
    skidmark[10] = cfg.GetInt("T5Skidmark");
    skidmark[11] = cfg.GetInt("T6Skidmark");
    skidmark[12] = cfg.GetInt("T7Skidmark");
    skidmark[13] = cfg.GetInt("T8Skidmark");
    skidmark[14] = cfg.GetInt("T9Skidmark");
    skidmark[15] = cfg.GetInt("S0Skidmark");
    skidmark[16] = cfg.GetInt("S1Skidmark");
    skidmark[17] = cfg.GetInt("S2Skidmark");
    skidmark[18] = cfg.GetInt("S3Skidmark");
    skidmark[19] = cfg.GetInt("S4Skidmark");
    effect1[0] = cfg.GetInt("R0Effect1");
    effect1[1] = cfg.GetInt("R1Effect1");
    effect1[2] = cfg.GetInt("R2Effect1");
    effect1[3] = cfg.GetInt("R3Effect1");
    effect1[4] = cfg.GetInt("R4Effect1");
    effect1[5] = cfg.GetInt("T0Effect1");
    effect1[6] = cfg.GetInt("T1Effect1");
    effect1[7] = cfg.GetInt("T2Effect1");
    effect1[8] = cfg.GetInt("T3Effect1");
    effect1[9] = cfg.GetInt("T4Effect1");
    effect1[10] = cfg.GetInt("T5Effect1");
    effect1[11] = cfg.GetInt("T6Effect1");
    effect1[12] = cfg.GetInt("T7Effect1");
    effect1[13] = cfg.GetInt("T8Effect1");
    effect1[14] = cfg.GetInt("T9Effect1");
    effect1[15] = cfg.GetInt("S0Effect1");
    effect1[16] = cfg.GetInt("S1Effect1");
    effect1[17] = cfg.GetInt("S2Effect1");
    effect1[18] = cfg.GetInt("S3Effect1");
    effect1[19] = cfg.GetInt("S4Effect1");
    effect2[0] = cfg.GetInt("R0Effect2");
    effect2[1] = cfg.GetInt("R1Effect2");
    effect2[2] = cfg.GetInt("R2Effect2");
    effect2[3] = cfg.GetInt("R3Effect2");
    effect2[4] = cfg.GetInt("R4Effect2");
    effect2[5] = cfg.GetInt("T0Effect2");
    effect2[6] = cfg.GetInt("T1Effect2");
    effect2[7] = cfg.GetInt("T2Effect2");
    effect2[8] = cfg.GetInt("T3Effect2");
    effect2[9] = cfg.GetInt("T4Effect2");
    effect2[10] = cfg.GetInt("T5Effect2");
    effect2[11] = cfg.GetInt("T6Effect2");
    effect2[12] = cfg.GetInt("T7Effect2");
    effect2[13] = cfg.GetInt("T8Effect2");
    effect2[14] = cfg.GetInt("T9Effect2");
    effect2[15] = cfg.GetInt("S0Effect2");
    effect2[16] = cfg.GetInt("S1Effect2");
    effect2[17] = cfg.GetInt("S2Effect2");
    effect2[18] = cfg.GetInt("S3Effect2");
    effect2[19] = cfg.GetInt("S4Effect2");
    reset[0] = cfg.GetInt("R0Reset");
    reset[1] = cfg.GetInt("R1Reset");
    reset[2] = cfg.GetInt("R2Reset");
    reset[3] = cfg.GetInt("R3Reset");
    reset[4] = cfg.GetInt("R4Reset");
    reset[5] = cfg.GetInt("T0Reset");
    reset[6] = cfg.GetInt("T1Reset");
    reset[7] = cfg.GetInt("T2Reset");
    reset[8] = cfg.GetInt("T3Reset");
    reset[9] = cfg.GetInt("T4Reset");
    reset[10] = cfg.GetInt("T5Reset");
    reset[11] = cfg.GetInt("T6Reset");
    reset[12] = cfg.GetInt("T7Reset");
    reset[13] = cfg.GetInt("T8Reset");
    reset[14] = cfg.GetInt("T9Reset");
    reset[15] = cfg.GetInt("S0Reset");
    reset[16] = cfg.GetInt("S1Reset");
    reset[17] = cfg.GetInt("S2Reset");
    reset[18] = cfg.GetInt("S3Reset");
    reset[19] = cfg.GetInt("S4Reset");
    CP2o(0x38c, cfg.GetVector2("R0ForceRange"));
    CP2o(0x394, cfg.GetVector2("R1ForceRange"));
    CP2o(0x39c, cfg.GetVector2("R2ForceRange"));
    CP2o(0x3a4, cfg.GetVector2("R3ForceRange"));
    CP2o(0x3ac, cfg.GetVector2("R4ForceRange"));
    CP2o(0x3b4, cfg.GetVector2("T0ForceRange"));
    CP2o(0x3bc, cfg.GetVector2("T1ForceRange"));
    CP2o(0x3c4, cfg.GetVector2("T2ForceRange"));
    CP2o(0x3cc, cfg.GetVector2("T3ForceRange"));
    CP2o(0x3d4, cfg.GetVector2("T4ForceRange"));
    CP2o(0x3dc, cfg.GetVector2("T5ForceRange"));
    CP2o(0x3e4, cfg.GetVector2("T6ForceRange"));
    CP2o(0x3ec, cfg.GetVector2("T7ForceRange"));
    CP2o(0x3f4, cfg.GetVector2("T8ForceRange"));
    CP2o(0x3fc, cfg.GetVector2("T9ForceRange"));
    CP2o(0x404, cfg.GetVector2("S0ForceRange"));
    CP2o(0x40c, cfg.GetVector2("S1ForceRange"));
    CP2o(0x414, cfg.GetVector2("S2ForceRange"));
    CP2o(0x41c, cfg.GetVector2("S3ForceRange"));
    CP2o(0x424, cfg.GetVector2("S4ForceRange"));
    SetSnd(sounds[0], cfg.GetString("R0Sound"));
    SetSnd(sounds[1], cfg.GetString("R1Sound"));
    SetSnd(sounds[2], cfg.GetString("R2Sound"));
    SetSnd(sounds[3], cfg.GetString("R3Sound"));
    SetSnd(sounds[4], cfg.GetString("R4Sound"));
    SetSnd(sounds[5], cfg.GetString("T0Sound"));
    SetSnd(sounds[6], cfg.GetString("T1Sound"));
    SetSnd(sounds[7], cfg.GetString("T2Sound"));
    SetSnd(sounds[8], cfg.GetString("T3Sound"));
    SetSnd(sounds[9], cfg.GetString("T4Sound"));
    SetSnd(sounds[10], cfg.GetString("T5Sound"));
    SetSnd(sounds[11], cfg.GetString("T6Sound"));
    ((XS&)sounds[12]).Asg(cfg.GetString("T7Sound"));
    ((XS&)sounds[13]).Asg(cfg.GetString("T8Sound"));
    ((XS&)sounds[14]).Asg(cfg.GetString("T9Sound"));
    cfg.Close();
    char buf[8];
    itoa(stageNumber, buf, 10);
    NameStr nm(stageName);
    std::string& name = nm;
    AppS(name, "data/stagetimes");
    AppS(name, buf);
    AppS(name, ".ini");
    cfg.Define(DAT_004f3a80, 0x1a);
    cfg.Load(name.c_str(), true, false, 0);
    int level = DAT_0050132c;
    if (DAT_00501464 == 3 || DAT_00501454 != 0)
        level = 1;
    int i;
    if (DAT_00501460) {
        switch (level) {
        case 0: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCNovice")); break;
        case 2: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCExpert")); break;
        default: CP3(commentTimes, cfg.GetVector3("CommentTimesFTCIntermediate")); break;
        }
        ConfigVector3 v;
        for (i = 0; i < 10; i++) {
            DAT_004f3bc8[11] = (char)(i + '0');
            v = cfg.GetVector3("CPUFTCSplit0");
            switch (level) {
            case 0:
                cpuSplitMs[i] = RoundF(v.values[0] * 1000.0f);
                { float q = DAT_0050150c * v.values[0]; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
                break;
            case 2:
                cpuSplitMs[i] = RoundF(v.values[2] * 1000.0f);
                { float q = DAT_00501514 * v.values[2]; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
                break;
            default:
                cpuSplitMs[i] = RoundF(v.values[1] * 1000.0f);
                { float q = v.values[1]; q = q * DAT_00501510; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
                break;
            }
        }
    } else {
        switch (level) {
        case 0: CP3(commentTimes, cfg.GetVector3("CommentTimesNovice")); break;
        case 2: CP3(commentTimes, cfg.GetVector3("CommentTimesExpert")); break;
        default: CP3(commentTimes, cfg.GetVector3("CommentTimesIntermediate")); break;
        }
        ConfigVector3 v;
        for (i = 0; i < 10; i++) {
            DAT_004f3bd8[8] = (char)(i + '0');
            v = cfg.GetVector3("CPUSplit0");
            switch (level) {
            case 0:
                cpuSplitMs[i] = RoundF(v.values[0] * 1000.0f);
                { float q = v.values[0] * DAT_0050150c; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
                break;
            case 2:
                cpuSplitMs[i] = RoundF(v.values[2] * 1000.0f);
                { float q = v.values[2] * DAT_00501514; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
                break;
            default:
                cpuSplitMs[i] = RoundF(v.values[1] * 1000.0f);
                { float q = v.values[1] * DAT_00501510; q = q * 1000.0f; cpuSplitScaledMs[i] = RoundF(q); }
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
void SceneSetup::FUN_004137c0(const FlareString& dir)
{
    if (AT(int, 0x218) != 0) {
        char mapKey[10] = "Ring00Map";
        char sizeKey[20] = "Ring00SizeSharpness";
        char locKey[18] = "Ring00ScaleLocRot";
        FlareString path;
        path.AssignTmp(FlarePath("data/global/flares/", AT(FlareString, 0x21c)), 0, std::string::npos);
        Config config;
        config.Define(FlareKeys, 0x33);
        if (!config.Load(path.c_str(), true, false, 0)) {
            const char* pp = ""; if (path.ptr) pp = path.ptr;
            FlareString msg("Invalid storage file: ");
            throw std::logic_error(*(std::string*)&MissingText2(msg, pp));
        }
        Sky* sky = new Sky;
        AT(Sky*, 0x6ac) = sky;
        ATP(sky, int, 0xf60) = AT(int, 0x1c);
        ATP(sky, int, 0xf64) = AT(int, 0x20);
        ATP(sky, int, 0xf68) = AT(int, 0x24);
        int rings = config.GetInt("NumberOfRings");
        path.Assign("data/global/flares/");
        FlareString layer(*(TmpString*)&path);
        const char* glow = config.GetString("GlowMap");
        layer.Append(glow, strlen(glow));
        float glowSize = config.GetFloat("GlowSize");
        sky->SetBase(layer.c_str(), (TextureLoader*)&AT(char, 0xd4), glowSize);
        for (int i = 0; i < rings; i++) {
            char t = "0123456789"[i / 10];
            char o = "0123456789"[i % 10];
            mapKey[4] = t; sizeKey[4] = t; locKey[4] = t;
            mapKey[5] = o; sizeKey[5] = o; locKey[5] = o;
            layer.AssignTmp(*(TmpString*)&path, 0, std::string::npos);
            const char* map = config.GetString(mapKey);
            layer.Append(map, strlen(map));
            const ConfigVector2& s2 = config.GetVector2(sizeKey);
            ConfigVector2 size = { s2.values[0], s2.values[1] };
            const ConfigVector3& l3 = config.GetVector3(locKey);
            ConfigVector3 loc = { l3.values[0], l3.values[1], l3.values[2] };
            const char* lp = layer.ptr; if (lp == 0) lp = "";
            AT(Sky*, 0x6ac)->AddLayer(lp, (TextureLoader*)&AT(char, 0xd4), size.values[0], size.values[1], loc.values[0], loc.values[1], loc.values[2]);
        }
    }
    if (AT(int, 0x22c) != 0) switch (AT(int, 0x22c)) {
    case 1:
        AT(WeatherEffect*, 0x6b0) = new RainEffect((TextureLoader*)&AT(char, 0xd4), 0x400, 0x200);
        break;
    case 2:
        AT(WeatherEffect*, 0x6b0) = new SnowFall((TextureLoader*)&AT(char, 0xd4), 0x1000);
        break;
    }
#define loader ((TextureLoader*)&AT(char, 0xd4))
    FlareStringInl skid;
    skid.AssignTmp(MissingText2(dir, "SkidMark1.tga"), 0, std::string::npos);
    Texture* sk = loader->Load(skid.c_str(), 0x40);
    AT(int, 0x974) = 0;
    SetV3(AT(float, 0x968), AT(float, 0x96c), AT(float, 0x970), AT(float, 0x1b8), AT(float, 0x1bc), AT(float, 0x1c0));
    AT(int, 0x978) = 0;
    AT(int, 0x984) = 0;
    AT(int, 0x97c) = 0;
    AT(int, 0x980) = 0;
    AT(int, 0x958) = 0;
    AT(int, 0x95c) = 0;
    AT(int, 0x960) = 0;
    AT(int, 0x964) = 0;
    AT(Texture*, 0x908) = sk;
    AT(int, 0x92c) = 4;
    AT(int, 0x9a0) = 0xd;
    AT(int, 0x9a4) = 2;
    AT(int, 0x920) = 5;
    AT(int, 0x924) = 6;
    AT(int, 0x948) = 0;
    AT(int, 0x94c) = 0;
    AT(int, 0x950) = 0;
    AT(int, 0x954) = 0x3f800000;
    AT(int, 0x9a8) = 0xf;

    FlareStringInl env;
    env.AssignTmp(MissingText2(dir, "CarBodyEnv"), 0, std::string::npos);
    {
        char num[20];
        FUN_004c1902(AT(int, 4), num, 10);
        env.Add(num);
    }
    env.Add(".tga");
    AT(Texture*, 0x9e4) = loader->Load(env.c_str(), 0x40);
    env.AssignTmp(AT(TmpString, 8), 0, std::string::npos);
    env.Add("textures/particles.tga");
    FlareRect rc = AT(FlareRect, 0x1f8);
    AT(Sprite*, 0x9dc) = new Sprite;
    ATP(AT(Sprite*, 0x9dc), Texture*, 0) = loader->Load(env.c_str(), 0x40);
    SetF(ATP(AT(Sprite*, 0x9dc), float, 0x60), rc.v[0]);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x98), 0xd);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x9c), 2);
    SetF(ATP(AT(Sprite*, 0x9dc), float, 0x64), rc.v[1]);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x18), 5);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x1c), 2);
    SetF(ATP(AT(Sprite*, 0x9dc), float, 0x68), rc.v[2]);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x6c), 0);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x70), 0);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x74), 0);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x78), 0);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x7c), 0);
    SetI(ATP(AT(Sprite*, 0x9dc), int, 0x24), 4);
    Sprite* b = new Sprite;
    ATP(b, Texture*, 0) = ATP(AT(Sprite*, 0x9dc), Texture*, 0);
    SetF(ATP(b, float, 0x60), rc.v[0]);
    SetI(ATP(b, int, 0x98), 0xd);
    SetI(ATP(b, int, 0x9c), 2);
    SetF(ATP(b, float, 0x64), rc.v[1]);
    SetI(ATP(b, int, 0x18), 5);
    SetI(ATP(b, int, 0x1c), 6);
    SetI(ATP(b, int, 0x6c), 0);
    SetF(ATP(b, float, 0x68), rc.v[2]);
    AT(Sprite*, 0x9e0) = b;
    SetI(ATP(b, int, 0x70), 0);
    SetI(ATP(b, int, 0x74), 0);
    SetI(ATP(b, int, 0x78), 0);
    SetI(ATP(b, int, 0x7c), 0);
    SetI(ATP(b, int, 0x24), 4);
    AT(int, 0x714) = 0;
    AT(int, 0x718) = 0;
    AT(int, 0x71c) = 0;
    AT(int, 0x720) = 0;
    AT(int, 0x840) = -1;
    AT(int, 0x724) = 0;
    AT(int, 0x728) = 0;
    AT(int, 0x72c) = 0;
    AT(int, 0x730) = 0;
    AT(int, 0x7e8) = 0;
    AT(int, 0x7ec) = 0;
    AT(int, 0x7f0) = 0;
    AT(int, 0x7f4) = 0;
    AT(int, 0x6cc) = 2;
    AT(int, 0x6d0) = 2;
    AT(int, 0x750) = 2;
    AT(int, 0x6f0) = 1;
    AT(int, 0x74c) = 0xb;
    AT(int, 0x7a0) = 2;
    AT(int, 0x7a4) = 2;
    AT(int, 0x820) = 0xb;
    AT(int, 0x7f8) = 0;
    AT(int, 0x76c) = -1;
    AT(int, 0x7fc) = 0;
    AT(int, 0x800) = 0;
    AT(int, 0x804) = 0;
    AT(int, 0x824) = 2;
    AT(int, 0x7c4) = 1;
#undef loader
}

