# Attempt history: src/car_animation.cpp (formerly src/unk_452b20.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x452eb0 `extern float DAT_004e1ae8; // 0.0100000007 (the next float above 0.01f), read from .rdata`

2026-11-16 MATCH: p = vec copies use plain G_Copy (was int/float G_Copy3). Older notes:
2726 vs 2693 bytes; logic complete (all four spring-point accelerations, the 0.5/0.65/0.35 blends and both
SpringFollower updates). Open: struct copy of a call result still goes through `mov reg,ebx` (original stores
straight through ebx), fadd operand order for ctrl += k*vec, register choice (edx/eax/ecx) for the asm pointer
locals, and the load order of the ctrl9/ctrl3 dot products.
Tried 2026-10-30 night: forceinline G_Copy (call result stored straight to ctrl), G_AddRev (x via temp for fld order), G_Copy3 (y/z int, x float) and G_Mul for ctrl5/6 took it 147->~51 insns; still differs: ctrl5/ctrl6 copy loads (original reuses edx/ecx, ours uses eax/ecx/edx up front), hoisted `mov eax,[esi+0x24]`, call-arg lea/push order, ctrl8..ctrl11 fadd operand order; int-copy/volatile barrier variants were worse.
Re-pass 2026-11-01: G_AddRev for ctrl7/ctrl11 fixed their fadd order (51->46 insns); ~13 more variants (plain struct assign, int/block-temp copies, volatile gain/factor, in-order reshuffles) for ctrl5/6 call-result copy interleave were worse; still differs: that copy (original loads x,y then z after stores), hoisted mov eax,[esi+0x24], call-arg lea/push order.

## 0x454d10 `void Car::FUN_00454d10()`

Was: NONMATCHING (843/843 bytes, 49 differing; notes below).
2026-11-18 iter8: volatiles stay. Removing them (any form: plain, inline MulYZ member, float* alias, (float)double temps, &v pointer) lets VC6 keep v.y/v.z on the x87 stack (no fstp/reload as in the original): 830 bytes/514 differing. On top of (i)+(ii) the z*z hunk resisted ~25 more forms (d.z member only, F2_Sq by-value helper, F2_SetZ store helper, SqZ member, CSE of z0*-0.2f, pz/pd aliases): all give fmul [mem] or reload.
2026-11-18 (not kept; merged in iteration 6 and reverted after a byte audit): `static axis` declared AFTER `d.z = d.z * inv` puts the scale between the guard test and its jne like the original (store-placement rule) and keeps the guard load hoisted; with `F2_Copy4(R->r1, d); F2_V* r1 = &R->r1;` (pointer local declared after the helper) the member/home store order is also right: ONE hunk left, but the build is 842 bytes (orig 843) and 231 differing bytes instead of 49, because z*z then compiles to `fmul [mem]` where the original has `fst [d.z]; fld st(0); fmulp st(1),st`. ~25 forms for that square (z*d.z, copy locals, member re-read, doubles, accumulators) failed. Whoever finds the fld st(0)/fmulp form should apply these two changes with it.
867 vs 843 bytes, 512 differing bytes. Separate x/y/z square accumulation recovers the target's x, y, z
component loads and initial square sequence. Remaining differences include the x87 addition/normalization order,
and the first part's y/z position stores; the function static (0x508c60, atexit 0x455060) is in place.
Tried 2026-10-30 night: ~35 variants (sum/normalise order, F2_Copy3 y/z int-copy + x float store, d.z/d.x tail order; 98->49 insns). Still differs: y/z load order and spilled x/y stay in the opposite order at the top (z loaded before y), the x-first normalise form re-enregisters y/z, and the F2_Cross call takes lea edi/push edi instead of an in-place esi add.
Tried 2026-10-31 re-pass: reusing len2 as the sqrt-branch scale k (original keeps it in the len2 slot [ebp-4]) 49->47 insns; ~15 more variants (len2 reuse in the 1/Length branch, sum orders, double len, operand order) no better; x87 order of the normalise/rotate sums and the F2_Cross edi/lea call form still differ.
2026-11-16 r24: plain float local k in the 1/Length branch (len2 reuse there let VC6 cross-jump into the sqrt branch tail; the sqrt branch keeps len2), F2_Rot* R = &q->rot with per-component r1 copy: 34 -> 13 insns, 830 -> 843 bytes. Left: static-guard byte load (mov cl) is scheduled after d.z instead of between the part-B pos adds; r1 pointer spill order.
2026-11-16 r25: `static axis` moved before the d.z scale (guard load now hoisted as in the original), d.z scale no longer volatile: 13 -> 12 insns. ~60 variants (static at 12 other positions, d.z forms, r1/r2 pointer forms) no better; original has the d.z fmul between the guard test and jne.
2026-12-04 rung 9: EXACT (49 -> 0). 1.00 (0x44ef90) is instruction-identical to 1.01, so this was pure source shape. Levers: the second normalise written as plain `d.x *= -0.3f; d.y = 1.0f; d.z *= -0.2f; inv = 1/d.Length(); d *= inv` (VC6 folds y=1 and gives the fst/fld st(0) square) with the static after it; r1 copied by the F2_Copy4 helper before the `r1` pointer local; top square sum as z*z + y*y + x*x (fixes the y/z load order of the 1/Length branch); `v.y *= k` compound volatile scales with a k local in both branches.

