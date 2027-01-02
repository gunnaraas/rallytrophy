# Attempt history: src/sound.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x499a10 `void T_56b0b0::Update3D(SoundSource* source)`

The original clears the three flag groups with separate load/and/store steps; VC6 merges them into one
mask unless the flags are written through a volatile reference (2026-12-03: exact that way).
original: FUN_00499a10
Pushes changed parameters of a playing 3D source to its voice.

## 0x499f80 (exact 2026-12-22, iteration 307)

```
// Same control flow and call order (voice-limited branch first, sorted branch second) but the x87 sums of the
// inlined InvertRigid evaluate in a different term order and registers/stack slots drift (1240 vs 1298 bytes).
// 2026-12-06 rung 10 (Sonnet): 1240 -> 1294 bytes, 970 -> 737 differing. The missing bytes were the inline ObjectList::AddTail
// (original expands it with the Node ctor and null check; ours called AddTail out of line): AddTailInline above.
// The cull test in the near loop is `distanceSq > far*far` with the cull branch first, and the gain chain is
// `if (distance > near) { far < distance ? 0 : near/distance } else if (volume != 127)`: both layouts now follow the original.
// Left: the original keeps the sorted-array pointer in ebx while ours hoists the 0x20 of `flags.changed3D |= 1` into ebx
// (the original does mov/or/mov with no hoist; |=, = x|1, struct copy, word copy, pointer all give the same hoist),
// and the x87 order of the two TRANSFORM_POINT/InvertRigid blocks (original keeps x/y/z on the FPU stack for the sqrt).
// 2026-12-08 (iteration 91, ~45 compiles, no gain, stays 1294/737): Update has no m_voices/sample idioms; named locals for baseMin/baseMax/farDistance/priority bias (insdiff 182 -> 150-165 but 1295 bytes and 741+ differing, not kept), z*z+y*y+x*x sum order and a Length(Point3) helper (same/188), C++ transform in the sorted branch (1244 bytes), sorted pointer as index k / global count / local array / moved store (1278-1294; index form drops the ebx hoist but loses 16 bytes), MarkChanged3D helper and SoundFlags copy for the |= 1 (no change), InvertRigid term orders (xyz/yxz same, others 875), view reference locals. The original keeps x/y/z on the FPU stack across the sqrt (fld st(1); fmul st,st(2); fstp st(2)) and stores the distance with fstp+fld; no plain form reproduced that. Follow-up (~50 compiles total): the 150-line form is `float baseMin = source->baseMinDistance;` (declared before or after oldMin) in the sorted branch, 1295 bytes / 744 differing; baseMin is read once (a single-use copy, so steering, not kept); farDistance (2 uses) alone stays 188 lines.
// 2026-12-09 (iteration 106, rung 3, ~90 compiles): 1294/737/93 lines -> 1288/335/87. Levers: the by-value MarkedChanged3D helper
// (mov/or/mov like the original, and no ebx constant hoist, which also freed the frame slot: sub esp 0x2c -> 0x28 now) and the sorted
// array written as `DAT_00569e74[k++] = source` (ebx walks it as in the original). Left: first-block fld hoist before the m_position
// copies, the original's `fld st(1)` squares with y/z kept on the FPU stack across the sqrt, ecx/eax/edx numbering. No gain: sum term
// orders (all 6, x2 parenthesisations), float locals for position/m_position, `127 !=`, helpers for the volume test, matrix/position
// declared outside the loops (+worse), by-reference Mark helpers, bitfield copies. `(volume ^ 127)` removes the hoist too (562/49 lines): steering, not kept.
// original: T_56b0b0::Update
// Per-frame update: master volume, speech queue, listener view matrix, then
// 3D source culling. With more audible sources than 3D voices, sources are
// ranked by distance-based priority and only the best ones get voices.
// 2026-12-05 (asm->inline-helper sweep): both TRANSFORM_POINT sites as X87Xform with direct arguments: 970 -> 974 bytes, insdiff 315 -> 321. Not kept.
// Merge review 2026-12-09: merged the index form only (1278 bytes, 523 differing, insdiff 93 -> 85). NOT merged: the by-value MarkedChanged3D(flags) setter helper (1288, 335 differing, 87 lines; a contrived setter = steering). Lead: the original's separate load/or/store of the changed3D bit, which stops VC6 hoisting 0x20/0x7f into ebx and gives the original's frame (sub esp,0x28).
// 2026-12-09 (iteration 112): include/sound.h declares flags `volatile unsigned` (SOUND_CHANGED_* bits) and playing
// volatile; `source->flags |= SOUND_CHANGED_DISTANCES` is now the original's load/or/store, no 0x20 hoist into ebx:
// 1278 -> 1289 bytes (orig 1298), 523 -> 310 differing, insdiff --norm 85 -> 25 lines. Left: the x87 operand orders of
// the inverse view transform and the distance sum (fld st(1) form), and the baseMin/baseMax copy store order.
// 2026-12-09 (iteration 114, rung 10, Opus, ~105 compiles): 1289 -> 1298 bytes (= size), 310 -> 60 differing, insdiff --norm
// 25 -> 8 lines (raw 107 -> 14). The 9 bytes were the sorted branch's length: the original holds y and z on the x87 stack as
// doubles (NOTES "Normalise tails", ContactList form: fld y; fld z; fld x; fmul x; fld st(1)...; fsqrt; fstp st(2); fstp st(0)),
// so `double y, z` copies; the cast `(float)sqrt(..) + 0.001f` keeps the DWORD constant (`y + 0.001f` loads a QWORD) and
// nearDistance read after the distance gives the original's fstp/fld of distance (before it: fst). InvertRigid: one-expression
// sums are canonicalised by VC6 (all 12 orders/operand spellings of y compile alike); summed from the z term down with +=
// gives the original's column order 2,1,0. Near branch: x,z,y term order in distanceSq (y,z,x emitted), min copy before max
// (VC6 emits max first like the original), position stores in x,y,z order (emitted z,y,x as in the original).
// Left (14 raw lines): fld m[1][2] hoisted above the `this` reload and position copies (original: after the z and y stores),
// and x's first two terms load m[3][c] first in the original (fld m32; fmul m02), ours the row element; the 12 x operand /
// += / x+t spellings, all 6 y/z/x computation orders x 2 store orders, a float* view, Dot3(row, row) helpers (1301 bytes),
// direct m_view code, early row-0 reads and `Matrix&`/`Vector3&` locals do not move either.
// 2026-12-13 (iteration 140, rung 3b, ~110 compiles): stays 1298/60/8 lines. Best steered variant (60 -> 2 differing bytes, insdiff --norm 0 lines; only the first y term's fld/fmul operand order m[3][2]/m[1][2] is swapped): InvertRigid with one-use temps for the translation, `float t2y = m[3][2]` before y (used only in y's first term) and `float t2x = m[3][2], t1x, t0x` before x (x terms as m[0][c] * t_c). Temps in x alone: 52/6 lines; in z or all three or shared at the top: worse (1290 bytes). Unused initialised locals have no effect. Operand swaps, double/const/ref/pointer temps, a temp on the row element m[1][2] (35 bytes, hoist returns), all 6 compute x 6 store orders: no gain. Saved as scratch/v102.cpp in the workspace. Lead: the temps only matter by turning the first fld into a late load; the remaining swap needs the y first term loaded row-first while scheduled late.
// 2026-12-13 (iteration 141, rung 3b, ~115 compiles): stays 1298/60/8 lines. The lead's t2y temp only fixes placement: the original's fld m[1][2] sits exactly where a load that depends on the m[3][2] position store lands (after the z and y stores, before the x store), while ours hoists any m[1][2] load (plain, temp of any type/order, y = m12; y *= m32) to just after the rep movs; a temp operand is always loaded first. Barriers give row-first + late but over-constrain: an inline-result store fence `Translation(m_view)[1] = ...` or a volatile store on y/z (z,y,x source order: 9-12 bytes; the m_position.x load is then held below the fence; saved as scratch/v_fence9.cpp) and an inline-result read `Row(matrix, 1)[2]`/`At()` (fld after all three stores, 22-24 bytes; with t2y 14). Pointer spellings (`float* translation = m_view.m[3]`, `const float* row1`, `float (*m)[4]`) make VC6 drop real dependencies (fld above the stores or the rep movs: miscompile). No change: position store orders (always emitted z,y,x), SetTranslation/position inside InvertRigid (values forwarded, 1285-1289), Matrix& / Matrix* / ViewOf() / (m_view = m_listener) provenance, InvertRigid as a member of a derived struct, float* flat indexing, struct copy of the translation (lea form, 1293), temp reuse (lever t: 2 / 4 bytes), double/float temp pairs (16 combos, 35). Lead: something makes only the m[1][2] load depend on the z (or y) store but not the x store or the m_position loads.
// 2026-12-14 (iteration 157, rung 3b, ~38 compiles): stays 1298/60/8 lines. Rebuilt the 2-byte steered variant (one-use temps t2y/t2x/t1x/t0x in InvertRigid; scratch/v102.cpp in the workspace) and tried to move its last swap (first y term loads m[3][2] before m[1][2]): operand order t2y*m12, const/double/pointer/reference temps (double 52, pointer/ref 44), a row pointer r1[2], second temp for m12 (35, hoist returns), y *= t2y, no-op arithmetic: all 2 bytes or worse. Volatile store barriers on the position stores (any one of x/y/z last or in the middle, 8 combos, with or without px/py/pz locals): 17-37 bytes, they regroup the m_position loads and shift ecx/eax/edx; m12 passed as a parameter loaded from m_listener (35). Not kept.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites 60 -> 65 differing; site 890 alone no change, 918 alone 65; not kept.
// 2026-12-22 (iteration 306, ~110 variants): 60 -> 6 differing, 1298 B. The hoisted m[1][2] load was an alias question: rows read
// through const float* (NegatedDot) and the position copy written through a row pointer give the original's place (either one
// alone: 1027 / 64). Left: one `fmul [ebx+8]` scheduled above the m[3][2] store. 4 differing (x's third product with swapped
// operands) with the translation stored as matrix.m[3][i] beside the row pointer for m_position: two spellings of one operation,
// not kept. 4 also with a one-site SetRow(float*, const Vector3&) for the position copy. Discarded reads in InvertRigid: no change.
```

