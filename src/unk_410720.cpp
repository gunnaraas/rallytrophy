// StageScene::LoadEffect (0x410720): picks the river/waterfall/water material effect for a mesh by name.
#include <windows.h>
#include <string.h>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_47c460.h"
#include "unk_476490.h"
#include "unk_46fa80.h"
#include "unk_474c50.h"
#include "unk_40c830.h"
#include "unk_410720.h"

extern ConfigKey DAT_004f3b50[];   // Fx1UVScale, Fx1UVSpeed, Fx2UVScale, Fx2UVSpeed (4)
extern ConfigKey DAT_004f3b70[];   // Fx1UVScale, Fx1UVSpeed (2)
extern ConfigKey DAT_004f3b80[];   // FxAnimSpeed, FxUVScale, Fx1UVSpeed, Fx2UVSpeed (4)
extern char DAT_004e1344[];
extern "C" int __cdecl FUN_004ce290(const char* a, const char* b);   // case-insensitive compare

#define LOADER ((TextureLoader*)((BYTE*)this + 0xd4))
#define AT(T, o) (*(T*)((BYTE*)this + (o)))

static __forceinline const char* MatName(int* m)
{
    const char* n = (const char*)m[0x2a];
    if (!n) n = DAT_004e1344;
    return n;
}

