// MenuScreen2A8 (0x4295c0-0x42c2af): the graphics/detail options screen at MenuManager+0x2a8. Map:
// analysis/range-4266c0.md module 3; class in include/unk_4295c0.h.
// Work groups: H3a (UIRect setters, lifecycle, Setup, detail apply, Run, module-end stubs; prefix H3a_).
#include "nullstr.h"
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "hud_prims.h"
#include "unk_4295c0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
#include "unk_445e80.h"
#include "unk_44ea60.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"

// ---- Group H3a ----
// UIRect's corner setters (called by GameScreen11A4's layout code 0x4286d0). The points are passed as POD pairs: the
// original has no EH frame for a by-value HudPoint (empty dtor).
struct H3a_Point {
    float x, y;
};
class H3a_Rect {
public:
    void SetTopLeft(H3a_Point p);       // 0x4295c0
    void SetBottomRight(H3a_Point p);   // 0x4295d0
    float left, top, right, bottom;
    int enabled;
};


// ---- from group draft H3b ----

// ---- from group draft H3c ----
// 2026-12-15 (iteration 203): H3c_Point is HudPointOut in include/hud_prims.h.
// 2026-12-15 (iteration 203): H3c_Rect is HudRectNew in include/hud_prims.h.
// A std::string (same layout) whose _Grow (0x402980) and _Eos (0x402960) stay out of line, as in the original.
// 2026-12-15 (iteration 203): H3c_String is PinnedString in include/hud_prims.h.

#pragma comment(linker, "/alternatename:??0H3c_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0H3c_Rect@@QAE@UH3c_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
struct H3c_RectVector {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value); // 0x4bc680
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const; // 0x414460
    UIRect** Ucopy(UIRect* const* f, UIRect* const* l, UIRect** d); // 0x424320
    void Ufill(UIRect** d, unsigned int n, UIRect* const& value); // 0x424350
    void Destroy(UIRect** f, UIRect** l); // 0x403130
    static void Construct(UIRect** p, UIRect* const& value); // 0x403140
    UIRect** CopyInline(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            Construct(out, *from);
        return out;
    }
    void FillInline(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            Construct(out, value);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            FillInline(out, 1, value);
            Ucopy(pos, last, out + 1);
            Destroy(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + SizeCall() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            Ucopy(pos, last, pos + 1);
            Ufill(last, 1 - (last - pos), value);
            for (UIRect** from = pos; from != last; ++from)
                *from = value;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            for (from = pos; from != pos + 1; ++from)
                *from = value;
            last += 1;
        }
    }
    UIRect** CopyDeep(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            alloc.construct(out, *from);
        return out;
    }
    void FillDeep(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            alloc.construct(out, value);
    }
    void DestroyInline(UIRect** from, UIRect** finish)
    {
        for (; from != finish; ++from)
            alloc.destroy(from);
    }
    // Keep the range operation separate, as std::fill is in the original header.
    static void AssignRange(UIRect** from, UIRect** finish, UIRect* const& value)
    {
        for (; from != finish; ++from)
            *from = value;
    }
    void PushBackFinal(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyDeep(first, pos, storage);
            FillDeep(out, 1, value);
            CopyInline(pos, last, out + 1);
            DestroyInline(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + Size() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            CopyDeep(pos, last, pos + 1);
            FillInline(last, 1 - (last - pos), value);
            AssignRange(pos, last, value);
            last += 1;
        } else {
            CopyInline(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            AssignRange(pos, pos + 1, value);
            last += 1;
        }
    }
};
#pragma comment(linker, "/alternatename:?Insert@H3c_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?SizeCall@H3c_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@H3c_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@H3c_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@H3c_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@H3c_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char H3c_RectVectorLayoutCheck[sizeof(H3c_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];

extern ConfigKey DAT_004f6e18[];

// Inline-budget ballast (as B3_Nop in unk_43f9e0.cpp): VC6 spends its inline budget from the last call site
// backwards, so these shift which push_back sites expand and how deeply.
static inline int H3c_Nop(int a) { return a + 1; }
#define H3c_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), \
                                     *(const HudPoint*)&config.GetVector2(lr)); \
        m_items.push_back(rect); \
    } while (0)

#define H3c_ADD_PENULTIMATE(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((H3c_RectVector*)&m_items)->PushBackExpanded(rect); \
    } while (0)

