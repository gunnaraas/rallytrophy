// Front-end video helpers (0x452530-0x452b1f): the victory video and the per-country videos.
// Formerly src/unk_452530.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "front_end_videos.h"
// 2026-12-15 (iteration 240): the Game (include/unk_4303e0.h, with the headers it needs first) for Game::PlayVictoryVideo.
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
#include "bink_video.h"

// original: FUN_00452530 (cdecl, no arguments)
// 2026-12-24 (iteration 345): nothing reads this table. It lies between the strings of src/unk_450ee0.cpp and of this file; that it belongs here and not to
// src/unk_452380.cpp is a guess.
int g_unusedTable[24] = {0, 0, 0, 0, 0, 2, 2, 4, 10, 12, 16, 12, 14, 20, 21, 6, 17, 18, 0, 19, 0, 8, 15, 22};  // 0x4fa794

// FUNCTION: RALLYTROPHY 0x452530
// 2026-12-15 (iteration 240): was the free `void PlayVictoryVideo()`: the callers (Game::StartRace, Game::FUN_00433bc0) pass the Game
// in ecx; this is never read.
void Game::PlayVictoryVideo()
{
    BinkVideo* video = new BinkVideo("data/video/victory.bik", g_renderDevice, 1);
    int skip = 0;
    int first = 1;
    g_renderDevice->SetRenderState(RS_CULL_MODE, CULL_COUNTERCLOCKWISE);
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetRenderState(RS_FOG, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    while (PumpMessages(0) && !skip) {
        if (first) {
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            first = 0;
        } else if (g_leftButtonPressed) {
            goto pressed;
        }
        if (g_keyPressed[0x1b] || g_keyPressed[0x0d] || g_keyPressed[0x20]) {
        pressed:
            skip = 1;
        }
        int r = video->Update();
        if (r != -1) {
            if (r != 1) {
                LimitFrameRate(500);
            } else if (g_renderDevice->BeginScene()) {
                video->Render(g_renderDevice);
                g_renderDevice->EndScene();
                g_renderDevice->Present();
            }
        } else {
            skip = 1;
        }
    }
    if (video) {
        delete video;
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
}

// 2026-12-15 (iteration 235): CaptionFont was a view of the font (WrappedGlyphFont, include/glyph_font.h): shadow / shadowX / shadowY
// are its wrapping / wrapWidth / wrapLineHeight (0x130 / 0x134 / 0x138; PrintWrapped 0x4aa690 reads wrapWidth). Old text:
#if 0
// The caption fonts at GameView+0x1390c4 / +0x1390c0 as this file uses them.
struct CaptionFont {
    BYTE unk0[0x1c];
    float scaleX;                      // 0x1c
    float scaleY;                      // 0x20
    BYTE unk24[8];
    int lineHeight;                    // 0x2c
    BYTE unk30[0x120 - 0x30];
    DWORD color;                       // 0x120
    BYTE unk124[0x130 - 0x124];
    BYTE shadow;                       // 0x130
    BYTE unk131[3];
    float shadowX;                     // 0x134
    float shadowY;                     // 0x138
    void SetScale(float x, float y)
    {
        scaleX = x;
        scaleY = y;
    }
    float GetWidth(const char* text, int flags); // 0x4aa430
    void Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
};
#endif

// FUNCTION: RALLYTROPHY 0x4526e0
// Exact 1,040-byte match / 78 relocations. A volatile store through y2's address keeps the final caption-coordinate
// store ahead of the first FUN_004b69f0(0) argument push without changing y2's type or the function's frame.
// 2026-12-15 (iteration 241): was `void GameView::ShowCountryVideo(int n)` (GameView is Game).
void Game::ShowCountryVideo(int n)
{
    char path[24] = "data/video/country1.bik";
    path[18] = (char)(n + '0');
    BinkVideo* video = new BinkVideo(path, g_renderDevice, 0);
    LoadingScreen* image = new LoadingScreen(g_renderDevice, "data/menu/ImageCountryVideo.tga", 1, 1); // 2026-12-16 (iteration 246): was OverlayImage / SetGrid
    image->SetBlend(5, 6);
    WrappedGlyphFont* smallFont = smallText;
    WrappedGlyphFont* bigFont = text1390c0;
    smallFont->SetScale(g_screenScale.x, g_screenScale.y);
    bigFont->SetScale(g_screenScale.x, g_screenScale.y);
    smallFont->color.value = 0xffffffff;
    bigFont->color.value = 0xff000000;
    bigFont->wrapping = 1;
    bigFont->wrapLineHeight = bigFont->lineHeight * g_screenScale.y;
    bigFont->wrapWidth = g_screenScale.x * 780.0f;
    int skip = 0;
    int first = 1;
    g_renderDevice->SetRenderState(RS_CULL_MODE, CULL_COUNTERCLOCKWISE);
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetRenderState(RS_FOG, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    const char* caption1 = GetText(n + 0xb4);
    const char* caption2 = GetText(n + 0xb9);
    float x1 = g_screenScale.x * 512.0f - smallFont->GetWidth(caption1, 0) * 0.5f;
    float y1 = g_screenScale.y * 414.0f;
    float x2 = g_screenScale.x * 122.0f;
    float y2;
    // fakematch: 2026-12-24 (iteration 341): the volatile store keeps the loop's first argument push behind it. `float y2 = ...;` issues the push
    // seven instructions earlier (21 bytes; 15 forms tried).
    *(volatile float*)&y2 = g_screenScale.y * 465.0f;
    while (PumpMessages(0) && !skip) {
        g_game->Update();             // 2026-12-15 (iteration 241): was `DAT_0056b0c8->FUN_00432c00();`
        if (first) {
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            first = 0;
        } else if (g_leftButtonPressed) {
            goto pressed;
        }
        if (g_keyPressed[0x1b] || g_keyPressed[0x0d] || g_keyPressed[0x20]) {
        pressed:
            skip = 1;
        }
        if (!(video->Update() - 1) && g_renderDevice->m_active && g_renderDevice->BeginScene()) {
            video->Render(g_renderDevice);
            image->Draw(g_renderDevice, 0);
            smallFont->Print(g_renderDevice, x1, y1, caption1, 0, 1.0f, 1.0f);
            int width = g_renderDevice->m_width;
            smallFont->Print(g_renderDevice, width * 0.5f - smallFont->GetWidth(GetText(0x117), 0) * 0.5f,
                         g_screenScale.y * 710.0f, GetText(0x117), 0, 1.0f, 1.0f);
            bigFont->Print(g_renderDevice, x2, y2, caption2, 0, 1.0f, 1.0f);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
    }
    bigFont->wrapping = 0;
    if (image) {
        delete image;
    }
    if (video) {
        delete video;
    }
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x452af0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x452b10
// SYMBOL: _$E22
