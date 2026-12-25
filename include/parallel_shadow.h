/* ParallelShadow (0x46fdf0-0x472c8f): the car shadow renderer owned by the Stage at +0x20ec
 * (0x330 bytes, vtable 0x4e1fc8), its software scan converter and the file statics.
 * Map: analysis/range-46fdf0.md.
 * Include after rallytrophy.h, race.h, car_particles.h, car_debris.h and snow_fall.h.
 *
 * Several file statics are declared twice under different names and types: the code of the
 * different parts of the module views the same memory differently (DAT_ names are the
 * typed-by-address views, g_ names the structured ones). Both generate the same absolute
 * addressing, so the duplicates are kept. */
// Formerly include/unk_46fdf0.h.
#ifndef PARALLEL_SHADOW_H
#define PARALLEL_SHADOW_H

// Abstract base with vtable 0x4e1fb4 (slot 0 the scalar deleting destructor 0x46fe90, slot 1
// _purecall). The destructor body 0x46fe80 is emitted out of line without callers. The real
// name is unknown.
// 2026-12-14 (iteration 189): this was ShadowInterface; it is the Stage animator base StageAnimator (stage_animator.h).
#include "stage_animator.h"
#include "model_object.h"
#include "model_triangle_cache.h"

// A projected shadow vertex (0x14 bytes) with empty ctor/dtor: array of 0x4000 at 0x5096f8.
struct ProjVertex {
    ProjVertex() {}
    ~ProjVertex() {}
    float x;                           // 0x00: shadow-plane x
    float y;                           // 0x04: shadow-plane y (non-negative: compared as an int)
    int fx;                            // 0x08: x in 16.16 fixed point
    int fy;                            // 0x0c: y in 16.16 fixed point
    int visited;                       // 0x10: projected this frame
    int yBits() const { return *(const int*)&y; }
};

// A clip plane (0x10 bytes): normal and distance. Array of three at 0x509500.
// Iteration 188: ClipPlane is ShadowPlane (the same array, once under each name); see ShadowPlane below.

// Colour look-up tables built by BuildColourLuts (0x4701b0) from a light colour; read by the car code
// and by ProjectMeshes. 0x561af8..0x561b04 is the light colour (r, g, b) and its weighted average.
struct ShadowLight {
    ShadowLight() {}
    ~ShadowLight() {}
    float r, g, b, average;
};
extern ShadowLight g_shadowLight;      // 0x561af8
extern BYTE g_shadowLutR[256];         // 0x5619f8
extern BYTE g_shadowLutG[256];         // 0x5618f8
extern BYTE g_shadowLutB[256];         // 0x5617f8

// 2026-12-15 (iteration 224): operator*(float, const Vec3&) 0x420430 is declared once, in include/vec3.h. Old line:
#if 0
Vec3 operator*(float k, const Vec3& v); // 0x420430 (cdecl, hidden return pointer)
#endif

// A clear colour passed by value to the renderer (empty ctor/dtor: gives its users an EH state).
// 2026-12-24 (iteration 341): ShadowColor is ColorF. Previous lines: commit 14e29c31.
#include "color_f.h"

struct ShadowMesh;
// 2026-12-24 (iteration 341): ShadowDevice was the RenderDevice (include/rallytrophy.h). Previous lines: commit 14e29c31.

// 2026-12-24 (iteration 341): ShadowEngine / ShadowFactory were the RenderDevice and its VidDevice (include/texture.h). Previous lines: commit 14e29c31.

// The locked pixels of the system-memory texture (4a84c0).

// View of the 0x68-byte texture object for its non-virtual methods.
// 2026-12-24 (iteration 336): ShadowTexture was the Texture, its locked pixels the VidImage. Previous lines: commit f36ec135.

// The render target texture's first fields (0x18 and 0x1c are non-zero once the target exists).
// 2026-12-25 (iteration 355): ShadowTarget was the Texture (unk18, unk1c). Previous lines: commit de751bd2.

// 2026-12-24 (iteration 343): CasterVertex was the SceneVertex (include/scene_object.h). Previous lines: commit 8124cf5a.
#include "scene_object.h"
#include "view_frustum.h"