Moved from the source on 2026-12-25 (iteration 361); AddTailInline removed, Update calls List::AddTail (same bytes)

```cpp
// ObjectList::AddTail expanded in place, as Update's original does. Update has no EH frame, and the real
// `new Node` (Node has a dtor, so it needs EH states) is refused for inlining here: a raw operator new plus
// the ctor stores behind the null check gives the same bytes without EH.
static inline void AddTailInline(List<SoundSource*>& list, SoundSource* item)
{
    List<SoundSource*>::Node* node;
    if (!list.m_free) {
        node = (List<SoundSource*>::Node*)operator new(sizeof(*node));
        node = node ? (node->next = node->prev = 0, node->data = 0, node) : 0;
    } else {
        node = list.m_free;
        List<SoundSource*>::Node* next = node->next;
        list.m_free = next;
        list.m_freeCount -= 1;
    }
    node->data = item;
    node->prev = list.m_tail;
    node->next = 0;
    if (list.m_tail) {
        list.m_tail->next = node;
    } else {
        list.m_head = node;
    }
    list.m_tail = node;
    list.m_count++;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            AddTailInline(m_audible, source);
// ----
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline void AddTailInline(List<SoundSource*>& list, SoundSource* item)
```

## SoundSystem::SoundSystem 0x4983a0, Update 0x499f80, ReleaseSample 0x499340 (2026-12-28, tags kept)

