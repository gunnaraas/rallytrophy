// ModelObject, the scene node with a list of meshes. Data structures: analysis/mesh-triangle-cache.md and
// analysis/model-name-state.md; layout: include/model_object.h.
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "x87_xform.h"
#include "draw_queue.h"
#include "fpu_control.h"
#include "race.h"
#include "scene_object.h"
#include "debug_log.h"

// Materials without blending (destBlend 1) and the flagged ones go into the opaque list, the rest is drawn after it
// (drawLast or transparent).
inline void DrawQueue::Add(MeshChunk* const& chunk)
{
    Sprite* material = chunk->material;
    if (material->destBlend != 1 && !(material->flags & 0x4000) && (!noBlending || !(material->flags & 0x2000))) {
        if (material->drawLast)
            drawLast.push_back(chunk);
        else
            transparent.push_back(chunk);
    } else {
        opaque.push_back(chunk);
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

// FUNCTION: RALLYTROPHY 0x4a6890
// SYMBOL: ??0ModelObject@@QAE@XZ
ModelObject::ModelObject()
{
    type = 1;
    triangleCache = 0;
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

// Makes a glow object: a copy of the chunk of the source's first mesh that is drawn with `material`, pushed out by
// `size` along its normals.
// The loop counter must stay a signed int for the match.
// FUNCTION: RALLYTROPHY 0x4a6ac0
// SYMBOL: ??0ModelObject@@QAE@PAV0@PBVSprite@@M@Z
// History: analysis/history/model_triangle_cache.md
ModelObject::ModelObject(ModelObject* source, const Sprite* material, float size)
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
    for (int u = 0; u < chunk->vertexCount; u++, vertex++)
        vertex->position += vertex->normal * size;
    glow->chunks.push_back(chunk);
    glow->ComputeBoundsAndSphere();
    meshes.Insert(glow, 0);
    ownBounds = glow->bounds;
    delete glow;
}

// FUNCTION: RALLYTROPHY 0x4a68f0
// SYMBOL: ??_GModelObject@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x4a6cb0
ModelObject::~ModelObject()
{
    delete triangleCache;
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

// FUNCTION: RALLYTROPHY 0x4a6dc0
void ModelObject::UpdateBoundsFromMesh()
{
    MeshNode* mesh = meshes.FindByRadius(0);
    if (mesh) {
        mesh->ComputeBoundsAndSphere();
        ownBounds = mesh->bounds;
    }
}

// Slot 3 (SceneNode::UpdateBounds 0x4b2d50 is the plain node's): computes the bounds of the object and its children.
// treeBounds starts as the own bounds and grows by the box of every child that is baked into world space (flag 4) and
// has a valid box; the sphere around it has the box's center and half diagonal.
// The sphere must be set without SetSphere for the match.
// fakematch: 2027-01-02: `half` has a block of its own; without it the function is 581 bytes long.
// FUNCTION: RALLYTROPHY 0x4a6e50
// History: analysis/history/model_triangle_cache.md
void ModelObject::UpdateBounds()  // 0xc
{
    treeBounds = ownBounds;
    if (firstChild) {
        unsigned short savedWord = GetFpuControlWord();
        for (SceneNode* node = firstChild; node; node = node->next)
            node->UpdateBounds();
        for (SceneNode* child = firstChild; child; child = child->next) {
            if (child->flags & 4) {
                if (child->treeBounds.flags & 2) {
                    if (child->treeBounds.min.x < treeBounds.min.x) treeBounds.min.x = child->treeBounds.min.x;
                    if (child->treeBounds.min.y < treeBounds.min.y) treeBounds.min.y = child->treeBounds.min.y;
                    if (child->treeBounds.min.z < treeBounds.min.z) treeBounds.min.z = child->treeBounds.min.z;
                    if (child->treeBounds.max.x > treeBounds.max.x) treeBounds.max.x = child->treeBounds.max.x;
                    if (child->treeBounds.max.y > treeBounds.max.y) treeBounds.max.y = child->treeBounds.max.y;
                    if (child->treeBounds.max.z > treeBounds.max.z) treeBounds.max.z = child->treeBounds.max.z;
                } else {
                    DEBUG_LOG("%s: has no ha box", child->name.c_str());
                }
            } else {
                DEBUG_LOG("%s: not static sub mesh", child->name.c_str());
            }
        }
        {
            Vec3 half = treeBounds.max - treeBounds.min;
            half *= 0.5f;
            treeBounds.radius = half.Length();
            treeBounds.center = treeBounds.max;
            treeBounds.Enable(3);
            treeBounds.center += treeBounds.min;
            treeBounds.center *= 0.5f;
        }
        SetFpuControlWord(savedWord);
    }
}

// Slot 4: hands the vertices of the own first mesh to the sphere's point list, and those of the children that have
// children themselves (a child without children is left out, as in the original).
// FUNCTION: RALLYTROPHY 0x4a70e0
void ModelObject::AppendToSphere(SceneSphere* sphere)  // 0x10
{
    for (SceneNode* child = firstChild; child; child = child->next) {
        if (child->firstChild) child->AppendToSphere(sphere);
    }
    MeshNode* mesh = meshes.FindByRadiusSquared(0);
    if (mesh) {
        for (unsigned i = 0; i < mesh->chunks.size(); i++)
            sphere->AppendVertices(mesh->chunks[i]->vertices, mesh->chunks[i]->vertexCount, 0);
    }
}

// Slot 6: queues the chunks of the mesh whose radius band contains the camera distance, each with its depth along the
// camera axis (DrawContext::DrawViews 0x4b8160 calls it with the global queue; Render 0x4a73d0 is the direct
// counterpart).
// FUNCTION: RALLYTROPHY 0x4a7170
// fakematch: 2026-12-24: the second loop copies *it for the queue after the light store.
void ModelObject::Draw(RenderDevice* device, Camera* camera, DrawQueue* queue)
{
    if (queue) {
        int lightState = LightMask();
        if (flags & 4) {
            Vec3 offset = ownBounds.center - (const Vec3&)camera->world.translation();
            MeshNode* mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
            if (mesh) {
                float depth = offset.Dot((const Vec3&)camera->world.forward);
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
            Vec3 offset = world.translation() - (const Vec3&)camera->world.translation();
            MeshNode* mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
            if (mesh) {
                float depth = offset.Dot((const Vec3&)camera->world.forward);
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

// Draws the mesh whose radius band contains the camera distance (squared), through the device.
// begin() must stay before end() and the lightState store before the transformOwner store for the match.
// FUNCTION: RALLYTROPHY 0x4a73d0
// History: analysis/history/model_triangle_cache.md
void ModelObject::Render(RenderDevice* device, Camera* camera)
{
    int baked = flags & 4;
    MeshNode* mesh;
    SceneNode* owner;
    if (baked) {
        device->ResetWorldMatrix(1);
        Vec3 offset = ownBounds.center - (const Vec3&)camera->world.translation();
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = 0;
    } else {
        device->SetWorldMatrix(world.m, 1);
        Vec3 offset = world.translation() - (const Vec3&)camera->world.translation();
        mesh = meshes.FindByRadiusSquared(offset.SquaredLength());
        owner = this;
    }
    int lightState = LightMask();
    if (mesh) {
        std::vector<MeshChunk*>::iterator it = mesh->chunks.begin();
        std::vector<MeshChunk*>::iterator end = mesh->chunks.end();
        for (; it != end; ++it) {
            MeshChunk* chunk = *it;
            Sprite* material = chunk->material;
            chunk->lightState = lightState;
            chunk->transformOwner = owner;
            if (chunk->animator && chunk->animator->stamp != device->frame)
                chunk->animator->Update();
            // srcBlend 2 / destBlend 1 is "one / zero": opaque chunks come from the uploaded buffers, the others from
            // memory.
            if (material->destBlend == 1 && material->srcBlend == 2) {
                device->SetMaterial(material);
                device->DrawBufferedMesh(chunk);
            } else {
                device->DrawMesh(chunk, 1);
            }
        }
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

// Bakes the object's local transform into its meshes and resets position, local and world (or clears the baked flag).
// FUNCTION: RALLYTROPHY 0x4a75a0
// History: analysis/history/model_triangle_cache.md
void ModelObject::SetBaked(int baked)
{
    if (baked) {
        flags |= 4;
        int i;
        int count = meshes.Count();
        for (i = 0; i < count; i++) {
            MeshNode* mesh = meshes.At(i);
            mesh->Transform(local);
            mesh->Translate(position);
            mesh->TransformNormals(local);
        }
        if (!(ownBounds.flags & 3)) {
            UpdateBoundsFromMesh();
        } else {
            Vec3 center;
            X87XformT(&center.x, &ownBounds.center.x, local.m, &position.x);
            ownBounds.center = center;
            ownBounds.min = ownBounds.center;
            ownBounds.max = ownBounds.center;
            int count2 = meshes.Count();
            for (i = 0; i < count2; i++) {
                MeshNode* mesh = meshes.At(i);
                mesh->ComputeBounds();
                X87XformT(&center.x, &mesh->bounds.center.x, local.m, &position.x);
                mesh->bounds.center = center;
                if (mesh->bounds.min.x < ownBounds.min.x)
                    ownBounds.min.x = mesh->bounds.min.x;
                if (mesh->bounds.max.x > ownBounds.max.x)
                    ownBounds.max.x = mesh->bounds.max.x;
                if (mesh->bounds.min.y < ownBounds.min.y)
                    ownBounds.min.y = mesh->bounds.min.y;
                if (mesh->bounds.max.y > ownBounds.max.y)
                    ownBounds.max.y = mesh->bounds.max.y;
                if (mesh->bounds.min.z < ownBounds.min.z)
                    ownBounds.min.z = mesh->bounds.min.z;
                if (mesh->bounds.max.z > ownBounds.max.z)
                    ownBounds.max.z = mesh->bounds.max.z;
            }
        }
        position.x = position.y = position.z = 0;
        local.Identity();
        world.Identity();
    } else {
        flags &= ~4;
    }
}

// Returns 0 when any triangle repeats a vertex index or has a zero-length edge.
// FUNCTION: RALLYTROPHY 0x4a7920
// History: analysis/history/model_triangle_cache.md
int ModelObject::CheckTriangles()
{
    int ok = 1;
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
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
                if (edge.SquaredLength() == 0 || !good) {
                    DEBUG_LOG("indices: %i %i %i", a, b, c);
                    DEBUG_LOG("locations: %f %f %f   %f %f %f   %f %f %f", p0.x, p0.y, p0.x, p1.x, p1.y, p1.z, p2.x, p2.y, p2.z);
                    ok = 0;
                }
            }
        }
    }
    return ok;
}

// Scales the vertex color of every chunk whose material does not glow (emissive red up to 0.5) by (r, g, b).
// The channels must be read and stored in the order red, green, blue for the match.
// FUNCTION: RALLYTROPHY 0x4a7b80
// History: analysis/history/model_triangle_cache.md
void ModelObject::TintVertices(const float* rgb)
{
    int count = meshes.Count();
    for (int i = 0; i < count; i++) {
        MeshNode* mesh = meshes.At(i);
        for (unsigned j = 0; j < mesh->chunks.size(); j++) {
            Sprite* material = mesh->chunks[j]->material;
            if (material && material->emissive.v[0] > 0.5f)
                continue;
            SceneVertex* vertex = mesh->chunks[j]->vertices;
            for (int k = 0; k < mesh->chunks[j]->vertexCount; k++, vertex++) {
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