## 0x455070 `void Car::LoadDriver(const char* dir)`

2026-11-18 MATCH: path is an LDStd (class derived from std::string, Grow/Eos/AppendOut out of line, raw R() view); the 5 swapped sites use the REAL std::string::assign/append (AssignStd/AppendStd), the first three sites and the AssignC site keep the hand forms; four trailing Bal(1) (2..6 all work) spend the inline budget so _Eos/_Grow stay calls (3736 -> 3651 bytes, 0 differing).
3651 vs 3651 bytes; 10 bytes differ: the operand order of five `lea ebp,[m+len]` / `lea edi,[ptr+len]` pairs in the
hand-expanded std::string::append sites (the original puts the old length in the index register). Everything else
(call sequence, EH states 0..0x12, string literals, scheduling) matches.
Tried 2026-10-30 night: n = len+m / m+len / casts / this->len, copy(len+ptr)/&ptr[len]/temp dst, early len copy in AppendA/AppendB, permute.py -r 20; none changed the lea operand order (the compiler canonicalises the commutative add), so the original source form is still unknown.
Tried 2026-10-31 re-pass: n=m;n+=len / n=len;n+=m (worse, 15), volatile len, local copy of len (much worse), &ptr[len], separate ptr local, permute.py -r 40 (best stayed 10); the lea operand order is still not controllable from source.
Tried 2026-11-16: AppendInl-style forms in AppendA/AppendB (tot local m+len / len+m / len-(0-m), dst local, &ptr[len], early len copy, tot before the 0<m test): all stay at 10 bytes (tot-before-test 50).
Tried 2026-11-16 (class layout): LoadDriverStr base-struct / nested ptr+len struct / union len / alloc sub-struct, local path as std::string subclass or reordered declaration, real std::string::append at the AppendB sites (399 bytes worse, same lea flip): all stay at 10 bytes.
Tried 2026-11-16 (late-def pass): by-value len helper params (2684 bytes worse, size -1), room=npos-len before strlen (463), n=(ptr+len+m)-ptr (50), copy dst ptr+(n-m) (1644, -17 bytes): none flip the lea order; still 10 bytes.
2026-11-18: ~45 compiles, none flips the lea order (still 10 bytes): combined AssignB+AppendA __forceinline member; early/late len or m copies (B/A forms: size -6..-15, len then lives in a register); n/dst through cast reads of len/ptr; real `s += f`, `.append(f, strlen)`, insert/replace/iterator-append at one site (3 of them 70 bytes smaller, 2 same size, order unchanged). Synthetic lab: [m+len]/[ptr+len] appears for a combined real-std::string member only when no destructible object was constructed before it (an extra EH state store ahead of the site gives the normal order); LoadDriver has two ModelFiles alive.
Car::LoadDriver(dir): loads <dir>driver.bmf and co_driver.bmf (driver / co-driver body and head objects and their
pivots), then the optional arm and transmission models.

## 0x453940 `void Car::FUN_00453940(float k)`

