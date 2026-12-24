// Module 1 of 0x420490-0x4243af: body helpers, StageScreen screen helpers, STL stubs. Types: include/unk_420490.h.
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_420490.h"
#include "profile_names.h"
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"
// 2026-12-15 (iteration 199): ProfileNamesView moved to include/profile_names.h (it was duplicated in unk_420490.cpp and unk_43d770.cpp).
#include "unk_40c280.h"

extern float DAT_004e1348;
extern DWORD g_opaqueBlack;  // 0x50892c
extern int __cdecl atexit(void (__cdecl *callback)(void));

// FUNCTION: RALLYTROPHY 0x420490
void ScaleBody::SetScale(DWORD x, DWORD y, DWORD z)
{
    scale[0] = x;
    scale[1] = y;
    scale[2] = z;
    inv[0] = DAT_004e1348 / *(float*)&scale[0];
    inv[1] = DAT_004e1348 / *(float*)&scale[1];
    inv[2] = DAT_004e1348 / *(float*)&scale[2];
}

// FUNCTION: RALLYTROPHY 0x4205b0
void Fun_004205b0()
{
    g_opaqueBlack = 0xff000000;
}

// FUNCTION: RALLYTROPHY 0x4242a0
// The switch index/jump tables after the function are emitted by the compiler (the original has them too).
// History: analysis/history/unk_420490.md
int StageScreen::Fun_004242a0(int car)
{
    int available = 0;
    switch (car) {
    case 1: case 3: case 5: case 7: case 9: case 11:
    case 13: case 15: case 17: case 19: case 21:
        available = 1;
        break;
    }
    return available;
}

// Inline x87 cross helper (same shape as PlaceCross in unk_414fe0.cpp): pointer args land in ebp slots.
inline void CrossAsm(float* cresult, const float* ca, const float* cb)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

// FUNCTION: RALLYTROPHY 0x4204f0
// CrossAsm must take the result pointer first (inline params get slots in declaration order); returns ScenePoint
// by value.
// History: analysis/history/unk_420490.md
// 2026-12-19 (iteration 275): CarBody::PointVel, the velocity of a world point: angVel x (point - centre) (BodyAxis retired;
// previous lines `ScenePoint BodyAxis::PointVel(const ScenePoint& point)`, `rel -= pos;`, `float* o = &axis.x;`: commit 495f1c4).
// Callers: the contact code of CarBody (RespBody::Respond 0x41ef60), the wheels (0x46c2c0), the particles (0x47c460).
ScenePoint CarBody::PointVel(const ScenePoint& point)
{
    ScenePoint rel = point;
    rel -= centre;
    float* o = &angVel.x;
    ScenePoint r;
    CrossAsm(&r.x, &rel.x, o);
    return r;
}

void __cdecl Fun_004205d0();                // 0x4205d0: module static destructor

// FUNCTION: RALLYTROPHY 0x4205c0
void Fun_004205c0()
{
    atexit(Fun_004205d0);
}

// FUNCTION: RALLYTROPHY 0x4242f0
DWORD* PtrArray::At(int i)
{
    return first + i;
}

// FUNCTION: RALLYTROPHY 0x424300
Pair* Pair::Assign(const Pair* o)
{
    *this = *o;
    return this;
}

// FUNCTION: RALLYTROPHY 0x424320
DWORD* __stdcall Fun_00424320(DWORD* f, DWORD* l, DWORD* d)
{
    if (f != l) {
        do {
            if (d != 0) {
                *d = *f;
            }
            f++;
            d++;
        } while (f != l);
    }
    return d;
}

// FUNCTION: RALLYTROPHY 0x424350
void __stdcall Fun_00424350(DWORD* d, unsigned int n, DWORD* x)
{
    for (; n > 0; n--) {
        if (d != 0) {
            *d = *x;
        }
        d++;
    }
}

// FUNCTION: RALLYTROPHY 0x4205e0
StageScreen::StageScreen()
{
    carSel[0] = 0;
    carSel[1] = 0;
    entries = 0;
    count = 3;
    pairIndex = 1;
}

// FUNCTION: RALLYTROPHY 0x420710
// SYMBOL: ??_GStageScreen@@UAEPAXI@Z
typedef void Generated_420710();

// FUNCTION: RALLYTROPHY 0x420730
StageScreen::~StageScreen()
{
    Free();
}

// FUNCTION: RALLYTROPHY 0x421a80
StageEntry::StageEntry()
{
}

// FUNCTION: RALLYTROPHY 0x421b80
StageEntry::~StageEntry()
{
}

// FUNCTION: RALLYTROPHY 0x421d00
// A plain `delete holder` (holder destructor 0x4a86d0 out of line): a null h0 skips the whole entry.
// h1 is freed inside the `if (e->h0)` block; each holder member is read through e->, not cached.
// History: analysis/history/unk_420490.md
void StageScreen::Free()
{
    if (m_state == 0)
        return;
    for (int i = 0; i < count; i++) {
        StageEntry* e = &entries[i];
        if (e->h0 != 0) {
            // 2026-12-20 (iteration 278): the textures of the Sprites (previous lines `delete e->h0->a;` / `delete e->h0->b;` /
            // `delete e->h1->a;`: commit d3332be).
            delete e->h0->texture;
            delete e->h0->texture2;
            delete e->h0;
            delete e->h1->texture;
            delete e->h1;
        }
    }
    delete[] entries;
    // 2026-12-20 (iteration 278): Sprite::texture (previous line `delete carBookNo->a;`: commit d3332be).
    delete carBookNo->texture;
    delete carBookNo;
    carBookNo = 0;
    // 2026-12-20 (iteration 278): Sprite::texture (previous line `delete carNo->a;`: commit d3332be).
    delete carNo->texture;
    delete carNo;
    carNo = 0;
    m_state = 0;
    m_game = 0;
    DeleteItemRects();
}

