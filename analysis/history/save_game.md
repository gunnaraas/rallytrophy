# Attempt history: src/save_game.cpp (formerly src/unk_44d260.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x44d260 `void SaveGame::SaveSlot(int slot)`

Matched 2026-11-11: the itoa buffer is `char buf[2]` at function scope (not in a nested block); that gives the
original slot map (buffer at esp+0x12, file at 0x18, magic at 0x1c). Per-branch `RaceMode* race` locals fix
the register allocation.

## 0x44e3e0 `void SlotStore::SaveRelay(char level, char advance)`

Was: NONMATCHING
2026-11-17 (~17 compiles, 41 insns unchanged): 10 size-sum groupings (canonicalised, never lea [ebx+ecx]), stage-store placement incl. a SetStage helper, hoisted out: no gain.
The original copies each per-player 10-dword block through a stack temporary (frame 0x3c); VC6 elides the temporary
here (no source form found), so the frame is 0x28 smaller; the rest of the body is the same shape.
Tried 2026-10-30 night: 14 variants (local/block-scope/volatile-pointer stats copies, struct assign vs memcpy, size-sum load orders); VC6 still reads the 2nd copy from the player block (not the stack temp) and spills the buffer differently, so 51 insns remain.
2026-11-15 r18: `out = buffer + 0x5a5` hoisted above the header memcpy and `snap` taken right after the stage store (51 -> 41 insns differ, 616 -> 619 bytes); size-sum load order and stats stack temp (non-volatile forms are elided, 52) still open.
2026-11-18: snap before stage store 62->76 norm (worse); n0 local/n1/n2/s01 sum forms all 62 (canonicalised); out after header memcpy 67; block1 `memcpy(.., n0*4); out += n0*4` (no n0<<=2) gives norm 50 but frame 0x40/627 bytes/raw 112 vs 82 (kept n0<<=2: 619 bytes).
Tried 2026-10-31 re-pass: 25 more variants (struct assign, by-value forceinline getter/param, SC copy-ctor class, volatile pointer/field barriers, per-player pointer local); only plain temps get elided (57 insns), volatile temp keeps 51, volatile self-store after memcpy 50 but still re-reads the player block for copy 2; remaining diffs are buffer spill [esp+0x5c] and size-sum load order (n2 loaded first here), too many for permute.
2026-12-03: 10 more size-sum load orders (n1 first, all-locals, reassociated) and 5 stats-copy forms (struct assign, volatile pointer views, pointer local): no gain (42 insns, 619 bytes; non-volatile struct forms elide the temp -> 604 bytes).
2026-12-03 follow-up: stats type with empty inline dtor (struct assign / memcpy / by-value getter, forceinline or not, 5 forms): dtor + assign still elided (604 bytes); getter forms keep the temp but VC6 re-reads the player block for copy 2 (627 bytes, 99 insns). No gain.
2026-12-04 (rung 10, ~110 compiles): 402 -> 0 bytes, exact. Three source facts: (1) ONE function-scope `FB3_Stats tmp` filled by an element loop through a `Player* p` local and written with memcpy (the LoadRelay lever; memcpy/struct-assign into the temp is elided, the loop is turned into rep movs after the temp is fixed); (2) the three size blocks read `snap->size[k]` uniformly (no `n0` local: VC6 CSEs size[0] into ebx itself, giving the original `lea edx,[ebx+ecx]` sum); `out` taken after the header memcpy; (3) the snapshot pointer as a separate dword-offset statement before the stage store (fakematch-commented). No-ops: 12 size-sum orders, unsigned/sizeof types, slot forms, inline snapshot/stage helpers.

## 0x44e960 `void SaveGame::FillHeader()`

