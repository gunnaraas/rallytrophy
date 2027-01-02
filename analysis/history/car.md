# Attempt history: src/car.cpp (formerly src/unk_45e480.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x462350 `void Car::LoadCarIni(const char* path, unsigned int checksum)`

Was: NONMATCHING (string twins IniString/MissingText plus 12 trailing Bal(1) pads for the error path; 48 -> 11 bytes
on 2026-12-04 via typed hood/trunk axis members, HingeAxes/CopyVec helpers and the double mass temp; two residuals left:
trunk `mov eax,edx` before fsin and the wiper1Angle.y store before the Wiper2Angle push, ~1000 statement-order compiles).
2026-12-06 (rung 10): 11 -> MATCH (~45 compiles). (1) Real std::string error path `throw std::runtime_error((std::string(...) + path).c_str())`:
the IniString twin and all 12 Bal pads dropped once LOAD3/LOAD2 macros became Copy3/Copy2 inline calls (13 calls spend the inline
budget the pads faked; same 11 bytes). (2) HingeAxes with math.h cosf/sinf instead of (float)cos/(float)sin fixes both residuals
(iteration-42 lever: the inline float wrappers shift x87 ops against integer copies); mixing forms per hinge gives 4-13.
Old history:
4486 built vs 4484 target bytes (27 diff lines; the 2-byte shift makes most bytes after 0x462440 count as differing). The 100 Config reads, five-point
suspension tables, static-load loop, wiper tail and Config::Close remain structurally close. Sequential Vec3 axis
locals restore the target's 0x88 frame and EH states 8/9, with state 9 installed after the hood cosine. Open:
(1) the target pushes 0x4fb77c between the scaled-angle fst and fcos; this candidate pushes 0 after fcos; (2) the
failure-path string code differs: the target calls _Tidy at 0x402700 and loads the concatenated string data pointer
directly into esi, while this candidate routes it through eax; (3) the target keeps mass in st(0) in MomentOfInertia.
Tried 2026-10-30 night: Scale3 by-value/inline muls, mass declaration order, wiper-tail LOAD vs COPY forms, inline_depth(0-3), PathString/TextOf throw form (as LoadTiresIni; shifts regalloc, 81 insns). 2026-10-31: trailing Bal(1) x2 discarded calls (as LoadTiresIni; at the start they do nothing) restore the out-of-line _Tidy call 29->23; wiper angle scaling through a Vec2* 23->18; still 18 insns differ: mass reloaded from stack per Scale3 axis instead of fld st(0) (15 forms tried), esi/eax order for the message pointer (c_str/TextOf forms), EH state 7 store before the SteeringSpeeds call instead of after (steer reuse/volatile no help), push 0 vs fcos and store order around hood sin, wiper1Angle COPY2 push placement.
Tried 2026-10-31 re-pass: 14 more variants, none better than 18 insns: Bal count 10/12/14, Bal split start/middle/end (6+6, 4+8), mass scale as explicit per-axis *= / mass*x / float* walk / local copy / double / temp-split / volatile mass, `float mass; mass = ...` split; Scale3 forms all give the same reload-from-stack instead of fld st(0).
2026-11-11: 43 -> 27 diff lines. (3) solved: mass read through a volatile cast into a float local after the GetVector3 call and before the copy gives fld mass + fld st(0) per axis. EH state 7 solved: steer copy-constructed from the call result. Left: (2) esi/eax message pointer (the 2 bytes; four more c_str spellings no change), (1) push before fcos, trunkAxes[5] store order (six statement orders, none better), wiper1Angle push placement.
2026-11-16 round 30: 47 variants, none below 13 insns differ (baseline 13, 4486 vs 4484): hood/trunk axis statement orders, cos/sin temps, hoodMax temp forms, c_str() spellings via a local helper (fewer bytes differ but 16 insns, extra call). No source change.
2026-11-16 round 31: (2) solved in the header: TmpString::c_str as `const char* r = ptr; if (r == 0) r = ""; return r;` (as IniString) loads the pointer straight into esi; size 4486 -> 4484 (= target), 2777 -> 48 differing bytes. Left: push before fcos, hood sin store order, trunkAxes tail order.
2026-11-16 round 32: 64 more variants, none below 6 insns differ (48 bytes): hood/trunk stores in all 24 orders, chained assignments (`t[1] = axisA.y = cos`), cos/sin single-expression vs named temps vs swapped order, axisB declared earlier, hood/trunk temp placement, HoodMaxAngle named/split forms. Push before fcos and the sin/trunkAxes[5] store order did not move; no source change.
2026-11-18: mass volatile replaced by `double kd = mass; float k = (float)kd;` (same 48 bytes; `double k` also 48, plain float 1864). Push-before-fcos unmoved: hood as double (2473), cos arg inline (2443), trunk first (2346), double temps for cos/sin/HoodMax (48, no change).
2026-12-04 (rung 9): 48 -> 11. 1.00 witness: hood/trunk/wiper code identical to 1.01 apart from offsets (pure source shape). Typed hoodAxisA/B, trunkAxisA/B Vec3 members (the 0x12bc..0x12e0 layout unk_452b20.cpp already uses); a HingeAxes(a, b, angle) forceinline helper filling x,y,z in natural order plus CopyVec(&member, local) stores through the destination pointer: push before fcos and the trunk member-store order now exact (any statement order inside HingeAxes gives 11, 180 tried). Left (2 insns): trunk `mov eax,edx` after fsin, and the wiper1Angle.y store before the Wiper2Angle push. The wiper one is positional: adding any real instruction anywhere between the static-load loop and that block fixes it (1-47 stores, any kind), adding before the loop does not, neutral spellings of the hood/trunk/HoodMax/NumWipers/wiper statements (~900 compiles) never move it; trunk tried in 22 statement orders, 150 cos/sin temp forms, 240 random member-store forms, 6 helper param types.
2026-12-04 (rung 10): 11 -> 11, no source change (~95 compiles). The two residuals are independent. (a) Wiper1Angle push: count lever confirmed. ONE scheduled-then-removed float store fixes it (11 -> 4), e.g. trunk-only `axisB.y = axisA.z; axisB.y = -axisB.y;`, or `axisA.z = ang; axisA.z = sin(axisA.z)` in hood or trunk only; TWO overshoot (13: the split inside the shared HingeAxes counts twice, and moves the hood push/fcos or b.y load), three give 4 again. Not kept: hood/trunk would need different spellings (steering, not exact). No effect (identical code): `x *= kDegToRad` two-step forms of hoodAngle/trunkAngle/HoodMax/TrunkMax, one reused angle local, dead constant stores, dead float stores of a.y/b.z, double sin temp. (b) Trunk `mov eax,edx` before fsin is NOT count-driven: real dummy stores (zero, immediate, register) at every trunk slot hoist up to the hood block and never move it, nor do any of the splits above. Also ruled out: whole-struct `member = axis` assignment (121+), Vec3 constructors for the hood (4492), b.z before sin (47), CopyVec(A) before b.z (18), member-wise copies in other orders (68-75), dropping the redundant trunk x stores (13 / 4488). Open lead: find a source form where the trunkAxisA.y read is created after the sin; then add exactly one removed float store outside the shared helper for (a).
Discarded Bal calls at the END of LoadCarIni spend the inliner budget so the runtime_error copy keeps its out-of-line _Tidy (placed first they do nothing; any N>=2 works; fewer inlined helpers such as Scale3 need more).

## 0x464530 `void Car::FUN_00464530(Stage* stage, int)`

Was: NONMATCHING (323 vs 323 bytes, 26 differ: only the schedule of the five emitter texture stores around the SetColor push/lea; all 120 store orders give the same code; 2026-12-03: 5 static __forceinline helper groupings (3+2, 2+3, all five, exhaust store folded with SetColor) all give the identical 26 bytes; 2026-12-03b: ~20 more forms (direct member stores, void*/int types, colour pointer local/declared first, dust reference, SetColor before debris/exhaust) 25-26 bytes, no gain; 2026-12-04: ~30 more (void*/int*/int types for tex/dirt, comma-expr exhaust store in the SetColor arg, chained a=b=c stores, per-emitter reference locals, CarParticles* local, tex/dirt hoisted before skid loop or shadow, reversed store order, per-use reloads, braced scope) 25-31 bytes, no gain; scheduler hoists debris store+lea edx+push before the three eax stores regardless)
2026-12-04 (rung 9): exact by storing the five textures through Effect* (SetEffectTexture); same with an
Effect* local reused per emitter or five Effect* locals. A derived-member store schedules differently.

## 0x461a40 `CarObject::~CarObject()`

