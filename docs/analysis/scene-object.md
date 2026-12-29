# Scene nodes

How the parts of a scene hang together, how their positions and bounds are worked out, and how a frame finds what is in view.
Code: [scene_object.h](../../include/scene_object.h), [scene_object.cpp](../../src/scene_object.cpp), [draw_context.cpp](../../src/draw_context.cpp).
The passes of a frame and the draw queue are in [render-device.md](../behaviour/render-device.md), the cameras of the car in [cameras.md](../behaviour/cameras.md).

## SceneNode

Models, lights, cameras, wheels and the effects of the cars derive from `SceneNode` (0x124 bytes). The rain and snow of the stage (`WeatherEffect`) and the sun (`Sky`) do not.

| `type` | Class |
|---|---|
| 1 | model object |
| 2 | light ([light.cpp](../../src/light.cpp)) |
| 3 | camera ([view_object.cpp](../../src/view_object.cpp)) |
| 4 | `DrawContext`, the list of roots itself |
| 5 | city light ([city_light.cpp](../../src/city_light.cpp)) |
| 0 | the rest: wheels, effects, tyre marks |

| `flags` | Meaning |
|---|---|
| 1 | hidden |
| 2 | not drawn; for a model that is not baked its children are skipped too |
| 4 | baked: the vertices are already in world coordinates (`SetBaked`) |
| 0x10 | turned to the camera: takes the axes `Camera::basis`; the parent is not applied |
| 0x20 | on the stage: is not attached to a block of the track |

For a baked model (type 1) `CullViews` does not look at flags 1 and 2.

**Tree.** `AttachTo` first takes the node out of its old parent and then adds it behind the last child; a null parent does nothing. `Detach` keeps the children. The destructor neither takes the node
out of its parent nor deletes the children. `CopyFrom` copies name, type, flags, light mask, stamp, position, matrices and `ownBounds`, but not the links and not `treeBounds`.

**World matrices.** `UpdateWorldTransforms` walks the tree without recursion, with a stack of 128 ancestors that is not checked. The world matrix is the local matrix with `position` in the last row, times
the world matrix of the parent. Baked nodes are passed over, but their children are not. The walk has an error at the end of a branch, see [quirks.md](../behaviour/quirks.md).

**Bounds.** A `SceneBounds` holds a box, its centre, a radius round the centre and a radius round the origin of the node. In its flags the value 1 says that the sphere is known, 2 that the box is.
`ownBounds` is the node alone, `treeBounds` includes the children (`UpdateBounds`). A child without children of its own is not worked out again: it counts with the `treeBounds` it has.

## Lights of a node

`SceneNode::LightMask` returns one bit for each light in the list of the `DrawContext`. A light counts only if its `lightMask` and that of the node have a common bit. Then:

- kind 1 (directional) always counts;
- kind 2 (spot), and for a node that is not baked also kind 0, counts if the distance is below `range + radius` and the node is inside its cone: `u² + v² <= w² * 0.33333334`, with u, v and w along the axes of the light, u and v made smaller and
  w made larger by the radius. Without the radius that is a cone of 30 degrees to each side of the axis. If the light is inside the sphere of the node, the cone is not tested.

The sphere is the centre and radius of `ownBounds` for a baked node, otherwise the world position and the radius round the origin.

## Culling

`DrawContext::CullViews` raises `g_drawStamp` and walks the trees of all roots. What passes the frustum goes into one of three lists and gets the new stamp:

- `solids`: baked models. If the node has children, `treeBounds` is tested first; when it fails, the whole branch is skipped.
- `normals`: other models and all other types. For a model that is not baked, the children are tested even if the parent fails.
- `lights`: lights, tested with an extra margin of 25.

Cameras and `DrawContext` nodes are never listed. `SceneNode::IsCurrent` compares the stamp: "was this node seen in the last culling?" The mirror and the main picture cull separately, so the
answer belongs to whichever came last. `StampVisible` marks the three lists again.

`DrawViews` sets ambient light, fog and lights, draws `solids`, then `normals`, and flushes the queue of transparent parts.

## Camera

`Camera` starts with near plane 1, far plane 1000 and an opening angle of pi/2. It also keeps the matrix and position of the frame before and the frame time; the sparks use them for their streaks. `UpdateBasis` makes the horizontal axes for objects that face the camera: forward without its y part, up = (0, 1, 0), right = up x forward.
They are not normalised.
