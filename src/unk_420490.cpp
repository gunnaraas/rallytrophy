// Module 1 of 0x420490-0x4243af: body helpers, StageScreen screen helpers, STL stubs. Types: include/unk_420490.h.
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_420490.h"
#include "unk_40c280.h"

extern float DAT_004e1348;
extern DWORD DAT_0050892c;
extern int __cdecl FUN_004c0d01(void (__cdecl *callback)(void));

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
    DAT_0050892c = 0xff000000;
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
ScenePoint BodyAxis::PointVel(const ScenePoint& point)
{
    ScenePoint rel = point;
    rel -= pos;
    float* o = &axis.x;
    ScenePoint r;
    CrossAsm(&r.x, &rel.x, o);
    return r;
}

void __cdecl Fun_004205d0();                // 0x4205d0: module static destructor

// FUNCTION: RALLYTROPHY 0x4205c0
void Fun_004205c0()
{
    FUN_004c0d01(Fun_004205d0);
}

// FUNCTION: RALLYTROPHY 0x4242f0
DWORD* PtrArray::At(int i)
{
    return first + i;
}

// FUNCTION: RALLYTROPHY 0x424300
Pair* Pair::Assign(const Pair* o)
{
    a = o->a;
    b = o->b;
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
    unk124[0] = 0;
    unk124[1] = 0;
    entries = 0;
    count = 3;
    unk22c = 1;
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
            delete e->h0->a;
            delete e->h0->b;
            delete e->h0;
            delete e->h1->a;
            delete e->h1;
        }
    }
    delete[] entries;
    delete unk230->a;
    delete unk230;
    unk230 = 0;
    delete unk234->a;
    delete unk234;
    unk234 = 0;
    m_state = 0;
    m_game = 0;
    FUN_00438d00();
}

extern DWORD DAT_005014cc, DAT_005014d0, DAT_005014d8, DAT_005014d4[], DAT_005014e0[];
extern int DAT_00501458, DAT_00501454, DAT_00501464, DAT_0050132c, DAT_00501320;
extern char DAT_005014c8;
extern int DAT_004f6150[];

// FUNCTION: RALLYTROPHY 0x421e30
// Shift loop is a counted `for (k = 0; k < car; k++)` so sel stays in edx; the head reads the globals directly.
// Head is an else-if chain with mode != 3 first.
// History: analysis/history/unk_420490.md
void StageScreen::Start(DWORD mask, int a, int b)
{
    unk238 = a;
    unk248 = b;
    Setup((MenuGame*)mask);
    int i = 0;
    DWORD sel = DAT_005014cc;
    if (DAT_00501458 != 0 && DAT_00501454 == 0) sel = DAT_005014d0;
    if (DAT_00501454 != 0) {
        sel &= DAT_005014e0[DAT_00501320];
    } else if (DAT_00501464 != 3) {
        sel &= DAT_005014d4[DAT_0050132c];
    } else if (!DAT_005014c8) {
        sel &= DAT_005014d8;
    }
    unk124[1] = 0;
    if (0 < count) {
        int* p = DAT_004f6150;
        do {
            int car = *p;
            DWORD bit = 1;
            for (int k = 0; k < car; k++) bit *= 2;
            if ((sel & bit) != 0) {
                list[unk124[1]].car = car;
                list[unk124[1]].flag = 1;
                unk124[1]++;
            } else if (car == 0 || car == 2 || car == 4 || car == 6 || car == 8 || car == 10 || car == 12 ||
                       car == 14 || car == 16 || car == 18 || car == 20) {
                list[unk124[1]].car = car;
                list[unk124[1]].flag = 0;
                unk124[1]++;
            }
            i++;
            p++;
        } while (i < count);
    }
    if (unk124[0] >= unk124[1]) {
        unk124[0] = unk124[1] - 1;
    }
    Layout();
}

extern const char* __cdecl FUN_00405380(int id);              // string-table lookup
extern char* __cdecl FUN_004c1902(int v, char* buf, int radix); // _itoa
extern const char* PTR_DAT_004f6078[];