// Logic complete (5010 of 5036 bytes; 3310 differing bytes). The trunk and hood angles now match the target's register
// Pass 2026-11-13: insdiff lines 489->229, size 5077->4994 (orig 5036): H_Normalize tail as v[0]*(1/len), (1/len)*v[1], (1/len)*v[2] (indicators match; H_Normalize1 keeps inv local for v[0]); part2020/2024 build the difference as block-local H_V3 dir2 = B - A (result written in place, no copy into a function-scope dir); part2020 A first then A.x -= t before A.z. Still differs: A/B frame offsets (orig A=-0x50, B=-0x40 with 4-byte gap; a pad subclass did not help), sum-chain scheduling (mov/faddp order), hood m[9] = -m[6] reload (fstp;fld;fchs), the first Normalize1 extra fld st(0).
// Re-pass 2026-11-01: sums rewritten in the asm's fadd order (chained temps in H_Normalize/H_Normalize1/lenSq, loc.* dot as z,y,x chain written into loc directly), H_AddPos as fld o; fadd p via a temp, one function-scope H_V3 dir puts the float temps in the original's -0x34 slot (insdiff 362->237 lines); still differs: dir/A/B Vec copy order at the part2020/2024 blocks, normalise tail (fld st(0); fmul mem vs fld mem; fmul st,st(1)), lea/pointer-setup order in H_Cross sites, EH-state init order at 0xd8/0xc8.
// x87 divides; staged a2/b1 and wrapped-phase locals align the wiper arithmetic schedule. Remaining issues include
// the 12-byte frame/rotation-local displacement, three inline normalisations, and offset-add operand order.
// Tried 2026-10-30 night: 336->282 insns via A/B declared B-first and the second dir via a dir2 temp copy (adds the original's extra 12-byte frame slot, but also an extra copy: 5064 vs 5036 bytes); dummy locals, dir-first, loc/d swap, acc/w reorders did nothing; still differs: hole above loc, inlined normalise schedule, x/y order of lenSq.
// 2026-12-05 (math.h f-wrapper sweep): cosf/sinf/sqrtf/powf over 13 sites (all, singles, greedy): best 3298 -> 3297 bytes but insdiff 229 -> 245; not kept.
// 2026-12-08 (rung 3): part2020/2024 normalise via H_NormalizeXZY/ZYX (tail now fmul st,st(1) like the original), A copied and A.x -= t before B (fld hoisted after A.x copy): insdiff 364 -> 355 lines, 3298 -> 3297 bytes, size 4994 -> 5002 (orig 5036). Size gap is frame layout: the original frame is 0x11c (ours 0x110); loc sits at -0x64, w at -0x5c, d at -0x88 (disp32 refs, ~27 bytes) with a 20-byte unreferenced hole; a 16-byte pad subclass for A/loc reproduced A=-0x50/B=-0x40 but not the rest (steering, dropped); function-scope dir for the second block adds a copy (+53 bytes). Hood m[9] fstp;fld;fchs reload still open.
// 2026-12-08 (iteration 85, frame probe): inline-budget probes (1-32 Probe() calls at the start or end) change nothing, so the gap is not expansions. The unwind map (ehmap) puts loc/w/A/B at -0x68/-0x5c/-0x50/-0x40: `w` is a part201c-scope local (not a sibling block that shares A's slot), so the `{ }` around the w block is gone (frame 0x110 -> 0x11c, size 5002 -> 5038, differing 3297 -> 3165); hood `m[9] = s; m[6] = -s` and SetIdentity writing m[4]/m[8] last (original order) reach 5036 bytes / 2680 differing. Still differs: the original loads A.x first and holds `A.x - t` across the A/B copies, loc/w slots swapped (orig loc -0x68, w -0x5c; ours loc -0x5c, w -0x68 after ~20 layouts incl. 16-byte pads on A/B/loc/w and block nesting), hood m[9] = -m[6] reload (fstp;fld;fchs), the first Normalize1 extra fld st(0).
// 2026-12-09 (iteration 97, rung 1, structural): 2680 -> 752 differing bytes at 5036 (dir row stored per element `q->matrix.m[8] = dir2.x` so VC6 reuses esi=&q->matrix like the original, the cast struct copy took its own lea; A.x -= t after the A/B copies and z stores; `(loc.x * gain1) + keep1 * ...` parentheses; driver `angle` declared before `tmp`), then `w` built in place with wb stored in w.z (the original keeps wb in w.z's slot): loc/w frame slots now the original's (-0x68/-0x5c), size 5032 / 3309 positional bytes but unjunked insdiff 144 -> 78 lines (tools/insdiff.py --norm reads 202 -> 402 only because difflib autojunk misaligns the two part2020/2024 blocks). Size gap fully explained: the hood `m[9] = -m[6]` reload (original +8: fchs;fstp;fld;fchs) and the driver normalise `fld st(0)`/`fstp st(0)` inv copy (ours +4). VC6 forwards the m[6] store in every form tried (pointer, accessor At/operator(), chained `-(m[6] = -s)`, double s, inline SetRotX(c, s), even a volatile read). ~216 normalise expression combos (inv local/CSE, *=, param helper, double): none gives v0 `fld v0; fmul st,st(1)` with v1/v2 CSE style. Left: those two, A.x fld hoisting above the copies (original loads A.x right after its copy), H_Cross pointer-store order.
// 2026-12-09 (iteration 116, rung 2b): size gap is only the hood m[9]/m[6] reload (-4 net) and the driver normalise copy; H_Cross is an __asm helper, so its pointer-slot order is fixed by the helper. Tried H_Normalize in place of H_Normalize1 at the driver (insdiff 78 -> 80, worse); volatile-member/call-fence/double levers have no handle here (matrix is a local H_Matrix, shared headers off limits). Typed C++ H_Cross (a1*b2-a2*b1 ... stored x,y,z) tried: size 5438, 4266 differing, insdiff 1644 (the original is inline assembler, cf. X87Cross in include/x87_cross.h, so the helper stays). No gain, source unchanged.
// 2026-12-13 (iteration 136, rung 3b, ~85 compiles): 3309 -> 114 differing bytes at 5036 (size 5032 -> 5036), insdiff --norm 200 -> 71. Natural: the cross product is the shared X87Cross(o, a, b) from x87_cross.h (output first: VC6 evaluates the inline args right to left, so the pointer stores now come b, a, o like the original; H_Cross removed); the normalise squares summed in one expression (fixes the mov/faddp interleave at all three basis sites; the driver now uses H_Normalize, H_Normalize1 removed); trunk/hood write the X rotation rows m[4] = 0, m[5], m[6], m[8] = 0, m[9], m[10] (SetIdentity back to plain order): the m[8] store between m[6] and the hood's `m[9] = -m[6]` stops VC6 forwarding m[6], giving the original fstp/fld/fchs reload; unused `H_V3 dir` dropped. Left: driver normalise v0 is `fld st(0); fmul v0` where the original has `fld v0; fmul st,st(1)` (inv-local forms give v1/v2 the same shape plus fstp st(0); an extra float temp elsewhere also flips it, so it depends on function-wide x87 candidates), and part2020/2024 `A.x -= t` loads A.x after the whole A copy instead of right after A.x's copy (all 90 statement orders swept, implicit/plain copy ctors, accessor X(), operator-=: no gain; a one-use `float ax = A.x - t` before B moves it after A.z only, 49 lines but 5040 bytes).
// 2026-12-13 (iteration 137, rung 3b, ~160 compiles, mostly scripted sweeps): EXACT (114 -> 0 differing bytes at 5036). The --norm diff hid a third difference: all three basis normalisations summed the squares z, y, x (the original x, y, z); every v[i] expression order gives z, y, x or y, z, x, but member access through an H_V3 view gives x, y, z (fakematch). Driver v0: only a `double inv` used for x and narrowed `(float)inv` for y/z gives `fld x; fmul st,st(1)` then dup style (fakematch); float inv locals and (1/len) forms all compile the same. The function is a symbol-count reactor: one more used local of any type (even a copy-propagated pointer alias) flips `steer += V->noise` to `fld steer; fadd st,st(1)`, and further counts flip other x87 orders (non-monotonic: -1/-2 locals fixed it with the old part blocks, but the final source needs the original count). part2020/2024: A and B default-constructed, then member copies, then A.z/B.z, `A.x -= t`: the copy-constructor stores held the A.x load back; member copies in the function body let VC6 hoist it after A.x's copy like the original (natural).

