// 2026-12-14 (TU split, iteration 172): third TU of the former unk_404ba0.cpp (0x403230..0x403ba0, pair 0x403c60): the loading screen. std::string::append 0x403ba0 is the
// 2026-12-14 (TU split, iteration 172): instance the replay TU (unk_403c90.cpp) calls too.
// Formerly src/unk_403230.cpp.
// Loading screen object (0x403270-0x403ca0): background quads, "LoadingT<n>.tga" textures, progress bar,
// plus the replay file code of 0x403ca0-0x404b9f (loader, SaveReplay/SaveChamp/Write/WriteState/Load; one TU) and the std::string::append(const char*, size_t) instantiation.
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "load_progress_includes.h"
#include "recorder_includes.h"

#include "vec2.h"
extern const char* GetText(int index);   // text by index
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
static Vec2 g_loadTextPosition(32.0f, 600.0f);     // loading screen: text position in the 1024x768 design space [0x5070d8]

class Game; // the one definition is include/game.h
extern Game* g_game;  // 0x56b0c8
// 2026-12-15 (iteration 241): GameView is retired in include/unk_481390.h (it is Game; 0x432c00 is Game::Update). This TU cannot
// include unk_481390.h / unk_4303e0.h: include/loading_replay.h's own NetRace copy (with `session`, read below) is a redefinition of
// unk_481390.h's NetRace (C2011). The one-method view stays until that NetRace copy is merged.
// 2026-12-15 (iteration 244): loading_replay.h's NetRace copy is gone, so this TU includes unk_481390.h / unk_4303e0.h and calls Game::Update. Old text:
#if 0
class GameView {                              // the game object seen as its view; see include/race.h
public:
    void FUN_00432c00();                      // 0x432c00: per-frame update
};
#endif

// 2026-12-25 (iteration 361): plain inline, __forceinline was not needed. Previous lines: commit a957b479.
static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// 2026-12-24: the _$E block is the initialiser of this global (ctor thunk 0x403230, atexit registration 0x403250, empty
// destructor 0x403260, wrapper 0x403220); the hand-written InitDat5070d8 / Register403260 are gone.
// Previous lines: commit 0d22901a.
char g_loadLevelText[32];  // 0x5070b8: _itoa scratch buffer

// FUNCTION: RALLYTROPHY 0x403220
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x403230
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x403250
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x403260
// SYMBOL: _$E19

#include "loading_replay.h"
#include "race.h"             // 2026-12-15 (iteration 244): NetRace (its one definition; loading_replay.h's copy is retired)
// 2026-12-15 (iteration 244): Game (include/unk_4303e0.h) and the headers it needs first: LoadScreen::Draw calls Game::Update 0x432c00.
#include "net_session.h"
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"

// FUNCTION: RALLYTROPHY 0x403270
LoadScreen::LoadScreen()
{
    back = 0;
    quad = 0;
    lastDraw = 0;
    lastSendTime = 0;
    text = GetText(0x136);
    font = 0;
    offset = 0;
    scale = 0;
    mode = 0;
}

// FUNCTION: RALLYTROPHY 0x403380
LoadScreen::~LoadScreen()
{
    Cleanup();
}

