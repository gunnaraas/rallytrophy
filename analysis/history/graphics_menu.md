# Attempt history: src/graphics_menu.cpp (formerly src/unk_4295c0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x42a330 `int MenuScreen2A8::Frame()`

2026-12-04 rung 0: fixed 3 relocation targets (K * DAT_0056aea8/c scale used extern DAT_004e15xx constants, so the constant loads first)
Matched 2026-11-11: title colour through the inline SetColorObj(Color(...)) setter; where the item loop has a
(1, 1) scale object it is assigned in both arms of the selected test (reference-count slot rule, see NOTES).
Frame of the 9-row options screen (rows 0-7 sliders/selectors, row 8 Back; 16 arrow rects at m_items[9..24]).
Draw cases 7 and 6 are separate in source (VC6 tail-merges them); 400.0 is a plain static float.

## MenuScreen2A8::ApplyDetailSettings 0x42a210 (exact since 2026-12-23, iteration 332)

Moved unchanged from the comment above the function.

```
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
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4298c0: "Loading Graphicsmenu resources"

Setup 0x4298c0: with the log and the old plain stores with two step locals 2426 bytes instead of 2384. With SetX in the loop, as in the other menus, and
without the locals exact. The plain stores had stood in for the log.

## Notes moved from the source (2027-01-01)

### GraphicsMenu::ApplyDetailSettings, 0x42a210

EXACT with if / else. Traced (hooks 10728587, 107285f0, 10728ee5, 1072906a, 1072930f): any `>> 2 & 1` or `?:` form is one shift tree
before the unused-bits pass 0x1072865c, which drops a mask whose upper 24 bits nobody reads. With if / else that pass sees only a branch: it loads
the dword and narrows the test to its low byte; the branch becomes ((byte) >> 2) & 1 one pass later, and the byte's widening is the `and ecx,0xff`.

### GraphicsMenu::ApplyDetailSettings, the view distance

The original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal differently).

### GraphicsMenu::Frame, 0x42a330

col before sc (the original's unwind map has the 4-byte object in the lower slot, state 16, then the 8-byte one); same bytes.
