// Stage::Stage (0x40c9b0): loads a stage - track/stage config, the stage model (objects, lights,
// splits, checkpoints, signs), sky/sun, collision model, grid, AI path.
#include <new>
#include <string>
#include <vector>
#include <stdexcept>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "stage.h"
#include "load_progress.h"
#include "unk_414330.h"
#include "x87_cross.h"
#include "scene_object.h"
#include "debug_log.h"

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

static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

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
