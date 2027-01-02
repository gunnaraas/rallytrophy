# Attempt history: src/car_damage.cpp (formerly src/unk_459890.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x459890 `void Car::AddContact(Vec3* a, Vec3* b, float strength)`

Was: NONMATCHING (111 vs 113 bytes: original int-copies both Vec3 through esi/edi/ecx and interleaves the stores; tried per-component, Vec3 struct copy, r pointer, count++ order)
2026-12-03: int-typed hoisted loads (ax,bx first, then ay,az,by,bz) reach size 113 but 67 bytes differ / 18 insns (vs 77/17) and need raw int casts; reverted. Original pushes esi/edi, a.x loaded before b.x.
2026-12-03 (rung 2, ~45 cycles): Vec3 struct copies, forceinline CopyV helpers, Vec3 locals, float temps in many orders, loop copy, r pointer, n+1 placement: sizes 87-161, none 113. Closest: `n = count; *(Vec3*)pos = *a; count++; dir per-component` = 108 bytes / 11 insns differ (73 bytes) but needs a Vec3 cast over float[3]; original keeps rec ptr in eax and stores count = n+1 right after the first a-load.
2026-12-05 (rung 10): exact. The 1.00 build (exe file offset 0x534e0) shows `contacts[count].a = *a; contacts[count++].b = *b;` as two lea-based struct copies; 1.01 has the same statements with the record vectors assigned through an inline component-wise operator= (DmgVec3, include/unk_459890.h), which lets VC6 interleave the two copies.

## Car::ProcessContacts 0x459910 (exact since 2026-12-23, iteration 328)

Moved unchanged from the comment above the function.

