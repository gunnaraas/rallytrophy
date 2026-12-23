// 2026-12-14 (iteration 173): 0x4649f0..0x464aa0 (CarEventQueue dtor, ResetMessage, LightRec ctor, SoundLayer ctor/dtor) are compiler-generated or inline members the Car constructor uses (COMDATs the linker placed after pair 0x4649c0); not split.
// Car constructor file (0x45e480-0x464aaf): CarObject (the original Car::Car / Car::~Car), the car.ini, tire.ini and
// texture loaders and the small helpers. Map: analysis/range-45e480.md. Layout: include/unk_45e480.h.
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_45e480.h"
#include "unk_4af950.h"             // ModelFile (2026-12-15, iteration 244: its one definition)
#include "unk_46a8a0.h"
#include "unk_4666a0.h"
#include "unk_465e90.h"
#include "unk_47c460.h"
#include "unk_4741a0.h"
#include "unk_468c40.h"
#include "unk_4ba440.h"
#include "unk_46fdf0.h"
#include <math.h>
#include <stdlib.h>
#include "debug_log.h"
#include <string.h>
#include <stdlib.h>
#include <string.h>

// ---- declarations for the constructor 0x45e480 ----
//
// Conventions of this file (details in the notes of the constructor):
//  - CF(T, off) reads/writes a car.ini field of the Car by byte offset (the fields that no module names yet).
//  - VC6 spends a small inline budget per function: the later call sites get expanded, the earlier ones stay calls.
//    The constructor is so large that its early std::string / std::vector calls (0x402700 _Tidy, 0x402980 _Grow,
//    0x402960 _Eos, 0x403ba0 append, 0x4bcf30 reserve, 0x409130 operator+) are out of line while the late ones are
//    expanded; CarString, PathString and PtrVec write each site the way the original has it.

extern int DAT_00508f60;               // number of cars created so far (1 << n marks the parts of a car)
extern int DAT_005012f0;
extern int DAT_00501428;
extern int DAT_0050145c;
// 2026-12-23 (iteration 320): the material change shared by the four "#E1" lamp arms and the "#E" arm of the constructor. The original loads
// all operands into registers before the stores, as for an inline function's arguments; the function itself is inferred, not proved.
// 2026-12-23 (iteration 324): SetLampMaterial is replaced by one setter per field (SetOpacity, SetBlend, SetAlpha, Flags) above the constructor; the
// original's store order comes out of those. Previous lines: commit 56a4a7e1.
extern const float DAT_004e1c38;       // 0.008: size passed to the window / lamp glow objects
extern CarClassRow DAT_004fb0f8[];     // the car class table (12 bytes per row)
extern unsigned int DAT_004fb130[];    // car.ini checksum per car model
extern unsigned int DAT_004fb188[];    // engine.ini checksum
extern unsigned int DAT_004fb1e0[];    // tires.ini checksum

// Passes a float through an inline function's parameter (the copy then goes through the FPU).
inline float PassFloat(float v)
{
    return v;
}


char* CarCopy(char* dst, const char* src, size_t n); // 0x461a10 (std::char_traits<char>::copy)

// A std::string (same layout) whose pieces the original's constructor keeps out of line or expands inline
// at fixed places: _Tidy 0x402700, _Grow 0x402980, _Eos 0x402960, append 0x403ba0, destructor 0x430720.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class CarString {
public:
    CarString(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~CarString();                      // 0x430720
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void AppendOut(const char* s, unsigned int n); // 0x403ba0
    void AppendInline(const char* s) { AppendInline(s, strlen(s)); }
    void AppendInline(const char* s, unsigned int m)
    {
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = len + m, false)) {
            std::char_traits<char>::copy(ptr + len, s, m);
            Eos(n);
        }
    }
    // The late copy of the directory name (basic_string(const basic_string&) expanded inline, with max_size() and
    // _Copy left as calls).
    CarString(const CarString& x) : alloc(x.alloc)
    {
        ptr = 0;
        len = 0;
        res = 0;
        unsigned int n = x.len;
        if (std::string::npos < n) {
            n = std::string::npos;
        }
        if (0 < n && n == x.len && Refcnt(x.c_str()) < 254) {
            ptr = (char*)x.c_str();
            len = x.len;
            res = x.res;
            ++Refcnt(ptr);
        } else if (GrowCallTidyCall(n, true)) {
            memcpy(ptr, x.c_str(), n);
            ptr[len = n] = 0;
        }
    }
    // append(const char*) expanded inline: _Grow with the constant max_size, std::char_traits<char>::copy as a call.
    void AppendLate(const char* s)
    {
        unsigned int m = strlen(s);
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && GrowConst(n = len + m, false)) {
            CarCopy(ptr + len, s, m);
            Eos(n);
        }
    }
    unsigned int MaxSize() const;      // 0x402aa0 (std::string::max_size)
    void Copy(unsigned int n);         // 0x402ab0 (std::string::_Copy)
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
#define CARSTRING_GROW_BODY(TIDY_FALSE)                                                              \
    if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {                                        \
        if (n == 0) {                                                                                \
            --Refcnt(ptr), TIDY_FALSE;                                                               \
            return false;                                                                            \
        } else {                                                                                     \
            Copy(n);                                                                                 \
            return true;                                                                             \
        }                                                                                            \
    }                                                                                                \
    if (n == 0) {                                                                                    \
        if (trim) {                                                                                  \
            Tidy(true);                                                                              \
        } else if (ptr != 0) {                                                                       \
            Eos(0);                                                                                  \
        }                                                                                            \
        return false;                                                                                \
    } else {                                                                                         \
        if (trim && (31 < res || res < n)) {                                                         \
            Tidy(true);                                                                              \
            Copy(n);                                                                                 \
        } else if (!trim && res < n) {                                                               \
            Copy(n);                                                                                 \
        }                                                                                            \
        return true;                                                                                 \
    }
    // _Grow with max_size() and _Tidy() as calls (rearlight name, late path copy).
    bool GrowCallTidyCall(unsigned int n, bool trim)
    {
        if (MaxSize() < n) {
            std::_Xlen();
        }
        CARSTRING_GROW_BODY(Tidy(false))
    }
    // _Grow with max_size() folded to 0xfffffffd.
    bool GrowConst(unsigned int n, bool trim)
    {
        if (0xfffffffd < n) {
            std::_Xlen();
        }
        CARSTRING_GROW_BODY((ptr = 0, len = 0, res = 0))
    }
    // assign(const char*) expanded inline (the name of the left rear light glow object).
    // 2026-12-23 (iteration 323): the buffer pointer is taken before the copy, as in ObjectName::Assign. Previous lines: commit 1a3dffb7.
    void AssignInline(const char* s)
    {
        unsigned int n = strlen(s);
        if (GrowCallTidyCall(n, true)) {
            char* p = ptr;
            memcpy(p, s, n);
            len = n;
            p[n] = 0;
        }
    }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
    operator const std::string&() const { return *(const std::string*)this; }
    const char* CStrOut() const;       // 0x464980 (std::string::c_str, out of line)
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
class CtorPathString {
public:
    ~CtorPathString();                     // 0x430720 (std::string destructor, out of line)
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
CtorPathString JoinPath(const CarString& dir, const char* name); // 0x409130 (operator+)
TmpString CarPath(const CarString& dir, const char* name); // 0x409130 (operator+)

// Byte-offset access to the car.ini fields of the car that no other module names yet.

// Methods of objects the constructor wires together (all out of line in the original).
// 2026-12-15 (iteration 237): EffectView::SetParent is SceneNode::AttachTo 0x4b2b30 (the wheels, skid marks and emitters derive SceneNode); old text:
#if 0
struct EffectView {
    void SetParent(void* parent);      // 0x4b2b30: attach an effect to the car body
};
#endif
// 2026-12-16 (iteration 246): ConstructPtr, PtrVec and PtrVectorOps take Sprite (were MaterialSprite: the list and vector elements are the loader's Sprites).
void ConstructPtr(Sprite** p, Sprite* const& v); // 0x403140 (std::_Construct, cdecl)
// std::vector<MaterialSprite*> as the constructor uses it: insert(end(), 1, x) is expanded inline from the VC6 STL
// source, with _Construct, _Ucopy and _Ufill left as calls (0x403140, 0x424320, 0x424350).
struct PtrVec {
    BYTE alloc;
    Sprite** first;            // 0x04
    Sprite** last;             // 0x08
    Sprite** end;              // 0x0c
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    Sprite** Ucopy(Sprite** f, Sprite** l, Sprite** d); // 0x424320
    // _Ucopy expanded inline (the reallocating insert), with _Construct left as a call.
    Sprite** UcopyInline(Sprite* const* f, Sprite* const* l, Sprite** d)
    {
        for (; f != l; ++d, ++f) {
            ConstructPtr(d, *f);
        }
        return d;
    }
    void Ufill(Sprite** d, unsigned int n, Sprite* const& x);            // 0x424350
};

struct PtrVectorOps {
    void Insert(Sprite** pos, unsigned int n, Sprite* const* value); // 0x4bc680 (vector::insert(pos, n, x))
};
// 2026-12-15 (iteration 237): MeshView::Link is MeshModel::SetDeformSource 0x4b91c0 (include/unk_4b8b10.h); old text:
#if 0
struct MeshView {
    void Link(SnapMesh* other);        // 0x4b91c0: join a mesh to the body mesh
};
#endif
// 2026-12-15 (iteration 218): BodyView (SetCollision 0x41c920) and BodyObject (the car body, ctor 0x41bab0, 0x284 bytes) are the CarBody (include/unk_41b9e0.h). Old text:
#if 0
struct BodyView {
    void SetCollision(ModelFilePart* part); // 0x41c920
};

// The car body (Car+0x24, 0x284 bytes, ctor 0x41bab0).
class BodyObject : public PolyObject {
public:
    BodyObject(ModelFilePart* part, float mass, RawVec3* b, RawVec3* c); // 0x41bab0
    BYTE data[0x280];
};
#endif
// 2026-12-15 (iteration 226): the drive-light caster is ShadowCaster of include/unk_4ba440.h (ShadowCaster : ShadowObject : SceneNode, ctor 0x4ba5a0, 0x178 bytes;
// the members ShadowView named are SceneNode::id / position / local / boundsA.d / name and ShadowObject::q128 / f158..f174). Stand-ins follow, disabled:
#if 0
// The drive-light caster (Car+0x1f18, 0x178 bytes, ctor 0x4ba5a0): only the fields the constructor sets.
class ShadowObject : public PolyObject {
public:
    ShadowObject();                    // 0x4ba5a0
    BYTE data[0x174];
};
struct ShadowView {
    BYTE unk0[8];
    int bits;                          // 0x08
    BYTE unkc[0x14 - 0xc];
    RawVec3 pos;                       // 0x14
    RawMatrix matrix;                  // 0x20
    BYTE unk60[0xc4 - 0x60];
    float fc4;                         // 0xc4
    BYTE unkc8[0x114 - 0xc8];
    std::string name;                  // 0x114
    BYTE unk124[4];
    float f128, f12c, f130, f134;      // 0x128..
    BYTE unk138[0x158 - 0x138];
    float f158, f15c, f160, f164, f168, f16c, f170, f174;
};
#endif
// The reflection renderer (Car+0x20ec, 0x330 bytes, ctor 0x4703c0).
// 2026-12-15 (iteration 226): GlowObject is ModelObject (include/model_object.h, the glow-copy overload 0x4a6ac0); the stand-in follows, disabled:
#if 0
// The glow / window sprite objects (0x12c bytes, ctor 0x4a6ac0).
class GlowObject : public EffectBase {
public:
    // 2026-12-15 (iteration 208): the parent parameter is the CarBody* member's type; old declaration line:
    // GlowObject(PolyObject* body, MaterialSprite* material, float size); // 0x4a6ac0
    GlowObject(CarBody* body, MaterialSprite* material, float size); // 0x4a6ac0
    BYTE data[0x12c - 4];
};
#endif
// A material of the model (node data of the three material lists).
static inline void Set2f(float* d, float a, float b) { d[0] = a; d[1] = b; }
static inline void Set3f(float* d, float a, float b, float c) { d[0] = a; d[1] = b; d[2] = c; }
static inline void Set4f(float* d, float a, float b, float c, float e) { d[0] = a; d[1] = b; d[2] = c; d[3] = e; }
// The float at +0xc of spring block k (Car+0xcf4 + k*0x34). An indexed element store: VC6 then reloads setup[2]
// after each one, as the original does.
static inline void SetSpringC(CarSpring* spring, int k, float v) { spring[k].springConst = v; }
// A store through a wheel reference: VC6 keeps the later `|=` on the flags word as a read-modify-write.
static inline void SetTouching(Wheel& w) { w.touching = 1; }
// The damper mode and rate of one spring block (+0x2c, +0x30).
// 2026-12-23 (iteration 322): was SetSpringDamp(CarSpring*, int mode, float rate) with the bumper length passed as int bits; it is the
// bumper length and rate, both floats. Previous lines: commit 0ef44b3d.
static inline void SetBumper(CarSpring& spring, float length, float rate)
{
    spring.limit = length;
    spring.dampRate = rate;
}
// The name string of a scene object (std::string::assign(const char*) expanded inline, _Grow out of line): the
// original keeps the buffer pointer from before the copy for the terminator.
struct ObjectName : WheelNameString {
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            char* p = ptr;
            memcpy(p, s, n);
            len = n;
            p[n] = 0;
        }
    }
};
// A position in the material list; the loop reads the material and steps through inline members.
// 2026-12-16 (iteration 246): the list is CarList<Sprite*> (was CarList<MaterialSprite*>; Data returned MaterialSprite*).
struct MaterialIter {
    MaterialIter(CarList<Sprite*>::Node* first) : node(first) {}
    Sprite* Data() const { return node->data; }
    void Advance() { node = node->Next(); }
    CarList<Sprite*>::Node* node;
};
// 2026-12-15 (iteration 225): TexView retired: MatView::texture is the real Texture* (alphaBoost +0x60, EnableAlpha 0x4a82b0); old text:
#if 0
struct TexView {
    BYTE unk0[0x60];
    int f60;                           // 0x60
    void FUN_004a82b0();               // 0x4a82b0
};
#endif