// 2026-12-16 (iteration 248): DAT_005014e0 (int[]) comes from include/unk_43a390.h now; was declared DWORD[] on the line below.
extern DWORD g_unlockedCars, g_unlockedArcadeCars, g_intermediateCarMask, g_carMaskByDifficulty[];  // 0x5014cc, 0x5014d0, 0x5014d8, 0x5014d4
extern int g_arcadeMode, g_networkGame, g_gameMode, g_difficulty, g_availableCars;  // 0x501458, 0x501454, 0x501464, 0x50132c, 0x501320
extern char g_expertUnlocked;  // 0x5014c8
extern int g_carOrder[];  // 0x4f6150

// FUNCTION: RALLYTROPHY 0x421e30
// Shift loop is a counted `for (k = 0; k < car; k++)` so sel stays in edx; the head reads the globals directly.
// Head is an else-if chain with mode != 3 first.
// History: analysis/history/unk_420490.md
// 2026-12-16 (iteration 246): returns Layout()'s result (the original's tail is `call 0x421fa0; pop esi; pop ebp; ret 0xc`); was
// `void StageScreen::Start(DWORD mask, int a, int b)` with `unk238 = a; unk248 = b; Setup((MenuGame*)mask);` and a plain `Layout();` at the end.
int StageScreen::Start(MenuGame* game, int index, NetRace* race)
{
    player = index;
    net = race;
    Setup(game);
    int i = 0;
    DWORD sel = g_unlockedCars;
    if (g_arcadeMode != 0 && g_networkGame == 0) sel = g_unlockedArcadeCars;
    if (g_networkGame != 0) {
        sel &= g_availableCarMasks[g_availableCars];
    } else if (g_gameMode != 3) {
        sel &= g_carMaskByDifficulty[g_difficulty];
    } else if (!g_expertUnlocked) {
        sel &= g_intermediateCarMask;
    }
    carSel[1] = 0;
    if (0 < count) {
        int* p = g_carOrder;
        do {
            int car = *p;
            DWORD bit = 1;
            for (int k = 0; k < car; k++) bit *= 2;
            if ((sel & bit) != 0) {
                list[carSel[1]].car = car;
                list[carSel[1]].flag = 1;
                carSel[1]++;
            } else if (car == 0 || car == 2 || car == 4 || car == 6 || car == 8 || car == 10 || car == 12 ||
                       car == 14 || car == 16 || car == 18 || car == 20) {
                list[carSel[1]].car = car;
                list[carSel[1]].flag = 0;
                carSel[1]++;
            }
            i++;
            p++;
        } while (i < count);
    }
    if (carSel[0] >= carSel[1]) {
        carSel[0] = carSel[1] - 1;
    }
    return Layout();
}

extern const char* __cdecl GetText(int id);              // string-table lookup
extern char* __cdecl FUN_004c1902(int v, char* buf, int radix); // _itoa
extern const char* g_carInfoKeys[];  // 0x4f6078