## The string stand-in J_Path2 (a real std::string since iteration 336)

Moved from src/car_animation.cpp on 2026-12-25 (iteration 358).

// Directory copy for the rain loader. Force the normal cleanup inline while retaining
// a real destructor for exception unwinding (matches the folded string dtor at 0x430720).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
inline float H_Ratio(float a, float b)
{
    return a / b;
}
```

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
static __forceinline void H_Cp(Vec3& d, const Vec3& r) { d.x = r.x; d.y = r.y; d.z = r.z; }
// ----
static inline float G_DotV(const Vec3& a, const Vec3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
// ----
static __forceinline void G_Copy(Vec3& d, const Vec3& s) { d.x = s.x; d.y = s.y; d.z = s.z; }
static __forceinline void G_AddRev(Vec3& d, const Vec3& s) { float a = s.x; d.x = a + d.x; d.y = s.y + d.y; d.z = s.z + d.z; }
static inline void G_Mul(Vec3& v, float k) { v.x *= k; v.y *= k; v.z *= k; }
// ----
    v[0] = v[0] * (1.0f / len); v[1] = (1.0f / len) * v[1]; v[2] = (1.0f / len) * v[2];
// ----
    v[0] = v[0] * (1.0f / len); v[1] = (1.0f / len) * v[1]; v[2] = (1.0f / len) * v[2];
// ----
            p->position.x = leftArmAnim->position.x;
            p->position.y = leftArmAnim->position.y;
            p->position.z = leftArmAnim->position.z;
// ----
                p->position.x = transmissionAnim->position.x;
                p->position.y = transmissionAnim->position.y;
                p->position.z = transmissionAnim->position.z;
// ----
            p->position.x = rightArmAnim->position.x;
            p->position.y = rightArmAnim->position.y;
            p->position.z = rightArmAnim->position.z;
// ----
            d.x *= inv;
            d.y *= inv;
            d.z *= inv;
// ----
        d.x *= scale;
        d.y *= scale;
        d.z *= scale;
// ----
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
// ----
        d.x *= inv;
        d.y *= inv;
        d.z *= inv;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        Vec3* r0 = &R->Row(0);
        F2_Cross(r0, &d, &axis);
        R->Row(1) = d;
        F2_Cross(&R->Row(2), r0, &R->Row(1));
// ----
            Sprite* l = dirtMaterials[n];
            (RawVec4&)l->factorColor
```