#define H3c_ADD_FINAL(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((H3c_RectVector*)&m_items)->PushBackFinal(rect); \
    } while (0)

// FUNCTION: RALLYTROPHY 0x4295c0
void H3a_Rect::SetTopLeft(H3a_Point p)
{
    left = p.x;
    top = p.y;
}

// FUNCTION: RALLYTROPHY 0x4295d0
void H3a_Rect::SetBottomRight(H3a_Point p)
{
    right = p.x;
    bottom = p.y;
}

// FUNCTION: RALLYTROPHY 0x4295f0
MenuScreen2A8::MenuScreen2A8()
{
    m_selected = 0;
}

// FUNCTION: RALLYTROPHY 0x429740
// SYMBOL: ??_GMenuScreen2A8@@UAEPAXI@Z
typedef void Generated_429740();

// FUNCTION: RALLYTROPHY 0x429760
MenuScreen2A8::~MenuScreen2A8()
{
    Release();
}

// Layout constants the original reads from .rdata as separate objects (literal * scale: fld const; fmul var).
static float H3a_firstY = 262.0f;      // 0x4e1594
static float H3a_step = 42.0f;         // 0x4e1598
static float H3a_textX = 54.0f;        // 0x4e159c
static float H3a_backY = 610.0f;       // 0x4e15b0

// FUNCTION: RALLYTROPHY 0x4298c0
// Plain stores in the label loop (not SetPos: its three inline calls spend VC6's inline budget) leave exactly the
// first eight string assigns out of line, as in the original.
void MenuScreen2A8::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float xs = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float ys = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    title = GetText(0x4d);
    textScaleX = xs * 32.0f;
    unk40 = -1;
    textScaleY = ys * 16.0f;
    items[0].text = GetText(0x4e);
    items[1].text = GetText(0x4f);
    items[7].text = GetText(0x50);
    items[6].text = GetText(0x51);
    items[5].text = GetText(0x52);
    items[2].text = GetText(0x53);
    items[3].text = GetText(0x55);
    items[4].text = GetText(0x54);
    items[8].text = GetText(0x18);
    values188[0].text = GetText(4);
    values188[1].text = GetText(5);
    values188[2].text = GetText(6);
    values1f4[0].text = GetText(4);
    values1f4[1].text = GetText(5);
    values1f4[2].text = GetText(6);
    values1f4[3].text = GetText(8);
    values284[0].text = GetText(3);
    values284[1].text = GetText(4);
    values284[2].text = GetText(5);
    values284[3].text = GetText(6);
    values284[4].text = GetText(8);
    onOff[0].text = GetText(2);
    onOff[1].text = GetText(1);
    values380[0].text = GetText(4);
    values380[1].text = GetText(6);
    values3c8[0].text = GetText(2);
    values3c8[1].text = GetText(4);
    values3c8[2].text = GetText(6);
    values434[0].text = GetText(2);
    values434[1].text = GetText(0x58);
    values434[2].text = GetText(0x5a);
    float y = H3a_firstY * ys;
    float x = H3a_textX * xs;
    float step = H3a_step * ys;
    for (int i = 0; i < 9; i++) {
        items[i].unk20 = -1;
        items[i].x = x;
        items[i].y = y;
        y += step;
    }
    Begin(game);
    items[8].y = H3a_backY * ys;
    LoadLayout();
}

extern int DAT_005012e4;               // nonzero: the device can render into textures
extern int DAT_005012f0;
extern int DAT_005012f4;               // render state 0xb (set when detail [6] is off)
// Screen-layout constants the original reads from .rdata (not literals), scaled by the screen size.
extern float DAT_004e15a8;   // 54.0f
extern float DAT_004e15ac;   // 142.0f
extern float DAT_004e15a0;   // 520.0f
extern float DAT_005012f8;             // draw distance

