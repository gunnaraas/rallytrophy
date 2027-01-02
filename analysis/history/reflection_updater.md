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