Was: 195/195 bytes, 22 differ: original keeps the game pointer in esi (loaded before the localPlayers branch) and stores +0x28 before +0x24; built reloads it into ecx.
2026-12-03: tried game declared before/after count, temps for the two +1 values, 1+x, FB1_GAME inline, open-coded count: all 22 bytes.
2026-12-03b: 28 more forms (game declared before race/after kind, v/i locals loaded first, CSE'd FB1_GAME->, value/index store order, ternary count): best 21 bytes; the orig game=esi/begin=ecx register split never appears (we put begin in esi).
2026-12-04 (rung 7): exact. Reading the two career counters through one int* (position[0], position[1]) moves the game
pointer into esi; the member-by-member form left it in ecx (22 bytes).
## 0x44deb0 `SlotStore::LoadRelay`

2026-11-16 r27 (not kept): `return level < 0;` (always false) unmerges exit 3 (119 -> 111 insns, 1318 bytes) but emits test/setl where the original has xor eax,eax, so it is a fake gain. Exits 1/2 still merge; original returns int (xor eax,eax), ours bool (xor al,al) - the header's return type is a lead (check unk_4303e0.cpp caller).
Candidate is 1259/1321 bytes with 947 differing bytes. The target uses a 0x48 frame and local failure epilogues;
candidate uses a 0x44 frame and merges the three failure exits into one shared tail. Both use the per-player 10-dword stack temporary.
Tried 2026-10-31: 132 insns now (was 142: per-use car->snapshot[2] and a local CarSnapshot* per buffer block, dropped the bogus Close on bad headers). No source form stopped the failure-exit tail merge (return 0 vs false, nested else, goto, cipher/race decl positions, race copies per branch); int return (xor eax,eax) is right per the callers but changing the header affects other files.
Tried 2026-11-04 (ws-X): reading the player stats temp through a volatile int* keeps VC6 from turning the 10-dword copy loop into rep movs like the original (norm 229->208, 132->128 insns). Epilogue duplication of the done/stage failure exits is robust against: operator delete/scalar delete, alias pointers, inline helper returns, casts, decl order of race/player/cipher (toy tests: identical exits always cross-jump when the epilogue has >=4 pops; only differing code before the epilogue unmerges them). Per-block CarSnapshot* s / size temps: worse (138-150 insns).
Tried 2026-11-01 re-pass: 13 variants (int return via header + return 0, result local, volatile zero return, folded return exprs size-size/done&0/stage-stage, volatile level/DAT reads, store-order swap of level/stage, volatile loop stores, separate loop pointer); int return alone is 132 insns too and the three failure epilogues still merge into one tail (volatile zero return unmerges the tail but adds a spilled return slot, 129 insns, 1302 bytes); original also has 0x10 more below the cipher temp, not explained; 132 insns, too far for permute.
2026-11-16 r25: `in += 0x28` before the AI stats copy-out, `s` alias hoisted above the size test in buffer blocks 1/2, player stats loop through `int t = vt[k]` (128 -> 119 insns, 1270 -> 1281 bytes; failure exits still merge, 3 separate epilogues = the 40 byte gap).
2026-11-16 r28: block 0 as `int n = s->size[0]` (test/new/memcpy) with `in += s->size[0] * 4` reloaded, `int u8 = unk8c` before the flags store, level/stage stores hoisted (DAT_00501464 = 1; DAT_0050132c = ...->level before the rally/stage loads): 75 -> 31 insns, 1317 -> 1320 bytes. Left: tail level load uses eax not ecx (mov eax,1 order) and the frame is 4 bytes smaller (0x50 vs 0x54).
2026-11-16 r30 (no gain, 31 insns/1320 bytes): tail eax/ecx unchanged by `one` local, level local, `return DAT_00501472`, chain assignment, r=1 reuse; cipher at function scope/top (72-75 insns), race hoisted before cipher (53-64), cipher scope widened over memcpy/in (89 insns) all worse. Orig EH: cipher shares its slot with later buffer1 temp; orig has 3 temp slots (-60,-56 cipher,-52) where ours has 2.
2026-11-18: ~25 slot/tail variants, no gain (14 norm lines, frame 0x44 vs 0x48 stays): per-block new alias (p=new;member=p) on blocks 0/1/2 and combos (22-146 insns, worse), cipher unscoped/words local, player/loop/AI temp forms, return DAT=1 / one local / level local before delete[].
2026-12-03: `DAT_0050145c = 1;` moved first in the tail store group (1320 -> 1321 bytes, 50 -> 26 differing; size now equals the original). ~20 more tail variants (one local, return DAT, chain, level local, store order permutations) keep level in eax / the final reload in eax vs the original ecx; the rest is the frame 0x50 vs 0x54.
2026-12-03 (sb): cipher as a temporary `FB3_Cipher().Decrypt(...)` (31 differing, 31 insns), cipher at function scope (912), two cipher locals in the block (30): no gain over 26; frame stays 0x44.
2026-12-04 (rung 7, ~27 compiles): raw offsets removed (StageTable via GameView::stageTable, FB3_BODY_SIZE / sizeof() for the stream steps, typed `FB3_Save* save`, `FB3_Stats tmp`, `CarSnapshot* saved`); still 26 bytes (frame 0x44 vs 0x48): the typed forms are neutral. Worse: body pointer local (966), including unk_45e480.h (CarObject; 438), player->car->FUN_0046be50 direct (438), size/4 (847), int magic[2], extra volatile slot.
2026-12-04 (rung 10, ~650 compiles mostly batch): 26 -> 1 byte. The stats temp is ONE function-scope `FB3_Stats tmp` reused by the player copy and every AI copy (slot evidence: the original's player and AI copies use the same [esp+0x30]); that alone gives the 0x48 frame and the original slot order (cipher gets its own slot). Also dropped scaffolding with no byte effect: volatile read (an `int t` temp already blocks rep movs), `int n`, three per-block `s` locals, `zero` local, `base`/`car` pair. Left: the stage==1 loop's new-temp sits in race's slot [esp+0x18] instead of the cipher's [esp+0x28]. No effect on it (all exactly 1 byte): 256 combos of decl hoists (race/player/used/magic/ai/zero/inline decrypt), cipher scope/helper/file-block, loop1 forms (named ai, do/while, inline AddAI helpers), race copies, buffer-block forms. Slot packing is decided before register allocation (identical code, different packing), so the cause is an IR-level source shape not yet found.
2026-12-04 (rung 10, SaveRelay pass, ~10 compiles): still 1 byte. /FAs map: the misplaced temp is $T for the stage==1 loop's `new Player` (shares race's slot -76 in ours, the cipher's -60 in the original). Probes: a race reference after the if/else (race home live across the loop) does NOT move it, so the sharing is not liveness of race's home; car/used/s declaration hoists, car read before the if (84), inverted if/else (508) no gain.
2026-12-05 (last-mile, ~60 compiles): still 1 byte. A packing model that reproduces our layout AND a probe layout (race read from the global in the else loop: all three new-Player temps then share one slot): variables in descending reference count (ties: first reference); each takes the most recently created slot that is free over its lifetime, else a new slot; slots are laid out in creation order; an address-taken local (cipher, magic0/1) never shares. Under it the original needs the cipher's slot free for the stage==1 loop temp only (the first new-Player temp still goes to car's slot, the else-loop temp still gets its own). The original unwind map confirms state 1 (cipher) and state 3 (loop temp) both use ebp-0x3c. No form made the cipher slot shareable: 4-byte cipher class, no ctor / no dtor, expression temporary (1-byte temp lands at -81; 4-byte temp alone at -60), by-reference inline helper, if / do-while(0) block, function scope. No effect on the loop temp either: `player` reused for the AI players, function-scope `i`, braceless if/for, extra block, whole-loop / body inline helpers, declare-then-assign `ai`. Worse: tail or delete[] duplicated into both arms (977 / 438), loop from 1 (504), `FB3_Stats tmp` in the else block (26). v100.py / v100log.py: no 1.00 difference, no dropped logs.
2026-12-06 (rung 1, ~14 compiles): still 1 byte. No gain: stage==1 loop through a global race read (worse, race reloaded into ecx not edi), named `np` / `r2` locals, `race->unk28` re-store after AddPlayer (717), cipher as expression temporary (31), one magic local (compile fail), tmp declared after DAT store, do/while loop.
2026-12-08 (rung 10, ~50 compiles + toys): 1 -> 0, exact. Two scope facts: (1) the size/read/close/delete/decrypt steps form one block that also holds the cipher (`buffer` declared before it, `size` inside), and (2) `FB3_Stats tmp` is declared in the else block. Toys show why: VC6 lets later locals reuse a block-scoped address-taken local's slot only if another address-taken local is declared in a later block (here tmp; otherwise the cipher counts as live to the end), and the earlier block start keeps the cipher off the car/race slots so the stage==1 loop temp takes it. Either fact alone: 1 byte (tmp in the else block with the short cipher block: 26).

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
// std::vector::size() as the original expands it inline (null begin -> 0).
inline int PlayerListSize(const std::vector<Player*>& v) { return v.begin() == 0 ? 0 : (int)(v.end() - v.begin()); }
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x44d6a0: "savefile not found!"

LoadSlot 0x44d6a0: the log in the old text gave 2105 bytes instead of 2053. The local `Car* car` was one inline site too few: `p->GetCar()` at both uses is exact
with the log. The `goto fail` into the third header test is gone too: three plain `return 0` give the same bytes. The function still depends on the number of
symbols in front of it (one more inline member in RenderDevice: 1220 bytes differ).

## Notes moved from the source (2027-01-01)

### SaveGame::LoadSlot, 0x44d6a0

Inline budget: the path destructor stays a call at the failure exit and is expanded at the success exit, and the second path assignment is
expanded. That needs the setters of Player and RaceMode, and Player::GetCar called at both places where the car is used.

### SaveGame::LoadRelay, 0x44deb0

The target deletes the file (dtor 0x4a4d90 + operator delete, no Close call) on bad headers; it Closes only on success.
Scope decides the stack layout: the size/read/close/delete/decrypt steps and the cipher share one block, and the
stats temp `tmp` is declared in the else block, so the stage==1 loop temp reuses the cipher's slot (NOTES-log.md).

### SaveGame::SaveRelay, 0x44e3e0

ONE function-scope `RelayResults tmp` filled by an element loop through a `Player* p` local, written with memcpy.
The three size blocks read `snap->floatCount` uniformly (no n0 local); `out` is taken after the header memcpy.

### SaveGame::SaveRelay, the snapshot offset

fakematch: the snapshot offset in dwords as its own statement (the original computes slot * 35 before the
stage store and adds the base after it; `&car->snapshot[slot]` gives other registers)

### SaveGame::FillHeader, 0x44e960

The rally and stage are read through one reference: that keeps the game pointer in esi.

SaveGame::SaveRelay 0x44e3e0 (2027-01-01)

The old trick is gone, the tag now covers the one-use local: the snapshot address was the sum of an int pointer and a count of dwords. With the local player in a local of its own
(`Player* local = race->m_localPlayer;`, as src/replay_files.cpp spells the same read) `car->GetSnapshot(slot)` is exact; with
`race->m_localPlayer->car` in one expression it is 623 bytes for 624 (369 differ), and about 2,800 other forms of the slot did not help.

## SaveGame::SaveRelay 0x44e3e0, 2027-01-01: tag gone

`Car* car = race->GetLocalPlayer()->GetCar();` replaces `Player* local = race->m_localPlayer; Car* car = local->car;`. The accessor GetLocalPlayer() is the one
RaceSession uses; its inlined result is the separate pointer the original has. With `m_localPlayer` itself the function is 623 bytes instead of 624.
