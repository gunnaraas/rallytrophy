# Vec3 and ScenePoint: one class (iteration 223, 2026-12-15)

Status: not landed. The merge is byte-neutral for every function except six symbol-count tie functions; the
plan, the measurements and the probe are below. Probe patch (applies with `patch -p1` to the iteration-222 tree):
`analysis/leads/vec3_scenepoint_223.patch.probe`.

## Facts

| | Vec3 | ScenePoint |
|---|---|---|
| definition | `class Vec3`, include/unk_481390.h:352 | `struct ScenePoint`, include/scene_object.h:4 |
| layout | float x, y, z (12 bytes) | float x, y, z (12 bytes) |
| ctor / dtor | `Vec3() {}`, 3-float ctor, `~Vec3() {}` | same |
| copy ctor | user-written, `x = o.x; y = o.y; z = o.z;` | identical text |
| operator= | implicit | user-written field-wise copy |
| inline extras | Length, SquaredLength, X / Y / Z, +=, -= | SquaredLength, +=, -=, operator[] |
| 0x419f00 operator+ | declared (phantom) | defined, src/unk_419f00.cpp:90 |
| 0x414330 operator- | declared (phantom) | defined, src/unk_414330.cpp:33 |
| 0x40b0c0 operator*(float) | declared (phantom) | defined, src/unk_40b0c0.cpp:26 |
| 0x4203b0 unary operator- | defined, src/unk_41b9e0.cpp:1612 | - |
| 0x4203e0 CrossProduct, 0x420430 float * Vec3 | free functions on Vec3 (src/unk_41b9e0.cpp) | - |
| 0x4b5850 operator*(RotMatrix) | declared (phantom: defined as PtRot::Rot, asm-kept) | - |

- phantoms.py lists Vec3::operator+ / - / * (lines 345-348 of analysis/phantom-findings.txt) as declared on Vec3 but
  defined on ScenePoint at the same addresses: the users of both names call the same three out-of-line operators.
- EH: both have the empty inline destructor (one unwind state per local / member). The original's funclets for
  Vec3 locals (Car::EmitEffects 0x469a20) and for ScenePoint members (CarBody ctor 0x41bab0) both jump to the one
  folded `ret` (DebugLogStub), so the unwind data cannot tell two classes apart; it agrees with one.
- Copy: the two copy constructors are the same text. H_Vec's int-cast copy in Car::UpdateVisuals 0x453940 is a
  stand-in, not a third class form: the implicit copy gives 5032 bytes (lea-based copy), ScenePoint's 5024
  (iteration 222), the original 5036.

## Probe (typedef)

include/vec3.h holds `class Vec3` = old Vec3 + ScenePoint's user-written operator= + operator[]; scene_object.h has
`typedef Vec3 ScenePoint;` (old struct in `#if 0`), unk_481390.h includes vec3.h (old class in `#if 0`). SYMBOL lines
of 0x419f00 / 0x414330 / 0x40b0c0 get dated successors (`??HVec3@@QBE?AV0@ABV0@@Z`, `??GVec3@@QBE?AV0@ABV0@@Z`,
`??DVec3@@QBE?AV0@M@Z`); the four alternatename pragmas that named ScenePoint's symbols name Vec3's.

- Full run: MATCH 1964 / DIFF 60 / COMPILE FAILED 4. The four failures are the Vec3/ScenePoint overload bridges,
  which become duplicate definitions: Scale (src/unk_41b9e0.cpp:1481), Set x3 (src/unk_472c90.cpp:229-236), SetV and
  CopyXZ (src/unk_49b8e0.cpp:16, 761), Pod3::operator+=(const ScenePoint&) (src/unk_4b3470.cpp:24). With the
  duplicates in `#if 0` the four files are 54 MATCH / 11 NONMATCHING, as before.
- The other DIFFs are six tie functions only (register-load order, 4-6 bytes, or the known large flips):
  FUN_004a2440 (winmain.cpp, 1973), LoadConfig 0x411600 (6), SaveGame::LoadSlot 0x44d6a0 (2059 vs 2053),
  SnowFall 0x474c50 (4), ModelObject::CheckTriangles 0x4a7920 (model_triangle_cache.cpp, 4), Car::SunFactor 0x45dac0
  (unk_45dac0.cpp, 4). Every other function, including every Vec3 user now going through the user-written
  operator=, is byte-identical.