// 2026-12-15 (iteration 226): the caster is a ModelObject (include/model_object.h: SceneNode, mesh list at +0x124, triangle cache at +0x128),
// its mesh list nodes are MeshNode, its meshes MeshChunk (material at +0, SceneVertex array, WORD index triples, lightState at +0x24, 0x38 bytes),
// the material's kind1c is the old ShadowMeshInfo::type and the face table is MeshTriangleCache::records (TriangleRecord per triangle). The
// partial classes ShadowCaster / ShadowMesh / ShadowMeshInfo / ShadowMeshNode / ShadowMeshList / ShadowFaceTable / ShadowFace follow, disabled
// (ShadowCaster is now only the light class of include/unk_4ba440.h). ShadowMeshNodeRaw stays as the raw view RasteriseObject reads.
// 2026-12-17 (iteration 251): ShadowMeshNodeRaw is retired too (no users since RasteriseObject reads the typed MeshNode, iteration 250).
#if 0
// A face record of the caster: normal, bounding sphere (0x20 bytes).
struct ShadowFace {
    float nx, ny, nz;                  // 0x00
    float unkc;                        // 0x0c
    float cx, cy, cz;                  // 0x10: sphere centre
    float radius;                      // 0x1c
};

// A mesh of the caster (the Mesh layout of snow_fall.h with the caster's vertex type): vertex and
// triangle-index arrays.
struct ShadowMeshInfo {
    BYTE unk0[0x1c];
    int type;                          // 0x1c: 1 = drawn into the shadow
};
struct ShadowMesh {
    ShadowMeshInfo* info;              // 0x00
    CasterVertex* vertices;            // 0x04
    WORD* indices;                     // 0x08: 3 WORDs per triangle
    WORD vertexCount;                  // 0x0c
    WORD faceCount;                    // 0x0e: triangles
    BYTE unk10[0x24 - 0x10];
    int unk24;                         // 0x24: cleared while the mesh is drawn into the shadow
    BYTE unk28[0x38 - 0x28];
};

// A node of the caster's mesh list (linked through +0x6c; 0x4a6800 returns the node of an index).
struct ShadowMeshNode {
    BYTE unk0[0x30];
    std::vector<ShadowMesh*> meshes;   // 0x30 (first at 0x34, last at 0x38)
    BYTE unk40[0x6c - 0x40];
    ShadowMeshNode* next;              // 0x6c
};
// The same node seen through the raw mesh vector pointers (RasteriseObject reads it this way; the
// std::vector accessors of ShadowMeshNode compile differently there).
struct ShadowMeshNodeRaw {
    BYTE unk0[0x34];
    ShadowMesh** begin;                // 0x34
    ShadowMesh** end;                  // 0x38
    unsigned Size() const { return begin ? end - begin : 0; }
};
class ShadowMeshList {
public:
    ShadowMeshNode* At(int index);     // 0x4a6800 (thiscall; the list head is the first member)
    ShadowMeshNode* head;
};
struct ShadowFaceTable {
    BYTE unk0[4];
    ShadowFace** faces;                // 0x04: one face array per mesh
};

// An object that casts a shadow (a car, a Stage scene object; also the "lead" object the module is
// handed the camera as): position, world matrix, bounding sphere, mesh list and face table.
class ShadowCaster {
public:
    int IsCurrent();                   // 0x4b3030: [this+0x10] == DAT_00502470
    BYTE unk0[4];
    int type;                          // 0x04
    BYTE unk8[4];
    BYTE flags;                        // 0x0c: bit 2 = visible
    BYTE unkd[0x14 - 0xd];
    Vec3 position;                     // 0x14
    BYTE unk20[0x60 - 0x20];
    ViewMat world;                     // 0x60
    BYTE unka0[0xb8 - 0xa0];
    Vec3 center;                       // 0xb8
    float radius;                      // 0xc4
    BYTE unkc8[0x124 - 0xc8];
    ShadowMeshList meshList;           // 0x124
    ShadowFaceTable* faceTable;        // 0x128
};

#endif
// 2026-12-17 (iteration 251): retired: RasteriseObject reads the typed MeshNode since iteration 250 and nothing else used this
// raw view of the mesh list node. Old definition:
#if 0
struct ShadowMeshNodeRaw {
    BYTE unk0[0x34];
    MeshChunk** begin;                 // 0x34
    MeshChunk** end;                   // 0x38
    unsigned Size() const { return begin ? end - begin : 0; }
};
#endif