2274 vs 2276 bytes: everything matches (member destruction order, all 79 EH states, the inline list/array
destructors) except the first light loop, where the original materialises &lightFrontRight[0] as
`lea eax,[esi+0x1bd94]; mov ebp,eax` and the build has `lea ebp,[esi+0x1bd94]` (30 source forms tried).
Tried 2026-10-30 night: 9 more (shared r/l pointer locals, r[i-3] indexing, do-while, ptr-walk, &arr[0][i]) plus permute -r 20; none gave the extra mov; the 73 differing insns are only +2 jump-offset shifts from the one missing mov.
Tried 2026-10-31 re-pass: 15 more (forceinline Id()/Id2() pointer helpers, volatile base pointer, char* base walk, split fl/fr cursors, fr[k-3] do-while, comma-increment) plus permute -r 40; all stay at 73 insns (just the missing `mov ebp,eax` after lea eax).
Tried 2026-11-16 (r26): 38 more (r aliases via &*, +0, casts, (char*)+off, self->, countdown/do-while/while, comma-init, r[-3]/(r-3), l=r-3, register, reassign r after loop); all 73 insns. volatile r gives 2276 bytes/23 insns but only by switching to index-form addressing (not the original shape), so rejected.
Tried 2026-12-06 rung 10 (~70 compiles, still 73 insns): the 1.00 build has the SAME `lea eax,[esi+0x1c430]; mov ebx,eax` before its light loop (counter in ebp there, so it is source-shaped, not a 1.01 edit). New forms that change nothing: 6-element overlay fl[i+3], LightRec(*)[3] 2D cast, CarLight** walkers, reference-to-array, LightRec&/LightRec* per-iteration locals, t=r two-step copy, l=fl+3, glow pointer g walked with r, i as j/unsigned/short/uchar, ne/pre/while/do-while/i=1..3 loops, forceinline helpers (whole loop, per-pair, per-light, by-reference). Separate l and r base pointers (C/D forms) or two loops make VC6 merge them by a `sub` and cost +16 bytes, so the original has ONE light IV with left = r - 0x54.
Tried 2026-12-06 rung 10 corpus pass (~40 more compiles, still 73 insns): idiom.py -e over the 1483 matched functions finds `lea eax,[reg+imm]; mov reg,eax` only in memcpy/rep-movs destinations (SaveRelay `out = buffer + K`, CarRain::Render memcpy(&liveHood..)) and gcdkeyc value_for_key `valuePtr = value[valueIndex]` (runtime index); our deque inlines (struct assign through [ebp]) show it too. None is a plain member-array loop pointer. Also no change: index &lightFrontRight[i - 4], r = lightFrontLeft + 3 / &lightFrontLeft[3] / (LightRec*)lightFrontLeft + 3 with r[-3]/r[i-3], chain r = e = base, extra dead use/definition of r (r = 0 after, r = 0 before, if (r) wrapper), r + (i - i) / (i & 0), LightRec& alias, volatile r (+8 bytes), two-pointer l = r - 3 (+21 bytes).
Tried 2026-12-08 rung 2 (~20 compiles, still 73 insns): function-top fr hoist (+26 bytes), fr[-3]/fr->/fr=&fr[1]/fr=fr+1 walkers, g glow walker beside fr, do-while and countdown (glow[5-i]) forms, fl[0]/fl[3] walker, comma-init orders (fr=base,i=0 / i=0,fr=base / fr=(i=0,base) / fr=base+(i=0)), fl+3 and char*+sizeof bases, const fr0 copy, one r shared with the lightRear loop; the only change is the missing `mov ebp,eax`.
Tried 2026-12-08 rung 10 fresh eyes (~110 compiles, still 73 insns; probe = stand-alone class with the loop skeleton, reproduces the build): separate counters per loop (i/j/k, for-scoped) and renamed i (a/b/c/idx/n/x); fr[i-3]/fl[i+3] bases, inline/forceinline identity returns (IdI/IdF/Self()/Right()), shifted index ranges (i=2..4, 3..5, 5..7), (lightFrontLeft+3)[i], (&lightFrontLeft[3])[i], LightRec(*)[3] pointer, references and V** to the .light fields, if (p) delete p (free: same code), dead locals and if (1) {} else DebugLog(&lightFrontRight[i]) before/in the loop, i -= 4 starts; none gives the copy. Mechanism found: `lea r1,X; mov r2,r1` with r1 dead appears when the IV init is CSE'd with the implicit __ehvec_dtor argument of the same array (probe: `lea ebx,[esi+252]; mov edi,ebx`, ebx kept to the dtor call), but only while a callee-saved register is free; under the original's pressure the CSE is undone cleanly (no eax copy), so that is not the original's cause either.
Tried 2026-12-08 iteration 92 (~15 compiles): EXACT (insdiff --norm 3 -> 0 lines). Dropping single accesses showed the copy appears whenever the glow family has more uses than the light family (g2+g5+r, g2+g5+l, g2+g5+g0+l+r all give `lea eax; mov ebp,eax`); the original's null-checked glow deletes `if (glow[k]) delete glow[k];` count the extra reads (same code, no new instructions).

## Car::Car 0x45e480 (exact since 2026-12-23, iteration 325)

Moved unchanged from the comment above the function.