- operator= is evidenced: with an implicit operator= in the merged class ModelObject::UpdateBoundsFromMesh 0x4a6dc0
  (121 vs 140), the ModelObject ctor 0x4a6ac0 (469 vs 488) and SetBaked 0x4a75a0 (871 vs 887) break. So the original
  class has ScenePoint's field-wise operator=; Vec3 users do not care. (With the implicit operator= SunFactor and
  CheckTriangles are exact, the four reactors are not.)

## Residue measurements (k file-top typedefs on the probe, single-file compiles)

- SnowFall 0x474c50: exact for k = 5..24 and 33..56 (k = 0..63 scanned).
- LoadConfig 0x411600, k in SnowFall's set: 5, 8, 9, 10, 14, 15, 18, 22, 24, 43, 46, 48, 50.
- SaveGame::LoadSlot 0x44d6a0 (those 13 and 0): 8, 9, 10, 14, 15, 18, 22, 24, 43, 46, 48, 50.
- FUN_004a2440 (those 13): 14, 15, 18, 22, 24, 43, 48, 50.
- SunFactor 0x45dac0 and CheckTriangles 0x4a7920: none of the 13. So no single shift in a shared header restores
  all six; the four reactors share c in {14, 15, 18, 22, 24, 43, 48, 50}, the other two TUs need their own settling.
- Adding the two real free declarations `Vec3 operator*(float k, const Vec3& v)` (0x420430, now declared in four
  headers) and `CrossProduct` (0x4203e0, cross_product.h) to vec3.h: SnowFall and LoadSlot exact, LoadConfig,
  FUN_004a2440, SunFactor, CheckTriangles DIFF (shift about 6-7).

## Plan

1. Land the probe (vec3.h, typedef, SYMBOL successors, pragmas, the four duplicate bridges in `#if 0`).
2. Settle the four reactors with a shift c in {14, 15, 18, 22, 24, 43, 48, 50} from real Vec3 declarations in
   vec3.h: the free operator*(float, Vec3) and CrossProduct (one home instead of five; ~6-7), a real member for the
   phantom operator*(RotMatrix) (0x4b5850 is PtRot::Rot(const SceneTransform*): make it Vec3's, PtRot retired), the
   segment-closest-point FUN_004b3dd0 (Vec3 pointers, declared in src/unk_49b8e0.cpp). Measure the four after each
   addition; tag the chosen set `// fakematch:` (members real, set steered by the residue).
3. Settle unk_45dac0.cpp and model_triangle_cache.cpp each on its own (k-scan per file on top of step 2's c, then
   real local declarations: unk_45dac0.cpp declares PointInTriangle / BarycentricWeights itself; the triangle cache
   has its own views), tagged.
4. Then the cast conversions that the single type makes identities: AsVec3 (src/unk_49b8e0.cpp, src/unk_464ab0.cpp),
   SP() (src/unk_472c90.cpp), `(Vec3*)&` / `(ScenePoint*)&` casts, W4_Vec3 (src/unk_45ad10.cpp), H_Vec
   (unk_452b20.cpp, still needs the dword copy: stand-in), CarBody::vel users (`Vec3 v(body->vel)` for
   UpdateSpringPoints / G_Body, iteration 222). Each conversion is a per-file single compile; identity casts are
   byte-neutral but change the inline/symbol counts only if helpers are removed.
5. Rename ScenePoint -> Vec3 in code later (comment lines unchanged), one header per round.

## Iteration 224 measurements (2026-12-15)

- Landed (analysis/NOTES.md, "Iteration 224 (Vec3 = ScenePoint)"). Groups: A = TUs without unk_45e480.h / unk_46c2c0.h
  (LoadConfig, SnowFall), B = TUs with them (FUN_004a2440, LoadSlot, SunFactor). A declaration moved into vec3.h from a header
  B already includes shifts only A (net 0 in B, position does not matter).
- Shifts relative to the probe: k*v + CrossProduct in vec3.h = A +6, B 0 (SnowFall exact, LoadConfig not). AsVec3 removal from
  model_triangle_cache.h: B -4 (LoadSlot exact, FUN_004a2440 not). FUN_004b3dd0 in vec3.h: +5 everywhere. inline
  `operator*=(float)` member: +4 (or 3). FUN_004a2440 DIFF at probe-relative 0-5, 7-11, 46, 60;
  exact at 15 and 17 (k-scan, assuming AsVec3 = 4) besides the iteration-223 set.
  LoadSlot DIFF at 0, 1, 4, 5. PtRot retirement (all TUs, ~-17..-20): B exact, A needs +3 more = the k*v move. SunFactor:
  file-top typedefs k = 1..5 DIFF on the final header state; settled by a field-wise hit copy (tagged). CheckTriangles: exact
  with the plain loop (the old fakematch now gives the other order).