```
// Tried 2026-11-01 re-pass: fixed x87 sum association (InvertRigid chained with m0*m12 via locals, d2 as dx,dz,dy chain, wheel k as chained temp) and spilled this via volatile sv for the trunk loop bound: 490->409 insns differ; all x87 arithmetic order now equals the original, left is allocation/spill drift and ~24 stack-slot shifts.
// Tried 2026-10-31: the float constants are already literals (values checked against the exe); what remains is stack/register allocation, the record cursor register and trunk/hood x87 order.
// 3695 vs 3722 bytes; logic complete (every branch, constant and call in the original is present). Delaying the
// recs pointer, separating both PartMatrix lifetimes, using volatile translation reads and a by-reference Z, and
// reusing the body pointer reduced objcmp's differing-byte count from 3070 to 2722. Open: register/stack allocation,
// loop scheduling, trunk/hood inverse x87 order, and wheel-loop cursors.
// Applies the buffered contact records (AddContact, 0x459890) to the damage state: impact statistics, dents in the
// body, trunk and hood meshes, the four zone/wheel damages, broken lamps and the shatter flags.
// 2026-12-05 (rung 10, dead-log pass): DEBUG_LOG("damagehits: %i", v->count) after the noDamage early-out (1.00 position): no byte changes (3715/3035), not kept.
// 2026-12-05 (asm->inline-helper sweep): BODY_TRANSFORM as X87XformT with direct arguments: 3035 -> 2814 bytes but 3715 -> 3712 size (orig 3722) and insdiff 431 -> 538; MATRIX_TRANSFORM as X87Xform: 431 -> 433. Not kept.
// 2026-12-08 steering cleanup: removed `ContactView* volatile sv = v;` (trunk loop bound reads v->count): 3715/3035 -> 3711/2810 differing, no loss.
// 2026-12-08: `(ContactView*)this` overlay kept: Car lacks typed members for ~120 KB of fields (ContactView mirrors them with offset checks), no typed form without declaring all of them.
// 2026-12-09 (iteration 98, structural method, ~60 compiles + 60-permutation sweep): insdiff --norm 426 -> 199 lines, 2810 -> 1740 differing, 3711 -> 3703 (orig 3722). Levers: dropped the `recs` pointer local (v->rec[i] indexing, also for the trunk/hood loops), At(0) for the body mesh through a fresh v->body read, f0a4 through a fresh v->body read, and the transform pointer declarations in mat, trans, centreP, in, out order (body slot now -0x48 as in the original). Calls audit: DentMeshList::At/DentMesh::Dent/ContactView::ApplyWheel are names only (same 0x4a6800/0x4b9830/0x45a7a0 targets). No effect: !count / cnt local / merged early-out, InvertRigid taking the pos pointer, copy-construct of PartMatrix, dy forms, reading body via local or v->body for the other uses. Left: centre-address CSE temp is at -0x4c in ours vs -0x98 (deepest) in the original, early-out zero in eax not ecx, trunk/hood PartMatrix copy loads hoisted above the rep movs, wheel loop spills.
// Merge review 2026-12-09: the agent's one-use `HitBody* b2 = v->body` temp (199 lines, 1740) is steering; merged the plain `v->body->meshes.At(0)` (203 lines, 1743 differing, 3703 bytes; base 426 / 2810 / 3711).
// 2026-12-09 (iteration 119, rung 3b, ~45 compiles): no kept change (base 203 insdiff lines, 3703/3722). Tried: volatile count (all uses: 463 lines; loop 1 only: 197 but moves the loop-entry load, steering); Rec() accessor/while-loop/shared i for the first-loop count load (no effect, VC6 hoists the int load over the float stores; the original keeps it after them); InvertRigid with a pos pointer or tz local, Pos()/Mat() accessors, stores inside the helper (fld tz stays hoisted above the rep movs, original loads it after the m12/m13 stores); trunk/hood loop `mat` declared first (fixes the loop-head lea order, net 0 lines); Clamp01 returning float (197, size 3715, but keeps values on the x87 stack unlike the original's in-place clamp), by-reference form (no change); SetDamage/DmgPair/HitWheel* hw/DentPart helpers for the brake/steer stores (original fld/fstp pair not reproduced, int copies stay; any extra inline helper flips the function to a 343-line state); i/r register swap in the dent loop (v->rec[i] spellings, loop-scoped i, one shared i: no effect). Lead: the original loads count/tz after stores and keeps the wheel cursor in edi with the counter on the stack, i.e. its stores go through pointers VC6 cannot disambiguate.
// 2026-12-13 (iteration 136, rung 3b, ~50 compiles): kept (natural spelling only, insdiff --norm 430 -> 401 lines, 1743 -> 1692 differing, 3703 -> 3708 of 3722): lamp loop reads through v->rec[i9] instead of an HitRec* (the second s*dir[2] is recomputed after the hitB store as in the original, fixes 0x45a60x hunk) and the loop-1 f1c/f20/f24 stores written through v->rec[i1] (count reload moves to the loop tail as in the original; loop 1 now exact). Tried, no gain: v->rec[i] spelling in loops 2-8 (worse, 509-547 lines), float-store forms for brake/steerDamage (a, b stay int copies; original is fld/fstp, also Clamp01 by reference and float* store: worse), tz via pointer in InvertRigid (391 lines but reloads tz three times, not the original), null-test spellings of trunk/hood (original test ebx,ebx, ours cmp ebx,ecx), loop shapes and call-site spellings of loop 2 (register swap i/ptr stays), lastPos copy variants. Left: trunk/hood tz load hoisted above rep movs, loop-2 i/ptr registers, wheel store fld/fstp, scratch-register rotation in the tail.
// 2026-12-14 (iteration 148, rung 3b, ~125 compiles): kept (natural), insdiff --norm 401 -> 241 lines, 1692 -> 364 differing, 3708 -> 3722 bytes (size now equal): HitVec gets a component-wise copy constructor and operator-, HitRec pos/dir typed HitVec, the wheel and front-zone distances as `HitVec d = wp - r->pos` (front point a HitVec p with p.y = 0: the original keeps p.x/p.z in the wp/local slot at -0x54/-0x4c and negates pos.y with fchs), rear zone reads the body local (original reads [ebp-0x48] in the loop), HitWheel::Brake()/Steer() accessors (fld brakeDamage before fadd extra, lever q), wheel-1 k = f1c read before g, and the k product spellings re-tuned per loop (local-count reactor flips them; each now follows the original's fmul order except the rear zone). Tried, no gain: memcpy for the part matrix copy, declaration orders of the transform pointers (24 permutations), rear-zone dy first (right cursor base but y loaded first), every rear k spelling (A/F/G/I each flip another loop). Left: rear-zone cursor base and f1c order, spring cursor in ebx (original edx) and b/a copied with mov instead of fld/fstp in the wheel loop, dent-loop i/cursor register swap, trunk/hood tz/pos loads hoisted above rep movs and cmp ebx,ecx null test.
// Merge review 2026-12-14 (iteration 148): the rear-zone k product was put back to `(3 - 2t) * t * t * f1c` (the agent's `k * f1c * t; k * t` re-associates the product without evidence: the rear zone's fmul order still differs; 364 -> 365 differing). The other two k rewrites keep the same association.
// 2026-12-14 (iteration 149, rung 3b, ~75 compiles): kept (natural), insdiff --norm 241 -> 215 lines, 365 -> 322 differing, 3722 bytes (size equal): rear zone reads pos through `const HitVec& p = r->pos` (cursor now based on pos.x, rear zone exact; a `float rad` first also moves the base but hoists the f24 load); wheel-2 k split as `(3 - 2t) * f1c; k = k * t * t` (same association, fmul order now right and the rear zone keeps its order); `wp` copied before `b` (reorder.py, -2 bytes); one `mesh` variable reused for the body, trunk and hood meshes (original shares their slot, -22 bytes); HitBody/HitPart::Mesh(i) inline accessor (gives the original's `mov eax,[esi+0x24]; lea ecx,[eax+0x124]`). Tried, no gain: dent-loop i/cursor spellings (reference, v->rec[i2] everywhere, pointer arithmetic, while loop), trunk/hood copy forms (float stores, m[14] store, HitVec row copy, memcpy, memcpy operator=, PartMatrix::M() result stores, LoadInverse helper with reference or pointer: pos/tz loads stay hoisted above rep movs; the m[14] store is forwarded, so VC6 tracks inv2 as scalars), `(part = v->trunk) != 0`, DentPart inline helper (233, k orders flip), Clamp01(float&) on zones (no change) or on a/b (316), d2 `+=` forms and r2/d2 declaration order (no slot change), HitWheel&/HitWheel*/float& dmg references in the wheel loop (240-261), SetDamage member/SetFloat/PassFloat on the brake/steer stores (int copies stay). Lead: `float b = PassFloat(v->wheel[w].Steer())` (nested inline float return) gives the original's fld/fstp for b and fixes the wheel-2 k copy register (eax/ecx/edx rotation, lever l), but shifts every later scratch register by one (308 lines); the stores also need fld/fstp (two fewer int temps: total shift 3 = none), and no store spelling produced them: they seem to follow the IV allocation (original keeps the wheelDamage cursor in ecx and the spring cursor in edx over the tail, ours the spring cursor in ebx). Left: dent-loop i/cursor registers (edi/ebx swapped), trunk/hood pos/tz loads hoisted above rep movs, `cmp ebx,ecx` trunk null test, wheel tail (IV registers, fld/fstp copies), slot order of the wheel-1 d2/r2 pair.
// Merge review 2026-12-14 (iteration 149): merged without the shared `mesh` variable for the body/trunk/hood meshes (a variable reused only to share the original's stack slot is steering while not exact); the trunk/hood keep their own `pm` locals: 365 -> 344 differing (322 with the reuse). The rear-zone `const HitVec& p` alias, the wheel-2 k split (same association), the b/wp order and the Mesh(i) accessors (every HitBody/HitPart mesh read) were kept.
// 2026-12-14 (iteration 182, read-only pass, 0 compiles): not retried; history already records ~300 compiles of this family (iterations 98-149). Remaining 344 bytes by insdiff --norm: loop-2 i/ptr register swap (orig i=edi, cursor=ebx), trunk/hood `test ebx,ebx` vs `cmp ebx,ecx` and tz load hoisted above rep movs, stack-slot/scratch rotation in the tail; all already listed as tried above.
// 2026-12-17 (iteration 252, ~16 compiles): no kept change (3722 / 344). Frame map of the first hunk: the original's [ebp-0x14] is the v spill (live to the hood loop) shared with the wheel-1 d2, the a/b clamp temps and the lamp-loop s (26 refs); ours puts v at -0x30 below the trunk/hood pm slot (-0x1c, which the original has at -0x24) and the wheel-1 r2. Tried without effect (all 344): renaming v (cv, car, view, c, self, me), `ContactView* const v`, a `ContactView& c` reference, wheel-1 d2/r2 names (dist2/dd/distSq x r2/radSq/rr: not a name tie); float stores for inv2.m[12]/m[13] (fld/fstp, 3734 bytes / 2998) and SceneTransform for PartMatrix (same bytes as PartMatrix). Not retried: the shared `mesh` variable for the body/trunk/hood meshes (322, rejected as steering at the iteration-149 merge).
// 2026-12-17 (iteration 254, ~35 compiles): no kept change (3722 / 344). Slot model measured with probes (/FAs frame symbols): locals are packed by counted references, highest first, each into the newest compatible slot. b (7: def, `+=` 2, clamp 3, final read) outranks the v/this spill (5: entry store + 4 reloads around the trunk/hood rep movs), so b opens a slot and v joins it; the original's v shares the a / wheel-1 d2 / lamp s slot, so it was ranked before b. Probes (not kept, code changes): b's clamp removed (b 4) or cut to one read (b 5, the tie goes to v) -> v joins a/s at -0x14 and lo moves to the original's -0x20; b 6 -> unchanged; a 4 -> v joins s/b; b 9 -> v joins a; a third PartMatrix block (v 7) -> v joins a/s. So the original's v had >= 7 counted refs (or b <= 5) with the same final instructions. Natural forms tried, v stays with b in all: wp before a, b before a, b from steerDamage / a from brakeDamage directly, Clamp01(float&) on b (b's def becomes the original's fld/fstp and d2/r2 move to the original's groups, but 3720 bytes / 1130), PassFloat on b (same as Clamp01&), SetDamage(Clamp01(a), Clamp01(b)) by value (kept on the x87 stack, 1795), SetDamage with the clamps inside (2372), a/b at function scope, trunk/hood through a DentPart inline helper (356), trunk/hood loops as guarded do-while / while / `!= 0` guard (identical or worse), the noDamage `||` split into two returns (not cross-jumped, 3735). Lead: the source of two more counted v-spill references (reloads that cross-jumping merges later?) - not found.
// 2026-12-17 (iteration 256, math-level sweep): fabsf(py): no change.
// 2026-12-18 (iteration 265, ~14 compiles): 3722 / 344 unchanged. Kept (same bytes): the four ApplyWheel calls on this (Car::ApplyWheel), the
// phantom ContactView::ApplyWheel declaration retired. Probes, not kept: `#define v ((ContactView*)this)` (350; using `this` directly gives
// the v spill no extra counted references, v stays at -0x30), Clamp01(float&) on b, on a and b, or on all six clamp sites (3720 / 1130: b's
// def becomes the original's fld/fstp, v moves to -0x2c), float& Clamp01 + SetDamage(const float&, const float&) (3725 / 1775), SetDamage(a, b)
// by value (3727 / 1774, frame unchanged), the two final stores swapped (3727 / 1768: v then joins a's slot group as in the original - the
// a/b 7:7 tie follows the order of their last references, see UpdateWheelContact's vNew/pNew in src/unk_45ad10.cpp - but the wheel IV
// rebases to the steerDamage store). Lead: a natural form in which b's last reference precedes a's while the stores stay brake, steer.
// 2026-12-18 (iteration 266, 3 compiles): 3722 / 344 unchanged, no kept change. HitWheel::SetDamage(const float& brake, const float& steer)
// alone (no Clamp01): 3725 / 1775, the same as with the float& clamps (the reference binding is evaluated b first, but the wheel IV rebases:
// the stores become [edi+0x284] / [edi+0x288]). Inspection of Clamp01(float&) on b and a (3720 / 1130, recorded in 265): the clamp block then
// reloads the spring IV into ebx before the clamps, the original the wheelDamage IV into ecx (`mov ecx,[ebp-0x38]`), and the final stores
// stay int copies (original fld/fstp) - the store form follows that IV choice, not the store spelling. The UpdateWheelContact lever of this
// iteration (walk increments in the for statement) has no counterpart here: the wheel loop's cursors are compiler IVs.
// 2026-12-19 (iteration 273, ~6 compiles): 3722 / 344 unchanged. Kept (same bytes, EH same structure): the trunk / hood parts are the Car's
// ModelObjects (ContactView::hood / trunk typed ModelObject*, as Car::hoodCrash / trunkCrash): `part->meshes.At(0)`, `inv2 = part->local` into a
// SceneTransform, position.x / .y / .z; the HitPart view and PartMatrix are in dated `#if 0` blocks. Probes, not kept: the body as CarBody
// (`v->body->meshes.At(0)` gives `mov ecx,[esi+0x24]; add ecx,0x124` where the original has HitBody::Mesh's `mov eax; lea ecx,[eax+0x124]`:
// 347; boundsA.a.y / b.z / c are the f0a4 / f0b4 / centre fields), float copies of position.x / .y into inv2.m[12] / m[13] on the real types
// (3734 / 2998, as recorded for PartMatrix). x87check --sym: only the two final brake / steer stores differ (int copies vs fld / fstp).
// 2026-12-22 (iteration 307, ~9 variants): 3722 / 344 unchanged. Scheduler trace of the trunk block: the position.z load has priority 130048
// (height 92), the rep movs 120832, so z is loaded first; the original has it after the copy and the x / y loads. No gain: r->f1c.. passed to
// Push directly (worse), one shared i, HitRec& in loop 2, `!= NULL` null tests (identical), inv2 declared at the top or a second part local (worse).
// 2026-12-22 (iteration 308, ~350 variants): 344 -> 178 differing (3722 B). Kept, all natural: `if (v->trunk) { ModelObject* part = v->trunk; ..`
// (own `part` per block; the shared one tested first loaded position ahead of the rep movs), the translation copied as three plain floats (the int
// puns are gone), InvertRigid without the six named copies, trans before mat, in / mat / out in the transform loops. The trunk / hood load order now
// equals the original's. Open: (1) loop 2: the cursor web (priority 97) has edi 800 against ebx 900 and takes edi; the original needs ebx cheaper,
// i.e. the zero web's remaining register and the ebx-only neighbours the other way round; (2) `cmp ebx,ecx` against `test ebx,ebx`: the zero is
// still pooled in ecx after the clamps; (3) v's spill slot (-0x30, original -0x14). No gain: clamp helpers on the zones, null-test spellings,
// `continue` in loops 2 / 5 and the wheel loop, the block as one inline helper (same bytes), memcpy for the matrix, row dot helpers.
// 2026-12-22 (iteration 309, ~270 variants): 178 -> 156 differing (3722 B). Kept, natural: Clamp01(float&) at all eight clamps, and
// HitWheel::SetBrake / SetSteer for the two final stores: b's load and both stores are now fld / fstp as in the original (either one alone: 965 / 178).
// The factor order in the rear zone's `(3.0f - (t + t)) * t * t * r->f1c` depends on the number of local symbols: merging any two of i1..i9 or
// sharing `part` gives 150 (not kept, no evidence for one of them). Open as before: loop 2's cursor in edi (800) instead of ebx (900), the pooled
// zero at `if (v->trunk)`, v's slot (-0x2c, original -0x14); new to the list: the spring cursor of the wheel loop takes ebx, original edx. No effect on
// them: declaration places, shared indexes / records, getter / setter forms. SetDamage(Clamp01(a), Clamp01(b)) rebases the wheel cursor (1605 or more).
// 2026-12-22 (iteration 310): 156 -> 150 differing: the body centre is a Vec3 read through body (no centreP local). Previous lines: commit 5acfd786.
// Traced: the hit loop's cursor costs edi 800 (the body web, weight 8) and ebx 900 (the pooled 0, weight 6, and the pooled 1.0f, weight 3),
// so it takes edi; the original has ebx. It needs a body web of weight 10 or more, or the two constants together 7 or less. In every probe
// that met this the trunk test (`test ebx,ebx`) and the wheel loop's spring cursor (edx) came right too, but none kept 3722 bytes.
// 2026-12-22 (iteration 311, ~70 variants): LEAD, 92 differing, not merged (a variable shared for its slot, rejected at the iteration-149 merge while inexact): one `mesh` variable for the body, trunk and hood meshes
// (`mesh = part->meshes.At(0);` instead of `MeshNode* pm`) now puts every stack slot right, v's and the lamp flags' too; only the ebx / edi cause above is left.
// Traced: the address of body->centre (spilled at [ebp-0x98]) is a second edi-only neighbour of the cursor, of weight 0 and so not counted. One more
// counted use of it gives edi 1000 against ebx 900 and the cursor takes ebx (probe: d.x computed from body->centre.x in the front zone's loop; changes code).
// 2026-12-23 (iteration 319): rewritten on the real Car members, still 150 (the same instruction diff as before), x87check 0 of 63. Retired with no
// byte change: the views, the two macros, ten of the casts. Left as stand-ins: Records() (Car::contacts is EmptyBlock<0x28>), HitRec / HitVec (the
// record type and its vector; HitVec(const float*) reads the untyped CarSpring::anchor), PartMesh (a ModelObject::Mesh(i)), the four wheel
// helpers (Wheel::Brake / Steer / SetBrake / SetSteer; without the setters the two stores are int copies and x87check shows 2 events).
// The lead with one shared `mesh` for body / trunk / hood is still 92 on the typed function (only loop 2's ebx / edi and what follows).
// ~60 variants for its ebx / edi condition (body centre uses, front point spellings, constant uses): none.
// 2026-12-23 (iteration 319, merge): 150 -> 92 differing, raw insdiff 170 -> 56: one `mesh` for the mesh being dented (body, then trunk, then hood). It was held back as a variable
// shared for its slot; taken now because it has one meaning in all three blocks and the original keeps it in one stack slot. Previous lines: commit 73a3db46.
// 2026-12-23 (iteration 323): 1.00 has one log call, 'damagehits: %i' (contactCount) after the early-out; written in (92 before and after).
// No gain (58 insdiff lines in vscan, as before): a body-centre accessor (both reads), a SceneBounds accessor or reference, Push() reading r->
// directly, Records(this) + i2, a ContactCount() getter, p.y stored first. PartMesh(body, 0) through the local is far worse.
```

2026-12-28 (iteration 364): ProcessContacts 0x459910: one loop counter replaces i1 .. i9. RebuildLights: the indexed form of Car::AttachLights replaces the stepped pointers, the volatile stores and the body reference. The replaced lines:

```cpp
    int i1, i2, i3, i4, i5, i6, i7, i8, i9;
    for (i1 = 0; i1 < contactCount; i1++) {
        DamageContact* r = &contacts[i1];
        contacts[i1].amount = k;
        contacts[i1].innerRadius = k * 0.2f;
        contacts[i1].outerRadius = k * 0.7f + 0.1f;
    for (i2 = 0; i2 < contactCount; i2++) {
        DamageContact* r = &contacts[i2];
        for (i3 = 0; i3 < contactCount; i3++) {
            DamageContact* r = &contacts[i3];
        for (i4 = 0; i4 < contactCount; i4++) {
            DamageContact* r = &contacts[i4];
            for (i5 = 0; i5 < contactCount; i5++) {
                DamageContact* r = &contacts[i5];
            for (i6 = 0; i6 < contactCount; i6++) {
                DamageContact* r = &contacts[i6];
        for (i7 = 0; i7 < contactCount; i7++) {
            DamageContact* r = &contacts[i7];
        for (i8 = 0; i8 < contactCount; i8++) {
            DamageContact* r = &contacts[i8];
    for (i9 = 0; i9 < contactCount; i9++) {
        float s = contacts[i9].strength;
            float px = s * contacts[i9].dir.x;
            float py = s * contacts[i9].dir.y;
            float pz = s * contacts[i9].dir.z;
            if (s * contacts[i9].dir.z < -15.0f) {
            if (s * contacts[i9].dir.z > 15.0f) {
// Volatile byte stores preserve the target's ordering before each target-pointer load.
    int i;
    MeshNode* mesh = body->meshes.At(0);
    // The original re-reads Car::body for every AttachTo call; VC6 keeps a plain member in a register across the
    // calls, so it is read through a reference.
    CarBody* const& attachBody = body;
    // fakematch: 2026-12-25 (iteration 359, untagged until now): the volatile stores of `broken` below; with plain stores 24 of 421 bytes differ.
    ModelObject** g = &glow[5];
    LightRec* l = lightFrontLeft;
    for (i = 0; i < 3; i++) {
        if (l->light) {
            l->light->AttachTo(attachBody);
            l->damage = mesh->Find(l->light->position);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->intact;
            }
        }
        if (l[3].light) {
            l[3].light->AttachTo(attachBody);
            l[3].damage = mesh->Find(l[3].light->position);
            *(volatile BYTE*)&l[3].broken = 0;
            Texture** t3 = l[3].target;
            if (t3) {
                *t3 = l[3].intact;
            }
        }
        if (g[-3]) {
            g[-3]->AttachTo(attachBody);
        }
        if (g[0]) {
            g[0]->AttachTo(attachBody);
        }
        g++;
        l++;
    }
    l = lightBrake;
    for (i = 0; i < 2; i++) {
        if (l->light) {
            l->light->AttachTo(attachBody);
            l->damage = mesh->Find(l->light->position);
            *(volatile BYTE*)&l->broken = 0;
            Texture** t = l->target;
            if (t) {
                *t = l->intact;
            }
        }
        if (l[-2].light) {
            l[-2].light->AttachTo(attachBody);
            l[-2].damage = mesh->Find(l[-2].light->position);
            l[-2].broken = 0;
        }
        if (l[2].light) {
            l[2].light->AttachTo(attachBody);
            l[2].damage = mesh->Find(l[2].light->position);
            l[2].broken = 0;
        l++;
        glow[0]->AttachTo(attachBody);
        glow[1]->AttachTo(attachBody);
```

## 2026-12-28 (audit of the replaced tags)

Car::RebuildLights: `mesh` (body->FirstMesh()) in place of `owner` (meshes.At(0)), one loop variable in place of i and j; exact: the names do not matter.

2026-12-29, ProcessContacts: `inv2 = part->local` without the reference 110 bytes in both blocks (92 as `SceneTransform(part->local)`), `d.SquaredLength()` 24 (18 with
`g2 = r->innerRadius * r->innerRadius`). The sums in steps and the one-use locals before Push are tagged now.

## Notes moved from the source (2027-01-01)

### InvertRigid

```
// Inverts a rotation + translation matrix in place (inlined in the original). The sums are written out: with the functions of
// dot_product.h at least 80 bytes of ProcessContacts differ.
```

### Car::ProcessContacts 0x459910

```
// Exact. What makes it match: `local` as a reference of its own in the trunk and hood blocks (110 bytes without it),
// `part->position` read directly (18 bytes differ through a reference) and one spelling for the four falloffs.
```

## 2027-01-01: fakematch tags looked at again

0x459910: without the reference `local` 110 bytes differ; an accessor for the matrix gives the same 110. Without the parts that place the pushes the function is 13 to 41
bytes too short.

## 2027-01-01: ProcessContacts 0x459910, the driveshaft loop without the reference

Nearest without `const Vec3& p = r->pos;`: the shape of the other loops, `Vec3 d(r->pos); d.y -= body->ownBounds.min.y;` with
`float r2 = r->outerRadius * r->outerRadius;`. 4 bytes differ at 0xb42: the two squares are computed in the other order, whichever way the sum is written. Before that
12 bytes (r->pos.x and r->pos.y read directly). 354 + 528 + 6912 forms with other locals and orders, none exact.

## 0x459910 `Car::ProcessContacts`: compared with the 1.00 build

2027-01-02: With real log calls our text leaves 2 lines of 1.00: the order of `t * t * r->amount` in the driveshaft loop. 16 header positions do not change them. Each plain form of the five tags is wrong in 1.00 by about as much as in 1.01 (4 to 341 lines).
## 2027-01-02: ProcessContacts 0x459910

- The driveshaft loop has no reference to r->pos now: `Vec3 d(r->pos); d.y -= body->ownBounds.min.y; d.z = 0.0f; float d2 = d.Dot(d);`. That tag is gone.
- The other three sums are one expression, `d.y * d.y + (d.z * d.z + d.x * d.x)`. d.SquaredLength() gives 10 differing bytes, d.Dot(d) 12 or more.
- The `local` references of the trunk and hood blocks: plain `inv2 = part->local;` 110 bytes (i and the pointer swap ebx and edi in the first push loop); the best of
  about 5,800 forms 92 (r written out, or a memcpy). Up to 39 more own locals do not change the 110. `const SceneTransform* local = &part->local;` is exact too.

2027-01-02, both builds: the driveshaft loop with `Vec3 d(r->pos); d.y -= ..; d.z = 0.0f; d.Dot(d)` is exact in 1.01 and leaves the same 2 lines of 1.00 as
the reference did: 1.00 multiplies by r->amount first, then twice by t. So this loop is not settled. The distance and falloff lines stand five times in the
function, which speaks for an inline function of DamageContact (lead, not tried).

## 0x459910 `Car::ProcessContacts`: exact in both builds

2027-01-02: Car's member offsets differ in 1.00, and an offset is part of the key by which the compiler orders operands. So 1.00 has to be compared with its own
offsets: Wheel 0x14 smaller (0x31c), no placementQuery, TriCollector 0x14, 4 bytes more before bodyContact, 0x73c more before windowFront, 4 less after
contactCount.
With them our text is exact in 1.00 as well; the 2 lines of the driveshaft loop that were reported before came from the 1.01 offsets.
The four falloffs are one inline function now, `Falloff(d2, r2, g2) * r->amount`, exact in both builds. They were:

```cpp
float t = (r2 - d2) * (1.0f / (r2 - g2));
k = (3.0f - (t + t)) * r->amount * t * t;
```

About 7,500 forms of a shared function or a member of DamageContact: a member `bool AmountAt(float d2, float rad, float& out) const` with a distance function that
sums y, z, x is exact in 1.01 but leaves 2 lines (6 bytes) of 1.00. The tags stay:
- Push arguments: the members as arguments are 102 to 145 lines off, accessors or an inline wrapper by value 7 (body) and 17 (trunk, hood): the original
  evaluates amount, inner radius and outer radius from left to right, which named locals do.
- `local`: plain 38 lines (110 bytes) in both builds; 576 forms with copies, other inversions and SetInverse functions, 60 with members of DentPart, 512
  with other loop counters: none exact.
- Square distance: of about 540 forms only the order y + (z + x) is exact.

## 2027-01-02: ProcessContacts 0x459910, third pass
- `mesh->Push(point, r->amount, r->innerRadius, r->outerRadius);` in the trunk and hood loops alone: 149 lines.
- The matrix and position copied by one function for both loops: 10 lines, with InvertRigid in 18 wordings, 1,272 forms; only the `local` reference is exact.
- One distance function for the three sums is exact in 1.01 and leaves 2 lines (6 bytes) in 1.00, where the present text is exact.

## 2027-01-02: ProcessContacts 0x459910 with SceneTransform::operator=

Two tags gone. Before: `const SceneTransform& local = part->local; inv2 = local;` with a pointer `part` to the trunk or hood part, and an inline function `Falloff` for the four falloffs. Now
`inv2 = trunkCrash->local;` and so on without `part`, and the falloff is written out at each place. Of 84 such forms exact in 1.01, 68 are exact in 1.00 too. What the code had needed was our own
pointer `part`. Still tagged: the arguments of Push (fx, fy, fz) and the sums y + (z + x) (d.SquaredLength() and d.Dot(d) 24 bytes, x + y + z 18).

## 2027-01-02: ProcessContacts 0x459910, one distance function (nothing replaced)

Exact in both builds: `DistSq(a, b)` (`Vec3 v(a); v -= b; float s = v.y * v.y + (v.z * v.z + v.x * v.x); return s;`) at the three places, and all four falloffs in one wording:
`float r2 = r->outerRadius; r2 *= r2;` and `k = r->amount; g = r->innerRadius; g2 = g * g;`. Of 24 wordings of the function (3,169 forms) only this sum is exact in both; y + z + x is exact
in 1.01 and 4 lines off in 1.00. No other function takes it (trace_ray.cpp 47 lines, stage_sign.cpp 1604 bytes), so it would carry the tag of the sum.
