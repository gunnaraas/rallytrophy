# Attempt history: src/quat.cpp (formerly src/unk_4b5140.cpp)

Moved verbatim from the source comments of functions that are now exact.

## 0x4b5490 `void Mat4::Mul(const Mat4& o)`

this = this * o (row vectors). The original is a hand-scheduled x87 loop (inline assembly in the source); the
compiler's own loop code differs.
2026-12-06 (rung 10): frame `push ecx; mov [ebp-4],ecx; mov ecx,[ebp-4]` is a hand-written asm body (Codex had the exact
asm 2026-10-26); 1.00 identical. Unrolled-j countdown 152/173, 164 differing; per-input accumulators 206, 199. Not kept.
2026-12-14 (iteration 156, rung 3b): written as the original's inline assembly under the asm-kept rule; exact.

## 0x4b5540 `void Mat4Local::Multiply(const float* a, const Mat4Local& b)`

this = a * b for affine matrices: rotation rows from the 3x3 products, translation row a[3] * R(b) + b[3].
Original is a hand-scheduled x87 loop (inline assembly in the source).
2026-12-04 (rung 3): the unrolled-j + countdown form from SceneTransform::Multiply gave 130/145, 135 differing
(1 worse than the j loop), so it was not kept.
2026-12-06 (rung 10): same asm-body frame as Mat4::Mul (this homed at [ebp-4], ebx loop counter); 1.00 identical; no
shared helper does this row loop. Left as C++.
2026-12-09 (iteration 119, rung 3b): 5 variants (countdown rows + unrolled j float 136/103 insdiff, same with double and
accumulated sums 141/105, accumulated float s 135/100, index form 119 bytes 141/95, x/y/z locals 136/103) vs 134/100: none better
at size; the original ebp frame and per-row a-pointer reload are hand asm, so no source lever reaches it.
2026-12-14 (iteration 156, rung 3b): written as the original's inline assembly under the asm-kept rule; exact.

## 0x4b55e0 `void SceneTransform::Multiply(const SceneTransform* other)`

this = this * other for affine matrices (see Mat4Local::Multiply); the original is a hand-scheduled x87 loop.
2026-12-04 (rung 3): ~17 variants (unrolled j, countdown row loop, a0-grouped accumulators, double temps, do/while,
pointer vs index rows): best 120/137 bytes, 128 differing; original is a hand-written asm frame (ecx spilled to
[ebp-4], a0..a2 reloaded per product) that VC6 codegen never produces. Unrolled j + countdown (110 -> 120) not kept: the original is inline asm, so
a closer size is meaningless and the plain loop reads better.
2026-12-06 (rung 10): 1.00 identical; no shared helper fits (X87Xform/X87XformT store translation-added rows). Left as C++.
2026-12-14 (iteration 156, rung 3b): written as the original's inline assembly under the asm-kept rule; exact.

## 0x4b5850 `ScenePoint PtRot::Rot(const Mat4* mat)`

Row vector times a 3x3 rotation plus the translation row. The original reads the matrix through the ADDRESS OF
the pointer parameter (`lea edx, [ebp+0xc]`, inline-assembly bug), so it multiplies by stack words instead of
*mat; `&mat` below reproduces that. The x87 body is the X87Xform schedule instruction for instruction; only the
argument setup and the three result stores (named `r` slots in the original's own asm) differ.
2026-12-06 (rung 10): plain C++ body (123/149, 141 differing, insdiff --norm 80) -> X87Xform helper (154/149, 118
differing, 20 lines). With mat->m instead of &mat it is 148/149, 52 differing, but that would fix the original's bug.
2026-12-08 (iteration 77, rung 1): the original is hand-written inline asm (this store/reload in the prologue, lea of the parameter slot and stack result temps right before the x87 block, results copied out with fld/mov pairs); the 5-byte gap is that scaffolding, which typed C++ cannot produce. Not worked further.
2026-12-08 (iteration 93, rung 2, ~3 compiles): temp ScenePoint t + copy-construct r(t.x,t.y,t.z): 162/149, insdiff --norm 25 lines, worse; reverted. Parked with the other original-asm functions (open question to the user on how they count).
2026-12-14 (iteration 156, rung 3b): written as the original's inline assembly under the asm-kept rule; exact.

2026-12-14 merge review (all four): adopted under the asm-kept rule. Checked PtRot::Rot's `lea edx, mat`: the only caller (0x41bab0, exact) pushes a pointer (`push ebp`, ebp = esi+0x20), so the original really multiplies by the stack words at the parameter's address: a bug in the shipped game, kept as written.

## Notes moved from the source (2027-01-01)

### constants of the unit

Constants verified in the executable: 0x4e1348 = 1, 0x4e134c = 0,
0x4e138c = 0.5; g_nextAxis is the cyclic index table {1, 2, 0}.

### unit border after Quat::ToMatrix (0x4b5240)

The matrix helpers from 0x4b5360 on are in scene_transform.cpp: the original has a ctype<wchar_t>::id initialiser pair
at 0x4b5320/0x4b5340 between 0x4b5240 and 0x4b5360, so they are two TUs (one pair per TU).
