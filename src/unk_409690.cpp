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
// 2026-12-14 (TU split, iteration 172): the ctype<wchar_t>::id initialiser pairs inside the former merged unk_409690.cpp (0x40a600, 0x40b090, 0x40b8a0) and unk_40c280.cpp
// 2026-12-14 (TU split, iteration 172): (0x40c4c0, 0x40c4f0, 0x40c6c0, 0x40c750) show it held several original TUs; the files are split at them (tools/tu/boundary_map.py).
// 2026-12-14 (TU split, iteration 172): first TU of the split (0x409690..0x40a560, pair 0x40a600): refcounted-string holder dtors, BinkVideo ctor/dtor/Render/FillVideoTextures. The
// 2026-12-14 (TU split, iteration 172): ConfigEntry constructor 0x409670 before it is a COMDAT of config.cpp.
#include <string>
#include "rallytrophy.h"
#include "unk_481390.h"
#include <vector>
#include "unk_409690.h"
#include "unk_40a850.h"
// BinkVideo constructor (0x4097a0): opens the video, picks a texture split for 320x240 / 512x384 and builds the surface.
#include <stdexcept>
#include "unk_4097a0.h"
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
extern int g_menuMusicVolume;   // volume setting (0..100 scaled) [0x501448]
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-15 (iteration 231, rung 0b): renamed from CStr (the name of the real char* wrapper class, 0x4bc8b0, whose ~CStr marker
// made the unwind funclets resolve there); the destructor is the out-of-line std::string one, 0x430720, as in the original's funclets.
// fakematch: 2026-12-15 (iteration 231 merge): std::string stand-in (as the iteration-223 ones): VidString is std::string; its out-of-line dtor is aliased to the basic_string dtor (0x430720) so the EH funclets target the right function.
struct VidString {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    VidString(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    VidString(const char* s, int, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        ptr = 0; len = 0; res = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    ~VidString();                       // 0x430720 (std::string destructor, out of line: the unwind funclets jump to it)
};
#pragma comment(linker, "/alternatename:?Grow@VidString@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@VidString@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:??1VidString@@QAE@XZ=??1?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAE@XZ")
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct ErrStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Assign(const VidString& x, unsigned int pos, unsigned int n);
    ErrStr(const VidString& x) : alloc(x.alloc) { ptr = 0; len = 0; res = 0; Assign(x, 0, std::string::npos); }
    ~ErrStr();
};
#pragma comment(linker, "/alternatename:?Assign@ErrStr@@QAEXABUVidString@@II@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@ABV12@II@Z")
class ColLogicError : public std::exception {
public:
    ColLogicError(const VidString& s) : std::exception(""), str(s) {}
    virtual ~ColLogicError();
    ErrStr str;
};
struct EmptyCall { void Run(); };   // folded empty function 0x48e660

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

#define vid() ((BinkVideoLayout*)this)   // typed view of the BinkVideo data (only inside BinkVideo members)
// 2026-12-15 (iteration 219): ehcheck reports no finding; the local CStr stand-in is the std::string-like temporary (destructor 0x430720), not the real CStr (0x4bc8b0, a char* wrapper), so it stays.
// 2026-12-15 (iteration 231, rung 0b): the whole-tree ehcheck flags states 0/16/19 (funclets jump to 0x430720, the out-of-line std::string destructor; ours went to ??1CStr, whose marker is the real CStr 0x4bc8b0). The stand-in is renamed VidString and its destructor is declared out of line (the std::string one): exact, ehcheck identical. Tried first: real `throw std::logic_error(std::string("..."))` for all three throws: 2300 vs 2203 bytes (the first string expands _Eos inline, the original calls 0x402960; the exception object lands at ebp-0x28 instead of -0x44), not kept.
// FUNCTION: RALLYTROPHY 0x4097a0
BinkVideo::BinkVideo(const char* name, RenderDevice* device, int flags)
{
    vid()->buffer = 0;
    vid()->slotCount = 0;
    vid()->surface = 0;
    int bf = 0;
    if (flags == 0) {
        BinkSetSoundTrack(-1);
        bf = 0x4000;
    }
    BinkSetIOSize(0x400000);
    void* h = BinkOpen(name, bf | 0x1000000);
    vid()->bink = (BinkHandle*)h;
    if (h == 0) {
        throw ColLogicError(VidString("Cannot open video"));
    }
    if (flags != 0) {
        BinkSetVolume(h, (g_menuMusicVolume << 15) / 100);
    }
    BinkGetSummary(h, &vid()->srcWidth);
    int width = vid()->srcWidth;
    int height = vid()->srcHeight;
    VidDevice* dev = device->textures;
    vid()->width = width;
    vid()->height = height;
    vid()->format = dev->PickFormat(4, 0);
    if (vid()->format != 4) {
        vid()->format = dev->PickFormat(2, 6);
    }
    if (width == 0x140 && height == 0xf0) {
        vid()->slotCount = 2;
        Sprite* s0 = new Sprite;
        vid()->slots[0].sprite = s0;
        vid()->slots[1].sprite = new Sprite;
        VidImage* img = new VidImage(0x100, 0x100, vid()->format);
        s0->texture = dev->MakeTextureFromImage(new Texture("AviLeft"), img, 0x15, 0);
        if (img) {
            img->~VidImage();
            operator delete(img);
        }
        img = new VidImage(0x40, 0x100, vid()->format);
        vid()->slots[1].sprite->texture = dev->MakeTextureFromImage(new Texture("AviRight"), img, 0x15, 0);
        if (img) {
            img->~VidImage();
            operator delete(img);
        }
    } else if (width == 0x200 && height == 0x180) {
        vid()->slotCount = 4;
        Sprite* s0 = new Sprite;
        vid()->slots[0].sprite = s0;
        vid()->slots[1].sprite = new Sprite;
        vid()->slots[2].sprite = new Sprite;
        vid()->slots[3].sprite = new Sprite;
        s0->texture = dev->MakeTexture(new Texture("avi0"), vid()->format, 0x100, 0x100, 0x15);
        vid()->slots[1].sprite->texture = dev->MakeTexture(new Texture("avi1"), vid()->format, 0x100, 0x100, 0x15);
        vid()->slots[2].sprite->texture = dev->MakeTexture(new Texture("avi2"), vid()->format, 0x100, 0x80, 0x15);
        vid()->slots[3].sprite->texture = dev->MakeTexture(new Texture("avi3"), vid()->format, 0x100, 0x80, 0x15);
    } else {
        throw ColLogicError(VidString("Unsupported video resolution", 0));
    }
    Texture* bt = new Texture("bink");
    vid()->surface = (VidSurface*)bt;
    vid()->surface = (VidSurface*)dev->MakeSurface(bt, vid()->format, width, vid()->srcHeight, 5);
    switch (vid()->format) {
    case 1: case 5: vid()->copyFlags = 9; break;
    case 2: vid()->copyFlags = 10; break;
    case 3: vid()->copyFlags = 1; break;
    case 6: vid()->copyFlags = 7; break;
    case 4: case 7: vid()->copyFlags = 3; break;
    default: throw ColLogicError(VidString("Invalid video format", 0));
    }
    for (int i = 0; i < vid()->slotCount; i++) {
        Sprite* s = vid()->slots[i].sprite;
        s->unk9c = 0xe;
        s->unk98 = 0xf;
        s->unk60[0] = 1.0f;
        s->unk60[1] = 1.0f;
        s->unk60[2] = 1.0f;
        s->unk60[3] = 1.0f;
    }
    ((EmptyCall*)this)->Run();
}
#undef vid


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
    float w = (float)g_renderDevice->GetWidth();
    float h = (float)g_renderDevice->GetHeight();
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
        g_renderDevice->vf35(self->slots[0].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->vf35(self->slots[1].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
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
        g_renderDevice->vf35(self->slots[0].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->vf35(self->slots[1].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = h * 0.6666667f;
        pos[1].x = pos[2].x = w * 0.5f;
        pos[2].y = pos[3].y = h;
        g_renderDevice->vf35(self->slots[2].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->vf35(self->slots[3].sprite);
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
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

