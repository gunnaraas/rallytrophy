# Attempt history: src/unk_491fb0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x492e40 `int RaceSession::RunAttract(RaceMode* mode)`

Was: NONMATCHING; 2034 vs 2050 bytes; same instruction stream and calls, ~290 bytes differ in register choice and in the
stack slot of `done` (the original reuses the dead `mode` argument slot); `pad`/`block` mimic the frame.
Tried 2026-10-30 night: volatile zero stores of rect.v[1..3] (62->46 insns; original keeps 4 immediate stores + reload of v0); itoa arg locals, unk2c cache, 8 more rect variants worse; still differs in register picks (eax/ecx/edx), rect copy and EH-state store placement.
Tried 2026-10-31 re-pass: `Car* car = player->car; m_car = car;` fixes the Slot10 vtable-load placement (46->43); volatile zero stores of all four rect.v (->38); 14 more variants (volatile m_car/localPlayer/active/unk2c/unk28, rect store orders, pointer-based volatile stores) no better; still differs: original rect stores are 4 immediates (ours use ebx zero), EH-state byte store placement after rect copy, `text = title` inline copy register order (eax/edx), _itoa arg eax/ecx pick.
Loop 4 (38 insns, 2036 vs 2050 unchanged): no-volatile rect forms (ctor 1s + zero stores, int z, pointer stores) all 59 insns and xor-reg zeros; text.assign forms, delete-m_unk0c local copies, u=unk2c local, reorder.py: no gain.
Rung 10 2026-12-05: exact (264 -> 0 differing bytes). The "rect" is the renderer's Clear(colour) slot 0x58 argument:
four floats (ShadowColor in unk_46fdf0.h), so the zero stores are float immediates the int copy reloads; no volatile.
Then named locals `stageNumber = mode->unk2c` and `font = DAT_0056b0c8->text` (register picks) and
std::char_traits<char>::copy in CameraName::Assign (xstring's _Tr::copy: the destination goes through a parameter).
Variant of Run for the alternative Game entry (0x434300): loads the stage, plays the first local player.
## 0x4921d0 `int RaceSession::Run(...)`

3125 vs 3171 bytes; same structure and calls as 0x492e40 plus the demomode and round loops. Differences:
register allocation, stack layout (A/B/C slots) and the shared zero register of the loop counters.
Tried 2026-10-30 night: ~30 variants; pad[12]/&pad[8] (unused CarInput arg) restores the 0x98 frame (281->260 insns); step ternary forms, block[4] as tasks, local declaration order, volatile rect zero stores no help; still differs: original stack order is result,number,title,(tasks|name|rect),16B unknown,text (ours puts the scoped block lowest), rect built from 4 immediate stores + reload, unk2c - best load order.
Re-pass 2026-11-01: ~20 variants (block locals hoisted to function scope in several orders, pad/result/number/title declaration order, u=mode->unk2c local/volatile/StageProgress* forms for the unk2c-best load order, pad 10-14); all 260-292 insns differ, a unk2c local drops 30 bytes the wrong way; locals hoisting does not move the block slot. Still 3125 vs 3171 bytes.
Pass 2026-11-13: 260 -> 197 insns differ (3125 -> 3156 vs 3171 bytes): result assigned after DAT_00565508 and per-branch (result = F(1)); idx + 1 instead of a `next` local; m_localPlayers[i] indexed twice in the zeroing loop; ReplayName::Assign inlines its Eos, Append keeps total inside if (n>0); G5_endFrame-style FUN_00432b00 call after the demo name's scope; (a default RectArg ctor + volatile zero stores gave 211 -> 197 but is a volatile hack, not kept: the original stores four immediates and reloads them). Open: 0x4923xx unk2c load order, camera far plane fld/fstp, zero reg for rect stores, delete m_unk0c via ecx.
Rung 10 2026-12-05: 1535 -> 1493 differing bytes, 3154 -> 3168 vs 3171 bytes, insdiff --norm 371 -> 18 lines. Levers: the
"rect" is a float colour (RectArg; renderer Clear slot 0x58, as ShadowColor) passed as a temporary; `cameraDistance` local
(fld/fstp far plane, as RunAttract); `step = unk28; step += 8 / 3` (load before the test); named `stageNumber` and
`font` locals; std::char_traits<char>::copy in ReplayName::Append/CameraName::Assign (xstring's _Tr::copy). The seven
1.00 debug-log sites are restored with DEBUG_LOG (no effect on the 1.01 code here). Left: the single-player loop's
Slot10 vtable load (orig eax after the m_car store; ours edx hoisted; 11 store-order permutations, no-car-local and
self/game locals tried) and the frame: orig result -140, number -136, title -128, block -112, 16B unused -96,
text -80, total -64, digits -60 (32B?), CarInput arg -28; ours puts the block lowest (-140). pad[12] still steers it.
Iteration 69 2026-12-08 (rung 2): the 3 missing bytes are disp8 vs disp32 frame operands (orig [esp+0x80] EH-state store), i.e. only the layout. Orig order is result,number,title,name(-112),tasks(-96, the "16B"),text,total,digits; ours puts tasks/name (they share a slot) lowest. 16 variants, no change: tasks/total hoisted to function scope after result/text/title/number (layout identical, tasks still shares name's slot), tasks via pointer walk, a later dummy address-taken block, pad[12] -> unused[4] real local (frame shrinks, 3276 bytes). Slot layout does not depend on declaration order here.
Rung 10 2026-12-08: the frame is VC6's disp8 packing: slots ordered by refs / DECLARED size, highest weight nearest esp; tasks/name/rect share in the original too (-112), but its shared slot is 32 bytes (hole -96), digits sits at -60 and &pad[8] is a 16-byte arg at -28. pad[4] + char number[5] + LoadTask* tasks[8] + char digits[32] (and `label->y = label->x`) give the exact frame: 1493 -> 16 bytes at 3171 (copy kept as scratch, not merged: tasks[8] is steering). Fixed here: FUN_00432b00 runs after every branch (orig jumps there from the loops). Left: single-player Slot10 vtable in edx not eax (store orders, inline helpers, car/p/r scopes, alias stores, DEBUG_LOG: no change).
Exact 2026-12-08 (rung 10): the steered frame of iteration 70 (pad[4], number[5], tasks[8], digits[32], `label->y = label->x`; slots go by refs / declared size) plus a named `value` local in the single-player loop's last-player branch: that temp shifts VC6's scratch-register rotation so the Slot10 vtable load takes eax after the m_car store (1493 -> 0 bytes). Probes: two extra loads before the call or a different zeroing-loop shape also gave eax; removing the multi-player branch did too (the rotation follows code order across branches).

