// ChunkList, the reflecting chunks of a car's meshes, and ReflectionUpdater::Update (segment 0x4b9b11 to 0x4ba430).
#include <string>
#include <string.h>
#include <math.h>
#include <stdexcept>
#include "mesh_model.h"
#include "reflection_updater.h"
#include "x87_cross.h"
#include "x87_xform.h"
#include "vec3.h"
#include "vec2.h"

// FUNCTION: RALLYTROPHY 0x4b9b20
ChunkList::~ChunkList() {}

// FUNCTION: RALLYTROPHY 0x4b9b50
// Adds the chunks of `model` whose material has flag 0x100: the reflecting parts (Car adds body, trunk and hood meshes).
void ChunkList::AddFlagged(MeshModel* model)
{
    for (unsigned i = 0; i < model->chunks.size(); i++) {
        if (model->chunks[i]->material->flags & 0x100) items.push_back(model->chunks[i]);
    }
}


// fakematch: 2026-12-25: __forceinline of Dot and SetInverseTranslation: as plain inline Update is 1670 and 1494
// bytes long instead of 1750.
static __forceinline float Dot(const MatrixRow& a, const MatrixRow& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// The translation of the inverse of a rigid transform: minus the position in the frame of m's rows.
static __forceinline void SetInverseTranslation(MatrixRow& out, const SceneTransform& m)
{
    out.x = -Dot(m.position, m.right);
    out.y = -Dot(m.position, m.up);
    out.z = -Dot(m.position, m.forward);
}

// The inverse of a rigid transform.
// It must stay a separate form from the open sums of trace_ray.cpp for the match.
static inline void SetInverse(SceneTransform& out, const SceneTransform& m)
{
    out.SetInverseOf(m);
    SetInverseTranslation(out.position, m);
}

// Scales a row's u and v; u by half as much as v.
static inline void ScaleUV(float* row, float k)
{
    row[0] = row[0] * k * 0.5f;
    row[1] = row[1] * k;
}

// FUNCTION: RALLYTROPHY 0x4b9d30
// Computes the texture coordinates of the environment reflection (not of a shadow) on a body's meshes. The frame looks
// from the camera to `centre`; u and v come from vertex position and normal in that frame, and u also carries the
// camera's heading.
// fakematch: 2026-12-24: q's rows are scaled in place and clip's through ScaleUV, no local holds *it, view is a
// reference. Through ScaleUV for both it isn't exact; 23 of about 6,100 scanned texts of this form are.
// History: analysis/history/shadow_updater.md
// History: analysis/history/reflection_updater.md
void ReflectionUpdater::Update(SceneNode* body, SceneNode* cam, const float* centre, float radius)
{
    SceneTransform invBody, invCam, prod, invProd;
    const SceneTransform& world = body->world;
    SetInverse(invBody, world);
    const SceneTransform& view = cam->world;
    SetInverse(invCam, view);
    prod.Multiply(&world, &invCam);
    SetInverse(invProd, prod);
    prod.position.Clear();

    Vec3 w;
    float x = cam->world.forward.x;
    float z = cam->world.forward.z;
    if (x * x + z * z < 0.001f) {
        x = cam->world.up.x;
        z = cam->world.up.z;
    }
    float len = (float)sqrt(x * x + z * z);
    x /= len;
    z /= len;
    float uOffset = (float)((atan2(z, x) + 3.1415927f) * (1.0 / 3.1415927f));

    X87XformT(&w.x, centre, &body->local.right.x, &body->position.x);
    // The frame of the camera looking at the center: rows right, up, view direction and eye position.
    SceneTransform axes, invAxes, clip, q;
    // fakematch: 2026-12-25: the reference `eye`, as `view` above; with cam->position at the two reads 14 bytes differ.
    const Vec3& eye = cam->position;
    axes.forward = w - eye;
    axes.forward.Normalize();
    axes.up = Vec3(0.0f, 1.0f, 0.0f);
    X87Cross(&axes.right.x, &axes.up.x, &axes.forward.x);
    axes.right.Normalize();
    X87Cross(&axes.up.x, &axes.forward.x, &axes.right.x);
    axes.up.Normalize();
    axes.position = eye;
    SetInverse(invAxes, axes);
    clip.Multiply(&world, &invAxes);

    float k = 0.3f / radius;
    for (int j = 0; j < 16; j++)
        q.m[j] = clip.m[j];
    unsigned i = 0;
    std::vector<ReflectionMesh*>::iterator it = meshes.begin();
    ScaleUV(&clip.m[0], k);
    ScaleUV(&clip.m[4], k);
    ScaleUV(&clip.m[8], k);
    ScaleUV(&clip.m[12], k);
    q.m[0] *= 0.15f;
    q.m[1] *= 0.3f;
    q.m[4] *= 0.15f;
    q.m[5] *= 0.3f;
    q.m[8] *= 0.15f;
    q.m[9] *= 0.3f;
    uOffset += clip.position.x;
    float vOffset = 0.5f - clip.position.y;
    for (; i < (unsigned)meshes.size(); i++, it++) {
        ReflectionVertex* v = (*it)->verts;
        for (int n = (*it)->count; n > 0; n--) {
            Vec2 a(v->position.x * clip.right.x + v->position.y * clip.up.x + v->position.z * clip.forward.x,
                   v->position.x * clip.right.y + v->position.y * clip.up.y + v->position.z * clip.forward.y);
            Vec2 b(v->normal.x * q.right.x + v->normal.y * q.up.x + v->normal.z * q.forward.x,
                   v->normal.x * q.right.y + v->normal.y * q.up.y + v->normal.z * q.forward.y);
            v->u2 = a.x + b.x + uOffset;
            v->v2 = vOffset - a.y - b.y;
            v++;
        }
    }
}