// NONMATCHING: RALLYTROPHY 0x45e480
// 13542 vs 13705 bytes. Logic complete (call sequence, constants, strings and all EH state stores match: 463/461
// key lines). Remaining differences: stack frame layout (locals sit 0x1c bytes lower than in the original, so almost
// every [ebp-N] operand differs), register choice in the long constant-store runs, the dead ShadowCaster stores and
// the std::string/vector inline-vs-call decisions of VC6's per-function inline budget, which are reproduced with
// CarString/PtrVec/ModelObject helpers (see the declarations above).
// Tried 2026-10-30 night: 11 variants moving/scoping `number` (top, before dir, int[10], block-scoped), sized probes, hoisting driverDir; frame is 0x1d8 vs 0x1bc because `number` sits at ebp-0xe4 (below driverDir) while the original has it at -0x70 right under dir, sharing space with later scalars; block scope moves it to the bottom (-0x1e4) with no frame shrink, declaration order has no effect; still 1124 insns differ.
// Tried 2026-11-01 re-pass: `number` was too big; VC6 sorts large locals to the bottom, so char number[0x28] sat below driverDir and grew the frame by 0x1c; char number[12] (the _itoa max for an int) matches the frame size 0x1bc and the ModelFile slots (1124->1102 insns, 13556 bytes); still differs: number sits at -0x88 not -0x70 (orig has it above the 12-byte Vec3 slots), plus const-store register choice and Bal/inline budget. Block-scoping number or the CarPath temps, driverDir hoisting, int[3] views change nothing.
// 2026-11-13 pass: 1102 -> 1047 insns differ, 13556 -> 13606 bytes (orig 13705). Material names are a std::string-like sub-object (MatName::c_str(), so VC6 reloads the pointer at each strcmp instead of CSE'ing it into edi); wheel inertia/1-over-inertia through a local float (fld/fst/fdiv st,st(1) shape); setup[2]-indexed copies through Set2f/Set3f inline setters (args evaluated right to left = original's fld/fld/fstp/fstp pairs). Open: setup[2] reloaded between single copies, dead-param slot order (a18/c1c/w/bodyPart), tyreLod base 8 bytes high, 1ec4 |= folded to mov.
// 2026-12-05 (rung 10, eax/cl string lead): all three inline _Grow sites now have the original's ptr/refcount registers. The late path copy (copy ctor) calls _Tidy(false) after --Refcnt (orig `push edi; jmp`), not three stores: GrowCall dropped for GrowCallTidyCall; CarString::c_str written `ptr == 0 ? "" : ptr` (orig's cmp/mov 0/je/mov shape). 13606 -> 13597 bytes (the 3 stores were 9 bytes too many), insdiff --norm changed lines 1588 -> 1525. The append's copy-ctor `ptr[len = n] = 0` still gets [ecx+eax] for the orig's [eax+ecx] (assign/EosInline/comma forms: no change).
// 2026-12-05 (rung 10, debug-log lever): the 1.00 twin really starts at 0x4583b0 (v100.py/v100log.py locate 0x4590c0, mid-function) and has 29 logger calls, all restored with DEBUG_LOG at their 1.00 positions. Logs alone: size unchanged (13597), insdiff --norm 1525 -> 1487. Three clears are unrolled loops with their own zero register in the original (xor reg,reg + stores): the four ints at 0x1c73c and the tyreLod[]/tyre[] arrays (two loops after the part-pointer initialisers; the part-sort prologue now matches except for slots); first argument stores reordered (ownsCaches, damaged, model, slot, flags: loads f/g/c as the original, last two stores still swapped). Now 13601 bytes, 9780 -> 9097 differing, --norm 1525 -> 1079, raw 2089. Open leads: (1) frame: the original has number[8] at -0x70 above tyreLod plus ONE more 4-byte slot: lampA (the 0x1088 copy used by the generic "#E" arm) sits alone at -0x8c while lampB is a register copy (mov ecx,edx) at -0x30; ours merges lampA/lampB, so number[8] gives frame 0x1b8 (1.00 size) and number[12] hides it. Any lampB redefinition un-merges them and gives 0x1bc with lampA at -0x8c, but no neutral spelling found (lampB = lampA, chained assign, const, unsigned, 4-byte struct, const-ref setter, member read in the loop all merge; float locals give fld/fstp). (2) vec1bcc4.push_back(node->data) for the hand insert twin gives the original's second copy loop (19 missing instructions) but VC6 then inlines _Construct/_Ucopy/_Ufill everywhere (13602 bytes, --norm 1274): needs the CarString twins as real std::string first so the inline budget is spent as in the original. (3) hood/trunk identity: per matrix the original stores ones 5,0,15,10 then zeros 2,1,4,9,3,7,6,11,8,14,13,12, trunk lagging hood; a RawMatrix::SetIdentity-shaped helper gives 15,10,5,0 and hoists only m[9] (no gain). (4) member-ctor block: eax/ecx/edx rotation starts at vec1430's allocator byte (orig stores al before loading 0x11). No logger calls in the 1.00 twins of LoadCarIni/LoadTiresIni/LoadTextures/dtor, so their pads stay.
// 2026-12-08 (rung 10, size gap, ~75 compiles): 13601 -> 13668 bytes (104 -> 37 short), insdiff --norm 1077 -> 1015, raw 2087 -> 1845 (differing bytes 9097 -> 9235: alignment shifts). (1) Realloc insert: both _Ucopy loops through an inline PtrVec::UcopyInline(f, l, d) (the hand loop `F != v->last` was folded away as P == last; +51 bytes, the missing second copy loop). (2) Stores through inline helpers kill same-typed CSEs: indexed SetSpringC(spring, k, v) for the four single spring copies (orig reloads setup[2] after each), SetTouching(wheel[k]) (orig keeps `|= 2` / `|= 1` on 0x1ec4 as or-to-memory), then `int level = setup[2]` for the Set3f block (no reloads there). (3) Drive light: Set3f(&f128, shadowTint) (x by int move, y/z by FPU), member-wise shadowPos copy (this-relative, no lea), `Vec3 axis(1, 0, 0)` (stores before EH state 0x74), second f134 store through `shadow->` (orig keeps both f134 stores; a single `sv->` pair is dead-store merged), ObjectName::Assign keeping the buffer pointer from before the memcpy (both name sites now exact). (4) "#E" arm `int fl = m->flags` (orig splits load/or/store); MaterialIter for the material loop (vector insert registers). Left: material loop keeps node in edi across the strcmp chain (orig reloads [ebp+0x20] in every arm and loads l58/l68/c1c into registers, ours uses memory operands: ~20 bytes); a diagnostic escaping &it (not kept) reproduces the orig shape and gives 13695, so the orig loop variable is memory-resident across calls, natural form not found (reference-param Advance, inline-member iterator, hoisted/renamed locals, declaration order, dropped DEBUG_LOGs: no change). lampA/lampB slot (9), the 0x11b0/0x1274 int register copies (4: chained/read-back/helper forms give none), AppendInline lea vs add (1). (Merge review 2026-12-08: the ((ShadowView*)shadow)->f134 alias store is steering in a non-exact function and was reverted to sv->f134: 13668 -> 13662.)
// 2026-12-08 (rung 10, h1, ~95 compiles): 13662 -> 13661 bytes, differing 9200 -> 8636, insdiff --norm 1058 -> 622, raw 1848 -> 1750. (1) Bug fix: only the body/trunkCrash/hoodCrash releases sit inside `if (kind != 1 && (noLod || !DAT_0050145c))`; the tyre loop and the obj2018..obj1ff0 releases are unconditional (orig je targets; -8 bytes, short jumps). (2) f134: 1.00 (0x45a6c6) has Set3f(tint), shadow = so, f134 = 0; 1.01 adds a colour block, so the first f134 store is Set4f(&f128, 1, 1, 0.85f, 0) after the unchanged Set3f(tint) (not DSE'd against the later sv->f134 = 0; also fixes the 0.85 store position; +6). (3) AppendInline split like std::string::append(s) -> append(s, n) and std::char_traits<char>::copy (orig lea [ecx+edi] and add/mov edi: hunk exact, +1). (4) SetSpringDamp(&spring[k], mode, rate) for the 0x11b0/0x1274 pairs: same size, but the member-ctor block and string prologue (first ~340 insns) now match. (5) `float* pos = wheel[i].position` (wheel IV based like the orig) and `SnapObject* bodyObject` before meshes.At(0) (lea ecx,[eax+0x124]). goto next -> continue (same code). Tried, no gain: the 0x11b0/0x1274 int register copies (indexed SetSpringI/SetSpringDamp reload per call +12, chained/read-back/local/ReadInt/DWORD casts, driverDir position/strcpy (+20, not intrinsic-constant)/memcpy: the orig keeps rep movs after the d80 store, ours hoists it); material iterator: rearlight/#E arms through an inline SetLampMaterial(m, mode, opacity, extra, brightness) helper load their operands into registers like the orig, but node stays in edi and the headlight_left tail is no longer cross-jumped (13696, +35 of duplicated tail; with a diagnostic &it escape the arms match but the tail stays split), not kept; Data()/Advance via pointer params, friend Step(&it), pointer-to-iterator, empty base, second field, dtor, shared node with the final loop, 15 per-loop counters: node never leaves edi; 1.00 keeps the node in memory too ([ebp+0x10]). Hood/trunk 1fec/1fd8 and level/inc scheduling: source order does not move them. Left: iterator/arms (~15-25), lampA/lampB (9), int copies (4), first f134 store 2 insns late.
// 2026-12-09 (rung 2, size gap 13661 vs 13705, ~55 compiles, no source change kept): size-gap map by call offsets: ours +9 at the number[] string block (`number` at [ebp-0x88] disp32 vs the original's [ebp-0x70] disp8, three lea uses x 3 bytes), then -26 over the material arms and about -10 in the string/lamp regions. The arm gap is register pressure: ours keeps the loop node in edi (head `mov edi,[ebp+0x20]`, first arm `mov edi,[edi+8]`), so l58/l68/c1c/lamp operands fold as memory operands (`and ecx,[esi+0x9c]`, `or ecx,[ebp-N]`) and the loads schedule later; the original reloads node from [ebp+0x20] in every arm and has edi free to preload l68 (~3 bytes per arm). Tried without effect: plain Node* loop var with node->data/Next(), do-while with the advance in the condition, for-scoped iterator, named data local, a second iterator copy (copy-propagated), two-member iterator, tmp in the iterator (escapes it: slot leaves g's param slot, 13673), ProbeEsc(&it) after the loop (13685, node slot moves to [ebp-0x10], insdiff worse), volatile node (13665), g itself as the node (13661), `fl |= c1c` split (13667, insdiff 386 -> 361 but bytes worse), `c1c | fl`, unsigned c1c, ternary l58/l68 (434), lampA/lampB order and late lampA (merge persists; `lampA = 0` after its use un-merges them, 13671, but changes behaviour across iterations). A `while (it.node)` loop with Advance dropped (not equivalent: `continue` skips it) moved +9 out of the number block (inline-budget shift), so the Next() call count of the loop tail also feeds the budget.
// 2026-12-09 (iteration 122, rung 3b, ~35 compiles, no source change kept): ehmap shows the original's `new` temps in the dead param slots [ebp+0x10/0x1c/0x20/0x8] (states 78-123), so node sharing g's slot is natural; the loop node still takes edi in ours while the original keeps it in memory with edi free as scratch. Tried: one function-scope `MaterialSprite* ms` for all arms (390, same bytes), `data = it.Data()` once per iteration (13620, insdiff 540), `ms = (MaterialSprite*)m` (13630, 512), `it` declared at function top / before a18 / before nightCar (identical), final copy loop with function-scope node (identical), wheel loop `double rearC`/store reorder (+4 insdiff), hood/trunk zero-store groups moved around 1fec/1fd8/1fb0 (identical: VC6 sorts the constant stores whatever the source order). driverDir declaration moved before `int level` or before the first Set3f: 8636 -> 8622 differing bytes but insdiff 386 -> 388, not kept; its position barely moves the rep movs (the original interleaves it after the 0x1274 load). Leads: node/edi remains the main arm-size gap (~15-25 bytes/arm group); no register-count variant changes it.
// 2026-12-14 (iteration 152, rung 3b, ~75 compiles): 13661 bytes unchanged, differing 8636 -> 8622, insdiff --norm 386 unchanged. Kept (natural): the argument copies written `flags = g; model = c; slot = f;` and `kind = d; arg1bcec = e;` (VC6 emits such a group with its last statement first: the original's f/g/c and e/d loads and stores are now exact). Ruled out, identical bytes: SetSpringDamp by reference, const-ref params, swapped (rate, mode) params, enum mode type, all damp-call orders (VC6 sorts that store block); the 0x8 store at 3 positions, drive-light Set4f/f174/bits orders (norm 402-412), window flags expression orders (canonicalised), c1c |= 0x100, w/c1c declaration order, "#E" arm b87 before flags, `continue` replaced by a lampTex test (jump-threaded to identical code). Damp pairs as 2-iteration loops are not unrolled (+lines). Float lampA/lampOpacity/lampB with a float f4c: fld/fstp copies (B alone 13678 but 8773 bytes, norm 373). A shared SetLampMaterial helper for the 4 light arms and "#E": 13696/13702 but 8751+ bytes, norm 457. Findings: (1) node keeps edi by reference count: replacing even one arm's `it.Data()` with `(MaterialSprite*)m` moves it from [ebp+0x20] to [ebp+0x18] (still edi), all 8 frees edi (13630), so the original's node has our count but loses edi to something else; adding 1-30 one-use locals at the top changes nothing (not a candidate limit). (2) With the argument-copy order fixed, v14 (+0x14) and a18 (+0x18) now take the original's dead-parameter slots; only c1c (ours +0xc, orig +0x1c) and w (ours +0x1c, orig +0xc) stay swapped: both have 2 defs + 9 reads (an 11:11 tie the original gives to c1c).
// 2026-12-14 (iteration 160, rung 3b, ~12 compiles, no source change kept): 13661 bytes / 8622 differing / insdiff --norm 386 unchanged. Tried, all neutral or worse: rearC inlined into the divide (13657, 390), wheel-loop int copies moved after both divides (390), damp ints through locals dm1/dm2 (392), the whole SetSpringDamp group moved before the Set3f block (8627, 422), c1c assigned in every switch arm instead of `= 0` (13645, 8744), w clamp as ternary (identical) or through an inline Clamp255 helper (same bytes, 390; w has 1 def + 9 reads, c1c/w slots unchanged). sizegap -v attributes -51 bytes to the driverDir/damp region but the raw diff shows only a 5-byte net shift there (ours hoists the driverDir rep movs/digit cluster above the 0xd9c Set3f; the orig keeps it after the last damp fstp, and ours defers the final damp fstp [0xd80] past the zero stores and the `test al,al`); the size gap is spread over the material arms (node in edi) as before.
// 2026-12-17 (iteration 254, 2 compiles, no change kept: 13661 / 8622): the part-name fallback as the c_str() ternary (`part->name.ptr ? part->name.ptr : NullStr::Get()`, the MeshSet::Load lever) moves the _Nullstr store after the test (8622, raw insdiff +6 lines); the original stores _Nullstr first and overwrites it ([ebp+0x10] before the je), which is the kept `name = NullStr::Get(); if (part->name.ptr) name = part->name.ptr;` form.
// SYMBOL: ??0Car@@QAE@PAVTextureCacheState@@HHHHHI@Z
// 2026-12-15 (iteration 210): the SYMBOL was ??0CarObject@@QAE@PAVCarTextureCache@@HHHHHI@Z (CarObject is renamed Car).
// 2026-12-15 (iteration 239): the SYMBOL was ??0Car@@QAE@PAVCarTextureCache@@HHHHHI@Z (CarTextureCache is TextureCacheState).
// 2026-12-23 (iteration 320): 13661 -> 13656 bytes (original 13705), 8622 -> 4358 differing; aligned instruction lines -336/+320 -> -285/+270. Real types: Sprite for the
// materials (was MatView / MatName), CarLight for the lights (LightView), ParallelShadow for the reflection (ReflectionObject), SceneTransform,
// the CarSetup arrays by name (CF offsets), MeshChunk::material for the glow copies (offset +0x34). Previous lines: commit ec81b350.
// Bug fix: the name compares are _stricmp (0x4ce290 folds case), not strcmp. char number[8] now gives the original frame.
// Still stand-ins: CarString / CtorPathString / PtrVectorOps. With real std::string and std::vector everywhere the inliner (B = 2 * S, S = 15557
// nodes) spends the budget differently: 13980 bytes, -740/+849. In the original the total passes 35000 inside `path += "dirt.tga"`
// (every later inline function is a call), and the budget left at vec1bcc4.push_back is about 22400 to 24300. That needs S of about 12700
// to 13600 and some 20 to 90 more small inline functions than ours; which ones is not known, so the stand-ins stay.
// 2026-12-23 (iteration 322): 13656 -> 13662 bytes, 4358 -> 2836 differing, raw insdiff 945 -> 778 lines. Kept: the tire model is released
// through the pointer at Wheel+0x108 (SceneNode::firstChild), not &wheel[i].tire; SetBumper with two floats; c1c is set after the vf76 call;
// the material copy is a plain `new Sprite`. Previous lines: commit 0ef44b3d.
// Inline budget (traced): every inline site, even a small free one, lowers the share (budget left / sites left). In this form the two TriCollector
// members keep their vector constructor inline only while few sites are added: with SetFollower / SetZero / FirstMesh the constructor becomes a
// call (frame +4). That needs `std::vector<Tri*> hits` in TriCollector instead of TriVector (one constructor level less). With it the reset
// block and the driverDir block are exact: analysis/leads/car_ctor_322.patch, 2745 differing.
// In the original the share at `dir += number` is below 111 and at the next `+=` at least 111; we have too few sites there (163, about 222-247 needed).
// 2026-12-23 (iteration 323): 13662 -> 13665 bytes, 2836 -> 2790 differing, raw insdiff 776 -> 629 lines. CarString::AssignInline keeps the buffer
// pointer in a local across the copy, as ObjectName::Assign does. Previous lines: commit 1a3dffb7.
// 1.00 log calls: all 29 of 0x4583b0 pass only a format string and all are here already, at the same places: no missing inline sites come from them.
// Inline budget, simulated with real std::string / std::vector: the original's calls (from `dir += number` on) all fit S of about 12900 to 13250 nodes
// with about 215 to 222 sites. The best real-string form has 14676 nodes and 209 sites (14244 bytes), so 1500 to 2000 nodes are still too many.
// `reserve` is a call in the original where a direct site would be inlined, so it probably sits in an inline TriCollector member (a guess).
// Loop node, traced: its web has weight 4 when it is coloured and gets edi; the original keeps it in memory, which needs weight 0: one reload marker
// more or one reference less. The `while (node)` form, field setters, arm helpers and direct Data() calls do not change that with the header patch.
// Leads (both need the header line of analysis/leads/car_ctor_322.patch): analysis/leads/car_ctor_323a.patch, one setter per material field in the
// loop: 13705 bytes, the original's length, 2180 differing; analysis/leads/car_ctor_323b.patch, setters and push_back through a vector view: 1618.
// Without the header line the same setters move the frame: 10395 to 10501 differing.
// 2026-12-23 (iteration 324): 13665 -> 13702 bytes, 2790 -> 1214 differing, raw insdiff 629 -> 247 lines. TriCollector::hits is a std::vector<Tri*> now
// (include/unk_418570.h), so the setters below fit the budget; vec1430.Reserve (one inline level down, else reserve is expanded: 13994 bytes) and the
// real vec1bcd4.push_back. Each material arm stores in the original's order: opacity, blend, alpha, (source, dest), flags. Previous lines: commit 56a4a7e1.
// Open: number[] sits at -0x80 (original -0x70), tyreLod at -0x78 (-0x80), l68 / l64 / l60 / l5c turned by one place; the first `so->color134`
// store is 3 instructions late; vec1bcc4's insert and the path copy are stand-ins (the original has the real push_back and std::string).
// Real std::string / std::vector everywhere (analysis/leads/car_ctor_324_real.patch, not merged: 13478 bytes, 8786 differing): in the original every
// call after `path += "dirt.tga"` (c_str, Next, Data, FirstMesh, ResetMessage, 0x48e660, ~string) is an inline function refused past the 35000 total,
// and the loop's Next after ~string points to `while (node) { ...; node = node->Next(); }`. Simulated with inlsim.py on that lead: all key sites but the
// last `+=` agree at 14250 to 14290 nodes with its 303 sites (it has 14185); no size tried expands that `+=` as well.
static inline void SetFollower(SpringFollower& f, float stiffness, float damping, float rest, float lower, float upper)
{
    f.stiffness = stiffness;
    f.damping = damping;
    f.rest = rest;
    f.lower = lower;
    f.upper = upper;
}
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
static inline void SetInertia(Wheel& w, float inertia) { w.inertia = inertia; w.invInertia = 1.0f / inertia; }
static inline void SetBlend(Sprite* m, int v) { m->unk38 = v; }
static inline void SetOpacity(Sprite* m, float v) { m->unk40[3] = v; }
static inline int& Flags(Sprite* m) { return m->unk9c; }
static inline void SetAlpha(Sprite* m, int v) { ((Color&)m->unk84).a = v; }
static inline void SetSource(Sprite* m, int v) { m->unk18 = v; }
static inline void SetDest(Sprite* m, int v) { m->unk1c = v; }
Car::Car(CarTextureCache* a, int b, int c, int d, int e, int f, unsigned int g)
{
    // ---- phase B/C: counters, the shared caches, default values ----
    int i;
    DAT_00508f60++;
    ownsCaches = 0;
    DEBUG_LOG("create car");
    damaged = 0;
    flags = g;
    model = c;
    slot = f;
    DEBUG_LOG("detail level");
    if (a) {
        modelCache = (CarModelCache*)((BYTE*)DAT_0056b0c8 + 0x139424);
        textureCache = a;
    } else {
        ownsCaches = 1;
        CarModelCache* mc = new CarModelCache;
        modelCache = mc;
        textureCache = new CarTextureCache;
        mc->grouped = 1;               // 2026-12-15 (iteration 239): was mc->flag0 (ModelCacheState::grouped)
    }
    int detail = DAT_004fb0f8[c].kind;
    if (detail >= 2 && !(g & 1)) {
        detail = 1;
    }
    textureCache->SetDetail(detail);
    kind = d;
    arg1bcec = e;
    tracks = 0;
    analog = 0;
    crashSample[0] = 0;
    crashSample[1] = 0;
    crashSample[2] = 0;
    crashSample[3] = 0;
    crashSample[4] = 0;
    crashSample[5] = 0;
    crashSample[6] = 0;
    crashHead = 0;
    for (i = 0; i < 8; i++) {
        crashSlot[i].id = 0;
    }
    setup[2] = 2;
    hitA = 0;
    hitB = 0;
    for (i = 0; i < 4; i++) {
        wheelDamage[i] = 0;
    }
    DEBUG_LOG("hood/trunk settings");
    damageZone1 = 0;
    damageZone2 = 0;
    damageBody = 0;
    damageZone3 = 0;
    hoodCrash = 0;
    trunkCrash = 0;
    hoodMatrix.Identity();
    trunkMatrix.Identity();
    SetFollower(follower0, 250.0f, 3.5f, 0.100000001f, 0, 0.5f);
    SetFollower(follower1, 250.0f, 3.5f, 0.100000001f, 0, 0.5f);
    stageRef.stage = 0;
    wipers = 0;
    set1ff8 = 0;
    rainy = 0;
    obj2004 = 0;
    obj2008 = 0;
    exhaustFlag = 0;
    body = 0;
    shadow = 0;
    marker = 0;
    window[0] = 0;
    obj1f2c = 0;
    obj1ff0 = 0;
    obj2018 = 0;
    obj201c = 0;
    unk2020 = 0;
    unk2024 = 0;
    obj2028 = 0;
    obj202c = 0;
    driver = 0;
    unk200c = 0;
    vec20c4.z = 0;
    vec20c4.y = 0;
    vec20c4.x = 0;
    vec20d0.z = 0;
    vec20d0.y = 0;
    vec20d0.x = 0;
    vec20ac.z = 0;
    vec20ac.y = 0;
    vec20ac.x = 0;
    indicatorRpm = 0;
    indicatorSpeed = 0;
    colourA = 0;
    colourB = 0;
    colourC = 0;
    set2080 = 0;
    set2084 = 0;
    set2088 = 0;
    set208c = 0;
    set2090 = 0;
    set2094 = 0;
    vec20b8.z = 0;
    vec20b8.y = 0;
    vec20b8.x = 0;
    noise = 0;
    interiorLo = 0;
    steeringLo = 0;
    interiorHi = 0;
    steeringHi = 0;
    metersKmh = 0;
    metersMph = 0;
    cockpit = 1;
    reflection = 0;
    player = 0;
    obj1bce4 = 0;
    for (i = 0; i < 4; i++) {
        shadowTyre[i] = 0;
    }
    DEBUG_LOG("lights");
    for (i = 0; i < 3; i++) {
        glow[2 + i] = 0;
        glow[5 + i] = 0;
    }
    DEBUG_LOG("reset collisionlist");
    glow[0] = 0;
    glow[1] = 0;
    lightsLit = 0;
    lightsBraking = 0;
    sprite1be90 = 0;
    vec1430.Reserve(0x400);
    vec1464.Reserve(0x400);

    // ---- phase D: file names, the loaders, the model files ----
    CarString dir("data/cars/car_");
    char number[8];
    _itoa(b, number, 10);
    dir.AppendOut(number, strlen(number));
    dir.AppendInline("/");
    DEBUG_LOG("load settings");
    LoadCarIni(CarPath(dir, "car.ini").c_str(), DAT_004fb130[b]);
    drivetrain.LoadConfig(CarPath(dir, "engine.ini").c_str(), DAT_004fb188[b]);
    LoadTiresIni(CarPath(dir, "tires.ini").c_str(), DAT_004fb1e0[b]);
    DEBUG_LOG("load materials");
    LoadTextures(dir);
    CtorPathString modelPath = JoinPath(dir, "model.bmf");
    CtorPathString collisionPath = JoinPath(dir, "collision.bmf");
    if (!(flags & 4)) {
        InitSounds(dir);
    }
    int loadFlag = 0;
    if (DAT_005012f0) {
        loadFlag = 1;
    }
    // 2026-12-15 (iteration 244): interim view cast: ModelFile is the one class of include/unk_4af950.h, whose constructor takes the List<Sprite*>
    // the loader fills; Car::materials (CarList<MaterialSprite*>, 0xfac) is that list (same layout, AddTail 0x4aecf0) until CarList is List.
#if 0
    ModelFile modelFile(modelPath.c_str(), dir.c_str(), textureCache, &materials, loadFlag);
    ModelFile collisionFile(collisionPath.c_str(), dir.c_str(), textureCache, &materials, 0);
#endif
#if 0 // 2026-12-16 (iteration 246): the interim casts are gone: ModelFile takes CarList<Sprite*>* (include/unk_4af950.h), Car::materials is CarList<Sprite*>
    ModelFile modelFile(modelPath.c_str(), dir.c_str(), textureCache, (List<Sprite*>*)&materials, loadFlag);
    ModelFile collisionFile(collisionPath.c_str(), dir.c_str(), textureCache, (List<Sprite*>*)&materials, 0);
#endif
    ModelFile modelFile(modelPath.c_str(), dir.c_str(), textureCache, &materials, loadFlag);
    ModelFile collisionFile(collisionPath.c_str(), dir.c_str(), textureCache, &materials, 0);

    // ---- phase E: sort the parts of the model by name ----
    // 2026-12-15 (iteration 245): ModelFilePart is ModelObject (ModelFile::parts are the root nodes): the part locals are ModelObject*, bits is
    // SceneNode::id, pivot position, matrix local, name name.ptr; the `(const ModelObject*)part` / `(ModelObject*)part` casts are gone (old text: 7eb8e30).
    ModelObject* tyre[4];
    ModelObject* tyreLod[4];
    ModelObject* bodyPart = 0;
    ModelObject* bodyLod = 0;
    ModelObject* trunkPart = 0;
    ModelObject* hoodPart = 0;
    ModelObject* interiorHiPart = 0;
    ModelObject* crashPart = 0;
    ModelObject* trunkCrashPart = 0;
    ModelObject* hoodCrashPart = 0;
    for (i = 0; i < 4; i++) {
        tyreLod[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        tyre[i] = 0;
    }
    for (i = 0; i < (int)modelFile.parts.size(); i++) {
        ModelObject* part = modelFile.parts[i];
        part->id = 1 << DAT_00508f60;
        const char* name = NullStr::Get();
        if (part->name.ptr) {
            name = part->name.ptr;
        }
        if (!_stricmp(name, "body")) {
            bodyPart = part;
            DEBUG_LOG("body imported");
        } else if (!_stricmp(name, "body_lod")) {
            bodyLod = part;
            DEBUG_LOG("lod imported");
        } else if (!_stricmp(name, "hood")) {
            hoodMatrix = part->local;
            hoodPart = part;
            DEBUG_LOG("hood imported");
        } else if (!_stricmp(name, "trunk")) {
            trunkMatrix = part->local;
            trunkPart = part;
            DEBUG_LOG("trunk imported");
        } else if (!_stricmp(name, "wipers")) {
            wipers = new ModelObject(part);
            DEBUG_LOG("wipers imported");
        } else if (!_stricmp(name, "interior_lo")) {
            interiorLo = new ModelObject(part);
            DEBUG_LOG("interior imported");
        } else if (!_stricmp(name, "interior_hi")) {
            interiorHiPart = part;
        } else if (!_stricmp(name, "steering_wheel_lo")) {
            steeringLo = new ModelObject(part);
            DEBUG_LOG("lo-wheel imported");
        } else if (!_stricmp(name, "steering_wheel_hi")) {
            steeringHi = new ModelObject(part);
            DEBUG_LOG("hi-wheel imported");
        } else if (!_stricmp(name, "indicator_rpm")) {
            indicatorRpm = new ModelObject(part);
            vec2068.x = part->local.m[8];
            vec2068.y = part->local.m[9];
            vec2068.z = part->local.m[10];
            DEBUG_LOG("rpm indicators imported");
        } else if (!_stricmp(name, "indicator_speed")) {
            indicatorSpeed = new ModelObject(part);
            vec205c.x = part->local.m[8];
            vec205c.y = part->local.m[9];
            vec205c.z = part->local.m[10];
            DEBUG_LOG("speed indicators imported");
        } else if (!_stricmp(name, "tire_fl")) {
            tyre[0] = part;
            DEBUG_LOG("fl tire imported");
        } else if (!_stricmp(name, "tire_fr")) {
            tyre[1] = part;
            DEBUG_LOG("fr tire imported");
        } else if (!_stricmp(name, "tire_rr")) {
            tyre[2] = part;
            DEBUG_LOG("rr tire imported");
        } else if (!_stricmp(name, "tire_rl")) {
            tyre[3] = part;
            DEBUG_LOG("rl tire imported");
        } else if (!_stricmp(name, "tire_fl_lod")) {
            tyreLod[0] = part;
            DEBUG_LOG("fl lod tire imported");
        } else if (!_stricmp(name, "tire_fr_lod")) {
            tyreLod[1] = part;
            DEBUG_LOG("fr lod tire imported");
        } else if (!_stricmp(name, "tire_rl_lod")) {
            tyreLod[3] = part;
            DEBUG_LOG("rl lod tire imported");
        } else if (!_stricmp(name, "tire_rr_lod")) {
            tyreLod[2] = part;
            DEBUG_LOG("rr lod tire imported");
        } else if (!_stricmp(name, "shadow_tire_fl")) {
            shadowTyre[0] = new ModelObject(part);
        } else if (!_stricmp(name, "shadow_tire_fr")) {
            shadowTyre[1] = new ModelObject(part);
        } else if (!_stricmp(name, "shadow_tire_rr")) {
            shadowTyre[2] = new ModelObject(part);
        } else if (!_stricmp(name, "shadow_tire_rl")) {
            shadowTyre[3] = new ModelObject(part);
        }
#define LIGHT_BRANCH(NAME, SLOT, K, MIRROR)                                                          \
        else if (!_stricmp(name, NAME))                                                               \
        {                                                                                           \
            CarLight* light = new CarLight;                                                         \
            light->local = part->local;                                                             \
            light->position.x = part->position.x;                                                   \
            light->position.y = part->position.y;                                                   \
            light->position.z = part->position.z;                                                   \
            light->texture = flareTex[K];                                                           \
            light->SetSize(flare[K].radius);                                                        \
            light->bias = PassFloat(flare[K].bias);                                                 \
            if (MIRROR) {                                                                           \
                light->mirror = 1;                                                                  \
            }                                                                                       \
            light->exponent = PassFloat(flare[K].exponent);                                         \
            SLOT.light = light;                                                                     \
        }
        LIGHT_BRANCH("light_front_left01", lightFrontLeft[0], 0, 0)
        LIGHT_BRANCH("light_front_left02", lightFrontLeft[1], 0, 0)
        LIGHT_BRANCH("light_front_left03", lightFrontLeft[2], 0, 0)
        LIGHT_BRANCH("light_front_right01", lightFrontRight[0], 0, 1)
        LIGHT_BRANCH("light_front_right02", lightFrontRight[1], 0, 1)
        LIGHT_BRANCH("light_front_right03", lightFrontRight[2], 0, 1)
        LIGHT_BRANCH("light_rear_left", lightRear[0], 1, 0)
        LIGHT_BRANCH("light_rear_right", lightRear[1], 1, 1)
        LIGHT_BRANCH("light_brake_left", lightBrake[0], 2, 0)
        LIGHT_BRANCH("light_brake_right", lightBrake[1], 2, 1)
        LIGHT_BRANCH("light_reverse01", lightReverse[0], 3, 0)
        LIGHT_BRANCH("light_reverse02", lightReverse[1], 3, 1)
        else if (!_stricmp(name, "ext_pipe01"))
        {
            exhaustFlag = 1;
            exhaustPos.x = part->position.x;
            exhaustPos.y = part->position.y;
            exhaustPos.z = part->position.z;
        }
        if (!_stricmp(name, "body_crash") || !_stricmp(name, "crash")) {
            crashPart = part;
        }
        if (!_stricmp(name, "trunk_crash")) {
            trunkCrashPart = part;
        }
        if (!_stricmp(name, "hood_crash")) {
            hoodCrashPart = part;
        }
    }

    // ---- phase F: assemble the car from the parts ----
    CarClassRow* row = &DAT_004fb0f8[model];
    if (bodyLod && row->noLod) {
        bodyPart = bodyLod;
    }
    if (interiorHiPart && (row->hasInterior || (flags & 1))) {
        ModelObject* o = new ModelObject(interiorHiPart);
        o->flags |= 8;
        interiorHi = o;
        o->RebuildTriangleCache(); // 2026-12-15 (iteration 208): was FUN_004a6d30()
    }
    if (row->tyreLod) {
        for (i = 0; i < 4; i++) {
            if (tyreLod[i]) {
                tyre[i] = tyreLod[i];
            }
        }
    }
    if (row->noLod != row->unk7 && bodyLod) {
        obj1ff0 = new ModelObject(bodyLod);
    }
    // 2026-12-15 (iteration 218): the body is a CarBody (was `BodyObject* bo = new BodyObject(bodyPart, bodyParam, &bodyVecA, &bodyVecB); body = (CarBody*)bo;`
    // and `((SceneNode*)bo)->name`)
    body = new CarBody(bodyPart, bodyParam, &bodyVecA, &bodyVecB);
    ((ObjectName*)&body->name)->Assign("Rigidbody of the car");
    {
        for (i = 0; i < 4; i++) {
            ModelObject* t = tyre[i];
            MeshNode* mesh = t->meshes.At(0); // 2026-12-15 (iteration 237): was SnapMesh*
            float* sp = spring[i].anchor;
            sp[0] = t->position.x;
            sp[1] = t->position.y;
            sp[2] = t->position.z;
            float* pos = &wheel[i].position.x; // 2026-12-15 (iteration 237): SceneNode::position (was the float array)
            pos[0] = t->position.x;
            pos[1] = t->position.y;
            pos[2] = t->position.z;
            wheel[i].vec124.x = t->position.x;
            wheel[i].vec124.y = t->position.y;
            wheel[i].vec124.z = t->position.z;
            wheel[i].LoadModel(mesh); // 2026-12-15 (iteration 237): the tyre mesh (was `(const char*)mesh`)
        }
    }
    for (i = 0; i < (int)collisionFile.parts.size(); i++) {
        ModelObject* part = collisionFile.parts[i];
        if (!_stricmp(part->name.ptr ? part->name.ptr : NullStr::Get(), "collision")) {
            body->SetCollision(part);
        }
    }
    if (crashPart && !row->noLod && DAT_0050145c) {
        // 2026-12-15 (iteration 237): MeshModel::SetDeformSource on the body's first mesh; the view lines were
        // `SnapObject* bodyObject = (SnapObject*)body; SnapMesh* m = bodyObject->meshes.At(0); ((MeshView*)m)->Link(...)`
        MeshNode* m = body->meshes.At(0);
        m->SetDeformSource(crashPart->meshes.At(0));
    }
    if (!row->noLod) {
        if (hoodPart) {
            hoodCrash = new ModelObject(hoodPart);
        }
        if (trunkPart) {
            trunkCrash = new ModelObject(trunkPart);
        }
        if (trunkCrash && trunkCrashPart && DAT_0050145c) {
            MeshNode* m = trunkCrash->meshes.At(0); // 2026-12-15 (iteration 237): was `((SnapObject*)trunkCrash)` and MeshView::Link
            m->SetDeformSource(trunkCrashPart->meshes.At(0));
        }
        if (hoodCrash && hoodCrashPart && DAT_0050145c) {
            MeshNode* m = hoodCrash->meshes.At(0); // 2026-12-15 (iteration 237): was `((SnapObject*)hoodCrash)` and MeshView::Link
            m->SetDeformSource(hoodCrashPart->meshes.At(0));
        }
    }
    drivetrain.car = (DriveCar*)this;
    for (i = 0; i < 4; i++) {
        float radius = tireRadius;
        wheel[i].tireRadius = radius;
        wheel[i].invRadius = 1.0f / radius;
        float k = 1.0f / (radius * 3.14159274f);
        wheel[i].latRelaxRate = k;
        wheel[i].lonRelaxRate = k * 10.0f;
        wheel[i].car = this;
        wheel[i].side = i;
        wheel[i].tireMass = tireMass;
        float frontC = ffFrictionNominalLoad;
        wheel[i].invFfFrictionLoad = 1.0f / frontC;
        wheel[i].ffFrictionOffset = ffFrictionOffset;
        float rearC = ffCenteringNominalLoad;
        wheel[i].invFfCenteringLoad = 1.0f / rearC;
        wheel[i].ffCenteringOffset = ffCenteringOffset;
    }
    tractionMask = 0;
    if (frontTraction) {
        SetTouching(wheel[0]);
        SetTouching(wheel[1]);
        tractionMask |= 2;
    }
    if (rearTraction) {
        SetTouching(wheel[3]);
        SetTouching(wheel[2]);
        tractionMask |= 1;
    }
    SetInertia(wheel[0], frontTireMomentOfInertia);
    SetInertia(wheel[1], frontTireMomentOfInertia);
    SetInertia(wheel[3], rearTireMomentOfInertia);
    SetInertia(wheel[2], rearTireMomentOfInertia);
    // Iteration 192: the CF() reads below (bump/rebound sources, damper pairs 0, 2, 3) stay raw: typing them moves the
    // constructor from 8622 to 8629/8623 differing bytes (VC6 reschedules the copies); the same members are named in the header.
    Set2f(&spring[0].bump, frontBump[setup[2]], frontRebound[setup[2]]);
    Set2f(&spring[1].bump, frontBump[setup[2]], frontRebound[setup[2]]);
    Set2f(&spring[3].bump, rearBump[setup[2]], rearRebound[setup[2]]);
    Set2f(&spring[2].bump, rearBump[setup[2]], rearRebound[setup[2]]);
    SetSpringC(spring, 0, frontConst[setup[2]]);
    SetSpringC(spring, 1, frontConst[setup[2]]);
    SetSpringC(spring, 3, rearConst[setup[2]]);
    SetSpringC(spring, 2, rearConst[setup[2]]);
    int level = setup[2];
    Set3f(&spring[0].rest, frontRest[level], frontSuspMin, frontSuspMax);
    Set3f(&spring[1].rest, frontRest[level], frontSuspMin, frontSuspMax);
    Set3f(&spring[3].rest, rearRest[level], rearSuspMin, rearSuspMax);
    Set3f(&spring[2].rest, rearRest[level], rearSuspMin, rearSuspMax);
    // Iteration 193: the bumper lengths are floats (GetFloat) but the original copies them to the damper mode by mov; a
    // float mode (value or reference) costs +4..+110 differing bytes. The rate reads at 0x11b4/0x1278 stay raw (typed: +7).
    SetBumper(spring[0], frontBumperLength, frontBumperConst);
    SetBumper(spring[1], frontBumperLength, frontBumperConst);
    SetBumper(spring[3], rearBumperLength, rearBumperConst);
    SetBumper(spring[2], rearBumperLength, rearBumperConst);
    char driverDir[22] = "data/drivers/driver1/";
    SetZero(vec20c4);
    SetZero(vec20d0);
    driverDir[19] = (char)(driverType + '0');
    SetZero(vec2030);
    SetZero(vec203c);
    if (row->hasInterior || (flags & 1)) {
        LoadDriver(driverDir); // 2026-12-15 (iteration 208): was FUN_00455070(driverDir) (CarObject has no such method); 2026-12-15 (iteration 210): was ((Car*)this)->LoadDriver(driverDir) (one Car class now)
        if (row->hasInterior) {
            LoadWipers(dir);
            LoadRainDrops(dir);
        }
    }
    SetCockpitView(0); // 2026-12-15 (iteration 208): was SetCockpit(0); 2026-12-15 (iteration 210): was ((Car*)this)->SetCockpitView(0)
    AttachLights();

    // ---- phase G: free the owned objects of both model files ----
    for (i = 0; i < (int)modelFile.objects.size(); i++) {
        delete modelFile.objects[i];
    }
    for (i = 0; i < (int)collisionFile.objects.size(); i++) {
        delete collisionFile.objects[i];
    }

    // ---- phase H: attach effects and shadow to the body, kind-dependent lamp setup ----
    for (i = 0; i < 4; i++) {
        // 2026-12-15 (iteration 237): SceneNode::AttachTo (was `((EffectView*)&x)->SetParent(body)`)
        wheel[i].AttachTo(body);
        skid[i].AttachTo(body);
        skid[i].SetQuality(slot);
    }
    ShadowCaster* so = new ShadowCaster;
    Set3f(&so->color.x, shadowTint.x, shadowTint.y, shadowTint.z);
    Set4f(&so->color.x, 1.0f, 1.0f, 0.85f, 0.0f);
    so->f174 = 1.0f;
    so->id = ~(1 << DAT_00508f60) & 0x7f;
    shadow = so;
    so->color134 = 0;
    so->f158 = 150.0f;
    so->f16c = 0.08726646751f;
    so->f170 = 1.04719758034f;
    so->f160 = 0;
    so->f164 = 0.06f;
    so->f168 = 0;
    so->f15c = 2.0f;
    ((ObjectName*)&so->name)->Assign("drive light");
    so->position.x = shadowPos.x;
    so->position.y = shadowPos.y;
    so->position.z = shadowPos.z;
    so->boundsA.d = 150.0f;
    // RawMatrix is the SceneTransform (include/unk_46c2c0.h has the 0x4b5760 method)
    // 2026-12-15 (iteration 232): was `RawMatrix& lm = *(RawMatrix*)&so->local;` (RawMatrix is SceneTransform now).
    SceneTransform& lm = so->local;
    lm.SetIdentity();
    {
        Vec3 axis(1.0f, 0.0f, 0.0f);
        lm.FromAxisAngle(axis, shadowAngle * -0.0174532924f);
    }
    if (model != 0 || (flags & 1)) {
        so->AttachTo(body);
    }
    // 2026-12-15 (iteration 237): SceneNode::AttachTo (was `((EffectView*)&x)->SetParent(body)`)
    dust.AttachTo(body);
    debris.AttachTo(body);
    exhaust.AttachTo(body);
    spray.AttachTo(body);
    smokeB.AttachTo(body);
    if (indicatorRpm) {
        indicatorRpm->AttachTo(body);
    }
    if (indicatorSpeed) {
        indicatorSpeed->AttachTo(body);
    }
    if (trunkCrash) {
        trunkCrash->AttachTo(body);
    }
    if (hoodCrash) {
        hoodCrash->AttachTo(body);
    }
    if (wipers) {
        wipers->AttachTo(body);
    }
    ResetControls();
    if (!(flags & 2) && DAT_0056b0ac->vf76(0x12) && slot != 0) {
        ParallelShadow* ro = new ParallelShadow;
        reflection = (PolyObject*)ro;
        ro->Create((ShadowEngine*)DAT_0056b0ac, row->shadowSize);
    }
    float skidWidth = tireWidth;
    for (i = 0; i < 4; i++) {
        skid[i].fullWidth = skidWidth;
        skid[i].width = skidWidth * 0.5f;
    }
    // Iteration 193: alphaA/alphaB are floats (LoadCarIni GetFloat); the original copies them into the material's f4c by
    // plain mov through int locals. Float locals give fld/fstp copies (8622 -> 8759 differing bytes), so the bits are copied.
    // 2026-12-23 (iteration 320): float locals after all: written to Sprite::unk40[3] they give the original's mov copies, and lampA keeps
    // a stack slot of its own, which lets `number` have 8 bytes. Previous lines: commit ec81b350.
    float lampA = alphaA;
    float lampOpacity = alphaB;
    float lampB = alphaA;
    int v14 = FloatToInt(alphaB * 256.0f);
    int a18, i54, c1c = 0;
    int t1, t2;
    switch (kind) {
    case 2:
        a18 = 5;
        if (DAT_0056b0ac->vf76(1) && DAT_0056b0ac->vf76(3)) {
            i54 = 1;
            t1 = 3;
            v14 = 0;
        } else {
            i54 = 2;
            t1 = 4;
            lampOpacity = alphaA;
        }
        t2 = DAT_0056b0ac->vf76(0xb) ? 0xb : 0xc;
        break;
    case 1:
        a18 = 10;
        if (DAT_0056b0ac->vf76(6) && DAT_0056b0ac->vf76(8)) {
            i54 = 6;
            t1 = 8;
            v14 = 0;
        } else {
            i54 = 7;
            t1 = 9;
            lampOpacity = alphaA;
        }
        t2 = DAT_0056b0ac->vf76(0xd) ? 0xd : 0xe;
        c1c = 0x100;
        break;
    case 0:
        t1 = 0;
        i54 = 0;
        t2 = 0;
        a18 = 0;
        break;
    }
    window[1] = t1;
    window[2] = t2;
    int w = FloatToInt(alphaA * 256.0f);
    if (w > 255) {
        w = 255;
    }
    int l64, l5c, l60, l58, l68;
    if (row->hasInterior) {
        l64 = window[1];
        l5c = 5;
        l60 = 6;
        l58 = -1;
        l68 = 2;
    } else {
        l64 = window[2];
        l5c = 2;
        l60 = 1;
        l58 = -3;
        l68 = 0;
    }
    bool nightCar = slot == 2;
    if (!(flags & 1) && DAT_004fb0f8[model].kind == 2 && DAT_00501428 == 2) {
        nightCar = true;
    }
    if (lamp0.on) {
        lamp0.on->alphaBoost = v14;
    }

    // ---- phase I: the materials of the model ----
    void* dirt = 0;
    MaterialIter it(materials.m_head);
    for (; it.node; it.Advance()) {
        Sprite* m = it.Data();
        if (m->unkb8 != -1) {
            m->unk98 = 15;
        }
        if (m->name.size()) {
            if (strstr(m->name.c_str(), "#E")) {
                vec1bcd4.push_back(it.Data());
            }
        }
        if (!_stricmp(m->name.c_str(), "#E1 rearlight_left")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            lightBrake[0].target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lightBrake[0].off = it.Data()->texture;
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), DAT_004e1c38); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[0] = go;
            ((CarString*)&((SceneNode*)go)->name)->AssignInline("rearlights left");
            go->meshes.At(0)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 rearlight_right")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            lightBrake[1].target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lightBrake[1].off = it.Data()->texture;
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), DAT_004e1c38); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[1] = go;
            go->meshes.At(0)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 headlight_left")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            lightFrontLeft[0].target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lightFrontLeft[0].off = it.Data()->texture;
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), DAT_004e1c38); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[2] = go;
            go->meshes.At(0)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 headlight_right")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            lightFrontRight[0].target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lightFrontRight[0].off = it.Data()->texture;
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), DAT_004e1c38); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[5] = go;
            go->meshes.At(0)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 window front")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, l64);
            SetAlpha(m, w);
            SetSource(m, l5c);
            SetDest(m, l60);
            Flags(m) = (Flags(m) & l58) | l68 | c1c;
            lamp0.target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lamp0.off = it.Data()->texture;
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window back")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, l64);
            SetAlpha(m, w);
            SetSource(m, l5c);
            SetDest(m, l60);
            Flags(m) = (Flags(m) & l58) | l68 | c1c;
            lamp1.target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lamp1.off = it.Data()->texture;
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window leftside")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, l64);
            SetAlpha(m, w);
            SetSource(m, l5c);
            SetDest(m, l60);
            Flags(m) = (Flags(m) & l58) | l68 | c1c;
            lamp2.target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lamp2.off = it.Data()->texture;
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window rightside")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, l64);
            SetAlpha(m, w);
            SetSource(m, l5c);
            SetDest(m, l60);
            Flags(m) = (Flags(m) & l58) | l68 | c1c;
            lamp3.target = &it.Data()->texture; // 2026-12-16 (iteration 246): was MaterialSprite* ms
            lamp3.off = it.Data()->texture;
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (strstr(m->name.c_str(), "#E")) {
            SetOpacity(m, lampA);
            SetBlend(m, i54);
            SetAlpha(m, w);
            Flags(m) |= c1c;
        } else if (!_stricmp(m->name.c_str(), "windows")) {
            if (m->texture) {
                m->texture->EnableAlpha();
            }
            m->texture2 = (Texture*)window[0];
            Flags(m) |= 2;
            m->unkc0 = 1;
            SetBlend(m, 0);
            marker = (MaterialSprite*)m;
        }
        if (m->unkbc == 1 && nightCar) {
            int lampTex;
            switch (kind) {
            case 0:
                if (DAT_0056b0ac->vf76(0x13)) {
                    lampTex = 0x13;
                } else {
                    continue;
                }
                break;
            case 1:
                if (DAT_0056b0ac->vf76(0x15)) {
                    lampTex = 0x15;
                } else if (DAT_0056b0ac->vf76(0x17)) {
                    lampTex = 0x17;
                } else {
                    continue;
                }
                break;
            case 2:
                if (DAT_0056b0ac->vf76(0x14)) {
                    lampTex = 0x14;
                } else if (DAT_0056b0ac->vf76(0x16)) {
                    lampTex = 0x16;
                } else {
                    continue;
                }
                break;
            default:
                continue;
            }
            SetBlend(m, lampTex);
            {
                PtrVec* v = (PtrVec*)&vec1bcc4;
                // 2026-12-16 (iteration 246): x, P, S, Q, F, B, E were MaterialSprite (the vector holds the list's Sprites).
                Sprite* x = it.Data();
                Sprite** P = v->last;
                if ((unsigned int)(v->end - v->last) < 1) {
                    unsigned int N = v->Size() + (1 < v->Size() ? v->Size() : 1);
                    int An = (int)N;
                    if (An < 0) {
                        An = 0;
                    }
                    Sprite** S = (Sprite**)operator new(An * sizeof(Sprite*));
                    Sprite** Q = v->UcopyInline(v->first, P, S);
                    ConstructPtr(Q, x);
                    v->UcopyInline(P, v->last, Q + 1);
                    operator delete(v->first);
                    v->end = S + N;
                    v->last = S + v->Size() + 1;
                    v->first = S;
                } else if ((unsigned int)(v->last - P) < 1) {
                    v->Ucopy(P, v->last, P + 1);
                    v->Ufill(v->last, 1 - (v->last - P), x);
                    Sprite** F;
                    for (F = P; F != v->last; ++F) {
                        *F = x;
                    }
                    v->last += 1;
                } else {
                    v->Ucopy(v->last - 1, v->last, v->last);
                    Sprite** B = v->last;
                    Sprite** E = v->last - 1;
                    while (E != P) {
                        *--B = *--E;
                    }
                    Sprite** F;
                    for (F = P; F != P + 1; ++F) {
                        *F = x;
                    }
                    v->last += 1;
                }
            }
            if (!dirt) {
                CarString path(dir);
                path.AppendLate("dirt.tga");
                dirt = textureCache->Load(path.CStrOut(), 0x40);
            }
            m->unk08 = (int)dirt;
        }
    }

    // ---- phase J: the mesh list, texture release, default setups ----
    // 2026-12-15 (iteration 245): FirstMesh 0x4649b0 is a ModelObject member (ModelFilePart is ModelObject); the lines were
    // `meshes.AddFlagged(((ModelFilePart*)body)->FirstMesh());` and the same cast on trunkCrash / hoodCrash.
    meshes.AddFlagged(body->FirstMesh());
    if (trunkCrash) {
        meshes.AddFlagged(trunkCrash->FirstMesh());
    }
    if (hoodCrash) {
        meshes.AddFlagged(hoodCrash->FirstMesh());
    }
    DEBUG_LOG("add to batch cache");
    if (kind != 1 && (row->noLod || !DAT_0050145c)) {
        if (body) {
            modelCache->Release(body);
        }
        if (trunkCrash) {
            modelCache->Release(trunkCrash);
        }
        if (hoodCrash) {
            modelCache->Release(hoodCrash);
        }
    }
    for (i = 0; i < 4; i++) {
        modelCache->Release((ModelObject*)wheel[i].firstChild); // 2026-12-23 (iteration 322): was &wheel[i].tire; the original loads the pointer at Wheel+0x108 // 2026-12-15 (iteration 239): Release takes the ModelObject (was *(void**))
        modelCache->Release(shadowTyre[i]);
    }
    if (obj2018) {
        modelCache->Release(obj2018);
    }
    if (obj2028) {
        modelCache->Release(obj2028);
    }
    if (obj201c) {
        modelCache->Release(obj201c);
    }
    if (obj202c) {
        modelCache->Release(obj202c);
    }
    if (interiorLo) {
        modelCache->Release(interiorLo);
    }
    if (interiorHi) {
        modelCache->Release(interiorHi);
    }
    if (steeringLo) {
        modelCache->Release(steeringLo);
    }
    if (steeringHi) {
        modelCache->Release(steeringHi);
    }
    if (indicatorRpm) {
        modelCache->Release(indicatorRpm);
    }
    if (indicatorSpeed) {
        modelCache->Release(indicatorSpeed);
    }
    if (obj1ff0) {
        modelCache->Release(obj1ff0);
    }
    SetLightIntensity(1.0f);
    LoadTyreDynamics(1);
    SetGearingPreset(2);
    SetSuspensionPreset(2);
    SetBalancePreset(2);
    SetSteeringPreset(2);
    DEBUG_LOG("reset race");
    ResetState(); // 2026-12-15 (iteration 208): was Reset(); 2026-12-15 (iteration 210): was ((Car*)this)->ResetState()
    DEBUG_LOG("repair car");
    FUN_0048e660();
    RepairAll();
    // 2026-12-16 (iteration 246): was `for (CarList<MaterialSprite*>::Node* node = ((CarList<MaterialSprite*>::Node*)&materials)->Next(); ...` with `MaterialSprite* orig`.
    for (CarList<Sprite*>::Node* node = ((CarList<Sprite*>::Node*)&materials)->Next(); node; node = node->Next()) {
        Sprite* orig = node->Data();
        Sprite* copy = new Sprite; // 2026-12-23 (iteration 322): was the MaterialSprite stand-in
        copy->Assign(orig);
        materials3.AddTail(copy);
    }
    DEBUG_LOG("car create ok");
    ResetMessage();
}


