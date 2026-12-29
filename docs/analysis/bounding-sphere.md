# Bounding spheres

`SceneSphere` ([scene_object.h](../../include/scene_object.h), [scene_sphere.cpp](../../src/scene_sphere.cpp)) computes a small sphere around a set of points. The renderer uses the spheres of meshes and nodes to leave out what is not visible ([view_frustum.cpp](../../src/view_frustum.cpp)).

## Use

    sphere.ResetPoints();
    sphere.AppendVertices(vertices, count, 0);      // for each group of vertices
    sphere.Build();

The list holds pointers to the points, not copies. There is **one list for the whole program**, so only one sphere can be collected at a time.

| Function | Sphere of |
|---|---|
| [MeshModel::ComputeBoundsAndSphere](../../src/mesh_model.cpp) | all vertices of a mesh |
| [SceneNode::UpdateBounds](../../src/scene_object.cpp) | a plain node with children. It collects only from children that have children themselves |

[ModelObject::UpdateBounds](../../src/model_triangle_cache.cpp) does not use this: its sphere has the centre and half the diagonal of the box around the object and its children.

## Build

No points: centre and radius 0. One point: that point, radius 0. Otherwise `BuildFromPoints`:

1. Fallback: the centre of the box around the points, and the greatest distance of a point from it.
2. Shuffle the list with `rand()`. Start with the sphere of the first point. Go through the list; when a point lies outside, build a new sphere that has this point on its surface and contains all
   points before it. This is done in the same way with two and three fixed points (`SphereBoundary1`, `2`, `3`), and a fourth gives the sphere through four points (`SetQuad`).
3. Take the result if its radius is not greater than that of the fallback. Otherwise shuffle and try again, five attempts in all. After that take the fallback.

If the points of a triangle or tetrahedron are nearly on one line or plane (determinant at most 1e-6), `SetTriple` and `SetQuad` leave the sphere unchanged.

The calls of `rand()` belong to the common sequence of the game ([determinism.md](../behaviour/determinism.md)).