```
// 13542 vs 13705 bytes. Logic complete (call sequence, constants, strings and all EH state stores match: 463/461
// key lines). Remaining differences: stack frame layout (locals sit 0x1c bytes lower than in the original, so almost
// every [ebp-N] operand differs), register choice in the long constant-store runs, the dead ShadowCaster stores and
// the std::string/vector inline-vs-call decisions of VC6's per-function inline budget, which are reproduced with
// CarString/PtrVec/ModelObject helpers (see the declarations above).
// Tried 2026-10-30 night: 11 variants moving/scoping `number` (top, before dir, int[10], block-scoped), sized probes, hoisting driverDir; frame is 0x1d8 vs 0x1bc because `number` sits at ebp-0xe4 (below driverDir) while the original has it at -0x70 right under dir, sharing space with later scalars; block scope moves it to the bottom (-0x1e4) with no frame shrink, declaration order has no effect; still 1124 insns differ.
// Tried 2026-11-01 re-pass: `number` was too big; VC6 sorts large locals to the bottom, so char number[0x28] sat below driverDir and grew the frame by 0x1c; char number[12] (the _itoa max for an int) matches the frame size 0x1bc and the ModelFile slots (1124->1102 insns, 13556 bytes); still differs: number sits at -0x88 not -0x70 (orig has it above the 12-byte Vec3 slots), plus const-store register choice and Bal/inline budget. Block-scoping number or the CarPath temps, driverDir hoisting, int[3] views change nothing.
// 2026-11-13 pass: 1102 -> 1047 insns differ, 13556 -> 13606 bytes (orig 13705). Material names are a std::string-like sub-object (MatName::c_str(), so VC6 reloads the pointer at each strcmp instead of CSE'ing it into edi); wheel inertia/1-over-inertia through a local float (fld/fst/fdiv st,st(1) shape); setup[2]-indexed copies through Set2f/Set3f inline setters (args evaluated right to left = original's fld/fld/fstp/fstp pairs). Open: setup[2] reloaded between single copies, dead-param slot order (a18/c1c/w/bodyPart), tyreLod base 8 bytes high, 1ec4 |= folded to mov.
// 2026-12-05 (rung 10, eax/cl string lead): all three inline _Grow sites now have the original's ptr/refcount registers. The late path copy (copy ctor) calls _Tidy(false) after --Refcnt (orig `push edi; jmp`), not three stores: GrowCall dropped for GrowCallTidyCall; CarString::c_str written `ptr == 0 ? "" : ptr` (orig's cmp/mov 0/je/mov shape). 13606 -> 13597 bytes (the 3 stores were 9 bytes too many), insdiff --norm changed lines 1588 -> 1525. The append's copy-ctor `ptr[len = n] = 0` still gets [ecx+eax] for the orig's [eax+ecx] (assign/EosInline/comma forms: no change).
// 2026-12-05 (rung 10, debug-log lever): the 1.00 twin really starts at 0x4583b0 (v100.py/v100log.py locate 0x4590c0, mid-function) and has 29 logger calls, all restored with DEBUG_LOG at their 1.00 positions. Logs alone: size unchanged (13597), insdiff --norm 1525 -> 1487. Three clears are unrolled loops with their own zero register in the original (xor reg,reg + stores): the four ints at 0x1c73c and the tyreLod[]/tyre[] arrays (two loops after the part-pointer initialisers; the part-sort prologue now matches except for slots); first argument stores reordered (ownsCaches, damaged, model, slot, flags: loads f/g/c as the original, last two stores still swapped). Now 13601 bytes, 9780 -> 9097 differing, --norm 1525 -> 1079, raw 2089. Open leads: (1) frame: the original has number[8] at -0x70 above tyreLod plus ONE more 4-byte slot: lampA (the 0x1088 copy used by the generic "#E" arm) sits alone at -0x8c while lampB is a register copy (mov ecx,edx) at -0x30; ours merges lampA/lampB, so number[8] gives frame 0x1b8 (1.00 size) and number[12] hides it. Any lampB redefinition un-merges them and gives 0x1bc with lampA at -0x8c, but no neutral spelling found (lampB = lampA, chained assign, const, unsigned, 4-byte struct, const-ref setter, member read in the loop all merge; float locals give fld/fstp). (2) vec1bcc4.push_back(node->data) for the hand insert twin gives the original's second copy loop (19 missing instructions) but VC6 then inlines _Construct/_Ucopy/_Ufill everywhere (13602 bytes, --norm 1274): needs the CarString twins as real std::string first so the inline budget is spent as in the original. (3) hood/trunk identity: per matrix the original stores ones 5,0,15,10 then zeros 2,1,4,9,3,7,6,11,8,14,13,12, trunk lagging hood; a RawMatrix::SetIdentity-shaped helper gives 15,10,5,0 and hoists only m[9] (no gain). (4) member-ctor block: eax/ecx/edx rotation starts at vec1430's allocator byte (orig stores al before loading 0x11). No logger calls in the 1.00 twins of LoadCarIni/LoadTiresIni/LoadTextures/dtor, so their pads stay.
// 2026-12-08 (rung 10, size gap, ~75 compiles): 13601 -> 13668 bytes (104 -> 37 short), insdiff --norm 1077 -> 1015, raw 2087 -> 1845 (differing bytes 9097 -> 9235: alignment shifts). (1) Realloc insert: both _Ucopy loops through an inline PtrVec::UcopyInline(f, l, d) (the hand loop `F != v->last` was folded away as P == last; +51 bytes, the missing second copy loop). (2) Stores through inline helpers kill same-typed CSEs: indexed SetSpringC(spring, k, v) for the four single spring copies (orig reloads setup[2] after each), SetTouching(wheel[k]) (orig keeps `|= 2` / `|= 1` on 0x1ec4 as or-to-memory), then `int level = setup[2]` for the Set3f block (no reloads there). (3) Drive light: Set3f(&f128, shadowTint) (x by int move, y/z by FPU), member-wise shadowPos copy (this-relative, no lea), `Vec3 axis(1, 0, 0)` (stores before EH state 0x74), second f134 store through `shadow->` (orig keeps both f134 stores; a single `sv->` pair is dead-store merged), ObjectName::Assign keeping the buffer pointer from before the memcpy (both name sites now exact). (4) "#E" arm `int fl = m->flags` (orig splits load/or/store); MaterialIter for the material loop (vector insert registers). Left: material loop keeps node in edi across the strcmp chain (orig reloads [ebp+0x20] in every arm and loads l58/l68/c1c into registers, ours uses memory operands: ~20 bytes); a diagnostic escaping &it (not kept) reproduces the orig shape and gives 13695, so the orig loop variable is memory-resident across calls, natural form not found (reference-param Advance, inline-member iterator, hoisted/renamed locals, declaration order, dropped DEBUG_LOGs: no change). lampA/lampB slot (9), the 0x11b0/0x1274 int register copies (4: chained/read-back/helper forms give none), AppendInline lea vs add (1). (Merge review 2026-12-08: the ((ShadowView*)shadow)->f134 alias store is steering in a non-exact function and was reverted to sv->f134: 13668 -> 13662.)
// 2026-12-08 (rung 10, h1, ~95 compiles): 13662 -> 13661 bytes, differing 9200 -> 8636, insdiff --norm 1058 -> 622, raw 1848 -> 1750. (1) Bug fix: only the body/trunkCrash/hoodCrash releases sit inside `if (kind != 1 && (noLod || !DAT_0050145c))`; the tyre loop and the obj2018..obj1ff0 releases are unconditional (orig je targets; -8 bytes, short jumps). (2) f134: 1.00 (0x45a6c6) has Set3f(tint), shadow = so, f134 = 0; 1.01 adds a colour block, so the first f134 store is Set4f(&f128, 1, 1, 0.85f, 0) after the unchanged Set3f(tint) (not DSE'd against the later sv->f134 = 0; also fixes the 0.85 store position; +6). (3) AppendInline split like std::string::append(s) -> append(s, n) and std::char_traits<char>::copy (orig lea [ecx+edi] and add/mov edi: hunk exact, +1). (4) SetSpringDamp(&spring[k], mode, rate) for the 0x11b0/0x1274 pairs: same size, but the member-ctor block and string prologue (first ~340 insns) now match. (5) `float* pos = wheel[i].position` (wheel IV based like the orig) and `SnapObject* bodyObject` before meshes.At(0) (lea ecx,[eax+0x124]). goto next -> continue (same code). Tried, no gain: the 0x11b0/0x1274 int register copies (indexed SetSpringI/SetSpringDamp reload per call +12, chained/read-back/local/ReadInt/DWORD casts, driverDir position/strcpy (+20, not intrinsic-constant)/memcpy: the orig keeps rep movs after the d80 store, ours hoists it); material iterator: rearlight/#E arms through an inline SetLampMaterial(m, mode, opacity, extra, brightness) helper load their operands into registers like the orig, but node stays in edi and the headlight_left tail is no longer cross-jumped (13696, +35 of duplicated tail; with a diagnostic &it escape the arms match but the tail stays split), not kept; Data()/Advance via pointer params, friend Step(&it), pointer-to-iterator, empty base, second field, dtor, shared node with the final loop, 15 per-loop counters: node never leaves edi; 1.00 keeps the node in memory too ([ebp+0x10]). Hood/trunk 1fec/1fd8 and level/inc scheduling: source order does not move them. Left: iterator/arms (~15-25), lampA/lampB (9), int copies (4), first f134 store 2 insns late.
// 2026-12-09 (rung 2, size gap 13661 vs 13705, ~55 compiles, no source change kept): size-gap map by call offsets: ours +9 at the number[] string block (`number` at [ebp-0x88] disp32 vs the original's [ebp-0x70] disp8, three lea uses x 3 bytes), then -26 over the material arms and about -10 in the string/lamp regions. The arm gap is register pressure: ours keeps the loop node in edi (head `mov edi,[ebp+0x20]`, first arm `mov edi,[edi+8]`), so l58/l68/c1c/lamp operands fold as memory operands (`and ecx,[esi+0x9c]`, `or ecx,[ebp-N]`) and the loads schedule later; the original reloads node from [ebp+0x20] in every arm and has edi free to preload l68 (~3 bytes per arm). Tried without effect: plain Node* loop var with node->data/Next(), do-while with the advance in the condition, for-scoped iterator, named data local, a second iterator copy (copy-propagated), two-member iterator, tmp in the iterator (escapes it: slot leaves g's param slot, 13673), ProbeEsc(&it) after the loop (13685, node slot moves to [ebp-0x10], insdiff worse), volatile node (13665), g itself as the node (13661), `fl |= c1c` split (13667, insdiff 386 -> 361 but bytes worse), `c1c | fl`, unsigned c1c, ternary l58/l68 (434), lampA/lampB order and late lampA (merge persists; `lampA = 0` after its use un-merges them, 13671, but changes behaviour across iterations). A `while (it.node)` loop with Advance dropped (not equivalent: `continue` skips it) moved +9 out of the number block (inline-budget shift), so the Next() call count of the loop tail also feeds the budget.
// 2026-12-09 (iteration 122, rung 3b, ~35 compiles, no source change kept): ehmap shows the original's `new` temps in the dead param slots [ebp+0x10/0x1c/0x20/0x8] (states 78-123), so node sharing g's slot is natural; the loop node still takes edi in ours while the original keeps it in memory with edi free as scratch. Tried: one function-scope `MaterialSprite* ms` for all arms (390, same bytes), `data = it.Data()` once per iteration (13620, insdiff 540), `ms = (MaterialSprite*)m` (13630, 512), `it` declared at function top / before a18 / before nightCar (identical), final copy loop with function-scope node (identical), wheel loop `double rearC`/store reorder (+4 insdiff), hood/trunk zero-store groups moved around 1fec/1fd8/1fb0 (identical: VC6 sorts the constant stores whatever the source order). driverDir declaration moved before `int level` or before the first Set3f: 8636 -> 8622 differing bytes but insdiff 386 -> 388, not kept; its position barely moves the rep movs (the original interleaves it after the 0x1274 load). Leads: node/edi remains the main arm-size gap (~15-25 bytes/arm group); no register-count variant changes it.
// 2026-12-14 (iteration 152, rung 3b, ~75 compiles): 13661 bytes unchanged, differing 8636 -> 8622, insdiff --norm 386 unchanged. Kept (natural): the argument copies written `flags = g; model = c; slot = f;` and `kind = d; arg1bcec = e;` (VC6 emits such a group with its last statement first: the original's f/g/c and e/d loads and stores are now exact). Ruled out, identical bytes: SetSpringDamp by reference, const-ref params, swapped (rate, mode) params, enum mode type, all damp-call orders (VC6 sorts that store block); the 0x8 store at 3 positions, drive-light Set4f/f174/bits orders (norm 402-412), window flags expression orders (canonicalised), c1c |= 0x100, w/c1c declaration order, "#E" arm b87 before flags, `continue` replaced by a lampTex test (jump-threaded to identical code). Damp pairs as 2-iteration loops are not unrolled (+lines). Float lampA/lampOpacity/lampB with a float f4c: fld/fstp copies (B alone 13678 but 8773 bytes, norm 373). A shared SetLampMaterial helper for the 4 light arms and "#E": 13696/13702 but 8751+ bytes, norm 457. Findings: (1) node keeps edi by reference count: replacing even one arm's `it.Data()` with `(MaterialSprite*)m` moves it from [ebp+0x20] to [ebp+0x18] (still edi), all 8 frees edi (13630), so the original's node has our count but loses edi to something else; adding 1-30 one-use locals at the top changes nothing (not a candidate limit). (2) With the argument-copy order fixed, v14 (+0x14) and a18 (+0x18) now take the original's dead-parameter slots; only c1c (ours +0xc, orig +0x1c) and w (ours +0x1c, orig +0xc) stay swapped: both have 2 defs + 9 reads (an 11:11 tie the original gives to c1c).
// 2026-12-14 (iteration 160, rung 3b, ~12 compiles, no source change kept): 13661 bytes / 8622 differing / insdiff --norm 386 unchanged. Tried, all neutral or worse: rearC inlined into the divide (13657, 390), wheel-loop int copies moved after both divides (390), damp ints through locals dm1/dm2 (392), the whole SetSpringDamp group moved before the Set3f block (8627, 422), c1c assigned in every switch arm instead of `= 0` (13645, 8744), w clamp as ternary (identical) or through an inline Clamp255 helper (same bytes, 390; w has 1 def + 9 reads, c1c/w slots unchanged). sizegap -v attributes -51 bytes to the driverDir/damp region but the raw diff shows only a 5-byte net shift there (ours hoists the driverDir rep movs/digit cluster above the 0xd9c Set3f; the orig keeps it after the last damp fstp, and ours defers the final damp fstp [0xd80] past the zero stores and the `test al,al`); the size gap is spread over the material arms (node in edi) as before.
// 2026-12-17 (iteration 254, 2 compiles, no change kept: 13661 / 8622): the part-name fallback as the c_str() ternary (`part->name.ptr ? part->name.ptr : NullStr::Get()`, the MeshSet::Load lever) moves the _Nullstr store after the test (8622, raw insdiff +6 lines); the original stores _Nullstr first and overwrites it ([ebp+0x10] before the je), which is the kept `name = NullStr::Get(); if (part->name.ptr) name = part->name.ptr;` form.
// SYMBOL: ??0Car@@QAE@PAVTextureCacheState@@HHHHHI@Z
// 2026-12-15 (iteration 210): the SYMBOL was ??0CarObject@@QAE@PAVCarTextureCache@@HHHHHI@Z (CarObject is renamed Car).
// 2026-12-15 (iteration 239): the SYMBOL was ??0Car@@QAE@PAVCarTextureCache@@HHHHHI@Z (CarTextureCache is TextureCacheState).
// 2026-12-23 (iteration 320): 13661 -> 13656 bytes (original 13705), 8622 -> 4358 differing; aligned instruction lines -336/+320 -> -285/+270. Real types: Sprite for the
// materials (was MatView / MatName), CarLight for the lights (LightView), ParallelShadow for the reflection (ReflectionObject), SceneTransform,
// the CarSetup arrays by name (CF offsets), MeshChunk::material for the glow copies (offset +0x34). Previous lines: commit ec81b350.
// Bug fix: the name compares are _stricmp (0x4ce290 folds case), not strcmp. char number[8] now gives the original frame.
// Still stand-ins: CarString / CtorPathString / PtrVectorOps. With real std::string and std::vector everywhere the inliner (B = 2 * S, S = 15557
// nodes) spends the budget differently: 13980 bytes, -740/+849. In the original the total passes 35000 inside `path += "dirt.tga"`
// (every later inline function is a call), and the budget left at vec1bcc4.push_back is about 22400 to 24300. That needs S of about 12700
// to 13600 and some 20 to 90 more small inline functions than ours; which ones is not known, so the stand-ins stay.
// 2026-12-23 (iteration 322): 13656 -> 13662 bytes, 4358 -> 2836 differing, raw insdiff 945 -> 778 lines. Kept: the tire model is released
// through the pointer at Wheel+0x108 (SceneNode::firstChild), not &wheel[i].tire; SetBumper with two floats; c1c is set after the vf76 call;
// the material copy is a plain `new Sprite`. Previous lines: commit 0ef44b3d.
// Inline budget (traced): every inline site, even a small free one, lowers the share (budget left / sites left). In this form the two TriCollector
// members keep their vector constructor inline only while few sites are added: with SetFollower / SetZero / FirstMesh the constructor becomes a
// call (frame +4). That needs `std::vector<Tri*> hits` in TriCollector instead of TriVector (one constructor level less). With it the reset
// block and the driverDir block are exact: analysis/leads/car_ctor_322.patch, 2745 differing.
// In the original the share at `dir += number` is below 111 and at the next `+=` at least 111; we have too few sites there (163, about 222-247 needed).
// 2026-12-23 (iteration 323): 13662 -> 13665 bytes, 2836 -> 2790 differing, raw insdiff 776 -> 629 lines. CarString::AssignInline keeps the buffer
// pointer in a local across the copy, as ObjectName::Assign does. Previous lines: commit 1a3dffb7.
// 1.00 log calls: all 29 of 0x4583b0 pass only a format string and all are here already, at the same places: no missing inline sites come from them.
// Inline budget, simulated with real std::string / std::vector: the original's calls (from `dir += number` on) all fit S of about 12900 to 13250 nodes
// with about 215 to 222 sites. The best real-string form has 14676 nodes and 209 sites (14244 bytes), so 1500 to 2000 nodes are still too many.
// `reserve` is a call in the original where a direct site would be inlined, so it probably sits in an inline TriCollector member (a guess).
// Loop node, traced: its web has weight 4 when it is coloured and gets edi; the original keeps it in memory, which needs weight 0: one reload marker
// more or one reference less. The `while (node)` form, field setters, arm helpers and direct Data() calls do not change that with the header patch.
// Leads (both need the header line of analysis/leads/car_ctor_322.patch): analysis/leads/car_ctor_323a.patch, one setter per material field in the
// loop: 13705 bytes, the original's length, 2180 differing; analysis/leads/car_ctor_323b.patch, setters and push_back through a vector view: 1618.
// Without the header line the same setters move the frame: 10395 to 10501 differing.
// 2026-12-23 (iteration 324): 13665 -> 13702 bytes, 2790 -> 1214 differing, raw insdiff 629 -> 247 lines. TriCollector::hits is a std::vector<Tri*> now
// (include/unk_418570.h), so the setters below fit the budget; vec1430.Reserve (one inline level down, else reserve is expanded: 13994 bytes) and the
// real vec1bcd4.push_back. Each material arm stores in the original's order: opacity, blend, alpha, (source, dest), flags. Previous lines: commit 56a4a7e1.
// Open: number[] sits at -0x80 (original -0x70), tyreLod at -0x78 (-0x80), l68 / l64 / l60 / l5c turned by one place; the first `so->color134`
// store is 3 instructions late; vec1bcc4's insert and the path copy are stand-ins (the original has the real push_back and std::string).
// Real std::string / std::vector everywhere (analysis/leads/car_ctor_324_real.patch, not merged: 13478 bytes, 8786 differing): in the original every
// call after `path += "dirt.tga"` (c_str, Next, Data, FirstMesh, ResetMessage, 0x48e660, ~string) is an inline function refused past the 35000 total,
// and the loop's Next after ~string points to `while (node) { ...; node = node->Next(); }`. Simulated with inlsim.py on that lead: all key sites but the
// last `+=` agree at 14250 to 14290 nodes with its 303 sites (it has 14185); no size tried expands that `+=` as well.
```

