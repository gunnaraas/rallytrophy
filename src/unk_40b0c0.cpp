// 2026-12-14 (TU split, iteration 172): third TU of the split (0x40b0c0..0x40b600, pair 0x40b8a0): Vec3 scale operator, the dynamically initialised HudVec2 globals (file-statics: only
// 2026-12-14 (TU split, iteration 172): read in this range) and the trail queue.
#include <string>
#include <vector>
#include <windows.h>
#include "unk_40a7b0.h"
#include "unk_481390.h"
#include "unk_4843e0.h"                 // 2026-12-15 (iteration 241): before rallytrophy.h, for unk_4303e0.h (the Game)
#include "rallytrophy.h"
// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"
#include "scene_object.h"
#include "hud_layout.h"
#if 0 // 2026-12-19 (iteration 274): U40A850Query retired (the shared query is the TriCollector). Old line:
#include "unk_40a850_query.h"
#endif
#include "unk_40b560.h"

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
// FUNCTION: RALLYTROPHY 0x40b0c0
// SYMBOL: ??DScenePoint@@QBE?AU0@M@Z
// 2026-12-15 (iteration 223): ScenePoint is a typedef of Vec3; the symbol is now
// SYMBOL: ??DVec3@@QBE?AV0@M@Z
ScenePoint ScenePoint::operator*(float scale) const
{
    return ScenePoint(scale * x, scale * y, scale * z);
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
// File-local view of the Game singleton (DAT_0056b0c8): the pace-note overlay sprite (Game::paceNotes in unk_4303e0.h).
// 2026-12-15 (iteration 200): the members of the former HudGameView now live in GameView (include/unk_481390.h):
//     Sprite* paceNotes;                 // 0x139488: data/global/overlay/pacenotes.tga
static HudVec2 g_paceNoteOrigin(512.0f, 100.0f);  // 0x5083d8
static HudVec2 g_paceNoteSize(64.0f, 64.0f);  // 0x5083d0

// FUNCTION: RALLYTROPHY 0x40b120
// SYMBOL: _$E18
void Anchor40b120();

// FUNCTION: RALLYTROPHY 0x40b140
// SYMBOL: _$E20
void Anchor40b140();

// FUNCTION: RALLYTROPHY 0x40b170
// SYMBOL: _$E23
void Anchor40b170();

// FUNCTION: RALLYTROPHY 0x40b190
// SYMBOL: _$E25
void Anchor40b190();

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
void Anchor40b1c0();

// FUNCTION: RALLYTROPHY 0x40b450
// SYMBOL: _$E30
void Anchor40b450();

// FUNCTION: RALLYTROPHY 0x40b480
SurfaceZone::~SurfaceZone()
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
    quad[i][1].x = quad[i][2].x = dx + DAT_004e13a4;
    float dy = quad[i][0].y;
    quad[i][2].y = quad[i][3].y = dy + DAT_004e13a4;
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
                    // 2026-12-19 (iteration 277): Color::a (previous line `((BYTE*)&color[k])[3] = alpha;`: commit f85f30c).
                    color[k].a = alpha;
                    total += alpha;
                }
                else if (age > 0x1194)
                {
                    float scaled = (float)(age - 0x1194) * DAT_004e13b0;
                    scaled = scaled * DAT_004e13ac;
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
    if (alive == 0 || g_paceNotesEnabled == 0) return;
    __int64 wideTotal = (unsigned int)total;
    float s = (float)wideTotal * DAT_004e13a8;
    if (s < DAT_004e1348) s = 1.0f;
    int height, width, dimension;
    float h;
    HudPoint uv[4];
    float step;
    height = ((int*)g_renderDevice)[1];
    dimension = height;
    float ys = (float)dimension * DAT_004e1358;
    width = ((int*)g_renderDevice)[2];
    dimension = width;
    float xs = (float)dimension * DAT_004e1354;
    uv[0].y = uv[1].y = g_paceNoteOrigin.y * xs;
    uv[2].y = uv[3].y = (g_paceNoteSize.y + g_paceNoteOrigin.y) * xs;
    float fade = (s - DAT_004e1348) * DAT_004f2ffc;
    float offset = (g_paceNoteSize.x * s + fade) * DAT_004e138c;
    float y = g_paceNoteOrigin.x - offset;
    y *= ys;
    h = g_paceNoteSize.x * ys;
    step = DAT_004f2ffc * ys + h;
    g_renderDevice->vf38(0);
    Sprite* spr = g_game->paceNotes;
    g_renderDevice->vf35(spr);
    unsigned i = head;
    for (int n = 4; n; n--) {
        if (used[i]) {
            uv[0].x = uv[3].x = y;
            uv[1].x = uv[2].x = y + h;
            // 2026-12-19 (iteration 277): the RenderDevice (previous line `DAT_0056b0ac->vf66(uv, (HudPoint*)&quad[i][0], color[i], 1.0f, 1.0f);`: commit f85f30c).
            g_renderDevice->DrawTexturedQuad(uv, (HudPoint*)&quad[i][0], color[i], 1.0f, 1.0f);
            y += step;
        }
        i = (i + 1) & 3;
    }
}