- Constructor: `m_listener.SetIdentity(); m_position[0] = m_position.y = m_position.z = 0.0f;` with velocity written the same way
  has the right size (515) without `At()`; 56 to 76 bytes differ, depending on the order of the three statements.
- Update: the three sums written out in `InvertRigid` (no `NegatedDot`) give 1298 bytes and 86 differences; `Vec3::Dot` on the
  rows gives 1293 or 1294 bytes. The 2 bytes of `position.Length()` are an operand order inside `InvertRigid`.
- ReleaseSample: `m_samples.Find` with `Remove` or `DeleteNode` on the member gives 404 bytes for 402.

## SoundSystem::Update 0x499f80, SoundSystem 0x4983a0, ~SoundSystem 0x498650, ReleaseSample 0x499340 (2026-12-28, second pass)

This replaces the "tags kept" section above for the constructor and most of Update.

- **Update.** Replaced: `NegatedDot(const float*, const float*)` with the results y, z, x; two doubles in the distance; two unbraced `if`s;
  `node->data` in one of three loops. Now `Dot(const MatrixRow&, const MatrixRow&)` as in shadow_updater.cpp, x, y, z in order and
  `position.Length()`. Only all of it together is exact: `Length()` with the old helper leaves 2 bytes, the new `Dot` with y, z, x 8 lines.
  Left: `__forceinline` on `Dot`. Traced: InvertRigid costs 102 nodes and has a share of 114 behind it, three `Dot`s of 50 need 150. As plain
  inline it would need 14 call sites from InvertRigid on and a caller of 1130 to 1170 nodes (ours: 18 sites, 1117 nodes). `Dot` written directly into
  Update is exact as plain inline, but only with a reference to m_view (378 lines without). The sums written out in InvertRigid: 30 to 54 lines.
