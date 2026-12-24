// Model-part objects and the texture/sprite/loading-screen helpers that share their address range
// (0x4a65c0-0x4a9b00). Data structures: analysis/mesh-triangle-cache.md, analysis/model-name-state.md;
// layouts: include/model_triangle_cache.h, include/texture.h, include/loading_screen.h.
// 2026-12-14 (iteration 173): this file is now only the ModelObject TU (0x4a6890..0x4a7b80, pair 0x4a7d00). The rest of the former
// 0x4a65c0..0x4a9b00 file was eight TUs (pairs 0x4a6860, 0x4a7d00, 0x4a7f00, 0x4a7fa0, 0x4a8530, 0x4a8ab0, 0x4a9490): MeshList unk_4a65c0,
// x87 helpers unk_4a7d30, spline unk_4a7f30, Texture unk_4a7fd0, Sprite unk_4a8560, LoadingScreen unk_4a8ae0.
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "unk_4acd60.h"
#include "x87_xform.h"

static inline int ClampByte(int value)
{
    int result = value;
    if (value < 0)
        result = 0;
    else if (value > 255)
        result = 255;
    return result;
}

// FUNCTION: RALLYTROPHY 0x4a7b80
// Plain vertex->red/green/blue fields with a result-local ClampByte; read and store in red, green, blue order. Scales
// the vertex colour of every opaque chunk by (r, g, b).
// History: analysis/history/model_triangle_cache.md
void ModelObject::TintVertices(const float* rgb)
{
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
        MeshNode* mesh = meshes.At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); j++) {
            MeshMaterial* material = mesh->chunks[j]->material;
            if (material && material->transparency > 0.5f)
                continue;
            SceneVertex* vertex = mesh->chunks[j]->vertices;
            for (int k = 0; k < mesh->chunks[j]->count; k++, vertex++) {
                int red = ClampByte(FloatToInt(vertex->red * rgb[0]));
                int green = ClampByte(FloatToInt(vertex->green * rgb[1]));
                int blue = ClampByte(FloatToInt(vertex->blue * rgb[2]));
                vertex->red = red;
                vertex->green = green;
                vertex->blue = blue;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4a6d30
void ModelObject::RebuildTriangleCache()
{
    MeshNode* first = meshes.At(0);
    if (first) {
        delete triangleCache;
        triangleCache = new MeshTriangleCache(first);
    }
}

// FUNCTION: RALLYTROPHY 0x4a7560
void ModelObject::CopyModel(const ModelObject* source)
{
    Assign(source);
    meshes.Copy(&source->meshes);
    if (source->triangleCache)
        RebuildTriangleCache();
}

// FUNCTION: RALLYTROPHY 0x4a6890
// SYMBOL: ??0ModelObject@@QAE@XZ
ModelObject::ModelObject()
{
    type = 1;
    triangleCache = 0;
}

// FUNCTION: RALLYTROPHY 0x4a68f0
// SYMBOL: ??_GModelObject@@UAEPAXI@Z
typedef void Generated_4a68f0();

// FUNCTION: RALLYTROPHY 0x4a6cb0
ModelObject::~ModelObject()
{
    delete triangleCache;
}

// FUNCTION: RALLYTROPHY 0x4a6dc0
void ModelObject::UpdateBoundsFromMesh()
{
    MeshNode* mesh = meshes.FindByRadius(0);
    if (mesh) {
        mesh->ComputeBoundsAndSphere();
        boundsA = mesh->bounds;
    }
}

// FUNCTION: RALLYTROPHY 0x4a7920
// Returns 0 when any triangle repeats a vertex index or has a zero-length edge.
// The mesh assignment must sit inside j's initialiser (`j = (mesh = At(i), 0)`) for the back-edge reload order.
// 2026-12-15 (iteration 224): no longer: since Vec3 = ScenePoint the plain `mesh = meshes.At(i)` before the j loop is exact.
// History: analysis/history/model_triangle_cache.md
int ModelObject::CheckTriangles()
{
    int ok = 1;
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
        // 2026-12-15 (iteration 224): with Vec3 = ScenePoint the plain mesh fetch is exact (the reload order is a symbol-count
        // tie: the initialiser form below now gives the other order); the fakematch is retired. Old text:
#if 0
        MeshNode* mesh;
        // fakematch: fetching the mesh inside j's initialiser gives the original's reload order after the triangle loop
        for (unsigned j = (mesh = meshes.At(i), 0); j < mesh->chunks.size(); j++) {
#endif
        MeshNode* mesh = meshes.At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); j++) {
            const SceneVertex* vertices = mesh->chunks[j]->vertices;
            const unsigned short* index = mesh->chunks[j]->indices;
            for (int t = mesh->chunks[j]->triangleCount; t > 0; t--, index += 3) {
                int a = index[0], b = index[1], c = index[2];
                int good = 1;
                if (a == b || a == c || b == c)
                    good = 0;
                const Vec3& p0 = vertices[a].position;
                const Vec3& p1 = vertices[b].position;
                const Vec3& p2 = vertices[c].position;
                Vec3 edge = p1 - p0;
                if (edge.SquaredLength() == 0)
                    good = 0;
                edge = p2 - p0;
                if (edge.SquaredLength() == 0)
                    good = 0;
                edge = p2 - p1;
                if (edge.SquaredLength() == 0 || !good)
                    ok = 0;
            }
        }
    }
    return ok;
}

