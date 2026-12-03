#include <windows.h>
#include "unk_481390.h"
#include "rallytrophy.h"
#include "hud_layout.h"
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

// NONMATCHING: RALLYTROPHY 0x40b560
// Same size (23 bytes), 6 bytes differ: the original does lea eax,[ecx+0xa0] first and stores head before the used flags;
// memset(used) first gives the right size but the stores in the other order (memset after head = add ecx; 9 bytes).
void TrailQueue::Clear()
{
    memset(used, 0, sizeof(used));
}

// FUNCTION: RALLYTROPHY 0x40b580
void TrailQueue::Push(int corner, int t)
{
    int i = head;
    time[i] = t;
    used[i] = 1;
    quad[i][0] = quad[i][6] = DAT_005082d0[corner].x;
    quad[i][1] = quad[i][3] = DAT_005082d0[corner].y;
    float dx = quad[i][0];
    quad[i][2] = quad[i][4] = dx + DAT_004e13a4;
    float dy = quad[i][1];
    quad[i][5] = quad[i][7] = dy + DAT_004e13a4;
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
                    ((BYTE*)&color[k])[3] = alpha;
                    total += alpha;
                }
                else if (age > 0x1194)
                {
                    float scaled = (float)(age - 0x1194) * DAT_004e13b0;
                    scaled = scaled * DAT_004e13ac;
                    int delta = TrailFloatToInt(scaled);
                    ((BYTE*)&color[k])[3] = (BYTE)(0xff - delta);
                    total += 0x1fe - (BYTE)(0xff - delta);
                }
                else {
                    ((BYTE*)&color[k])[3] = 0xff;
                    total += 0xff;
                }
                alive++;
            }
        }
    }
    if (alive == 0 || DAT_00501478 == 0) return;
    __int64 wideTotal = (unsigned int)total;
    float s = (float)wideTotal * DAT_004e13a8;
    if (s < DAT_004e1348) s = 1.0f;
    int height, width, dimension;
    float h;
    HudPoint uv[4];
    float step;
    height = ((int*)DAT_0056b0ac)[1];
    dimension = height;
    float ys = (float)dimension * DAT_004e1358;
    width = ((int*)DAT_0056b0ac)[2];
    dimension = width;
    float xs = (float)dimension * DAT_004e1354;
    uv[0].y = uv[1].y = DAT_005083d8.y * xs;
    uv[2].y = uv[3].y = (DAT_005083d0.y + DAT_005083d8.y) * xs;
    float fade = (s - DAT_004e1348) * DAT_004f2ffc;
    float offset = (DAT_005083d0.x * s + fade) * DAT_004e138c;
    float y = DAT_005083d8.x - offset;
    y *= ys;
    h = DAT_005083d0.x * ys;
    step = DAT_004f2ffc * ys + h;
    DAT_0056b0ac->vf38(0);
    Sprite* spr = *(Sprite**)((BYTE*)DAT_0056b0c8 + 0x139488);
    DAT_0056b0ac->vf35(spr);
    unsigned i = head;
    for (int n = 4; n; n--) {
        if (used[i]) {
            uv[0].x = uv[3].x = y;
            uv[1].x = uv[2].x = y + h;
            DAT_0056b0ac->vf66(uv, (HudPoint*)&quad[i][0], color[i], 1.0f, 1.0f);
            y += step;
        }
        i = (i + 1) & 3;
    }
}

// FUNCTION: RALLYTROPHY 0x40b8d0
TimedLists::TimedLists()
{
}

// FUNCTION: RALLYTROPHY 0x40b930
TimedLists::~TimedLists()
{
}

// Entry payload: the handle at +4 is what Collect appends.
struct TimedItem {
    int unk0;
    int handle; // +0x4
};

static __forceinline void AddHandles(std::vector<TimedEntry>& v, GrowArray* out)
{
    for (std::vector<TimedEntry>::iterator it = v.begin(); it != v.end(); ++it)
        out->Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40b9b0
// History: second loop's slots drifted (9 bytes) with a pointer param; a reference local `o` for the second loop matches.
void TimedLists::Collect(GrowArray* out)
{
    AddHandles(b, out);
    GrowArray& o = *out;
    for (std::vector<TimedEntry>::iterator it = a.begin(); it != a.end(); ++it)
        o.Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40bb40
void TimedLists::InsertA(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = a.begin();
    while (it != a.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    a.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bd30
void TimedLists::InsertB(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = b.begin();
    while (it != b.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    b.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bf20
void TimedLists::PushC(int v)
{
    c.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c0d0
void TimedLists::PushD(int v)
{
    d.push_back(v);
}