// The shadow plane state written by Prepare (0x470940) and read by the back ends and ProjectMeshes
// (original statics at 0x509500-0x5096f8).
extern Vec3 g_shadowAxisY;  // 0x509560
extern Vec3 g_shadowAxisX;  // 0x509570
// A 4x4 matrix whose constructor and destructor are out of line (the initialisers jump to them).
// 2026-12-25 (iteration 355): ShadowMat was the SceneTransform. Previous lines: commit de751bd2.

extern SceneTransform g_shadowCarWorld;  // 0x5095c0
extern SceneTransform g_shadowObjectToLight;  // 0x509600
extern SceneTransform g_shadowViewInverse;  // 0x509640
extern SceneTransform g_shadowView;  // 0x509680
extern float g_shadowScaleY;  // 0x5096d4
extern float g_shadowScaleX;  // 0x5096d8
extern float g_shadowHalfHeight, g_shadowHalfWidth;  // 0x5096dc, 0x5096e0

// The same memory as the structured views ProjectMeshes uses.
// 2026-12-24 (iteration 340): one storage: g_shadowPlane0..2Normal / Dist were g_shadowPlanes[0..2], and g_shadowSphere was the two variables g_shadowRadius
// and g_shadowCentre (previous declarations: commit 14e29c31).
// 2026-12-25 (iteration 355): ShadowPlane was the FrustumPlane. Previous lines: commit de751bd2.
// 2026-12-24 (iteration 348): moved here from include/scene_object.h (was MatrixRow, which has a constructor and destructor now): no constructor or destructor, because
// the original has no initialiser function for g_shadowAxes. Previous lines: commit 136fa465.
// 2026-12-25 (iteration 355): not the Vec3: with its constructor g_shadowAxes gets initialiser functions, which the original does not have.
struct ShadowAxis {
    ShadowAxis& operator=(const Vec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    float x, y, z;
};
struct ShadowAxes {                    // 0x509540: the shadow texture's axes in world space, one texture per unit
    ShadowAxis v;                      // 0x509540
    float unk0c;
    ShadowAxis u;                      // 0x509550
    float unk1c;
};
extern FrustumPlane g_shadowPlanes[3];  // 0x509500
extern ShadowAxes g_shadowAxes;        // 0x509540
extern int g_shadowVertexBase;         // 0x5096c0: next output vertex index
extern SceneVertex* g_shadowVertexOut; // 0x5096c4
extern WORD* g_shadowIndexOut;         // 0x5096c8
extern int g_shadowVertexCount;        // 0x5096cc
extern int g_shadowTriangleCount;      // 0x5096d0
extern float g_shadowRadius;           // 0x5096e4: bounding sphere of the lead object
extern Vec3 g_shadowCentre;            // 0x5096e8
extern WORD g_shadowRemap[0x4000];     // 0x5596f8

// Scan-converter state (file statics 0x5094d0-0x50953c; written by the software back end).
extern ProjVertex* g_tri[3];           // 0x5094d0: the three projected vertices of the current triangle
extern int g_fillColor32;              // 0x509530
extern WORD g_fillColor16;             // 0x509534
extern int g_pitch;                    // 0x509538
extern BYTE* g_scanline;               // 0x50953c

// Shadow transform statics used by the rasteriser.
extern SceneTransform g_shadowLightToObject;  // 0x509580
extern ProjVertex g_proj[0x4000];      // 0x5096f8

// 2026-12-15 (iteration 237): the base is SceneNode (EffectBase was its stand-in): unk8 is SceneNode::id, flags 0x0c is SceneNode::flags,
// flagsCC 0xcc is boundsA.flags. Old line:
#if 0
class ParallelShadow : public EffectBase {
#endif
class ParallelShadow : public SceneNode {
public:
    ParallelShadow();                  // 0x4703c0
    virtual ~ParallelShadow();         // 0x470560 (scalar deleting dtor 0x470540)
    void Create(RenderDevice* device, int size); // 0x470610: allocate the shadow texture (hardware target or system memory)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x4708e0 (slot 5)
    // 2026-12-19 (iteration 272): the fourth parameter is the lead caster (Car::DrawCar passes the car body or its caster copy; Prepare
    // hands it on to RenderToTexture / RasteriseSoftware as their lead), not a camera. Old line:
#if 0
    void Prepare(RenderDevice* device, void* unused, DrawContext* context, Camera* camera, int unused2); // 0x470940
#endif
    void Prepare(RenderDevice* device, void* unused, DrawContext* context, ModelObject* lead, int unused2); // 0x470940
    // 2026-12-15 (iteration 226): the casters are ModelObjects (the partial ShadowCaster class is gone); old lines:
#if 0
    void RasteriseSoftware(ShadowCaster* lead);   // 0x471650: software back end
    void RenderToTexture(ShadowCaster* lead);     // 0x4717e0: hardware back end
    void ProjectMeshes(ShadowCaster* caster);     // 0x471ab0
    void RasteriseObject(ShadowCaster* obj);      // 0x4721b0
    void DrawCaster(ShadowCaster* caster);        // 0x472bb0
    void SetCaster(ShadowCaster* caster, int index); // 0x472c40
    ShadowCaster* casters[4];          // 0x124
#endif
    void RasteriseSoftware(ModelObject* lead);   // 0x471650: software back end
    void RenderToTexture(ModelObject* lead);     // 0x4717e0: hardware back end
    void ProjectMeshes(ModelObject* caster);     // 0x471ab0
    void RasteriseObject(ModelObject* obj);      // 0x4721b0
    void DrawCaster(ModelObject* caster);        // 0x472bb0
    void SetLightMatrix(const float* m);          // 0x472c20
    void SetCaster(ModelObject* caster, int index); // 0x472c40

#if 0 // 2026-12-15 (iteration 237): SceneNode members (id, flags, boundsA.flags)
    BYTE unk4[4];                      // 0x04
    int unk8;                          // 0x08: 1
    BYTE flags;                        // 0x0c: bit 0 set by the constructor and Update
    BYTE unkd[0xcc - 0xd];
    BYTE flagsCC;                      // 0xcc: engine base flags (low two bits cleared by the constructor)
    BYTE unkcd[0x124 - 0xcd];
#endif
    ModelObject* casters[4];           // 0x124
    Sprite shadowMaterial;             // 0x134: the shadow texture ("ParallelShadow") as a material
    VidImage* surface;            // 0x208: locked system texture (software back end)
    Texture* sysTexture;               // 0x20c: system-memory texture ("sys")
#if 0 // 2026-12-15 (iteration 233): ViewMat is SceneTransform
    ViewMat lightMatrix;               // 0x210: SetLightMatrix copy (rows right/up/forward)
#endif
    SceneTransform lightMatrix;               // 0x210: SetLightMatrix copy (rows right/up/forward)
    MeshChunk* mesh;                        // 0x250
    int format;                        // 0x254: texture format 1..6, 7
    Sprite casterMaterial;             // 0x258: material of the hardware pass; its unk60[0..2] (0x2b8) is the shadow colour, 0..1
    BYTE is32bit;                      // 0x32c: the software path writes 32-bit pixels (formats 4 and 7)
    BYTE ready;                        // 0x32d: Create succeeded
    BYTE unk32e[2];

#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    Vec3& LightRow(int i) { return *(Vec3*)&lightMatrix.m[i * 4]; } // rows right/up/forward (row 2 = light direction)
#endif
    Vec3& LightRow(int i) { return lightMatrix.Row(i); } // rows right/up/forward (row 2 = light direction)
};

void FillTriangle(ProjVertex** tri);      // 0x472710 (cdecl, 16-bit pixels)
void StepEdgeA();                         // 0x4728b0: advance the edge that walks the triangle forwards
void StepEdgeB();                         // 0x472970: advance the edge that walks it backwards
void FillTriangleFlat(ProjVertex** tri);  // 0x472a30 (cdecl, 32-bit pixels)

void BuildColourLuts(const Vec3* light); // 0x4701b0

// 2026-12-25 (iteration 356): from src/parallel_shadow.cpp. An inline function of a header of the game's units: 0x472c90 stands behind the guard of parallel_shadow.cpp;
// the engine's units did not see its body (TraceNodeSweep 0x4bb3a0 calls it).
inline void SceneTransform::SetInverseOf(const SceneTransform& src)
{
    m[0] = src.m[0];
    m[1] = src.m[4];
    m[2] = src.m[8];
    m[3] = src.m[3];
    m[4] = src.m[1];
    m[5] = src.m[5];
    m[6] = src.m[9];
    m[7] = src.m[7];
    m[8] = src.m[2];
    m[9] = src.m[6];
    m[10] = src.m[10];
    m[11] = src.m[11];
    m[12] = src.m[12];
    m[13] = src.m[13];
    m[14] = src.m[14];
    m[15] = src.m[15];
}

#endif