// FUNCTION: RALLYTROPHY 0x461a10
// SYMBOL: ?CarCopy@@YAPADPADPBDI@Z
// The memcpy-style helper (rep movsd / rep movsb, returns dst) that the original's inline std::string::append in
// the constructor calls at 0x4616ce (std::char_traits<char>::copy). This build expands the append differently,
// so the function is written out here with the same body to keep the bytes at 0x461a10 covered.
char* CarCopy(char* dst, const char* src, size_t n)
{
    return (char*)memcpy(dst, src, n);
}

// FUNCTION: RALLYTROPHY 0x461a40
// SYMBOL: ??1Car@@QAE@XZ
// 2026-12-15 (iteration 210): the SYMBOL was ??1CarObject@@QAE@XZ (CarObject is renamed Car).
// Matches with the null checks on the two glow deletes in the first light loop: the glow array then has more
// accesses in the loop than the light arrays, which makes VC6 copy &lightFrontRight[0] (`lea eax; mov ebp,eax`).
// History: analysis/history/unk_45e480.md
Car::~Car()
{
    delete shadow;
    int i;
    for (i = 0; i < 4; i++) {
        delete shadowTyre[i];
    }
    delete glow[0];
    delete glow[1];
    for (i = 0; i < 3; i++) {
        if (glow[2 + i]) delete glow[2 + i];
        if (glow[5 + i]) delete glow[5 + i];
        delete lightFrontLeft[i].light;
        delete lightFrontRight[i].light;
    }
    delete sprite1be90;
    for (i = 0; i < 2; i++) {
        delete lightRear[i].light;
        delete lightBrake[i].light;
        delete lightReverse[i].light;
    }
    delete set2090;
    delete set2094;
    delete set2080;
    delete set2084;
    delete set2088;
    delete set208c;
    delete obj1f2c;
    delete obj1ff0;
    delete obj2018;
    delete obj201c;
    delete obj2028;
    delete obj202c;
    delete interiorLo;
    delete interiorHi;
    delete steeringLo;
    delete steeringHi;
    delete indicatorSpeed;
    delete indicatorRpm;
    delete hoodCrash;
    delete trunkCrash;
    delete wipers;
    delete set1ff8;
    delete obj2004;
    delete obj2008;
    delete body;
    delete reflection;
    delete obj1bce4;
    // fakematch: 2026-12-16 (iteration 246): the lists hold Sprites (CarList<Sprite*>); the original calls the compiler's scalar deleting destructor 0x462330
    // out of line where our VC6 inlines `delete node->data`, so the three deletes go through the MaterialSprite view (static_cast; was a CarList<MaterialSprite*> node).
    CarList<Sprite*>::Node* node;
    for (node = materials.m_head; node; node = materials.m_head) {
        if (node->data) {
            static_cast<MaterialSprite*>(node->data)->ScalarDelete(1);
        }
        materials.RemoveNode(node);
    }
    for (node = materials2.m_head; node; node = materials2.m_head) {
        if (node->data) {
            static_cast<MaterialSprite*>(node->data)->ScalarDelete(1);
        }
        materials2.RemoveNode(node);
    }
    for (node = materials3.m_head; node; node = materials3.m_head) {
        if (node->data) {
            static_cast<MaterialSprite*>(node->data)->ScalarDelete(1);
        }
        materials3.RemoveNode(node);
    }
    if (ownsCaches) {
        delete textureCache;
        delete modelCache;
    }
    if (!(flags & 4)) {
        ReleaseSounds();
    }
}

