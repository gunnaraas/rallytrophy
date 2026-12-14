// 2026-12-14 (TU audit part 2): merged translation unit (0x409690..0x40c1xx): former unk_409690.cpp + unk_4097a0.cpp +
// unk_40a7b0.cpp + unk_40a850.cpp + unk_40b560.cpp. Evidence: the files interleave in address order (0x4097a0 inside
// 0x409690's range, 0x40a850 between the two pieces of 0x40a7b0), and the mutable objects are shared inside the range only:
// U40A850Pool::Shared 0x508298 (reserved by SceneXform::SceneXform 0x40a680, written/read by U40A850Prop::Fn 0x40a850), the
// dynamically initialised HudVec2 globals 0x5083d0/d4/d8/dc and the uv table 0x5082d0 (constructed by the _$E stubs
// 0x40b120..0x40b1c0, read by 0x40b46a and TrailQueue 0x40b5a3..0x40b7cb); the HUD globals are file-statics now (include/hud_layout.h
// lost its externs). The _$E<n> SYMBOL numbers of the stubs were renumbered to the merged compile's counter (same bytes);
// FillVideoTextures needs a forward declaration (defined at 0x40a560, used by Render at 0x40a0f0). Measured: 35/35 as before,
// U40A850Prop::Fn 2074 bytes / 1657 differing before and after; reloccheck 0 definite.
// 2026-12-04 readability: BinkVideoLayout (VidSlot union, slotCount, buffer) replaces F()/G() offset casts in ~BinkVideo, FillVideoTextures, Render.
// Refcounted-string holder dtors and Bink video helpers (0x409690-0x40a680).
#include <string>
#include "rallytrophy.h"
#include "unk_481390.h"
#include <vector>
#include "unk_409690.h"
#include "unk_40a850.h"
// BinkVideo constructor (0x4097a0): opens the video, picks a texture split for 320x240 / 512x384 and builds the surface.
#include <stdexcept>
#include "unk_4097a0.h"
// Small helpers 0x40a7b0-0x40b4e0 (owner sync, static float tables, slot release).
#include "unk_40a7b0.h"
#include "scene_object.h"
#include "hud_layout.h"
#include "unk_40a850_query.h"
// Prop-vs-cars physics step (0x40a850).
#include <windows.h>
#include "unk_40b560.h"
#define BK1 ((BinkFn1)DAT_0059b2f8)
#define BK2 ((BinkFn2)DAT_0059b2f8)
#define BK7 ((BinkFn7)DAT_0059b2f8)

void __fastcall FillVideoTextures(BinkVideo* v); // defined at 0x40a560, used by Render (0x40a0f0)

extern "C" {
__declspec(dllimport) int __stdcall BinkSetSoundTrack(int);
__declspec(dllimport) int __stdcall BinkSetIOSize(int);
__declspec(dllimport) void* __stdcall BinkOpen(const char*, int);
__declspec(dllimport) int __stdcall BinkSetVolume(void*, int);
__declspec(dllimport) int __stdcall BinkGetSummary(void*, void*);
}
extern int DAT_00501448;   // volume setting (0..100 scaled)
struct CStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    CStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    CStr(const char* s, int, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    ~CStr() {}
};
#pragma comment(linker, "/alternatename:?Grow@CStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@CStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
struct ErrStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Assign(const CStr& x, unsigned int pos, unsigned int n);
    ErrStr(const CStr& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~ErrStr();
};
#pragma comment(linker, "/alternatename:?Assign@ErrStr@@QAEXABUCStr@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")
class ColLogicError : public std::exception {
public:
    ColLogicError(const CStr& s) : std::exception(""), str(s) {}
    virtual ~ColLogicError();
    ErrStr str;
};
struct EmptyCall { void Run(); };   // folded empty function 0x48e660
#define F(T, o) (*(T*)((BYTE*)this + (o)))

struct USph { float x, y, z, r; USph() {} ~USph() {} };
struct UPod { float x, y, z; };
UPod* __cdecl FUN_0040b0c0(Vec3* a, UPod* out, float s); // original: Vec3::operator*(float) at 0x40b0c0 (cdecl-looking in pseudocode)
struct UV3 { float x, y, z; UPod Mul(float k) const; }; // Vec3::operator*(float) at 0x40b0c0, POD result

