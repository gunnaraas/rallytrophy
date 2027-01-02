# Attempt history: src/model_triangle_cache.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4a8350 `void Texture::Upload(RenderDevice* device)`

Was: NONMATCHING, 308 vs 309 bytes: same control flow and calls; the register assignment is rotated (original keeps the device
factory in ebp, the image in ebx, the flags in edi; ebp-based [ebp+0] costs the extra byte). Declaration order
permutations make no difference. 2026-12-03: ~30 variants (late textures, direct device->textures, copies, order) 83 -> 79 bytes best.
2026-12-03 (rung 2): ~40 more variants, all 79 or worse at 308 bytes: textures/source/flags declaration order and
deferred assignment, const/register qualifiers, reading width/height from locals or image, textures after Load
(gives 309 bytes but 189 diff: textures then lives in ebx via [edi+N]), direct device->textures. Allocation is by
weight, not order: built ranks textures>image>flags, original image>flags>textures.
2026-12-05 (rung 10): exact. The x-shift loop halves a fresh copy `int w = width` (like `int h` below) instead of
consuming `width` itself; that one extra variable gives VC6 the original's register ranking.

## 0x4a7b80 `void ModelObject::TintVertices(const float* rgb)`

History: built 361 vs 371 bytes with ClampByte returning early; a `green` byte-pointer walk and a
result-local ClampByte reached 371/17 differing (the colour pointer add sat before the count test).
2026-12-04 (agent, rung 3): plain `vertex->red/green/blue` fields with the result-local ClampByte, reads and
stores both in red, green, blue order, matched exactly; other read/store orders gave 49-104 differing bytes.
Scales the vertex colour of every opaque chunk by (r, g, b).

## 0x4a7920 `int ModelObject::CheckTriangles()`

