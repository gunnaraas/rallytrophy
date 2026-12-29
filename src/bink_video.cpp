// Bink video: BinkVideo's constructor, destructor, Render, Update and FillVideoTextures (0x4097a0..0x40a560), one original
// TU ended by the ctype<wchar_t>::id initialiser pair 0x40a600. The ConfigEntry constructor 0x409670 before it is a
// COMDAT of config.cpp.
#include <string>
#include "rallytrophy.h"
#include "race.h"
#include <vector>
#include "bink_video.h"
#include "shared_tri_collector.h"
// BinkVideo constructor (0x4097a0): opens the video, picks a texture split for 320x240 / 512x384 and builds the surface.
#include <stdexcept>
#include "bink_video_includes.h"
#include "debug_log.h"

extern "C" {
__declspec(dllimport) int __stdcall BinkSetSoundTrack(int);
__declspec(dllimport) int __stdcall BinkSetIOSize(int);
__declspec(dllimport) void* __stdcall BinkOpen(const char*, int);
__declspec(dllimport) int __stdcall BinkSetVolume(void*, int);
__declspec(dllimport) int __stdcall BinkGetSummary(void*, void*);
__declspec(dllimport) int __stdcall BinkClose(void*);
__declspec(dllimport) int __stdcall BinkService(void*);
__declspec(dllimport) int __stdcall BinkWait(void*);
__declspec(dllimport) int __stdcall BinkDoFrame(void*);
__declspec(dllimport) int __stdcall BinkNextFrame(void*);
__declspec(dllimport) int __stdcall BinkCopyToBuffer(void*, void*, int, int, int, int, int);
}
// 0x409690..0x409720 are the destructors of ConfigEntry and ConfigValue<std::string>, emitted by config.cpp (their
// markers are there).
// The 1.00 build has one case per format in the last switch and logs its name there ("rgb 555", "rgb 565", "rgb 888", "xrgb 8888", "argb 1555",
// "argb 4444", "argb 8888" for 1 to 7). With these seven statements 1454 bytes differ: the inline budget grows and _Eos of the first exception text
// is expanded. One more inline call after it (any accessor) would make both true; none is known.
// FUNCTION: RALLYTROPHY 0x4097a0
BinkVideo::BinkVideo(const char* name, RenderDevice* device, int flags)
{
    buffer = 0;
    slotCount = 0;
    surface = 0;
    int bf = 0;
    if (flags == 0) {
        BinkSetSoundTrack(-1);
        bf = 0x4000;
    }
    BinkSetIOSize(0x400000);
    void* h = BinkOpen(name, bf | 0x1000000);
    bink = (BinkHandle*)h;
    if (h == 0) {
        throw std::runtime_error(std::string("Cannot open video"));
    }
    if (flags != 0) {
        BinkSetVolume(h, (g_volumes.menuMusic << 15) / 100);
    }
    BinkGetSummary(h, &summary);
    int videoWidth = summary.width;
    int videoHeight = summary.height;
    VidDevice* dev = device->textures;
    width = videoWidth;
    height = videoHeight;
    format = dev->PickFormat(4, 0);
    if (format != 4) {
        format = dev->PickFormat(2, 6);
    }
    if (videoWidth == 0x140 && videoHeight == 0xf0) {
        slotCount = 2;
        Sprite* s0 = new Sprite;
        slots[0] = s0;
        slots[1] = new Sprite;
        VidImage* img = new VidImage(0x100, 0x100, format);
        s0->texture = dev->MakeTextureFromImage(new Texture("AviLeft"), img, 0x15, 0);
        delete img;
        img = new VidImage(0x40, 0x100, format);
        slots[1]->texture = dev->MakeTextureFromImage(new Texture("AviRight"), img, 0x15, 0);
        delete img;
    } else if (videoWidth == 0x200 && videoHeight == 0x180) {
        slotCount = 4;
        Sprite* s0 = new Sprite;
        slots[0] = s0;
        slots[1] = new Sprite;
        slots[2] = new Sprite;
        slots[3] = new Sprite;
        s0->texture = dev->MakeTexture(new Texture("avi0"), format, 0x100, 0x100, 0x15);
        slots[1]->texture = dev->MakeTexture(new Texture("avi1"), format, 0x100, 0x100, 0x15);
        slots[2]->texture = dev->MakeTexture(new Texture("avi2"), format, 0x100, 0x80, 0x15);
        slots[3]->texture = dev->MakeTexture(new Texture("avi3"), format, 0x100, 0x80, 0x15);
    } else {
        throw std::runtime_error(std::string("Unsupported video resolution"));
    }
    Texture* bt = new Texture("bink");
    surface = bt;
    surface = dev->MakeSurface(bt, format, videoWidth, summary.height, 5);
    switch (format) {
    case 1: case 5: copyFlags = 9; break;
    case 2: copyFlags = 10; break;
    case 3: copyFlags = 1; break;
    case 6: copyFlags = 7; break;
    case 4: case 7: copyFlags = 3; break;
    default: throw std::runtime_error(std::string("Invalid video format"));
    }
    for (int i = 0; i < slotCount; i++) {
        Sprite* s = slots[i];
        s->flags = 0xe;
        s->materialSources = 0xf;
        Sprite::SetColor(s->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    }
    EmptyStub();
}


// FUNCTION: RALLYTROPHY 0x40a060
BinkVideo::~BinkVideo()
{
    int n = slotCount;
    if (n > 0) {
        Sprite** pp = slots;
        int m = n;
        do {
            Sprite* p = *pp;
            if (p != 0 && p->texture != 0) {
                delete p->texture;
                delete *pp;
            }
            pp++;
            m--;
        } while (m != 0);
    }
    void* h = bink;
    if (h != 0) {
        BinkSummary summary;
        BinkGetSummary(h, &summary);
        DEBUG_LOG("bink::soundskips: %i", summary.unk08[10]);
        DEBUG_LOG("bink::totaliomem: %i", summary.unk08[25]);
        DEBUG_LOG("bink::highestio: %i", summary.unk08[26]);
        BinkClose(h);
        bink = 0;
    }
    delete surface;
    operator delete(buffer);
}



// FUNCTION: RALLYTROPHY 0x40a0f0
// Draws the current frame over the whole screen: 320x240 from two textures (256 + 64 wide), 512x384 from four (256x256 above, 256x128 below).
// Keep w*0.5f / h*0.6666667f as repeated CSE temps.
// History: analysis/history/bink_video.md
void BinkVideo::Render(RenderDevice* device)
{
    float w = (float)g_renderDevice->GetWidth();
    float h = (float)g_renderDevice->GetHeight();
    Vec2 pos[4];
    Vec2 uv[4];
    Color color(0xffffffff);
    int width = this->width;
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
        g_renderDevice->SetMaterial(slots[0]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->SetMaterial(slots[1]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    } else if (width == 0x200) {
        if (slots[0]->texture->contentsValid == 0) {
            FillVideoTextures();
        }
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = 0;
        pos[1].x = pos[2].x = w * 0.5f;
        uv[0].x = uv[3].x = 0;
        uv[0].y = uv[1].y = 0;
        uv[1].x = uv[2].x = 1.0f;
        uv[2].y = uv[3].y = 1.0f;
        pos[2].y = pos[3].y = h * 0.6666667f;
        g_renderDevice->SetMaterial(slots[0]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->SetMaterial(slots[1]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[3].x = 0;
        pos[0].y = pos[1].y = h * 0.6666667f;
        pos[1].x = pos[2].x = w * 0.5f;
        pos[2].y = pos[3].y = h;
        g_renderDevice->SetMaterial(slots[2]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
        pos[0].x = pos[1].x;
        pos[3].x = pos[2].x;
        pos[2].x = pos[1].x = w;
        g_renderDevice->SetMaterial(slots[3]);
        g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x40a4a0
// Advances the video: returns 1 when a new frame was copied to the surface, -1 on the last frame, 0 when not ready or not copied.
// A 320x240 video is decoded, but its textures are never filled (EmptyStub).
// The API behind each Bink call comes from analysis/api_callsites.csv (SecuROM sends them all through one slot).
int BinkVideo::Update()
{
    BinkHandle* bink = this->bink;
    int result = 0;
    BinkService(bink);
    if (BinkWait(bink) == 0) {
        result = 1;
        BinkDoFrame(bink);
        if (bink->frameNum == bink->frames - 1)
            result = -1;
        Texture* surface = this->surface;
        VidImage* lock = surface->Lock();
        int failed = BinkCopyToBuffer(bink, lock->data, lock->pitch, lock->height, 0, 0, copyFlags);
        surface->Unlock();
        BinkNextFrame(bink);
        if (failed == 0) {
            if (width == 0x140)
                EmptyStub();
            else
                FillVideoTextures();
        } else if (result != -1) {
            DEBUG_LOG("WARNING: video lagging");
            return 0;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x40a560
void BinkVideo::FillVideoTextures()
{
    void* h = bink;
    BinkService(h);
    Texture* first = slots[0]->texture;
    Texture* src = surface;
    first->CopyFrom(src, 0, 0);
    first->contentsValid = 1;
    BinkService(h);
    slots[1]->texture->CopyFrom(src, 0x100, 0);
    first->contentsValid = 1;
    BinkService(h);
    slots[2]->texture->CopyFrom(src, 0, 0x100);
    first->contentsValid = 1;
    BinkService(h);
    slots[3]->texture->CopyFrom(src, 0x100, 0x100);
    first->contentsValid = 1;
}

// Empty or one-line members the linker folded with an identical function of another class.
void BinkVideo::EmptyStub() {}
