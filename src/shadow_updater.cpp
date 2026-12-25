// ChunkList (0x4b9b20/0x4b9b50). 2026-12-14 (iteration 173): split from unk_4b8b10.cpp: after pair 0x4b9af0, same segment 0x4b9b11..0x4ba430 (pair 0x4ba410) as unk_4b9d30.cpp (not merged: no shared state shown).
// Formerly src/unk_4b9d30.cpp.
#include <string>
#include <string.h>
#include <math.h>
#include <stdexcept>
#include "mesh_model.h"
#include "shadow_updater.h"
#include "x87_cross.h"
#include "x87_xform.h"
#include "vec3.h"
#include "vec2.h"

// 2026-12-24 (iteration 336): ChunkVec / ChunkInsert were the std::vector::push_back. Previous lines: commit f36ec135.

// FUNCTION: RALLYTROPHY 0x4b9b20
// original: FUN_004b9b20
ChunkList::~ChunkList() {}

// FUNCTION: RALLYTROPHY 0x4b9b50
// push_back is really an inlined vector::insert(end(), 1, x) with x a reference to the chunk element (see StageInsert in unk_40c280.cpp)
// original: FUN_004b9b50
void ChunkList::AddFlagged(MeshModel* model)
{
    for (unsigned i = 0; i < model->chunks.size(); i++) {
        if (model->chunks[i]->material->flags & 0x100) items.push_back(model->chunks[i]);
    }
}



// 2026-12-24 (units): from here on the former src/unk_4b9d30.cpp, the same object of the original (no ctype guard between them).
// RenderBody::Update (0x4b9d30): fpatan-based shadow UV projection over a mesh list.


// 2026-12-15 (iteration 230): V3D (tmp) and V3Sub retired: `Vec3 r = *(Vec3*)&w - *(Vec3*)cam->pos;` is Vec3::operator- 0x414330 (ShadowUpdater::Update stays NONMATCHING, 1723 bytes as before, differing 1096 -> 945):
#if 0
struct V3D { float x, y, z; V3D() {} };
#endif
// 2026-12-15 (iteration 231): V3E is Vec3 (w / av below). Old line:
#if 0
struct V3E { float x, y, z; V3E() {} ~V3E() {} };
#endif
#if 0
struct V3Sub { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330
#endif

// 2026-12-24 (iteration 348): the helpers of the exact form. Previous lines (DotZYX and two retired Set3 texts): commit 136fa465.
// fakematch: 2026-12-25 (iteration 363, untagged until now): __forceinline of Dot and SetInverseTranslation: as plain inline Update is 1670 and 1494 bytes long instead of 1750.
static __forceinline float Dot(const MatrixRow& a, const MatrixRow& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

// The translation of the inverse of a rigid transform: minus the position in the frame of m's rows.
static __forceinline void SetInverseTranslation(MatrixRow& out, const SceneTransform& m)
{
    out.x = -Dot(m.position, m.right);
    out.y = -Dot(m.position, m.up);
    out.z = -Dot(m.position, m.forward);
}

// The inverse of a rigid transform.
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
// Projects the shadow texture coordinates of a body's meshes: the light's frame looks from the camera node to `centre`, u also carries the camera's heading.
// 2026-12-24 (iteration 348): EXACT (was 16 bytes). The rows of SceneTransform have an empty constructor and destructor (include/scene_object.h): that changes
// VC6's symbol numbers, which order the terms of the sums. One SetInverse for the four matrices, one MatrixRow::Normalize for the three rows.
// fakematch: 2026-12-24 (iteration 348): spellings chosen by the bytes among equal ones: q's rows scaled in place and clip's through ScaleUV (both through
// ScaleUV: not exact), no local for *it, view as a reference. 23 of about 6,100 scanned texts of this form are exact.
// Previous lines: commit 136fa465. History: analysis/history/shadow_updater.md
void ShadowUpdater::Update(SceneNode* body, SceneNode* cam, const float* centre, float radius)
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
    // axes: the light's frame, rows right, up, view direction and eye position (inverted like the matrices above)
    SceneTransform axes, invAxes, clip, q;
    // fakematch: 2026-12-25 (iteration 363, untagged until now): the reference `eye`, as `view` above; with cam->position at the two reads 14 bytes differ.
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
    std::vector<ShadowMesh*>::iterator it = meshes.begin();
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
        ShadowVertex* v = (*it)->verts;
        for (int n = (*it)->count; n > 0; n--) {
            Vec2 a(v->position.x * clip.right.x + v->position.y * clip.up.x + v->position.z * clip.forward.x,
                   v->position.x * clip.right.y + v->position.y * clip.up.y + v->position.z * clip.forward.y);
            Vec2 b(v->normal.x * q.right.x + v->normal.y * q.up.x + v->normal.z * q.forward.x,
                   v->normal.x * q.right.y + v->normal.y * q.up.y + v->normal.z * q.forward.y);
            v->u = a.x + b.x + uOffset;
            v->v = vOffset - a.y - b.y;
            v++;
        }
    }
}
