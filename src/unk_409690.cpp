// 2026-12-04 readability: BinkVideoLayout (VidSlot union, slotCount, buffer) replaces F()/G() offset casts in ~BinkVideo, FillVideoTextures, Render.
// Refcounted-string holder dtors and Bink video helpers (0x409690-0x40a680).
#include <string>
#include "rallytrophy.h"
#include "unk_481390.h"
#include <vector>
#include "unk_409690.h"
#include "unk_40a850.h"

// FUNCTION: RALLYTROPHY 0x409690
NamedHolder::~NamedHolder()
{
}

// FUNCTION: RALLYTROPHY 0x409720
// SYMBOL: ??1NamedDerived@@UAE@XZ
// Compiler-generated: no user dtor, so VC6 skips the derived vptr store.
NamedDerived* NewNamedDerived() { return new NamedDerived; } // forces the vtable/dtor emission

typedef int (__stdcall *BinkFn1)(void*);
typedef int (__stdcall *BinkFn2)(void*, void*);
typedef int (__stdcall *BinkFn7)(void*, void*, int, int, int, int, int);
extern void* DAT_0059b2f8; // Bink import slot (all Bink calls go through it)
#define BK1 ((BinkFn1)DAT_0059b2f8)
#define BK2 ((BinkFn2)DAT_0059b2f8)
#define BK7 ((BinkFn7)DAT_0059b2f8)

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

extern float DAT_004e1388; // 2/3
extern float DAT_004e138c; // 0.5
extern float DAT_004e1390; // 0.8


// FUNCTION: RALLYTROPHY 0x40a0f0
// Matched 2026-11-13: Color (not a local struct) + RaceDeviceSlots::DrawQuad by value puts -1 in edi; repeated w*0.5f / h*0.6666667f (CSE temps, no x/y locals); chained pos/uv stores.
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

// FUNCTION: RALLYTROPHY 0x4096e0
// SYMBOL: ??_GNamedDerived@@UAEPAXI@Z
typedef void Generated_4096e0();

// FUNCTION: RALLYTROPHY 0x409700
// SYMBOL: ??_GNamedHolder@@UAEPAXI@Z
typedef void Generated_409700();

// FUNCTION: RALLYTROPHY 0x40a640
// SYMBOL: _$E19
void Anchor40a640();

// FUNCTION: RALLYTROPHY 0x40a650
// SYMBOL: _$E22
void Anchor40a650();