// FUNCTION: RALLYTROPHY 0x4033f0
// 2026-12-24 (iteration 341): the quad's own members and Sprite::SetColor (was a volatile store). Previous lines: commit a8c87605.
// 2026-12-24 (iteration 340): real std::string; the colours through Sprite::SetColor (the volatile store: commit 14e29c31).
void LoadScreen::Init(int level)
{
    itoa(level, g_loadLevelText, 10);
    std::string path;
    path = "data/menu/LoadingT";
    path += g_loadLevelText;
    path += ".tga";
    back = new LoadingScreen(g_renderDevice, path.c_str(), 1, 1);
    path = "data/menu/LoadingT";
    path += g_loadLevelText;
    path += "C.tga";
    front = new LoadingScreen(g_renderDevice, path.c_str(), 1, 1);
    front->SetBlend(5, 6);
    // 2026-12-24 (iteration 336): the real Sprite and Texture. Previous lines (views SpriteA / Res403): commit f36ec135.
    quad = new Sprite;
    quad->texture = new Texture("data/menu/loadpattern.tga", 0x841, 1);
    quad->texture->Upload(g_renderDevice);
    quad->flags = 2;
    quad->srcBlend = 5;
    quad->destBlend = 6;
    quad->colorOp = 2;
    Sprite::SetColor(quad->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    quad->alphaOp = 2;
    Sprite::SetColor(quad->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x403770
void LoadScreen::Cleanup()
{
    LoadingScreen* b = back;
    if (b)
        delete b;
    LoadingScreen* f = front;
    if (f)
        delete f;
    Sprite* q = quad;
    if (q) {
        delete q->texture;
        q = quad;
        delete q;
    }
    back = 0;
    front = 0;
    quad = 0;
}

// FUNCTION: RALLYTROPHY 0x4037e0
void LoadScreen::SetText(const char* s)
{
    text = s;
}

// 2026-12-15 (iteration 238): Col403 is Color (include/color.h, through loading_replay.h). Old text:
#if 0
struct Col403 {                                      // packed ARGB colour with an empty destructor
    DWORD argb;
    Col403(DWORD c) : argb(c) {}
    ~Col403() {}
};
#endif

// 2026-12-24 (iteration 343): Pt403, with its own out-of-line empty constructor and destructor, was Vec2. Previous lines: commit 34835ac4.

// FUNCTION: RALLYTROPHY 0x403890
void LoadScreen::Draw(float t)
{
    int now = timeGetTime();
    if ((unsigned)(now - lastDraw) >= 0x28 || t >= 1.0f) {
        if ((unsigned)(now - lastSendTime) > 0x96) {
            if (g_race.networkGame) {
                int v = mode == 0 ? RoundF(t * 50.0f) : RoundF(t * 50.0f) + 0x32;
                if (v < 0)
                    v = 0;
                else if (v > 100)
                    v = 100;
#if 0 // 2026-12-15 (iteration 244): session is RaceMode::m_localPlayer, +0x17ec its Player::unk17ec
                *(int*)(DAT_00501450->session + 0x17ec) = v;
#endif
                g_race.netRace->m_localPlayer->loadProgress = v;
                g_race.netRace->SendLoadProgress((BYTE)v);
            }
            lastSendTime = now;
        }
#if 0 // 2026-12-15 (iteration 244): GameView retired (Game::Update)
        ((GameView*)DAT_0056b0c8)->FUN_00432c00();
#endif
        g_game->Update();
        lastDraw = now;
        if ((char)g_renderDevice->m_active) {
            Vec2 pos[4];
            Vec2 uv[4];
            Color white(0xffffffff);
            float sx = g_renderDevice->GetWidth() * 0.0009765625f;
            float sy = g_renderDevice->GetHeight() * 0.0013020833721384406f;
            uv[2].x = t;
            uv[1].x = t;
            pos[0].x = 0;
            pos[3].x = 0;
            pos[1].y = 687.0f;
            pos[0].y = 687.0f;
            pos[3].y = 719.0f;
            pos[2].y = 719.0f;
            uv[1].y = 0;
            uv[0].y = 0;
            uv[3].y = 1.0f;
            uv[2].y = 1.0f;
            uv[3].x = 0;
            pos[1].x = pos[2].x = t * 1024.0f;
            uv[0].x = 0;
            for (int i = 0; i < 4; i++) {
                pos[i].x *= sx;
                pos[i].y *= sy;
            }
            if (g_renderDevice->BeginScene()) {
                g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
                g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
                g_renderDevice->EnableLights(0);
                back->Draw(g_renderDevice, 0);
                ((float*)front)[0xf] = t * scale + offset;
                front->Draw(g_renderDevice, 0);
                g_renderDevice->SetMaterial(quad);
                // 2026-12-19 (iteration 277): the RenderDevice (previous line `DAT_0056b0ac->vf66((HudPoint*)pos, (HudPoint*)uv, white.value, 1.0f, 1.0f);`: commit f85f30c).
                g_renderDevice->DrawTexturedQuad(pos, uv, white, 1.0f, 1.0f);
                // 2026-12-15 (iteration 238): was `TextRenderer* tr = (TextRenderer*)font;` (font is WrappedGlyphFont*).
                // fakematch (resolved 2026-12-24, iteration 338: with SetScale no local is needed. Previous lines: commit 4b5812f9): 2026-12-15 (iteration 238): the local font pointer (the former cast's alias) keeps the text-pointer load ahead of
                // sx / sy; writing font-> directly is 7 bytes off (one load moved).
                font->color = white;
                font->SetScale(sx, sy);
                font->Print(g_renderDevice, g_loadTextPosition.x * sx, g_loadTextPosition.y * sy, text.c_str(), 0, 1.0f, 1.0f);
                g_renderDevice->EndScene();
                g_renderDevice->Present();
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x403ba0
// SYMBOL: ?append@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z
// std::string::append(const char*, size_t)

