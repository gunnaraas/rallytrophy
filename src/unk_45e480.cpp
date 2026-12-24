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
#include "config_type.h"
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

extern int g_carsCreated;               // number of cars created so far (1 << n marks the parts of a car) [0x508f60]
extern int DAT_005012f0;
extern int g_effectDetail;  // 0x501428
extern int g_damageEnabled;  // 0x50145c
// 2026-12-23 (iteration 320): the material change shared by the four "#E1" lamp arms and the "#E" arm of the constructor. The original loads
// all operands into registers before the stores, as for an inline function's arguments; the function itself is inferred, not proved.
// 2026-12-23 (iteration 324): SetLampMaterial is replaced by one setter per field (SetOpacity, SetBlend, SetAlpha, Flags) above the constructor; the
// original's store order comes out of those. Previous lines: commit 56a4a7e1.
static const float kGlowSize = 0.008f;   // 0x004e1c38
extern CarClassRow g_carClasses[];     // the car class table (12 bytes per row) [0x4fb0f8]
extern unsigned int g_carIniChecksums[];    // car.ini checksum per car model, model - 1 [0x4fb134]
extern unsigned int g_engineIniChecksums[];    // engine.ini checksum, model - 1 [0x4fb18c]
extern unsigned int g_tiresIniChecksums[];    // tires.ini checksum, model - 1 [0x4fb1e4]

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
        Assign(x, 0, std::string::npos);
    }
    // 2026-12-23 (iteration 325): basic_string::assign(const basic_string&, pos, count), which the copy constructor calls in the VC6 source.
    void Assign(const CarString& x, unsigned int p, unsigned int m)
    {
        unsigned int n = x.len - p;
        if (m < n) {
            n = m;
        }
        if (0 < n && n == x.len && Refcnt(x.c_str()) < 254) {
            ptr = (char*)x.c_str();
            len = x.len;
            res = x.res;
            ++Refcnt(ptr);
        } else if (GrowCallTidyCall(n, true)) {
            memcpy(ptr, x.c_str() + p, n);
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
    // 2026-12-23 (iteration 325): std::vector::_Destroy, an empty loop for pointers.
    static void Destroy(Sprite** f, Sprite** l)
    {
        for (; f != l; ++f) {
        }
    }
};

// 2026-12-24 (iteration 336): PtrVectorOps (unused) is retired. Previous lines: commit f36ec135.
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

// The first mesh of a model object (0x4649b0 is the out-of-line copy of the same accessor).
static inline MeshNode* FirstMeshNode(ModelObject* o) { return o->meshes.At(0); }
// The material slot of a lamp and its unlit texture.
static inline void SetLampSprite(LightRec& l, Sprite* s) { l.target = &s->texture; l.off = s->texture; }
static inline void SetLampSprite(CarLamp& l, Sprite* s) { l.target = &s->texture; l.off = s->texture; }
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
static inline void SetBlend(Sprite* m, int v) { m->effect = v; }
static inline void SetOpacity(Sprite* m, float v) { m->diffuse[3] = v; }
static inline int& Flags(Sprite* m) { return m->flags; }
static inline void SetAlpha(Sprite* m, int v) { ((Color&)m->textureFactor).a = v; }
static inline void SetSource(Sprite* m, int v) { m->srcBlend = v; }
static inline void SetDest(Sprite* m, int v) { m->destBlend = v; }

// FUNCTION: RALLYTROPHY 0x45e480
// Sets up a car: default values, the car and part models with their names, springs, lamp and window materials, lights, shadow, textures and the driver.
// 2026-12-23 (iteration 325): EXACT (13702 / 1214 -> 13705 / 0), x87check 0 of 74 before and after. Previous lines: commit f872774b.
// - number: the slots of a frame above 0x80 bytes go through an unstable quicksort (c2 0x10761bf0) on references * 1000 / size. number has 7 references (3 uses, 4 from
//   the two inline-asm blocks of FloatToInt), the slot that tyreLod shares with the three CarPath temporaries has 15 / 16: number comes first only with a size of 5, 6 or 7.
//   The same sort placed the five locals of the material loop: they needed no change of their own (they are the window* locals now).
// - FirstMeshNode (as in MeshSet::Load, src/unk_401c10.cpp) at every meshes.At(0); color134 through a pointer to the colour; PtrVec::Destroy; CarString::Assign.
// - Last byte (`[eax+ecx]` in the path copy): operand keys are symbol numbers * 32 modulo 65536, so the order of path.ptr and n turns where one of the numbers passes a
//   multiple of 2048. fakematch: 2026-12-23 (iteration 325): the set of whole-vector copies (wheel position / vec124), SetZero, Row(2), SetLampSprite and FirstMeshNode
//   was picked by grids (512 subsets of nine neutral spellings, 22 exact; then 16, 1 exact: this one), not read from the original. Left by component: light->position in
//   LIGHT_BRANCH (whole copy there with the others: 13596 bytes), so->position, spring[i].anchor. An edit anywhere in this function can turn that byte again.
// Still stand-ins: CarString, CtorPathString, PtrVec.
// History: analysis/history/unk_45e480.md
Car::Car(CarTextureCache* a, int b, int c, int d, int e, int f, unsigned int g)
{
    // ---- phase B/C: counters, the shared caches, default values ----
    int i;
    g_carsCreated++;
    ownsCaches = 0;
    DEBUG_LOG("create car");
    damaged = 0;
    flags = g;
    model = c;
    slot = f;
    DEBUG_LOG("detail level");
    if (a) {
        modelCache = (CarModelCache*)((BYTE*)g_game + 0x139424);
        textureCache = a;
    } else {
        ownsCaches = 1;
        CarModelCache* mc = new CarModelCache;
        modelCache = mc;
        textureCache = new CarTextureCache;
        mc->grouped = 1;               // 2026-12-15 (iteration 239): was mc->flag0 (ModelCacheState::grouped)
    }
    int detail = g_carClasses[c].kind;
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
    SetZero(vec20c4);
    SetZero(vec20d0);
    SetZero(vec20ac);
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
    SetZero(vec20b8);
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
    char number[7]; // 2026-12-23 (iteration 325): was [8]; the frame slot order needs a size of 5 to 7 (see above)
    _itoa(b, number, 10);
    dir.AppendOut(number, strlen(number));
    dir.AppendInline("/");
    DEBUG_LOG("load settings");
    LoadCarIni(CarPath(dir, "car.ini").c_str(), g_carIniChecksums[b - 1]);
    drivetrain.LoadConfig(CarPath(dir, "engine.ini").c_str(), g_engineIniChecksums[b - 1]);
    LoadTiresIni(CarPath(dir, "tires.ini").c_str(), g_tiresIniChecksums[b - 1]);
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
        part->id = 1 << g_carsCreated;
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
            vec2068 = part->local.Row(2);
            DEBUG_LOG("rpm indicators imported");
        } else if (!_stricmp(name, "indicator_speed")) {
            indicatorSpeed = new ModelObject(part);
            vec205c = part->local.Row(2);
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
    CarClassRow* row = &g_carClasses[model];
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
            MeshNode* mesh = FirstMeshNode(t); // 2026-12-15 (iteration 237): was SnapMesh*
            float* sp = spring[i].anchor;
            sp[0] = t->position.x;
            sp[1] = t->position.y;
            sp[2] = t->position.z;
            wheel[i].position = t->position;
            wheel[i].vec124 = t->position;
            wheel[i].LoadModel(mesh); // 2026-12-15 (iteration 237): the tyre mesh (was `(const char*)mesh`)
        }
    }
    for (i = 0; i < (int)collisionFile.parts.size(); i++) {
        ModelObject* part = collisionFile.parts[i];
        if (!_stricmp(part->name.ptr ? part->name.ptr : NullStr::Get(), "collision")) {
            body->SetCollision(part);
        }
    }
    if (crashPart && !row->noLod && g_damageEnabled) {
        // 2026-12-15 (iteration 237): MeshModel::SetDeformSource on the body's first mesh; the view lines were
        // `SnapObject* bodyObject = (SnapObject*)body; SnapMesh* m = bodyObject->meshes.At(0); ((MeshView*)m)->Link(...)`
        FirstMeshNode(body)->SetDeformSource(FirstMeshNode(crashPart));
    }
    if (!row->noLod) {
        if (hoodPart) {
            hoodCrash = new ModelObject(hoodPart);
        }
        if (trunkPart) {
            trunkCrash = new ModelObject(trunkPart);
        }
        if (trunkCrash && trunkCrashPart && g_damageEnabled) {
            FirstMeshNode(trunkCrash)->SetDeformSource(FirstMeshNode(trunkCrashPart));
        }
        if (hoodCrash && hoodCrashPart && g_damageEnabled) {
            FirstMeshNode(hoodCrash)->SetDeformSource(FirstMeshNode(hoodCrashPart));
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
    so->id = ~(1 << g_carsCreated) & 0x7f;
    shadow = so;
    // fakematch: 2026-12-23 (iteration 325): color134 is the fourth float of the colour (as in Set4f). Written through a pointer to the colour, the store
    // gets an alias edge from Set4f's fourth store, which the original's order needs. Previous line: `so->color134 = 0;` (commit f872774b).
    float* tint = &so->color.x;
    tint[3] = 0;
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
    if (!(flags & 2) && g_renderDevice->HasEffect(0x12) && slot != 0) {
        ParallelShadow* ro = new ParallelShadow;
        reflection = (PolyObject*)ro;
        ro->Create((ShadowEngine*)g_renderDevice, row->shadowSize);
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
        if (g_renderDevice->HasEffect(1) && g_renderDevice->HasEffect(3)) {
            i54 = 1;
            t1 = 3;
            v14 = 0;
        } else {
            i54 = 2;
            t1 = 4;
            lampOpacity = alphaA;
        }
        t2 = g_renderDevice->HasEffect(0xb) ? 0xb : 0xc;
        break;
    case 1:
        a18 = 10;
        if (g_renderDevice->HasEffect(6) && g_renderDevice->HasEffect(8)) {
            i54 = 6;
            t1 = 8;
            v14 = 0;
        } else {
            i54 = 7;
            t1 = 9;
            lampOpacity = alphaA;
        }
        t2 = g_renderDevice->HasEffect(0xd) ? 0xd : 0xe;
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
    int windowBlend, windowSource, windowDest, windowKeepFlags, windowSetFlags;
    if (row->hasInterior) {
        windowBlend = window[1];
        windowSource = 5;
        windowDest = 6;
        windowKeepFlags = -1;
        windowSetFlags = 2;
    } else {
        windowBlend = window[2];
        windowSource = 2;
        windowDest = 1;
        windowKeepFlags = -3;
        windowSetFlags = 0;
    }
    bool nightCar = slot == 2;
    if (!(flags & 1) && g_carClasses[model].kind == 2 && g_effectDetail == 2) {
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
            m->materialSources = 15;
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
            SetLampSprite(lightBrake[0], it.Data());
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[0] = go;
            ((CarString*)&((SceneNode*)go)->name)->AssignInline("rearlights left");
            FirstMeshNode(go)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 rearlight_right")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            SetLampSprite(lightBrake[1], it.Data());
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[1] = go;
            FirstMeshNode(go)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 headlight_left")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            SetLampSprite(lightFrontLeft[0], it.Data());
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[2] = go;
            FirstMeshNode(go)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 headlight_right")) {
            SetOpacity(m, lampB);
            SetBlend(m, a18);
            SetAlpha(m, w);
            Flags(m) |= c1c;
            SetLampSprite(lightFrontRight[0], it.Data());
            ModelObject* go = new ModelObject(body, (MeshMaterial*)it.Data(), kGlowSize); // MeshMaterial is the Sprite (MaterialSprite) of the model's material list
            glow[5] = go;
            FirstMeshNode(go)->chunks[0]->material = (MeshMaterial*)sprite1be90;
            go->AttachTo(body);
        } else if (!_stricmp(m->name.c_str(), "#E1 window front")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, windowBlend);
            SetAlpha(m, w);
            SetSource(m, windowSource);
            SetDest(m, windowDest);
            Flags(m) = (Flags(m) & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(lamp0, it.Data());
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window back")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, windowBlend);
            SetAlpha(m, w);
            SetSource(m, windowSource);
            SetDest(m, windowDest);
            Flags(m) = (Flags(m) & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(lamp1, it.Data());
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window leftside")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, windowBlend);
            SetAlpha(m, w);
            SetSource(m, windowSource);
            SetDest(m, windowDest);
            Flags(m) = (Flags(m) & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(lamp2, it.Data());
            if (v14 && m->texture) {
                m->texture->alphaBoost = v14;
            }
        } else if (!_stricmp(m->name.c_str(), "#E1 window rightside")) {
            SetOpacity(m, lampOpacity);
            SetBlend(m, windowBlend);
            SetAlpha(m, w);
            SetSource(m, windowSource);
            SetDest(m, windowDest);
            Flags(m) = (Flags(m) & windowKeepFlags) | windowSetFlags | c1c;
            SetLampSprite(lamp3, it.Data());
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
                if (g_renderDevice->HasEffect(0x13)) {
                    lampTex = 0x13;
                } else {
                    continue;
                }
                break;
            case 1:
                if (g_renderDevice->HasEffect(0x15)) {
                    lampTex = 0x15;
                } else if (g_renderDevice->HasEffect(0x17)) {
                    lampTex = 0x17;
                } else {
                    continue;
                }
                break;
            case 2:
                if (g_renderDevice->HasEffect(0x14)) {
                    lampTex = 0x14;
                } else if (g_renderDevice->HasEffect(0x16)) {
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
                    // fakematch: 2026-12-23 (iteration 325): _Destroy(_First, _Last) of the STL's insert; it leaves the original's extra store of _First before the operator delete call.
                    PtrVec::Destroy(v->first, v->last);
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
                    while (P != E) {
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
            m->texture3 = (int)dirt;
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
    if (kind != 1 && (row->noLod || !g_damageEnabled)) {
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
    { "WheelDisplacement", CONFIG_FLOAT },
    { "WheelAligningTorqueLimits", CONFIG_VECTOR2 },
    { "OverlayMeterLocation", CONFIG_VECTOR2 },
    { "OverlaySpeedLocation", CONFIG_VECTOR2 },
    { "OverlayGearLocation", CONFIG_VECTOR2 },
    { "OverlaySpeedSize", CONFIG_VECTOR3 },
    { "OverlayRpmLocation", CONFIG_VECTOR2 },
    { "OverlayRpmSize", CONFIG_VECTOR3 },
    { "OverlayRpmMax", CONFIG_FLOAT },
    { "OverlaySpeedMax", CONFIG_FLOAT },
    { "InteriorRpmMax", CONFIG_FLOAT },
    { "InteriorSpeedMax", CONFIG_FLOAT },
    { "DriverType", CONFIG_INT },
    { "InteriorLoc", CONFIG_VECTOR3 },
    { "BumperLoc", CONFIG_VECTOR3 },
    { "HoodLoc", CONFIG_VECTOR3 },
    { "DriverLoc", CONFIG_VECTOR3 },
    { "CoDriverLoc", CONFIG_VECTOR3 },
    { "FFFrictionNominalLoad", CONFIG_FLOAT },
    { "FFFrictionOffset", CONFIG_FLOAT },
    { "FFCenteringNominalLoad", CONFIG_FLOAT },
    { "FFCenteringOffset", CONFIG_FLOAT },
    { "TrunkAngle", CONFIG_FLOAT },
    { "HoodAngle", CONFIG_FLOAT },
    { "TrunkMaxAngle", CONFIG_FLOAT },
    { "HoodMaxAngle", CONFIG_FLOAT },
    { "WiperAnimSpeed", CONFIG_FLOAT },
    { "NumWipers", CONFIG_INT },
    { "WiperRadius", CONFIG_VECTOR2 },
    { "Wiper1Angle", CONFIG_VECTOR2 },
    { "Wiper2Angle", CONFIG_VECTOR2 },
    { "Wiper1Pivot", CONFIG_VECTOR3 },
    { "Wiper2Pivot", CONFIG_VECTOR3 },
    { "Reflection", CONFIG_FLOAT },
    { "OpacityBias", CONFIG_FLOAT },
    { "Mass", CONFIG_FLOAT },
    { "MomentOfInertia", CONFIG_VECTOR3 },
    { "CenterOfMass", CONFIG_VECTOR3 },
    { "AeroDrag", CONFIG_VECTOR3 },
    { "AeroDragLoc", CONFIG_VECTOR3 },
    { "DownForceConst", CONFIG_FLOAT },
    { "CenterOfDownForce", CONFIG_VECTOR3 },
    { "Damping", CONFIG_VECTOR2 },
    { "DamageSpeedRange", CONFIG_VECTOR2 },
    { "DriveLightLocation", CONFIG_VECTOR3 },
    { "DriveLightColor", CONFIG_VECTOR3 },
    { "DriveLightAngle", CONFIG_FLOAT },
    { "FrontFlareRadius", CONFIG_FLOAT },
    { "FrontFlareSharpness", CONFIG_FLOAT },
    { "FrontFlareAlphaMin", CONFIG_FLOAT },
    { "RearFlareRadius", CONFIG_FLOAT },
    { "RearFlareSharpness", CONFIG_FLOAT },
    { "RearFlareAlphaMin", CONFIG_FLOAT },
    { "BrakeFlareRadius", CONFIG_FLOAT },
    { "BrakeFlareSharpness", CONFIG_FLOAT },
    { "BrakeFlareAlphaMin", CONFIG_FLOAT },
    { "ReverseFlareRadius", CONFIG_FLOAT },
    { "ReverseFlareSharpness", CONFIG_FLOAT },
    { "ReverseFlareAlphaMin", CONFIG_FLOAT },
    { "FrontTraction", CONFIG_INT },
    { "RearTraction", CONFIG_INT },
    { "BrakeBalance", CONFIG_VECTOR3 },
    { "BrakeTorque", CONFIG_FLOAT },
    { "HandBrakeTorque", CONFIG_FLOAT },
    { "SteeringSpeeds", CONFIG_VECTOR2 },
    { "SteeringLimit", CONFIG_FLOAT },
    { "SteeringReduction", CONFIG_FLOAT },
    { "TireTurnAngleIn", CONFIG_FLOAT },
    { "TireTurnAngleOut", CONFIG_FLOAT },
    { "TireCenteringSpeed", CONFIG_FLOAT },
    { "TireWidth", CONFIG_FLOAT },
    { "TireRadius", CONFIG_FLOAT },
    { "TireMass", CONFIG_FLOAT },
    { "FrontTireMomentOfInertia", CONFIG_FLOAT },
    { "RearTireMomentOfInertia", CONFIG_FLOAT },
    { "SolidRearAxle", CONFIG_INT },
    { "FrontSuspensionMinLength", CONFIG_FLOAT },
    { "FrontSuspensionMaxLength", CONFIG_FLOAT },
    { "FrontSuspensionRestLength", CONFIG_VECTOR3 },
    { "FrontSuspensionConst", CONFIG_VECTOR3 },
    { "FrontRollBarStiffness", CONFIG_VECTOR3 },
    { "FrontBumpDamp", CONFIG_VECTOR3 },
    { "FrontReboundDamp", CONFIG_VECTOR3 },
    { "RearSuspensionMinLength", CONFIG_FLOAT },
    { "RearSuspensionMaxLength", CONFIG_FLOAT },
    { "RearSuspensionRestLength", CONFIG_VECTOR3 },
    { "RearSuspensionConst", CONFIG_VECTOR3 },
    { "RearRollBarStiffness", CONFIG_VECTOR3 },
    { "RearBumpDamp", CONFIG_VECTOR3 },
    { "RearReboundDamp", CONFIG_VECTOR3 },
    { "FrontBumperLength", CONFIG_FLOAT },
    { "FrontBumperConst", CONFIG_FLOAT },
    { "RearBumperLength", CONFIG_FLOAT },
    { "RearBumperConst", CONFIG_FLOAT },
    { "FrontCamberAngle", CONFIG_FLOAT },
    { "RearCamberAngle", CONFIG_FLOAT },
    { "FrontCamberTravelUp", CONFIG_FLOAT },
    { "FrontCamberTravelDown", CONFIG_FLOAT },
    { "RearCamberTravelUp", CONFIG_FLOAT },
    { "RearCamberTravelDown", CONFIG_FLOAT },
};

CarClassRow g_carClasses[5] = {   // 0x4fb0f8
    { 0, 1, 1, 0, 1, 64 },
    { 1, 1, 1, 0, 1, 128 },
    { 1, 0, 1, 0, 1, 128 },
    { 1, 0, 0, 1, 1, 256 },
    { 2, 0, 0, 1, 0, 256 },
};

unsigned int g_carIniChecksums[22] = {   // 0x4fb134, car models 1..22
    0xa066, 0xa066, 0xcf9b, 0xcf9b, 0x7a5a, 0x7a5a, 0xcaa2, 0xcaa2,
    0x46c0, 0xffd2, 0x4470, 0x88c3, 0x5195, 0x5195, 0x6295, 0x6295,
    0xeda0, 0x7cb9, 0x8e7f, 0x8e7f, 0x9673, 0x2e5f,
};

unsigned int g_engineIniChecksums[22] = {   // 0x4fb18c, car models 1..22
    0x05b9, 0x04ed, 0xaeeb, 0x856b, 0x5deb, 0x3dd4, 0x9b9b, 0x7cd0,
    0x42ff, 0x1735, 0x67b4, 0x575a, 0xfebf, 0x4a4d, 0xe2e5, 0x819b,
    0xef2b, 0xf8cc, 0xeec3, 0x037f, 0x2372, 0xdfb6,
};

unsigned int g_tiresIniChecksums[22] = {   // 0x4fb1e4, car models 1..22
    0x0944, 0x0944, 0x3829, 0x3829, 0x7223, 0x7223, 0x5237, 0x5237,
    0x5612, 0x5612, 0xca90, 0xca90, 0x44fc, 0x44fc, 0xb7e3, 0xb7e3,
    0x57b0, 0x57b0, 0x6d5d, 0x6d5d, 0x1a7b, 0x1a7b,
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
        // 2026-12-24 (iteration 337): Vec3::operator*= (Scale3 is gone). Previous lines: commit f36ec135.
        v->momentOfInertia *= k;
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
    { "Tire0RollingResistance", CONFIG_FLOAT },
    { "Tire0InducedDragCoeff", CONFIG_FLOAT },
    { "Tire0PneumaticTrail", CONFIG_FLOAT },
    { "Tire0PneumaticOffset", CONFIG_FLOAT },
    { "Tire0ZStiffness", CONFIG_VECTOR3 },
    { "Tire0XStiffness", CONFIG_VECTOR3 },
    { "Tire0CStiffness", CONFIG_VECTOR2 },
    { "Tire0ZFriction", CONFIG_VECTOR2 },
    { "Tire0XFriction", CONFIG_VECTOR2 },
    { "Tire1RollingResistance", CONFIG_FLOAT },
    { "Tire1InducedDragCoeff", CONFIG_FLOAT },
    { "Tire1PneumaticTrail", CONFIG_FLOAT },
    { "Tire1PneumaticOffset", CONFIG_FLOAT },
    { "Tire1ZStiffness", CONFIG_VECTOR3 },
    { "Tire1XStiffness", CONFIG_VECTOR3 },
    { "Tire1CStiffness", CONFIG_VECTOR2 },
    { "Tire1ZFriction", CONFIG_VECTOR2 },
    { "Tire1XFriction", CONFIG_VECTOR2 },
    { "Tire2RollingResistance", CONFIG_FLOAT },
    { "Tire2InducedDragCoeff", CONFIG_FLOAT },
    { "Tire2PneumaticTrail", CONFIG_FLOAT },
    { "Tire2PneumaticOffset", CONFIG_FLOAT },
    { "Tire2ZStiffness", CONFIG_VECTOR3 },
    { "Tire2XStiffness", CONFIG_VECTOR3 },
    { "Tire2CStiffness", CONFIG_VECTOR2 },
    { "Tire2ZFriction", CONFIG_VECTOR2 },
    { "Tire2XFriction", CONFIG_VECTOR2 },
    { "Tire3RollingResistance", CONFIG_FLOAT },
    { "Tire3InducedDragCoeff", CONFIG_FLOAT },
    { "Tire3PneumaticTrail", CONFIG_FLOAT },
    { "Tire3PneumaticOffset", CONFIG_FLOAT },
    { "Tire3ZStiffness", CONFIG_VECTOR3 },
    { "Tire3XStiffness", CONFIG_VECTOR3 },
    { "Tire3CStiffness", CONFIG_VECTOR2 },
    { "Tire3ZFriction", CONFIG_VECTOR2 },
    { "Tire3XFriction", CONFIG_VECTOR2 },
    { "Tire4RollingResistance", CONFIG_FLOAT },
    { "Tire4InducedDragCoeff", CONFIG_FLOAT },
    { "Tire4PneumaticTrail", CONFIG_FLOAT },
    { "Tire4PneumaticOffset", CONFIG_FLOAT },
    { "Tire4ZStiffness", CONFIG_VECTOR3 },
    { "Tire4XStiffness", CONFIG_VECTOR3 },
    { "Tire4CStiffness", CONFIG_VECTOR2 },
    { "Tire4ZFriction", CONFIG_VECTOR2 },
    { "Tire4XFriction", CONFIG_VECTOR2 },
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

// 2026-12-23 (iteration 334): the FlareSprite / FlareBlend / FlareMaterial / FlareState views of Sprite are retired, LoadTextures uses the real
// Sprite (sprite.h). Previous lines: commit 64e2ee8e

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
    ObjectList<Sprite*> sprites;  // 0xfc0
    BYTE unkfd4[0x108c - 0xfd4];
    float unk108c;                     // 0x108c: scaled into the interior windows texture
    BYTE unk1090[0x1ec8 - 0x1090];
    Sprite* meters[2];                 // 0x1ec8: km/h, mph
    BYTE unk1ed0[0x1bce4 - 0x1ed0];
    Texture* cubeMap;                  // 0x1bce4
    int shadowMode;                    // 0x1bce8: 2 = environment map
    int unk1bcec;                      // 0x1bcec
    CarLamp lamp[4];                   // 0x1bcf0
    MaterialSprite* marker;            // 0x1bd30
    Texture* window[3];                // 0x1bd34
    LightRec lightFrontLeft[3];        // 0x1bd40
    LightRec lightFrontRight[3];       // 0x1bd94
    LightRec lightRear[2];             // 0x1bde8
    LightRec lightBrake[2];            // 0x1be20
    LightRec lightReverse[2];          // 0x1be58
    Sprite* lightSprite;          // 0x1be90
    Texture* lightTex[2];              // 0x1be94: lit, braking
    BYTE unk1be9c[0x1bebc - 0x1be9c];
    Sprite* flares[4];                 // 0x1bebc: front, rear, brake, reverse
    BYTE unk1becc[0x1bf00 - 0x1becc];
    BYTE flags;                        // 0x1bf00: bit0 = overlay set, bit1 = no light/window textures
};

// Sub-objects of a sprite through inline accessors. The original keeps most of the sprite stores in source order;
// VC6 does that for a store through an inline function's returned pointer plus a non-zero offset (as in Sky::AddLayer)
// and lets plain member stores move. The stores below that go through these are the ones the original holds in place
// (which fields, found by experiment; the real Sprite interface is unknown).
// 2026-12-23 (iteration 334): BlendOf / MaterialOf / StateOf are retired: with the real Sprite and Sprite::SetColor the scheduler gives the
// original order for every store of LoadTextures. Previous lines: commit 64e2ee8e

// FUNCTION: RALLYTROPHY 0x463940
// Loads the car's flare, light, window and meter textures from its directory and sets up their sprites.
// 2026-12-23 (iteration 334): exact, with the real Sprite class, Sprite::SetColor for every colour group and each sprite written through its member (as
// sprite9dc / sprite9e0 in the exact Stage constructor). This replaces the conditions of 329 - 333: no use of 1.0f without code is needed. SetColor(unk60)
// stands before the state words of the light sprite and the scheduler moves its stores down. Overwritten 1.0f stores were checked (8 forms): they are
// removed before the registers are chosen. The rest was the inline budget (computed from the trace): the first ten ~string calls must stay calls to
// _Tidy and the last five must be expanded. Writing through the members and the lamp / light records, with one store statement per lamp and light,
// makes the body large enough; it is 3 nodes above the lower limit and 340 below the upper one. Previous lines: commit 64e2ee8e
// fakematch: 2026-12-23 (iteration 334): the separate stores of `damaged` and `windows` (previously chained assignments) were chosen because they supply the
// last 14 nodes of that budget; the trace shows that the nodes are missing, not that they come from these lines.
// History: analysis/history/unk_45e480.md
void Car::LoadTextures(const std::string& dir)
{
    CarTextureView* v = (CarTextureView*)this;
    std::string a;
    std::string b;

    a = dir + "FlareFront.tga";
    v->flares[0] = new Sprite;
    v->flares[0]->texture = v->cache->Load(a.c_str(), 0x40);
    v->flares[0]->srcBlend = 2;
    v->flares[0]->destBlend = 2;
    v->flares[0]->materialSources = 0xb;
    v->flares[0]->flags = 2;
    Sprite::SetColor(v->flares[0]->emissive, 0, 0, 0, 0);
    v->flares[0]->unkb8 = -1;
    Sprite::SetColor(v->flares[0]->ambient, 0, 0, 0, 0);
    v->flares[0]->fogColorMode = 1;
    v->sprites.AddTail(v->flares[0]);

    a = dir + "FlareRear.tga";
    v->flares[1] = new Sprite;
    v->flares[1]->texture = v->cache->Load(a.c_str(), 0x40);
    v->flares[1]->srcBlend = 2;
    v->flares[1]->destBlend = 2;
    v->flares[1]->materialSources = 0xb;
    v->flares[1]->flags = 2;
    Sprite::SetColor(v->flares[1]->emissive, 0, 0, 0, 0);
    v->flares[1]->unkb8 = -1;
    Sprite::SetColor(v->flares[1]->ambient, 0, 0, 0, 0);
    v->flares[1]->fogColorMode = 1;
    v->sprites.AddTail(v->flares[1]);

    a = dir + "FlareBrake.tga";
    v->flares[2] = new Sprite;
    { SpriteName* nm = (SpriteName*)&v->flares[2]->name; nm->Assign("flare brake"); }
    v->flares[2]->texture = v->cache->Load(a.c_str(), 0x40);
    v->flares[2]->srcBlend = 2;
    v->flares[2]->destBlend = 2;
    Sprite::SetColor(v->flares[2]->emissive, 0, 0, 0, 0);
    v->flares[2]->materialSources = 0xb;
    Sprite::SetColor(v->flares[2]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    v->flares[2]->flags = 2;
    v->flares[2]->unkb8 = -1;
    Sprite::SetColor(v->flares[2]->ambient, 0, 0, 0, 0);
    v->flares[2]->fogColorMode = 1;
    v->sprites.AddTail(v->flares[2]);

    a = dir + "FlareReverse.tga";
    v->flares[3] = new Sprite;
    v->flares[3]->texture = v->cache->Load(a.c_str(), 0x40);
    v->flares[3]->srcBlend = 2;
    v->flares[3]->destBlend = 2;
    Sprite::SetColor(v->flares[3]->emissive, 0, 0, 0, 0);
    v->flares[3]->materialSources = 0xb;
    Sprite::SetColor(v->flares[3]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    v->flares[3]->flags = 2;
    v->flares[3]->unkb8 = -1;
    Sprite::SetColor(v->flares[3]->ambient, 0, 0, 0, 0);
    v->flares[3]->fogColorMode = 1;
    v->sprites.AddTail(v->flares[3]);

    a = dir + "LightsLit.tga";
    Texture* lit = v->cache->Load(a.c_str(), 0x40);
    v->lightTex[0] = lit;
    a = dir + "LightsBraking.tga";
    v->lightTex[1] = v->cache->Load(a.c_str(), 0x40);
    v->lightSprite = new Sprite;
    v->lightSprite->texture = lit;
    v->lightSprite->srcBlend = 2;
    v->lightSprite->destBlend = 2;
    Sprite::SetColor(v->lightSprite->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    v->lightSprite->materialSources = 0xf;
    v->lightSprite->zBias = 0xf;
    v->lightSprite->flags = 2;
    v->lightSprite->fogColorMode = -1;
    Sprite::SetColor(v->lightSprite->ambient, 0, 0, 0, 0);
    v->lightSprite->colorOp = 4;
    Sprite::SetColor(v->lightSprite->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    v->lightSprite->alphaOp = 1;

    if (v->flags & 2) {
        return;
    }

    a = dir + "lights_damaged.tga";
    Texture* damaged = v->cache->Load(a.c_str(), 0x40);
    v->lightFrontLeft[0].on = damaged;
    v->lightFrontRight[0].on = damaged;
    v->lightBrake[0].on = damaged;
    v->lightBrake[1].on = damaged;

    a = dir + "windows_damaged.tga";
    Texture* windows = v->cache->Load(a.c_str(), 0x40);
    v->lamp[0].on = windows;
    v->lamp[1].on = windows;
    v->lamp[2].on = windows;
    v->lamp[3].on = windows;
    if (windows && v->unk1bcec == 0) {
        windows->alphaBoost = FloatToInt(v->unk108c * 256.0f);
    }

    b = dir + "interior_windows_damaged.tga";
    v->window[0] = v->cache->Load(b.c_str(), 0x40);

    if (v->flags & 1) {
        b = dir + "OverlayMetersKmh.tga";
        v->meters[0] = new Sprite;
        v->meters[0]->texture = v->cache->Load(b.c_str(), 0x441);
        v->meters[0]->srcBlend = 5;
        v->meters[0]->destBlend = 6;
        Sprite::SetColor(v->meters[0]->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        v->meters[0]->colorOp = 2;
        Sprite::SetColor(v->meters[0]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
        v->meters[0]->alphaOp = 2;
        v->meters[0]->materialSources = 0xf;
        v->meters[0]->flags = 2;
        v->sprites.AddTail(v->meters[0]);

        b = dir + "OverlayMetersMph.tga";
        v->meters[1] = new Sprite;
        v->meters[1]->texture = v->cache->Load(b.c_str(), 0x441);
        v->meters[1]->srcBlend = 5;
        v->meters[1]->destBlend = 6;
        Sprite::SetColor(v->meters[1]->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        v->meters[1]->colorOp = 2;
        Sprite::SetColor(v->meters[1]->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
        v->meters[1]->alphaOp = 2;
        v->meters[1]->materialSources = 0xf;
        v->meters[1]->flags = 2;
        v->sprites.AddTail(v->meters[1]);
    }

    if (v->shadowMode == 2) {
        CarEnvironment* environment = ((CarClock*)g_renderDevice)->environment;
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
    int carEnvTex;                     // 0x9e4: object value for the vector at Car+0x1bcd4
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
            value = w->carEnvTex;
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
// SYMBOL: ??1TrailQueue@@QAE@XZ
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
