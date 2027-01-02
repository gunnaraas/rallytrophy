# Attempt history: src/mesh_set.cpp (formerly src/unk_401c10.cpp)

## MeshSet::Load 0x401cf0 (exact since 2026-12-23, iteration 323)

Moved unchanged from the comment above the function.

```
// 2026-11-17 (~27 compiles, 200 insns unchanged): file->parts[k] in the loop (ref, begin()[k], const copy), k/i loop forms, member-alias stores of frames (int*, self, NParts helper): frames still forwarded in ebx; the cascade starts at the prologue.
// 1186 vs 1213 bytes; the call sequence matches (20 calls) and the message string is a twin shaped like the
// original (Tidy call, inline assign/append around _Grow). Left: register allocation (the original keeps `this`
// in a slot and re-reads `frames` for every allocation) and the frame layout (0x48 vs 0x40).
// Tried 2026-10-30 night: LoadBal(1) inline-budget calls N=2..20 (no effect: Tidy/Grow/_Xlen/Assign are already calls here, the string is not the cause); volatile `frames` reads (hoisting `new MV[fr]` size and `nf` via `*(volatile int*)&frames` -> 1207 bytes, count loop and prologue then match but 234 insns differ); count/pp/k loop-form variants. Still differs: this/file registers (esi/edi in original, `this` spilled at [esp+0x18]), pp[k] not strength-reduced in original (index + [esp+0x1c]), second-loop temporaries in stack slots, EH-state store position inside the message string build, frame 0x48.
// Tried 2026-11-01 re-pass: 20 variants (MeshSetLoader* volatile self with frames re-read via self for nf and both new MV[] sizes, volatile pp, count = count + t temp, nf via volatile pointer, elems re-read, decl order); best 1209 vs 1213 bytes, 227 insns differ (from ~235), not within permuter range; prologue (fs:0 load after the pushes), esi/edi roles and the 0x48 frame still differ.
// Pass 2026-11-13: MsgError::Copy calls Tidy(false) before Assign (the original's _Tidy + assign pair); MSSub* local per subs[i] in both vertex loops (236 -> 200 insns differ, 1186 -> 1183 bytes). 25 variants of frames/nf/pp/count/elems forms gave nothing more.
// Pass 2026-12-06 (rung 10, ~50 compiles, 884 -> 873 differing bytes, 1183 -> 1208 vs 1213): (1) the 1.00 build has `DEBUG_LOG("error in name")` in the else of the frame-name test (restored; byte-neutral here); (2) the message string is `MsgStr msg; msg = "Invalid frame '";` (default ctor = Tidy call, then operator= = assign(s)) so the EH state-3 store lands before the first _Grow call like the original, not at the first append; (3) the x of each vertex is read through the MSVert pointer (`vp->v[0]`) and y..w through the walking float pointer, which gives the original's two induction pointers (ebx = v, ecx = v + 5 floats); (4) `file->parts[k]` per iteration loads begin() after the loop guard like the original. A real std::string/std::logic_error gives 1217 bytes (_Tidy inline, not a call), so the twin stays. Measured but NOT kept as steering: reading frames through a local `int* fp = &frames` (new MV[*fp], nf = *fp) reproduces the original's reload of frames and the load/add/store of count (795 differing, 1225 bytes); `volatile int* fp` 685 (1228 bytes). Open: why the original forgets the stored frames value (esi/edi roles: this in esi spilled to [esp+0x18], file in edi) and the 0x48 frame.
// Pass 2026-12-08 (rung 3, ~65 compiles, no change kept: 873 differing, 1208 vs 1213): frames is forwarded in ebx because the store and all reads go through `this`; reading it through a second pointer to the same object (`MeshSetLoader* self = this; new MV[self->frames]; nf = self->frames`, store still via this) breaks that CSE and reproduces the original's reloads of frames, the load/add/store of count and the early `this` slot (795 differing, 177-195 insns differ) but costs +12 bytes (1225) and rotates esi/edi/ebp/ebx roles (this->ebp, file->esi, sl spilled); declaring self anywhere, using it for count/elems/owner/tint, `int* fp = &frames`, total-local count sums, count = count + t forms, `int c = count` all leave the roles unchanged. Steering (alias), not merged.
// Pass 2026-12-08 (iteration 92 structure pass, ~75 compiles, no change kept: insdiff --norm 425 -> 425 lines, 203 insns, 1208 vs 1213): the original homes `this` at [esp+0x18] and keeps no register for frames (esi reused as the hoisted frames temp at the count loop, nf reloaded via the slot), ours holds the size() temp in ebx all function long. Not moving it: free forceinline LoadImpl (not inlined: 387 lines), struct copy `tint = *(MeshVec*)first->pivot` (1212 bytes, lea form, 471), n0 local / chained / unsigned / `if (frames)` first-statement forms (size 1213 with n0 but 436), inline Get/Set/AddCount helpers, count = count + n forms, decl-order and scope moves of i/el/e/nf/px/py, nf read directly as `frames` (all byte-identical to base). Alias `self->frames` only for nf is the best shape (350 lines, 177 insns, prologue matches, but 1220 bytes and this lands in ebx): steering, not kept.
// Pass 2026-12-09 (iteration 116, rung 2b, ~8 compiles): MsgError::Copy no longer pre-zeroes ptr/len/res before Tidy(false) (Tidy sets them; the original has no such stores): insdiff lines 349 -> 247, size 1208 -> 1196 vs 1213 (further from the original size, but the throw tail and the three dead stores match now), 884 differing bytes. Scoping the inner subs loop index (own unsigned j) changed nothing. Vertex loop as `for (; m > 0; m--)` (the form of the first loop; was `if (m > 0) do ... while`) kept: insdiff 247 -> 128 lines, 1196 -> 1202 bytes, 904 differing bytes. Measured, not kept: a/b element pointers both declared first (1214 bytes, 765 differing, but 318 lines); Put3 forceinline helper for both groups (1166 bytes, 172 lines, one-use steering); nrm/pos walking pointers (worse); `MeshSetLoader* self = this; nf = self->frames` on top (1206 bytes, 101 lines, 847 differing: steering, not kept); volatile self (1214, 119). Remaining: this in ebp instead of esi, count load/add/store (ours add [mem]), ecx base at v+2 floats instead of v+5 in the vertex loop, edi vs 0xffffffff in the new-state stores (91-92).
// 2026-12-13 (iteration 135, rung 3b, ~68 compiles): the tint stores go through a local `int* t = (int*)tint.f` (was a cast per store): the pointer store kills VC6's forwarding of `frames`, so nf and the two new MV[] sizes reload it from this like the original: insdiff --norm 257 -> 233 lines, 1202 -> 1210 bytes (orig 1213), 904 -> 788 differing. Left: this/file registers (ours file=esi, this=ebp; original this=esi + home slot, file=edi), prologue fs:0 order and frame 0x40 vs 0x48, vertex loop induction base v+2 floats vs v+5 (pre-increment, vp->v[k] and reorder forms all worse), movsx order of name[5]/name[6]. Also tried: volatile frames/count (1209-1222, 285+ lines), escape stores of this, local `parts` reference (1203 bytes, 210 lines, 868 differing: smaller line count but further in bytes, not kept), inline alloc helper taking this (identical), `self` alias (steering, 212 lines), loop-form/statement-order variants (all identical or worse).
// 2026-12-14 (iteration 144, rung 3b, ~44 compiles): nf is read per iteration inside the k loop (`for (k = 0; k < frames; k++) { int nf = frames; ...`, no hoisted copy before the loop): 1210 -> 1213 bytes (exact size), 788 -> 54 differing, insdiff --norm 233 -> 85 lines; prologue, registers and frame now match. Left: v[1..5] base in the vertex loop (ours ecx = v+2 floats, original v+5; offset-indexed v+1..5 forms, v = vp->v, const float*, per-iteration v all worse: 310+ lines), idx/sublist slot swap [esp+0x20/0x24], `file->parts[0]` deref scratch (edx vs ecx; front()/begin()/temp forms identical or worse), register rotation of the two memcpy append sites (memcpy arg order, n split forms identical or worse).
// Merge review 2026-12-14 (iteration 144): the in-loop `int nf = frames;` (one use) was dropped; `idx >= frames` directly gives the same 1213 bytes / 54 differing / 36 insdiff --norm lines.
// 2026-12-14 (iteration 145, rung 3b, ~55 compiles): vertex loop wrapped as `if (m > 0) { float* v = (float*)vp + 5; for (...) {... v[-4]..v[0] ...; d++; vp++; v += 11; } }`: the induction base is the declared init (VC6 otherwise picks the SECOND reference's address, v+2 floats; reversed ref order moved it to v+4), and the init inside the guard keeps the lea after the test; vp++ before v += 11 fixes the add order: 1213 bytes, 54 -> 33 differing, insdiff --norm 38 -> 30 lines (kept, natural-ish: biased pointer with negative indices). Steered (NOT kept, saved scratch/g.cpp): `char* d = ptr + len; memcpy(d, s, m);` in MsgStr::operator+= matches both append sites (33 -> 12 differing bytes, 10 lines). Left with it: file->parts[0] deref scratch (edx vs ecx; &/begin()+0/begin()[0] forms identical), idx vs sublist slots [esp+0x20/0x24] (idx count < s count; sl reuse, += idx forms identical; if(idx<0) else if(idx>=frames) split gives 1682 bytes, VC6 does not merge the throw blocks), lea ecx position (one slot before shl esi).
// Merge review 2026-12-14 (iteration 145): NOT merged (54 -> 33 bytes): the biased `float* v = (float*)vp + 5` with v[-4]..v[0] reads and the redundant `if (m > 0)` guard around the loop are code-shape steering, allowed only if the function goes exact. Saved as scratchpad leads/meshsetloader_biased_33bytes.cpp; with the one-use `char* d = ptr + len` in MsgStr::operator+= it reaches 12 bytes (leads/meshsetloader_12bytes_steer.cpp).
// 2026-12-14 (iteration 155, rung 3b, ~50 compiles, no change kept: 1213 bytes, 54 differing, 36 insdiff --norm lines): vertex-loop reads: all 64 vp->v[k]/v[k] spellings and 72 statement orders of the a/b groups (with b declared between the groups) leave the base at v+2 floats (best 50 bytes); the induction base only moves with a declared biased init (`float* v = (float*)vp + B` inside an `if (m > 0)` guard, v[k-B] reads: B=3 51, B=4 45, B=5 35, with lead 12 bytes via `char* d = ptr + len`), so no natural spelling found; a walking `*v++` pointer (v+1, +=5/+=6) is worse (681); a MeshVec pos/nrm view is worse (506). With the lead (12 bytes / 8 lines) three hunks are left and none moved: parts[0] deref scratch (edx vs ecx; &parts[0], begin(), front-like and `void* src` temp forms: identical or 1206 bytes), idx/s slots [esp+0x20/0x24] (both count 2, tie breaks to s; reference alias for s.subs 1246 bytes, begin()[i], separate j index, declaring s before idx, idx unsigned, direct d->a[idx].f[k] stores 425: all identical or worse), lea ecx one slot before shl esi (for-init, vp->v + 5, &vp->v[5], add order of d/vp/v: identical or worse). Best steered variant saved at scratchpad leads/meshsetloader_12bytes_steer.cpp.
// 2026-12-17 (iteration 253, ~50 compiles): 816 -> 6 differing at 1213 / 1213 (raw insdiff 2 hunks, 6 lines). (1) The 816 came from iteration 188's `if (name == 0) name = NullStr::Get();` (with `""` it was still 54): the c_str() ternary `p->name.ptr ? p->name.ptr : NullStr::Get()` gives 54 with the _Nullstr target. (2) Retyped on the real classes (ModelObject / MeshNode / MeshChunk / SceneVertex; the MSPart / MSSubList / MSSub / MSVert views of include/unk_401cf0.h are no longer used here). (3) The vertex copy is a component copy from a Vec3 reference (`CopyPoint(d->a[idx], vp->position)`, the shape of Vec3::operator=): the inlined reference gives the original's two induction pointers (ebx = vp, ecx = &vp->normal.z) with no biased pointer (54 -> 27). Header lead: MeshPoint and MV are Vec3 (same empty ctor/dtor); with MeshElem::a/b as Vec3* the plain `d->a[idx] = vp->position` gives the same bytes (probe). (4) MsgStr's copies are `std::char_traits<char>::copy(ptr + len, s, m)`, the <xstring> form: its parameter is the `char* d` temp iteration 145 found as steering (27 -> 6). Left: the `new ModelObject(file->parts[0])` argument is loaded into ecx (original edx; front(), *begin(), begin()[0], a split declaration, `if ((frames = ...) != 0)`, a const ModelFile* parameter (header probe): identical), and the reload order at the subs-loop latch (ours idx before i; a separate inner index in any scope 9, idx/i declaration orders and scopes identical, chunk reads without the sb local 453). Not kept: tint as a Vec3 / CopyPoint copy (12-15: the original stores x, z, owner, y; the int* t stores stay), `frames > 0` (7).
// 2026-12-17 (iteration 254, ~16 compiles): MeshPoint and MV are Vec3 (include/mesh_set.h, unk_401cf0.h): `new Vec3[frames]` and `d->a[idx] = vp->position; d->b[idx] = vp->normal;` (Vec3::operator=), CopyPoint and the casts retired: same 6 bytes. Tried for the 2 hunks, no change: a non-const ModelObject* copy-ctor parameter and a `const ModelObject&` overload with `*file->parts[0]` (header probes: ecx still), 1..8 / 12 / 16 typedefs before the function (not a symbol-count tie: 6 throughout), `for (int m = ...)` vertex loop, a while form of the subs loop (6), a separate `unsigned j` subs index (9: the idx / s slots swap and the latch reloads s, idx, j; base reloads idx, i, s; the original i, idx, s).
// 2026-12-18 (iteration 266, 2 compiles, nothing kept): a `const std::vector<ModelObject*>& parts = file->parts;` reference for
// size(), parts[0] and parts[k]: 1203 B / 946 (the reference lives across the function and takes a register). Left (6) as above.
// 2026-12-21 (iteration 286, ~30 compiles + scratch TUs): 6 -> 12 differing (1213 B), kept for the source: `owner = new
// ModelObject(file->parts[0]); tint = owner->position; MeshNode* sl = owner->meshes.At(0);` (Vec3::operator=; the int* bit copies
// and the `first` local in a dated #if 0). Finding: with Vec3::operator= VC6 emits the original's copy shape (x and y loaded ahead
// of the first store), and the store order only follows the registers: ours x -> edx, y -> ecx, z -> edx (y stored before the
// `lea ecx,[eax+0x124]` of At, z last), the original x -> ecx, y -> edx, z -> ecx (z second, y last). The ModelObject argument
// (ours ecx, original edx) is the same swap, so hunk 1 and the old x, z, owner, y store fit are ONE ecx / edx preference flip in
// the block after `new`; the latch reload order (idx before i) is the other hunk. Not the flip (all 12 with the new form): the
// argument as front() / *begin() / an inline PartAt(file, k) accessor (parts[0] and parts[k]) / a static_cast through SceneNode*
// / a hand-written vector view's operator[] (probe: moves the begin / deref registers, not the copy), `ModelObject* first = owner
// = new ...` (12; a `first` local with `owner = first` after the copy 15), an early `if (frames == 0) return;`, an `int n` copy of
// size(), i / sl declared at the top, a DEBUG_LOG or a dead statement first, an unused function compiled before Load (no
// preceding-code tie), and in a scratch copy of include/vec3.h Vec3::operator= returning void / const Vec3& / __forceinline
// (identical; a body through float temporaries 896, a by-value parameter 962).
// 2026-12-22 (iteration 287, ~45 compiles, nothing kept: 12): the copy's ecx / edx order is not decided by the copy. It follows the
// register of the parts[0] deref before it: with no deref at all (probe `new ModelObject(0)`) the copy already takes the original's
// x -> ecx, y -> edx, z -> ecx. The original loads the deref in place (`mov edx,[edx]; push edx`), ours into a fresh register
// (`mov ecx,[edx]; push ecx`), and the next free register then rotates the copy. VC6 reuses the base register in place when the
// loaded value is a NAMED variable rather than an expression temporary: `ModelObject* fp; owner = new ModelObject(fp =
// file->parts[0]);` or an inline helper whose body is `ModelObject* p = f->parts[i]; return p;` both give the original's deref AND
// copy (12 -> 4, raw insdiff 2 lines: only the latch hunk left). Both are steering in a NONMATCHING function: not kept. Same 12:
// `int k0 = 0; parts[k0]`, an `unsigned i = 0` index, `*&parts[0]`, a CopyPart(part) inline (evaluates the deref before the new,
// 941), `ModelObject* first = parts[0]` before the new (941, hoisted), tint copied after At (932), component copies (943). Latch
// (with the fp form, all 4 / raw 2 unless noted): idx / fp / i declared at the top, idx before i or in the k scope, a dead local,
// `const int idx`, `++i`, `for (int m = ...)`, d before s (20), j for the count loop only or the e loop only (4), j for both loops
// (i only in the subs loop: 7, the idx / s slots swap and the reloads become s, idx, i). In 39 of 44 exact-corpus latches the
// incremented variable is reloaded first; here it is second in every form found.
// 2026-12-22 (iteration 288, ~10 compiles, nothing kept: 12): a ModelFile accessor is NOT the source of the named deref (decided on
// evidence). Every other ModelFile::parts reader (Car::LoadDriver 0x455070 x2, the Car ctor 0x45e480 x2, this function's parts[k])
// writes a named `part` local held across calls (original: `mov edi,[ecx+ebp*4]`, begin kept from size()), so none shows or excludes
// the in-place shape alone. Routing all of them through `ModelObject* Part(int i) const { ModelObject* part = parts[i]; return part; }`
// (include/unk_4af950.h probe; no reactor includes it): this function 12 -> 4, Car::LoadDriver identical, but the Car ctor 8622 -> 8624
// (two `xor esi,esi` placements in its parts loop that the base has right move away); the expression accessor `return parts[i];` keeps
// the Car ctor at 8622 and does not change this function (iteration 287). So the original's other user contradicts the named-local
// accessor: not landed. Latch (on the 12 form): idx as `name[5] * 10 + name[6] - ('0' * 10 + '0')`, `s->chunks.operator[](i)`: 12;
// `m != 0` 13 (and not the original's signed test).
// 2026-12-22 (iteration 297, ~35 compiles, nothing kept: 12): on the iteration-287 `fp` form (4 B, only the latch left), the
// scheduling-window lever of iteration 296 (IL-only respellings before the subs loop): `strlen(name) > 6` (cmp 6 / jbe), idx
// parenthesised / `10 *` first / terms swapped / through a `name + 5` pointer, `!(idx >= 0 && idx < frames)`, `count = count + ..`,
// `(float*)&v->position`, `!strnicmp`, `chunks.begin()[i]` at each of the three chunk reads, `operator=` call syntax for the
// vertex copies, the c_str ternary in an inline NameOf(const SceneName&), `MsgStr msg = MsgStr();`: all 4 B, latch unchanged.
// Drastic probes (count loop, e loop, throw block or DEBUG_LOG removed: 828-1213 B) keep the idx-first reload too, so it is not
// a window boundary counted from the function start. Redundant parentheses (1-3 pairs around idx or a Vec3 copy source): 4 (no
// float arithmetic here, so no paren count tie as in StageGrid::Build). Corpus scan (exact functions, a back branch followed by
// >= 2 frame reloads and an inc/dec/add of one of them): 19 of 25 reload the incremented variable first; the 6 others are asm-kept
// or reload a value the latch block uses first (Game::FUN_00434300). Open.
// 2026-12-22 (iteration 302, c2 scratch-register rule, NOTES): the ecx / edx swap is the block-local rotor over eax, ecx, edx (0x1073c97c). At
// the ModelObject argument ours stands at eax (busy, so ecx); the original stood at edx, so one more pick (ecx) came earlier. 63 variants of
// the lines before it did not produce it.
// 2026-12-23 (iteration 322): 12 -> 7 differing at 1213 / 1213, on real std::string / std::logic_error. With Part() the parts[0] deref is the
// original's (mov edx,[edx]) and the tint copy follows: that hunk is gone. Left: the stack slots of idx and `s` are swapped ([esp+0x20] / [esp+0x24];
// original idx first), and with them the latch reload order (i, idx, s in the original). Not moved by names or declaration places of idx / s, the form of
// the message statements, or accessors for frames / chunk counts / chunks / count. With the MsgStr stand-in and Part() alone only the latch hunk was left
// (2 raw lines, slots right), so the slot order comes with the real strings.
// 2026-12-23 (iteration 323): 7 -> EXACT. The reloads at the subs-loop latch go out by web number, and a split makes its new webs in symbol order from
// numbers popped in descending order: the node had to be numbered before idx and the loop counter after it (`sl` for both, `j`). Previous lines: commit 1a3dffb7.
```

## 0x4021b0 `MeshSet::Interp`: retired text (MeshPoint is Vec3 since iteration 254)

Moved from the source on 2026-12-25 (iteration 358).

```
#if 0 // 2026-12-17 (iteration 254): MeshPoint is Vec3 (f[0..2] = x / y / z). Old text:
        const MeshPoint& p0 = e->a[prev];
        const MeshPoint& p2 = e->a[nxt];
        const MeshPoint& p3 = e->a[nxt2];
        const MeshPoint& p1 = e->a[idx];
        float* d = e->dst;
        d[0] = sp.Spline(p0.f[0], p1.f[0], p2.f[0], p3.f[0]);
        d[1] = sp.Spline(p0.f[1], p1.f[1], p2.f[1], p3.f[1]);
        d[2] = sp.Spline(p0.f[2], p1.f[2], p2.f[2], p3.f[2]);
        const MeshPoint& q0 = e->b[prev];
#if 0 // 2026-12-15 (iteration 228): MeshVec renamed MeshPoint (unk_4b83a0.h has a MeshVec)
        MeshVec* nb = e->b; // fakematch: a pointer local read twice is not copy-propagated, so the idx term addresses [idx*12 + b]
        const MeshVec& q1 = nb[nb ? idx : idx]; // fakematch: second (folded) read of nb, see above
#endif
        MeshPoint* nb = e->b; // fakematch: a pointer local read twice is not copy-propagated, so the idx term addresses [idx*12 + b]
        const MeshPoint& q1 = nb[nb ? idx : idx]; // fakematch: second (folded) read of nb, see above
        const MeshPoint& q2 = e->b[nxt];
        const MeshPoint& q3 = e->b[nxt2];
        d[3] = sp.Spline(q0.f[0], q1.f[0], q2.f[0], q3.f[0]);
        d[4] = sp.Spline(q0.f[1], q1.f[1], q2.f[1], q3.f[1]);
        d[5] = sp.Spline(q0.f[2], q1.f[2], q2.f[2], q3.f[2]);
#endif
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    double x;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
```

## Notes moved from the source (2027-01-01)

### MeshSet::Load 0x401cf0

```
// Why it matches: one MeshNode* `node` serves the first part and every frame part, and the subs loop has its own counter j. Both decide
// the order in which the webs of idx, the node and the counter are made, so their stack slots and the reload order at the latch.
        // The first part is copied straight into owner and its position into `position` with Vec3::operator=, the original's
        // copy shape (x and y loaded ahead of the stores, as at 0x401d62).
```

### MeshSet::Interp 0x4021b0

```
// Why it matches: the original addresses only the idx normal key off a pointer variable (offset as base); the folded ternary is steering for that.
```

## 2027-01-01: MeshSet::Interp 0x4021b0

19,000 forms of the two splines (orders of the references, named key arrays, pointers, `keys + i`, inline functions for the spline or the key): none exact. The best have 3 differing bytes, the
base and index registers of the three reads of the normal at idx.

## 2027-01-02: MeshSet::Interp 0x4021b0

3,528 forms with the three Spline calls as one inline function for both passes (parameter orders, references, pointers, indexing): the nearest differs in 78
instructions, against 3 bytes for the plain `e->normals[idx]`.

## 2027-01-02: MeshSet::Interp 0x4021b0, getters
1,476 forms with functions that return the key array or one key, for the positions, the normals or a single key: 3 bytes at best, as with plain
`e->normals[idx]`.