struct CarTex {
    BYTE pad[0x68];
    CarTex(const char* name, int flags, int zero); // 0x4a8030
    void Bind(int dev);                            // 0x4a8350
};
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
    const char* c_str() const { return ptr ? ptr : ""; }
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
            ini.Open((const char*)&PTR_DAT_004f6078, 0xb);
            char num[32]; // 32 again once e is stack-resident (the 2026-11-11 +4 padding compensated for e in a register)
            char buf[256];
            FUN_004c1902(i + 1, num, 10);
            std::string dir("data/cars/car_");
            dir += num;
            std::string path(dir);
            path += "/info.ini";
            ini.Load(path.c_str(), true, false, 0);
            path.c_str(); // fakematch: a second c_str() expansion (no code) gives the Weight append its `lea [n+len]` operand order

#define S(f) (*(std::string*)&e->f)
            S(s0) = ini.GetStr("Name");
            S(s1) = ini.GetStr("FullName");
            FUN_004c1902(ini.Find("Year"), buf, 10);
            S(s2) = buf;
            FUN_004c1902(ini.Find("EngineCyl"), buf, 10);
            S(s3) = buf;
            S(s3) += FUN_00405380(0x6f);
            S(s3) += " ";
            FUN_004c1902(ini.Find("EngineCC"), buf, 10);
            S(s3) += buf;
            S(s3) += FUN_00405380(0x70);
            FUN_004c1902(ini.Find("Power"), buf, 10);
            S(s4) = buf;
            S(s4) += " ";
            S(s4) += FUN_00405380(0x14);
            if (ini.Find("Transmission") == 0) {
                S(s5) = FUN_00405380(0x6d);
            } else {
                S(s5) = FUN_00405380(0x6e);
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
            UiItem* wire = new UiItem;
            e->h0 = (Holder2*)wire;
            { path = dir + "/InfoPhotoWire.tga";
            CarTex* t0 = new CarTex(path.c_str(), 0x841, 0);
            wire->tex[0] = (DWORD)t0;
            t0->Bind((int)DAT_0056b0ac); }
            { path = dir + "/InfoPhotoFull.tga";
            CarTex* t1 = new CarTex(path.c_str(), 0x841, 0);
            wire->tex[1] = (DWORD)t1;
            t1->Bind((int)DAT_0056b0ac); }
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
            e->h1 = (Holder1*)book;
            { path = dir + "/carbook.tga";
            CarTex* t2 = new CarTex(path.c_str(), 0x841, 0);
            book->tex[0] = (DWORD)t2;
            t2->Bind((int)DAT_0056b0ac); }
            SetItem(book);
        } while (e++, ++i < n);
    }
    UiItem* n0;
    CarTex* n0t;
    unk230 = (Holder1*)(n0 = new UiItem);
    n0->tex[0] = (DWORD)(n0t = new CarTex("data/menu/carbook_no.tga", 0x841, 0));
    n0t->Bind((int)DAT_0056b0ac);
    SetItem(n0);
    UiItem* n1;
    CarTex* n1t;
    unk234 = (Holder1*)(n1 = new UiItem);
    n1->tex[0] = (DWORD)(n1t = new CarTex("data/menu/car_no.tga", 0x841, 0));
    n1t->Bind((int)DAT_0056b0ac);
    SetItem(n1);
}




// ---- StageScreen::RefreshUnits (0x423b90) and StageScreen::Layout (0x421fa0) ----

extern void __cdecl FUN_004c19bc();                          // _ftol on the value of the last ini lookup (guess)
extern DWORD (__stdcall* DAT_0059b2f8)();
extern Color DAT_00508c08;
extern int DAT_00501334;
extern DWORD DAT_0050892c;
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
        ini.Open((const char*)&PTR_DAT_004f6078, 0xb);
        FUN_004c1902(i + 1, num, 10);                         // car number i + 1
        std::string dir("data/cars/car_");
        dir += num;
        std::string path(dir);
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);
#define S(f) (*(std::string*)&e->f)
#define UNIT(field, key, metric, imperial, K)                  \
        { v = ini.Find(key);                                  \
        if (DAT_00501300[0] != 0) v = (int)((float)v * K);    \
        FUN_004c1902(v, buf, 10);                             \
        SetText(S(field), buf);                               \
        if (DAT_00501300[0] != 0) { AddText(S(field), " "); AddText(S(field), FUN_00405380(imperial)); } \
        else AddText(S(field), FUN_00405380(metric)); }
        UNIT(a, "Length", 0x12, 0x13, 0.0393701f)
        UNIT(b, "Width", 0x12, 0x13, 0.0393701f)
        UNIT(c, "Height", 0x12, 0x13, 0.0393701f)
        UNIT(d, "Weight", 0x10, 0x11, 2.2046225f)