## Car::LoadTextures 0x463940 (exact since 2026-12-23, iteration 334)

Moved unchanged from the comment above the function.

```
// 2026-12-23 (iteration 326, 256 variants, nothing kept, still 35): reference setters for the field groups (src/dst, unk98, unk9c, unka0, color60,
// color40, unk20/24) at every place, on the current and the natural order of the light block: none under 4 changed lines. Scheduler replay of the block:
// color60[0] has priority 10240 (as unk98 / unka0) and leaves before unka0 by input number; the 1.0f load has 18432 and no predecessor.
// 2026-12-13 (iteration 128, rung 3b, ~75 compiles, no change kept, still 35): lever (m) and barrier probes. The `mov [ebp-4],1` in this block is the light-sprite new-expression's state restore (ehmap: b is state 1 from the top, all temps parent 1), so it cannot be moved after the barrier: a helper returning the new'd sprite (`s = LightHead(new Sprite, lit)`), a comma expression, and `{}` around the new, the head stores, the tail or the whole block (5 placements, with and without the volatile) all leave it where the volatile puts it (101) or as now (35). A volatile store pins both the 1.0f load and that state store (volatile at 98: load after 98, state store before 1c; at 24: state store after 9c). Probes for a non-volatile barrier at 1c, none moves the load below 1c: goto label, file-local ctor struct (LightInit, lever m) for texture/18/1c, BlendOf on src/both/local FlareBlend*, identity Self(s)-> on texture/1c/98, accessor stores on the later 20/24/3c/70/40 (current order 32-44, natural 1068-1076), SetStateK on 98 / `float* c` colour pointer (32: load one slot lower, same 4 norm lines). Natural order 18,1c,98,a0,9c,60 always 2-colours: with plain 9c the scheduler hoists 9c next to 1c (2 and 1.0f share ecx, test imm); `float/const float/double one` locals are const-propagated (1070). Colour-first via a pointer/reference/alias keeps source store order (48-51); stores never sink below later stores. Left: the original needs 1.0f live across 98/a0 at register allocation while its 60 stores come after 9c, and its 1.0f load not hoisted above 1c.
// 2026-12-13 (iteration 127, rung 3b, ~40 compiles, no change kept, still 35): levers (i)-(k). Volatile store on the light blend.src/dst, unk98 or unka0 (steering) moves the 1.0f load to after the 1c store as in the original (4 insns diff, 2926 bytes) but hoists the `std::string b` EH-state store (mov byte [ebp-N]) up between the sprite stores and leaves color60[0] after 98: 101 differing bytes, worse; with color60[0] after 9c (natural order) every volatile site (src, 98, a0, 9c, color60[1], unk3c, color60[0]) gives the usual 2-colour result (11 insns). Declaring `b` just before the flags test: 66 insns. Other orders (60[0] between a0/9c, 60[1] first) 4-11, no gain.
// 2026-12-08 r6 rung 9 (~70 compiles, no change, still 35): v100.py shows the 1.00 twin (0x45d910) has the light-sprite block byte-identical to 1.01 apart from offsets, so the original source shape is stable and the gap is our source context, not a 1.01 edit. Tried: texture store moved to 7 later positions (69-1091), lightSprite store early x3 (57-71), unk3c early x3 (57-58, 3 insns differ but more bytes), color70 zeros early, color60 as int words (0x3f800000 via int*; 35 same, natural order 1070), multi-site SetBlend(FlareBlend*/FlareSprite*) helpers and BlendOf on src/dst combos (35 same), 24 random store permutations of the natural order (best 54; natural order always sinks to 2923/2924).
// 2026-12-08 z4 (~58 compiles): 51 -> 32 differing bytes. Light sprite stores 98, color60[0] (through MaterialOf), a0, 9c, color60[1..3] keep 2 in edx, 0xf immediate and the size (natural order 98,a0,9c,60..6c always loses the edx=2 / test dl and sinks to 2923/2924); one early color60 store (6c: 46, 60 after 98: 35/32) is what keeps ecx live over the 0xf stores. Left: ecx=1.0f is loaded before `mov edx,2` instead of after the 1c store, and color60[0] lands after 98 instead of after 9c. No change: local `one`/`two` temps, state/material pointer locals, __forceinline LightState helper (+int two), chained unka0=unk98, TexOf accessor for the texture store, unsigned/short fields, early store after a0/9c, duplicate trailing stores. (Merge review 2026-12-08: the one-element MaterialOf accessor is steering in a non-exact function, so the plain reorder was kept: 51 -> 35.)
// 2026-12-08 a3 (7 compiles, no change kept, still 35): color60 stores after 9c as a block (natural order) 2924 bytes/1070; [1] first then [0] after 9c 36; [0] last after [1..3] 2924; MaterialOf on [0] after 9c 2924; chained [3]=[2]=[1]=1.0f 35 (same); MaterialOf on [0] after 98 or on [1] 32 (accessor steering, not kept).
// 2026-12-08 f2 (~93 compiles, no change kept, still 35): int-indexed lever of NOTES 77 checked; the light sprite is a single `new Sprite`, not an array element. Store order never moves in this block (every form emits stores in source order except a plain 9c that hoists next to 1c when it frees ecx), so the original source order is the natural 18,1c,98,a0,9c,60..6c; but natural order always 2-colours (2/0xf/1.0 in ecx/edx/ecx, test imm): the original's 0xf-immediate/2-in-edx needs 1.0 live across 98..a0 at register allocation (0xf/0xe probe: without an 0xf web 2 and 1.0 share ecx). Tried in natural order, all 1061-1074: int-indexed SetColorK(s,k,c)/SetStateK/SetBlendK/SetTexK helpers in 20+ combinations, StateOf on each of 98/a0/9c (9 combos), color60 and color40 as loops (unrolled, ecx->edx copy), whole-block InitLight(s, lit) helpers, a float-parameter helper over 98..6c, float/const locals, struct ColorF temps (go through the stack), unsigned/long a0, chained blend/state assigns, an early dead color60 store (DSE before RA), HasFlag(flags, 2) test. Colour-first orders keep 2=edx/0xf imm but emit colours first (48-51). Int-indexed SetBlendK on 18 (or SetTexK/SetStateK anywhere) moves the 1.0f load below the texture store: 35 -> 32 with the current 98,60[0],a0 order (single-use helper = steering, not kept). Left as before: 60[0] after 98 and the 1.0f load position.
// 2026-12-05 rung 10: 192 -> 51 differing bytes (2926/2926), ~400 compiles. (1) The sprite list is the real inline ObjectList<T>::AddTail (sound.h): same bytes as the ADD_SPRITE macro without its __asm dec, and it spends the inline budget that 28 of the 30 Bal(1) pads faked. (2) Plain std::string (`a = dir + "x"`) gives the same code as the NameString/SoundPath/AssignStd twins: twins dropped; c_str() now relocates to _Nullstr's _C, which is what 0x4e1344 is (Func414480 returns it), so reloccheck reports an alias note against the "" twin in CarObject (not a definite finding). (3) Store order: the original keeps stores in source order and only hoists the free-list load/cmp to after the last eax store; VC6 does that when a later store goes through an inline accessor's returned pointer + non-zero offset (Sky::AddLayer lever). Accessor stores found per site: flares Front/Rear unk9c; Brake/Reverse color40[0..3]; meters blend.dst, unk20, color40[0]; light blend.dst, unk9c. All volatiles and the MeterInit/LightState/Ones60 helpers dropped; six of seven sprites are exact. Left (one hunk, 8 insns, light sprite): the original loads 1.0f into ecx right after the blend stores and emits 98/a0/9c before color60; ours loads it before the texture store and emits color60 first (source order color60, 98, a0, 9c is needed for the register choice 2->edx, 1.0f->ecx, 0xf immediate and the final `test dl`). Tried there: order 98,a0,9c,color60 with accessor stores on blend.dst/98/a0/9c/color60[0] in 14 combinations (wrong registers: 2->ecx, 0xf->edx); a duplicate early color60 store (dead-store removed before register allocation unless the later one differs, then one extra store stays: 3 insns off, +3 bytes). Failed generally: inline setters for every field (plain or __forceinline; do not pin, over-spend the budget), SpriteColor-style operator float* (pins [1..3] only, over-spends), `v->flareFront->` member spelling, a smart-pointer operator->, an identity accessor P(s)->, real `s->name = "flare brake"` (assign(const char*) stays a call).
// 2026-12-04 rung 7: last raw offset (windows+0x60) typed via TextureAlphaView::alphaBoost, still 2926/192 (unchanged). The remaining raw item is the ADD_SPRITE inline asm dec: --/-=/volatile forms give 2935/2975 bytes, 1696-2033 differing, so it stays. All other accesses were already typed through CarTextureView/FlareSprite.
// 2026-11-18 iter8: meters unk24 moved after the color40 stores (MeterInit, color40, unk24, 98, 9c): 194 -> 192 bytes. Volatiles (3x unk98=0xb, Brake color40[0]) NOT removable: each removal costs +8..+35 bytes because 60..98 (edi/imm) and 18/1c stores sink past the free-list cmp while the eax 1.0f stores stay; helper groups (Zero60, 98+Ones40, whole brake group, Fill4 via float*), 0.0f literals, alias pointer, inline Bal-1 tweaks all stayed at 229 without the volatile. Reverse unk98 volatile also causes hunk B (ecx=2 before the [ebx] store); without it that order is right but 18/1c sink.
// 2026-11-18: light sprite: color60 x4 stored BEFORE unk98/unka0 (was after): 63 -> 60 insns, still 2923 bytes. Failed: unk9c right after unka0 (69, 0xf/2 swap regs); original order is 18,1c,98,a0,9c,60..6c but source in that order gives wrong reg assignment.
// 2026-11-18 round 3: meters MeterInit placed between unk24 and the 98/9c stores (flat order 24, MeterInit, color40, 98, 9c): raw 36 -> 32, norm 50 unchanged, size 2926. Failed (~28 compiles): extra helpers (MBU/MO60/MO40/MR splits) shift size and wreck the function (norm ~250-300; helper count matters); 9 other meter orders (norm 50-66); Front flare reorders of color60 zeros/blend/unk98/unk9c (norm 50-58). Meter 18/1c/20 all sink after the cmp together with 24/98/9c; original keeps 18,1c,20 and the 1.0f stores before it.
// 2026-11-18 round 2: light sprite as __forceinline helpers Ones60(color60 x4) THEN LightState(18,1c,98,a0,9c literals) + meters MeterInit(blend 5/6, color60, unk20): 60 -> 48 insns (reverse order LightState-first: 67; 98/a0 and 9c in separate helpers: 67). Meters 18/1c/20 still sink below the cmp even inside helpers; Ones40 helper on any flare breaks the block (266); SetBlend helper on flares no change.
// 2026-11-17 (~30 compiles, unchanged): meters sites store 0x18/0x1c/0x20 in source order in the original (ours sinks them before the jne); whole-block and partial __forceinline helpers do not pin them here; light sprite 0xf CSE and 0x9c position unchanged by 9 orders.
// 2026-11-15 pass: light sprite unk9c store moved after the color stores (before unk20): 66 -> 63 insns, 1115 -> 1101 bytes, 2923 bytes. Tried: meters store reorders (m1-m6, 64-70), volatile on blendSrc/Dst, unk9c at end / after lightSprite (no better).
// 2026-11-13 pass: spriteCount non-volatile, tail store before ++count, SpriteName temp via pointer, AssignStd(b, dir + "x") (std::string temp, inline dtor): 1532->1115 bytes, 119->66 insns, 2936->2924. Left: meters stores 18/1c/20 scheduled late (2 sites), light sprite 2-in-edx/test dl, Brake/Reverse eax/edi load order; 300 store permutations per site found nothing better; QuadF helper and stale-volatile removal were worse.
// 2026-10-31: 30 trailing discarded Bal(1) calls (N 27..37; fewer do nothing, 38+ over-spend) keep the early-return _Tidy calls out of line, chained cache stores reversed: 190->150 insns. Tried: JoinPath temp as the Assign argument (worse, 2977 bytes). Still differs: ADD_SPRITE count inc scheduling (mov/inc/mov vs inc mem), the original passes the operator+ result eax straight to Assign instead of lea of a named tmp, sprite store order.
// Tried 2026-11-01 re-pass: ADD_SPRITE with count inc before the tail store and the free-list next in a block temp, flareBrake stored before the name Assign, volatile color40[0] at the Brake site: 311->263 diff lines. Count inc deferral past the next call's arg pushes, node reg (ecx vs edx) and color40/color60 store order at Brake/Reverse sites still differ (about 120 insns; permute not run, too far).
// Built 2983 bytes against 2926, 1773 differing bytes. Volatile stores at three flare sites plus the explicit
// free-count DEC reduce the mismatch; target still differs in register/scheduling choices and sprite-list updates.
// Loads the flare sprites, the light, window and overlay textures of the car from its data directory.
// 2026-12-08 steering cleanup (merge): the discarded Bal() inline-budget ballast calls removed (dummy statements in a non-exact function, LOOP.md rule; same ruling as 2026-12-06): 2926/35 -> 3129/1459 (built/differing). The ballast stood in for inline expansions the original spends here and we lack (NOTES 'VC6 inline budget': spent from the end backwards); finding those real inline sites (hand-expanded STL, inline accessors/ctors) is the lead, and the ballast count is the measure of how many are missing.
// 2026-12-08 m2 (~100 compiles): 3129/1459 -> 2926/35 without ballast. The two missing inline expansions sit after the Mph assign (Bal probes: two sites after it give 2926/35, before it 3108): the meters blocks now set blend.src and state.unk98 through BlendOf/StateOf like their other blend/state stores (both blocks, symmetric; neutral picks among 11 stores: src, unk98; color60/color40/unk24/unk9c cost 16-34 bytes). Light-sprite accessor sweeps (64 compiles, orders x BlendOf/StateOf/MaterialOf subsets) never change the size; StateOf on unka0 (with unk9c) gives 32, same hunk otherwise (single-use accessor, not kept).
// 2026-12-13 (iteration 141, rung 3b, ~135 compiles, no change kept, still 35): light-block sweeps: 1.0f store (color60[0]) at 7 positions and unk3c at 5 positions (best 35, same), plus 120 random neighbour-swap orders with random BlendOf/StateOf/MaterialOf accessor subsets on src/98/a0/color60[0,1]/3c/20/color70[0]/color40[0]/24 (best 32 bytes, 2-5 insns, always steered single-use accessors; none exact). Left as in iteration 128: 1.0f load above the 1c store and color60[0] after 98.
// 2026-12-17 (iteration 251, 2 compiles, no change kept, still 35): light sprite unka0 before color60[0] (2923/1012), blend.src before the texture store (2926/74); the 1.0f-before-texture-store hunk is unchanged. Not a store-order issue within this block.
// 2026-12-22 (iteration 297, ~21 compiles, nothing kept): scheduling-window lever (NOTES iteration 296) checked on the light block. Plain natural order 18,1c,98,a0,9c,60: 2924/1074 (9c hoisted next to 1c, 2 and 1.0f share ecx, 0xf in edx); natural order keeping BlendOf dst / StateOf 9c: 2924/1070. On the current order: BlendOf src, StateOf 98, plain dst, `lit` assigned in a chain, a braking temp: 35 unchanged. Probes (removed): 1-8 global stores before the light block or 1-4 inside it leave the 1.0f load at the block top (the probes sink out of the block), and a load/store probe at three positions in the natural order keeps 2 in ecx: the hoist is neither an instruction-count window nor a register-rotation phase.
// 2026-12-23 (iteration 322, 9 variants, nothing kept, still 35): one SetColor helper for all colour groups (float*, reference to array, chained), on
// the current and on the natural store order of the light block: 62 to 173 changed lines against 4 (the extra inline sites shift the budget).
// 2026-12-23 (iteration 329, ~14 variants, nothing kept, still 35), traced. In the natural order of the light block (18, 1c, 98, a0, 9c, 60.., 3c,
// 70.., 20, lightSprite, 40.., 24) the scheduler already gives the original's order; only the registers of the constants 2 / 0xf / 1.0f are wrong.
// Condition: the 0xf web (2 references, priority 18, only edx allowed) must get no register, so the 1.0f web must be live across both 0xf stores
// and overlap the web of 2; then 2 takes edx and `test dl` follows. This replaces the older condition on the 1.0f load's priority. Colours first
// gives the registers but stores the colours before 98 / a0 / 9c. int& setters add no scheduler edges (7 forms).
// 2026-12-23 (iteration 332, 15 variants, nothing kept, still 35): the 1.0f web is not lengthened by one colour object shared by color60 and color40 (declared
// before the texture store or before unk98), by a temporary colour object, or by Sprite::SetColor for color60 / color40 / color70: the constant is
// propagated and the object is gone before the registers are chosen (2 in ecx, 0xf in edx, as in every natural order). The exit as `if (!(flags & 2)) { ... }`
// around the rest: 125 changed lines.
// 2026-12-23 (iteration 333, 37 variants, nothing kept, still 35), traced. Two separate conditions, the first one solved:
// (1) Order. Natural order 18, 1c, 98, a0, 9c, 60.. gives the original's schedule when the `1.0f` load (priority = height + uses) ranks below the load of 2 and both
//     blend stores but above the 98 store. That needs alias edges from accessor stores at a non-zero offset (a store at offset 0 of the sub-object adds none): 1c, a0 and
//     9c through BlendOf / StateOf and either 18 as well (a blend group that starts before 0x18) or one to three later ones (unk20 as in the meters; computed only).
// (2) Registers. 2 / 0xf / 1.0f = edx / none / ecx only if 1.0f is used before the 0xf store at a0. Proof (diagnosis, not the original): with (1) by a blend group from 0x14
//     and one extra 1.0f store to another object before the 98 store, the block is the original's, instruction for instruction, plus that store. The original has no such
//     store, so its 1.0f use leaves no code; not found. No effect on the registers: if / switch / do blocks around the blend stores, float / double / int locals and const
//     float& parameters for 1.0f, four spellings of the flags test (a fifth, `int bare = v->flags & 2;`, gives 2 edx but 0xf ecx: 180 lines). A pending 1.0f store cannot be delayed past a0 / 9c by any edge set (computed).
```

