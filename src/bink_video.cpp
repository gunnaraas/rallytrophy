// BinkVideo: plays a Bink video into textures and draws it over the screen.
#include <string>
#include "rallytrophy.h"
#include "race.h"
#include <vector>
#include "bink_video.h"
#include <stdexcept>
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
// Opens the video and creates the textures and the surface for a 320x240 or 512x384 video; throws for other sizes and
// when the file does not open. With `flags` 0 the video is silent, else it plays at the menu music volume.
// FUNCTION: RALLYTROPHY 0x4097a0
// History: analysis/history/bink_video.md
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
    // Formats 1 to 7 are rgb 555, rgb 565, rgb 888, xrgb 8888, argb 1555, argb 4444 and argb 8888.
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
        Sprite::SetColor(s->emissive.v, 1.0f, 1.0f, 1.0f, 1.0f);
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



// Draws the current frame over the whole screen: 320x240 from two textures (256 + 64 wide), 512x384 from four (256x256
// above, 256x128 below).
// `w * 0.5f` and `h * 0.6666667f` must stay written out at each use for the match.
// FUNCTION: RALLYTROPHY 0x40a0f0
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

// Advances the video. Returns -1 on the last frame, 1 when another new frame was copied to the surface, and 0 when no
// frame is due or the copy failed. The textures of a 320x240 video are never filled (EmptyStub).
// FUNCTION: RALLYTROPHY 0x40a4a0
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

void BinkVideo::EmptyStub() {}
