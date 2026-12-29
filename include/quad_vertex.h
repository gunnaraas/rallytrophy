// One vertex of a drop's or flake's quad: white, without a normal, the second texture's coordinates zero.
// The normal is set through Vec3::Set, which gives the loops over the vertices one induction pointer per field.
#ifndef QUAD_VERTEX_H
#define QUAD_VERTEX_H
#include "scene_object.h"

inline void SetQuadVertex(SceneVertex* vertex, float u, float v)
{
    vertex->color = 0xffffffff;
    vertex->normal.Set(0, 0, 0);
    vertex->u = u;
    vertex->v = v;
    vertex->u2 = 0;
    vertex->v2 = 0;
}

#endif