## Retired fakematch tags (2026-12-25 (iteration 357); previous code: commit 6ddca828)

Car::Car 0x45e480, the drive light:

```
    Set3f(&so->color.x, driveLightColor.x, driveLightColor.y, driveLightColor.z);
    // fakematch: 2026-12-23 (iteration 325): color134 is the fourth float of the colour (as in Set4f). Written through a pointer to the colour, the store
    // gets an alias edge from Set4f's fourth store, which the original's order needs. Previous line: `so->color134 = 0;` (commit f872774b).
    float* tint = &so->color.x;
    tint[3] = 0;
```

include/car.h, CarMaterialNode:

```
// fakematch: 2026-12-16 (iteration 246): the material node typedef of src/unk_45e480.cpp (its out-of-line Next 0x464990 / Data 0x4649a0 are defined through it;
// named CarMaterialNode because src/car_render.cpp has its own MaterialNode view of the same node)
// lives here, next to the Car's material lists: the lists' element type change (CarList<Sprite*>, std::vector<Sprite*>) flipped winmain's
// FUN_004a2440 (1973 bytes, the declaration-count reactor); typedef k-probes at this point: exact at +1, +2, +3.
```

include/car.h, the dashboard origin:

```
// 2026-12-15 (iteration 212 merge): fakematch: the x/y + xy[2] union is the declaration shape, not evidence: plain `float x, y;` flips FUN_004a2440
// (winmain.cpp, the declaration-count reactor); `float xy[2]` alone and this union are exact. The gauges read x and y.
```