// FUNCTION: RALLYTROPHY 0x462330
// SYMBOL: ?ScalarDelete@MaterialSprite@@QAEPAXI@Z
// The three material lists are emptied through the scalar deleting destructor of the 0xd4-byte
// sprite: ~Sprite() (0x4a86d0), then operator delete(this) when bit 0 of `flags` is set.
void* MaterialSprite::ScalarDelete(unsigned int flags)
{
    ((Sprite*)this)->~Sprite();
    if (flags & 1) {
        operator delete(this);
    }
    return this;
}


// ===== LoadCarIni (0x462350) =====

// Keys of car.ini (0x4fadd8, 100 entries).
ConfigKey CarIniKeys[100] = {
    { "WheelDisplacement", 2 },
    { "WheelAligningTorqueLimits", 3 },
    { "OverlayMeterLocation", 3 },
    { "OverlaySpeedLocation", 3 },
    { "OverlayGearLocation", 3 },
    { "OverlaySpeedSize", 4 },
    { "OverlayRpmLocation", 3 },
    { "OverlayRpmSize", 4 },
    { "OverlayRpmMax", 2 },
    { "OverlaySpeedMax", 2 },
    { "InteriorRpmMax", 2 },
    { "InteriorSpeedMax", 2 },
    { "DriverType", 1 },
    { "InteriorLoc", 4 },
    { "BumperLoc", 4 },
    { "HoodLoc", 4 },
    { "DriverLoc", 4 },
    { "CoDriverLoc", 4 },
    { "FFFrictionNominalLoad", 2 },
    { "FFFrictionOffset", 2 },
    { "FFCenteringNominalLoad", 2 },
    { "FFCenteringOffset", 2 },
    { "TrunkAngle", 2 },
    { "HoodAngle", 2 },
    { "TrunkMaxAngle", 2 },
    { "HoodMaxAngle", 2 },
    { "WiperAnimSpeed", 2 },
    { "NumWipers", 1 },
    { "WiperRadius", 3 },
    { "Wiper1Angle", 3 },
    { "Wiper2Angle", 3 },
    { "Wiper1Pivot", 4 },
    { "Wiper2Pivot", 4 },
    { "Reflection", 2 },
    { "OpacityBias", 2 },
    { "Mass", 2 },
    { "MomentOfInertia", 4 },
    { "CenterOfMass", 4 },
    { "AeroDrag", 4 },
    { "AeroDragLoc", 4 },
    { "DownForceConst", 2 },
    { "CenterOfDownForce", 4 },
    { "Damping", 3 },
    { "DamageSpeedRange", 3 },
    { "DriveLightLocation", 4 },
    { "DriveLightColor", 4 },
    { "DriveLightAngle", 2 },
    { "FrontFlareRadius", 2 },
    { "FrontFlareSharpness", 2 },
    { "FrontFlareAlphaMin", 2 },
    { "RearFlareRadius", 2 },
    { "RearFlareSharpness", 2 },
    { "RearFlareAlphaMin", 2 },
    { "BrakeFlareRadius", 2 },
    { "BrakeFlareSharpness", 2 },
    { "BrakeFlareAlphaMin", 2 },
    { "ReverseFlareRadius", 2 },
    { "ReverseFlareSharpness", 2 },
    { "ReverseFlareAlphaMin", 2 },
    { "FrontTraction", 1 },
    { "RearTraction", 1 },
    { "BrakeBalance", 4 },
    { "BrakeTorque", 2 },
    { "HandBrakeTorque", 2 },
    { "SteeringSpeeds", 3 },
    { "SteeringLimit", 2 },
    { "SteeringReduction", 2 },
    { "TireTurnAngleIn", 2 },
    { "TireTurnAngleOut", 2 },
    { "TireCenteringSpeed", 2 },
    { "TireWidth", 2 },
    { "TireRadius", 2 },
    { "TireMass", 2 },
    { "FrontTireMomentOfInertia", 2 },
    { "RearTireMomentOfInertia", 2 },
    { "SolidRearAxle", 1 },
    { "FrontSuspensionMinLength", 2 },
    { "FrontSuspensionMaxLength", 2 },
    { "FrontSuspensionRestLength", 4 },
    { "FrontSuspensionConst", 4 },
    { "FrontRollBarStiffness", 4 },
    { "FrontBumpDamp", 4 },
    { "FrontReboundDamp", 4 },
    { "RearSuspensionMinLength", 2 },
    { "RearSuspensionMaxLength", 2 },
    { "RearSuspensionRestLength", 4 },
    { "RearSuspensionConst", 4 },
    { "RearRollBarStiffness", 4 },
    { "RearBumpDamp", 4 },
    { "RearReboundDamp", 4 },
    { "FrontBumperLength", 2 },
    { "FrontBumperConst", 2 },
    { "RearBumperLength", 2 },
    { "RearBumperConst", 2 },
    { "FrontCamberAngle", 2 },
    { "RearCamberAngle", 2 },
    { "FrontCamberTravelUp", 2 },
    { "FrontCamberTravelDown", 2 },
    { "RearCamberTravelUp", 2 },
    { "RearCamberTravelDown", 2 },
};