Was: 4 bytes differ: after the vertex loop the original reloads the mesh counter after the mesh pointer (mov order).
Tried (no change, 4 bytes): ++j, j+=1, while forms, int j, size() cached, chunk pointer local (worse), operand
orders, loop-var declaration placement, split index loads.
2026-12-03: also no change (4 bytes): reversed j test, !=, MeshChunkVec& local, size() hoisted, j declared at
function/mesh scope, i declared outside, const count, bool ok/good, index load orders, return via temp.
2026-12-04 (rung 5, ~50 compiles + ~95 permuter rounds, all still 4 bytes): chunk/MeshChunk& locals, triangle count first,
index-array walk, size() hoisted, ok/count order, i/j/mesh declared outside, const mesh, MeshModel*, unsigned count,
forceinline triangle helper (425 bytes, wrong). The edi/edx/ecx reload order at the j-loop back-edge never moved.
2026-12-04 (rung 6, 60 more compiles): MeshChunkVec&/*/MeshModel& locals, begin/end and iterator walks, size > j, int/unsigned j,
++j/j+=1, t-loop forms, unsigned/split a,b,c, Vec3 by value, while/hoisted i, per-triangle forceinline helper (190 bytes, wrong): all 4 bytes or worse.
Returns 0 when any triangle repeats a vertex index or has a zero-length edge.
2026-12-04 (loop, after the SnowFall helper lever): the triangle loop or the whole chunk loop as an inline/__forceinline helper is not inlined (133 / 69 bytes, a call), so the helper lever does not apply here.
2026-12-04 (rung 10): exact. The back-edge reload order (mesh before j) needs the mesh assignment INSIDE j's
initialiser tree: `j = (mesh = At(i), 0)` or `j = First(mesh = At(i))` with an inline First returning 0 both match;
`mesh = At(i), j = 0`, j declared/assigned first, At/size/chunk accessors, a cursor struct: 4 bytes or worse (30 compiles).

## 0x4a8710 `void Sprite::InitDefaults()`

Was: 216 vs 219 bytes, 4 instructions differ: same stores in the same order; the original loads the constant 1
before the three zero stores and keeps 3 as two immediates, VC6 puts it in edx. reorder.py found no better order.
2026-12-03: ~16 more forms (int/const locals for 1, chained stores, 3 as 2+1 / unk18+1, volatile) all stay 216.
2026-12-03 (size-gap agent): VC6 schedules the stores, so source order is not output order; moving `unk28 = 3; unk30 = 3;`
up to between unk70[2] and unk70[3] keeps them immediates and closes the size (216 -> 219, 142 -> 50 differing). ~120 order variants;
a random-move hill climb reached 30 differing but only with a scrambled, unreadable order (not kept). Left: edx=1 load hoisted to the top.
2026-12-04 (rung 10): exact. The members are written in plain address order (0x18..0x34 are four value/1 pairs) and
each colour goes through an inline four-float setter; with the setter VC6 itself hoists the 1 stores and keeps 3 immediate.

## 0x4a8ae0 `LoadingScreen::LoadingScreen(RenderDevice* screen, const char* image, int alphaTextures, int shrinkT`

Was: NONMATCHING, 195 vs 197 bytes: same stores in the same order; the original keeps both integer arguments in ebx and
loads the constant 1.0f before the first float store, VC6 allocates edx/ecx here. The EH map (2 states: tint dtor)
is already matched. 2026-12-03: ~12 forms (one/zero/arg/screen locals, store order swaps) all stay 195.
2026-12-04 (loop): ~45 more compiles (screen/image/shrink/width locals, float y temp, chained zero/tint stores, tint
stores before corner[1].y, alphaTextures early): all 195; only `alpha = scale = 1.0f` lowers diff (132 -> 128).
2026-12-05 (rung 10): exact. The 1.00 build (0x4a4e50, three arguments) was the witness: the tint goes through the
file's SetColor setter FIRST (the 1.0 constant takes edx before the zeros take ecx), the zero stores come before the
argument stores (an int argument then needs ebx), and the screen size is read into float locals at the top, with
both corners written last. The 1.01 edit added `shrinkToDevice` (0x40) before alpha; alphaTextures moved to 0x44.

## 0x4a8cc0 `void LoadingScreen::Load(const char* imageName)`

2026-12-06 (rung 10): exact. The 1.00 listing and ours agreed on the prologue, so the source shape was the issue: there are NO
imageWidth/imageHeight locals (image->width / image->height are read directly, VC6 CSEs them itself and keeps image in
a stack slot); a shrink block that declares maxWidth, width, maxHeight, height in that order; `int x = 0` first in the
row loop; the cursors advance by the clamped sizes (`x += columnWidth`, `y += rowHeight` at the end of the body, tileEnd
as `(float)(x + columnWidth)`), which stops VC6 carrying (float)x across iterations; the Sprite colours go through the
file's SetColor; and the sprite fields are written as `tiles[index].field` (no `Sprite*` local), which makes VC6 bias
the induction pointer by 0x68 like the original.
Old history:
Was: NONMATCHING
Readable port: splits the image into a grid of device-sized textures, one tile Sprite plus start/end/uv
fractions per tile. Control flow, allocations and calls follow the original; the register allocation, the
EH state numbering of the four array allocations and the loop strength reduction differ.
History 2026-12-04: init-then-if for textureFlags 1456 -> 1462 bytes (orig 1468), 1202 -> 1194 differing (VC6 still emits sbb, the
original branches). No effect: if/else, |=, alias locals, loop forms, divide/array reorders, hoisted device, declaration order.

## 0x4a6ac0 `ModelObject::ModelObject(ModelObject* source, const MeshMaterial* material, float size)`

Was: same size; the register assignment differs (glow mesh in ebp/edi swapped with the vertex pointer).
2026-12-03 (rung 3): the inflate loop counter must be `unsigned` (original: unsigned compare, count reloaded
each pass, no countdown); ~35 variants (decl order, helper, aliases, loop forms, permute) left glow/vertex
registers swapped, 104 bytes.
2026-12-05 (rung 10): exact. The append is an inline push_back (end() read inside the helper: the original loads
end, then &chunk, then `this`), which also gives glow edi and the vertex ebp; the counter is a signed int (jl; the
rung 3 "unsigned" reading was wrong) stepped as `u++, vertex++` in the for header (inc before add).
SYMBOL: ??0ModelObject@@QAE@PAV0@PBUMeshMaterial@@M@Z
Glow object: a copy of the source's first mesh in which the chunk drawn with `material` is
pushed out along its vertex normals by `size`.

## 0x4a73d0 `void ModelObject::Draw(RenderDevice* device, Camera* camera)`

2026-12-04: exact. The EH frame (two ScenePoint temps, one per branch) only appears if FindByRadiusSquared is not
yet defined in this unit (VC6 /GX treats an earlier-defined function that cannot throw as nothrow), so its
definition sits at the end of the file. Named block-local ScenePoints (not unnamed temps, not one function-scope
variable), begin() before end(), and the lightState store before the transformOwner store fix the rest.
Draws the mesh whose radius band contains the camera distance (squared), through the device.

## 0x4a75a0 `void ModelObject::SetBaked(int baked)`

2026-12-06 (rung 10): exact. The point * matrix + translation block is the inline-asm X87XformT helper (include/x87_xform.h,
forced ebp frame), written into ONE shared ScenePoint temp for both transforms; `if (baked) {...} else flags &= ~4;` with
the Slot2 arm first; boundsA.a/.b copied from boundsA.c (re-read), separate count/count2 locals. Declared last in the file:
an __asm function placed before MeshList::Copy changes Copy's code.
Old history:
Was: Readable port of the baking path. The original expands an inline x87 helper (point * 3x3 matrix +
translation, two copies) that forces an ebp frame and a hand-scheduled fld/fmul sequence; plain C++
compiles to a different instruction order and frame. Call sequence, branches and stores follow the
original.
Bakes the object's local transform into its meshes (or clears the baked flag).

## Retired fakematch tags

Moved from the source on 2026-12-25 (iteration 358).

```
0x4a7170 ModelObject::Draw:
// fakematch: 2026-12-24 two things follow the original's code, not a visible reason: the depth is summed x, z, y (it numbers offset.z before
// offset.y and so gives the operand order of both sums), and the second loop copies *it for the queue after the light store (scheduler tie).
2026-12-25 (iteration 358): a free Dot helper is right in the first loop only, whatever the order of its terms; the member Vec3::Dot in both.

0x4a7920 ModelObject::CheckTriangles (retired since iteration 224):
#if 0
        MeshNode* mesh;
        // fakematch: fetching the mesh inside j's initialiser gives the original's reload order after the triangle loop
        for (unsigned j = (mesh = meshes.At(i), 0); j < mesh->chunks.size(); j++) {
#endif
```

## ModelObject::UpdateBounds 0x4a6e50, ModelObject::Draw 0x4a7170 (2026-12-28, tags kept)

- UpdateBounds: `treeBounds.flags |= 3` differs only in the address (6 lines); a helper with a `SceneBounds&` for the flags 74 lines, for the
  whole sphere block 87.
- Draw: all 24 orders of the four statements in both loops at once; the best two leave 2 lines, each exact in one of the loops.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4a7920: "indices: %i %i %i", "locations: %f %f %f   %f %f %f   %f %f %f"

CheckTriangles 0x4a7920: the third argument p0.x is the original's own slip. UpdateBounds 0x4a6e50 has none: 1.00 logs "%s: has no ha box" and "%s: not static sub mesh" with
child->name.c_str(). With both 620 bytes instead of 642, 520 differ: `treeBounds = ownBounds` gets 1304 / 8 = 163 nodes and its third Vec3 needs 171, that is 684 nodes in the
function instead of 652. Tried: no reference, `*=`, SetSphere, no block, a square root by hand (638 bytes, 119 differ), `+=` by component (618, 124),
half by component (650, 142), braces and `!= 0` everywhere (676 nodes). A dummy call with 40 more arguments is exact, so only the size is missing.

## Notes moved from the source (2027-01-01)

### ModelObject::ModelObject (glow) 

```
// The append is an inline push_back; the loop counter is a signed int stepped `u++, vertex++` in the for header.
```

### ModelObject::UpdateBounds

```
// The inliner's budget (2 x the body's nodes, shared by the call sites left) decides the form: the third Vec3 copy of `treeBounds = ownBounds` stays
// inline only without SetSphere, and the last scaling is written by component because a second `*=` would be one site too many.
// The 1.00 build logs "%s: has no ha box" and "%s: not static sub mesh" (child->name.c_str()) in the else branches of the two flag tests. With both
// 520 bytes differ: the c_str calls are two more sites, and the copy of the bounds then gets 163 nodes, where its third Vec3 needs 171.
```

### ModelObject::SetBaked 0x4a75a0

```
// X87XformT (inline asm, forced ebp frame) writes into ONE shared Vec3 temp.
```

### ModelObject::CheckTriangles

```
        // The plain mesh fetch is exact; the reload order is a symbol-count tie
        // (`for (unsigned j = (mesh = meshes.At(i), 0); ...)` gives the other order).
```

## 2027-01-01 (tools/search.py, nothing replaced)

UpdateBounds 0x4a6e50: 5,960 generated forms, none exact (score 65). Draw 0x4a7170: 760 forms; the 8 exact ones all copy *it a second time.

## 2027-01-02 (UpdateBounds 0x4a6e50 and Draw 0x4a7170, nothing replaced)

UpdateBounds: 3,168 forms. Those without the reference, inline functions that take the bounds included, differ in at least 11 instructions (6 bytes longer): they address the
flags byte from `this`. The original addresses it from the bounds and the center from `this`.

Draw: 144 forms of the second loop (statement order, place of the copy, `(*it)->`, a pointer or a reference to it). Exact only with the copy between the
light store and the owner store.

## 2027-01-02 (UpdateBounds 0x4a6e50, an inline flag setter)

`treeBounds.Enable(3)`, an inline member `flags |= f` of SceneBounds, addresses the flags byte as the original does, but it is one more inline site: the third Vec3 copy of `treeBounds = ownBounds` is then
a call unless the function has at least 651 nodes, and it has 593. With the square root written out the copy is inline and 5 lines differ (4 bytes shorter: the root is not stored through the
inline function's result). About 1,350 forms with the setter (loops, comparisons, scaling, the two logs, other bodies of SceneBounds::operator=): none exact.

## ModelObject::UpdateBounds 0x4a6e50, 2027-01-02: one tag left, for the block of `half`

Exact with whole vectors and `Enable(3)` since SceneBounds has Point3 members (history/headers.md). Was: a reference `bounds` to treeBounds for the flag store, and the last scaling by component.
The two log calls and the nested flag tests are those of the 1.00 build. `half` needs its own block (581 bytes without); SetSphere gives other code.
