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
// 2026-12-04: exact once tools/objcmp.py accepted a pointer table followed by a byte index table. Before: body identical (35 bytes); match.py could not compare the 21-byte index table + 2-entry jump table that follow (not a pure pointer table)
// 2026-12-03 size-gap check: insdiff --norm shows all 35 body bytes identical; the 30-byte surplus is only the switch index/jump tables the compiler emits after the function (original has them too, outside its 35), so no source change can close it.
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
// 2026-12-03: exact once CrossAsm takes the result pointer first (inline params get slots in declaration order; the
// first one reuses the dead `point` arg slot [ebp+0xc]). Before: 163/163 with those two arg-slot stores swapped.
// 2026-12-03: returns ScenePoint by value (dtor class -> dead [ebp-8]=0 flag), rel = point; rel -= pos; 161/163 -> 163/163, 161 -> 4 bytes; ~25 variants of declaration/pointer-local order for the CrossAsm args did not swap the two arg-slot stores.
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
// Was: NONMATCHING, built 284 vs orig 298 bytes: original keeps a zero in ebp for every null compare/store (cmp reg,ebp) and the loop count on the stack; tried cached/uncached entries pointer, slot-pointer walk
// 2026-12-06 (rung 10): exact. The "redundant inner check" is the null check of a plain `delete holder` (the holder
// destructor 0x4a86d0 is out of line), and a null h0 skips the whole entry: h1 is freed inside the `if (e->h0)` block
// (the je targeted the loop increment). Each holder member is read through e->/the member, not cached.
// Old history:
// 2026-12-04: indexed for (i < count) loop with Holder2** s = &entries[i].h0 (s[0], s[1]) gives the zero in ebp + stack count: kept at 294 bytes / 170 differing (was 284 / 245). Left: the original keeps the redundant inner `h != 0` check (je after `h == 0` goes to the redundant check instead of straight to the Holder1 part). Delete-and-null helpers, `int zero`/`none` locals (constant-folded), extra zero stores, split/goto/h2 copies of the second `if (h != 0)` all left it at 170 bytes (check folded) or worse. An `s[0] != 0` re-read for the inner check reaches 298 bytes / 1 differing but is steering only (not kept); an inline FreeHolder(Holder2*/Holder2*&) helper also folds the check. ~45 compiles.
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
// Was: NONMATCHING (364/364, 36 differing).
// 2026-12-04 rung 10: exact. The shift loop is a counted `for (k = 0; k < car; k++)` (VC6 makes the down-counter, k=car only inside the guard, so sel stays in edx); the head reads the globals directly with an else-if chain (mode != 3 first).
// 2026-11-18: LEVER10 F8/F9/F10 (~30 compiles): inline d reads (head order g,sel,d then matches but 368 bytes), g==0?d=..:{d=..;test} head (363 bytes, head insns match, sel still ecx), m temp at join (spills sel, 374-384 bytes), goto/else-if forms: none beat 364 bytes/39.
// 365 vs 364 bytes, 230 differing bytes. Target assembly Evidence ev_a3f0f27b75ef6e88dbce2684f5a3cd4d41bc5620d3f3edfe7926bc80f165d91f
// loads 0x501458 before 0x5014cc and keeps the mask in edx; volatile sequencing, a register sel hint, and their combination
// did not improve it.
// Tried 2026-10-30 night: cached DAT_00501454 in a local, d==0-first branch order, flipped final compare (42->22); still differs: sel lands in ecx not edx (g loaded into edx, d hoisted above the g test) and the m-path and-tail is not shared; ~25 variants (volatile reads, ternary, load orders, m temp) did not move it.
// Tried 2026-10-31 re-pass: ~38 more variants (goto-structured head matching the original's g/d/common/dpath CFG, m-temp for the shared `and`, direct DAT reads, volatile sel/d/mask, re-reading *p in the loop to free eax for the list[n].flag index reload, bit<<=1/+=); all 22 insns or worse (goto forms 40+); head still differs by sel in ecx and the unshared and-tail, loop by edx vs eax reload.
// Tried 2026-11-16 (r32): goto/else-if CFG heads, t-local, direct DAT reads, inner-k scope, --k, <<=1, n-temp, reorder.py (exhausted, no change); none beat 22 insns/39 bytes. No string or push_back sites in this function, so those levers do not apply.
// 2026-12-03: reference local / pointer alias / nested-if head for sel: identical codegen (364/39), no change.
// 2026-12-04 (rung 6): ~33 compiles: no naked/asm predecessor exists (Free precedes, compiled); Start moved to file end: same 39; g,sel,d vs sel,g,d order, ternary, direct DAT reads, unsigned/!d, loop forms (for/while/<<1/1u<<k): no gain. Nested-if (no goto) form for the char test: 39 -> 36 bytes, 23 insns, 364 bytes. Left: head loads d/sel into edx/ecx not eax/edx, and-tail unshared.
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
// Was: NONMATCHING 3273/3273, 1 differing byte (Weight append `lea eax,[edi+esi]` vs orig `[esi+edi]`).
// StagePathText preserves the observed inline/out-of-line boundaries for the directory and info paths; other sites
// and the function's full frame/EH schedule still differ.
// Tried 2026-10-30 night: fixed itoa/Year/EngineCC/Load/0xd4+0x68 sizes, StagePathText assign/append, per-texture temp strings (412 insns differ); still differs: this/count regs (ebx/edi vs edi/esi), ctor-time EH state placement for dir/path, and the texture-name temp lifetimes.
// Tried 2026-11-01 re-pass: Bal(1) x1..8 at start, x1..30 at end, x1/x3 mid (17 variants): start/mid no change; end 10+ only drops 412->363 by suppressing inlines (built 2872 vs orig 3273 bytes, wrong direction); gap is whole-function regalloc (ebx=this/ebp=entry vs edi/esi), not budget.
// 2026-11-17: e declared up front and set as `e = entries;` just before the main loop (makes e stack-resident like the original; first loop untouched), num[32] (was 36), wire f[] chains split into ascending stores: 165 -> ~80 insns, 3250 -> 3265 bytes (orig 3273). Open: `push 0xd4` for the next new hoisted above the wire stores (InitWireF forceinline helper no help), e/temp slots 0x1c/0x18 vs 0x18/0x14, i=0 / new-pointer reg (ebp vs esi).
// 2026-12-04 (rung 9, ~330 compiles): 2333 -> 1 byte, size exact (3265 -> 3273). (1) Prologue: `int i = 0; if (i < n) { StageEntry* e = entries; do {...} while (e++, ++i < n); }` after the clearing loop (the original's `cmp n,esi` guard, i=0 rematerialised after new, e stored after the guard and kept on the stack beside the ebp IV); a for loop gives `test` + e merged or the new temp in ebp. (2) path as a real std::string copy of dir (StagePathText(const StagePathText&), allocator from dir as in RefreshUnits): byte temp slots now match. (3) Sprite colour quads written as floats (SetQuad4): VC6 hoists the next `new`'s `push 0xd4` above DWORD stores but not above float stores; SetItem order unk9c, unk98 before the quads. (4) Weight append with std::char_traits<char>::copy (AppendCopy, as LoadScreen::Init's PathText) fixes the ptr+len regs. Left: Weight append `lea eax,[edi+esi]` vs orig `[esi+edi]` (the RefreshUnits/global string-append lea; len+n/n+len, cached len, in-condition _N, npos-check forms, length() all unchanged; real std::string append breaks the size).
// 2026-12-04 (rung 10, ~1900 compiles for both functions): exact. Every string here is the real std::string (dir/path locals, entry fields through a std::string cast, `=`, `+=`, `dir + "lit"`): no hand twin. VC6's own inline budget then gives the original's mix by itself (assign(const char*, n) expanded with _Grow/_Eos calls, appends as append(s, n) calls except the last one (Weight) expanded, first two operator+ temporaries destroyed by a _Tidy call and the third inline). The unit strings are literals (" Kg", " mm", " ", "Name"; were DAT externs). The one residual byte (operand order of the expanded Weight append's `_Len + _M`) follows the number of c_str() expansions in the function: one more c_str() that emits no code flips it (any string, anywhere before the Weight statements). Not moved by: helper/derived-class wrappers at any site, ballast before the site, literal vs extern, local/reference spellings, append/assign spellings; any inline call AFTER the site changes which members expand (budget is spent from the end of the function backwards).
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
extern DWORD DAT_00508c08;
extern int DAT_00501334;
extern DWORD DAT_0050892c;
extern void __cdecl FUN_00423670(StageScreen* s, short sel, StageEntry* e, float sy); // guess: argument meaning
extern void __cdecl FUN_004239c0(StageScreen* s, short sel, StageEntry* e, int sy);   // guess

