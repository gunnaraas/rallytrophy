#define RT_FILE_CHUNK_HELPERS // File::AtEnd (see rallytrophy.h)
// Credits screen helpers (0x425d80-0x426690): global state and credit-text parser.
#include <string>
#include <vector>
#include <math.h>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "credits.h"
#include "menu_screen.h"
#include "bitmap_ops.h"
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
#include "debug_log.h"

// 0x5089b0: vector of credit lines (allocator byte, start, finish, end of storage)
// RunCredits is exact with g_creditLines.resize(0) when the input is cleared by an inline function (ClearInput, inferred):
// one inline site after the resize.
// The definitions without initialiser are in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. g_creditText has 512 bytes: nothing else uses the second half.
static char g_creditText[512];  // 0x5089d8
static char g_creditFlags[16];  // 0x5089c8
static int g_creditTextLength;  // 0x5089c4
static int g_creditFlagCount;  // 0x5089c0
static std::vector<CreditLine*> g_creditLines;  // 0x5089b0
int g_nextCredit;  // 0x5089a8
CreditLine* g_visibleCredits[25];  // 0x508944
float g_creditScroll;  // 0x508940

// FUNCTION: RALLYTROPHY 0x425d90
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x425db0
// SYMBOL: _$E20

// Credit text colours (compiler-generated $E initialiser and atexit registration).
Color g_creditColors[4] = { Color(0xffffffff), Color(0xff00c0ff), Color(0xffff0000), Color(0xfffbb44f) };  // 0x508930

// FUNCTION: RALLYTROPHY 0x425df0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x425e20
// SYMBOL: _$E25
void LoadCredits();
// The credits font is a WrappedGlyphFont (ctor 0x4a9520, dtor 0x4a95d0; include/bitmap_ops.h).

static inline void ClearInput()
{
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
    g_keyboardInput->ClearKeys();
}

// The credits screen: runs the lines of credits.txt upwards over a video, 1.5 lines per second and endlessly, until a click, Esc, Enter or Space.
// FUNCTION: RALLYTROPHY 0x425e50
// g_visibleCredits is a ring of 25 lines. Compute the ring index into a local first (`int idx = (slot + 1) % 25;`), then store
// g_creditLines[g_nextCredit++].
// The font string at 0x4f6940 is a guess (not read from rdata).
// History: analysis/history/credits.md
void Game::RunCredits()
{
    LoadCredits();
    BinkVideo* video = new BinkVideo("data/video/credits.bik", g_renderDevice, 0);
    video->EmptyStub();
    WrappedGlyphFont* text = new WrappedGlyphFont(g_renderDevice, "data/global/fonts/mpfont32ariel", g_screenScale.x, g_screenScale.y);
    int done = 0;
    int first = 1;
    g_keyboardInput->ClearKeys();
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    SwitchMusic(2, 0);
    Timer timer;
    timer.Reset();
    while (PumpMessages(0) && !done) {
        if (first) {
            first = 0;
            ClearInput();
        }
        Update();
        if (g_leftButtonPressed || g_keyPressed[VK_ESCAPE] || g_keyPressed[VK_RETURN] || g_keyPressed[VK_SPACE])
            done = 1;
        video->Update();
        timer.Update();
        float oldPos = g_creditScroll;
        g_creditScroll = timer.m_deltaSec * 1.5f + g_creditScroll;
        int now = FloatToInt((float)floor(g_creditScroll));
        int slot = FloatToInt((float)floor(oldPos));
        int crossed = now - slot;
        while (crossed > 0) {
            int idx = (slot + 1) % 25;
            g_visibleCredits[idx] = g_creditLines[g_nextCredit++];
            if (g_creditLines.begin() == 0 || !((unsigned)g_nextCredit < (unsigned)g_creditLines.size()))
                g_nextCredit = 0;
            crossed--;
            slot++;
        }
        while (g_creditScroll >= 25.0f)
            g_creditScroll -= 25.0f;
        if (g_renderDevice->BeginScene()) {
            video->Render(g_renderDevice);
            float head = g_creditScroll; head += 1.0f;
            float pos = head >= 25.0f ? head - 25.0f : head;
            int index = FloatToInt((float)floor(pos));
            double frac = (pos - floor(pos)) * -32.0;
            float x = g_screenScale.x; x *= 128.0f;
            float y = g_screenScale.y * frac;
            for (int n = 25; n != 0; n--) {
                CreditLine* line = g_visibleCredits[index % 25];
                if (line && line->text) {
                    const char* s = line->text;
                    unsigned c = g_creditColors[line->color].value;
                    text->color.value = c;
                    text->Print(g_renderDevice, x, y, s, 0, 1.0f, 1.0f);
                }
                index++;
                float step = g_screenScale.y; step *= 32.0f;
                y = step + y;
            }
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
    }
    delete video;
    delete text;
    for (unsigned i = 0; i < g_creditLines.size(); i++) {
        delete[] g_creditLines[i]->text;
        delete g_creditLines[i];
    }
    g_creditLines.resize(0);
    ClearInput();
}
void AddCreditLine();

// FUNCTION: RALLYTROPHY 0x4262b0
// Reads data/language/credits.txt byte by byte: '\n' flushes the line, '\\' makes the next byte a colour digit
// (collected in g_creditFlags), '\r' is skipped, anything else is line text.
// A free function without an argument: it never reads ecx, and it calls AddCreditLine without loading ecx, so neither is
// a member of Game.
void LoadCredits()
{
    g_creditLines.resize(0);
    memset(g_visibleCredits, 0, sizeof(g_visibleCredits));
    g_creditScroll = 0;
    g_nextCredit = 0;
    File file;
    file.Open("data/language/credits.txt", 0x81);
    g_creditText[0] = 0;
    g_creditTextLength = 0;
    g_creditFlagCount = 0;
    int escaped = 0;
    while (!file.AtEnd()) {
        char c = file.ReadByte();
        if (c == '\r')
            continue;
        if (c == '\n') {
            AddCreditLine();
            escaped = 0;
        } else if (escaped == 0) {
            if (c == '\\') {
                escaped = 1;
                continue;
            }
            g_creditText[g_creditTextLength++] = c;
        } else {
            g_creditFlags[g_creditFlagCount++] = c;
            escaped = 0;
        }
    }
    file.Close();
}

// Appends the line read so far to g_creditLines; the last colour digit (0..3) gives its colour.
// FUNCTION: RALLYTROPHY 0x4263f0
void AddCreditLine()
{
    CreditLine* line = new CreditLine;
    line->color = 0;
    line->pad = 0;
    line->text = 0;
    if (g_creditTextLength > 0) {
        line->text = new char[g_creditTextLength + 1];
        memcpy(line->text, g_creditText, g_creditTextLength);
        line->text[g_creditTextLength] = 0;
        DEBUG_LOG("[%i] %s", g_creditTextLength, line->text);
    }
    for (int i = 0; i < g_creditFlagCount; i++) {
        switch (g_creditFlags[i]) {
        case '0': line->color = 0; break;
        case '1': line->color = 1; break;
        case '2': line->color = 2; break;
        case '3': line->color = 3;
        }
    }
    g_creditTextLength = 0;
    g_creditFlagCount = 0;
    g_creditLines.push_back(line);
}


// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"