include/car.h, four declarations withdrawn in the residue fix of 205:

```
    // fakematch: 2026-12-15 (iteration 205): these four real declarations are the residue that keeps FUN_004a2440 0x4a2440 (winmain.cpp)
    // exact after the iteration-205 members above (it needs +6..+12 symbols after them, see analysis/NOTES.md); a probe of unused typedefs found the residue.
```

## include/car.h: two tags on the choice of data members, moved 2026-12-25 (iteration 361)

Each said that a set of members was declared at that time because of the number of symbols it adds. All of them are plain typed members that the code uses, the fields around
them have since been declared too, and FUN_004a2440 is SetupDlgProc, so no choice is left. Checked: every name below is declared in the class outside `#if 0` and used in src/.

```
    // fakematch: 2026-12-15 (iteration 205 residue fix): FUN_004a2440 0x4a2440 (winmain.cpp, a declaration-count reactor) is exact only with +6..+12
    // symbols after the iteration-205 members; the residue is +10 real members: car.ini locations (interiorLoc..coDriverLoc 0xff4..0x1030,
    // damageSpeedMin/Max 0x1080) and dashboard overlay values (0x1ed8..0x1f08), named from the CarIniView of src/unk_45e480.cpp.
    // fakematch: 2026-12-15 (iteration 210, Car plan step 5): the one-class switch moved two declaration-count reactors, FUN_004a2440 0x4a2440
    // (winmain.cpp) and SaveGame::LoadSlot 0x44d6a0 (unk_44d260.cpp); unused-typedef probes: exact again with +14..+16 symbols (LoadSlot
    // +6..+16). The residue is +14 real members named from the car views: contactTimer/effectsTimer/tracksTimer 0x1414 (Car::Update,
    // W4_CarView), the gauge maxima 0x1f08..0x1f14 (CarIniView), the nine event words 0x1f2b0..0x1f2d0 (CarSoundView, CarDamageView,
    // the respawn and light views) and CarSlot12's id/aux/timeout (CarSoundView's CrashSlot). Only the choice of this set is steered.
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static __forceinline void HingeAxes(
// ----
static __forceinline void SetEffectTexture(
// ----
    COPY3(t3, config.GetVector3("OverlaySpeedSize"));
// ----
    COPY3(t3, config.GetVector3("OverlayRpmSize"));
// ----
    dst.x = c.x;
    dst.y = c.y;
    dst.z = c.z;
// ----
    std::vector<Tri*>& first = car->placementQuery.hits;
    first.erase(first.begin(), first.end());
    std::vector<Tri*>& second = car->nearbyQuery.hits;
    second.erase(second.begin(), second.end());
// ----
    Car* car = this;   // in ResetControls and ResetState, every member through it
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
static inline void SetTyre3(TyreF3& d, const Vec3& c) { d.v[0] = c.x; d.v[1] = c.y; d.v[2] = c.z; }
static inline void SetTyre2(TyreF2& d, const Vec2& c) { d.v[0] = c.x; d.v[1] = c.y; }
```

## 2026-12-28 (iteration 364): `Car::LoadCarIni` 0x462350 and `Car::AttachStage` 0x464530

LoadCarIni: the double and the local `mass` are gone. The mass goes straight into bodyMass, and both uses (the moment of inertia, the load) read bodyMass; with a
local for either use it is 4488 bytes long instead of 4484.

AttachStage: the sprites are passed directly. SetEffectTexture stays tagged: every plain store form gives the same 26 bytes.

## 2026-12-28 (iteration 365): `Car::Car` 0x45e480, `Car::LoadTextures` 0x463940, `Car::AttachStage` 0x464530

Car::Car: free helpers and one-use locals replaced by members of the classes. Found with an offline model of the inline budget (every decision of the
constructor simulated for all combinations of the spellings, then the candidates compiled); 44 of 230 candidates were exact.
- `spring[i].anchor = t->position` (was a reference and three stores), `light->position = part->position` (was SetPosition), `light->texture = ...` (was SetTexture).
- CarSpring::SetSpringConst / SetBumper (were SetSpringC / SetBumper), SpringFollower::Set (was SetFollower), Sprite::SetColor (was Set4f).
- Wheel::SetRadius with the relaxation rates (were the locals radius and k), Wheel::SetFfFrictionLoad / SetFfCenteringLoad (were the locals frontC and rearC).
- CarLight::SetMirror is new and there for the inline budget only.
Still helpers: PassFloat, Set2f, Set3f, SetDriven, SetLampSprite, SetZero, SetInertia, SetEffect, IsNamed, AddText. As members (SetBias, SetExponent, SetDriven, SetInertia,
Vec3::Zero) or, for SetEffect, as a plain store they give the same code in their place, but no combination with all of them keeps the inline decisions.
`dir += "/"` likewise: no exact combination found. The byte `mov [edx+eax]` against `[eax+edx]` in `body->name = ...` does not depend on the number of symbols
(tested in steps of 128 up to 1920 more in front: no change).

SoundSlot members in car.h: the implicit constructors are inline sites of Car::Car (13621 bytes); no combination of its other spellings meets the budget. An array of
five also breaks the destructor (2222 bytes instead of 2276).

LoadTextures: Sprite::SetTexture as a member gives 5 nodes more than the free helper; the locals `lit` and `interior` are gone (2432 nodes, 2431 needed). Without `braking` or the
`!= 0` tests as well it falls under the limit; the chained stores need 9 nodes more.

AttachStage: Effect::SetTexture (was SetEffectTexture) and Light::SetIntensity (was PassFloat). SetLightIntensity still needs PassFloat for the flare scale.

## 2026-12-28 (iteration 369): `Car::Car` 0x45e480

Changed: the brace block around the wheel loop is gone (size 13269, total before the path append 34323). A member CarSpring::SetDamping instead of Set2f(&spring[i].bump, ..) is exact
as well, but its five symbols in car.h use up the nearest spare position of Stage::LoadConfig (+5), so it was left out at first. In use since 2026-12-29 (see the end of analysis/history/headers.md).

Method: each spelling was compiled with the inliner's caller size held at 13271 (size.txt of tools/c2trace), which separates "other code" from "other budget", and
combinations were replayed offline. Spellings that change the code by themselves at an equal size and number of sites: the `row` pointer in the fullEffects test, fullEffects as one
expression, `LoadModel(t->FirstMesh())`, a Wheel reference in the wheel loop, SetTravel for Set3f, SetColor with three values for the light's second colour.
Changing the code as well, but with other sites and so not separated from the budget: `m` instead of `it->Data()`, stores instead of SpringFollower::Set, SetSpringConst or SetBumper.
Not changing it: chained zero stores, one loop for tyre and tyreLod, SetDriven, SetInertia, SetEffect and SetGlassSprite as members.
Without the logs, 19 of these spellings in all combinations: none that drops PassFloat, SetMirror or AddText keeps the inline decisions.

