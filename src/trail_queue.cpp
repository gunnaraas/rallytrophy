// 2026-12-14 (TU split, iteration 172): third TU of the split (0x40b0c0..0x40b600, pair 0x40b8a0): Vec3 scale operator, the dynamically initialised HudVec2 globals (file-statics: only
// 2026-12-14 (TU split, iteration 172): read in this range) and the trail queue.
// Formerly src/unk_40b0c0.cpp.
#include <string>
#include <vector>
#include <windows.h>
#include "stage_sign.h"
#include "race.h"
#include "net_session.h"                 // 2026-12-15 (iteration 241): before rallytrophy.h, for unk_4303e0.h (the Game)
#include "rallytrophy.h"
// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers.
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
#include "scene_object.h"
#include "hud_layout.h"
#if 0 // 2026-12-19 (iteration 274): U40A850Query retired (the shared query is the TriCollector). Old line:
#include "shared_tri_collector_query.h"
#endif
#include "trail_queue.h"

float g_paceNoteGap = 16.0f;  // 0x4f2ffc


static inline int TrailFloatToInt(float value)
{
    int result;
    __asm {
        fld value
        fistp result
    }
    return result;
}
// FUNCTION: RALLYTROPHY 0x40b0c0
// SYMBOL: ??DScenePoint@@QBE?AU0@M@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??DVec3@@QBE?AV0@M@Z
Vec3 Vec3::operator*(float scale) const
{
    return Vec3(scale * x, scale * y, scale * z);
}

// 2026-12-19 (iteration 274): 0x40b0f0 is TriCollector's inline constructor emitted out of line for the dynamic initialiser of the shared
// query U40A850Pool::Shared (a TriCollector now); its marker moved to src/unk_40a640.cpp, where $E19 references it (the marker line
// for 0x40b0f0 stood above this definition: match.py reads marker lines inside `#if 0` too). Old text:
#if 0
U40A850Query::U40A850Query()
{
    mode = 0x11;
}
#endif

// Compiler-generated $E initialiser and atexit registration of this global.
// File-local view of the Game singleton (DAT_0056b0c8): the pace-note overlay sprite (Game::paceNotes in game.h).
// 2026-12-15 (iteration 200): the members of the former HudGameView now live in GameView (include/unk_481390.h):
//     Sprite* paceNotes;                 // 0x139488: data/global/overlay/pacenotes.tga
static HudVec2 g_paceNoteOrigin(512.0f, 100.0f);  // 0x5083d8
static HudVec2 g_paceNoteSize(64.0f, 64.0f);  // 0x5083d0

// FUNCTION: RALLYTROPHY 0x40b120
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x40b140
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x40b170
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x40b190
// SYMBOL: _$E25

static HudVec2 g_paceNoteCells[32] = {  // 0x5082d0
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
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x40b450
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x40b480
PaceNote::~PaceNote()
{
    int i = 0;
    do {
        if (sound[i] != -1) g_soundSystem->ReleaseSpeech(sound[i]);
        i++;
    } while (i < 4);
}

// FUNCTION: RALLYTROPHY 0x40b4e0
TrailQueue::TrailQueue()
{
    for (int i=0;i<4;i++) color[i].value = -1;
    Clear();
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
    quad[i][0].x = quad[i][3].x = g_paceNoteCells[corner].x;
    quad[i][0].y = quad[i][1].y = g_paceNoteCells[corner].y;
    float dx = quad[i][0].x;
    quad[i][1].x = quad[i][2].x = dx + 0.25f;
    float dy = quad[i][0].y;
    quad[i][2].y = quad[i][3].y = dy + 0.25f;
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
                    // 2026-12-24 (iteration 345): the original divides (the constant has its own place in .rdata, 0x4e13b0: VC6 names an unrounded reciprocal differently). Previous lines: commit e4b59d99.
                    float scaled = (float)age / 500.0f; // original: (age * 0.002) * 255, VC6 regroups the one-liner
                    scaled = scaled * 255.0f;
                    int a = TrailFloatToInt(scaled);
                    BYTE alpha = (BYTE)a;
                    // 2026-12-19 (iteration 277): Color::a (previous line `((BYTE*)&color[k])[3] = alpha;`: commit f85f30c).
                    color[k].a = alpha;
                    total += alpha;
                }
                else if (age > 0x1194)
                {
                    float scaled = (float)(age - 0x1194) / 500.0f;
                    scaled = scaled * 255.0f;
                    int delta = TrailFloatToInt(scaled);
                    // 2026-12-19 (iteration 277): Color::a (previous line `((BYTE*)&color[k])[3] = (BYTE)(0xff - delta);`: commit f85f30c).
                    color[k].a = (BYTE)(0xff - delta);
                    total += 0x1fe - (BYTE)(0xff - delta);
                }
                else {
                    // 2026-12-19 (iteration 277): Color::a (previous line `((BYTE*)&color[k])[3] = 0xff;`: commit f85f30c).
                    color[k].a = 0xff;
                    total += 0xff;
                }
                alive++;
            }
        }
    }
    if (alive == 0 || g_assists.paceNotesEnabled == 0) return;
    __int64 wideTotal = (unsigned int)total;
    float s = (float)wideTotal * (1.0f / 255.0f);
    if (s < 1.0f) s = 1.0f;
    int height, width, dimension;
    float h;
    Vec2 uv[4];
    float step;
    height = g_renderDevice->m_width;
    dimension = height;
    float ys = (float)dimension * (1.0f / 1024.0f);
    width = g_renderDevice->m_height;
    dimension = width;
    float xs = (float)dimension * (1.0f / 768.0f);
    uv[0].y = uv[1].y = g_paceNoteOrigin.y * xs;
    uv[2].y = uv[3].y = (g_paceNoteSize.y + g_paceNoteOrigin.y) * xs;
    float fade = (s - 1.0f) * g_paceNoteGap;
    float offset = (g_paceNoteSize.x * s + fade) * 0.5f;
    float y = g_paceNoteOrigin.x - offset;
    y *= ys;
    h = g_paceNoteSize.x * ys;
    step = g_paceNoteGap * ys + h;
    g_renderDevice->EnableLights(0);
    Sprite* spr = g_game->paceNotes;
    g_renderDevice->SetMaterial(spr);
    unsigned i = head;
    for (int n = 4; n; n--) {
        if (used[i]) {
            uv[0].x = uv[3].x = y;
            uv[1].x = uv[2].x = y + h;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `DAT_0056b0ac->vf66(uv, (HudPoint*)&quad[i][0], color[i], 1.0f, 1.0f);`: commit f85f30c).
            g_renderDevice->DrawTexturedQuad(uv, (Vec2*)&quad[i][0], color[i], 1.0f, 1.0f);
            y += step;
        }
        i = (i + 1) & 3;
    }
}

