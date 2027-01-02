# Attempt history: src/car_light.cpp (formerly src/unk_46e880.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x46e8e0 `CarLight::CarLight()`

Was: 239 vs 239 bytes, 21 differing (was 233/44, 229/83); with a steering reference local for unkc0 only the unkc0/vptr store pair is swapped (4). Older note: the original clears flags bit 1 first and keeps -1 in ecx (colour stores last); ours schedules flags/colour differently. Tried flags|=1 placement x2, colour local, loops (168 B).
Also resets the shared glow quad (zero normals/second uv set, white colour).
2nd pass: no EH frame in the original (ehmap), so no hidden members. Also tried flags local/single store/(flags&~2)|1, flags|=1 and unkc0/unk8 moves, __forceinline quad-reset helper at several positions, 0xfd mask forms: best 64 differing at 227 B (flags|=1 after the quad), none restores the original double flags byte store/ecx colour. Bitfield union (enabled:1, glow:1) with `glow = 0` first and `enabled = 1` at 10 positions: same 64/83 bytes, compiler merges the RMW, no gain.
2026-12-04 (rung 3): swept ~450 group orders/helper forms (SetOn/ClearGlow forceinline, flag locals); best 44 differing at 233 B (TEX COL NORM F1 ONES U8 F0 U UV order, colour stores first): -1 reg and byte stores still differ, vtable store stays last.
2026-12-05 (rung 10): 233 -> 239 bytes, 44 -> 4 differing. `flags &= ~2` plain plus SetBitOn(flags, 1) through a BYTE& helper (two byte stores, dl reused, colour -1 in ecx, colour stores after `mov eax,esi`); unkc0 cleared through a reference local first (pins its store before the 1.0 group; plain/mem-init `unkc0(0)` sinks it into the zero group); store groups follow source order within a value (ones exp/siz/sca/ra/rb, zeros tex/mir/b8/bc then `or dl,1` at SetBitOn's place, u8). Left: the original stores unkc0 BEFORE the vptr (mem-initializers precede the vptr store in VC6, but `unkc0(0)` is not pinned); tried novtable intermediate base with the clear+unkc0 in its ctor (flags reloaded, 41+ B), ZeroInt member object (c0 lands before the flag store, 18 B), int*/memset/self-> forms (21-86 B). ~4000 compiles, mostly random group interleavings. Merged WITHOUT the reference local (steering, function not exact): plain `unkc0 = 0;` first gives 21 differing; `int& c = unkc0; c = 0;` gives 4.
2026-12-05 (rung 10, resumed): exact. The fields at 0xb8..0xcc are a culling-sphere sub-object (float centre, two radii, flags; EffectBase copies the block, 0x4a7621 reads the centre as floats) set through its inline members: `bounds.SetSphere(1.0f)` after `mirror = 0` and `bounds.Enable()` among the quad colour stores (exact after the 1st, 2nd or 3rd; directly after SetSphere or after the 4th colour the two flag RMWs pair up as dl/cl, 241 B; after unk8 340 B). That gives the two flags byte stores and the z store before the vptr store without the BYTE& helper or a reference local (both dropped). CityLight 0x46eec0 has the same clear/set pair (0x46f042).

## 0x46ea20 `void CarLight::Render(RenderDevice* device, Camera* camera)`

// 2026-12-03: ta-block for quad[0].y/quad[0].x/quad[1].x: 14/90/124 B, no gain (still 11).
// 2026-12-04 rung 7 (no gain, 11 B kept): ~35 variants on the quad[0].y/z `r+p` vs `p+r` operand order (orig fld r.y; fadd p.y, ours the reverse; CSE temp with quad[3]): source operand order of quad[0]/quad[3] in all 8 combos, AddVec/SubVec forceinline helpers, p/r/u declaration orders, p as const ref / SV3 / POD / Vec3(*(Vec3*)position): output is independent of operand order, others 79-300 B.
// Tried 2026-10-30 night: one float t reused for facing/depth/z, float n copy of near/far bits, ScaleVec/Dot helpers (146->52 insns); still differs: v copy/EH-store schedule, normalise y/z fld order, r.x kept on FPU stack, quad p+r operand order, alpha volatile round trip; operand-order swaps in source had no effect.
// Tried 2026-11-01 re-pass: field-wise quad += u via ta/tb temps, yy/zz plain-local copies in normalise, Dot last term b.x*a.x, r.x+p.x (52->36 insns); ~25 other variants (u scale operand orders, alpha without volatile, prologue v.x split, normalise orders) did not help; still differs: prologue v copy/EH schedule, size kept on FPU for ScaleVec(r)/ScaleVec(u), alpha volatile round trip, colour reg allocation.
// 2026-11-15 r13 pass: u scaled through a local copy `float k = size; ScaleVec(u, k)` (36 -> 35 insns, 1121 -> 1125 bytes; u.y/u.z now `fld y; fmul st,st(1)` like the original); rejected: no-volatile alpha (removes the volatile round trip but 49-54 insns), p/r/u reorder, compound/commuted scale forms, prologue camera/eye refs. Left: v prologue schedule, r.x kept on FPU (`fld s; fmul st,st(1)`), c in ecx/col in eax, volatile round trip.
// 2026-11-17 ws7: ~35 variants no gain (35 insns, 1125 B): prologue v split/hoist/eye ref, p/r/u declaration order, ScaleVec forms (size arg, commuted, *=), colour expr forms, non-volatile alpha (49 insns).
// 2026-11-18: r/u as local `struct SV3 : Vec3` with inline by-value `operator*=(float s)`, `r *= s; u *= size;` (80 -> 66 norm insdiff lines, 1125 -> 1121 B): second vector now holds size on the FPU (fld; fld st(0); fmul). Still differs: x term `fld s; fmul st,st(1)` + pop of held r.x, u.y/u.z `fld y; fmul st,st(1)` + final pop (ours dups st(0) / consumes it), double-param/double-local/const float& /return *this/body operand orders all same or worse.
// 2026-11-18 (rx lead): r copied as Vec3 with float rx = r.x held, `r.x = s * rx; r.y *= s; r.z *= s;` BEFORE `Vec3 p(Position())`, then `float k = size; float k2 = k;` and `u.x = k2 * u.x; u.y = u.y * k; u.z = u.z * k;` (u matches fully; the k2 alias flips the x term to fld-dup form): norm 66 -> 44, raw 70 -> 62, 1121 -> 1129 B. Left: volatile alpha round trip (non-volatile: raw 72), colour reg alloc, quad c/g order. Failed: SV3 r/u variants, k*u.x/u.x*k/size direct (no dup), p declared before r.y/z or after r.x (p loads and EH store misplaced).
// 2026-11-18 ws7-46ea20 round 2 (no gain, 10/16 kept): quad[0].y/z operand order: slots are identical (p.y -0x44, r.y -0x38), plain-copy float locals (py/ry) +1 B and raw 200, r*1.0f/p - -r worse; p/r order in source is canonicalised. Int pair (quad[2].x copy) : double temps on quad[1].x/y/z adds, moving quad[2] statements all worse (raw 20-211).
// 2026-11-18 ws13: 128-compile sweep of plain-copy float locals over {p.y,r.y,p.z,r.z} (16 subsets x 4 operand orders, block around the sums or after Vec3 p): only the empty subset keeps 14 B, others 198-235 B. quad[0].y `ta` block -> plain `s_quad[0].position.y += u.y;` gives 14 -> 11 B (quad[3].y int copy now one x87 gap early instead of two); other += sites 12-18 B. double temps on ta blocks no change. Named sums `float sy = r.y + p.y; float sz = ...` feeding quad[0] and quad[3] (64 variants: declared together/each, both operand orders, sy+u.y / u.y+sy / += / ta): with quad[3] from sy/sz 170-184 B; without 12-14 B. Dead.
// 2026-12-04 rung 10 (no gain, 11 B kept; ~110 compiles): the y/z operand order (orig `fld r.y; fadd p.y`) is NOT source order, declaration order or definition order (p before r.y/r.x: same order, 102-107 B); it flips only for a two-step sum through a float local reused by quad[0] AND quad[3] (`{ n = r.y; n += p.y; s_quad[0].position.y = n; }`, same block for z and for quad[3]; fresh block locals also flip the Dot x term at +68, a reused `n`/one shared local does not). With that plus the quad[0].y ta block all x87 operand orders match (14 B): left is integer scheduling only: the four colour stores one slot late, the quad[3].y int copy four slots early. One-step forms through the local (`n = r.y + p.y`, chained assign) do not flip; mixing two-step in one quad with a plain sum in the other breaks the CSE (210+ B); quad[3] y/z moved earlier in source 150-214 B; named sy/sz two-step 1083 B. The copy slot ignores quad[1..3] forms (ta/plain/operator, 14-22 B) and moves only with quad[0] forms (x two-step 186+ B, u.x ta 1120 B, y ta + z plain 12 B). 1.00 code is identical here (only vtable slots differ). Next: a form that flips y/z without the extra pre-schedule float store (the colour stores matched before the two-step).
// 2026-12-08 r9 (no gain, 11 B kept; ~12 compiles): 1.00 is class numbers (same code, vtable slots only) and CityLight::Render (exact) shares no quad idiom (loop-built quad + corner table); colour-store placement (after quad[0].x / after quad[1] start / after quad[3] / loop / reversed order / `g | g<<16` one-liner): 11/11/151/196/11/17-24 B, i.e. the slot ignores source.
// 2026-12-09 slot pass (no gain, 11 B kept): slotmap --lines has no anchors (ebp frame, no esp slots) and per notes the slots are identical; remaining insdiff is quad[0].y/z operand order plus the colour store / quad[3].y int copy schedule, not slot packing.
// Same algorithm and constants (1101 vs 1124 bytes; 614 differing bytes). The positive near-plane branch
// emits the target's unordered-aware status-mask test; alpha storage, stack slots, and quad construction
// still differ.
// 2026-12-05 (math.h f-wrapper sweep): sqrtf/powf singly: no byte change (11); both: 17; not kept.
// 2026-12-05 (rung 10, after the CityLight ctor went exact with sub-object members): no gain, 11 B kept; ~230 compiles. Vec3-returning sum helpers (`return Vec3(a.x + b.x, ...)`, forceinline/inline/local-return; named temps t/d, repeated calls, chained assigns, 6 statement orders, p+r and r+p): 238+ B at 1158-1175 bytes (real Vec3 temporaries; the original has none). Reference helpers `SetSum(q, p, r)` / `SetDiff(q, p, r)` with `+= u` / `-= u` (operator or AddTo/SubFrom helper, 16 mixes x 4 Dot forms x both operand orders) in the natural quad order: 18 B at 1124 bytes, all x87 operand tie-breaks (Dot x term, r.y + p.y, r.z + p.z, quad[0].y/z += u) plus the quad[3].y int copy two slots early; other statement orders 101+ B. Not tried: inline members on Vec3/EffectVertex themselves (shared headers).
// 2026-12-06 rung 1 (no gain, 11 B kept; ~25 compiles): `x = r.x; x += p.x` copy-then-add per component / Vec3 `= r; += p` on quad[0] and quad[3] (210-219 B), p from Position() per use (262), p filled component-wise (123), p declared before r (139) or before u (127), quad[0].y/z two-step local (207), quad[0] += u before y/z sums (152), u.y/u.z scaled by s (240), r.y/r.z scale forms, quad[3].y r+p, 255.0 double: 11-13 B, same hunks.
// 2026-12-08 rung 1 (no gain, 11 B kept; ~32 compiles): member-call lever: r as `struct RV3 : Vec3` with inline SumX/SumY/SumZ/SubX..Z members (plain `y + p.y`: same 11 B; two-step `float n = y; n += p.y; return n;` called for quad[0] and quad[3]: y/z operand order flips to the original, leaving only integer scheduling = 6 insns but 14 B), plus quad[0].y ta block; Sub members on quad[1]/[2] (10 insns, worse), SumX (20); with the flipped sums the colour store one slot late and quad[3].y copy early (orig copy sits after the quad[1].x p-r sub) ignore source order of colour stores, quad[3].y moves (65/18/37), quad[3].y = Sum - u.y forms (42-64), p declared later (48), p.SumY(r) (16), ta/plain combos for quad[0..1] (12-28), colour expr blocks/forms (same), sums in a block (same).
// 2026-12-08 e3 rung 2 (no gain, 11 B kept; ~55 compiles): indexed-element lever (77): colour stores through `SetCol(int k, c)` (17 B: also flips the Dot x term at +68, colour hunk unchanged; order/partial/pointer forms same), SetY/SetP helpers 11 (no change); indexed two-step `Sum(int k|EffectVertex* q, r, p)` for quad[0]+[3] flips y/z operand order (16 B, 12-14 with u.x/y/z ta/plain/commuted combos, 64 tried), colour stores moved before/inside/after Sum or into Sum 16-184 B. Colour-store slot and quad[3].y copy still ignore source.
// 2026-12-09 rung 5 (no gain, 11 B kept): permute.py 40 rounds x 24 (seed 11) stayed at the baseline score (8 insns, 11 B; its best.cpp only added steering casts/negated ifs), declorder.py found no groups, reorder.py 8 rounds x 24 over 8 blocks: no change from source order.
// 2026-12-09 iteration 115, rung 1b (no gain, 11 B kept; ~10 compiles): quad[2].x written before/after/chained/copied from quad[1].x (11/11/17/11 B: the int-copy slot ignores source); two-step `n = r.y; n += p.y` locals (float/double) for quad[0] and quad[3]: 29-38 B, double better than float but still worse; volatile members and call fence do not apply (remaining hunks are x87 operand order + integer store schedule).
// 2026-12-13 (iteration 126, rung 3b, ~260 compiles incl. sweeps): EXACT. Lever (i): r as `Vec3 rv(Right()); Vec3& r = rv;` (rx from rv.x) flips quad[0].y/z to `fld r; fadd p` and fixes the colour/copy schedule (11 -> 7 B); quad[0].y ta block fixes its `+= u.y` order (copy then 4 slots early, 10 B / 2 insns; copy slot set only by the quad[0].y form: plain 215, ta/AddTo helpers 213, orig 217; colour moves, reorder.py 63 compiles, quad[3].y at every source position, rv spellings per quad: no move); a volatile quad[0].z store makes the copy wait behind it (MATCH). Every ta block, k2, rx, the int puns and yy/zz are still required (removing any: 4-686 B). Rejected: p/u references (flip the Dot x term), Vec3::operator+= (14 B), q0 references.

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
            float& z = t;
// ----
t = depth - size;
// ----
*(int*)&z <=
// ----
                z = n;
// ----
DrawQuad(s_quad, texture, z)
```

2026-12-28 (iteration 364): Render: whole Vec3 operations (`v *= 1.0f / v.Length()`, Dot) and ViewDepth replace the double, the two float reads and the references `facing` and `depth`. The replaced lines:

```cpp
inline float Dot(const Vec3& a, const Vec3& b) { return (a.y * b.y + a.z * b.z) + b.x * a.x; }
// The light's position is row 3 of the world matrix, read through SceneTransform::translation(); `world.m[12..14]`
// or Position() there change the order of the Dot x term (6 bytes).
    v = world.translation();
    v -= camera->world.translation();
    float forwardDistance = v.x * camera->Forward().x + v.y * camera->Forward().y
                          + v.z * camera->Forward().z;
        float inv = 1.0f / (float)sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
        // fakematch: 2026-12-25 (iteration 361, untagged until now): zz and yy are read once each; `v *= inv` gives 1122 bytes instead of 1124.
        float zz = v.z;
        float yy = v.y;
        v.x = inv * v.x;
        v.y = yy * inv;
        v.z = zz * inv;
        float t = Dot(-v, Forward());
        float& facing = t;
        if (*(unsigned*)&facing & 0x80000000) {
        if (*(int*)&facing < 0) {
            facing = 0.0f;
        } else if (*(int*)&facing > 0x3f800000) {
            facing = 1.0f;
        float a = (float)pow(facing, e) * scale + bias;
        const float* m = device->GetViewMatrix();
        // fakematch: 2026-12-25 (iteration 361, untagged until now): the double and the cast to float; as one float sum 1126 bytes instead of 1124.
        double d2 = world.translation().z * m[10];
        t = (float)(d2 + world.translation().y * m[6]) + world.translation().x * m[2] + m[14];
        float& depth = t;
        if (*(int*)&depth > *(int*)&n && (n = camera->farPlane, *(int*)&depth < *(int*)&n)) {
            depth = depth - size;
            if (*(int*)&depth <= *(int*)&n) {
                depth = n;
            device->DrawQuad(s_quad, texture, depth);
```

## Notes moved from the source (2027-01-01)

### CarLight::CarLight (0x46e8e0)

Also resets the shared glow quad (zero normals/second uv set, white colour).
The culling sphere at 0xb8..0xcc is SceneNode::ownBounds: SetOriginSphere(1.0f), then a plain `ownBounds.flags |= 1`

### CarLight::Render (0x46ea20)

Every vector operation is a Vec3 member; ViewDepth takes the view matrix and row 3 of the world matrix directly (through a local for the
matrix 16 bytes differ, through Position() 6). t is the facing of the light, then its depth.

## 2027-01-02: CarLight::Render 0x46ea20, one local per meaning

The tag on the reuse of `t` (the facing, then the view depth) is gone. Before: `t = ViewDepth(...)` and integer casts of `t` and of the camera's planes. Now `float depth`,
compared as FloatBits(depth) with FloatValueBits(camera->nearPlane) and farPlane. FloatValueBits takes its argument by value, so each plane gets the copy in the
frame that the original has; FloatBits takes a reference. The casts in the head stay: with all five as FloatBits 5 to 6 bytes differ.

## 2027-01-02: setters

SetMirror and SetTexture are gone, Car::Car is exact with plain stores. SetBias and SetExponent stay (fld/fstp copies).