LEAD, the form with the 29 logs of 1.00. Logs, plain `dir += "/"`, CarLight::SetTexture / SetBias / SetMirror / SetExponent, and members for the wheel, spring, effect
and glass helpers (13918 nodes, 292 sites) give the shares 110, 111, 344, 438, 1393, 1423: every decision of the original before the last append. The total there is 35793 and has to be 1440 to
1580 lower. A forced site counts as a site but adds nothing to the total. With __forceinline on the empty constructors and destructors of Vec3, Vec2 and MatrixRow
it is 34836, still 480 to 620 too high; compiled, 13644 bytes and 824 differ. Evidence for and against:
- Constructor and destructor forced (Vec3 alone, whole program): only Car::Car and Stage::Stage change, the two functions at the 35000 limit (Stage::Stage 8683 bytes, 138 differ).
  Stage::Stage in plain form with its logs is over the limit as well (analysis/history/stage.md).
- Vec3's operator= cannot be forced: ModelFile::ReadBlock, ReadMeshChunk, ReadBatch, ReadBatchSmall, ModelCacheState::UploadVertices and Stage::LoadConfig differ then.
- Combinations that reach every decision exist (for example with all of Vec3's constructors forced and named flare values instead of flare[4]), but they use spellings of the first list
  above, and compiled they are 3576 or more bytes off. Not a solution. `dir += "/"` also still has the operand order of one `lea`.
The logger macro itself is right: with `1 ? (void)0 :`, `if (0)`, `while (0)`, `(void)` or an empty inline function 5 to 10 exact functions of the 37 files with the header break.

## Car::Car 0x45e480, 2026-12-28: the plain body with the header rule, 4 bytes left

Body and headers: analysis/leads/math_forceinline_rule.patch (rule: NOTES-log.md, "The header rule"). 13705 bytes, all inline decisions right, 4 bytes of operand order
differ: instruction 549 (`lea eax,[ecx+edi]`, the append of `dir += "/"`) and 3436, 3489, 3491 (`path += "dirt.tga"`).

- The order follows the numbers of the function's own symbols. With the caller's size held at 13892 nodes and extra assigned locals at the top: 11 to 18 more fix the
  path append, and only 549 is left; from 19 on 2780 (`go->name = "rearlights left"`) changes. 144, 176, 208 leave only 2780; 496 to 624 in steps of 32 only 2356
  (`so->name = "drive light"`); 784 only 1861. No count fixes all. Declarations outside the function (1 to 1984) and temporaries (64 to 928) change nothing.
- 22 combinations of the plain and helper spellings that keep every inline decision (found by replaying the trace), all compiled: 4 bytes at best. All of them write
  `dir += "/"`. With AddText kept, 196,000 sampled combinations replayed: none keeps the decisions.
- AddText with the local `slash` puts 549 right but costs an inline decision later: 11 bytes at best (2961 to 3034) in 56 combinations.
- An empty constructor of RawVec3 (21 more sites) allows other combinations; the 44 compiled leave 6 bytes at best, always with 549.

2026-12-29, one half of it found. All numbers are for the lead (header rule and plain body), not for the source in src.
- One counter hands out numbers in blocks of 32 to all symbol classes. At 549 the length of "/" has number 3831 and must reach 4096. The first shared-expression temporary
  has number 5504, and 2780 changes when its block moves up.
- `static inline int IsNamed(..) { return stricmp(name, other); }` with `!IsNamed(..)` in the 40 callers leaves the size and the 4 bytes as they are, but the first
  temporary drops to 5216. So 2780 has 288 numbers of room, not 16. The other functions of car.cpp stay exact; the whole tree was not compiled with it. The helper is
  ours, so the only evidence for `int` is this result. `int` with `!stricmp` gives 5312, `bool` with `== 0` changes nothing; `== 0` at the caller, a forced helper
  or none at all lose inline decisions.
- As a test only: with it, 176 or 208 extra assigned locals at the top and the caller's size held at 13892, no instruction differs. Without it no count did that.
- Still missing: about 150 to 290 more symbols of the function's own before the first append, at a caller size that may move by -8 to +46 nodes only.
- Not the source of them: the SoundSlot members (no change of the numbers, 200 nodes more), an empty RawVec3 constructor (42 symbols for 231 nodes), constructors of
  Vec3 and Vec2 (they give their number back), other spellings of the statements (3 to 6 nodes per symbol; estimated under 100 symbols in total).
- The 1.00 constructor (0x4583b0) read against this one: nothing in it supplies the missing symbols. Up to the first append it has the same member constructors, no value that
  is computed there and unused here, and no setter out of line. It does show an order, since stores do not cross the log calls: `hoodCrash` and `trunkCrash` are cleared
  after the log "hood/trunk settings", `glow`, `lightTex` and `glowMaterial` after "reset collisionlist". Same 4 bytes; in the lead patch now, with the `int` helper.

## Car::Car 0x45e480, 2027-01-01: the plain body

Since 2027-01-01 the constructor has its plain body with the 29 log statements of the 1.00 build, on top of the header rule
(small members of the math classes `__forceinline`). What closed the last 4 bytes:

- `light`, `part` and `go` are one variable each for all branches and loops, and the row of the spring table is read as
  `frontRest[setup[2]]`, without the local `level`. The three bytes of `path += "dirt.tga"` depend only on the number of
  named-local symbols modulo 32: 189 was wrong, 175 is right (so were 201 and 205, with test locals).
- `dir += "/"` still needs the local for the length (1 byte). The plain form would be exact with 224 or 256 more
  temporaries in the constructor. The 1.00 code (0x4583b0) has the same operand order, and the plain form misses it there too.
- Numbering: the constructor's own body is numbered first, then the inlined bodies. Temporaries and named symbols draw
  blocks of 32 numbers from one counter.
- The setters: of 256 combinations of setter calls and plain stores for eight groups (mirror, texture, bias, exponent, driven,
  inertia, effect, travel), only the one with all setters is exact.

The comment that stood above the constructor before:

// Sets up a car: default values, the car and part models with their names, springs, lamp and window materials, lights, shadow, textures and the driver.
// - number: the slots of a frame above 0x80 bytes go through an unstable quicksort (c2 0x10761bf0) on references * 1000 / size. number has 7 references (3 uses, 4 from
//   the two inline-asm blocks of FloatToInt), the slot that tyreLod shares with the three CarPath temporaries has 15 / 16: number comes first only with a size of 5, 6 or 7.
//   The same sort places the five locals of the material loop (the window* locals).
// - Exact with std::string, std::vector::push_back, List::Next / Data and ModelObject::FirstMesh.
// - Every inline decision follows from the share budget / sites left (tools/c2trace/plan.py): first `+=` at most 110 and the second at least 111, "drive light" at
//   most 369, "rearlights left" 416 to 493, the last push_back 1320 to 1431, the path copy 1348 is enough, total before the path append 34110 to 34355.
//   Here: 110, 111, 328, 417, 1327, 1348, 34323. Braces count (2 nodes each), so a brace around a single statement can move a share. No DEBUG_LOG lines: with the
//   29 of 1.00 the total is 35545, past the limit of 35000, and the first `+=` gets 116.
// - The operands of the window flags: the load goes first when the number of the temporary that holds &m->flags is 2 or 3 modulo 4 (key: number << 14).
// - MatrixRow has a constructor and destructor, so each of the three SceneTransform members costs 80 nodes (total before the path append 34354). A one-use
//   local for the model cache flips two operand orders of the path append (3 bytes).
// - LEAD (2026-12-28): with the 29 logs, plain `dir += "/"` and a member setter for every helper (CarLight::SetTexture, SetBias, SetExponent too) every share is the
//   original's; only the total is about 1500 nodes too high. Empty __forceinline constructors and destructors of Vec3, Vec2 and MatrixRow would save 957 of them.
// Several other combinations of the same neutral spellings are exact too, so the helpers above are one consistent choice, not a proof.

## Notes moved from the source (2027-01-01)

### File and conventions of Car::Car 0x45e480

```
// 0x4649f0..0x464aa0 (PaceNoteQueue dtor, Car::ResetMessage, LightRec ctor, SoundLayer ctor/dtor) are compiler-generated or inline members the Car constructor uses (COMDATs the linker placed after pair 0x4649c0).
// ---- declarations for the constructor 0x45e480 ----
//
// Conventions of this file (details in the notes of the constructor):
//  - VC6 spends a small inline budget per function: the later call sites get expanded, the earlier ones stay calls.
//    The constructor is so large that its early std::string / std::vector calls (0x402700 _Tidy, 0x402980 _Grow,
//    0x402960 _Eos, 0x403ba0 append, 0x4bcf30 reserve, 0x409130 operator+) are out of line while the late ones are
//    expanded. The inline shares are given above the constructor.
```

### Car::~Car 0x461a40

```
// Matches with the null checks on the two glow deletes in the first light loop: the glow array then has more
// accesses in the loop than the light arrays, which makes VC6 copy &lightFrontRight[0] (`lea eax; mov ebp,eax`).
```

### Car::LoadCarIni 0x462350

```
// HingeAxes uses math.h cosf/sinf.
    // The wiper angles read 0x4e1e80, neither kDegToRad's 0x4e1e84 nor the literal 0x4e1b54: a division gives a constant of its own (a guess).
    // `* 3.1415927f / 180.0f` gives such a third constant too, but then 174 bytes differ here (not solved).
```

### Car::LoadTextures 0x463940

```
// ===== LoadTextures (0x463940) =====

// With the real Sprite and Sprite::SetColor the scheduler gives the
// original order for every store of LoadTextures.

// FUNCTION: RALLYTROPHY 0x463940
// Loads the car's flare, light, window and meter textures from its directory and sets up their sprites.
// Exact with the real Sprite class, Sprite::SetColor for every colour group and each sprite written through its member. SetColor(emissive) stands before the
// state words of the light sprite and the scheduler moves its stores down.
// Inline budget: the first ten ~string calls must stay calls to _Tidy and the last five must be expanded. Writing through the members and the lamp / light
// records, with one store statement per lamp and light, makes the body large enough (1 node above the lower limit, 340 below the upper one).
// fakematch: 2026-12-24 (iteration 343): on the Car's own members the plain body is 20 nodes under that lower limit (2411, needs 2431); Sprite::SetTexture, the arrays
// meters / lightTex, the local `braking` and the `!= 0` tests supply them.
// fakematch: 2026-12-23 (iteration 334): the separate stores of `damaged` and `windows` (previously chained assignments) were chosen because they supply the
// last 14 nodes of that budget; the trace shows that the nodes are missing, not that they come from these lines.
```

### Car::AttachStage 0x464530

```
// The five emitter textures go through Effect::SetTexture; a store through the derived member is scheduled differently.
```

## Car::Car 0x45e480, 2027-01-01: CarWindow and LightRec without setters

Both had `void SetMaterial(Sprite* sprite) { target = &sprite->texture; intact = sprite->texture; }` for the constructor only. Now the eight places store
`target` and `intact` themselves. Changed with it, because the function is exact only with all of these together:

- `so->position = (const Vec3&)driveLightPos;` (was three component stores);
- `interiorHi` and `parallelShadow` are used directly (were the locals `o` and `ro`);
- `part` is declared in each of its two loops (was shared);
- `it->Data()->surfaceId` (was `m->surfaceId`), tagged.

Method: the inline decisions of the constructor were replayed for about 10 million combinations of 20 plain spellings (setters as stores, `Clear()` for the
chained zero stores, whole assignment of the light position, `it->Data()` for `m`). About 1,950 combinations keep every decision of the original. Of these,
and with up to six neutral changes of locals, about 1,800 were compiled; three are exact (also: LightRec alone with the whole assignment; LightRec alone with two more
`it->Data()`).

- `it->Data()->texture` as an argument costs the site that the setter had, so these two setters can go; a plain store in place of any other setter
  loses a site, and the first `+=` of the path then gets another share.
- Left over in most combinations that keep the decisions: 3 bytes (`path += "dirt.tga"`) and 47 bytes (the operands of the window flags).
  Both depend on the numbers of the function's symbols and temporaries only.
- SoundSlot members in car.h (`slotSound0`, `slotSurface0` and so on as one member each) keep every decision together with `Clear()` for the four
  zeroed vectors and without the two setters: 3 bytes off. ~Car and car_sounds.cpp are exact with them. This is the best start for the next try.
- RawVec3 members as Vec3 are ruled out: ~Car then starts with unwind state 0x62 instead of 0x4d, 21 states too many.
- SpringFollower::Set as five stores: 156 bytes differ with every inline decision right (order of the stores).

~Car 0x461a40: none of 14 loops in ~List, nor 60 forms of List::RemoveHead, gives the loops of ~Car (at best 343 bytes differ). `while (Head()) RemoveHead();` is
exact in the texture cache, the model cache and the plugin loader, but not in ~SoundSystem.

Car::Car again, the same day, with the conversion from RawVec3 to `const Vec3&` (history/car_animation.md): `so->position = driveLightPos;` and
`m->surfaceId` are exact, so the second `it->Data()` and its tag were not needed.

## Car::Car 0x45e480, 2027-01-01: which setters the code shows

- Exact and simpler: one condition for the "#E" materials (was two nested ifs), SetRadius without the local `k`
  (include/wheel.h). `SetMirror()` without an argument is exact here as well, but Stage::LoadConfig then has 6 differing bytes (number of symbols).
- A float copied by a plain store is loaded with `mov`; passed through an inline function it is loaded with `fld` and stored with `fstp`, several arguments from
  right to left. The original has the second form at SetSpringConst, SetBumper, SetDamping, SetTravel, SetInertia, CarLight::SetBias and SetExponent, and at
  Light::SetIntensity in AttachStage. So these values went through inline functions. SetDriven, SetMirror, CarLight::SetTexture, SetEffect and
  SetIntensity(1.0f) give the same code either way; only the inline budget asks for them.
- SpringFollower::Set as five stores: 148 bytes at best over the orders of the stores, with every inline decision right.

LEAD, SoundSlot members in car.h: with `so->intensity = 1.0f`, `m->effect = ..` in both places and `Clear()` for driverBodyPosition, driverHeadPosition and driverSway,
13705 bytes and 3 differ (`path += "dirt.tga"`). Two of the three Clear() are enough; the cockpitCameraSway one may come with it. With 19 to 25 unused locals in
front (test only) it is exact, so the numbers of the function's own symbols and temporaries are off. Declarations in headers do not move them (16 more members of
Sprite: no change), nor do constructors, a destructor or a base class in SoundSlot. All 134 combinations of plain setters that keep the inline decisions, 200 more with neutral
changes of wording and 5,920 forms of a random search: 3 bytes at best.

