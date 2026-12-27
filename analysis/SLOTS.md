Replaced: these rules were measured from outside. The rules read from the compiler are in [NOTES.md](NOTES.md), section 2.7.

## How VC6 assigns stack slots to locals (iteration 130 study, 2026-12-13)

These results come from about 30 `cl /O2 /Oa /G6 /GX /FAs` runs covering about 260 synthetic probe functions
(scratch/probe/p*.cpp, harness scratch/probe/run.py), plus splice probes on PrintWide and Poll
(scratch/pw/pw.py, scratch/poll/pp.py). Each splice probe prints the function's `_name$ = off` frame symbols and
checks whether the code is unchanged once slot operands and labels are masked.

### Rule

1. **Who gets a slot.**
   - A float that is live across a call always gets a slot.
   - A float that is live only across branches or loops with no call stays on the x87 stack and gets no slot
     (p21 r1/r2/r4).
   - A loop-carried float in a loop with no call is an x87 register variable inside the loop. It gets a home slot
     only if it needs memory outside the loop, for example when it is live across an earlier call.
   - Ints go to esi/edi/ebx/ebp by weight. An int read by `fild` also gets a home slot.
2. **Count.** Each variable gets a reference count: a def counts 1, a read counts 1, and `v += e` counts 2. Loops
   and if-arms add no weight: a loop reference and an if-arm reference each count exactly 1 (p4, p6, p12).
   - The count is taken after CSE, copy propagation, dead-store elimination and constant folding, but before
     cross-jumping (tail merging).
   - The count is per web (def-use live range), not per source name. A name reused in x87-only roles (`line`,
     `advance` temporaries) adds nothing to its memory web.
   - An x87 register variable counts only its home memory references (store, preheader `fld`, zero-trip `fld`).
     Extra reads of it inside or after the loop add nothing (p13/p14, PrintWide pa/pin probes).
3. **Packing.** Variables are processed from the highest count down. Each one takes the first compatible existing
   slot, else a new slot.
   - Compatible means a slot whose current occupants' live ranges do not overlap this variable's live range.
   - Dead parameter slots are offered first, best-ranked parameter first. Parameters are ranked by their own
     reference count, then by first reference (p7, p8, p19: pr1/pr2).
   - A parameter that is copied into a register (`mov edi,[text]`) is dead after that load.
4. **Order.** New slots are laid out in creation order, the first one nearest esp (lowest address).
   - A slot shared by disjoint variables ranks by its first, highest-count member, not by the sum of its members
     (p15, p17: `grp43` b=4 beats a1=a2=3).
   - A plain copy `a2 = a1` with disjoint lives merges both into one web, so their counts add (p18 cp).
     An int-to-float conversion `(float)v` does not merge them (p18 cv).
5. **Ties.** Equal counts usually go to the variable whose first use comes first (p5, p11 x/y). This is not reliable:
   a variable used only after a loop beat an equal-count variable used first inside the loop (p2 u3). In PrintWide,
   left won a 4:4 tie against baseY. Plan for strict differences.

**Code-neutral levers.** Only one kind of source change moves a count without changing code: duplicated code in
branches that VC6 later cross-jumps.
- Splitting `if (a || b) S;` into `if (a) S; else if (b) S;` gives identical code and +1 for each variable in S
  (p10 k5, the 0x427c10 lever).
- `if (c) S; else S;` also gives +1, but the test stays in the code (k2/q9).

Every other inflater was removed before counting and changed nothing (p20): `(void)v`, `v = v`, `v * 1.0f`,
`(c ? v : v)`, a dead copy, a re-read that CSE removes, a duplicated statement, `if (0)`, `do {} while (0)`, a
reference alias, and 4-byte structs or `float[1]`, which act as scalars.

### Evidence

| probe | setup | result |
|---|---|---|
| p1 t3/t4, p5 | a, b live across a call, ±1 read | the higher count gets the lower address; ties go to the first used |
| p4 m-matrix (30 fns) | a: A reads outside; b: B reads inside a `for` with a call | b wins only if B ≥ A+1: loop weight 1 |
| p12 (18 fns) | same with a local trip count (`dec/jne` loop) | same threshold |
| p6 f-matrix (30 fns) | b's reads inside `if (N)` | b wins only if B ≥ A+1: if-arm weight 1 |
| p11 x/y (48 fns) | `b += G[k]; g();` ×j vs a with n reads | b = 2+2j: `+=` counts 2; ties go to the first used |
| p10, p20 (33 fns) | phantom-reference candidates | only identical if/else arms and the split `\|\|` count |
| p13, p14 (12 fns) | x87 loop accumulator s vs memory local a for a dead parameter | s counts 3 (its home references); a with 4 wins |
| p15, p17 (45 fns) | disjoint a1/a2 sharing a slot vs b (blocks, function scope, switch cases) | group ranks by its max member, not the sum |
| p18 (30 fns) | `a2 = a1` copy vs `(float)int` | copy: one web, counts add; conversion: separate |
| p7, p8, p19 | which dead parameter slot a local takes | lifetime must start after the parameter's last slot reference; best-ranked parameter first |
| PrintWide splices (~60) | +k reads of left/bearing/baseY/advance/pen | flips at left+2 (vs baseY) and left+2 (vs bearing); bearing+1 or advance+2 restores bearing > left |
| Poll splices (~35) | +k reloads of stale after a call | stale needs +3 to take the lower slot; +1 on x (case 1 or 11) undoes it |

### Applied

**PrintWide (0x4a97f0).**
- Counts: baseY 4 (def, `+=` 2, final read), bearing 3, advance 3, left 2. pen is an x87 variable with 3 home
  references and is packed last.
- Parameter preference: y (4 references) > text > flags.
- Ours: baseY takes text; bearing and advance take y; left gets neither (y is taken by bearing, text by baseY),
  so it takes flags; pen takes a new slot.
- The original needs bearing (or advance) > left > baseY in counted references: left +2 and bearing +1 (measured:
  exact target slots, rest of the code identical apart from the probe stores). baseY −3 would also work.
- No code-neutral way to add these references exists in the function. It has no `||` around the glyph code, and
  the only cross-jumped tail is `size.x += advance*sx`.
- Reusing left or bearing for the x87-only `line` or space `advance` is byte-identical but adds no rank. In-place
  `pen += bearing` gives the target slots but stops pen being an x87 variable (243 instructions).

**T_56b0b4::Poll (0x496b30).** stale needs 3 more counted references than now, or the {value, x1, x11} group's top
member 3 fewer, to take esp+0x10.
- Look for a cross-jumped duplicate in the original. A tail that both arms of case 11 (or cases 2/3) wrote out
  with `stale` and that VC6 merged gives +1 per copy. An `||` split around a `stale` use also works.
- Reads of stale that CSE removes (`PP = stale` right after it is computed) count 0.

### Caveats
- Ties are not predictable; the sort may be unstable. Prefer differences of 2 or more.
- Poll did not fully fit the max-member model. Extra x reads in case 1 and in case 11 each undo stale+3, so value's
  `fild` home or the temporaries in its slot (`fst -1260+`) probably carry more weight than counted here.
- Live ranges look like linear intervals over the tuple order rather than strict liveness. In PrintWide, an
  uninitialised baseY shared a slot with pen's home (probe r2).