2026-12-25 (iteration 363): F2_Cross is gone, X87Cross (include/x87_cross.h) is the same assembler block. Previous lines: commit d639a041.

2026-12-28 (iteration 364): UpdateDriverTilt 0x454d10: SquaredLength, `v *= ...`, SetZero and Dot with the matrix rows replace the volatile scales (exact only together: 26 to 531 bytes for parts). UpdateVisuals 0x453940: MatrixRow::Normalize replaces H_Normalize and H_NormalizeDriver, Vec3::Normalize the two sum orders of H_NormalizeXZY and H_NormalizeZYX; together with whole rows and whole assignments of A and B. The replaced lines:

```cpp
// fakematch: 2026-12-25 (iteration 361, untagged until now): Vec3::operator+= with the operands swapped; with += 46 bytes of UpdateSpringPoints differ.
// Unit-length scaling of a three-float vector (inline function in the original).
inline void H_Normalize(float* v)
{
    Vec3& row = *(Vec3*)v;
    row *= 1.0f / row.Length();
}
// The same scaling at the driver basis, where the original multiplies x as `fld x; fmul st,st(1)`.
inline void H_NormalizeDriver(float* v)
{
    // A Vec3 and its Length(), as in H_Normalize: exact with the real precompiled header.
    Vec3* p = (Vec3*)v;
    float len = p->Length();
    // fakematch: a double inv used for x and narrowed for y/z gives the original's x operand order
    double inv = 1.0f / len;
    p->x *= inv;
    p->y *= (float)inv;
    p->z *= (float)inv;
}
// Same scaling with the squares summed x, z, y (part2020) and z, y, x (part2024).
// fakematch: 2026-12-25 (iteration 361, untagged until now): two normalisations that differ only in the order of the sum; with one for both 6 bytes of UpdateVisuals differ, with `dir2 *= 1.0f / dir2.Length()` it is 8 bytes short.
inline void H_NormalizeXZY(float* v)
{
    float s = v[0] * v[0];
    s = v[2] * v[2] + s;
    s = v[1] * v[1] + s;
    float len = (float)sqrt(s);
    v[0] *= 1.0f / len; v[1] *= 1.0f / len; v[2] *= 1.0f / len;
}
inline void H_NormalizeZYX(float* v)
{
    float s = v[2] * v[2];
    s = v[1] * v[1] + s;
    s = v[0] * v[0] + s;
    float len = (float)sqrt(s);
    v[0] *= 1.0f / len; v[1] *= 1.0f / len; v[2] *= 1.0f / len;
}
// Matches: basis rows normalised through an x/y/z view (square order), the driver row through a double inv (x operand order),
// and part2020/2024 build A and B by member copies after default construction, so the A.x load is not held behind
// copy-constructor stores. This function reacts to its local-symbol count: one added or merged local flips the x87
        H_NormalizeDriver(&basis.m[0]);
        H_Normalize(&basis.m[0]);
        H_Normalize(&basis.m[0]);
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            H_NormalizeXZY(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
            A.x = q->position.x;
            A.y = q->position.y;
            A.z = q->position.z;
            B.x = q->position.x;
            B.y = q->position.y;
            B.z = q->position.z;
            H_NormalizeZYX(&dir2.x);
            q->local.m[8] = dir2.x;
            q->local.m[9] = dir2.y;
            q->local.m[10] = dir2.z;
        float wa = loc.x * -0.3f;
        float n = (float)sqrt(w.z * w.z + wa * wa + 1.0f);
        float inv = 1.0f / n;
        w.x = wa * inv;
        w.y = inv;
        w.z = inv * w.z;
        tmp.m[4] = w.x;
        tmp.m[5] = w.y;
        tmp.m[6] = w.z;
// The volatile v.y/v.z scales stay (tagged below); `static axis` is declared after the second normalise.
    float len2 = v.z * v.z + v.y * v.y + v.x * v.x;
        // fakematch: the volatile y/z scales keep v.y/v.z in memory as the original does (without them VC6 keeps
        // them on the x87 stack across the branches).
        float k = 1.0f / v.Length();
        v.x *= k;
        *(volatile float*)&v.y *= k;
        *(volatile float*)&v.z *= k;
        v.x = 0.0f;
        v.z = 0.0f;
        v.y = 0.0f;
        float k = (len - 2.0f) / (len * 12.0f);
        v.x *= k;
        *(volatile float*)&v.y *= k;
        *(volatile float*)&v.z *= k;
    CarBody* b = body;
    { float q = v.y * b->local.m[1]; q = v.z * b->local.m[2] + q; d.x = v.x * b->local.m[0] + q; }
    { float q = v.y * b->local.m[5]; q = v.z * b->local.m[6] + q; d.y = v.x * b->local.m[4] + q; }
    { float q = v.y * b->local.m[9]; q = v.z * b->local.m[10] + q; d.z = v.x * b->local.m[8] + q; }
static inline void SetZero(Vec3& v) { v.x = v.y = v.z = 0; }
    SetZero(driverBodyPosition);
    SetZero(driverHeadPosition);
    SetZero(coDriverBodyPosition);
    SetZero(coDriverHeadPosition);
        drops->SetBounds((CarBodyObject*)parent, (CarBodyObject*)trunkCrash, (CarBodyObject*)hoodCrash);
```