Exact in car.cpp, but not used: `m->effect = ..` instead of SetEffect together with references for the two vectors of the CarBody constructor. Stage::Stage has
1 differing byte then (inline total 35011 before the last destructor instead of 35001), Stage::LoadConfig 6.

## Car::AttachStage 0x464530, 2027-01-01

Five plain texture stores in all 120 orders, the 48 chained forms and 24 forms with a local for the shared sprite: 26 bytes at best. An accessor of Stage for the flare
scale gives the same code as the local `flareScale`; one for the whole scene or for the particle sprites does not.
A random search from the form without setters and local: 1,640 forms, none exact.

## Car::LoadTextures 0x463940, 2027-01-01

Inline nodes of the plain forms (2432 now, 2431 needed): without Sprite::SetTexture 2417, without `braking` 2427, chained stores 2414, `if (flags & 2)` 2430, all
2404. An assignment of `std::string("flare brake")` adds 24, a cube map made without its local takes 2. SetColor with a reference to an array: 2387.

## 0x464530 `Car::AttachStage`: compared with the 1.00 build

2027-01-02: 1.00 expands SetEnvironmentMap here and stores the texture of the side sprite once more. It passes flareAlphaScale with fld / push / fstp and copies the light intensity with fld / fstp, as the local and the setter do; the plain forms give integer moves.

## 0x461a40 `??1Car@@QAE@XZ`: compared with the 1.00 build

2027-01-02: The list destructor of 1.00 has the instructions of the written-out Remove (204 lines off in all, 241 with Head / Remove).

## Car::Car 0x45e480, Car::LoadTextures 0x463940, Car::AttachStage 0x464530, 2027-01-02

- Car::Car, tag gone: `so->color.Set(1.0f, 1.0f, 0.85f, 0.0f)` replaces Sprite::SetColor on the light's color. Light::color is a ColorF (it was a Vec3 and a float colorAlpha), as the diffuse
  color of a D3DLIGHT8. The constructor allows 14015 to 14037 nodes: Light::SetColor has to store through `v[]` and the alpha has to be written `so->color.a`; `v[3]` is one node too
  many (14038, 13801 bytes), and SetColor through r, g, b gives 13782 bytes.
- LoadTextures, one of two tags gone: the separate stores of `damaged` and `windows` are not needed for the inline budget any more. The function has 2455 nodes in a window of
  2431 to 2472, and the chained stores (right to left) are exact too. Sprite::SetTexture stays tagged: without it 2440 nodes, 2466 needed.
- AttachStage: `windowsMaterial->factorColor = ...` replaces a memcpy.

## Car::LoadTextures 0x463940, 2027-01-02: tag gone

Exact, and the same code as 1.00, with plain `->texture = ..` stores, ColorF::Set, and members with names of their own for arrays that are only indexed with constants: `flareMaterials[4]` is
flareFront, flareRear, flareBrake and flareReverse, `meters[2]` is metersKmh and metersMph, `lightTex[2]` is lightsLit and lightsBraking. 2262 nodes; the window of the original's calls is 2113 to
2271. Replaced: Sprite::SetTexture (tagged, for its nodes). With sprite locals instead of the members none of 256 combinations and 700 orders is exact.

## Car::Car 0x45e480, 2027-01-02: members instead of arrays (tags kept)

glow, setup, crashSample, flare and windowEffect are indexed with constants only; as single members they save 12, 34, 2, 72 and 8 nodes. The decisions were replayed for all combinations of these
with 8 plain setters, SoundSlot members and `Clear()`; about 130 forms were compiled.
- `dir += "/"`, `m->effect = ..` and single members for glow, crashSample and flare: 13705 bytes, 1 differs (0x99e, the operands of one `lea`).
- SoundSlot members, `dir += "/"`, plain mirror and intensity stores, single members, `Clear()` for the four vectors: 13705 bytes, 4 differ (0x99e, 0x31c0, 0x3247, 0x324d).
- Unused locals in front (0 to 196) change nothing. The operand order at 0x99e turns with between 65 and 96 more shared expressions in front of it (test only). That many are missing, or the numbers
  wrap at another place.
- Plain `stricmp` for IsNamed keeps the original's calls in no combination. SetBias, SetExponent, SetSpringConst, SetBumper, SetDamping, SetTravel and SetInertia stay for their fld/fstp copies.

## Car::AttachStage 0x464530, 2027-01-02 (tags kept)

Plain texture stores 26 bytes, no `flareScale` 248, plain intensity 20; together 248.

## Car::Car 0x45e480, 2027-01-02: exact with SceneTransform::operator= (2 tags gone)

With the operator the constructor was 13727 bytes: each matrix assignment is an inline site. Exact (13705 bytes) with all of these together:
- the members of include/car.h in place of arrays (history/headers.md), SoundSlot members among them;
- plain stores `light->mirror = 1;`, `light->texture = ..;`, `m->effect = ..;` (were SetMirror, SetTexture, SetEffect);
- `driverBodyPosition.Clear()`, and so for driverHeadPosition, driverSway and cockpitCameraSway (were `v.x = v.y = v.z = 0`);
- `m->diffuse.a` (was `diffuse.v[3]`), `if (detailLevel ..)` and `&& effectDetail` (were `!= 0`);
- `SpotLight* so = driveLight = new SpotLight;` and `ModelObject* go = glowBrakeLeft = new ModelObject(..)`, `go` declared in each of its four branches (was shared by them, tagged).
Method: the inline decisions were replayed for 3,200 combinations of spellings, about 200 compiled. Each item alone taken back gives 13626 to 13836 bytes.
Still needed: `light` shared by the branches (4 bytes), IsNamed, AddText with its length local (with `dir += "/"` and SoundSlot members the node count does not fit), and
SetBias, SetExponent, SetInertia, SetDriven, SetFfFrictionLoad, SetFfCenteringLoad and the setters of CarSpring.

## Car::Car 0x45e480, 2027-01-02: IsNamed and AddText again (tags kept)

The inline decisions were replayed without IsNamed, with `dir += "/"`, and with both, for 1 to 44 more free sites at every twelfth place and 13,200 to 15,000 nodes: none gives the original's calls.