#undef UNIT
#undef S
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
// NONMATCHING: RALLYTROPHY 0x421fa0
// 2026-11-15 r16: row string as StagePathText (assign inline + AppendStd("/") + AppendInl(buf): out-of-line _Eos as original), SetScale after entry, Vec2 one before rc: 449 -> 418 insns, 4124 -> 4128 bytes (size now exact); open: frame 4 bytes larger (0xd0 vs 0xcc), EH state of rc 0xb vs 0xc (orig has one more state before the row loop), sa/sb/K-temps in k loop.
// 2026-11-13: StrT s0 (out-of-line ctor) for the row string, Fun_004242a0 as StageScreen member, direct m_selected in Enter/click blocks, int selected, per-slot K* static const floats (literal*sx/sy order), SetScale for the second scale pair: 573 -> 396 insns differ.
// 2026-11-13 round 2: text uses in the DAT_00501334 and avail0/scale blocks read m_game->text (lower weight: fixes the ebx/edi text vs m_items-lea swap), shared `float x` temp for tail Prints and row-loop 54*sx, named Color + Vec2(1,1) per row (EH states 11/12/13 as original), tail K576/K424/K450: try_variants 449 insns (hunks 77 -> 70, orig insns in hunks 137 -> 86, built 4124 vs 4128); open: row-loop float temps/selected byte, K48/K15, tail temps.
// 2026-11-12: every text->color = X as text->SetColorObj(Color(X)): 677 -> 578 insns differ (built 4272 -> 4036 bytes; orig 4128); SetScale(x, y) for the adjacent scale pairs is neutral (+-2 insns); notFirst/first-late/wait-first zero-register variants worse or neutral.
// Tried 2026-10-31: rewrote from the disassembly (local sx/sy, DrawPhoto/DrawBook(entry, avail), second text renderer at game+0x1390bc, per-iteration std::string, k-switch for the entry fields, avail0 colour/0x71 block) 842->683 insns; tried ~35 variants (decl order of scalars has no effect, bool/int selected, volatile/addressed first/avail0, m_game vs cached game, float vs int scale copies); still differs: original keeps 0 in esi/ebx as one shared constant register and the frame is 0xc bytes smaller (locals sx 0x1c, sy 0x28, y 0x18, x tmp 0x14), register allocation drifts the whole body.
// Tried 2026-11-01 re-pass: 11 more variants (shared zero for exitFlag/done/wait, zero arg to Print, first, done/text decl order, per-iteration std::string s, y/r4/sa/sb/ia/ib placement, sx/sy split decl); none below 683 insns differ (best equal to base; built 4320 vs orig 4128 bytes, frame 0xd8 vs 0xcc); still differs: whole-body regalloc drift (orig keeps 0 in esi, ours edi/ebx) and 0xc bytes extra frame, not within permuter range.
// 2026-12-06 (rung 10, ~85 compiles): 2408 -> ~1396 differing bytes, insn-diff lines 767 -> 359, but size 4128 -> 4156 (bool selected adds EH byte stores). Evidence-based changes: `m_selected += dir; int sel = m_selected;` (store before the copy); case 0 range test as `delta + unk124[0] < cnt && delta + unk124[0] >= 0` (whole case-0 block now identical); `bool selected` (orig stores a byte and masks `and edx,0xff`); Color rc then Vec2 one; case 0 reads unk124[0] in place (no `cur` local, orig CSEs it into a slot) with `float xs = K350 * sx` declared before the first FUN call; row string "/" via AppendInl (real AppendStd expands _Eos inline, orig calls it); case 1 `float xa = K250 * sx` as a named local before the avail test (K230*sx stays an argument; orig loads 230 twice, 250 once); case 3 re-computes `x = K54 * sx` after `y = K610 * sy` (orig reloads pool 0x4e145c there). Tried and worse: real std::string row string (2657), if/else colour select, ib/ia through `text->` (441 lines), int selected, Bal(1) after the appends, AppendStd for both appends (1319 bytes but 4152 and more lines). Open: ia/ib block wants `text` (edi) but hoists ib above stores, case 3 Print arg order (y loaded after the pushes), two extra EH byte-state stores, frame 0xd4 vs 0xcc, AppendInl len preload at the buf site.
// 2026-12-09 (rung 2, ~90 compiles): 4156 -> 4116 bytes (orig 4128), insdiff --norm 261 -> 115. Levers: `int ret = 1; if (...) { ret = -1; Play(2); } return ret;` (tail shape as original: eax=1 before the branch, esi=-1); `K15 * sy` / `K48 * sy` constants in the tail loop (the literals were hoisted out of the loop as 15*sy/48*sy, the original recomputes them per pass; this was the size gap); ia/ib block and the 0.75 scale block read the cached `text` (edi, as original) instead of m_game->text (the avail Print and 0x71 block stay on m_game->text: `text` there gives 422 lines). Tried, no gain: drop xs/xa named floats (+70/+28 lines), Vec2 one before/after rc/SetColorObj, if/else colour select in case 2 (457), literal K575/K798 Print args, float or DWORD ia/ib, ib read via other renderer. Open: case 1 spinner passes `Color c` (extra EH state 0xe, orig has none; `*(Color*)&DAT_00508c08` removes it: 103 lines but pun, size 4104), ib is read before the text2 colour store (orig after), row-loop head (rc/one stores, y/x slots 0x18/0x14 vs 0x14/0x10), frame 0xd4 vs 0xcc.
// 2026-12-09 (rung 3b, iteration 119, ~80 compiles): insdiff --norm 115 -> 46, size 4116 -> 4128 (exact). Kept: row-string appends via AppendCopy (the char_traits::copy form: whole two-append hunk identical), `Color rc; Vec2 one; rc = Color(...)` (default-then-override: state 0xc and rc store as original), case 2 tail as if (!selected) / else with one SetColorObj per arm (the original's duplicated store+jmp tails), DAT_00508c08 declared as a Color object so the spinner argument is passed without a temporary (no extra EH state 0xe; Color(DAT_00508c08.value) for SetColorObj), SetScale for the 0.75 pair (tail block identical). Open: `one` stores are hoisted above the colour select (orig: after the rc store), ia/ib are loaded into esi/ebx early (orig: edx then eax after the colour stores; volatile ia/ib and reordering the reads do not move them), avail Print wants `text` (edi) but `text` there flips text/zero registers (ranking: every text reference added flips edi/ebx; removing one elsewhere costs a load), case 3 Print arg order. Tried, no gain: x/xs/xa reuse of the shared x, r4/y/x declaration scope and order, if/else with Color temporaries, ternary of Color temporaries (+72 bytes), zero-store padding (exitFlag = 0; done = 0), SetScale pairs elsewhere to cut `text` references.
int StageScreen::Layout()
{
    float x;
    int exitFlag = 0;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    int done = 0;
    DAT_0056b0bc->ClearKeys();
    TextRenderer* text2 = *(TextRenderer**)((BYTE*)m_game + 0x1390bc);
    TextRenderer* text = m_game->text;
    RefreshUnits();
    unk244 = DAT_0059b2f8();
    int first = 1;
    int avail0 = Fun_004242a0(list[unk124[0]].car);
    int avail = list[unk124[0]].flag;
    RenderDevice* wait = 0;
    while (FUN_004b69f0((int)wait) && !exitFlag && !done) {
        if (unk248) {
            ((NetRace*)unk248)->ServiceNetwork();
        }
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            for (int i = 0; i < 4; i++) {
                if (m_items[i]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
                    m_selected = i;
                }
            }
        }
        if (!DAT_0056b0ac->m_active) {
            wait = DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (DAT_0057ba28[VK_RETURN]) {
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
        if (DAT_0057ba28[VK_ESCAPE]) {
            exitFlag = 1;
            continue;
        }
        int dir = 0;
        if (DAT_0057ba28[VK_DOWN]) {
            dir = 1;
        }
        if (DAT_0057ba28[VK_UP]) {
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
            ((MouseInput*)DAT_0056b0c0)->SetPosition(&p);
        }
        int delta = 0;
        if (DAT_0057ba28[VK_LEFT]) {
            delta = -1;
        }
        if (DAT_0057ba28[VK_RIGHT]) {
            delta++;
        }
        if (DAT_0057ba20) {
            if (m_items[4]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
                delta--;
            }
            if (m_items[5]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
                delta++;
            }
            if (m_items[6]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
                delta--;
            }
            if (m_items[7]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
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
                int cnt = unk124[1];
                if (delta + unk124[0] < cnt && delta + unk124[0] >= 0) {
                    unk244 = DAT_0059b2f8();
                }
                AdjustValue(&unk124[0], delta, 0, cnt - 1);
                avail0 = Fun_004242a0(list[unk124[0]].car);
                avail = list[unk124[0]].flag;
                break;
            }
            case 1:
                if (avail) {
                    AdjustValue(&unk22c, delta, 0, 1);
                } else {
                    m_game->Play(3);
                }
                break;
            }
        }
        for (int i = 0; i < 4; i++) {
            if (m_selected != i && m_items[i]->Contains(*((MouseInput*)DAT_0056b0c0)->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        if (DAT_0056b0ac->BeginScene()) {
            DAT_0056b0ac->vf38(0);
            m_game->Update();
            m_game->DrawVideo(0);
            text->scaleX = DAT_0056aea8 + DAT_0056aea8;
            text->SetColorObj(Color(DAT_00508bfc));
            text->scaleY = DAT_0056aeac + DAT_0056aeac;
            text->Print(DAT_0056b0ac, 54.0f * DAT_0056aea8, 142.0f * DAT_0056aeac, FUN_00405380(0x65), 0, 1.0f, 1.0f);
            StageEntry* entry = &entries[list[unk124[0]].car];
            text->SetScale(DAT_0056aea8, DAT_0056aeac);
            DrawPhoto(entry, avail);
            DrawBook(entry, avail);
            float y = K262 * sy;
            for (int r4 = 0; r4 < 4; r4++) {
                x = K54 * sx;
                bool selected = (m_selected == r4);
                Color rc;
                rc = Color(selected ? DAT_00508c0c : DAT_00508c04);
                Vec2 one(1.0f, 1.0f);
                text->SetColorObj(rc);
                StagePathText s0; std::string& s = *(std::string*)&s0;
                switch (r4) {
                case 0: {
                    text->Print(DAT_0056b0ac, x, y, strB.ptr ? strB.ptr : "", 0, 1.0f, 1.0f);
                    x = K350 * sx;
                    char buf[32];
                    FUN_004c1902(unk124[0] + 1, buf, 10);
                    s.assign(buf);
                    s0.AppendCopy("/");
                    int cnt = unk124[1];
                    FUN_004c1902(cnt, buf, 10);
                    s0.AppendCopy(buf);
                    DrawSelector(text, &s, x, y, K130 * sx, selected, unk124[0], 0, cnt - 1);
                    break;
                }
                case 1: {
                    if (!avail) {
                        text->SetColorObj(Color(DAT_00508c08.value));
                    }
                    text->Print(DAT_0056b0ac, x, y, strC.ptr ? strC.ptr : "", 0, 1.0f, 1.0f);
                    float xa = K250 * sx;
                    if (!avail) {
                        DrawSpinner(text, &pair[unk22c], xa, y, K230 * sx, 1, DAT_00508c08, 0, 0, 0);
                    } else {
                        DrawSelector(text, &pair[unk22c], xa, y, K230 * sx, selected, unk22c, 0, 1);
                    }
                    break;
                }
                case 2:
                    if (!avail) {
                        text->SetColorObj(Color(DAT_00508c08.value));
                    }
                    y = K42 * sy + y;
                    text->Print(DAT_0056b0ac, x, y, strA.ptr ? strA.ptr : "", 0, 1.0f, 1.0f);
                    if (!selected) text->SetColorObj(Color(DAT_00508c04)); else text->SetColorObj(Color(DAT_00508c0c));
                    break;
                case 3:
                    y = K610 * sy;
                    x = K54 * sx;
                    text->Print(DAT_0056b0ac, x, y, strD.ptr ? strD.ptr : "", 0, 1.0f, 1.0f);
                    break;
                }
                y = K42 * sy + y;
            }
            int ia = *(int*)&text->scaleX;
            text->SetColorObj(Color(DAT_0050892c));
            text2->SetColorObj(Color(DAT_0050892c));
            int ib = *(int*)&text->scaleY;
            text->scaleX = *(float*)&ia * 0.85f;
            text->scaleY = *(float*)&ib * 0.85f;
            if (avail) {
                m_game->text->Print(DAT_0056b0ac, K576 * sx, K424 * sy, entry->s1.ptr ? entry->s1.ptr : "", 0, 1.0f, 1.0f);
            }
            if (avail0) {
                text->SetColor(0xff740000);
                text->Print(DAT_0056b0ac, 760.0f * sx - text->GetWidth(FUN_00405380(0x71), 0) * 0.5f, 633.0f * sy,
                            FUN_00405380(0x71), 0, 1.0f, 1.0f);
            }
            y = K450 * sy;
            *(int*)&text->scaleX = ia;
            *(int*)&text->scaleY = ib;
            float sa = *(float*)&ia * 1.25f;
            float sb = *(float*)&ib * 1.25f;
            for (int k = 0; k < 4; k++) {
                StrT* v;
                OutStr* u;
                x = K575 * sx;
                text2->Print(DAT_0056b0ac, x, y, names[k].c_str(), 0, 1.0f, 1.0f);
                x = K798 * sx;
                text2->Print(DAT_0056b0ac, x, y, names[4 + k].c_str(), 0, 1.0f, 1.0f);
                switch (k) {
                case 0: v = &entry->s2; u = &entry->a; break;
                case 1: v = &entry->s3; u = &entry->b; break;
                case 2: v = &entry->s4; u = (OutStr*)&entry->c; break;
                case 3: v = &entry->s5; u = &entry->d; break;
                }
                text2->scaleX = sa;
                text2->scaleY = sb;
                float y2 = K15 * sy + y;
                x = (K25 + K575) * sx;
                text2->Print(DAT_0056b0ac, x, y2, v->ptr ? v->ptr : "", 0, 1.0f, 1.0f);
                x = (K25 + K798) * sx;
                text2->Print(DAT_0056b0ac, x, y2, u->ptr ? u->ptr : "", 0, 1.0f, 1.0f);
                y = K48 * sy + y;
                *(int*)&text2->scaleX = ia;
                *(int*)&text2->scaleY = ib;
            }
            if (DAT_00501334 > 1) {
                text->SetScale(DAT_0056aea8 * 0.75f, DAT_0056aeac * 0.75f);
                text->SetColorObj(Color(0x99000000));
                text->Printf(DAT_0056b0ac, DAT_0056aea8 * 58.0f, DAT_0056aeac * 184.0f, "%s %i: %s", FUN_00405380(0x94),
                             unk238 + 1, (char*)DAT_00501300 + 0x38 + unk238 * 30);
                text->SetScale(DAT_0056aea8, DAT_0056aeac);
            }
            ((MenuGame*)DAT_0056b0c8)->FUN_00435b60(1, 2, 0, 0, 1, -1.0f);
            ((MenuGame*)DAT_0056b0c8)->FUN_00435b60(4, 1, 0, 1, 1, -1.0f);
            DrawCursor(*((MouseInput*)DAT_0056b0c0)->GetPosition());
            DAT_0056b0ac->EndScene();
            DAT_0056b0ac->Present();
        }
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    int ret = 1;
    if (exitFlag || DAT_0057b9f4) {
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
extern ConfigKey DAT_004f60d0[];   // carmenu.ini key table (16 keys)
extern DWORD (__stdcall *DAT_0059b2f8)(void);
extern float DAT_004e1488, DAT_004e148c, DAT_004e1490, DAT_004e1494;  // photo/book quad top-left (the sizes 417/256/512 are literals)
extern float DAT_004e14a8, DAT_004e14a4, DAT_004e134c, DAT_004e13ac;

struct C_Point {
    C_Point(const C_Point& other);     // 0x424300
    ~C_Point() {}
    float x, y;
};
class C_Rect {
public:
    C_Rect(C_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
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
    const char* c_str() const { return ptr ? ptr : ""; }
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
        rect = (UIRect*)new C_Rect(*(const C_Point*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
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
        rect = (UIRect*)new C_Rect(*(const C_Point*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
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
    config.Define(DAT_004f60d0, 0x10);
    C_String path("data/menu/carmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    C_ADDR(ra, "CarSelectionText_UpperLeft", "CarSelectionText_LowerRight");
    C_ADDR(ra, "TransmissionSelectionText_UpperLeft", "TransmissionSelectionText_LowerRight");
    C_ADDR(ra, "ContinueText_UpperLeft", "ContinueText_LowerRight");
    C_ADDR(ra, "BackText_UpperLeft", "BackText_LowerRight");
    C_ADDR(rb, "CarSelectionArrow1_UpperLeft", "CarSelectionArrow1_LowerRight");
    C_ADDR(rc, "CarSelectionArrow2_UpperLeft", "CarSelectionArrow2_LowerRight");
    C_ADDR(ra, "TransmissionSelectionArrow1_UpperLeft", "TransmissionSelectionArrow1_LowerRight");
    ra = (UIRect*)new C_Rect(*(const C_Point*)&config.GetVector2("TransmissionSelectionArrow2_UpperLeft"), *(const HudPoint*)&config.GetVector2("TransmissionSelectionArrow2_LowerRight"));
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
        DAT_0056b0ac->vf35((Sprite*)e->h0);
        pos[0].x = x = DAT_004e1488 * DAT_0056aea8;
        pos[0].y = y = DAT_004e148c * DAT_0056aeac;
        c = (DAT_004e1488 + 417.0f) * DAT_0056aea8;
        ic = *(int*)&c;
        pos[1].x = c; *(int*)&pos[2].x = ic;
        pos[1].y = y;
        d = (DAT_004e148c + 256.0f) * DAT_0056aeac;
        id = *(int*)&d;
        pos[2].y = d; *(int*)&pos[3].y = id;
        pos[3].x = x;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    } else {
        FColor color;
        DAT_0056b0ac->vf35((Sprite*)unk234);
        pos[0].x = x = DAT_004e1488 * DAT_0056aea8;
        pos[0].y = y = DAT_004e148c * DAT_0056aeac;
        c = (DAT_004e1488 + 417.0f) * DAT_0056aea8;
        ic = *(int*)&c;
        pos[1].x = c; *(int*)&pos[2].x = ic;
        pos[1].y = y;
        d = (DAT_004e148c + 256.0f) * DAT_0056aeac;
        id = *(int*)&d;
        pos[2].y = d; *(int*)&pos[3].y = id;
        pos[3].x = x;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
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
    RaceDeviceSlots* dev = (RaceDeviceSlots*)DAT_0056b0ac;
    if (flag) dev->SetTexture(e->h1); else dev->SetTexture(unk230);
    float x, y;
    pos[0].x = x = DAT_004e1490 * DAT_0056aea8;
    pos[0].y = y = DAT_004e1494 * DAT_0056aeac;
    float c = (DAT_004e1490 + 512.0f) * DAT_0056aea8;
    int ic = *(int*)&c;
    pos[1].x = c; *(int*)&pos[2].x = ic;
    pos[1].y = y;
    float d = (DAT_004e1494 + 256.0f) * DAT_0056aeac;
    int id = *(int*)&d;
    pos[2].y = d; *(int*)&pos[3].y = id;
    pos[3].x = x;
    uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
    uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
    ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
}