// The Car fields LoadCarIni writes (0xfe8..0x1f14); the rest of Car is not touched.
struct CarIniView {
    BYTE unk0[0xfe8 - 0x0];
    float wheelDisplacement; // 0xfe8
    Vec2 wheelAligningLimits; // 0xfec
    Vec3 interiorLoc; // 0xff4
    Vec3 bumperLoc; // 0x1000
    Vec3 hoodLoc; // 0x100c
    Vec3 driverLoc; // 0x1018
    Vec3 coDriverLoc; // 0x1024
    int driverType; // 0x1030
    float mass; // 0x1034
    Vec3 momentOfInertia; // 0x1038
    Vec3 centerOfMass; // 0x1044
    Vec3 aeroDrag; // 0x1050
    Vec3 aeroDragLoc; // 0x105c
    Vec2 damping; // 0x1068
    Vec3 centerOfDownForce; // 0x1070
    float downForceConst; // 0x107c
    Vec2 damageSpeedRange; // 0x1080
    float reflection; // 0x1088
    float opacityBias; // 0x108c
    Vec3 driveLightLoc; // 0x1090
    Vec3 driveLightColor; // 0x109c
    float driveLightAngle; // 0x10a8
    float flare[12]; // 0x10ac
    Vec2 steeringSpeeds; // 0x10dc
    float steeringLimit; // 0x10e4
    float steeringReduction; // 0x10e8
    float tireTurnAngleIn; // 0x10ec
    float tireTurnAngleOut; // 0x10f0
    float tireCenteringSpeed; // 0x10f4
    float tireWidth; // 0x10f8
    float tireRadius; // 0x10fc
    float tireMass; // 0x1100
    float invTireMass; // 0x1104
    Vec3 brakeBalance; // 0x1108
    float brakeTorque; // 0x1114
    float handBrakeTorque; // 0x1118
    int unk111c; // 0x111c
    float frontCamberAngle; // 0x1120
    float frontCamberTravelUp; // 0x1124
    float frontCamberTravelDown; // 0x1128
    float frontTireMomentOfInertia; // 0x112c
    float frontSuspMin; // 0x1130
    float frontSuspMax; // 0x1134
    float frontRest[5]; // 0x1138
    float frontConst[5]; // 0x114c
    float frontStatic[5]; // 0x1160
    float frontInvStatic[5]; // 0x1174
    float frontInvTravel[5]; // 0x1188
    float frontRollBar[5]; // 0x119c
    float frontBumperLength; // 0x11b0
    float frontBumperConst; // 0x11b4
    float frontBump[5]; // 0x11b8
    float frontRebound[5]; // 0x11cc
    int solidRearAxle; // 0x11e0
    float rearCamberAngle; // 0x11e4
    float rearCamberTravelUp; // 0x11e8
    float rearCamberTravelDown; // 0x11ec
    float rearTireMomentOfInertia; // 0x11f0
    float rearSuspMin; // 0x11f4
    float rearSuspMax; // 0x11f8
    float rearRest[5]; // 0x11fc
    float rearConst[5]; // 0x1210
    float rearStatic[5]; // 0x1224
    float rearInvStatic[5]; // 0x1238
    float rearInvTravel[5]; // 0x124c
    float rearRollBar[5]; // 0x1260
    float rearBumperLength; // 0x1274
    float rearBumperConst; // 0x1278
    float rearBump[5]; // 0x127c
    float rearRebound[5]; // 0x1290
    int frontTraction; // 0x12a4
    int rearTraction; // 0x12a8
    float ffFrictionNominalLoad; // 0x12ac
    float ffFrictionOffset; // 0x12b0
    float ffCenteringNominalLoad; // 0x12b4
    float ffCenteringOffset; // 0x12b8
    Vec3 hoodAxisA; // 0x12bc
    Vec3 hoodAxisB; // 0x12c8
    Vec3 trunkAxisA; // 0x12d4
    Vec3 trunkAxisB; // 0x12e0
    BYTE unk12ec[0x12f4 - 0x12ec];
    float hoodMaxAngle; // 0x12f4
    float trunkMaxAngle; // 0x12f8
    int numWipers; // 0x12fc
    float wiperAnimSpeed; // 0x1300
    Vec2 wiperRadius; // 0x1304
    Vec2 wiper1Angle; // 0x130c
    Vec2 wiper2Angle; // 0x1314
    Vec3 wiper1Pivot; // 0x131c
    Vec3 wiper2Pivot; // 0x1328
    BYTE unk1334[0x1ed0 - 0x1334];
    Vec2 overlayMeterLocation; // 0x1ed0
    Vec2 overlayRpmLocation; // 0x1ed8
    Vec2 overlaySpeedLocation; // 0x1ee0
    Vec2 overlayGearLocation; // 0x1ee8
    Vec3 overlayRpmSize; // 0x1ef0
    Vec3 overlaySpeedSize; // 0x1efc
    float overlayRpmMax; // 0x1f08
    float overlaySpeedMax; // 0x1f0c
    float interiorRpmMax; // 0x1f10
    float interiorSpeedMax; // 0x1f14
};

inline void Copy2(Vec2& dst, const ConfigVector2& c)
{
    dst.x = c.values[0];
    dst.y = c.values[1];
}

inline void Copy3(Vec3& dst, const ConfigVector3& c)
{
    dst.x = c.values[0];
    dst.y = c.values[1];
    dst.z = c.values[2];
}

#define COPY2(dst, src) Copy2(dst, src)
#define COPY3(dst, src) Copy3(dst, src)

inline void Scale3(Vec3* p, const float& k)
{
    p->x *= k;
    p->y *= k;
    p->z *= k;
}

const float kDegToRad = 0.017453292f;

// Stores through the destination pointer keep the member stores in source order.
static __forceinline void CopyVec(Vec3* d, const Vec3& s)
{
    d->x = s.x;
    d->y = s.y;
    d->z = s.z;
}

// The two hinge axes of the hood/trunk: rotation by `angle` (radians) about x.
static __forceinline void HingeAxes(Vec3& a, Vec3& b, float angle)
{
    a.x = 0;
    a.y = cosf(angle);
    a.z = sinf(angle);
    b.x = 0;
    b.y = -a.z;
    b.z = a.y;
}

// Five-point curves of a Vec3 (suspension tables): (lo, mid, y, mid, hi), or scaled around y.
#define MID5(d, c) \
    do { \
        (d)[0] = (c).x; \
        (d)[1] = ((c).x + (c).y) * 0.5f; \
        (d)[2] = (c).y; \
        (d)[3] = ((c).y + (c).z) * 0.5f; \
        (d)[4] = (c).z; \
    } while (0)

#define PROD5(d, c) \
    do { \
        (d)[0] = (c).y * (c).x; \
        (d)[1] = ((c).x + 1.0f) * (c).y * 0.5f; \
        (d)[2] = (c).y; \
        (d)[3] = ((c).z + 1.0f) * (c).y * 0.5f; \
        (d)[4] = (c).z * (c).y; \
    } while (0)

// original: FUN_00462350
// FUNCTION: RALLYTROPHY 0x462350
// HingeAxes uses math.h cosf/sinf. Error path is a real `throw std::runtime_error((std::string(...) +
// path).c_str())`; LOAD3/LOAD2 are inline Copy3/Copy2 calls. Trailing discarded Bal calls spend the inliner budget so
// the runtime_error copy keeps its out-of-line _Tidy.
// History: analysis/history/unk_45e480.md
void Car::LoadCarIni(const char* path, unsigned int checksum)
{
    CarIniView* v = (CarIniView*)this;
    Config config;
    config.Define(CarIniKeys, 100);
    if (!config.Load(path, true, true, checksum)) {
        throw std::runtime_error((std::string("Missing variables in file: ") + path).c_str());
    }
    Vec3 t3;
    Vec2 t2;
    COPY2(v->damageSpeedRange, config.GetVector2("DamageSpeedRange"));
    COPY2(v->overlayMeterLocation, config.GetVector2("OverlayMeterLocation"));
    COPY2(v->overlaySpeedLocation, config.GetVector2("OverlaySpeedLocation"));
    COPY2(v->overlayRpmLocation, config.GetVector2("OverlayRpmLocation"));
    COPY2(v->overlayGearLocation, config.GetVector2("OverlayGearLocation"));
    COPY3(t3, config.GetVector3("OverlaySpeedSize"));
    v->overlaySpeedSize.x = t3.x;
    v->overlaySpeedSize.y = t3.y;
    v->overlaySpeedSize.z = t3.z;
    COPY3(t3, config.GetVector3("OverlayRpmSize"));
    v->overlayRpmSize.x = t3.x;
    v->overlayRpmSize.y = t3.y;
    v->overlayRpmSize.z = t3.z;
    v->overlayRpmMax = config.GetFloat("OverlayRpmMax");
    v->overlaySpeedMax = config.GetFloat("OverlaySpeedMax");
    v->interiorRpmMax = config.GetFloat("InteriorRpmMax");
    v->interiorSpeedMax = config.GetFloat("InteriorSpeedMax");
    v->driverType = config.GetInt("DriverType");
    COPY3(v->interiorLoc, config.GetVector3("InteriorLoc"));
    COPY3(v->bumperLoc, config.GetVector3("BumperLoc"));
    COPY3(v->hoodLoc, config.GetVector3("HoodLoc"));
    COPY3(v->driverLoc, config.GetVector3("DriverLoc"));
    COPY3(v->coDriverLoc, config.GetVector3("CoDriverLoc"));
    v->wheelDisplacement = config.GetFloat("WheelDisplacement");
    COPY2(v->wheelAligningLimits, config.GetVector2("WheelAligningTorqueLimits"));
    v->reflection = config.GetFloat("Reflection");
    v->opacityBias = config.GetFloat("OpacityBias");
    v->ffFrictionNominalLoad = config.GetFloat("FFFrictionNominalLoad");
    v->ffFrictionOffset = config.GetFloat("FFFrictionOffset");
    v->ffCenteringNominalLoad = config.GetFloat("FFCenteringNominalLoad");
    v->ffCenteringOffset = config.GetFloat("FFCenteringOffset");
    float mass = config.GetFloat("Mass");
    v->mass = mass;
    {
        // mass held as a double across the copy keeps it on the x87 stack (fld st(0) per axis); was a volatile read
        const ConfigVector3& r_ = config.GetVector3("MomentOfInertia");
        double kd = mass;
        float k = (float)kd;
        Copy3(v->momentOfInertia, r_);
        Scale3(&v->momentOfInertia, k);
    }
    COPY3(v->centerOfMass, config.GetVector3("CenterOfMass"));
    COPY3(v->aeroDrag, config.GetVector3("AeroDrag"));
    COPY3(v->aeroDragLoc, config.GetVector3("AeroDragLoc"));
    COPY2(t2, config.GetVector2("Damping"));
    v->damping.x = t2.x;
    v->damping.y = t2.y;
    COPY3(v->centerOfDownForce, config.GetVector3("CenterOfDownForce"));
    v->downForceConst = config.GetFloat("DownForceConst");
    COPY3(v->driveLightLoc, config.GetVector3("DriveLightLocation"));
    COPY3(v->driveLightColor, config.GetVector3("DriveLightColor"));
    v->driveLightAngle = config.GetFloat("DriveLightAngle");
    v->flare[0] = config.GetFloat("FrontFlareRadius");
    v->flare[1] = config.GetFloat("FrontFlareSharpness");
    v->flare[2] = config.GetFloat("FrontFlareAlphaMin");
    v->flare[3] = config.GetFloat("RearFlareRadius");
    v->flare[4] = config.GetFloat("RearFlareSharpness");
    v->flare[5] = config.GetFloat("RearFlareAlphaMin");
    v->flare[6] = config.GetFloat("BrakeFlareRadius");
    v->flare[7] = config.GetFloat("BrakeFlareSharpness");
    v->flare[8] = config.GetFloat("BrakeFlareAlphaMin");
    v->flare[9] = config.GetFloat("ReverseFlareRadius");
    v->flare[10] = config.GetFloat("ReverseFlareSharpness");
    v->flare[11] = config.GetFloat("ReverseFlareAlphaMin");
    Vec2 steer(*(const Vec2*)&config.GetVector2("SteeringSpeeds")); // copy-constructed: EH state 7 after the call
    v->steeringSpeeds.x = steer.x;
    v->steeringSpeeds.y = steer.y;
    v->steeringLimit = config.GetFloat("SteeringLimit");
    v->steeringReduction = config.GetFloat("SteeringReduction");
    COPY3(v->brakeBalance, config.GetVector3("BrakeBalance"));
    v->brakeTorque = config.GetFloat("BrakeTorque");
    v->handBrakeTorque = config.GetFloat("HandBrakeTorque");
    v->tireWidth = config.GetFloat("TireWidth");
    v->tireRadius = config.GetFloat("TireRadius");
    v->tireMass = config.GetFloat("TireMass");
    v->invTireMass = 1.0f / v->tireMass;
    v->tireTurnAngleIn = config.GetFloat("TireTurnAngleIn") * kDegToRad;
    v->tireTurnAngleOut = config.GetFloat("TireTurnAngleOut") * kDegToRad;
    v->tireCenteringSpeed = config.GetFloat("TireCenteringSpeed");
    v->unk111c = 0;
    v->frontTireMomentOfInertia = config.GetFloat("FrontTireMomentOfInertia");
    v->frontSuspMin = config.GetFloat("FrontSuspensionMinLength");
    v->frontSuspMax = config.GetFloat("FrontSuspensionMaxLength");
    v->frontBumperLength = config.GetFloat("FrontBumperLength");
    v->frontBumperConst = config.GetFloat("FrontBumperConst");
    COPY3(t3, config.GetVector3("FrontRollBarStiffness"));
    PROD5(v->frontRollBar, t3);
    COPY3(t3, config.GetVector3("FrontSuspensionRestLength"));
    MID5(v->frontRest, t3);
    COPY3(t3, config.GetVector3("FrontSuspensionConst"));
    PROD5(v->frontConst, t3);
    COPY3(t3, config.GetVector3("FrontBumpDamp"));
    PROD5(v->frontBump, t3);
    COPY3(t3, config.GetVector3("FrontReboundDamp"));
    PROD5(v->frontRebound, t3);
    v->solidRearAxle = config.GetInt("SolidRearAxle");
    v->rearTireMomentOfInertia = config.GetFloat("RearTireMomentOfInertia");
    v->rearSuspMin = config.GetFloat("RearSuspensionMinLength");
    v->rearSuspMax = config.GetFloat("RearSuspensionMaxLength");
    v->rearBumperLength = config.GetFloat("RearBumperLength");
    v->rearBumperConst = config.GetFloat("RearBumperConst");
    COPY3(t3, config.GetVector3("RearRollBarStiffness"));
    PROD5(v->rearRollBar, t3);
    COPY3(t3, config.GetVector3("RearSuspensionRestLength"));
    MID5(v->rearRest, t3);
    COPY3(t3, config.GetVector3("RearSuspensionConst"));
    PROD5(v->rearConst, t3);
    COPY3(t3, config.GetVector3("RearBumpDamp"));
    PROD5(v->rearBump, t3);
    COPY3(t3, config.GetVector3("RearReboundDamp"));
    PROD5(v->rearRebound, t3);
    v->frontTraction = config.GetInt("FrontTraction");
    v->rearTraction = config.GetInt("RearTraction");
    v->frontCamberAngle = config.GetFloat("FrontCamberAngle") * kDegToRad;
    v->rearCamberAngle = config.GetFloat("RearCamberAngle") * kDegToRad;
    v->frontCamberTravelUp = config.GetFloat("FrontCamberTravelUp") * kDegToRad;
    v->frontCamberTravelDown = config.GetFloat("FrontCamberTravelDown") * kDegToRad;
    v->rearCamberTravelUp = config.GetFloat("RearCamberTravelUp") * kDegToRad;
    v->rearCamberTravelDown = config.GetFloat("RearCamberTravelDown") * kDegToRad;
    float load = mass * 2.4525f;
    for (int i = 0; i < 5; i++) {
        v->frontStatic[i] = v->frontRest[i] - load / v->frontConst[i];
        v->rearStatic[i] = v->rearRest[i] - load / v->rearConst[i];
        v->frontInvStatic[i] = 1.0f / v->frontStatic[i];
        v->rearInvStatic[i] = 1.0f / v->rearStatic[i];
        v->frontInvTravel[i] = 1.0f / (v->frontSuspMax - v->frontStatic[i]);
        v->rearInvTravel[i] = 1.0f / (v->rearSuspMax - v->rearStatic[i]);
    }
    float hoodAngle = config.GetFloat("HoodAngle");
    float trunkAngle = config.GetFloat("TrunkAngle");
    Vec3 axisA;
    Vec3 axisB;
    HingeAxes(axisA, axisB, hoodAngle * kDegToRad);
    CopyVec(&v->hoodAxisA, axisA);
    CopyVec(&v->hoodAxisB, axisB);
    HingeAxes(axisA, axisB, trunkAngle * kDegToRad);
    CopyVec(&v->trunkAxisA, axisA);
    CopyVec(&v->trunkAxisB, axisB);
    v->hoodMaxAngle = config.GetFloat("HoodMaxAngle") * kDegToRad;
    v->trunkMaxAngle = config.GetFloat("TrunkMaxAngle") * kDegToRad;
    v->wiperAnimSpeed = config.GetFloat("WiperAnimSpeed");
    v->numWipers = config.GetInt("NumWipers");
    COPY2(v->wiperRadius, config.GetVector2("WiperRadius"));
    COPY2(v->wiper1Angle, config.GetVector2("Wiper1Angle"));
    COPY2(v->wiper2Angle, config.GetVector2("Wiper2Angle"));
    COPY3(v->wiper1Pivot, config.GetVector3("Wiper1Pivot"));
    COPY3(v->wiper2Pivot, config.GetVector3("Wiper2Pivot"));
    Vec2* w = &v->wiper1Angle;
    w->x *= 0.017453292f;
    w->y *= 0.017453292f;
    w = &v->wiper2Angle;
    w->x *= 0.017453292f;
    w->y *= 0.017453292f;
    config.Close();
}