static __forceinline void S4(int* m, int a, int b, int c, int d, int v) { m[a] = v; m[b] = v; m[c] = v; m[d] = v; }
static __forceinline void S2(int* m, int a, int b, int v) { m[a] = v; m[b] = v; }
// original: FUN_00410720
// NONMATCHING: RALLYTROPHY 0x410720
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("loading lake textures") at the top of the water-texture block (1.00 position): no byte changes (2112/895), not kept.
// Merge review 2026-12-09: merged the waterfall-first arm order only (else-if chain kept, plain return kept): 2101 bytes, insdiff 472 -> 305. NOT merged: plain ifs for the name tests (95 lines with the field-pointer read, 126 without) run compares the original skips (it jumps to the join after a match), and the `const char** pn` field-pointer read in MatName is a one-use pun (steering; 259 with the else-if chain).
// Tried 2026-10-30 night: p reads via volatile pointer (PV) + kindv re-read in waterfall block gave 167->126; kind still not in edi (any non-volatile kind folds the cascade), 2-3 block store order/ push 0x30 placement and Vec2 copy order differ.
// Tried 2026-11-01 re-pass: kind re-read as local in waterfall cmp, shared goto STORE tail for the 3 TexScroller blocks (126->106); address-taken/volatile-ptr kind, volatile-store kind, water-block tail variants no help; still differs: kind not in edi in prologue/cascade, 2/3-river store order (zero stores sit before ds loads in original), water block own store tail merges here, name-string ctor Vec2 copy order.
// 2026-11-16 r26: water loop `int lo = i % 10;` first + `slot[i] =` (idiom: remainder before quotient, no slot++) 106->89 insns, loop now exact; reorder.py found nothing; river2 local texture loads, kind0/kindv init orders (3+3 variants) worse.
// 2026-11-17 (89 insns, unchanged): hunks are a consequence of kind not in edi (ours puts const 5 in edi in river2); no lever: store-group helpers (Z4/F2/Z2/T/O4), early t0/t1 loads, kind re-read/reassign/merged with kind0, m[] group reorders, (kind^5)==0 all 89-104.
// 2026-11-18: H2/H1 retried: `register int kind`, split decl/assign, `kind = kindv; kindv = kind`, switch(kind) all 192/192/193/499 vs baseline 192 (no gain); H3 not reached.
// 2026-11-18 round 2: S1/S2/S4 __forceinline store-group helpers (1.0 x4, 0xf x2, zero x4, zero x2; water 3 groups; waterfall left flat, helpers there +2) 192 -> 166 (raw 172); source order of independent stores is ignored by VC6 (all 120 permutations equal); remaining = kind-in-edi, m[0]/m[1] load + 0xf reg (ecx vs eax), water/waterfall tail merge.
// 2026-11-18 water-tail pass (30 compiles): the two tails are not identical in the original (A: reload,store; B: reload,xor,store) so VC6 cannot merge them; ours merges the water store into the shared STORE tail. Direct PV[5]=new, p[5]=, typed/volatile store casts, StageAnimator* w, MkW forceinline helper, return/goto END in arm, explicit if(w)/else store 0 (+11..+33 bytes, epilogue duplicated), hand-expanded operator new, own PV[5]=new per scroller site (+33): all 172 raw/-17 or worse. Gap unchanged.
// 2026-11-18 LEVER8: one variable `kind` (init m[0x2f], stored to kindv, re-assigned `kind = kindv` inside each waterfall/water arm and again after the waterfall load block) puts kind in edi like the original; PV = plain p (param is already a stack slot). 2111/911 -> 2112/895 bytes (2110/890 with `kind==2` at the sx select but gap 18).
// 2026-12-08 (iteration 81, j6, ~45 compiles): call and store counts equal the original (46 calls, 83 [esi] stores), so no missing statement; the 16-byte gap is the water block's private tail pair (A: reload,store,jmp END; B: reload,xor,store,jmp END) which ours merges into the shared STORE tail: cross-jump runs after register allocation and merges when regs match (ours ecx, original water ecx / shared edx), and the shared reg flips with the register rotation after the river/waterfall texture loads (original loads tex1/tex2 late into eax/ecx with 0xf in ecx; ours hoists tex2 into edx and 0xf into eax). No effect: return/volatile/typed store on the water arm, kind in an int[1] or ref-helper (threads the cascade, +55), kind==2 at the sx select (2110/890, kept), kind reassign moved/removed (+45), tex-load source positions, sx/vx order in the arms, ternary cascade.
// 2026-12-08 steering cleanup: removed volatile `namep` (raw 0xa8 pointer, now m[0x2a] re-read like the other m[] fields) and `volatile int kindv` (plain `kind = 2/3/6`): 2110/890 differing -> 2101/1281. The kindv spill bought the cascade-join reload and ~390 bytes; restore if the rest ever matches.
// 2026-12-08 natural-form pass (4 compiles): MatName(m) forceinline helper for the name-or-default read + else-if cascade: 1281 -> 1278; a break-out cascade gave the same; kind stays unspilled (cascade still threaded).
// 2026-12-08 (iteration 85, n5, ~20 compiles): waterfall block moved last under `if (kind != 2 && kind != 3) { 4/5/6 chain } else { waterfall }` (the original lays the river/water blocks out first, waterfall last, with cmp 2/3 je W): 2101/1278 -> 2107/1260. Kind still threaded through the cascade (arm kind=2 falls straight into the waterfall block) where the original joins and reloads edi from [esp+0x10]; no effect: forceinline EffectKind() helper with single or multiple returns (2098..2143), goto KIND join, struct/int[1]/unsigned/long kind, copy `k2 = kind`. Only volatile blocks the threading.
// 2026-12-09 (iteration 102, w6, ~80 compiles): insdiff --norm 472 -> 95 (2107 -> 2155 bytes, 1260 -> 1261 differing). Two levers: (1) MatName reads the name through a field pointer (`const char** pn`, `*pn ? *pn : default`): VC6 no longer keeps m[0x2a] in edi across the three compares and reloads it per arm like the original (alone 472 -> 313 with else-if); (2) the cascade as three plain ifs and the waterfall block first in source (`if (kind == 2 || kind == 3)`): the layout now matches the original (waterfall block physically last, EH states waterfall 0/1, river1 2/3, river2 4/5, water 6/7). Left: arm 1/2 fall through into the next test (original jmps to the join, but any else-if/goto/do-while/ternary/forceinline-cascade threads the compare away again, 313-318), water arm A/B tails duplicate the epilogue instead of `jmp END` (return/goto END in the arm: no effect), zero-store group scheduling in the river/waterfall blocks. `(unsigned)(kind - 2) > 1` in the else-if form gives 87 but changes the compare shape and the EH state order: not kept. Switch forms 388-497.
// 2026-12-14 (iteration 146, rung 3b, ~42 compiles): insdiff --norm 305 -> 97 (2101 -> 2155 bytes, 1278 -> 1261 differing): cascade back to plain ifs (waterfall-first layout) and MatName reads the name twice through a file-local typed view (MatNameView, no local: VC6 reloads it per compare like the original); GetVector2 results copied by typed fields instead of the EffectUV pun (same code). No effect: else-if with the view (261), flat or reordered river store groups (97-117), tex loads before/after stores, water arm goto END/return variants (A/B tails still clone the epilogue, the +27 bytes), y-before-x or by-value Vec2 copies. Left: arms 1/2 fall into the next compare instead of jmp to the join, river tex-load/0xf register rotation, water tail epilogue clones.
// Merge review 2026-12-14 (iteration 146): kept only the typed ConfigVector2 field copies (de-pun of *(EffectUV*)&): 2101 -> 2107 bytes, 1278 -> 1246 differing, 306 lines. NOT merged again: plain ifs for the name tests (the original jumps to the join after a match; see the 2026-12-09 review) and the MatNameView double read (2167 bytes / 1077 / 259 lines with the else-if chain; a pun view, steering while not exact); the water-arm `return;` is kept.
// 2026-12-14 (iteration 154, rung 3b, ~42 compiles): MatName as `n = name; if (!n) n = default; return n;` and river1 texture loads moved after the tail stores: insdiff --norm 431 -> 412 lines, 1246 -> 1245 differing (2107 bytes unchanged). No effect or worse: C-style `else kind = m[0x2f]` (2098/1298), `!call` tests, double-read MatName via m[] (same as base), field-pointer volatile read (2167/1097/348, steering), river/waterfall TexScroller args read directly (2046..2095, +20 lines), river2 loads late (1253), reversed river tail stores (1239 bytes but 429 lines), waterfall loads late/mid (2159 / same), water m[1] moves, kind==3 selector, unsigned kind. Left: kind not in edi (name reload per compare), arms 1/2 fall into the next compare, water tail epilogue clones.
#define PV p
void StageScene::LoadEffect(int* p)
{
    int* m = (int*)p[0];                               // the mesh's material
    int kind = m[0x2f];
    if (FUN_004ce290("waterfall_1", MatName(m)) == 0) kind = 2;
    else if (FUN_004ce290("waterfall_2", MatName(m)) == 0) kind = 3;
    else if (FUN_004ce290("water", MatName(m)) == 0) kind = 6;

    TexScroller* s;

    if (kind == 2 || kind == 3) {
        if (AT(int, 0x85c) == 0) {
            AT(Texture*, 0x860) = LOADER->Load("data/global/effects/waterfall_1.tga", 0x40);
            AT(Texture*, 0x864) = LOADER->Load("data/global/effects/waterfall_2.tga", 0x40);
            AT(int, 0x85c) = 1;
            Config cfg;
            cfg.Define(DAT_004f3b50, 4);
            cfg.Load("data/global/effects/waterfall.ini", true, false, 0);
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508438.x = v.values[0]; DAT_00508438.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVScale"); DAT_00508430.x = v.values[0]; DAT_00508430.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508428.x = v.values[0]; DAT_00508428.y = v.values[1]; }
            { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_00508420.x = v.values[0]; DAT_00508420.y = v.values[1]; }
        }
        m[0x18] = 0x3f800000; m[0x19] = 0x3f800000; m[0x1a] = 0x3f800000; m[0x1b] = 0x3f800000;
        m[0x26] = 0xf; m[0x1c] = 0; m[0x1d] = 0; m[0xe] = 0xf;
        m[0x1e] = 0; m[0x1f] = 0; m[0x10] = 0; m[0x11] = 0;
        m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
        m[0] = AT(int, 0x860);
        m[1] = AT(int, 0x864);
        float sx, sy, vx, vy;
        if (kind == 2) {
            sx = DAT_00508438.x; sy = DAT_00508438.y;
            vx = DAT_00508428.x; vy = DAT_00508428.y;
        } else {
            sx = DAT_00508430.x; sy = DAT_00508430.y;
            vx = DAT_00508420.x; vy = DAT_00508420.y;
        }
        s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
        goto STORE;
    } else {
        if (kind == 4) {
            if (AT(int, 0x868) == 0) {
                AT(Texture*, 0x86c) = LOADER->Load("data/global/effects/river1_1.tga", 0x40);
                AT(Texture*, 0x870) = LOADER->Load("data/global/effects/river1_2.tga", 0x40);
                AT(int, 0x868) = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river1.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508418.x = v.values[0]; DAT_00508418.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508410.x = v.values[0]; DAT_00508410.y = v.values[1]; }
            }
            S4(m, 0x18, 0x19, 0x1a, 0x1b, 0x3f800000);
            S2(m, 0x26, 0xe, 0xf);
            S4(m, 0x1c, 0x1d, 0x10, 0x11, 0);
            S2(m, 0x1e, 0x1f, 0);
            m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
            m[0] = AT(int, 0x86c);
            m[1] = AT(int, 0x870);
            float sx, sy, vx, vy;
            sx = DAT_00508418.x; sy = DAT_00508418.y; vx = DAT_00508410.x; vy = DAT_00508410.y;
            s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 5) {
            if (AT(int, 0x874) == 0) {
                AT(Texture*, 0x878) = LOADER->Load("data/global/effects/river2_1.tga", 0x40);
                AT(Texture*, 0x87c) = LOADER->Load("data/global/effects/river2_2.tga", 0x40);
                AT(int, 0x874) = 1;
                Config cfg;
                cfg.Define(DAT_004f3b70, 2);
                cfg.Load("data/global/effects/river2.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVScale"); DAT_00508408.x = v.values[0]; DAT_00508408.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_00508400.x = v.values[0]; DAT_00508400.y = v.values[1]; }
            }
            S4(m, 0x18, 0x19, 0x1a, 0x1b, 0x3f800000);
            S2(m, 0x26, 0xe, 0xf);
            S4(m, 0x1c, 0x1d, 0x10, 0x11, 0);
            m[0] = AT(int, 0x878);
            m[1] = AT(int, 0x87c);
            S2(m, 0x1e, 0x1f, 0);
            m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0x12] = 0; m[0x13] = 0x3f000000;
            float sx, sy, vx, vy;
            sx = DAT_00508408.x; sy = DAT_00508408.y; vx = DAT_00508400.x; vy = DAT_00508400.y;
            s = new TexScroller((DynamicMesh*)PV, sx, sy, vx, vy);
            goto STORE;
        } else if (kind == 6) {
            if (AT(int, 0x880) == 0) {
                int len = strlen(DAT_004f3ba0);
                AT(int, 0x880) = 1;
                Texture** slot = (Texture**)((BYTE*)this + 0x884);
                for (int i = 0; i < 0x20; i++) {
                    int lo = i % 10;
                    DAT_004f3ba0[len - 6] = (char)(i / 10) + '0';
                    DAT_004f3ba0[len - 5] = (char)lo + '0';
                    slot[i] = LOADER->Load(DAT_004f3ba0, 0x40);
                }
                AT(int, 0x904) = AT(int, 0x884);
                Config cfg;
                cfg.Define(DAT_004f3b80, 4);
                cfg.Load("data/global/effects/water.ini", true, false, 0);
                { const ConfigVector2& v = cfg.GetVector2("FxUVScale"); DAT_005083f8.x = v.values[0]; DAT_005083f8.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx1UVSpeed"); DAT_005083f0.x = v.values[0]; DAT_005083f0.y = v.values[1]; }
                { const ConfigVector2& v = cfg.GetVector2("Fx2UVSpeed"); DAT_005083e8.x = v.values[0]; DAT_005083e8.y = v.values[1]; }
                DAT_005083e0 = cfg.GetFloat("FxAnimSpeed");
            }
            S4(m, 0x19, 0x18, 0x1a, 0x1b, 0x3f800000);
            S4(m, 0x1d, 0x1c, 0x1e, 0x1f, 0);
            S4(m, 0x11, 0x10, 0x12, 0x13, 0x3f800000);
            m[0x26] = 0xf; m[0x27] = 2; m[6] = 5; m[7] = 6; m[9] = 4; m[0x28] = 0; m[0xe] = 0x18;
            m[1] = AT(int, 0x904);
            WaterAnimator* w = new WaterAnimator((DynamicMesh*)PV, (WaterOwner*)this, DAT_005083e0,
                                                 (Vec2*)&DAT_005083f8, (Vec2*)&DAT_005083f0, (Vec2*)&DAT_005083e8);
            PV[5] = (int)w;
            return;
        }
    }
    return;
STORE:
    PV[5] = (int)s;
}