- **Constructor.** `At()` on row 0, `m_position[0]` and the rest in plain stores became `SetIdentity()` and `SetZero` for position and velocity,
  the helper that wheel, car, car_rain, rain_effect, skid_marks and scene_object have too. Traced: the queue's constructor calls one of its two
  iterator constructors at a share of 131 to 178; three sites behind it give 159. The stores through the references order `m[0]` and the position.
- **Destructor.** `DeviceList` (a class derived from std::vector with an empty `Destroy`) is a plain `std::vector<DeviceInfo>` again. Traced: its
  `_Destroy` stays a call when at least 34 more nodes are spent in front of it. `~List` with `while (Head()) Remove(Head())` spends them in the
  four lists; `while (m_head) Remove(m_head)` did not (502 of 524 bytes).
- **ReleaseSample.** `int refs = --sample->refs` became `sample->refs--` and a test of `sample->refs`; `delete node->data; Remove(node)` became
  `DeleteNode`. The reference `samples` stays: as `m_samples.` 25 lines differ. A List member `DeleteItem(item)` beside RemoveItem is exact.
- **Headers.** The Miles and Bink imports moved from sound.h to miles_sound.h (only sound.cpp calls them), Sample's destructor is implicit.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4989c0: "miles guessed wrong window"
- 0x498b20: "%i 3d handles allocated"
- 0x499ec0: "release sound", "release ok"

## Notes moved from the source (2027-01-01)

### g_audibleSources 0x569e74

```text
The definitions without initialiser are in the original's order: with a precompiled header the compiler
lays them out from the last to the first.
```

### SoundSystem::SoundSystem 0x4983a0

```text
The three inline calls behind the members leave the queue's constructor a budget share of 159: enough for one of its two
iterator constructors, the other (0x49b540) is called. The stores through Vec3::Clear order the identity's row 0 before the position.
History: analysis/history/sound_ctor.md
```

### SoundSystem::AllocateVoices 0x498b20

```text
The template's volatile unk4/active (include/sound.h) keep the clears in this order.
Allocates up to the requested number of 2D and 3D sample handles and keeps
the counts actually obtained.
```

### SoundSystem::LoadSample 0x498ec0

```text
The 1.00 build calls its debug logger at six places in LoadSample ("load sample: %s", "-- Found %i", "load pcm wav: %s",
"load mp3: %s", "load adpcm wav: %s", "load unknown audio: %s"); 1.01 emits nothing for them, but the dead statements
still count in VC6's inline budget (they decide which basic_string::_Eos calls are expanded).
fakematch: the macro's spelling is a guess (`1 ? (void)0 : DebugLog` and `if (0) DebugLog` give other _Eos choices).
```

### SoundSystem::Update 0x499f80

```text
Copied with the row's operator=: its stores have the alias edges that keep InvertRigid's read of m[1][2] below them, as in
the original (m_view.m[3][i] here: 128 differing lines).
```

### SceneTransform::Transpose3x3 0x49b570

```text
LEAD (2026-12-25, iteration 358): inline in the class it would stand where the original has it, among the template members, but SoundSystem::Update
then expands it (1323 of 1298 bytes); as a member of the former stand-in class with float m[4][4] it stayed a call.
```

## 2027-01-02 (ReleaseSample 0x499340, nothing replaced)

60 forms of the search and the removal without the second name: the best differ in 11 instructions. `delete sample` with RemoveItem is further away.