// ===== LoadTiresIni (0x4634e0) =====

// Keys of tire.ini (0x4fac70, 5 tyre sets x 9 keys).
ConfigKey TireKeys[45] = {
    { "Tire0RollingResistance", 2 },
    { "Tire0InducedDragCoeff", 2 },
    { "Tire0PneumaticTrail", 2 },
    { "Tire0PneumaticOffset", 2 },
    { "Tire0ZStiffness", 4 },
    { "Tire0XStiffness", 4 },
    { "Tire0CStiffness", 3 },
    { "Tire0ZFriction", 3 },
    { "Tire0XFriction", 3 },
    { "Tire1RollingResistance", 2 },
    { "Tire1InducedDragCoeff", 2 },
    { "Tire1PneumaticTrail", 2 },
    { "Tire1PneumaticOffset", 2 },
    { "Tire1ZStiffness", 4 },
    { "Tire1XStiffness", 4 },
    { "Tire1CStiffness", 3 },
    { "Tire1ZFriction", 3 },
    { "Tire1XFriction", 3 },
    { "Tire2RollingResistance", 2 },
    { "Tire2InducedDragCoeff", 2 },
    { "Tire2PneumaticTrail", 2 },
    { "Tire2PneumaticOffset", 2 },
    { "Tire2ZStiffness", 4 },
    { "Tire2XStiffness", 4 },
    { "Tire2CStiffness", 3 },
    { "Tire2ZFriction", 3 },
    { "Tire2XFriction", 3 },
    { "Tire3RollingResistance", 2 },
    { "Tire3InducedDragCoeff", 2 },
    { "Tire3PneumaticTrail", 2 },
    { "Tire3PneumaticOffset", 2 },
    { "Tire3ZStiffness", 4 },
    { "Tire3XStiffness", 4 },
    { "Tire3CStiffness", 3 },
    { "Tire3ZFriction", 3 },
    { "Tire3XFriction", 3 },
    { "Tire4RollingResistance", 2 },
    { "Tire4InducedDragCoeff", 2 },
    { "Tire4PneumaticTrail", 2 },
    { "Tire4PneumaticOffset", 2 },
    { "Tire4ZStiffness", 4 },
    { "Tire4XStiffness", 4 },
    { "Tire4CStiffness", 3 },
    { "Tire4ZFriction", 3 },
    { "Tire4XFriction", 3 },
};

// Raw access to a Car field by offset (the Car is only partly restructured; see unk_481390.h).
#define CAR_AT(type, offset) (*(type*)((BYTE*)this + (offset)))

// The message text of a temporary string (the original tests the pointer after loading the empty literal).
static inline const char* TextOf(const TmpString& s)
{
    const char* text = NullStr::Get();
    if (s.ptr) text = s.ptr;
    return text;
}

// These discarded calls retain the target runtime_error string-copy call boundaries.
static inline int TireInlineBalance(int a) { return a + 1; }

// Link the layout-compatible error-text helpers to their existing standard-string bodies.
#pragma comment(linker, "/alternatename:?Tidy@PathString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@PathString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@PathString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Tidy@TmpString@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?MissingText@@YA?AVTmpString@@ABVPathString@@PBD@Z=??Hstd@@YA?AV?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@0@ABV10@PBD@Z")
typedef char TirePathLayoutCheck[sizeof(PathString) == sizeof(std::string) ? 1 : -1];
typedef char TireTmpLayoutCheck[sizeof(TmpString) == sizeof(std::string) ? 1 : -1];

// original: FUN_004634e0
// FUNCTION: RALLYTROPHY 0x4634e0
// Probe history and relocation audit: docs/analysis/tire-config-loader.md.
void Car::LoadTiresIni(const char* path, unsigned int checksum)
{
    CarSetupView* v = (CarSetupView*)this;
    Config config;
    config.Define(TireKeys, 45);
    if (!config.Load(path, true, true, checksum)) {
        throw std::runtime_error(AsString(
            PathString(TextOf(MissingText(PathString("Missing variables in file: "), path)))));
    }
    char rollingResistance[] = "Tire0RollingResistance";
    char inducedDrag[] = "Tire0InducedDragCoeff";
    char pneumaticTrail[] = "Tire0PneumaticTrail";
    char pneumaticOffset[] = "Tire0PneumaticOffset";
    char zStiffness[] = "Tire0ZStiffness";
    char xStiffness[] = "Tire0XStiffness";
    char cStiffness[] = "Tire0CStiffness";
    char zFriction[] = "Tire0ZFriction";
    char xFriction[] = "Tire0XFriction";
    int i = 0;
    // Anchor the byte cursor at the third z-stiffness word, matching the target induction pointer.
    BYTE* cursor = (BYTE*)&v->tyreScale + 0x18;
    for (; i < 5; i++, cursor += sizeof(TyreSurface)) {
        char digit = (char)(i + '0');
        rollingResistance[4] = digit;
        inducedDrag[4] = digit;
        pneumaticTrail[4] = digit;
        pneumaticOffset[4] = digit;
        zStiffness[4] = digit;
        xStiffness[4] = digit;
        cStiffness[4] = digit;
        zFriction[4] = digit;
        xFriction[4] = digit;
        *(float*)(cursor - 0x18) = config.GetFloat(rollingResistance);
        *(float*)(cursor - 0x14) = config.GetFloat(inducedDrag);
        *(float*)(cursor - 0x10) = config.GetFloat(pneumaticTrail);
        *(float*)(cursor - 0xc) = config.GetFloat(pneumaticOffset);
        {
            const TyreF3& r = *(const TyreF3*)&config.GetVector3(zStiffness);
            TyreF3* z = (TyreF3*)(cursor - 0x8);
            z->i[0] = r.i[0];
            z->i[1] = r.i[1];
            z->i[2] = r.i[2];
        }
        {
            const TyreF3& r = *(const TyreF3*)&config.GetVector3(xStiffness);
            *(int*)(cursor + 0x4) = r.i[0];
            *(int*)(cursor + 0x8) = r.i[1];
            *(int*)(cursor + 0xc) = r.i[2];
        }
        {
            const TyreF2& r = *(const TyreF2*)&config.GetVector2(cStiffness);
            *(int*)(cursor + 0x10) = r.i[0];
            *(int*)(cursor + 0x14) = r.i[1];
        }
        {
            const TyreF2& r = *(const TyreF2*)&config.GetVector2(zFriction);
            *(int*)(cursor + 0x18) = r.i[0];
            *(int*)(cursor + 0x1c) = r.i[1];
        }
        {
            const TyreF2& r = *(const TyreF2*)&config.GetVector2(xFriction);
            *(int*)(cursor + 0x20) = r.i[0];
            *(int*)(cursor + 0x24) = r.i[1];
        }
    }
    TireInlineBalance(1);
    TireInlineBalance(1);
}


// ===== LoadTextures (0x463940) =====

// The Sprite of unk_481390.h (0xd4 bytes, ctor 0x4a8580) as the texture loader fills it in.
// The out-of-line std::string::assign(const char*, size_t) (0x404ba0).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class SpriteName : public std::string {
public:
    void AssignN(const char* text, unsigned int n); // 0x404ba0
    void Assign(const char* text) { AssignN(text, strlen(text)); }
};

// The blend words of a sprite (Sprite+0x18).
struct FlareBlend {
    int src;                           // 0x18
    int dst;                           // 0x1c
    int unk20;                         // 0x20
    int unk24;                         // 0x24
};

// The colours of a sprite with the word in front of them (Sprite+0x3c).
struct FlareMaterial {
    int unk3c;                         // 0x3c
    float color40[4];                  // 0x40
    BYTE unk50[0x60 - 0x50];
    float color60[4];                  // 0x60
    float color70[4];                  // 0x70
};

// Three state words of a sprite (Sprite+0x98).
struct FlareState {
    int unk98;                         // 0x98
    int unk9c;                         // 0x9c
    int unka0;                         // 0xa0
};

struct FlareSprite {
    Texture* texture;                  // 0x00
    BYTE unk04[0x18 - 0x04];
    FlareBlend blend;                  // 0x18
    BYTE unk28[0x3c - 0x28];
    FlareMaterial material;            // 0x3c
    BYTE unk80[0x98 - 0x80];
    FlareState state;                  // 0x98
    std::string name;                  // 0xa4
    int unkb4;
    int unkb8;                         // 0xb8
    BYTE unkbc[0xd4 - 0xbc];
};
typedef char FlareSpriteSizeCheck[sizeof(FlareSprite) == 0xd4 ? 1 : -1];

// The object DAT_0056b0ac + 0x20 (a texture sink with a vtable); slot 5 takes the environment map.
class CarEnvironment {
public:
    virtual void Slot0();
    virtual void Slot1();
    virtual void Slot2();
    virtual void Slot3();
    virtual void Slot4();
    virtual void SetTexture(Texture* texture, int slot, int flag); // 0x14
};
struct CarClock {
    BYTE unk0[0x20];
    CarEnvironment* environment;       // 0x20
};

// The Texture's alpha boost (Texture::alphaBoost, texture.h, needs TEXTURE_FULL_LAYOUT).
// The Car as LoadTextures sees it (a view; Car itself is in unk_481390.h).
struct CarTextureView {
    BYTE unk0[0xfa4];
    CarTextureCache* cache;            // 0xfa4
    BYTE unkfa8[0xfc0 - 0xfa8];
    ObjectList<FlareSprite*> sprites;  // 0xfc0
    BYTE unkfd4[0x108c - 0xfd4];
    float unk108c;                     // 0x108c: scaled into the interior windows texture
    BYTE unk1090[0x1ec8 - 0x1090];
    FlareSprite* metersKmh;            // 0x1ec8
    FlareSprite* metersMph;            // 0x1ecc
    BYTE unk1ed0[0x1bce4 - 0x1ed0];
    Texture* cubeMap;                  // 0x1bce4
    int shadowMode;                    // 0x1bce8: 2 = environment map
    int unk1bcec;                      // 0x1bcec
    BYTE unk1bcf0[0x1bcf8 - 0x1bcf0];
    Texture* windowsA;                 // 0x1bcf8
    BYTE unk1bcfc[0x1bd08 - 0x1bcfc];
    Texture* windowsB;                 // 0x1bd08
    BYTE unk1bd0c[0x1bd18 - 0x1bd0c];
    Texture* windowsC;                 // 0x1bd18
    BYTE unk1bd1c[0x1bd28 - 0x1bd1c];
    Texture* windowsD;                 // 0x1bd28
    BYTE unk1bd2c[0x1bd34 - 0x1bd2c];
    Texture* interiorWindows;          // 0x1bd34
    BYTE unk1bd38[0x1bd58 - 0x1bd38];
    Texture* lightsA;                  // 0x1bd58
    BYTE unk1bd5c[0x1bdac - 0x1bd5c];
    Texture* lightsB;                  // 0x1bdac
    BYTE unk1bdb0[0x1be38 - 0x1bdb0];
    Texture* lightsC;                  // 0x1be38
    BYTE unk1be3c[0x1be54 - 0x1be3c];
    Texture* lightsD;                  // 0x1be54
    BYTE unk1be58[0x1be90 - 0x1be58];
    FlareSprite* lightSprite;          // 0x1be90
    Texture* lightsLit;                // 0x1be94
    Texture* lightsBraking;            // 0x1be98
    BYTE unk1be9c[0x1bebc - 0x1be9c];
    FlareSprite* flareFront;           // 0x1bebc
    FlareSprite* flareRear;            // 0x1bec0
    FlareSprite* flareBrake;           // 0x1bec4
    FlareSprite* flareReverse;         // 0x1bec8
    BYTE unk1becc[0x1bf00 - 0x1becc];
    BYTE flags;                        // 0x1bf00: bit0 = overlay set, bit1 = no light/window textures
};

// Sub-objects of a sprite through inline accessors. The original keeps most of the sprite stores in source order;
// VC6 does that for a store through an inline function's returned pointer plus a non-zero offset (as in Sky::AddLayer)
// and lets plain member stores move. The stores below that go through these are the ones the original holds in place
// (which fields, found by experiment; the real Sprite interface is unknown).
static inline FlareBlend* BlendOf(FlareSprite* s)
{
    return &s->blend;
}
static inline FlareMaterial* MaterialOf(FlareSprite* s)
{
    return &s->material;
}
static inline FlareState* StateOf(FlareSprite* s)
{
    return &s->state;
}

