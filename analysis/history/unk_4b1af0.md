# Attempt history: src/unk_4b1af0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b1ec0 `void ModelFile::ReadBatchSmall(File* file, ModelOut* out)`

Matched 2026-11-11. What it took: record temp sized to the record (TmpN<9>), vertex cursor based at word 5,
explicit `if (n > 0)` guards on both loops, all three index stores volatile with p++ after the first two, and
the first index read into an unsigned short before the third p++ (the other two compared through volatile
int reads). The volatile casts only steer scheduling; the original source form is unknown.

## 0x4b1af0 `void ModelFile::ReadBatch(File* file, SceneEntry* out)`

Was: NONMATCHING (exact on 2026-12-17, iteration 261; marker and notes below moved verbatim from src/unk_4af230.cpp).
// NONMATCHING: RALLYTROPHY 0x4b1af0 (inlined std::string/throw construction differs from original)
// Tried 2026-10-31 re-pass: if(i<n) for(q=...;;) guard loops bloat (+100 bytes) here, only the plain for(i=n,q=v+5;i>0;i--,q+=11) form works; ntris read through an address-taken pointer (ntris spilled like the original) 91->67; still differs: file/ntris-counter ebx/ebp swapped (file gets ebp), mov ecx,esi/lea d placement vs jle, r[7]/r[8] reload rotation, tri-loop store interleave; per-store block temps, p[0..2], p+=3 and PStr/BStr variants no effect.
// Tried 2026-11-01 twin-idiom re-pass: ReadBatchSmall's named temp for vertex word 6 + volatile first two tri stores, plain ntris (no address-taken pn) 67->34 (969 vs 970 bytes); still differs: file/ntris registers swapped (original file=ebx, ntris=ebp; ours reversed; cnt copies, f aliases, countdown loop, volatile file no effect), lea esi/mov ecx,esi before jle, third add esi,2 one slot early; permute -r 40 found nothing better.
// 2026-11-18: ReadBatchSmall's explicit guards (if (nverts > 0) on loop 1; i = 0; if (ntris > 0) for (p = idx; ...) on loop 2) 70 -> 62 and fixes the jle/mov ecx,esi and third add esi,2 scheduling hunks; file/ntris ebx/ebp swap remains (nt copy, ntris*3*2, declaration order, mid-ctor decls no effect).
// 2026-12-03: ntris*3*2 / (ntris*3)<<1, mid-decl order, nt copy, File* const alias, countdown loop 2 all unchanged (604 B) or worse; the 1 byte is just lea eax,[ebp+ebp*2+0] (ebp base forces disp8), so it is purely the file=ebx/ntris=ebp swap.
// 2026-12-04 (loop, ~45 compiles): unsigned/short ntris, end-pointer/countdown loops, const std::string& name, File& alias, extra FName use, mesh store order (575 differing, steering only, not kept), permute.py 162 rounds and reorder.py (0 reorderable blocks): the file/ntris ebx/ebp swap stays.
// 2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.
// 2026-12-06 (loop rung 2, ~14 compiles): ReadBatchSmall's `unsigned short a = t[0]; p++` form with all three stores volatile 604 -> 601 (only the file/ntris ebx/ebp swap remains; Small has file=ebp, ntris=ebx and matches, so the original Big has extra ntris weight). No effect: t[3], t outside loop, TmpN decl order, &tmp.r[0], ntris*3*2, unsigned ntris, i != 0, ntris > i, mesh store order, new order, File* f alias; V11 local 914.
// 2026-12-08 (steering cleanup): volatile stores/tests removed (plain p[0..2] stores, plain t[k] >= nverts): 969/970 bytes, 604 diff -> 953/970, 621 diff. The volatile form bought 16 bytes of size and 17 diff bytes; restore if the ebx/ebp swap is ever solved.
// 2026-12-08 (cleanup pass 2): index stores moved after the bounds test (plain, steering-free; idx is unreachable after the throw): 973/970 bytes, 575 diff (better than the volatile form's 604). With the stores before the test and `unsigned short a` hoist: 953, 621. (Merge review 2026-12-08: the test-before-store order (973/575) was NOT kept: the original stores the three indices before the bounds test; restored the store-first plain form.)
// 2026-12-06 (merge review): the agent's extra volatile third store + `unsigned short a` read (604 -> 601) was not merged: steering kept for a partial gain.
// 2026-12-13 (iteration 123, rung 3b, ~14 compiles): no change kept (still 953/970, 621 diff, 92 insdiff lines). Tried: for(i=0,p=idx;...) without the ntris guard, mesh ntris store hoisted before the loops (949, 595 diff but 117 insns), short ntris (967, 642), new unsigned short[ntris*3], one-line and late ntris declarations, idx allocated after tmp, DynamicMesh allocated after tmp (947, 671), Read(t,6): all unchanged or worse. Best partial: unsigned short loop counter j (962, 600 diff, same 92 insns) changes behaviour for ntris > 65535 so not kept. file=ebx/ntris=ebp swap remains.
// 2026-12-13 (iteration 143, rung 3b, ~12 compiles): `*p++ = t[k]` stores and unsigned compares `t[k] >= (unsigned)nverts` (natural): insdiff --norm 92 -> 65 lines, 954/970, 626 diff bytes (was 953, 621; bytes slightly worse but far fewer differing instructions; remaining hunks are the file=ebx/ntris=ebp swap and its consequences). No effect: t via pointer, short t, unsigned nverts (956, 68), reversed test order (67), `i < ntris` / `0 < n` guards, ntris*3*sizeof(short).
// 2026-12-13 merge review (iteration 143): the `(unsigned)nverts` compares were NOT kept: the original tests with jge (signed, int promotion of t[k]), the cast gives jae; kept only the `*p++ = t[k]` stores (agent-measured 69 insdiff --norm lines alone).
// 2026-12-14 (iteration 155, rung 3b, ~36 compiles): the triangle record read into a class temp (TriBuf, same shape as TmpN: ctor/dtor, `tri.s[k]` reads) instead of a plain `unsigned short t[4]` local: stores through p now kill the t loads like the original (word loads for the stores, separate dword&0xffff loads for the compares, no hoisted dword CSE), 954/970 -> 969/970, 626 -> 455 differing, insdiff --norm 71 -> 49 lines; only the file=ebx/ntris=ebp swap and its consequences remain. Plain local, pointer to local array, union/bitfield views, short t, inline compare helper, p via mesh member, `!=`/no-guard loop tests: no gain. A pointer into the vertex scratch (t = (unsigned short*)r) gives 963/970 and 44 lines but shrinks the frame by 8 bytes.
// 2026-12-14 merge review: kept TriBuf: the original's unwind map has a second destructible local (state 3, parent = the record temp's state 2), so a class temp here is evidence-backed, not steering. 954 -> 969 bytes, 626 -> 455.
// 2026-12-15 (iteration 220, ehcheck --nonmatching): the original has 13 states, ours 14: its states 2 / 3 are the TmpN and the first BatchStr temp (ReadBatchSmall 0x4b1ec0, exact, has the same map), so TriBuf's dtor adds a state the original does not have (state 3's funclet jumps to the string dtor 0x430720, not an empty dtor). Tried a TriBuf without ~TriBuf (EH structure then equals the original's) : 969 of 970 bytes, 455 -> 601 differing: bytes worse, not kept (1 compile). Lead: the original's loads-after-stores behaviour needs another carrier than a destructible temp.
// 2026-12-15 (iteration 242, ~65 compiles): typed and 969/455 -> 970/86 (original size): EffectVertex array, the vertex record read into an
// EffectVertex temp (the original's EH state 2), v[i].field copies, and the triangle record as a plain function-scope `unsigned short
// tri[4]` (TriBuf gone: ehcheck --nonmatching same structure, 13 states; function scope keeps the loads after the stores, a block-scope
// array CSEs them: 954). The typed form fixes the file=ebx / ntris=ebp registers. Left: the scratch rotation after the colour store
// (original u -> eax, ours ecx; all later hunks follow from it). A named colour (`DWORD c`, a SetColor(v, argb) inline, a function-scope
// c, int c) fixes the rotation but flips file/ntris back (969/601, the swap only). With c, no gain from: separate tri/vertex counters,
// countdown / pointer / reference vertex loops, a distinct 0x2c record class, a layered std::string ctor (Assign/Eos inlines), a
// struct tri record, `p = idx` without the guard (603). Indexed tri stores (idx[i * 3 + k]) keep file=ebx with c but strength-reduce
// to one pointer (447). Not the tie mechanism: 0..60 file-scope and 1..13 block-scope typedefs, renaming file/ntris/i, the record size,
// TmpN size, Read sizes, Small-before-Big order: no register change. Without c no gain from: Opaque()/SetColor helpers taking
// rec.color, `0xff000000 |`, casts, an `alpha` variable, a UV pair copy, a vertex reference/pointer, a LoadVertex(d, s) helper.
// 2026-12-16 (iteration 247, ~30 compiles, no change kept; baseline insdiff --norm 80 lines, named colour 42 = the file/ntris ebx/ebp swap only):
// the original's allocation after the colour store is eax, ecx, edx, eax (u, v, u2, v2); ours is ecx, edx, eax, ecx (the or temp advances the
// rotation, a named local does not). No effect without a named colour: `color = rec.color; color |= 0xff000000;` (84, worse), comma expressions
// joining the colour and u stores, a block around the u store, `const DWORD& col = rec.color`, `DWORD& dst = v[i].color`, a `const EffectVertex& r = rec`
// view for every record read. With a named colour (all give the swap only, 42): `const DWORD c`, `c = rec.color; c |= ...`, `v[i].color = c = ...`,
// declaration order of rec / tri / i / p (4 orders, p hoisted), a `const int ntr = ntris` copy, `ntris > i`, Read(&rec, 0x2c); `c = rec.color;
// v[i].color = c | 0xff000000` and `(c = rec.color) | ...` drop the named effect (80). Untried: the colour field as a 4-byte struct (needs a header type).
// 2026-12-16 (iteration 248, ~12 single-file probes, no change kept): the colour as a 4-byte type. Evidence for its type: the other EffectVertex
// users write it whole (`v->color = color.value` from a Color, 0xffffffff) and its alpha byte alone (`((BYTE*)&v[0].color)[3]` in unk_47b4c0.cpp,
// `((BYTE*)&s->v[k].color)[3]` in unk_4741a0.cpp), so a `union { DWORD value; struct { BYTE b, g, r, a; }; }` fits. Measured with that union in
// EffectVertex (and Batch2Vertex): `v[i].color.value = rec.color.value | 0xff000000` 970 / 86 (unchanged), a union-typed named local
// (`VertexColor c; c.value = ...; v[i].color = c;`) 969 / 601 (= the DWORD named colour: rotation fixed, file / counter ebx / ebp swapped),
// union in EffectVertex only (Small's record DWORD) with the named colour 969 / 601, `v[i].color = rec.color; v[i].color.a = 0xff` 969 / 498,
// struct copy + `|= 0xff000000` 978 / 504; `register` on file or on c: 601. ReadBatchSmall stayed exact in every probe. So the colour's type
// does not move the allocation: the original Big and Small listings are identical except ebx <-> ebp (file / the loop counter, the throw
// path's string length too), so the tie that decides it is outside the colour statement.
