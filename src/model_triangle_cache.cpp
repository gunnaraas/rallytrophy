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
#include "draw_queue.h"

unsigned short __cdecl SaveSceneControlWord();             // 0x4a7da0
void __cdecl RestoreSceneControlWord(unsigned short word); // 0x4a7d90

// 2026-12-24 (iteration 339): kind-1 materials and the flagged ones go into the sorted opaque list, the rest is drawn after it (overlay or transparent).
inline void DrawQueue::Add(MeshChunk* const& chunk)
{
    MeshMaterial* material = chunk->material;
    if (material->kind1c != 1 && !(material->flags & 0x4000) && (!zero || !(material->flags & 0x2000))) {
        if (material->overlay)
            c.push_back(chunk);
        else
            b.push_back(chunk);
    } else {
        a.push_back(chunk);
    }
}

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

// FUNCTION: RALLYTROPHY 0x4a6e50
// 2026-12-24 (iteration 339): slot 3 (SceneNode::Slot3 0x4b2d50 is the plain node's): the bounds of the object and its children. boundsB
// starts as the own bounds and grows by the box of every child in world space; the sphere around it has the box's centre and half diagonal.
// The inliner's budget (2 x the body's nodes, shared by the call sites left) decides the form: the third Vec3 copy of `boundsB = boundsA` stays
// inline only without SetSphere, and the last scaling is written by component because a second `*=` would be one site too many.
void ModelObject::UpdateBounds()  // 0xc
{
    boundsB = boundsA;
    if (firstChild) {
        unsigned short savedWord = SaveSceneControlWord();
        for (SceneNode* node = firstChild; node; node = node->next)
            node->UpdateBounds();
        for (SceneNode* child = firstChild; child; child = child->next) {
            if ((child->flags & 4) && (child->boundsB.flags & 2)) {
                if (child->boundsB.a.x < boundsB.a.x) boundsB.a.x = child->boundsB.a.x;
                if (child->boundsB.a.y < boundsB.a.y) boundsB.a.y = child->boundsB.a.y;
                if (child->boundsB.a.z < boundsB.a.z) boundsB.a.z = child->boundsB.a.z;
                if (child->boundsB.b.x > boundsB.b.x) boundsB.b.x = child->boundsB.b.x;
                if (child->boundsB.b.y > boundsB.b.y) boundsB.b.y = child->boundsB.b.y;
                if (child->boundsB.b.z > boundsB.b.z) boundsB.b.z = child->boundsB.b.z;
            }
        }
        {
            ScenePoint half = boundsB.b - boundsB.a;
            half *= 0.5f;
            boundsB.d = half.Length();
            boundsB.c = boundsB.b;
            SceneBounds& bounds = boundsB; // fakematch: 2026-12-24 the flags byte is addressed through the bounds block ([edi+0x2c]), not `this`
            bounds.flags |= 3;
        }
        boundsB.c += boundsB.a;
        boundsB.c.x *= 0.5f;
        boundsB.c.y *= 0.5f;
        boundsB.c.z *= 0.5f;
        RestoreSceneControlWord(savedWord);
    }
}

// FUNCTION: RALLYTROPHY 0x4a70e0
// 2026-12-24 (iteration 339): slot 4: hands the children's and the own first mesh's vertices to the sphere's point list.
void ModelObject::AppendToSphere(SceneSphere* sphere)  // 0x10
{
    for (SceneNode* child = firstChild; child; child = child->next) {
        if (child->firstChild) child->AppendToSphere(sphere);
    }
    MeshNode* mesh = meshes.FindByRadiusSquared(0);
    if (mesh) {
        for (unsigned i = 0; i < mesh->chunks.size(); i++)
            sphere->AppendVertices(mesh->chunks[i]->vertices, mesh->chunks[i]->count, 0);
    }
}

// FUNCTION: RALLYTROPHY 0x4a7170
// 2026-12-24 (iteration 339): slot 6: queues the chunks of the mesh whose radius band contains the camera distance, each with its depth
// along the camera axis (DrawContext::DrawViews 0x4b8160 calls it with the global queue; Render 0x4a73d0 is the direct counterpart).
// fakematch: 2026-12-24 two things follow the original's code, not a visible reason: the depth is summed x, z, y (it numbers offset.z before
// offset.y and so gives the operand order of both sums), and the second loop copies *it for the queue after the light store (scheduler tie).
void ModelObject::Draw(RenderDevice* device, Camera* camera, DrawQueue* queue)
{
    if (queue) {
        int lightState = GetLightState();
        if (flags & 4) {
            ScenePoint offset = boundsA.c - (const ScenePoint&)camera->world.translation();
            MeshNode* mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
            if (mesh) {
                float depth = offset.x * camera->world.forward.x + offset.z * camera->world.forward.z + offset.y * camera->world.forward.y;
                std::vector<MeshChunk*>::iterator it = mesh->chunks.begin();
                std::vector<MeshChunk*>::iterator end = mesh->chunks.end();
                for (; it != end; ++it) {
                    MeshChunk* chunk = *it;
                    (*it)->lightState = lightState;
                    (*it)->transformOwner = 0;
                    (*it)->depth = depth;
                    queue->Add(chunk);
                }
            }
        } else {
            ScenePoint offset = world.translation() - (const ScenePoint&)camera->world.translation();
            MeshNode* mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
            if (mesh) {
                float depth = offset.x * camera->world.forward.x + offset.z * camera->world.forward.z + offset.y * camera->world.forward.y;
                std::vector<MeshChunk*>::iterator it = mesh->chunks.begin();
                std::vector<MeshChunk*>::iterator end = mesh->chunks.end();
                for (; it != end; ++it) {
                    (*it)->lightState = lightState;
                    MeshChunk* chunk = *it;
                    (*it)->transformOwner = this;
                    (*it)->depth = depth;
                    queue->Add(chunk);
                }
            }
        }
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
void ModelObject::Render(RenderDevice* device, Camera* camera)
{
    int baked = flags & 4;
    MeshNode* mesh;
    void* owner;
    if (baked) {
        device->ResetWorldMatrix(1);
        ScenePoint offset = boundsA.c - (const ScenePoint&)camera->world.translation();
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = 0;
    } else {
        device->SetWorldMatrix(world.m, 1);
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
                device->SetMaterial((Sprite*)material);
                device->DrawBufferedMesh((DynamicMesh*)chunk);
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
            UpdateBoundsFromMesh();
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