// NONMATCHING: RALLYTROPHY 0x463940
// 2026-12-13 (iteration 128, rung 3b, ~75 compiles, no change kept, still 35): lever (m) and barrier probes. The `mov [ebp-4],1` in this block is the light-sprite new-expression's state restore (ehmap: b is state 1 from the top, all temps parent 1), so it cannot be moved after the barrier: a helper returning the new'd sprite (`s = LightHead(new Sprite, lit)`), a comma expression, and `{}` around the new, the head stores, the tail or the whole block (5 placements, with and without the volatile) all leave it where the volatile puts it (101) or as now (35). A volatile store pins both the 1.0f load and that state store (volatile at 98: load after 98, state store before 1c; at 24: state store after 9c). Probes for a non-volatile barrier at 1c, none moves the load below 1c: goto label, file-local ctor struct (LightInit, lever m) for texture/18/1c, BlendOf on src/both/local FlareBlend*, identity Self(s)-> on texture/1c/98, accessor stores on the later 20/24/3c/70/40 (current order 32-44, natural 1068-1076), SetStateK on 98 / `float* c` colour pointer (32: load one slot lower, same 4 norm lines). Natural order 18,1c,98,a0,9c,60 always 2-colours: with plain 9c the scheduler hoists 9c next to 1c (2 and 1.0f share ecx, test imm); `float/const float/double one` locals are const-propagated (1070). Colour-first via a pointer/reference/alias keeps source store order (48-51); stores never sink below later stores. Left: the original needs 1.0f live across 98/a0 at register allocation while its 60 stores come after 9c, and its 1.0f load not hoisted above 1c.
// 2026-12-13 (iteration 127, rung 3b, ~40 compiles, no change kept, still 35): levers (i)-(k). Volatile store on the light blend.src/dst, unk98 or unka0 (steering) moves the 1.0f load to after the 1c store as in the original (4 insns diff, 2926 bytes) but hoists the `std::string b` EH-state store (mov byte [ebp-N]) up between the sprite stores and leaves color60[0] after 98: 101 differing bytes, worse; with color60[0] after 9c (natural order) every volatile site (src, 98, a0, 9c, color60[1], unk3c, color60[0]) gives the usual 2-colour result (11 insns). Declaring `b` just before the flags test: 66 insns. Other orders (60[0] between a0/9c, 60[1] first) 4-11, no gain.
// 2026-12-08 r6 rung 9 (~70 compiles, no change, still 35): v100.py shows the 1.00 twin (0x45d910) has the light-sprite block byte-identical to 1.01 apart from offsets, so the original source shape is stable and the gap is our source context, not a 1.01 edit. Tried: texture store moved to 7 later positions (69-1091), lightSprite store early x3 (57-71), unk3c early x3 (57-58, 3 insns differ but more bytes), color70 zeros early, color60 as int words (0x3f800000 via int*; 35 same, natural order 1070), multi-site SetBlend(FlareBlend*/FlareSprite*) helpers and BlendOf on src/dst combos (35 same), 24 random store permutations of the natural order (best 54; natural order always sinks to 2923/2924).
// 2026-12-08 z4 (~58 compiles): 51 -> 32 differing bytes. Light sprite stores 98, color60[0] (through MaterialOf), a0, 9c, color60[1..3] keep 2 in edx, 0xf immediate and the size (natural order 98,a0,9c,60..6c always loses the edx=2 / test dl and sinks to 2923/2924); one early color60 store (6c: 46, 60 after 98: 35/32) is what keeps ecx live over the 0xf stores. Left: ecx=1.0f is loaded before `mov edx,2` instead of after the 1c store, and color60[0] lands after 98 instead of after 9c. No change: local `one`/`two` temps, state/material pointer locals, __forceinline LightState helper (+int two), chained unka0=unk98, TexOf accessor for the texture store, unsigned/short fields, early store after a0/9c, duplicate trailing stores. (Merge review 2026-12-08: the one-element MaterialOf accessor is steering in a non-exact function, so the plain reorder was kept: 51 -> 35.)
// 2026-12-08 a3 (7 compiles, no change kept, still 35): color60 stores after 9c as a block (natural order) 2924 bytes/1070; [1] first then [0] after 9c 36; [0] last after [1..3] 2924; MaterialOf on [0] after 9c 2924; chained [3]=[2]=[1]=1.0f 35 (same); MaterialOf on [0] after 98 or on [1] 32 (accessor steering, not kept).
// 2026-12-08 f2 (~93 compiles, no change kept, still 35): int-indexed lever of NOTES 77 checked; the light sprite is a single `new Sprite`, not an array element. Store order never moves in this block (every form emits stores in source order except a plain 9c that hoists next to 1c when it frees ecx), so the original source order is the natural 18,1c,98,a0,9c,60..6c; but natural order always 2-colours (2/0xf/1.0 in ecx/edx/ecx, test imm): the original's 0xf-immediate/2-in-edx needs 1.0 live across 98..a0 at register allocation (0xf/0xe probe: without an 0xf web 2 and 1.0 share ecx). Tried in natural order, all 1061-1074: int-indexed SetColorK(s,k,c)/SetStateK/SetBlendK/SetTexK helpers in 20+ combinations, StateOf on each of 98/a0/9c (9 combos), color60 and color40 as loops (unrolled, ecx->edx copy), whole-block InitLight(s, lit) helpers, a float-parameter helper over 98..6c, float/const locals, struct ColorF temps (go through the stack), unsigned/long a0, chained blend/state assigns, an early dead color60 store (DSE before RA), HasFlag(flags, 2) test. Colour-first orders keep 2=edx/0xf imm but emit colours first (48-51). Int-indexed SetBlendK on 18 (or SetTexK/SetStateK anywhere) moves the 1.0f load below the texture store: 35 -> 32 with the current 98,60[0],a0 order (single-use helper = steering, not kept). Left as before: 60[0] after 98 and the 1.0f load position.
// 2026-12-05 rung 10: 192 -> 51 differing bytes (2926/2926), ~400 compiles. (1) The sprite list is the real inline ObjectList<T>::AddTail (sound.h): same bytes as the ADD_SPRITE macro without its __asm dec, and it spends the inline budget that 28 of the 30 Bal(1) pads faked. (2) Plain std::string (`a = dir + "x"`) gives the same code as the NameString/SoundPath/AssignStd twins: twins dropped; c_str() now relocates to _Nullstr's _C, which is what 0x4e1344 is (Func414480 returns it), so reloccheck reports an alias note against the "" twin in CarObject (not a definite finding). (3) Store order: the original keeps stores in source order and only hoists the free-list load/cmp to after the last eax store; VC6 does that when a later store goes through an inline accessor's returned pointer + non-zero offset (Sky::AddLayer lever). Accessor stores found per site: flares Front/Rear unk9c; Brake/Reverse color40[0..3]; meters blend.dst, unk20, color40[0]; light blend.dst, unk9c. All volatiles and the MeterInit/LightState/Ones60 helpers dropped; six of seven sprites are exact. Left (one hunk, 8 insns, light sprite): the original loads 1.0f into ecx right after the blend stores and emits 98/a0/9c before color60; ours loads it before the texture store and emits color60 first (source order color60, 98, a0, 9c is needed for the register choice 2->edx, 1.0f->ecx, 0xf immediate and the final `test dl`). Tried there: order 98,a0,9c,color60 with accessor stores on blend.dst/98/a0/9c/color60[0] in 14 combinations (wrong registers: 2->ecx, 0xf->edx); a duplicate early color60 store (dead-store removed before register allocation unless the later one differs, then one extra store stays: 3 insns off, +3 bytes). Failed generally: inline setters for every field (plain or __forceinline; do not pin, over-spend the budget), SpriteColor-style operator float* (pins [1..3] only, over-spends), `v->flareFront->` member spelling, a smart-pointer operator->, an identity accessor P(s)->, real `s->name = "flare brake"` (assign(const char*) stays a call).
// 2026-12-04 rung 7: last raw offset (windows+0x60) typed via TextureAlphaView::alphaBoost, still 2926/192 (unchanged). The remaining raw item is the ADD_SPRITE inline asm dec: --/-=/volatile forms give 2935/2975 bytes, 1696-2033 differing, so it stays. All other accesses were already typed through CarTextureView/FlareSprite.
// 2026-11-18 iter8: meters unk24 moved after the color40 stores (MeterInit, color40, unk24, 98, 9c): 194 -> 192 bytes. Volatiles (3x unk98=0xb, Brake color40[0]) NOT removable: each removal costs +8..+35 bytes because 60..98 (edi/imm) and 18/1c stores sink past the free-list cmp while the eax 1.0f stores stay; helper groups (Zero60, 98+Ones40, whole brake group, Fill4 via float*), 0.0f literals, alias pointer, inline Bal-1 tweaks all stayed at 229 without the volatile. Reverse unk98 volatile also causes hunk B (ecx=2 before the [ebx] store); without it that order is right but 18/1c sink.
// 2026-11-18: light sprite: color60 x4 stored BEFORE unk98/unka0 (was after): 63 -> 60 insns, still 2923 bytes. Failed: unk9c right after unka0 (69, 0xf/2 swap regs); original order is 18,1c,98,a0,9c,60..6c but source in that order gives wrong reg assignment.
// 2026-11-18 round 3: meters MeterInit placed between unk24 and the 98/9c stores (flat order 24, MeterInit, color40, 98, 9c): raw 36 -> 32, norm 50 unchanged, size 2926. Failed (~28 compiles): extra helpers (MBU/MO60/MO40/MR splits) shift size and wreck the function (norm ~250-300; helper count matters); 9 other meter orders (norm 50-66); Front flare reorders of color60 zeros/blend/unk98/unk9c (norm 50-58). Meter 18/1c/20 all sink after the cmp together with 24/98/9c; original keeps 18,1c,20 and the 1.0f stores before it.
// 2026-11-18 round 2: light sprite as __forceinline helpers Ones60(color60 x4) THEN LightState(18,1c,98,a0,9c literals) + meters MeterInit(blend 5/6, color60, unk20): 60 -> 48 insns (reverse order LightState-first: 67; 98/a0 and 9c in separate helpers: 67). Meters 18/1c/20 still sink below the cmp even inside helpers; Ones40 helper on any flare breaks the block (266); SetBlend helper on flares no change.
// 2026-11-17 (~30 compiles, unchanged): meters sites store 0x18/0x1c/0x20 in source order in the original (ours sinks them before the jne); whole-block and partial __forceinline helpers do not pin them here; light sprite 0xf CSE and 0x9c position unchanged by 9 orders.
// 2026-11-15 pass: light sprite unk9c store moved after the color stores (before unk20): 66 -> 63 insns, 1115 -> 1101 bytes, 2923 bytes. Tried: meters store reorders (m1-m6, 64-70), volatile on blendSrc/Dst, unk9c at end / after lightSprite (no better).
// 2026-11-13 pass: spriteCount non-volatile, tail store before ++count, SpriteName temp via pointer, AssignStd(b, dir + "x") (std::string temp, inline dtor): 1532->1115 bytes, 119->66 insns, 2936->2924. Left: meters stores 18/1c/20 scheduled late (2 sites), light sprite 2-in-edx/test dl, Brake/Reverse eax/edi load order; 300 store permutations per site found nothing better; QuadF helper and stale-volatile removal were worse.
// 2026-10-31: 30 trailing discarded Bal(1) calls (N 27..37; fewer do nothing, 38+ over-spend) keep the early-return _Tidy calls out of line, chained cache stores reversed: 190->150 insns. Tried: JoinPath temp as the Assign argument (worse, 2977 bytes). Still differs: ADD_SPRITE count inc scheduling (mov/inc/mov vs inc mem), the original passes the operator+ result eax straight to Assign instead of lea of a named tmp, sprite store order.
// Tried 2026-11-01 re-pass: ADD_SPRITE with count inc before the tail store and the free-list next in a block temp, flareBrake stored before the name Assign, volatile color40[0] at the Brake site: 311->263 diff lines. Count inc deferral past the next call's arg pushes, node reg (ecx vs edx) and color40/color60 store order at Brake/Reverse sites still differ (about 120 insns; permute not run, too far).
// Built 2983 bytes against 2926, 1773 differing bytes. Volatile stores at three flare sites plus the explicit
// free-count DEC reduce the mismatch; target still differs in register/scheduling choices and sprite-list updates.
// Loads the flare sprites, the light, window and overlay textures of the car from its data directory.
// 2026-12-08 steering cleanup (merge): the discarded Bal() inline-budget ballast calls removed (dummy statements in a non-exact function, LOOP.md rule; same ruling as 2026-12-06): 2926/35 -> 3129/1459 (built/differing). The ballast stood in for inline expansions the original spends here and we lack (NOTES 'VC6 inline budget': spent from the end backwards); finding those real inline sites (hand-expanded STL, inline accessors/ctors) is the lead, and the ballast count is the measure of how many are missing.
// 2026-12-08 m2 (~100 compiles): 3129/1459 -> 2926/35 without ballast. The two missing inline expansions sit after the Mph assign (Bal probes: two sites after it give 2926/35, before it 3108): the meters blocks now set blend.src and state.unk98 through BlendOf/StateOf like their other blend/state stores (both blocks, symmetric; neutral picks among 11 stores: src, unk98; color60/color40/unk24/unk9c cost 16-34 bytes). Light-sprite accessor sweeps (64 compiles, orders x BlendOf/StateOf/MaterialOf subsets) never change the size; StateOf on unka0 (with unk9c) gives 32, same hunk otherwise (single-use accessor, not kept).
// 2026-12-13 (iteration 141, rung 3b, ~135 compiles, no change kept, still 35): light-block sweeps: 1.0f store (color60[0]) at 7 positions and unk3c at 5 positions (best 35, same), plus 120 random neighbour-swap orders with random BlendOf/StateOf/MaterialOf accessor subsets on src/98/a0/color60[0,1]/3c/20/color70[0]/color40[0]/24 (best 32 bytes, 2-5 insns, always steered single-use accessors; none exact). Left as in iteration 128: 1.0f load above the 1c store and color60[0] after 98.
// 2026-12-17 (iteration 251, 2 compiles, no change kept, still 35): light sprite unka0 before color60[0] (2923/1012), blend.src before the texture store (2926/74); the 1.0f-before-texture-store hunk is unchanged. Not a store-order issue within this block.
// 2026-12-22 (iteration 297, ~21 compiles, nothing kept): scheduling-window lever (NOTES iteration 296) checked on the light block. Plain natural order 18,1c,98,a0,9c,60: 2924/1074 (9c hoisted next to 1c, 2 and 1.0f share ecx, 0xf in edx); natural order keeping BlendOf dst / StateOf 9c: 2924/1070. On the current order: BlendOf src, StateOf 98, plain dst, `lit` assigned in a chain, a braking temp: 35 unchanged. Probes (removed): 1-8 global stores before the light block or 1-4 inside it leave the 1.0f load at the block top (the probes sink out of the block), and a load/store probe at three positions in the natural order keeps 2 in ecx: the hoist is neither an instruction-count window nor a register-rotation phase.
// 2026-12-23 (iteration 322, 9 variants, nothing kept, still 35): one SetColor helper for all colour groups (float*, reference to array, chained), on
// the current and on the natural store order of the light block: 62 to 173 changed lines against 4 (the extra inline sites shift the budget).
void Car::LoadTextures(const std::string& dir)
{
    CarTextureView* v = (CarTextureView*)this;
    std::string a;
    std::string b;
    FlareSprite* s;

    a = dir + "FlareFront.tga";
    s = (FlareSprite*)new Sprite;
    v->flareFront = s;
    s->texture = v->cache->Load(a.c_str(), 0x40);
    s->blend.src = 2;
    s->blend.dst = 2;
    s->state.unk98 = 0xb;
    StateOf(s)->unk9c = 2;
    s->material.color60[0] = 0;
    s->material.color60[1] = 0;
    s->material.color60[2] = 0;
    s->material.color60[3] = 0;
    s->unkb8 = -1;
    s->material.color70[0] = 0;
    s->material.color70[1] = 0;
    s->material.color70[2] = 0;
    s->material.color70[3] = 0;
    s->material.unk3c = 1;
    v->sprites.AddTail(s);

    a = dir + "FlareRear.tga";
    s = (FlareSprite*)new Sprite;
    v->flareRear = s;
    s->texture = v->cache->Load(a.c_str(), 0x40);
    s->blend.src = 2;
    s->blend.dst = 2;
    s->state.unk98 = 0xb;
    StateOf(s)->unk9c = 2;
    s->material.color60[0] = 0;
    s->material.color60[1] = 0;
    s->material.color60[2] = 0;
    s->material.color60[3] = 0;
    s->unkb8 = -1;
    s->material.color70[0] = 0;
    s->material.color70[1] = 0;
    s->material.color70[2] = 0;
    s->material.color70[3] = 0;
    s->material.unk3c = 1;
    v->sprites.AddTail(s);

    a = dir + "FlareBrake.tga";
    s = (FlareSprite*)new Sprite;
    v->flareBrake = s;
    { SpriteName* nm = (SpriteName*)&s->name; nm->Assign("flare brake"); }
    s->texture = v->cache->Load(a.c_str(), 0x40);
    s->blend.src = 2;
    s->blend.dst = 2;
    s->material.color60[0] = 0;
    s->material.color60[1] = 0;
    s->material.color60[2] = 0;
    s->material.color60[3] = 0;
    s->state.unk98 = 0xb;
    MaterialOf(s)->color40[0] = 1.0f;
    MaterialOf(s)->color40[1] = 1.0f;
    MaterialOf(s)->color40[2] = 1.0f;
    MaterialOf(s)->color40[3] = 1.0f;
    s->state.unk9c = 2;
    s->unkb8 = -1;
    s->material.color70[0] = 0;
    s->material.color70[1] = 0;
    s->material.color70[2] = 0;
    s->material.color70[3] = 0;
    s->material.unk3c = 1;
    v->sprites.AddTail(s);

    a = dir + "FlareReverse.tga";
    s = (FlareSprite*)new Sprite;
    v->flareReverse = s;
    s->texture = v->cache->Load(a.c_str(), 0x40);
    s->blend.src = 2;
    s->blend.dst = 2;
    s->material.color60[0] = 0;
    s->material.color60[1] = 0;
    s->material.color60[2] = 0;
    s->material.color60[3] = 0;
    s->state.unk98 = 0xb;
    MaterialOf(s)->color40[0] = 1.0f;
    MaterialOf(s)->color40[1] = 1.0f;
    MaterialOf(s)->color40[2] = 1.0f;
    MaterialOf(s)->color40[3] = 1.0f;
    s->state.unk9c = 2;
    s->unkb8 = -1;
    s->material.color70[0] = 0;
    s->material.color70[1] = 0;
    s->material.color70[2] = 0;
    s->material.color70[3] = 0;
    s->material.unk3c = 1;
    v->sprites.AddTail(s);

    a = dir + "LightsLit.tga";
    Texture* lit = v->cache->Load(a.c_str(), 0x40);
    v->lightsLit = lit;
    a = dir + "LightsBraking.tga";
    v->lightsBraking = v->cache->Load(a.c_str(), 0x40);
    s = (FlareSprite*)new Sprite;
    s->texture = lit;
    s->blend.src = 2;
    BlendOf(s)->dst = 2;
    s->state.unk98 = 0xf;
    s->material.color60[0] = 1.0f;
    s->state.unka0 = 0xf;
    StateOf(s)->unk9c = 2;
    s->material.color60[1] = 1.0f;
    s->material.color60[2] = 1.0f;
    s->material.color60[3] = 1.0f;
    s->material.unk3c = -1;
    s->material.color70[0] = 0;
    s->material.color70[1] = 0;
    s->material.color70[2] = 0;
    s->material.color70[3] = 0;
    s->blend.unk20 = 4;
    v->lightSprite = s;
    s->material.color40[0] = 1.0f;
    s->material.color40[1] = 1.0f;
    s->material.color40[2] = 1.0f;
    s->material.color40[3] = 1.0f;
    s->blend.unk24 = 1;

    if (v->flags & 2) {
        return;
    }

    a = dir + "lights_damaged.tga";
    v->lightsD = v->lightsC = v->lightsB = v->lightsA = v->cache->Load(a.c_str(), 0x40);

    a = dir + "windows_damaged.tga";
    Texture* windows = v->cache->Load(a.c_str(), 0x40);
    v->windowsD = v->windowsC = v->windowsB = v->windowsA = windows;
    if (windows && v->unk1bcec == 0) {
        windows->alphaBoost = FloatToInt(v->unk108c * 256.0f);
    }

    b = dir + "interior_windows_damaged.tga";
    v->interiorWindows = v->cache->Load(b.c_str(), 0x40);

    if (v->flags & 1) {
        b = dir + "OverlayMetersKmh.tga";
        s = (FlareSprite*)new Sprite;
        v->metersKmh = s;
        s->texture = v->cache->Load(b.c_str(), 0x441);
        BlendOf(s)->src = 5;
        BlendOf(s)->dst = 6;
        s->material.color60[0] = 1.0f;
        s->material.color60[1] = 1.0f;
        s->material.color60[2] = 1.0f;
        s->material.color60[3] = 1.0f;
        BlendOf(s)->unk20 = 2;
        MaterialOf(s)->color40[0] = 1.0f;
        s->material.color40[1] = 1.0f;
        s->material.color40[2] = 1.0f;
        s->material.color40[3] = 1.0f;
        s->blend.unk24 = 2;
        StateOf(s)->unk98 = 0xf;
        s->state.unk9c = 2;
        v->sprites.AddTail(s);

        b = dir + "OverlayMetersMph.tga";
        s = (FlareSprite*)new Sprite;
        v->metersMph = s;
        s->texture = v->cache->Load(b.c_str(), 0x441);
        BlendOf(s)->src = 5;
        BlendOf(s)->dst = 6;
        s->material.color60[0] = 1.0f;
        s->material.color60[1] = 1.0f;
        s->material.color60[2] = 1.0f;
        s->material.color60[3] = 1.0f;
        BlendOf(s)->unk20 = 2;
        MaterialOf(s)->color40[0] = 1.0f;
        s->material.color40[1] = 1.0f;
        s->material.color40[2] = 1.0f;
        s->material.color40[3] = 1.0f;
        s->blend.unk24 = 2;
        StateOf(s)->unk98 = 0xf;
        s->state.unk9c = 2;
        v->sprites.AddTail(s);
    }

    if (v->shadowMode == 2) {
        CarEnvironment* environment = ((CarClock*)DAT_0056b0ac)->environment;
        Texture* cube = (Texture*)new Texture("CubeMap");
        v->cubeMap = cube;
        environment->SetTexture(cube, 0x80, 0);
    }
}