// original: FUN_0042a210
// NONMATCHING: RALLYTROPHY 0x42a210
// 161 vs 165 bytes: the original loads the caps dword and masks it (`mov ecx,[eax]; and ecx,0xff`); a BYTE cast gives
// xor/mov cl. Tried masks, BYTE/char/int bitfields (8-bit int bitfield: 162 bytes). Was an asm transcription until 2026-12-03.
// 2026-12-04 (size-gap pass, ~45 cycles): MSVC folds every `(x & 0xff) >> 2 & 1` spelling (locals, %/ forms, __forceinline helpers,
// volatile, store/reload, 8/16-bit bitfield structs) to `(x>>2)&1` (159 bytes) or a byte load (161). Only a non-inlined helper keeps the `and`.
// 2026-12-05 rung 10 (~60 bench compiles, nothing kept): no matched function in the exe has `mov r,[mem]; and r,0xff` except
// byte parameters (stack dwords, e.g. ByteToUnit 0x465e40). Still folded: 4-byte struct copies + BYTE member/bitfield,
// int locals, `%256`, `?1:0`, `!=0`, bool/char/enum/bitfield types, inline helpers with BYTE/int and shift-count params.
// 2026-12-08 rung 10 (~60 /FAs probe compiles, nothing kept): the `and 0xff` survives only when the masked word goes through a
// 4-byte STRUCT COPY (e.g. `union { DWORD w; Bits b; } u; u.w = caps & 0xff; Bits b = u.b; e4 = b.rt;` or an inline helper
// returning the bit struct by value): 163 bytes, exact instruction sequence, but VC6 puts the enregistered struct in eax
// (`mov eax,[eax]`, a3 store, [6] load hoisted; 49 bytes differ). It takes ecx, giving the original schedule byte for byte, only
// while eax (the GetCaps pointer) is still live, e.g. a later `caps[1]` read; dead uses, scopes, ctors, member helpers,
// refs, forceinline, int return, volatile, memcpy and bitfield-insert forms all stay eax or fold.
// 2026-12-08 (iteration 91, 5 more compiles, nothing kept): W{DWORD} struct deref copy, `c=(c&0xff)>>2`, `m=*c&0xff; m>>2&1`, `/4&1` all fold (158-159 bytes).
// 2026-12-09 rung 3 (~65 compiles, nothing kept): all 159 bytes (and folded): DWORD/int/unsigned locals with `&0xff` before or after a store/reload of e4, (BYTE)(c|0, ^0, <<0, *1, ~~c), (WORD)/(short) masks, `&0xfc`, `c<<24>>26`, `__int64` shift, `%2u`, `!=0`, `?1:0`, `&4>>2`. 161: `(BYTE)(c&0xffff)`, `(BYTE)(c+0)`. 166+: `%2` signed, shift-subtract forms.
// 2026-12-09 rung 9 (~5 compiles, nothing kept): 1.00 (0x428650, class numbers, 162 bytes) has the same `mov ecx,[eax]; and ecx,0xff; shr 2; and 1` and identical neighbours; only the SetRenderState vtable disp (0x7c disp8 -> 0x84 disp32, +3 bytes) and jump offsets differ, so no source edit between builds and no predecessor effect. Our 4-byte gap is only the xor/mov cl form; `/4%2`, `<<29>>31`, unsigned `&0xff>>2&1`, `!!(&4)` all unchanged.
// 2026-12-09 (iteration 112 merge, 16 compiles): `& 0xff`/`% 256`/`/ 4 & 1`/DWORD local/`(BYTE)(x >> 2)`/`& 0xff & 4`/unsigned:8 bitfield pun all fold the mask (159 bytes, 46); `*(BYTE*)`, `caps[0]`, BYTE local, LOBYTE, `& 4) != 0`, int/unsigned casts stay 161/38 (byte load); unsigned char `/ 4 % 2` and `% 2` 171/54.
// 2026-12-13 (iteration 130, rung 3b, ~19 compiles, nothing kept): volatile DWORD local 175 bytes, volatile DWORD* deref folds (159), volatile BYTE* 161/36 bytes, compound-assign chains on local or on DAT_005012e4, static const mask, <<24>>26, *0x4000000u>>28 (168), signed %2 (172): still fold to 159, or 161 byte load. Mask survives in no spelling.
// 2026-12-13 (iteration 132, rung 3b, ~55 compiles, nothing kept): `union{DWORD w; bits b;} u; u.w = *p & 0xff; e4 = u.b.rtt;` with a later volatile `p[1]` read (keeps eax live) gives the original sequence EXCEPT one extra `mov r,[eax+4]` (168 bytes, 32 differ, 1 insdiff hunk); `*(volatile DWORD*)&p[1];` with the plain `(*p&0xff)>>2&1` form folds the mask (162, 41). Without a live p the struct goes to eax (163, 49). Zero-code uses of p (`if(!p)` adds a test; `p-p`, `&0`, `p=0`, dead p[1] reads) are folded away and drop the liveness. Struct/bitfield/DWORD-struct copies, volatile union source, getbits() inline helper: 158-163. Lead: need a code-free use of the GetCaps pointer after the e4 store.
// 2026-12-13 (iteration 138, rung 3b, ~45 compiles, nothing kept): in-function CapsU union with a live-p use after the e4 store: only `*(volatile DWORD*)&p[1]` (168/32) and `*(volatile char*)(p+4)` (168/33) keep the original sequence, both with the extra `mov ecx,[eax+4]`; `if(p[1]==k)` 178, DAT_005012f0=(int)p 164/57, volatile p 173, p reused after a second GetCaps 170; non-volatile uses (`arg=p[0]`, `|(p[1]&0)`, `(void)q`, `arg=(int)p`, second union copy) fold to 159/46. Local-struct accessor (q) with `(w&0xff)>>2&1` 157/53; int m=c&0xff reused (m==k, arg=m, DAT_005012f0=c&0xff) 159-177. No code-free liveness found.
// 2026-12-13 (iteration 139, rung 3b, ~36 compiles, nothing kept): lever (s) sweep, N=1..12 initialised unused int locals at the top on (A) the committed source 161/38, (B) the CapsU union copy without volatile 159/46, (C) union plus volatile p[1] read 168/32: every N gave byte-identical results to N=0; no local-count reactor in this function.
// 2026-12-14 (iteration 167, rung 3b, ~0 compiles): read all 10 history lines; the function has no string/UI temporaries, member-order or constructor angles (only the caps byte), so the brief's fresh angles do not apply; stopped early, no new idea beyond the recorded mask/liveness work.
// 2026-12-15 (iteration 244, ~5 compiles, nothing kept): `DWORD* caps = GetCaps(); union { DWORD w; struct { unsigned a:1, b:1, rtt:1; } b; } u; u.w = *caps & 0xff; e4 = u.b.rtt;` gives the original register choice and order (value in ecx, `xor eax,eax` after the [6] load) with ONLY the `and ecx,0xff` folded (159 B, 46; one 6-byte hunk); `u.w = *caps; u.w &= 0xff;` folds the same; adding a bitfield-struct copy keeps the and but moves the value to eax (163, 49, as 2026-12-08). An 8-byte caps struct copy (DWORD+DWORD or BYTE members) loads the whole dword but folds the mask and adds `sub esp,8` (173, 58).
// 2026-12-16 (iteration 246, ~0 new compiles, nothing kept): caps type audit. RenderDevice::GetCaps() returns DWORD* (include/rallytrophy.h; 0x14 slot); the other readers are winmain.cpp 0x4a3390 (`GetCaps()[1] & 8`) and AutoDetectDetail 0x4a49b0 (`DWORD caps = *GetCaps(); caps & 2 / caps & 4`), both plain DWORD tests with no byte-sized member, so no caps struct/BYTE field is evidenced; a byte-sized first member would give `mov cl,[eax]`, not the dword load + and the original has. Lead for whoever owns include/: nothing to change there (the header cannot supply the `and`); the mask must come from a source form that stops VC6 narrowing `(x & 0xff) >> 2 & 1`, none of the 40+ recorded spellings does.
// 2026-12-22 (iteration 297, 3 compiles, nothing kept): rotation check of the struct-copy form (`CapsU u; u.w = *caps & 0xff; CapsBits bits = u.b; e4 = bits.rtt;`, 163/49: and kept, value in eax): a load/store probe before it or between the declarations leaves the value in eax (173-175 B), so the eax choice is not a rotation phase. In that form the [6] load is hoisted above the e4 store and takes ecx first; the original keeps the [6] load after the store.
// 2026-12-22 (iteration 303, traced): no inline call is judged in this function, so the inline budget plays no part. The mask is still open.
// 2026-12-22 (iteration 306, traced): the mask is dropped in the first global optimizer pass, where the shift sees the definition of its operand; it survives behind a struct copy.
// 2026-12-23 (iteration 322, ~20 variants, nothing kept): an inline accessor `DWORD Caps0()` (or a helper taking the caps by
// reference / pointer) with `(Caps0() & 0xff) >> 2` leaves ONLY the `and ecx,0xff` missing (value in ecx, xor after the load);
// struct-returning helpers on top of it lose the dword load. The mask is still folded in every one.
// 2026-12-23 (iteration 322, merge): the plain `(x & 0xff) >> 2 & 1` is kept now: 159 / 46 instead of 161 / 38, but registers and order are the original's and ONLY `and ecx,0xff` is missing
// (6 bytes; the other differing bytes are shifted jump targets). Scanned: 8 accessor forms x 16 mask and bit helpers, direct and through a local: the mask survives only through a one-element array or a
// bit-field struct copy, and then the value is in eax (18 lines).
void MenuScreen2A8::ApplyDetailSettings(int arg)
{
    // 2026-12-23 (iteration 322): the dword is loaded and masked as in the original (was `((BYTE)*DAT_0056b0ac->GetCaps() >> 2) & 1`, a byte load).
    DAT_005012e4 = ((*DAT_0056b0ac->GetCaps() & 0xff) >> 2) & 1; // bit 2: render-to-texture support
    DAT_005012f4 = DAT_00501418[6] == 0;
    DAT_0056b0ac->SetRenderState(0xb, DAT_005012f4);
    DAT_005012f0 = 0;
    float distance = DAT_00501418[0] * 0.01f;
    DAT_005012f8 = distance * 400.0f + 100.0f;
    if (!DAT_005012ec && DAT_00501418[5] >= 1) {
        DAT_00501418[5] = 0;
    }
    if (!DAT_005012e8 && DAT_00501418[5] >= 2) {
        DAT_00501418[5] = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x42a2c0
int MenuScreen2A8::Run(MenuGame* game, NetRace* net_)
{
    net = net_;
    Setup(game);
    if (DAT_005012e8) {
        unk4a4 = 2;
    } else if (DAT_005012ec) {
        unk4a4 = 1;
    } else {
        unk4a4 = 0;
    }
    int r;
    do {
        r = Frame();
    } while (r != -1);
    ApplyDetailSettings(0);
    return -1;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

struct LoopCol0 { int v; LoopCol0() {} ~LoopCol0() {} };
static float MS2A8_COLW = 400.0f; // value column width (non-const so the original fld K; fmul sx order is kept)

struct LoopSclQ { float x, y; LoopSclQ() {} ~LoopSclQ() {} };
// FUNCTION: RALLYTROPHY 0x42a330
// Title colour through inline SetColorObj(Color(...)); the (1, 1) scale object is assigned in both arms of the
// selected test. Frame of the 9-row options screen (rows 0-7 sliders/selectors, row 8 Back; 16 arrow rects at
// m_items[9..24]). Draw cases 7 and 6 are separate in source (VC6 tail-merges them); 400.0 is a plain static float.
// History: analysis/history/unk_4295c0.md
int MenuScreen2A8::Frame()
{
    int done = 0;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    int clicked = 0;
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    DAT_0056b0bc->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !clicked) {
        if (net) {
            net->ServiceNetwork();
        }
        m_game->Update();
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            for (int i = 0; i < 9; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                if (m_selected != i && m_items[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                    m_selected = i;
                }
            }
        }
        if (DAT_0057ba28[VK_ESCAPE]) {
            done = 1;
        }
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        if (DAT_0057ba28[VK_RETURN]) {
            if (m_selected == 8) {
                done = 1;
            } else {
                m_game->Play(1);
                clicked = 1;
            }
            continue;
        }
        int dir = 0;
        if (DAT_0057ba28[VK_DOWN]) {
            dir = 1;
        }
        if (DAT_0057ba28[VK_UP]) {
            dir--;
        }
        if (dir != 0) {
            m_game->Play(0);
            int sel = m_selected + dir;
            m_selected = sel;
            if (sel < 0) {
                m_selected = 8;
            } else if (sel >= 9) {
                m_selected = 0;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x +
                           (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y +
                           (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            SetCursorPos((int)(cx * sx), (int)(cy * sy));
        }
        for (int i = 0; i < 9; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_selected != i && m_items[i]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        dir = 0;
        if (DAT_0057ba28[VK_LEFT]) {
            dir = -1;
        }
        if (DAT_0057ba28[VK_RIGHT]) {
            dir++;
        }
        if (DAT_0057ba20) {
            HudPoint mouse = *(HudPoint*)&DAT_0057ba00;
            if (m_items[9]->Contains(mouse)) {
                dir--;
            }
            if (m_items[11]->Contains(mouse)) {
                dir--;
            }
            if (m_items[13]->Contains(mouse)) {
                dir--;
            }
            if (m_items[15]->Contains(mouse)) {
                dir--;
            }
            if (m_items[17]->Contains(mouse)) {
                dir--;
            }
            if (m_items[19]->Contains(mouse)) {
                dir--;
            }
            if (m_items[21]->Contains(mouse)) {
                dir--;
            }
            if (m_items[23]->Contains(mouse)) {
                dir--;
            }
            if (m_items[10]->Contains(mouse)) {
                dir++;
            }
            if (m_items[12]->Contains(mouse)) {
                dir++;
            }
            if (m_items[14]->Contains(mouse)) {
                dir++;
            }
            if (m_items[16]->Contains(mouse)) {
                dir++;
            }
            if (m_items[18]->Contains(mouse)) {
                dir++;
            }
            if (m_items[20]->Contains(mouse)) {
                dir++;
            }
            if (m_items[22]->Contains(mouse)) {
                dir++;
            }
            if (m_items[24]->Contains(mouse)) {
                dir++;
            }
            if (m_selected == 8) {
                done = 1;
                continue;
            }
        }
        if (dir != 0 && (unsigned)m_selected <= 7) {
            switch (m_selected) {
            case 0:
                AdjustVolume(&DAT_00501418[0], dir * 10);
                break;
            case 1:
                AdjustValue(&DAT_00501418[1], dir, 0, 3);
                break;
            case 7:
                AdjustValue(&DAT_00501418[2], dir, 0, 4);
                break;
            case 6:
                AdjustValue(&DAT_00501418[3], dir, 0, 4);
                break;
            case 5:
                AdjustValue(&DAT_00501418[4], dir, 0, 2);
                break;
            case 2:
                Toggle(&DAT_00501418[6], dir);
                break;
            case 3:
                Toggle(&DAT_00501418[7], dir);
                break;
            case 4:
                AdjustValue(&DAT_00501418[5], dir, 0, unk4a4);
                break;
            }
        }
        MenuGame* game = m_game;
        game->UpdateVideo();
        if (DAT_0056b0ac->BeginScene()) {
            DAT_0056b0ac->vf38(0);
            game->DrawVideo(0);
            text->SetColorObj(Color(DAT_00508bfc));
            text->scaleX = DAT_0056aea8 * 2.0f;
            text->scaleY = DAT_0056aeac * 2.0f;
            text->Print(DAT_0056b0ac, DAT_004e15a8 * DAT_0056aea8, DAT_004e15ac * DAT_0056aeac, GetText(0x3c), 0, 1.0f, 1.0f);
            text->SetScale(DAT_0056aea8, DAT_0056aeac);
            game->DrawLineBox(517.0f, 243.0f);
            HudPoint scale = *game->GetScale();
            for (int i = 0; i < 9; i++) {
                int selected = (i == m_selected);
                // 2026-12-15 (iteration 219, EH findings C): col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
                LoopCol0 col;
                LoopSclQ sc;
                if (selected) { col.v = DAT_00508c0c; sc.x = 1.0f; sc.y = 1.0f; }
                else { col.v = DAT_00508c04; sc.x = 1.0f; sc.y = 1.0f; }
                text->color.value = col.v;
                text->Print(DAT_0056b0ac, items[i].x, items[i].y, items[i].text.c_str(), 0, sc.x, sc.y);
                HudPoint pos;
                pos.x = DAT_004e15a0 * DAT_0056aea8;
                pos.y = items[i].y;
                switch (i) {
                case 0:
                    DrawSlider(pos.x, pos.y, DAT_00501418[0], m_selected == 0);
                    break;
                case 1:
                    DrawToggle(text, values1f4, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 1, DAT_00501418[1], 0, 3);
                    break;
                case 7:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 7, DAT_00501418[2], 0, 4);
                    break;
                case 6:
                    DrawToggle(text, values284, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 6, DAT_00501418[3], 0, 4);
                    break;
                case 5:
                    DrawToggle(text, values3c8, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 5, DAT_00501418[4], 0, 2);
                    break;
                case 2:
                    DrawToggle(text, values380, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 2, DAT_00501418[6], 0, 1);
                    break;
                case 3:
                    DrawToggle(text, onOff, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 3, DAT_00501418[7], 0, 1);
                    break;
                case 4:
                    DrawToggle(text, values434, pos.x, pos.y, MS2A8_COLW * sx, m_selected == 4, DAT_00501418[5], 0, unk4a4);
                    break;
                }
            }
            DAT_0056b0c8->DrawMenuFrame(1, 8, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DrawCursor(*DAT_0056b0c0->GetPosition());
            DAT_0056b0ac->EndScene();
            DAT_0056b0ac->Present();
        }
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    int r = m_selected;
    if (done || DAT_0057b9f4) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}

/* FUNCTION: RALLYTROPHY 0x42aee0 */
// Exact 5014-byte match / 251 relocations. Final two insertion helper boundaries are explicit.
// Local comparison and call audit: docs/analysis/graphics-menu-layout.md.
// original: FUN_0042aee0 (thiscall; graphics menu layout loader, called from 0x42a330)
void MenuScreen2A8::LoadLayout()
{
    Config config;
    UIRect* rect;
    config.Define(DAT_004f6e18, 0x32);
    PinnedString path("data/menu/graphicsmenu.ini");
    config.Load(path.c_str(), true, false, 0);
    H3c_ADD("ViewDistanceText_UpperLeft", "ViewDistanceText_LowerRight");
    H3c_ADD("TrackDetailText_UpperLeft", "TrackDetailText_LowerRight");
    H3c_ADD("AlphaBlendingText_UpperLeft", "AlphaBlendingText_LowerRight");
    H3c_ADD("FogText_UpperLeft", "FogText_LowerRight");
    H3c_ADD("ReflectionsText_UpperLeft", "ReflectionsText_LowerRight");
    H3c_ADD("EffectDetailText_UpperLeft", "EffectDetailText_LowerRight");
    H3c_ADD("ShadowDetailText_UpperLeft", "ShadowDetailText_LowerRight");
    H3c_ADD("OpponentDetailText_UpperLeft", "OpponentDetailText_LowerRight");
    H3c_ADD("BackText_UpperLeft", "BackText_LowerRight");
    H3c_ADD("ViewDistanceArrow1_UpperLeft", "ViewDistanceArrow1_LowerRight");
    H3c_ADD("ViewDistanceArrow2_UpperLeft", "ViewDistanceArrow2_LowerRight");
    H3c_ADD("TrackDetailArrow1_UpperLeft", "TrackDetailArrow1_LowerRight");
    H3c_ADD("TrackDetailArrow2_UpperLeft", "TrackDetailArrow2_LowerRight");
    H3c_ADD("AlphaBlendingArrow1_UpperLeft", "AlphaBlendingArrow1_LowerRight");
    H3c_ADD("AlphaBlendingArrow2_UpperLeft", "AlphaBlendingArrow2_LowerRight");
    H3c_ADD("FogArrow1_UpperLeft", "FogArrow1_LowerRight");
    H3c_ADD("FogArrow2_UpperLeft", "FogArrow2_LowerRight");
    H3c_ADD("ReflectionsArrow1_UpperLeft", "ReflectionsArrow1_LowerRight");
    H3c_ADD("ReflectionsArrow2_UpperLeft", "ReflectionsArrow2_LowerRight");
    H3c_ADD("EffectDetailArrow1_UpperLeft", "EffectDetailArrow1_LowerRight");
    H3c_ADD("EffectDetailArrow2_UpperLeft", "EffectDetailArrow2_LowerRight");
    H3c_ADD("ShadowDetailArrow1_UpperLeft", "ShadowDetailArrow1_LowerRight");
    H3c_Nop(1);
    H3c_ADD("ShadowDetailArrow2_UpperLeft", "ShadowDetailArrow2_LowerRight");
    H3c_Nop(1);
    H3c_ADD_PENULTIMATE("OpponentDetailArrow1_UpperLeft", "OpponentDetailArrow1_LowerRight");
    H3c_ADD_FINAL("OpponentDetailArrow2_UpperLeft", "OpponentDetailArrow2_LowerRight");
}

// FUNCTION: RALLYTROPHY 0x42c280
// SYMBOL: _$E23
typedef void Generated_42c280();

// FUNCTION: RALLYTROPHY 0x42c2a0
// SYMBOL: _$E22
typedef void Generated_42c2a0();