## 2026-12-28 (audit of the replaced tags)

0x452eb0: the four brace blocks round the operands are gone; exact.

## 2026-12-29

0x452eb0: G_AddRev (`+=` with the operands swapped) and the scalings by component are gone: every sum is `+=`, every scaling `*=`, the speed is SquaredLength(), and the offsets of
the two people are added by component as in Car::UpdatePointVelocities (no casts). Exact. What made the plain form fail was one operand order in the driver's sum
(6 bytes), settled by the bonnet's block using `s` again; the boot lid's block needs two locals (one in both 7 bytes, two in both 13). That one line is tagged.

## Notes moved from the source (2027-01-01)

### Car::UpdatePointAccelerations 0x452eb0

```text
A division (from 0.1 up to the 0.5 of the test above). Its reciprocal is not exactly 2.5, so it has
a constant of its own among the literals (0x4e1ae4) beside the 2.5f of the other files (0x4e1eb8).
```

### H_Vec 0x453940

```text
The Vec3 that UpdateVisuals copies from Car::smoothDriverAcceleration, moved as dwords.
fakematch: 2026-12-24 (iteration 341): the copy moves dwords; `Vec3 d(ctrl10);` or a plain float copy leaves
UpdateVisuals at 5024 of 5036 bytes (1597 differ).
2026-12-28 (iteration 364): in plain Vec3 form (`d *= 1.0f / d.Length(); d *= (len - 2.0f) * 0.083333336f;`, Clear(), `loc` declared after d, += for the
positions) the size is 5036 and 4 bytes differ: the y and z terms of d's squared length change places. Shifting the symbol numbers does not move them.
LEAD (2026-12-25, iteration 350): `d` lives in memory in the original (every read is an `fld [ebp-..]`), so something bound its address. Tried on a plain Vec3:
operator*=, operator[], Length(), scale / length / "compress" helpers by reference, pointer and value: 4880..5024 bytes; memcpy 5030; dword stores
through a free helper 5036 with 23 differing. Not found.
```