// ===== wiring helpers (0x4644b0 - 0x464940) =====
// 2026-12-15 (iteration 217): AttachLights reads the Car's LightRec lights and calls SceneNode::AttachTo(body) (CarBody is a ModelObject): the light views
// below are unused. Old text:
#if 0
// Light slot of the car (0x1c bytes; Car+0x1bd40 .. +0x1be90, twelve in groups of 3, 3, 2, 2, 2).
struct CarLightPart {
    void SetParent(void* parent);      // 0x4b2b30
    BYTE unk0[0x14];
    BYTE name[1];                      // 0x14: mesh name
    BYTE unk15[0x130 - 0x15];
    float intensity;                   // 0x130
};
// 2026-12-15 (iteration 213): the Car's LightRec has the settled types (mesh float*, target Texture**, off, on Texture*; the view's `value` at +0x10 is `off`);
// SetLightIntensity (CarLight::scale, 0x130) uses the members; AttachLights keeps this view for the CarLight SetParent 0x4b2b30 call.
struct CarLightRec {
    CarLightPart* light;               // 0x00: the CarLight (flag byte at +0xc, intensity float at +0x130)
    BYTE flag;                         // 0x04
    BYTE unk5[3];
    struct LightMesh* mesh;            // 0x08: the mesh of the light's name (light+0x14) in the body
    int* target;                       // 0x0c
    int value;                         // 0x10
    BYTE unk14[0x1c - 0x14];
};

// The twelve light slots of the Car (Car+0x1bd40): head/tail/brake/reverse groups A (0-2), B (3-5), C (6-7), D (8-9), E (10-11).
struct CarLightsView {
    BYTE unk0[0x24];
    struct LightBody* body;            // 0x24
    BYTE unk28[0x1bd40 - 0x28];
    CarLightRec rec[12];               // 0x1bd40
};
#endif

// original: FUN_004644b0
// FUNCTION: RALLYTROPHY 0x4644b0
void Car::SetLightIntensity(float level)
{
    for (int i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) lightFrontLeft[i].light->scale = level;
        if (lightFrontRight[i].light) lightFrontRight[i].light->scale = level;
    }
    for (int j = 0; j < 2; j++) {
        if (lightRear[j].light) lightRear[j].light->scale = level;
        if (lightBrake[j].light) lightBrake[j].light->scale = level;
        if (lightReverse[j].light) lightReverse[j].light->scale = level;
    }
}

// The Stage fields that AttachStage hands to the car's parts.
struct StageWiring {
    BYTE unk0[0x1a0];
    float lightLevel;                  // 0x1a0: car light intensity of the stage
    BYTE unk1a4[0x1f8 - 0x1a4];
    Vec3 effectColor;                  // 0x1f8: particle colour
    BYTE unk204[4];
    int shadowColour[4];               // 0x208: copied to the car.ini light at Car+0x1bd30 (+0x88)
    BYTE unk218[0x22c - 0x218];
    int rainy;                         // 0x22c: 1 when the stage is wet
    float wetness;                     // 0x230
    BYTE unk234[0x908 - 0x234];
    BYTE skidMarkData;                 // 0x908: address handed to the four SkidMarks
    BYTE unk909[0x9dc - 0x909];
    int unk9dc;                        // 0x9dc
    int* unk9e0;                       // 0x9e0
    int unk9e4;                        // 0x9e4: object value for the vector at Car+0x1bcd4
    void* Func414360();                // 0x414360: returns the second dword of the object at +0x6b0
};
struct Int4 {
    int a, b, c, d;
};

// The objects AttachStage hands the stage values to: a shadow caster (wetness at +0x174), the lamp parts
// (value at +0x124) and the marker at +0x1bd30 (a 16-byte colour at +0x88).
struct StageShadow {
    BYTE unk0[0x174];
    float wetness;                     // 0x174
};
struct StagePart {
    BYTE unk0[0x124];
    int value;                         // 0x124
};
struct StageMarker {
    BYTE unk0[0x88];
    Int4 colour;                       // 0x88
};

// The flat Car fields AttachStage touches (the emitters are reached through CarObject).
struct StageCarView {
    BYTE unk0[0x14fc];
    StageWiring* stage;                // 0x14fc
    BYTE unk1500[0x1f18 - 0x1500];
    StageShadow* shadow;               // 0x1f18
    BYTE unk1f1c[0x1ffc - 0x1f1c];
    int rainy;                         // 0x1ffc: the stage is wet
    BYTE unk2000[4];
    StagePart* part2004;               // 0x2004
    StagePart* part2008;               // 0x2008
    BYTE unk200c[0x1bce4 - 0x200c];
    int objectValue;                   // 0x1bce4: object value used when kind == 2
    int kind;                          // 0x1bce8
    BYTE unk1bcec[0x1bd30 - 0x1bcec];
    StageMarker* marker;               // 0x1bd30
};

// Each emitter's texture is set through its Effect base, as the original does (the derived member
// spelling lets VC6 hoist the debris store above the others).
static __forceinline void SetEffectTexture(Effect* e, void* tex)
{
    e->texture = tex;
}

// original: FUN_00464530
// FUNCTION: RALLYTROPHY 0x464530
// Store the five emitter textures through an Effect* (SetEffectTexture); a derived-member store schedules
// differently.
// History: analysis/history/unk_45e480.md
void Car::AttachStage(Stage* stage, int)
{
    StageCarView* v = (StageCarView*)this;
    Car* c = this;
    StageWiring* w = (StageWiring*)stage;
    v->stage = w;
    if (v->kind != 0) {
        int value;
        if (v->kind == 2) {
            value = v->objectValue;
        } else {
            value = w->unk9e4;
        }
        SetObjectField(value);
    }
    SetLightIntensity(PassFloat(w->lightLevel));
    for (int i = 0; i < 4; i++) {
        c->skid[i].texture = &w->skidMarkData;
    }
    if (v->shadow) {
        v->shadow->wetness = PassFloat(w->wetness);
    }
    int* tex = w->unk9e0;
    int dirt = w->unk9dc;
    SetEffectTexture(&c->dust, tex);
    SetEffectTexture(&c->spray, tex);
    SetEffectTexture(&c->smokeB, tex);
    SetEffectTexture(&c->debris, (void*)dirt);
    SetEffectTexture(&c->exhaust, tex);
    c->dust.SetColor(&w->effectColor);
    if (v->marker) {
        v->marker->colour = *(Int4*)v->stage->shadowColour;
    }
    if (v->part2004) {
        v->part2004->value = *w->unk9e0;
    }
    if (v->part2008) {
        v->part2008->value = (int)w->Func414360();
    }
    int wet = 0;
    if (v->stage && v->stage->rainy == 1) {
        wet = 1;
    }
    v->rainy = wet;
}

// original: FUN_00464680
// FUNCTION: RALLYTROPHY 0x464680
void Car::ResetControls()
{
    Car* car = this;
    car->handbrake = 0;
    car->brake = 0;
    car->throttle = 0;
    car->steerDigital = 0;
    car->steerAnalog = 0;
    car->ctrl0.z = 0;
    car->ctrl0.y = 0;
    car->ctrl0.x = 0;
    car->airborne = 0;
    car->replayMode = 0;
}

#if 0 // 2026-12-15 (iteration 217): AttachLights reads Car::body->meshes (ModelObject::meshes, MeshNode::Find)
// The body's mesh container (Car+0x24 + 0x124): At returns the owner whose Find looks a mesh up by name.
struct MeshOwner {
    LightMesh* Find(const void* name); // 0x4b9790
};
struct BodyMeshList {
    MeshOwner* At(int index);          // 0x4a6800
};
struct LightBody {
    BYTE unk0[0x124];
    BodyMeshList meshes;               // 0x124
};
#endif

// original: FUN_004646c0
// FUNCTION: RALLYTROPHY 0x4646c0
void Car::AttachLights()
{
    MeshNode* owner = body->meshes.At(0);
    for (int i = 0; i < 3; i++) {
        if (lightFrontLeft[i].light) {
            lightFrontLeft[i].light->AttachTo(body);
            lightFrontLeft[i].mesh = owner->Find(&lightFrontLeft[i].light->position.x);
            lightFrontLeft[i].broken = 0;
            if (lightFrontLeft[i].target) {
                *lightFrontLeft[i].target = lightFrontLeft[i].off;
            }
        }
        if (lightFrontRight[i].light) {
            lightFrontRight[i].light->AttachTo(body);
            lightFrontRight[i].mesh = owner->Find(&lightFrontRight[i].light->position.x);
            lightFrontRight[i].broken = 0;
            if (lightFrontRight[i].target) {
                *lightFrontRight[i].target = lightFrontRight[i].off;
            }
        }
    }
    for (int j = 0; j < 2; j++) {
        if (lightBrake[j].light) {
            lightBrake[j].light->AttachTo(body);
            lightBrake[j].mesh = owner->Find(&lightBrake[j].light->position.x);
            lightBrake[j].broken = 0;
            if (lightBrake[j].target) {
                *lightBrake[j].target = lightBrake[j].off;
            }
        }
        if (lightRear[j].light) {
            lightRear[j].light->AttachTo(body);
            lightRear[j].mesh = owner->Find(&lightRear[j].light->position.x);
            lightRear[j].broken = 0;
        }
        if (lightReverse[j].light) {
            lightReverse[j].light->AttachTo(body);
            lightReverse[j].mesh = owner->Find(&lightReverse[j].light->position.x);
            lightReverse[j].broken = 0;
        }
    }
}

// original: FUN_00464800
// FUNCTION: RALLYTROPHY 0x464800
void Car::ResetState()
{
    Car* car = this;
    for (int n = 0; n < 4; n++) {
        car->mix[n] = 0;
    }
    car->unk1bcbc.first = 0;
    car->unk1bcbc.second = 0;
    for (int i = 0; i < 4; i++) {
        car->skid[i].Reset();
    }
    car->speedSq = 0;
    car->raceTime = 0;
    car->passed = 0;
    car->checkpoint = 0;
    car->steerIndex = 0;
    car->steerCount = 0;
    for (int m = 0; m < 8; m++) {
        car->steerHist[m] = 0;
    }
    car->respawnSpeechTime = 0;
    car->hitSpeechTime = 0;
    car->placeSpeechTime = 0;
    car->hardHits = 0;
    car->respawnCount = 0;
    car->windowBreaks = 0;
    car->lightBreaks = 0;
    car->hardCount = 0;
    car->softCount = 0;
    car->contactCount = 0;
    std::vector<Tri*>& first = car->vec1430.hits;
    first.erase(first.begin(), first.end());
    std::vector<Tri*>& second = car->vec1464.hits;
    second.erase(second.begin(), second.end());
    car->crashHead = 0;
    for (int k = 0; k < 8; k++) {
        car->crashSlot[k].id = 0;
    }
    car->messageId = 0;
    car->messageTime = -60000;
}

// An object of the vector at Car+0x1bcd4 (one int field at +4 is set by SetObjectField).
struct ObjectField {
    int unk0;
    int value;                         // 0x04
};

// original: FUN_00464940
// FUNCTION: RALLYTROPHY 0x464940
void Car::SetObjectField(int value)
{
    for (unsigned int i = 0; i < CAR_AT(std::vector<ObjectField*>, 0x1bcd4).size(); i++) {
        CAR_AT(std::vector<ObjectField*>, 0x1bcd4)[i]->value = value;
    }
}


// 2026-12-16 (iteration 246): was `typedef CarList<MaterialSprite*>::Node MaterialNode;` (the material lists are CarList<Sprite*>)
// 2026-12-16 (iteration 246): the typedef moved to include/unk_45e480.h as CarMaterialNode (see the fakematch line there); was `typedef CarList<Sprite*>::Node MaterialNode;` here.

// FUNCTION: RALLYTROPHY 0x464980
// SYMBOL: ?CStrOut@CarString@@QBEPBDXZ
// std::string::c_str(), out of line: the constructor calls it for the late dirt.tga path (0x4616e4).
const char* CarString::CStrOut() const
{
    return ptr ? ptr : NullStr::Get();
}

// FUNCTION: RALLYTROPHY 0x464990
// 2026-12-16 (iteration 246): the list is CarList<Sprite*>; old line: // SYMBOL: ?Next@Node@?$CarList@PAVMaterialSprite@@@@QAEPAU12@XZ
// SYMBOL: ?Next@Node@?$CarList@PAVSprite@@@@QAEPAU12@XZ
CarMaterialNode* CarMaterialNode::Next()
{
    return next;
}

// FUNCTION: RALLYTROPHY 0x4649a0
// 2026-12-16 (iteration 246): the list is CarList<Sprite*>, Data returns Sprite* (was MaterialSprite*); old line: // SYMBOL: ?Data@Node@?$CarList@PAVMaterialSprite@@@@QAEPAVMaterialSprite@@XZ
// SYMBOL: ?Data@Node@?$CarList@PAVSprite@@@@QAEPAVSprite@@XZ
Sprite* CarMaterialNode::Data()
{
    return data;
}

// FUNCTION: RALLYTROPHY 0x4649b0
// 2026-12-15 (iteration 245): ModelObject::FirstMesh (ModelFilePart is ModelObject); was `MeshNode* ModelFilePart::FirstMesh()`
MeshNode* ModelObject::FirstMesh()
{
    return meshes.At(0);
}

// Module-end guard pair VC6 emits for files that include the STL headers:
// guard bit 0 of 0x5826d5, then atexit(0x402c90).

// FUNCTION: RALLYTROPHY 0x4649c0
// SYMBOL: _$E23
typedef void Generated_4649c0();

// FUNCTION: RALLYTROPHY 0x4649e0
// SYMBOL: _$E22
typedef void Generated_4649e0();

// FUNCTION: RALLYTROPHY 0x4649f0
// SYMBOL: ??1CarEventQueue@@QAE@XZ
// Compiler-generated destructor of the 0xa8-byte queue at Car+0x1f160 (two element arrays with empty
// destructors); the exception funclet for state 0x49 jumps here, the normal path inlines it.
typedef void Generated_4649f0();

// FUNCTION: RALLYTROPHY 0x464a50
void Car::ResetMessage()
{
    messageId = 0;
    messageTime = -60000;
}

// FUNCTION: RALLYTROPHY 0x464a70
LightRec::LightRec()
{
    light = 0;
    broken = 0;
    mesh = 0;
    target = 0;
    off = 0;
    unk14 = 0;
    on = 0;
}

// FUNCTION: RALLYTROPHY 0x464a90
// SYMBOL: ??0SoundLayer@@QAE@XZ
// Compiler-generated: the SoundLayer constructor the EH vector constructor iterator calls (SoundSource ctor at +4).
typedef void Generated_464a90();

// FUNCTION: RALLYTROPHY 0x464aa0
// SYMBOL: ??1SoundLayer@@QAE@XZ
// Compiler-generated: the SoundLayer destructor the EH vector destructor iterator calls (jumps to ~SoundSource at +4).
typedef void Generated_464aa0();

// 2026-12-15 (iteration 211): Car's empty method called as car->FUN_0048e660() (src/unk_48f130, 481390, 4807d0, 48f670, 491fb0 and the
// constructor). It is defined here so the class has no declaration without a Car:: definition; the linker folds this empty body into
// 0x48e660 (RaceMode::Lock in unk_4856e0.cpp holds the FUNCTION marker), so there is none here.
void Car::FUN_0048e660()
{
}