// 2026-12-15 (iteration 225): CarTex retired: its ctor / Bind (0x4a8030 / 0x4a8350) are Texture::Texture / Texture::Upload (texture.h).
#if 0
struct CarTex {
    BYTE pad[0x68];
    CarTex(const char* name, int flags, int zero); // 0x4a8030
    void Bind(int dev);                            // 0x4a8350
};
#endif
// Four floats (a Sprite colour or rectangle) written through a float pointer: plain DWORD stores let VC6 hoist
// the next `new`'s size push above them.
static __forceinline void SetQuad4(DWORD* quad, float v)
{
    float* q = (float*)quad;
    q[0] = v;
    q[1] = v;
    q[2] = v;
    q[3] = v;
}
static inline void SetItem(UiItem* it)
{
    it->f[0x27 - 2] = 2;
    it->f[0x26 - 2] = 0xf;
    SetQuad4(&it->f[0x18 - 2], 1.0f);
    SetQuad4(&it->f[0x10 - 2], 1.0f);
    it->f[6 - 2] = 5;
    it->f[7 - 2] = 6;
    it->f[9 - 2] = 2;
}

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class StagePathText {
public:
    StagePathText(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    StagePathText(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        AssignGrow(s);
    }
    StagePathText(const StagePathText& o) : alloc(o.alloc)  // std::string copy ctor: the allocator comes from o
    {
        Tidy(false);
        AssignString(*(const std::string*)&o, 0, std::string::npos);
    }
    StagePathText(const char* s, int, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        AssignChars(s, strlen(s));
    }
    ~StagePathText() { Free(true); }
    unsigned char& Refcnt(const char* s) { return ((unsigned char*)s)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);             // 0x402700
    bool Grow(size_t n, bool trim);    // 0x402980
    void Eos(size_t n);               // 0x402960
    void Append(const char* s, size_t n); // 0x403ba0
    void AssignString(const std::string& s, size_t pos, size_t n)
    {
        ((std::string*)this)->assign(s, pos, n);
    }
    void AssignGrow(const char* s)
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignString(const StagePathText& s, size_t pos, size_t n);
    void AssignChars(const char* s, size_t n); // std::string::assign(const char*, n) 0x402a10
    void AppendCall(const char* s) { Append(s, strlen(s)); }
    void AppendStd(const char* s) { ((std::string*)this)->append(s); }
    void AppendInl(const char* s)
    {
        size_t n = strlen(s);
        if (std::string::npos - len <= n) std::_Xlen();
        if (0 < n) {
            size_t tot = n + len;
            if (Grow(tot, false)) {
                memcpy(ptr + len, s, n);
                Eos(tot);
            }
        }
    }
    void AppendCopy(const char* s)     // std::string::append(const char*) with traits copy (Weight unit)
    {
        size_t n = strlen(s);
        if (std::string::npos - len <= n) std::_Xlen();
        if (0 < n) {
            size_t tot = len + n;
            if (Grow(tot, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(tot);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    size_t len;
    size_t reserve;
};

// FUNCTION: RALLYTROPHY 0x420db0
// Every string is the real std::string (dir/path locals, entry fields via a std::string cast); VC6's own inline
// budget
// then gives the original's mix. The prologue loop is `int i = 0; if (i < n) { e = entries; do {...} while (e++,
// ++i < n); }`.
// History: analysis/history/unk_420490.md
void StageScreen::LoadCars()
{
    int n = count;
    entries = new StageEntry[n];
    for (int k = 0; k < n; k++) {
        entries[k].h0 = 0;
        entries[k].h1 = 0;
    }
    int i = 0;
    if (i < n) {
        StageEntry* e = entries;
        do {
            IniFile ini;
            ini.Open((const char*)&g_carInfoKeys, 0xb);
            char num[32]; // 32 again once e is stack-resident (the 2026-11-11 +4 padding compensated for e in a register)
            char buf[256];
            FUN_004c1902(i + 1, num, 10);
            std::string dir("data/cars/car_");
            dir += num;
            std::string path(dir);
            path += "/info.ini";
            ini.Load(path.c_str(), true, false, 0);
            path.c_str(); // fakematch: a second c_str() expansion (no code) gives the Weight append its `lea [n+len]` operand order

            // 2026-12-17 (iteration 262): StageEntry's strings are real std::string members (include/unk_420490.h), so the fields are
            // assigned directly; was the S(f) cast view `*(std::string*)&e->f` of the StrT / OutStr / FullStr stand-ins. Bytes
            // unchanged (all 22 functions of the file, StageEntry's constructor and destructor included). Old lines:
#if 0
#define S(f) (*(std::string*)&e->f)
            S(s0) = ini.GetStr("Name");
            S(s1) = ini.GetStr("FullName");
            FUN_004c1902(ini.Find("Year"), buf, 10);
            S(s2) = buf;
            FUN_004c1902(ini.Find("EngineCyl"), buf, 10);
            S(s3) = buf;
            S(s3) += GetText(0x6f);
            S(s3) += " ";
            FUN_004c1902(ini.Find("EngineCC"), buf, 10);
            S(s3) += buf;
            S(s3) += GetText(0x70);
            FUN_004c1902(ini.Find("Power"), buf, 10);
            S(s4) = buf;
            S(s4) += " ";
            S(s4) += GetText(0x14);
            if (ini.Find("Transmission") == 0) {
                S(s5) = GetText(0x6d);
            } else {
                S(s5) = GetText(0x6e);
            }
            FUN_004c1902(ini.Find("Length"), buf, 10);
            S(a) = buf;
            S(a) += " mm";
            FUN_004c1902(ini.Find("Width"), buf, 10);
            S(b) = buf;
            S(b) += " mm";
            FUN_004c1902(ini.Find("Height"), buf, 10);
            S(c) = buf;
            S(c) += " mm";
            FUN_004c1902(ini.Find("Weight"), buf, 10);
            S(d) = buf;
            S(d) += " Kg";
#undef S
#endif
            e->s0 = ini.GetStr("Name");
            e->s1 = ini.GetStr("FullName");
            FUN_004c1902(ini.Find("Year"), buf, 10);
            e->s2 = buf;
            FUN_004c1902(ini.Find("EngineCyl"), buf, 10);
            e->s3 = buf;
            e->s3 += GetText(0x6f);
            e->s3 += " ";
            FUN_004c1902(ini.Find("EngineCC"), buf, 10);
            e->s3 += buf;
            e->s3 += GetText(0x70);
            FUN_004c1902(ini.Find("Power"), buf, 10);
            e->s4 = buf;
            e->s4 += " ";
            e->s4 += GetText(0x14);
            if (ini.Find("Transmission") == 0) {
                e->s5 = GetText(0x6d);
            } else {
                e->s5 = GetText(0x6e);
            }
            FUN_004c1902(ini.Find("Length"), buf, 10);
            e->a = buf;
            e->a += " mm";
            FUN_004c1902(ini.Find("Width"), buf, 10);
            e->b = buf;
            e->b += " mm";
            FUN_004c1902(ini.Find("Height"), buf, 10);
            e->c = buf;
            e->c += " mm";
            FUN_004c1902(ini.Find("Weight"), buf, 10);
            e->d = buf;
            e->d += " Kg";
            // 2026-12-20 (iteration 278): built through the UiItem view of the Sprite: typed through the Sprite the function is 1 byte
            // off (the Weight append's lea operand order; analysis/history/unk_420490.md). Lead.
            UiItem* wire = new UiItem;
            // 2026-12-20 (iteration 278): the UiItem view of the Sprite (previous line `e->h0 = (Holder2*)wire;`: commit d3332be).
            e->h0 = (Sprite*)wire;
            { path = dir + "/InfoPhotoWire.tga";
            Texture* t0 = new Texture(path.c_str(), 0x841, 0);
            wire->tex[0] = (DWORD)t0;
            t0->Upload(g_renderDevice); }
            { path = dir + "/InfoPhotoFull.tga";
            Texture* t1 = new Texture(path.c_str(), 0x841, 0);
            wire->tex[1] = (DWORD)t1;
            t1->Upload(g_renderDevice); }
            SetQuad4(&wire->f[0x10 - 2], 1.0f);
            SetQuad4(&wire->f[0x18 - 2], 1.0f);
            SetQuad4(&wire->f[0x1c - 2], 0.0f);
            wire->f[0xe - 2] = 0x10;
            wire->f[0x27 - 2] = 2;
            wire->f[6 - 2] = 5;
            wire->f[7 - 2] = 6;
            wire->f[0x26 - 2] = 0xf;
            SetQuad4(&wire->f[0x14 - 2], 0.0f);
            UiItem* book = new UiItem;
            // 2026-12-20 (iteration 278): the UiItem view of the Sprite (previous line `e->h1 = (Holder1*)book;`: commit d3332be).
            e->h1 = (Sprite*)book;
            { path = dir + "/carbook.tga";
            Texture* t2 = new Texture(path.c_str(), 0x841, 0);
            book->tex[0] = (DWORD)t2;
            t2->Upload(g_renderDevice); }
            SetItem(book);
        } while (e++, ++i < n);
    }
    UiItem* n0;
    Texture* n0t;
    // 2026-12-20 (iteration 278): the UiItem view of the Sprite (previous line `carBookNo = (Holder1*)(n0 = new UiItem);`: commit d3332be).
    carBookNo = (Sprite*)(n0 = new UiItem);
    n0->tex[0] = (DWORD)(n0t = new Texture("data/menu/carbook_no.tga", 0x841, 0));
    n0t->Upload(g_renderDevice);
    SetItem(n0);
    UiItem* n1;
    Texture* n1t;
    // 2026-12-20 (iteration 278): the UiItem view of the Sprite (previous line `carNo = (Holder1*)(n1 = new UiItem);`: commit d3332be).
    carNo = (Sprite*)(n1 = new UiItem);
    n1->tex[0] = (DWORD)(n1t = new Texture("data/menu/car_no.tga", 0x841, 0));
    n1t->Upload(g_renderDevice);
    SetItem(n1);
}




// ---- StageScreen::RefreshUnits (0x423b90) and StageScreen::Layout (0x421fa0) ----

extern void __cdecl FUN_004c19bc();                          // _ftol on the value of the last ini lookup (guess)
extern DWORD (__stdcall* DAT_0059b2f8)();
extern Color g_menuUnavailableColor;  // 0x508c08
extern int g_playerCount;  // 0x501334
extern DWORD g_opaqueBlack;  // 0x50892c
extern void __cdecl FUN_00423670(StageScreen* s, short sel, StageEntry* e, float sy); // guess: argument meaning
extern void __cdecl FUN_004239c0(StageScreen* s, short sel, StageEntry* e, int sy);   // guess

static inline int Bal(int a) { return a; }
// One-line std::string helpers used by RefreshUnits for every unit string.
static inline void SetText(std::string& s, const char* text) { s = text; }
static inline void AddText(std::string& s, const char* text) { s += text; }
// FUNCTION: RALLYTROPHY 0x423b90
// All four units are plain real std::string code (no hand twins); one trailing ballast call expands _Eos in Height.
// Assign/append go through the two one-line helpers below with 1 ballast call (Bal(1) vs void E0() differ).
// History: analysis/history/unk_420490.md
void StageScreen::RefreshUnits()
{
    int i = 0;
    int n = count;
    if (n <= 0) return;
    StageEntry* list = entries;
    do {
        StageEntry* e = &list[i];
        char buf[32];
        char num[32];
        int v;
        IniFile ini;
        ini.Open((const char*)&g_carInfoKeys, 0xb);
        FUN_004c1902(i + 1, num, 10);                         // car number i + 1
        std::string dir("data/cars/car_");
        dir += num;
        std::string path(dir);
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);
        // 2026-12-17 (iteration 262): e->field is a real std::string (include/unk_420490.h); was the S(f) cast view. Old lines:
#if 0
#define S(f) (*(std::string*)&e->f)
#define UNIT(field, key, metric, imperial, K)                  \
        { v = ini.Find(key);                                  \
        if (DAT_00501300[0] != 0) v = (int)((float)v * K);    \
        FUN_004c1902(v, buf, 10);                             \
        SetText(S(field), buf);                               \
        if (DAT_00501300[0] != 0) { AddText(S(field), " "); AddText(S(field), GetText(imperial)); } \
        else AddText(S(field), GetText(metric)); }
        UNIT(a, "Length", 0x12, 0x13, 0.0393701f)
        UNIT(b, "Width", 0x12, 0x13, 0.0393701f)
        UNIT(c, "Height", 0x12, 0x13, 0.0393701f)
        UNIT(d, "Weight", 0x10, 0x11, 2.2046225f)
#undef UNIT
#undef S
#endif
#define UNIT(field, key, metric, imperial, K)                  \
        { v = ini.Find(key);                                  \
        if (g_playerProfile[0] != 0) v = (int)((float)v * K);    \
        FUN_004c1902(v, buf, 10);                             \
        SetText(e->field, buf);                               \
        if (g_playerProfile[0] != 0) { AddText(e->field, " "); AddText(e->field, GetText(imperial)); } \
        else AddText(e->field, GetText(metric)); }
        UNIT(a, "Length", 0x12, 0x13, 0.0393701f)
        UNIT(b, "Width", 0x12, 0x13, 0.0393701f)
        UNIT(c, "Height", 0x12, 0x13, 0.0393701f)
        UNIT(d, "Weight", 0x10, 0x11, 2.2046225f)
#undef UNIT
    } while (++i < n);
    Bal(1); // fakematch: inline-budget ballast (no code): without it _Eos also expands in the Height assign
}

extern float DAT_004e1480; // 25.0, added at run time to 575/798 in the original (not folded)
static const float K262 = 262.0f;
static const float K42 = 42.0f;
static const float K54 = 54.0f;
static const float K250 = 250.0f;
static const float K350 = 350.0f;
static const float K576 = 576.0f;
static const float K424 = 424.0f;
static const float K575 = 575.0f;
static const float K798 = 798.0f;
static const float K450 = 450.0f;
static const float K48 = 48.0f;
static const float K25 = 25.0f;
static const float K15 = 15.0f;
static const float K610 = 610.0f;
static const float K230 = 230.0f;
static const float K130 = 130.0f;
static const float KTitleX = 54.0f;  // title position; the original has a second 54.0f pool entry for it (0x4e144c)
static const float KTitleY = 142.0f;
// FUNCTION: RALLYTROPHY 0x421fa0
// Matches because: the `one` stores sit in both arms of the colour select (cross-jumped back into one tail, so VC6
// cannot hoist them out of the row loop), the colour stores come before the ia/ib float reads, and both row loops
// share the r4 counter (its counts lead the delta slot, so y/sx/sa take the original's frame slots).
// History: analysis/history/unk_420490.md
int StageScreen::Layout()
{
    float x;
    int exitFlag = 0;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int done = 0;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text2 = m_game->rankText;
    WrappedGlyphFont* text = m_game->smallText;
    RefreshUnits();
    unk244 = DAT_0059b2f8();
    int first = 1;
    int avail0 = Fun_004242a0(list[carSel[0]].car);
    int avail = list[carSel[0]].flag;
    RenderDevice* wait = 0;
    while (PumpMessages((int)wait) && !exitFlag && !done) {
        if (net) {   // 2026-12-16 (iteration 246): was `if (unk248) { ((NetRace*)unk248)->ServiceNetwork(); }`
            net->ServiceNetwork();
        }
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            for (int i = 0; i < 4; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                    m_selected = i;
                }
            }
        }
        if (!g_renderDevice->m_active) {
            wait = g_renderDevice;
            continue;
        }
        wait = 0;
        if (g_keyPressed[VK_RETURN]) {
                        if (m_selected == 2) {
                if (avail) {
                    m_game->Play(1);
                    done = 1;
                    continue;
                }
                m_game->Play(3);
            }
            if (m_selected == 3) {
                exitFlag = 1;
                continue;
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            exitFlag = 1;
            continue;
        }
        int dir = 0;
        if (g_keyPressed[VK_DOWN]) {
            dir = 1;
        }
        if (g_keyPressed[VK_UP]) {
            dir--;
        }
        if (dir != 0) {
            m_selected += dir;
            int sel = m_selected;
            m_game->Play(0);
            if (sel < 0) {
                m_selected = 0;
            } else if (sel >= 4) {
                m_selected = 3;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x + (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y + (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            Vec2 p((float)cx * sx, (float)cy * sy);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            g_mouseInput->SetPosition(&p);
        }
        int delta = 0;
        if (g_keyPressed[VK_LEFT]) {
            delta = -1;
        }
        if (g_keyPressed[VK_RIGHT]) {
            delta++;
        }
        if (g_leftButtonPressed) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                delta++;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[7]->Contains(*g_mouseInput->GetPosition())) {
                delta++;
            }
            if (m_selected == 2) {
                if (avail) {
                    m_game->Play(1);
                    done = 1;
                    continue;
                }
                m_game->Play(3);
            }
            if (m_selected == 3) {
                exitFlag = 1;
                continue;
            }
        }
        if (delta != 0) {
            switch (m_selected) {
            case 0: {
                int cnt = carSel[1];
                if (delta + carSel[0] < cnt && delta + carSel[0] >= 0) {
                    unk244 = DAT_0059b2f8();
                }
                AdjustValue(&carSel[0], delta, 0, cnt - 1);
                avail0 = Fun_004242a0(list[carSel[0]].car);
                avail = list[carSel[0]].flag;
                break;
            }
            case 1:
                if (avail) {
                    AdjustValue(&pairIndex, delta, 0, 1);
                } else {
                    m_game->Play(3);
                }
                break;
            }
        }
        for (int i = 0; i < 4; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->vf38(0);
            m_game->Update();
            m_game->DrawVideo(0);
            text->scaleX = g_screenScaleX + g_screenScaleX;
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleY = g_screenScaleY + g_screenScaleY;
            text->Print(g_renderDevice, KTitleX * g_screenScaleX, KTitleY * g_screenScaleY, GetText(0x65), 0, 1.0f, 1.0f);
            StageEntry* entry = &entries[list[carSel[0]].car];
            text->SetScale(g_screenScaleX, g_screenScaleY);
            DrawPhoto(entry, avail);
            DrawBook(entry, avail);
            float y = K262 * sy;
            // fakematch: one counter shared by both row loops (the second loop reuses r4 only for its frame slot)
            int r4;
            for (r4 = 0; r4 < 4; r4++) {
                x = K54 * sx;
                bool selected = (m_selected == r4);
                Color rc;
                Vec2 one;
                // fakematch: the (1, 1) stores are written in both arms so VC6 does not hoist them out of the loop
                if (selected) {
                    rc = Color(g_menuSelectedColor);
                    one.x = 1.0f;
                    one.y = 1.0f;
                } else {
                    rc = Color(g_menuItemColor);
                    one.x = 1.0f;
                    one.y = 1.0f;
                }
                text->SetColorObj(rc);
                // 2026-12-17 (iteration 262): measured `std::string s;` with `s += "/"; s += buf;`: Layout 4100 B / 2614 differing (the
                // real constructor's _Tidy and the appends' _Eos expand inline; the original calls both), so the stand-in view stays.
                StagePathText s0; std::string& s = *(std::string*)&s0;
                switch (r4) {
                case 0: {
                    text->Print(g_renderDevice, x, y, strB.ptr ? strB.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                    x = K350 * sx;
                    char buf[32];
                    FUN_004c1902(carSel[0] + 1, buf, 10);
                    s.assign(buf);
                    s0.AppendCopy("/");
                    int cnt = carSel[1];
                    FUN_004c1902(cnt, buf, 10);
                    s0.AppendCopy(buf);
                    DrawSelector(text, &s, x, y, K130 * sx, selected, carSel[0], 0, cnt - 1);
                    break;
                }
                case 1: {
                    if (!avail) {
                        text->SetColorObj(Color(g_menuUnavailableColor.value));
                    }
                    text->Print(g_renderDevice, x, y, strC.ptr ? strC.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                    float xa = K250 * sx;
                    if (!avail) {
                        DrawSpinner(text, &pair[pairIndex], xa, y, K230 * sx, 1, g_menuUnavailableColor, 0, 0, 0);
                    } else {
                        DrawSelector(text, &pair[pairIndex], xa, y, K230 * sx, selected, pairIndex, 0, 1);
                    }
                    break;
                }
                case 2:
                    if (!avail) {
                        text->SetColorObj(Color(g_menuUnavailableColor.value));
                    }
                    y = K42 * sy + y;
                    text->Print(g_renderDevice, x, y, strA.ptr ? strA.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                    if (!selected) text->SetColorObj(Color(g_menuItemColor)); else text->SetColorObj(Color(g_menuSelectedColor));
                    break;
                case 3:
                    y = K610 * sy;
                    x = K54 * sx;
                    text->Print(g_renderDevice, x, y, strD.ptr ? strD.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                    break;
                }
                y = K42 * sy + y;
            }
            text->SetColorObj(Color(g_opaqueBlack));
            text2->SetColorObj(Color(g_opaqueBlack));
            float ia = text->scaleX;
            float ib = text->scaleY;
            text->scaleX = ia * 0.85f;
            text->scaleY = ib * 0.85f;
            // 2026-12-17 (iteration 262): entry->s1 is a real std::string: c_str() (the same `ptr ? ptr : _Nullstr()` code). Old lines:
#if 0
            if (avail) {
                text->Print(DAT_0056b0ac, K576 * sx, K424 * sy, entry->s1.ptr ? entry->s1.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
            }
#endif
            if (avail) {
                text->Print(g_renderDevice, K576 * sx, K424 * sy, entry->s1.c_str(), 0, 1.0f, 1.0f);
            }
            if (avail0) {
                text->SetColor(ColorArg(0xff740000));
                text->Print(g_renderDevice, 760.0f * sx - text->GetWidth(GetText(0x71), 0) * 0.5f, 633.0f * sy,
                            GetText(0x71), 0, 1.0f, 1.0f);
            }
            y = K450 * sy;
            text->scaleX = ia;
            text->scaleY = ib;
            float sa = ia * 1.25f;
            float sb = ib * 1.25f;
            for (r4 = 0; r4 < 4; r4++) {
                // 2026-12-17 (iteration 262): the entry strings are real std::string members (the `(OutStr*)&entry->c` cast and the
                // `ptr ? ptr : NullStr::Get()` reads below became c_str()); bytes unchanged. Old lines:
#if 0
                StrT* v;
                OutStr* u;
#endif
                std::string* v;
                std::string* u;
                x = K575 * sx;
                text2->Print(g_renderDevice, x, y, names[r4].c_str(), 0, 1.0f, 1.0f);
                x = K798 * sx;
                text2->Print(g_renderDevice, x, y, names[4 + r4].c_str(), 0, 1.0f, 1.0f);
                switch (r4) {
                case 0: v = &entry->s2; u = &entry->a; break;
                case 1: v = &entry->s3; u = &entry->b; break;
#if 0 // 2026-12-17 (iteration 262): old line
                case 2: v = &entry->s4; u = (OutStr*)&entry->c; break;
#endif
                case 2: v = &entry->s4; u = &entry->c; break;
                case 3: v = &entry->s5; u = &entry->d; break;
                }
                text2->scaleX = sa;
                text2->scaleY = sb;
                float y2 = K15 * sy + y;
                x = (K25 + K575) * sx;
#if 0 // 2026-12-17 (iteration 262): old lines
                text2->Print(DAT_0056b0ac, x, y2, v->ptr ? v->ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                x = (K25 + K798) * sx;
                text2->Print(DAT_0056b0ac, x, y2, u->ptr ? u->ptr : NullStr::Get(), 0, 1.0f, 1.0f);
#endif
                text2->Print(g_renderDevice, x, y2, v->c_str(), 0, 1.0f, 1.0f);
                x = (K25 + K798) * sx;
                text2->Print(g_renderDevice, x, y2, u->c_str(), 0, 1.0f, 1.0f);
                y = K48 * sy + y;
                text2->scaleX = ia;
                text2->scaleY = ib;
            }
            if (g_playerCount > 1) {
                text->SetScale(g_screenScaleX * 0.75f, g_screenScaleY * 0.75f);
                text->SetColorObj(Color(0x99000000));
                text->Printf(g_renderDevice, g_screenScaleX * 58.0f, g_screenScaleY * 184.0f, "%s %i: %s", GetText(0x94),
                             player + 1, ((ProfileNamesView*)g_playerProfile)->name[player]); // 2026-12-16 (iteration 246): was unk238 (twice)
                text->SetScale(g_screenScaleX, g_screenScaleY);
            }
            g_game->DrawMenuFrame(1, 2, 0, 0, 1, -1.0f);
            g_game->DrawMenuFrame(4, 1, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DrawCursor(*g_mouseInput->GetPosition());
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int ret = 1;
    if (exitFlag || g_quitRequested) {
        ret = -1;
        m_game->Play(2);
    }
    return ret;
}






























// ---- 0x422fc0 / 0x423670 / 0x4239c0 ----
#include <string.h>
#include <vector>
#include <windows.h>
#include <mmsystem.h>
extern ConfigKey g_carMenuKeys[];   // carmenu.ini key table (16 keys) [0x4f60d0]
extern DWORD (__stdcall *DAT_0059b2f8)(void);
extern float DAT_004e1488, DAT_004e148c, DAT_004e1490, DAT_004e1494;  // photo/book quad top-left (the sizes 417/256/512 are literals)
extern float DAT_004e14a8, DAT_004e14a4, DAT_004e134c, DAT_004e13ac;

#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct C_Point {
    C_Point(const C_Point& other);     // 0x424300
    ~C_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class C_Rect {
public:
    C_Rect(C_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class C_String {
public:
    C_String(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~C_String() { Free(true); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
void __cdecl StageConstruct(int* p, const int& v); // 0x403140 (std::_Construct, out of line in the original)

// VC6 std::vector<int>::insert(iterator P, size_type M, const int& X) with the unreachable arms folded away.
struct LLVec : StageIntVec { unsigned int SizeCall(); }; // 0x414460 out of line
static __forceinline void StageInsert(LLVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        int* f0 = v->first;
        unsigned int n = v->Size() + (M < v->Size() ? v->Size() : M);
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = s;
        for (int* f = f0; f != P; ++f, ++q)
            StageConstruct(q, *f);
        StageConstruct(q, X);
        ++q;
        v->Ucopy(P, v->last, q);
        v->Destroy(v->first, v->last);
        StageFree(v->first);
        int* e = s + n;
        v->last = s + v->SizeCall() + M;
        v->end = e;
        v->first = s;
    } else if ((unsigned int)(v->last - P) < M) {
        v->Ucopy(P, v->last, P + M);
        v->Ufill(v->last, M - (v->last - P), &X);
        for (int* p = P; p != v->last; ++p)
            *p = X;
        v->last += M;
    } else {
        v->Ucopy(v->last - M, v->last, v->last);
        int* d = v->last;
        for (int* f = v->last - M; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + M; ++p)
            *p = X;
        v->last += M;
    }
}

#define C_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        m_items.push_back(rect); \
    } while (0)

// The vector view that matched the twin TrackSelectMenu::BuildRects 0x4451c0 (tools/twins.py): seven out-of-line
// push_back calls, the eighth expanded.
struct C_RectVector {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value); // 0x4bc680
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const; // 0x414460
    UIRect** Ucopy(UIRect* const* f, UIRect* const* l, UIRect** d); // 0x424320
    void Ufill(UIRect** d, unsigned int n, UIRect* const& value); // 0x424350
    void Destroy(UIRect** f, UIRect** l); // 0x403130
    static void Construct(UIRect** p, UIRect* const& value); // 0x403140
    UIRect** CopyInline(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            Construct(out, *from);
        return out;
    }
    void FillInline(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            Construct(out, value);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            FillInline(out, 1, value);
            Ucopy(pos, last, out + 1);
            Destroy(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + SizeCall() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            Ucopy(pos, last, pos + 1);
            Ufill(last, 1 - (last - pos), value);
            for (UIRect** from = pos; from != last; ++from)
                *from = value;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            for (from = pos; from != pos + 1; ++from)
                *from = value;
            last += 1;
        }
    }
};
#pragma comment(linker, "/alternatename:?Insert@C_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@C_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@C_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@C_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@C_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@C_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char C_RectVectorLayoutCheck[sizeof(C_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];
#define C_ADDR(rect, ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((C_RectVector*)&m_items)->PushBack(rect); \
    } while (0)
// FUNCTION: RALLYTROPHY 0x422fc0
// original: FUN_00422fc0. Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Same shape as its twin TrackSelectMenu::BuildRects 0x4451c0: PushBack for sites 1-7, PushBackExpanded for the
// 8th, three rect locals.
// History: analysis/history/unk_420490.md
void StageScreen::LoadLayout()
{
    Config config;
    UIRect* ra;
    UIRect* rb;
    UIRect* rc;
    config.Define(g_carMenuKeys, 0x10);
    C_String path("data/menu/carmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    C_ADDR(ra, "CarSelectionText_UpperLeft", "CarSelectionText_LowerRight");
    C_ADDR(ra, "TransmissionSelectionText_UpperLeft", "TransmissionSelectionText_LowerRight");
    C_ADDR(ra, "ContinueText_UpperLeft", "ContinueText_LowerRight");
    C_ADDR(ra, "BackText_UpperLeft", "BackText_LowerRight");
    C_ADDR(rb, "CarSelectionArrow1_UpperLeft", "CarSelectionArrow1_LowerRight");
    C_ADDR(rc, "CarSelectionArrow2_UpperLeft", "CarSelectionArrow2_LowerRight");
    C_ADDR(ra, "TransmissionSelectionArrow1_UpperLeft", "TransmissionSelectionArrow1_LowerRight");
    ra = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2("TransmissionSelectionArrow2_UpperLeft"), *(const HudPoint*)&config.GetVector2("TransmissionSelectionArrow2_LowerRight"));
    ((C_RectVector*)&m_items)->PushBackExpanded(ra);
}

// A colour built from four float channels (each converted to a byte), with an empty destructor.
struct FColor {
    BYTE c[4];
    // The original converts through inline fld/fistp, not __ftol.
    void Set(int i, float v)
    {
        int n;
        __asm {
            fld v
            fistp n
        }
        c[i] = (BYTE)n;
    }
    FColor(float cb, float cg, float cr, float ca) { Set(0, cb); Set(1, cg); Set(2, cr); Set(3, ca); }
    FColor(float f) { Set(0, 255.0f); Set(1, 255.0f); Set(2, 255.0f); Set(3, f * 255.0f); }
    FColor() { Set(0, 255.0f); Set(1, 255.0f); Set(2, 255.0f); Set(3, 255.0f); }
    ~FColor() {}
};

// FUNCTION: RALLYTROPHY 0x423670
// original: FUN_00423670 (thiscall, ret 8). Draws the car photo: the placeholder (+0x234) when flag is 0, else the
// Entry's wire photo (+0xa0) fades in over 800 ms starting 500 ms after the selection time stamp (+0x244).
// Each branch has its own FColor and quad; the time call must be the real timeGetTime import (nothrow, no EH state).
// Widths/heights are pooled float literals shared with unk_4303e0; a literal is loaded second (`left + 417.0f`).
// History: analysis/history/unk_420490.md
void StageScreen::DrawPhoto(StageEntry* e, int flag)
{
    Vec2 pos[4];
    Vec2 uv[4];
    int ic, id; float x, y, c, d;
    if (flag) {
        float fade = ((float)timeGetTime() - ((float)unk244 + DAT_004e14a8)) / DAT_004e14a4;
        if (fade > 1.0f) {
            fade = 1.0f;
        } else if (fade < DAT_004e134c) {
            fade = 0.0f;
        }
        FColor color(fade);
        // 2026-12-20 (iteration 278): h0 is a Sprite (previous line `DAT_0056b0ac->vf35((Sprite*)e->h0);`: commit d3332be).
        g_renderDevice->vf35(e->h0);
        pos[0].x = x = DAT_004e1488 * g_screenScaleX;
        pos[0].y = y = DAT_004e148c * g_screenScaleY;
        c = (DAT_004e1488 + 417.0f) * g_screenScaleX;
        ic = *(int*)&c;
        pos[1].x = c; *(int*)&pos[2].x = ic;
        pos[1].y = y;
        d = (DAT_004e148c + 256.0f) * g_screenScaleY;
        id = *(int*)&d;
        pos[2].y = d; *(int*)&pos[3].y = id;
        pos[3].x = x;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    } else {
        FColor color;
        // 2026-12-20 (iteration 278): carNo is a Sprite (previous line `DAT_0056b0ac->vf35((Sprite*)carNo);`: commit d3332be).
        g_renderDevice->vf35(carNo);
        pos[0].x = x = DAT_004e1488 * g_screenScaleX;
        pos[0].y = y = DAT_004e148c * g_screenScaleY;
        c = (DAT_004e1488 + 417.0f) * g_screenScaleX;
        ic = *(int*)&c;
        pos[1].x = c; *(int*)&pos[2].x = ic;
        pos[1].y = y;
        d = (DAT_004e148c + 256.0f) * g_screenScaleY;
        id = *(int*)&d;
        pos[2].y = d; *(int*)&pos[3].y = id;
        pos[3].x = x;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    }
}


// FUNCTION: RALLYTROPHY 0x4239c0
// The widths/heights are float literals (pooled constants shared with unk_4303e0); a literal loads second, so
// `left + 417.0f`.
// History: analysis/history/unk_420490.md
void StageScreen::DrawBook(StageEntry* e, int flag)
{
    Vec2 pos[4];
    Vec2 uv[4];
    FColor color;
    // 2026-12-20 (iteration 278): the RenderDevice (RaceDeviceSlots retired) (previous line `RaceDeviceSlots* dev = (RaceDeviceSlots*)DAT_0056b0ac;`: commit d3332be).
    RenderDevice* dev = g_renderDevice;
    // 2026-12-20 (iteration 278): RenderDevice::vf35 takes the Sprite (previous line `if (flag) dev->SetTexture(e->h1); else dev->SetTexture(carBookNo);`: commit d3332be).
    if (flag) dev->vf35(e->h1); else dev->vf35(carBookNo);
    float x, y;
    pos[0].x = x = DAT_004e1490 * g_screenScaleX;
    pos[0].y = y = DAT_004e1494 * g_screenScaleY;
    float c = (DAT_004e1490 + 512.0f) * g_screenScaleX;
    int ic = *(int*)&c;
    pos[1].x = c; *(int*)&pos[2].x = ic;
    pos[1].y = y;
    float d = (DAT_004e1494 + 256.0f) * g_screenScaleY;
    int id = *(int*)&d;
    pos[2].y = d; *(int*)&pos[3].y = id;
    pos[3].x = x;
    uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
    uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
}
