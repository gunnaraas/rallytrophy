// GameSettingsMenu (0x427600-0x4295bf): the menu with players, difficulty, laps, load game and continue. Map:
// analysis/range-4266c0.md module 2; class in include/game_settings_menu.h.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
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
#include "hud_prims.h"
#include "bonus_cars.h"
#include "game_settings_menu.h"
#include "game.h"
#include "config_type.h"
#include "game_options.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "mouse_cursor.h"
#include "game_state.h"

// ---- Group H2a ----

// ---- from group draft H2b ----
int g_arcadeLapCounts[3] = {3, 6, 9};  // 0x4f6af8
int g_gameSettingsTextIds[6] = {150, 151, 152, 153, 23, 24};            // text ids of the six items [0x4f6b04]
// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.
// The constants of this file in the order the original has them in .rdata (0x4e155c..0x4e157c).
static const float kFirstRowY = 262.0f;      // 0x4e155c (.rdata in the original: read as constants)
static const float kRowStep = 42.0f;         // 0x4e1560
static const float kBackY = 610.0f;       // 0x4e1564
static const float kTitleX = 54.0f;   // 0x004e1568
static const float kTitleY = 142.0f;   // 0x004e156c
static const float kToggleWidth = 64.0f;      // 0x4e1570
static const float kListWidth = 350.0f;       // 0x4e1574
static const float kListX = 520.0f;   // 0x004e1578

static float g_settingsToggleX = kListWidth - kToggleWidth + kListX; // 0x508bd8: the toggles end where the list does

// FUNCTION: RALLYTROPHY 0x427600
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x427610
// SYMBOL: _$E29

// Moves item n up by 42 design pixels. The original reads kRowStep (0x4e1560) here; with that name the inline budget
// changes and LoadLayout is one byte longer, so the literal stays (one constant too many in this object).
#define RAISE_ITEM(n) \
    m_items[n]->SetTopLeft(Vec2(m_items[n]->GetTopLeft().x, m_items[n]->GetTopLeft().y - 42.0f)); \
    m_items[n]->SetBottomRight(Vec2(m_items[n]->GetBottomRight().x, m_items[n]->GetBottomRight().y - 42.0f))