// Point times a 3x3 row-vector matrix (rows 0x10 apart) plus translation t, as hand-written x87 (inline assembler in the original).
inline void XformT(float* o, const float* p, const float* m, const float* t)
{
    __asm {
        mov ecx, p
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

inline void SetFi(float* f, int x, float y, int z) { *(int*)&f[0] = x; f[1] = y; *(int*)&f[2] = z; }

extern float DAT_004e13a4, DAT_004e13a8, DAT_004e13ac, DAT_004e13b0, DAT_004e1348, DAT_004e1354, DAT_004e1358, DAT_004e138c, DAT_004f2ffc;


static inline int TrailFloatToInt(float value)
{
    int result;
    __asm {
        fld value
        fistp result
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x409690
NamedHolder::~NamedHolder()
{
}

// FUNCTION: RALLYTROPHY 0x4096e0
// SYMBOL: ??_GNamedDerived@@UAEPAXI@Z
typedef void Generated_4096e0();

// FUNCTION: RALLYTROPHY 0x409700
// SYMBOL: ??_GNamedHolder@@UAEPAXI@Z
typedef void Generated_409700();

// FUNCTION: RALLYTROPHY 0x409720
// SYMBOL: ??1NamedDerived@@UAE@XZ
// Compiler-generated: no user dtor, so VC6 skips the derived vptr store.
NamedDerived* NewNamedDerived() { return new NamedDerived; } // forces the vtable/dtor emission

// FUNCTION: RALLYTROPHY 0x4097a0
BinkVideo::BinkVideo(const char* name, RenderDevice* device, int flags)
{
    F(int, 0xa8) = 0;
    F(int, 0xc) = 0;
    F(int, 0xa0) = 0;
    int bf = 0;
    if (flags == 0) {
        BinkSetSoundTrack(-1);
        bf = 0x4000;
    }
    BinkSetIOSize(0x400000);
    void* h = BinkOpen(name, bf | 0x1000000);
    F(void*, 0x9c) = h;
    if (h == 0) {
        throw ColLogicError(CStr("Cannot open video"));
    }
    if (flags != 0) {
        BinkSetVolume(h, (DAT_00501448 << 15) / 100);
    }
    BinkGetSummary(h, (BYTE*)this + 0x20);
    int width = F(int, 0x20);
    int height = F(int, 0x24);
    VidDevice* dev = *(VidDevice**)((BYTE*)device + 0x20);
    F(int, 4) = width;
    F(int, 8) = height;
    F(int, 0) = dev->PickFormat(4, 0);
    if (F(int, 0) != 4) {
        F(int, 0) = dev->PickFormat(2, 6);
    }
    if (width == 0x140 && height == 0xf0) {
        F(int, 0xc) = 2;
        Sprite* s0 = new Sprite;
        F(Sprite*, 0x10) = s0;
        F(Sprite*, 0x14) = new Sprite;
        VidImage* img = new VidImage(0x100, 0x100, F(int, 0));
        s0->texture = dev->MakeTextureFromImage(new Texture("AviLeft"), img, 0x15, 0);
        if (img) {
            img->~VidImage();
            operator delete(img);
        }
        img = new VidImage(0x40, 0x100, F(int, 0));
        F(Sprite*, 0x14)->texture = dev->MakeTextureFromImage(new Texture("AviRight"), img, 0x15, 0);
        if (img) {
            img->~VidImage();
            operator delete(img);
        }
    } else if (width == 0x200 && height == 0x180) {
        F(int, 0xc) = 4;
        Sprite* s0 = new Sprite;
        F(Sprite*, 0x10) = s0;
        F(Sprite*, 0x14) = new Sprite;
        F(Sprite*, 0x18) = new Sprite;
        F(Sprite*, 0x1c) = new Sprite;
        s0->texture = dev->MakeTexture(new Texture("avi0"), F(int, 0), 0x100, 0x100, 0x15);
        F(Sprite*, 0x14)->texture = dev->MakeTexture(new Texture("avi1"), F(int, 0), 0x100, 0x100, 0x15);
        F(Sprite*, 0x18)->texture = dev->MakeTexture(new Texture("avi2"), F(int, 0), 0x100, 0x80, 0x15);
        F(Sprite*, 0x1c)->texture = dev->MakeTexture(new Texture("avi3"), F(int, 0), 0x100, 0x80, 0x15);
    } else {
        throw ColLogicError(CStr("Unsupported video resolution", 0));
    }
    Texture* bt = new Texture("bink");
    F(Texture*, 0xa0) = bt;
    F(void*, 0xa0) = dev->MakeSurface(bt, F(int, 0), width, F(int, 0x24), 5);
    switch (F(int, 0)) {
    case 1: case 5: F(int, 0xa4) = 9; break;
    case 2: F(int, 0xa4) = 10; break;
    case 3: F(int, 0xa4) = 1; break;
    case 6: F(int, 0xa4) = 7; break;
    case 4: case 7: F(int, 0xa4) = 3; break;
    default: throw ColLogicError(CStr("Invalid video format", 0));
    }
    for (int i = 0; i < F(int, 0xc); i++) {
        BYTE* s = F(BYTE*, 0x10 + i * 4);
        *(int*)(s + 0x9c) = 0xe;
        *(int*)(s + 0x98) = 0xf;
        *(float*)(s + 0x60) = 1.0f;
        *(float*)(s + 0x64) = 1.0f;
        *(float*)(s + 0x68) = 1.0f;
        *(float*)(s + 0x6c) = 1.0f;
    }
    ((EmptyCall*)this)->Run();
}


typedef int (__stdcall *BinkFn1)(void*);
typedef int (__stdcall *BinkFn2)(void*, void*);
typedef int (__stdcall *BinkFn7)(void*, void*, int, int, int, int, int);
extern void* DAT_0059b2f8; // Bink import slot (all Bink calls go through it)

// FUNCTION: RALLYTROPHY 0x40a060
BinkVideo::~BinkVideo()
{
    BinkVideoLayout* self = (BinkVideoLayout*)this;
    int n = self->slotCount;
    if (n > 0) {
        VidSlot* pp = self->slots;
        int m = n;
        do {
            VidHolder* p = pp->holder;
            if (p != 0 && p->a != 0) {
                delete p->a;
                if (pp->holder != 0) {
                    p->BaseDtor();
                    operator delete(p);
                }
            }
            pp++;
            m--;
        } while (m != 0);
    }
    void* h = self->bink;
    if (h != 0) {
        BYTE summary[0x7c];
        BK2(h, summary);
        BK1(h);
        self->bink = 0;
    }
    delete (VidPoly*)self->surface;
    operator delete(self->buffer);
}

extern float DAT_004e1388; // 2/3
extern float DAT_004e138c; // 0.5
extern float DAT_004e1390; // 0.8


// FUNCTION: RALLYTROPHY 0x40a0f0
// Color (not a local struct) + DrawQuad by value puts -1 in edi; keep w*0.5f / h*0.6666667f as repeated CSE temps.
// History: analysis/history/unk_409690.md
void BinkVideo::Render(RenderDevice* device)
{
    float w = (float)DAT_0056b0ac->GetWidth();
    float h = (float)DAT_0056b0ac->GetHeight();
    HudPoint pos[4];
    HudPoint uv[4];
    Color color(0xffffffff);
    BinkVideoLayout* self = (BinkVideoLayout*)this;
    int width = self->width;
    if (width == 0x140) {
        float x = w * 0.8f;
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = 0;
        pos[1].x = pos[2].x = x;
        pos[2].y = pos[3].y = h;
        uv[0].x = uv[3].x = 0;
        uv[0].y = uv[1].y = 0;
        uv[1].x = uv[2].x = 1.0f;
        uv[2].y = uv[3].y = 0.9375f;
        DAT_0056b0ac->vf35(self->slots[0].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        DAT_0056b0ac->vf35(self->slots[1].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    } else if (width == 0x200) {
        if ((*self->slots[0].tex)->dirty == 0) {
            FillVideoTextures(this);
        }
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = 0;
        pos[1].x = pos[2].x = w * 0.5f;
        uv[0].x = uv[3].x = 0;
        uv[0].y = uv[1].y = 0;
        uv[1].x = uv[2].x = 1.0f;
        uv[2].y = uv[3].y = 1.0f;
        pos[2].y = pos[3].y = h * 0.6666667f;
        DAT_0056b0ac->vf35(self->slots[0].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        DAT_0056b0ac->vf35(self->slots[1].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = h * 0.6666667f;
        pos[1].x = pos[2].x = w * 0.5f;
        pos[2].y = pos[3].y = h;
        DAT_0056b0ac->vf35(self->slots[2].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        DAT_0056b0ac->vf35(self->slots[3].sprite);
        ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x40a4a0
// Advances the video: returns 1 when a new frame was copied to the surface, -1 on the last frame, 0 when not ready.
// Every Bink call goes through the one patched import slot, so the API behind each BK1 call (wait / do frame / next
// frame) is only known from the order.
int BinkVideo::Update()
{
    BinkVideoLayout* self = (BinkVideoLayout*)this;
    BinkHandle* bink = self->bink;
    int result = 0;
    BK1(bink);
    if (BK1(bink) == 0) {
        result = 1;
        BK1(bink);
        if (bink->frameNum == bink->frames - 1)
            result = -1;
        VidSurface* surface = self->surface;
        VidSurface::Lock_t* lock = surface->Lock();
        int failed = BK7(bink, lock->bits, lock->pitch, lock->width, 0, 0, self->copyFlags);
        surface->Unlock();
        BK1(bink);
        if (failed == 0) {
            if (self->width == 0x140)
                ((VidEmpty*)this)->Empty();
            else
                FillVideoTextures(this);
        } else if (result != -1)
            return 0;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x40a560
void __fastcall FillVideoTextures(BinkVideo* v)
{
    BinkVideoLayout* self = (BinkVideoLayout*)v;
    void* h = self->bink;
    BK1(h);
    VidTex* first = *self->slots[0].tex;
    void* src = self->surface;
    first->CopyFrom(src, 0, 0);
    first->dirty = 1;
    BK1(h);
    (*self->slots[1].tex)->CopyFrom(src, 0x100, 0);
    first->dirty = 1;
    BK1(h);
    (*self->slots[2].tex)->CopyFrom(src, 0, 0x100);
    first->dirty = 1;
    BK1(h);
    (*self->slots[3].tex)->CopyFrom(src, 0x100, 0x100);
    first->dirty = 1;
}

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19
void Anchor40a640();

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22
void Anchor40a650();


// Shared free list (vector at +0), reserved to 0x200 entries on first use; ctor 0x40b0f0.
// Compiler-generated $E initialiser, atexit registration and guarded destructor.
U40A850Query U40A850Pool::Shared;

// Inline free helpers pin their stores at source position (a flat store sinks below the EH-state store).
static inline void SetX0(XformVec& v) { v.v[0] = 0; }
static inline void SetZY(XformVec& v) { v.v[2] = 0; v.v[1] = 0; }
static inline void Diag(XformMat& m) { m.m[0][0] = m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f; }
static inline void Rest(XformMat& m)
{
    m.m[0][3] = 0; m.m[0][2] = 0; m.m[0][1] = 0;
    m.m[1][3] = 0; m.m[1][2] = 0; m.m[1][0] = 0;
    m.m[2][3] = 0; m.m[2][1] = 0; m.m[2][0] = 0;
    m.m[3][2] = 0; m.m[3][1] = 0; m.m[3][0] = 0;
}

// FUNCTION: RALLYTROPHY 0x40a680
SceneXform::SceneXform()
{
    SetX0(pos);
    Diag(m);
    SetZY(pos);
    unk50 = 0;
    Rest(m);
    unk4c = 0;
    U40A850Pool::Shared.v.reserve(0x200);
}


// FUNCTION: RALLYTROPHY 0x40a7b0
U40A7B0Owner::~U40A7B0Owner()
{
    if (m_target) delete m_target;
}

// FUNCTION: RALLYTROPHY 0x40a7f0
// Position copy is an inline Vec3 operator= (x, y, z stores) and the matrix copy is an element loop over m[16].
// History: analysis/history/unk_40a7b0.md
void U40A7B0Owner::Sync()
{
    m_target->pos = pos;
    for (int i = 0; i < 16; i++) m_target->mat.m[i] = mat.m[i];
    m_target->Refresh();
    m_54 = 0;
    m_60 = 0;
    m_64 = 0;
}

// FUNCTION: RALLYTROPHY 0x40a830
void U40A7B0Owner::Set58(int a, int b)
{
    m_58 = a;
    m_5c = b;
}

// NONMATCHING: RALLYTROPHY 0x40a850
// reason: Xform+translation x87 block (mn corner) is now inline asm like the original and the ebp frame matches; remaining: original keeps this/list in stack locals (ebp-0x44/-0x54) with different register allocation and FPU scheduling (1970 vs 2098 bytes, 1692 differing).
// Tried 2026-10-31: ~25 variants; in-place Vec3 copy-then-modify (lo/hi/ax/ay/az as the original's int copies), volatile this/list spill slots, l->items[i]->state re-read, car-first decl order took 417->405 insns; still differs: original keeps i/hit in stack slots with this=esi/list=edi, and slot order of lo/hi/ax/ay/az/v0/w0 plus FPU scheduling.
// Tried 2026-11-01 re-pass: fixed four float-sum associations to the original's fadd order (distance x2+z2+y2, sphere radius x2+z2+y2, velocity and angular delta sums z+y+x; products already read the right fields); 12 more variants (volatile this/list, decl orders, per-axis deltas, it->state) best 405->400; still differs: original frame 0xc4 vs ours 0xbc, this/list/i/hit spilled to slots, and FPU scheduling.
// Pass 2026-11-13: 239 -> 222 insns differ (2040 -> 2088 vs 2098 bytes): ax group as hoisted sum (t = mn+ax, then pick mn/mx), m declared right after bx, m2 as z2+y2+x2 with m2 > 0.1f, SetFi int-copy store for force += g, b copied per component between vel reads; open: ay/az groups (original hoists fld ay before the sign test), list/this single spill store (ours has an extra), FUN_004ad1d0 arg-1 spill, ang load register order.
// Rung 10 2026-12-06: `float* propBox = (float*)a->box + 1;` before the FUN_004ad1d0 call (original computes the first box pointer ahead and
// spills it) 1475 -> 1472. Ruled out (all worse, 1630-1710): dropping the volatile hold (VC6 then re-reads this->list instead of spilling it, and
// CSEs &list->items into a temp), `self`/`this`, a forceinline Count()/HitCars(self, list) helper, a volatile-read init of the list local,
// declaring the list after hit/i, a Live(item) helper for the state tests, a separate item temp, a Neg(float) sign helper (+43 bytes by value).
// Open: the original keeps `this` and the list in two named homes (-0x44/-0x54) with no third volatile slot; ay/az sign tests hoist `fld ay`.
// 2026-12-08 steering cleanup: removed `self = this` and the volatile carListHold (plain this/carList): 2088/1472 differing -> 2064/1662 (loop bound on `list->` instead: 2068/1675). The volatile hold bought 190 bytes; restore only if the rest matches.
// 2026-12-08 natural-form pass (3 compiles): for-loop over carList->items.Size() instead of do/while, propBox local dropped: 2064/1662 -> 2084/1668 (size gap 34 -> 14); original keeps this/list/i/hits in frame slots, no natural form found.
// 2026-12-09 structural pass (~75 compiles, insdiff --norm 204 -> 248 lines but size 2084 -> 2098 = original, diff bytes 1668 -> 1399): do/while with `i` declared before the guard (Size calls now 2 like the original, was 3); drag product via ScenePoint operator* 0x40b0c0 (calls now match); ay/az corner updates as `{ float t = a + (neg ? mn : mx); if (neg) mn = t; else mx = t; }` (hoists fld like the original). No effect: decl/scope orders of a/b/car/it, list/this/time/st positions, v0/w0/bx/m/lo/hi permutations (all 120), car->body extra uses, sign temp. Open: original spills this/list/i/hits and keeps car in edi (ours keeps this in edi), sphere-pointer stores ordering, ax group form.
// 2026-12-09 iteration 119, rung 3b (~65 compiles, nothing kept; file unchanged, 2084/1668, 202 insdiff lines): do/while + `volatile int i` (i and hits spill like the original, 287 -> 214 lines, 2074 bytes) leaves list/it in ebx/edi swapped (decl order of it/car/list/i/hits, extra `it->car` refs, `it == ...` uses: no effect, refs are counted after CSE) ; ay/az corner updates: hoisted-fld shape (`fld ay; test; je; fadd mn / fadd mx`) not reproduced by float/double temp, bits temp, bool, pointer-select, forceinline Grow(v,lo,hi) by value/ref (ternary form gives +6 bytes, `and eax,ecx` double sign eval); speedSq as x*x+(y*y+z*z) / accumulated / double xx: -42 bytes, 209 lines, original loads x,y,z in that order (x*x kept on the x87 stack) which no spelling gave; g (gravity) as separate stores / int copies hoisted: 208 lines, original still stores g.y then reloads it; FUN_004ad1d0 first box pointer as a local (pa) before/after b: no gain.
// Behaviour: tumbling prop. Each step it collects the cars (carList items) whose body overlaps it (box test FUN_004ad1d0 + contact 0x41d7d0), counts hits and
// marks the prop active; while active it sweeps the oriented box's AABB into the shared query, applies gravity (mass * -14.715 = 1.5 g) and drag
// (speedSq * k along -dir), integrates/collides/responds, and goes inactive once velocity and its change are below 0.001 or after 30 s.
// original: FUN_0040a850
// Merge review 2026-12-09 (insdiff with autojunk off): base 202 lines; do-while Size fix alone 287, + ternary corner updates 246 at 2098 bytes: both worse by line count, NOT merged. Only the ScenePoint operator* retype is kept (byte-identical, 202, original call target).
// 2026-12-13 (iteration 135, rung 3b, ~150 compiles incl. reorder.py): kept natural: g as `Vec3 g(0,0,0)` after the dt store with `g.y = mass * -14.715f` assigned separately (original stores g.y and reloads it; 392 -> 391 insdiff lines, size 2084 -> 2090), plus reorder.py swaps (hits/time/carList decl order, Shared.minX store after sphere, dir.x/y scaling order): 377 lines, 1667 differing bytes, gap -8. Further reorder round gave 1650 bytes but 385 lines (saved scratch/r2.cpp, not kept). No effect: dropping the Size guard (498 lines, same as do/while), do/while + g (498), `else if` for the final active = 0 (409, -7 bytes), vel copy before the force add (375 lines but copies hoisted above the force stores, wrong order). Open: this/list/i slot ranking (original has them above lo/hi/ax/ay/az), original frame is 4 bytes larger, int-copy register rotation (edx,eax,ecx).
// Merge review 2026-12-13: kept; `Vec3 g(0,0,0); g.y = mass * -14.715f` read as the natural gravity-vector idiom (the dead g.y zero store is not emitted).
// 2026-12-14 (iteration 148, rung 3b, ~20 compiles): drag force added with `*(ScenePoint*)c->force += dir * -(speedSq * k)` (header operator+=, reads the 0x40b0c0 result through eax like the original instead of copying it to a local): 377 -> 372 insdiff lines, 2090 -> 2076 bytes (gap -8 -> -22), 1667 -> 1675 differing. Not kept (re-association of speedSq/sqrt argument, no evidence): SquaredLength() for both = 352 lines but 2066 bytes; original's sqrt argument is a separate non-CSE'd x*x kept on the x87 stack, no spelling reproduced it. do/while or `int i` before the guard: 484-488 lines. Original adds force as `fld temp; fadd force` (local struct with x = o.x + x gives 367 lines, steering, not kept).
// Merge review 2026-12-14 (iteration 148): NOT merged. The `*(ScenePoint*)c->force += ...` drag form adds two pun casts and moves away from the original (2090 -> 2076 bytes vs 2098, 1667 -> 1675 differing) for 5 fewer lines.
// 2026-12-14 (iteration 160, rung 3b, ~24 compiles): do/while with `int i = 0` before the guard (one guard Size call like the original) and the loop bound read as `list->items.Size()` (this->list re-read, carList kept for the guard/Accept/items): this=esi/list=edi now as in the original, 2090 -> 2073 bytes (gap -8 -> -25), 1667 -> 1582 differing, insdiff 377 -> 184 lines. Variants: state test via `it` twice = 167 lines but 2065/1712 and i spills like the original (not kept); items[i]->state twice (original's form) = 2074/1657/187 because `it` then spills and i takes ebx (original: it=ebx, i/hits in slots; ref-count ranking, no natural extra `it` reference found); ++i / comma forms identical; list-> everywhere 274 lines. Left: original loads the sign word into ecx (`mov ecx,[ay]; test eax,ecx`, 9 sites, ~4 bytes each) where we emit `test [ay],eax`; XformT operand-pointer spill placement; i/hits slot homes.
// 2026-12-14 merge review: kept the do/while loop under the existing size guard with the bound re-read through `list->` (the original has one guard Size call, re-reads this->list at the bound, and this=esi/list=edi now match), with the state test kept as `items[i]->state` twice (the `it->state` second test is a mixed spelling, not kept). 2090 -> 2074 (size further from 2098: the redundant for-guard was padding), 1667 -> 1657 differing, insdiff 193 -> 187 (merger count).
void U40A850Prop::Fn(int dt)
{
    int hits = 0;
    time += dt;
    U40A850List* carList = list;
    int i = 0;
    if (0 < carList->items.Size()) {
        do {
            U40A850Item* it = carList->items[i];
            if (carList->Accept(it) && carList->items[i]->state != 3 && carList->items[i]->state != 2) {
                U40A850Car* car = it->car;
                U40A850Body* a = body;
                U40A850Body* b = car->body;
                Vec3 d = *(Vec3*)a->pos; d -= *(Vec3*)b->pos;
                float distSq = d.x * d.x; distSq = d.z * d.z + distSq; distSq = d.y * d.y + distSq;
                if (distSq <= 1000.0f) {
                    if (FUN_004ad1d0((float*)a->box + 1, (float*)b->box + 1, a->mat[0], b->mat[0], a->pos, b->pos)) {
                        car->applied = 1;
                        if (it->flag48 == 0 && a->FUN_0041d7d0(b, 1)) {
                            hits++;
                            car->hits++;
                        }
                    }
                }
            }
            i++;
        } while (i < list->items.Size());
        if (hits) {
            active = 1;
            time = 0;
        }
    }
    if (active) {
        U40A850Body* a = body;
        Vec3 v0 = *(Vec3*)a->vel;
        Vec3 w0 = *(Vec3*)a->ang;
        U40A850Box* bx = a->box;
        float* m = a->mat[0];
        Vec3 lo = *(Vec3*)bx->lo;
        Vec3 hi = *(Vec3*)bx->hi;
        lo.x -= 0.1f; lo.y -= 0.1f; lo.z -= 0.1f;
        hi.x += 0.1f; hi.y += 0.1f; hi.z += 0.1f;
        Vec3 ax = *(Vec3*)m;
        Vec3 ay = *(Vec3*)(m + 4);
        Vec3 az = *(Vec3*)(m + 8);
        ax.x = (hi.x - lo.x) * ax.x; ax.y = (hi.x - lo.x) * ax.y; ax.z = (hi.x - lo.x) * ax.z;
        ay.x = (hi.y - lo.y) * ay.x; ay.y = (hi.y - lo.y) * ay.y; ay.z = (hi.y - lo.y) * ay.z;
        az.x = (hi.z - lo.z) * az.x; az.y = (hi.z - lo.z) * az.y; az.z = (hi.z - lo.z) * az.z;
        Vec3 mn;
        XformT(&mn.x, &lo.x, m, a->pos);
        float tx = mn.x + ax.x;
        Vec3 mx = mn;
        if (*(unsigned*)&ax.x & 0x80000000) mn.x = tx; else mx.x = tx;
        float ty = mn.y + ax.y;
        if (*(unsigned*)&ax.y & 0x80000000) mn.y = ty; else mx.y = ty;
        float tz = mn.z + ax.z;
        if (*(unsigned*)&ax.z & 0x80000000) mn.z = tz; else mx.z = tz;
        if (*(unsigned*)&ay.x & 0x80000000) mn.x = ay.x + mn.x; else mx.x = ay.x + mx.x;
        if (*(unsigned*)&ay.y & 0x80000000) mn.y = ay.y + mn.y; else mx.y = ay.y + mx.y;
        if (*(unsigned*)&ay.z & 0x80000000) mn.z = ay.z + mn.z; else mx.z = ay.z + mx.z;
        if (*(unsigned*)&az.x & 0x80000000) mn.x = az.x + mn.x; else mx.x = az.x + mx.x;
        if (*(unsigned*)&az.y & 0x80000000) mn.y = az.y + mn.y; else mx.y = az.y + mx.y;
        if (*(unsigned*)&az.z & 0x80000000) mn.z = az.z + mn.z; else mx.z = az.z + mx.z;
        Vec3 s;
        s.x = mx.x - mn.x;
        s.y = mx.y - mn.y;
        s.z = mx.z - mn.z;
        s.x *= 0.5f;
        s.y *= 0.5f;
        s.z *= 0.5f;
        float rq = s.x * s.x; rq = s.z * s.z + rq; rq = s.y * s.y + rq;
        float rad = (float)sqrt(rq);
        s.x += mn.x;
        s.y += mn.y;
        s.z += mn.z;
        USph sp; sp.x = s.x; sp.y = s.y; sp.z = s.z; sp.r = rad;
        U40A850Pool::Shared.v.Erase(U40A850Pool::Shared.v.begin(), U40A850Pool::Shared.v.end());
        U40A850Stage* st = stage;
        U40A850Pool::Shared.sphere = &sp;
        U40A850Pool::Shared.maxX = mx.x;
        U40A850Pool::Shared.minY = mn.y;
        U40A850Pool::Shared.minZ = mn.z;
        U40A850Pool::Shared.mode = 0x11;
        U40A850Pool::Shared.minX = mn.x;
        U40A850Pool::Shared.maxY = mx.y;
        U40A850Pool::Shared.maxZ = mx.z;
        st->Collect(&U40A850Pool::Shared, &sp.x);

        U40A850Body* c = body;
        c->dt = (float)dt * 0.001f;
        Vec3 g(0.0f, 0.0f, 0.0f);
        g.y = c->mass * -14.715f;
        SetFi(c->force, *(int*)&c->force[0], c->force[1] + g.y, *(int*)&c->force[2]);
        Vec3 dir = *(Vec3*)c->vel;
        float speedSq = dir.z * dir.z + dir.y * dir.y + dir.x * dir.x;
        if (speedSq > 0.1f) {
            float invLen = 1.0f / (float)sqrt(dir.x * dir.x + (dir.z * dir.z + dir.y * dir.y));
            dir.y = dir.y * invLen;
            dir.x = invLen * dir.x;
            dir.z = dir.z * invLen;
            ScenePoint r = (*(ScenePoint*)&dir) * -(speedSq * k); // ScenePoint operator* (0x40b0c0); Vec3 and ScenePoint are the original's one vector class
            c->force[0] += r.x;
            c->force[1] += r.y;
            c->force[2] += r.z;
        }
        c->FUN_0041c010();
        c->FUN_0041fc60(0, st);
        c->FUN_0041c010();
        if (c->FUN_0041ca70(&U40A850Pool::Shared, 0)) {
            c->FUN_0041ef60(0, st, 1);
            c->FUN_0041c010();
        }
        c->FUN_0041c540();
        c->FUN_0041c220(0.1f, 0.15f);
        float a1 = c->vel[0], a2 = c->vel[1];
        UPod b; b.x = c->ang[0];
        float a3 = c->vel[2];
        b.y = c->ang[1];
        b.z = c->ang[2];
        UPod dv; dv.x = a1 - v0.x; dv.y = a2 - v0.y; dv.z = a3 - v0.z;
        UPod dw; dw.x = b.x - w0.x; dw.y = b.y - w0.y; dw.z = b.z - w0.z;
        if (a1 * a1 + a2 * a2 + a3 * a3 < 0.001f && b.z * b.z + b.y * b.y + b.x * b.x < 0.001f &&
            dv.z * dv.z + dv.y * dv.y + dv.x * dv.x < 0.001f &&
            dw.z * dw.z + dw.y * dw.y + dw.x * dw.x < 0.001f)
            active = 0;
        if (30000 < time)
            active = 0;
    }
}


// FUNCTION: RALLYTROPHY 0x40b0c0
// SYMBOL: ??DScenePoint@@QBE?AU0@M@Z
ScenePoint ScenePoint::operator*(float scale) const
{
    return ScenePoint(scale * x, scale * y, scale * z);
}

// FUNCTION: RALLYTROPHY 0x40b0f0
U40A850Query::U40A850Query()
{
    mode = 0x11;
}

// Compiler-generated $E initialiser and atexit registration of this global.
static HudVec2 DAT_005083d8(512.0f, 100.0f);
static HudVec2 DAT_005083d0(64.0f, 64.0f);

// FUNCTION: RALLYTROPHY 0x40b120
// SYMBOL: _$E25
void Anchor40b120();

// FUNCTION: RALLYTROPHY 0x40b140
// SYMBOL: _$E27
void Anchor40b140();

// FUNCTION: RALLYTROPHY 0x40b170
// SYMBOL: _$E30
void Anchor40b170();

// FUNCTION: RALLYTROPHY 0x40b190
// SYMBOL: _$E32
void Anchor40b190();

static HudVec2 DAT_005082d0[32] = {
    HudVec2(0.0f, 0.0f),
    HudVec2(0.25f, 0.0f),
    HudVec2(0.5f, 0.0f),
    HudVec2(0.75f, 0.0f),
    HudVec2(0.0f, 0.25f),
    HudVec2(0.25f, 0.25f),
    HudVec2(0.5f, 0.25f),
    HudVec2(0.75f, 0.25f),
    HudVec2(0.0f, 0.5f),
    HudVec2(0.25f, 0.5f),
    HudVec2(0.5f, 0.5f),
    HudVec2(0.75f, 0.5f),
    HudVec2(0.0f, 0.75f),
    HudVec2(0.25f, 0.75f),
    HudVec2(0.0f, 0.0f),
    HudVec2(0.0f, 0.0f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.5f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f),
    HudVec2(0.75f, 0.75f)
};

// FUNCTION: RALLYTROPHY 0x40b1c0
// SYMBOL: _$E35
void Anchor40b1c0();

// FUNCTION: RALLYTROPHY 0x40b450
// SYMBOL: _$E37
void Anchor40b450();

// FUNCTION: RALLYTROPHY 0x40b480
U40B480::~U40B480()
{
    int i = 0;
    do {
        if (slot[i] != -1) DAT_0056b0b0->ReleaseSpeech(slot[i]);
        i++;
    } while (i < 4);
}

// FUNCTION: RALLYTROPHY 0x40b4e0
U40B4E0::U40B4E0()
{
    for (int i=0;i<4;i++) e4[i].v=-1;
    Init();
}


// FUNCTION: RALLYTROPHY 0x40b560
// History: memset(used) gave the right size but the wrong store order. head = 0 first, then a k < 4 clear loop
// (unrolled to one dword store through lea) is exact.
void TrailQueue::Clear()
{
    head = 0;
    for (int i = 0; i < 4; i++)
        used[i] = 0;
}

// FUNCTION: RALLYTROPHY 0x40b580
void TrailQueue::Push(int corner, int t)
{
    int i = head;
    time[i] = t;
    used[i] = 1;
    quad[i][0] = quad[i][6] = DAT_005082d0[corner].x;
    quad[i][1] = quad[i][3] = DAT_005082d0[corner].y;
    float dx = quad[i][0];
    quad[i][2] = quad[i][4] = dx + DAT_004e13a4;
    float dy = quad[i][1];
    quad[i][5] = quad[i][7] = dy + DAT_004e13a4;
    head = (head + 1) & 3;
}

// FUNCTION: RALLYTROPHY 0x40b600
// The cutoff is a named local (cut = now - 5000) and the loop is k < 4: without the local, k < 4 materialises
// the used[] cursor through eax and only k <= 3 keeps the original's register use (with cmp 3/jle).
void TrailQueue::Draw(int now)
{
    int total = 0, alive = 0;
    int cut = now - 5000;
    for (int k = 0; k < 4; k++) {
        if (used[k]) {
            int t = time[k];
            if (t < cut) {
                used[k] = 0;
            } else {
                int age = now - t;
                if (age < 500) {
                    float scaled = (float)age * DAT_004e13b0; // original: (age * 0.002) * 255, VC6 regroups the one-liner
                    scaled = scaled * DAT_004e13ac;
                    int a = TrailFloatToInt(scaled);
                    BYTE alpha = (BYTE)a;
                    ((BYTE*)&color[k])[3] = alpha;
                    total += alpha;
                }
                else if (age > 0x1194)
                {
                    float scaled = (float)(age - 0x1194) * DAT_004e13b0;
                    scaled = scaled * DAT_004e13ac;
                    int delta = TrailFloatToInt(scaled);
                    ((BYTE*)&color[k])[3] = (BYTE)(0xff - delta);
                    total += 0x1fe - (BYTE)(0xff - delta);
                }
                else {
                    ((BYTE*)&color[k])[3] = 0xff;
                    total += 0xff;
                }
                alive++;
            }
        }
    }
    if (alive == 0 || DAT_00501478 == 0) return;
    __int64 wideTotal = (unsigned int)total;
    float s = (float)wideTotal * DAT_004e13a8;
    if (s < DAT_004e1348) s = 1.0f;
    int height, width, dimension;
    float h;
    HudPoint uv[4];
    float step;
    height = ((int*)DAT_0056b0ac)[1];
    dimension = height;
    float ys = (float)dimension * DAT_004e1358;
    width = ((int*)DAT_0056b0ac)[2];
    dimension = width;
    float xs = (float)dimension * DAT_004e1354;
    uv[0].y = uv[1].y = DAT_005083d8.y * xs;
    uv[2].y = uv[3].y = (DAT_005083d0.y + DAT_005083d8.y) * xs;
    float fade = (s - DAT_004e1348) * DAT_004f2ffc;
    float offset = (DAT_005083d0.x * s + fade) * DAT_004e138c;
    float y = DAT_005083d8.x - offset;
    y *= ys;
    h = DAT_005083d0.x * ys;
    step = DAT_004f2ffc * ys + h;
    DAT_0056b0ac->vf38(0);
    Sprite* spr = *(Sprite**)((BYTE*)DAT_0056b0c8 + 0x139488);
    DAT_0056b0ac->vf35(spr);
    unsigned i = head;
    for (int n = 4; n; n--) {
        if (used[i]) {
            uv[0].x = uv[3].x = y;
            uv[1].x = uv[2].x = y + h;
            DAT_0056b0ac->vf66(uv, (HudPoint*)&quad[i][0], color[i], 1.0f, 1.0f);
            y += step;
        }
        i = (i + 1) & 3;
    }
}

// FUNCTION: RALLYTROPHY 0x40b8d0
TimedLists::TimedLists()
{
}

// FUNCTION: RALLYTROPHY 0x40b930
TimedLists::~TimedLists()
{
}

// Entry payload: the handle at +4 is what Collect appends.
struct TimedItem {
    int unk0;
    int handle; // +0x4
};

static __forceinline void AddHandles(std::vector<TimedEntry>& v, GrowArray* out)
{
    for (std::vector<TimedEntry>::iterator it = v.begin(); it != v.end(); ++it)
        out->Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40b9b0
// History: second loop's slots drifted (9 bytes) with a pointer param; a reference local `o` for the second loop matches.
void TimedLists::Collect(GrowArray* out)
{
    AddHandles(b, out);
    GrowArray& o = *out;
    for (std::vector<TimedEntry>::iterator it = a.begin(); it != a.end(); ++it)
        o.Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40bb40
void TimedLists::InsertA(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = a.begin();
    while (it != a.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    a.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bd30
void TimedLists::InsertB(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = b.begin();
    while (it != b.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    b.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bf20
void TimedLists::PushC(int v)
{
    c.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c0d0
void TimedLists::PushD(int v)
{
    d.push_back(v);
}