// FUNCTION: RALLYTROPHY 0x4a6910
// SYMBOL: ??0ModelObject@@QAE@PBV0@@Z
ModelObject::ModelObject(const ModelObject* source)
{
    type = 1;
    triangleCache = 0;
    CopyModel(source);
    name = source->name;
}

static __forceinline void PushBack(MeshChunkVec* v, MeshChunk* const& x) { v->Ins(v->end(), 1, x); }

// FUNCTION: RALLYTROPHY 0x4a6ac0
// SYMBOL: ??0ModelObject@@QAE@PAV0@PBUMeshMaterial@@M@Z
// Glow object: a copy of the source's first mesh in which the chunk drawn with `material` is pushed out along its
// normals.
// The append is an inline push_back; the loop counter is a signed int stepped `u++, vertex++` in the for header.
// History: analysis/history/model_triangle_cache.md
ModelObject::ModelObject(ModelObject* source, const MeshMaterial* material, float size)
{
    type = 1;
    triangleCache = 0;
    MeshNode* first = source->meshes.At(0);
    MeshChunk* found = 0;
    int i;
    for (i = 0; i < first->chunks.size(); i++) {
        if (first->chunks[i]->material == material) {
            found = first->chunks[i];
            break;
        }
    }
    MeshModel* glow = new MeshModel;
    MeshChunk* chunk = new MeshChunk(*found);
    SceneVertex* vertex = chunk->vertices;
    for (int u = 0; u < chunk->count; u++, vertex++)
        vertex->position += vertex->normal * size;
    PushBack(&glow->chunks, chunk);
    glow->ComputeBoundsAndSphere();
    meshes.Insert(glow, 0);
    boundsA = glow->bounds;
    delete glow;
}

// FUNCTION: RALLYTROPHY 0x4a73d0
// Keep FindByRadiusSquared defined at the end of the file: only then does VC6 /GX emit the EH frame (two block-local
// ScenePoints). Keep begin() before end() and the lightState store before the transformOwner store. Draws the mesh
// whose radius band contains the camera distance (squared), through the device.
// History: analysis/history/model_triangle_cache.md
void ModelObject::Draw(RenderDevice* device, Camera* camera)
{
    int baked = flags & 4;
    MeshNode* mesh;
    void* owner;
    if (baked) {
        device->vf44(1);
        ScenePoint offset = boundsA.c - (const ScenePoint&)camera->world.translation();
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = 0;
    } else {
        device->vf46(world.m, 1);
        ScenePoint offset = world.translation() - (const ScenePoint&)camera->world.translation();
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = this;
    }
    int lightState = GetLightState();
    if (mesh) {
        std::vector<MeshChunk*>::iterator it = mesh->chunks.begin();
        std::vector<MeshChunk*>::iterator end = mesh->chunks.end();
        for (; it != end; ++it) {
            MeshChunk* chunk = *it;
            MeshMaterial* material = chunk->material;
            chunk->lightState = lightState;
            chunk->transformOwner = owner;
            if (chunk->resource && chunk->resource->version != device->resourceVersion)
                chunk->resource->Reload();
            // MeshMaterial is the Sprite of unk_481390.h; chunks are the renderer's mesh objects
            if (material->kind1c == 1 && material->kind18 == 2) {
                device->vf35((Sprite*)material);
                device->vf64((DynamicMesh*)chunk);
            } else {
                device->DrawMesh((DynamicMesh*)chunk, 1);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4a75a0
// Bakes the object's local transform into its meshes (or clears the baked flag).
// X87XformT (inline asm, forced ebp frame) writes into ONE shared ScenePoint temp; keep this function declared
// last in the file.
// History: analysis/history/model_triangle_cache.md
void ModelObject::SetBaked(int baked)
{
    if (baked) {
        flags |= 4;
        int i;
        int count = meshes.Count();
        for (i = 0; i < count; i++) {
            MeshNode* mesh = meshes.At(i);
            mesh->Transform(local.m);
            mesh->Translate(&position.x);
            mesh->TransformNormals(local.m);
        }
        if (!(boundsA.flags & 3)) {
            Slot2();
        } else {
            ScenePoint center;
            X87XformT(&center.x, &boundsA.c.x, local.m, &position.x);
            boundsA.c = center;
            boundsA.a = boundsA.c;
            boundsA.b = boundsA.c;
            int count2 = meshes.Count();
            for (i = 0; i < count2; i++) {
                MeshNode* mesh = meshes.At(i);
                mesh->ComputeBounds();
                X87XformT(&center.x, &mesh->bounds.c.x, local.m, &position.x);
                mesh->bounds.c = center;
                if (mesh->bounds.a.x < boundsA.a.x)
                    boundsA.a.x = mesh->bounds.a.x;
                if (mesh->bounds.b.x > boundsA.b.x)
                    boundsA.b.x = mesh->bounds.b.x;
                if (mesh->bounds.a.y < boundsA.a.y)
                    boundsA.a.y = mesh->bounds.a.y;
                if (mesh->bounds.b.y > boundsA.b.y)
                    boundsA.b.y = mesh->bounds.b.y;
                if (mesh->bounds.a.z < boundsA.a.z)
                    boundsA.a.z = mesh->bounds.a.z;
                if (mesh->bounds.b.z > boundsA.b.z)
                    boundsA.b.z = mesh->bounds.b.z;
            }
        }
        position.x = position.y = position.z = 0;
        local.Identity();
        world.Identity();
    } else {
        flags &= ~4;
    }
}