ConfigKey g_gameSettingsMenuKeys[24] = {   // 0x4f6b20
    { "PlayersText_UpperLeft", CONFIG_VECTOR2 },
    { "PlayersText_LowerRight", CONFIG_VECTOR2 },
    { "DifficultyText_UpperLeft", CONFIG_VECTOR2 },
    { "DifficultyText_LowerRight", CONFIG_VECTOR2 },
    { "LapsText_UpperLeft", CONFIG_VECTOR2 },
    { "LapsText_LowerRight", CONFIG_VECTOR2 },
    { "LoadGameText_UpperLeft", CONFIG_VECTOR2 },
    { "LoadGameText_LowerRight", CONFIG_VECTOR2 },
    { "ContinueText_UpperLeft", CONFIG_VECTOR2 },
    { "ContinueText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "PlayersArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "PlayersArrow1_LowerRight", CONFIG_VECTOR2 },
    { "PlayersArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "PlayersArrow2_LowerRight", CONFIG_VECTOR2 },
    { "DifficultyArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "DifficultyArrow1_LowerRight", CONFIG_VECTOR2 },
    { "DifficultyArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "DifficultyArrow2_LowerRight", CONFIG_VECTOR2 },
    { "LapsArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "LapsArrow1_LowerRight", CONFIG_VECTOR2 },
    { "LapsArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "LapsArrow2_LowerRight", CONFIG_VECTOR2 },
};

// FUNCTION: RALLYTROPHY 0x427630
GameSettingsMenu::GameSettingsMenu()
{
    m_selected = 0;
    m_state = 0;
    difficultyTexts[0].text = GetText(9);
    difficultyTexts[1].text = GetText(10);
    difficultyTexts[2].text = GetText(11);
    lapCountTexts[0].text = "3";
    lapCountTexts[1].text = "6";
    lapCountTexts[2].text = "9";
    playerCountTexts[0].text = "1";
    playerCountTexts[1].text = "2";
    playerCountTexts[2].text = "3";
    playerCountTexts[3].text = "4";
    playerCountTexts[4].text = "5";
    playerCountTexts[5].text = "6";
}

// FUNCTION: RALLYTROPHY 0x427a50
// SYMBOL: ??_GGameSettingsMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x427a70
GameSettingsMenu::~GameSettingsMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x427b10
void GameSettingsMenu::Setup(Game* game)
{
    if (!m_state) {
        m_game = game;
        m_state = 1;
    }
}

// FUNCTION: RALLYTROPHY 0x427b30
void GameSettingsMenu::Release()
{
    if (m_state) {
        m_state = 0;
        m_game = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x427b40
// Limits the settings to what is unlocked, runs the screen and sets the number of laps. Returns -1 for back, 3 for load game, 4 for continue.
int GameSettingsMenu::Run(Game* game)
{
    Setup(game);
    maxDifficulty = 1;
    if ((g_race.arcadeMode && g_unlocks.arcadeExpert) || (!g_race.arcadeMode && g_unlocks.expert)) {
        maxDifficulty = 2;
    }
    if (g_options.difficulty > maxDifficulty) {
        g_options.difficulty = maxDifficulty;
    }
    if (m_selected == 2 && !g_race.arcadeMode) {
        m_selected = 1;
    }
    if (m_selected == 1 && g_race.gameMode == MODE_TIME_TRIAL) {
        m_selected = 0;
    }
    if (m_selected == 3 && g_race.gameMode != MODE_CHAMPIONSHIP) {
        m_selected = 0;
    }
    if (m_selected == 0 && g_race.arcadeMode) {
        m_selected = 1;
    }
    int result = Frame();
    if (g_race.arcadeMode) {
        g_race.lapCount = g_arcadeLapCounts[g_options.arcadeLapsOption];
    } else {
        g_race.lapCount = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x427c10
// The loop of the screen. Lines that the mode does not have are skipped and not drawn.
// Title colour goes through the inline SetColorObj(Color(...)) setter.
// The mouse test is two ifs, each with its own `clicked = 1` (VC6 merges them); that orders the clicked/sy slots.
// History: analysis/history/game_settings_menu.md
int GameSettingsMenu::Frame()
{
    int done = 0;
    Vec2 mouse;
    LoadLayout();
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    int clicked = 0;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !clicked) {
        m_game->Update();
        mouse = MouseState::cursor;
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            int hit = HitTest(mouse, 0, 5);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            done = 1;
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (g_keyPressed[VK_RETURN]) {
            if (m_selected == 5) {
                done = 1;
                continue;
            }
            if (m_selected == 4 || m_selected == 3) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
        }
        int hit = HitTest(mouse, 0, 5);
        if (hit != -1) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        int dir = 0;
        if (g_keyPressed[VK_DOWN]) {
            dir = 1;
        }
        if (g_keyPressed[VK_UP]) {
            dir--;
        }
        if (dir != 0) {
            m_game->Play(0);
        }
        m_selected += dir;
        for (;;) {
            int step = dir;
            if (hit != -1 && dir == 0) {
                step = 1;
            }
            int changed = 0;
            if (m_selected == 0 && g_race.arcadeMode) {
                m_selected = step;
                changed = 1;
            }
            if (m_selected == 2 && !g_race.arcadeMode) {
                m_selected = step + 2;
                changed = 1;
            }
            if (m_selected == 1 && g_race.gameMode == MODE_TIME_TRIAL) {
                m_selected = step + 1;
                changed = 1;
            }
            if (m_selected == 3 && g_race.gameMode) {
                m_selected = step + 3;
                continue;
            }
            if (!changed) {
                break;
            }
        }
        if (m_selected < 0) {
            m_selected = 5;
        } else if (m_selected > 5) {
            m_selected = 0;
        }
        int lr = 0;
        if (g_keyPressed[VK_LEFT]) {
            lr = -1;
        }
        if (g_keyPressed[VK_RIGHT]) {
            lr++;
        }
        if (dir != 0) {
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            g_mouseInput->SetPosition(&Vec2(cx * sx, cy * sy));
        }
        if (g_leftButtonPressed) {
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                done = 1;
                continue;
            }
            if (m_items[3]->Contains(*g_mouseInput->GetPosition()) && m_items[3]->enabled) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                m_game->Play(1);
                clicked = 1;
                continue;
            }
            if (m_items[6]->Contains(mouse) && m_items[6]->enabled) {
                lr--;
            }
            if (m_items[8]->Contains(mouse) && m_items[8]->enabled) {
                lr--;
            }
            if (m_items[10]->Contains(mouse) && m_items[10]->enabled) {
                lr--;
            }
            if (m_items[7]->Contains(mouse) && m_items[7]->enabled) {
                lr++;
            }
            if (m_items[9]->Contains(mouse) && m_items[9]->enabled) {
                lr++;
            }
            if (m_items[11]->Contains(mouse) && m_items[11]->enabled) {
                lr++;
            }
        }
        if (lr != 0) {
            switch (m_selected) {
            case 2:
                AdjustValue(&g_options.arcadeLapsOption, lr, 0, 2);
                break;
            case 1:
                AdjustValue(&g_options.difficulty, lr, 0, maxDifficulty);
                break;
            case 0:
                AdjustValue(&g_options.playerCount, lr, 1, 6);
                break;
            }
        }
        Game* game = m_game;
        game->UpdateVideo();
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(TextColors::title.value));
            text->scaleX = g_screenScale.x * 2.0f;
            text->scaleY = g_screenScale.y * 2.0f;
            switch (g_race.gameMode) {
            case 2:
                text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x37), 0, 1.0f, 1.0f);
                break;
            case 1:
                text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x36), 0, 1.0f, 1.0f);
                break;
            case 0:
                text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x35), 0, 1.0f, 1.0f);
                break;
            }
            text->SetScale(g_screenScale.x, g_screenScale.y);
            float y = kFirstRowY * sy;
            float x = sx * 54.0f;
            for (int i = 0; i < 6; i++) {
                if (i == 2) {
                    if (!g_race.arcadeMode) {
                        continue;
                    }
                } else if (i == 1) {
                    if (g_race.gameMode == MODE_TIME_TRIAL) {
                        continue;
                    }
                } else if (i == 3) {
                    if (g_race.gameMode) {
                        continue;
                    }
                } else if (i == 0) {
                    if (g_race.arcadeMode) {
                        continue;
                    }
                }
                int selected = (i == m_selected);
                Color col;
                col.value = selected ? TextColors::selected.value : TextColors::item.value;
                if (i == 5) {
                    y = kBackY * sy;
                }
                text->color.value = col.value;
                text->Print(g_renderDevice, x, y, GetText(g_gameSettingsTextIds[i]), 0, 1.0f, 1.0f);
                Vec2 pos;
                pos.x = g_settingsToggleX * g_screenScale.x;
                pos.y = y;
                switch (i) {
                case 2:
                    DrawToggle(text, lapCountTexts, pos.x, pos.y, kToggleWidth * sx, selected, g_options.arcadeLapsOption, 0, 2);
                    break;
                case 1:
                    pos.x = kListX * g_screenScale.x;
                    DrawToggle(text, difficultyTexts, pos.x, pos.y, kListWidth * sx, selected, g_options.difficulty, 0, maxDifficulty);
                    break;
                case 0:
                    DrawToggle(text, playerCountTexts, pos.x, pos.y, kToggleWidth * sx, selected, g_options.playerCount - 1, 0, 5);
                    break;
                }
                    y += kRowStep * sy;
            }
            int n = 4;
            if (g_race.gameMode == MODE_SINGLE_RALLY) {
                n = 3;
            } else if (g_race.gameMode == MODE_TIME_TRIAL) {
                n = 2;
            } else if (g_race.gameMode == MODE_SINGLE_STAGE) {
                n = 3;
            }
            g_game->DrawMenuFrame(1, n, 1, 1, 1, -1.0f);
            g_game->DrawBarSteps(kListX * g_screenScale.x, kFirstRowY * g_screenScale.y,
                                                    (kListWidth + 24.0f) * g_screenScale.x, (kRowStep - 6.0f) * g_screenScale.y, 2);
            DrawCursor(mouse);
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    DeleteItemRects();
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x4286d0
// Builds the 12 hit rectangles of gamesettingsmenu.ini (six lines, then two arrows for each of the first three), then disables the lines that
// g_race.arcadeMode and g_race.gameMode do not have and moves up those below them.
void GameSettingsMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(g_gameSettingsMenuKeys, 0x18);
    std::string path("data/menu/gamesettingsmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    rect = new UIRect(config.GetVector2("PlayersText_UpperLeft"), config.GetVector2("PlayersText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("DifficultyText_UpperLeft"), config.GetVector2("DifficultyText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("LapsText_UpperLeft"), config.GetVector2("LapsText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("LoadGameText_UpperLeft"), config.GetVector2("LoadGameText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("ContinueText_UpperLeft"), config.GetVector2("ContinueText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("BackText_UpperLeft"), config.GetVector2("BackText_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("PlayersArrow1_UpperLeft"), config.GetVector2("PlayersArrow1_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("PlayersArrow2_UpperLeft"), config.GetVector2("PlayersArrow2_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("DifficultyArrow1_UpperLeft"), config.GetVector2("DifficultyArrow1_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("DifficultyArrow2_UpperLeft"), config.GetVector2("DifficultyArrow2_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("LapsArrow1_UpperLeft"), config.GetVector2("LapsArrow1_LowerRight"));
    m_items.push_back(rect);
    rect = new UIRect(config.GetVector2("LapsArrow2_UpperLeft"), config.GetVector2("LapsArrow2_LowerRight"));
    m_items.push_back(rect);
    int i;
    if (g_race.arcadeMode) {
        for (i = 1; i < 5; i++) {
            RAISE_ITEM(i);
        }
        for (i = 0; i < 4; i++) {
            RAISE_ITEM(i + 8);
        }
        DisableItem(0);
        DisableItem(6);
        DisableItem(7);
    }
    if (g_race.gameMode == MODE_TIME_TRIAL) {
        for (i = 2; i < 5; i++) {
            RAISE_ITEM(i);
        }
        for (i = 0; i < 2; i++) {
            RAISE_ITEM(i + 10);
        }
        DisableItem(1);
        DisableItem(8);
        DisableItem(9);
    }
    if (g_race.gameMode) {
        RAISE_ITEM(4);
        DisableItem(3);
    }
    if (!g_race.arcadeMode) {
        for (i = 3; i < 5; i++) {
            RAISE_ITEM(i);
        }
        DisableItem(2);
        DisableItem(10);
        DisableItem(11);
    }
}

// FUNCTION: RALLYTROPHY 0x4293c0
// SYMBOL: ?insert@?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@QAEPAPAVUIRect@@PAPAV3@ABQAV3@@Z
// std::vector<UIRect*>::insert(it, x), instantiated by the rect pushes of 0x4286d0.

// ---- module end (H2a): the STL header statics' guard initialiser and atexit registration ----

// FUNCTION: RALLYTROPHY 0x429590
// SYMBOL: _$E37

// FUNCTION: RALLYTROPHY 0x4295b0
// SYMBOL: _$E36

// Empty or one-line members the linker folded with an identical function of another class.
