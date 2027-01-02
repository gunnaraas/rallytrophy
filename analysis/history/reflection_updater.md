# Attempt history: src/reflection_updater.cpp

## Notes moved from the source (2027-01-01)

### ChunkList::AddFlagged, 0x4b9b50

push_back is really an inlined vector::insert(end(), 1, x) with x a reference to the chunk element

### SetInverse

Its own form of the inverse: with the open sums of trace_ray.cpp at least 70 bytes of Update differ.

### ReflectionUpdater::Update, 0x4b9d30

The rows of SceneTransform have an empty constructor and destructor (include/scene_object.h): that changes VC6's symbol
numbers, which order the terms of the sums. One SetInverse for the four matrices, one MatrixRow::Normalize for the three rows.

## 2027-01-01: fakematch tags looked at again

0x4b9d30: 6240 searched forms, none exact. Without the references `view` and `eye` 16 bytes differ (10 and 14 for one of them). SetInverse through
Row().Dot() gives 162 or more in 192 further forms; as a plain inline function the code is 280 bytes too short.

## 2027-01-01: ReflectionUpdater::Update 0x4b9d30, q's rows through ScaleUV

The rows of q are scaled with the same helper as those of clip; that was not exact with the heading read as `cam->world.forward.x` / `.up.x` and with Vec2
constructors in the vertex loop. With `cam->world.Row(2).x` / `Row(1).x` and the two Vec2 set by component it is. The references `view` and `eye` stay tagged:
about 33,000 texts without `eye` were compiled (accessors, orders of statements and declarations, nine shapes of the SetInverse helpers). The best differ
in 2 bytes at 0x77: `fld position.x; fmul up.x` of the first SetInverse has its operands the other way round.

## 2027-01-01: ReflectionUpdater::Update 0x4b9d30, `view` and `eye` gone

Without the two references 10 bytes differ (8 without `eye`, 4 without `view`), all of them operand orders of the products with cam->position in the two
SetInverse sums. That order follows the numbers VC6 gives to the function's named locals, and each reference is one number. Any two other locals restore it:
each of six ordinary ones (the mesh of the loop, its count, the squared length, the angle of atan2, pi, the scale 0.3) stands in for one reference, and two of them
for both. Kept: `mesh`, read twice in the loop, and `scale`, the 0.3 of k and of the three ScaleUV calls. The bytes do not tell which two the original had; they
were picked because each replaces a repeated expression. In 4,480 forms with SetInverse through Vec3::Dot or the functions of dot_product.h none is exact (71 bytes at best).

## 0x4b9d30 `ReflectionUpdater::Update`: compared with the 1.00 build

2027-01-02: The 1.00 source adds the position of clip inside the vertex loop: `a.x = ... + clip.position.x`, `a.y = ... + clip.position.y`, `v->v2 = 0.5f - a.y - b.y`. It leaves 5 lines of sum order; without `scale` 16, without `mesh` 7, without both 24.

## 2027-01-02 (Update 0x4b9d30, nothing replaced)

With Dot as a __forceinline member of MatrixRow and a plain member `SetInverse` of SceneTransform (SetInverseOf, then `position.x = -m.right.Dot(m.position)` and so on)
nothing else has to be forced: 12 bytes off with `scale`, `mesh` and `world` named, 6 bytes with any one of the three gone, 17 without both `scale` and `mesh`. What is
left is the operand order of the x and y products of invCam. 682 combinations with the spellings of the rows, the loop, the offsets and the axes: none exact, 6 bytes at best.

## ReflectionUpdater::Update 0x4b9d30, 2027-01-02 (tags stay)

`q = clip;` (the block assignment of SceneTransform) in place of the loop over q.m, with the angle of atan2 in a local: 1 byte off. About 2,500 forms, none exact without
`scale` or `mesh`.

## 2027-01-02: Update 0x4b9d30 with one SetInverse for a rigid transform (nothing replaced)

SetInverse as in trace_ray.cpp and car_debris.cpp (SetInverseOf, then three negated dot products of the rows), 180 wordings with 8 mixes of `q = clip`, `scale` and `mesh`: 22 lines at best.