static inline int Bal(int a) { return a; }
// One-line std::string helpers used by RefreshUnits for every unit string.
static inline void SetText(std::string& s, const char* text) { s = text; }
static inline void AddText(std::string& s, const char* text) { s += text; }
// FUNCTION: RALLYTROPHY 0x423b90
// Was: NONMATCHING 1800/1800, 2 differing bytes (Weight assign _Eos `[eax+edx]` vs orig `[edx+eax]`, Weight " " append `lea [esi+edi]` vs `[edi+esi]`); inline std::string append/assign expansions were approximated with hand twins.
// Tried 2026-10-31: Load(path,1,0,0) was already right; dir/path as StagePathText, 2nd char buf[32], pointer loop, if/else per unit (tail-merged), Length/Width AppendCall + Height/Weight std append, float factors (228->132); still differs: local layout (orig order num,path,buf,ini,dir; ours num,buf,ini,path,dir, decl order has no effect) and Weight's inline-vs-call _Eos split.
// Tried 2026-11-01: the 8th push_back is the StageInsert template (out-of-line Ucopy/Destroy/SizeCall, StageConstruct for the inlined Ufill with M=1; helper above C_ADD) on a StageIntVec view of m_items: 62->31 insns; still differs: ours spills the first-loop cursor and keeps s in a different slot (ebx taken by end), end/last stores order; volatile-read ra, r=&vec and begin-reload idioms alone did not help.
// Tried 2026-11-01 re-pass: 16 more variants (all Append* combos per unit, num/buf order, e=entries+i, volatile count/entries, hoisted unit flag, v fp temp); none beat 132 insns; still differs: ebp/entries load placement in the prologue, EH-state stores (0x1/0x2) one call early, and inline _Eos/Append split in Height/Weight.
// 2026-11-15: Weight unit as std::string::assign(buf) (inline _Eos, was AssignGrow) + AppendInl for its first append (keeps the later appends' _Eos as calls): 49 -> 16 insns differ, 1799 -> 1800 bytes. Open: ebp/entries load before the n>0 test, lea [n+len] operand order at 3 append sites, [ptr+len] order in the Weight assign.
// 2026-11-18: entry strings through StageStr (class derived from the real std::string, Grow/Eos/Append out of line, raw len/ptr view; mirrors StagePathText): the AppendStd site after the merged FUN append flips to the original's [esi+edi] order (42 -> 41 bytes, size exact). Not flipped: Height DAT-append site (still [edi+esi]), Weight AppendInl (ours [esi+edi], orig [edi+esi]) and Weight assign eos ([eax+edx] vs [edx+eax]); a combined member (Height or Weight unit inside one inline member, also __forceinline) collapses the function (1488-1518 bytes); AppendInl with len/n order swapped or len cached: no change / +383 bytes; `if (n > 0) { e = entries; ...}` 1808 bytes.
// 2026-11-18 (sweep 480+ compiles): Height + Weight DAT sites both real append(s) (StageStr::AppendStd) with one trailing Bal(1): 41 -> 35 bytes, size exact (1800). hand AppendInl at either site 41; N=0 or N>=2 breaks size; Weight AppendInl hand + real Height also 41. Entries-after-guard forms (if(n>0) e=entries; ternary init; for-init; nested block) never size-exact (1790/1808, +N steps of 70-100 bytes). Open: ebp/entries load before test, Weight assign eos [eax+edx] vs [edx+eax], Weight DAT lea [esi+edi] vs orig [edi+esi].
// 2026-11-18 (iter 17, ~110 compiles): Weight assign already real; assign(buf,n)/stdcast same 35, assign(std::string)/assign(str,0,npos) 1677-1880 bytes, hand AssignGrow+inline Eos forms (ptr[len=n], ptr read first, len first) 1802-1803 bytes and flip other hunks; Weight DAT hand twins (AppendInl, len+n/n+len, cached len, cast twin StageTw, AppendCall) with Height real: 40-41 best (AI3 with cached len fixes the Weight lea but flips the Height lea [esi+edi] and adds a ecx/edx reload hunk); both hand 45-46; N=0..4 swept. No form beats 35. Prologue (C) untouched.
// 2026-12-04 (rung 7, ~20 compiles): the `*(StageStr*)&e->f` casts as members of a file-local StageEntryView (typed a..d after a 0x60 pad; per-iteration view pointer): 35 bytes, unchanged (not kept: it swaps one cast for a padded view). Whole-entry view pointer 36; StageStr as the real StageEntry members (header) breaks StageEntry::StageEntry (251 vs 247); c_str()/size() for the raw len/ptr view 1833 bytes (_Ptr/_Len are private).
// 2026-12-04 (rung 9, ~1300 compiles incl. 250 permute.py): 35 -> 2 bytes. Prologue: the original loads count before the guard and entries only after it, i.e. `int i = 0; int n = count; if (n <= 0) return; StageEntry* list = entries; do { StageEntry* e = &list[i]; ... } while (++i < n);` (a for loop over list[i] loads list before the test; the 1.00 build has the same code, its only change is Load's two extra arguments). path is a std::string copy of dir (allocator read from dir, not a default-argument temp: StagePathOut(const StagePathText&)), one `int v` shared by the four units (Weight's spill slot). Left: Weight assign eos `[eax+edx]` vs orig `[edx+eax]` and Weight DAT append `lea [esi+edi]` vs `[edi+esi]` (the same STL code gives the orig order at Height); not moved by +=/append/operator= spellings, std::string& locals, hand append/assign twins (cached len, len+n/n+len, 6-14 bytes), decl orders/positions, own vs shared v, dummy locals/temps, loop forms (do/for/goto/if-block), Bal(1) positions (only after the Weight block keeps the size), list[i].d or std::string casts at the Weight/Height sites. idiom.py: the original order also comes from `labels[i].text += ...` in the matched PlayerNameMenu ctor (real std::string member).
// 2026-12-04 (loop, iteration 27): LoadCars' traits-copy append (StageStr::AppendCopy, len+n and n+len) at the Weight DAT site: same 2 bytes, identical hunks; at both DAT sites: 1801 bytes, 389 differ.
// 2026-12-04 (rung 10): exact. All four units are the same real std::string code (dir/path real locals too): written plainly (`e->a = buf; e->a += ...`) VC6 already produces the original's progression by itself (Length/Width appends as append(s, n) calls, Height/Weight appends expanded, _Eos expanded only in the Weight assign); the hand twins (StageStr, StagePathText/StagePathOut) were hiding that and caused both residual bytes (a twin for dir/path or for Length/Width flips the Weight operand orders). Plain statements + 1 trailing ballast call expand _Eos in the Height assign too, + 2 in neither; routing assign/append through the two one-line helpers below (any unit, all units, or a derived-class wrapper) with 1 ballast call gives exactly the original. Ballast with an argument (Bal(1)) and without (void E0()) are not equivalent when there are two of them; c_str() discards, literal vs extern " ", `.assign/.append` vs `=`/`+=` make no difference here.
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
                Color rc(selected ? DAT_00508c0c : DAT_00508c04);
                Vec2 one(1.0f, 1.0f);
                text->SetColorObj(rc);
                StagePathText s0; std::string& s = *(std::string*)&s0;
                switch (r4) {
                case 0: {
                    text->Print(DAT_0056b0ac, x, y, strB.ptr ? strB.ptr : "", 0, 1.0f, 1.0f);
                    float xs = K350 * sx;
                    char buf[32];
                    FUN_004c1902(unk124[0] + 1, buf, 10);
                    s.assign(buf);
                    s0.AppendInl("/");
                    int cnt = unk124[1];
                    FUN_004c1902(cnt, buf, 10);
                    s0.AppendInl(buf);
                    DrawSelector(text, &s, xs, y, K130 * sx, selected, unk124[0], 0, cnt - 1);
                    break;
                }
                case 1: {
                    if (!avail) {
                        text->SetColorObj(Color(DAT_00508c08));
                    }
                    text->Print(DAT_0056b0ac, x, y, strC.ptr ? strC.ptr : "", 0, 1.0f, 1.0f);
                    float xa = K250 * sx;
                    if (!avail) {
                        Color c(DAT_00508c08);
                        DrawSpinner(text, &pair[unk22c], xa, y, K230 * sx, 1, c, 0, 0, 0);
                    } else {
                        DrawSelector(text, &pair[unk22c], xa, y, K230 * sx, selected, unk22c, 0, 1);
                    }
                    break;
                }
                case 2:
                    if (!avail) {
                        text->SetColorObj(Color(DAT_00508c08));
                    }
                    y = K42 * sy + y;
                    text->Print(DAT_0056b0ac, x, y, strA.ptr ? strA.ptr : "", 0, 1.0f, 1.0f);
                    text->SetColorObj(Color(selected ? DAT_00508c0c : DAT_00508c04));
                    break;
                case 3:
                    y = K610 * sy;
                    x = K54 * sx;
                    text->Print(DAT_0056b0ac, x, y, strD.ptr ? strD.ptr : "", 0, 1.0f, 1.0f);
                    break;
                }
                y = K42 * sy + y;
            }
            int ia = *(int*)&m_game->text->scaleX;
            m_game->text->SetColorObj(Color(DAT_0050892c));
            text2->SetColorObj(Color(DAT_0050892c));
            int ib = *(int*)&m_game->text->scaleY;
            m_game->text->scaleX = *(float*)&ia * 0.85f;
            m_game->text->scaleY = *(float*)&ib * 0.85f;
            if (avail) {
                m_game->text->Print(DAT_0056b0ac, K576 * sx, K424 * sy, entry->s1.ptr ? entry->s1.ptr : "", 0, 1.0f, 1.0f);
            }
            if (avail0) {
                m_game->text->SetColor(0xff740000);
                m_game->text->Print(DAT_0056b0ac, 760.0f * sx - m_game->text->GetWidth(FUN_00405380(0x71), 0) * 0.5f, 633.0f * sy,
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
                float y2 = 15.0f * sy + y;
                x = (K25 + K575) * sx;
                text2->Print(DAT_0056b0ac, x, y2, v->ptr ? v->ptr : "", 0, 1.0f, 1.0f);
                x = (K25 + K798) * sx;
                text2->Print(DAT_0056b0ac, x, y2, u->ptr ? u->ptr : "", 0, 1.0f, 1.0f);
                y = 48.0f * sy + y;
                *(int*)&text2->scaleX = ia;
                *(int*)&text2->scaleY = ib;
            }
            if (DAT_00501334 > 1) {
                m_game->text->scaleX = DAT_0056aea8 * 0.75f;
                m_game->text->scaleY = DAT_0056aeac * 0.75f;
                m_game->text->SetColorObj(Color(0x99000000));
                m_game->text->Printf(DAT_0056b0ac, DAT_0056aea8 * 58.0f, DAT_0056aeac * 184.0f, "%s %i: %s", FUN_00405380(0x94),
                             unk238 + 1, (char*)DAT_00501300 + 0x38 + unk238 * 30);
                m_game->text->SetScale(DAT_0056aea8, DAT_0056aeac);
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
    if (exitFlag || DAT_0057b9f4) {
        m_game->Play(2);
        return -1;
    }
    return 1;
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
// Matched 2026-11-20 with the vector view of its twin TrackSelectMenu::BuildRects 0x4451c0 (found by tools/twins.py):
// PushBack for sites 1-7, PushBackExpanded for the 8th, three rect locals. Earlier attempts kept below.
// 2026-11-18: F9/lever10 pass (~35 compiles, all 11 B / 1700 or worse): direct sv->end = s + n / &s[n] / n+s / s+=n / (int)n / n cached again / e named twice / (char*) arith / m_items.end path / store through (int**) alias: n still lands in ecx (31 B when no named e). End-first-then-last reorders 26..324 B.
// original: FUN_00422fc0. Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Tried 2026-10-30 night: three UIRect* locals (sites 5 and 6 use their own, as in the original) cut 158->62 insns; still differs: the 8th push_back is an inlined insert(end(),1,x) whose end() load is scheduled before the rect spill in the original, ours after (std::vector inline expansion; insert/end()/volatile/temp variants did not help).
// 2026-11-12: 8th site grow arm hand-expanded in the function body, end stored before last (62 -> 3 insns differ, 1700 bytes; only an eax/ecx swap around the end store remains).
// 2026-11-16 inline-budget pass: twin-class (declared-only insert) for every subset of sites 1-7 with a real 8th push_back: best 33 insns (m096), never < the hand-expanded 8th site (3 insns); the original expands Ucopy/Destroy out of line with no size() before new, a shape no R gives. end-store variants (&s[n], (int)n, cast store) keep 3.
// Tried 2026-10-31: one or two discarded Bal(1) at every statement position (no change at 5..19, worse 78/155 after the last site; only the 8th push_back inlines in both, so the count is already right); 8th site as block temp / push_back(ra = new) / own rb or rc local all worse (62 -> 70..84).
// 2026-11-16 inline-helper pass (18 variants): SetEnd/SetLast/SetFirst static inline helpers (void, returning, by-value-pointer, in every order) for the end/last/first stores: the end store still sinks past mov ecx,this (3 insns, unchanged); helpers that compute s+n inside or on last/first worsen to 4..45 insns.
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
// Was: NONMATCHING: bytes match, but the quad right/bottom sums load the wrong global first (built fld 14e4; fadd 1488 (and 14e0 vs 148c), original the reverse). 2026-12-04 rung 0: fixed the 56aea8/56aeac operand swaps (x*scale); sums: source order, temps, distribution, double casts, extern order do not change the operand order; local + += does (0 findings) but shifts the schedule of the second sum (DIFF: fmul before the lea/push), tried compound *=, hoisting, reusing one local.
// 2026-12-04 rung 10: exact, 0 reloccheck findings: the widths/heights (0x4e14e0 256.0, 0x4e14e4 417.0, 0x4e14e8 512.0) are float literals, pooled __real constants shared with unk_4303e0; a literal is loaded second, so `left + 417.0f`.
// original: FUN_00423670 (thiscall, ret 8). Draws the car photo: the placeholder (+0x234) when flag is 0, else the
// entry's wire photo (+0xa0) faded in over 800 ms starting 500 ms after the selection time stamp (+0x244).
// Each branch has its own FColor and quad, as in the original. The time call must be the real timeGetTime import
// (an extern "C" import is nothrow, so no EH state is stored for it).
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
// Was: NONMATCHING: bytes match, but the quad right/bottom sums load the wrong global first (built fld 14e8; fadd 1490 (and 14e0 vs 1494), original the reverse). 2026-12-04 rung 0: fixed the 56aea8/56aeac operand swaps (x*scale); sums: source order, temps, distribution, double casts, extern order do not change the operand order; local + += does (0 findings) but shifts the schedule of the second sum (DIFF: fmul before the lea/push), tried compound *=, hoisting, reusing one local.
// 2026-12-04 rung 10: exact, 0 reloccheck findings: the widths/heights (0x4e14e0 256.0, 0x4e14e4 417.0, 0x4e14e8 512.0) are float literals, pooled __real constants shared with unk_4303e0; a literal is loaded second, so `left + 417.0f`.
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