### Car::UpdateVisuals 0x453940

```text
Moves the visible parts once per frame, k = frame time in seconds: wipers and rain, loose bonnet and boot lid, steering wheel with shake,
rpm and speed needles, the driver's body, head and arms (sway against the acceleration) and the colour of the dirt.
The squared length is one sum, written the same way for all three square roots.
Matches: the basis rows go through MatrixRow::Normalize, and the arms build A and B by whole assignments after default
construction, so the A.x load is not held behind copy-constructor stores. This function reacts to its local-symbol count: one added or merged local flips the x87
operand order of `steer += noise` (and others), so keep the declarations as they are.
History: analysis/history/car_animation.md
```

### Car::UpdateCoDriverTilt 0x454d10

```text
Sway of the co-driver's body and head against the acceleration, as UpdateVisuals does it for the driver.
Whole vector operations; `static axis` is declared after the second normalise.
History: analysis/history/car_animation.md
```

### Car::LoadDriver 0x455070

```text
Car::LoadDriver(dir): loads <dir>driver.bmf and co_driver.bmf (bodies, heads, pivots), then the optional arm and
transmission models.
Exact with std::string. The material list comes from an accessor (one inline site per optional set decides which string
operations are calls), and there is no local for the new part or set: the operand order of the last five appends follows
the numbers of the function's own symbols modulo 2048.
History: analysis/history/car_animation.md
```

## 2027-01-01: fakematch tags looked at again

0x452eb0: 5800 searched forms, none exact. With `driverLoc` as RawVec3 the bytes need two different wordings for the bonnet and the boot lid. 0x453940: the function is
exact without H_Vec and H_AddPos when `driverLoc` and `coDriverLoc` can be added with Vec3::operator+=; then 0x452eb0 is exact with the same wording in both
blocks. As `Vec3` members of Car they change the constructor Car::Car 0x45e480 (116 bytes too long) and 0x461a40 (33 bytes). Written out or with any inline
helper on RawVec3 that was tried at least 32 bytes differ.

## 2027-01-01: plain vectors in UpdateDynamics 0x452eb0 and UpdateVisuals 0x453940

RawVec3 (include/raw_vec3.h, three floats without a constructor) converts to `const Vec3&`. With that both functions are exact in plain
form: `p += driverLoc;` in place of component sums, `Vec3 d(smoothDriverAcceleration);` in place of H_Vec (a copy by dwords), no H_AddPos, no
`goto scaled`, Dot() for the three rows, and the same text for the hood and the trunk lid. Two tags are gone.

The conversion is ours. For it speaks that Car::Car, which was not its purpose, then matches with `so->position = driveLightPos;` and
`m->surfaceId` and needs two setters less; each had been chosen to supply the one inline call that the conversion is. Vec3 members instead of
RawVec3 are ruled out: ~Car would begin with unwind state 0x62 instead of 0x4d.
