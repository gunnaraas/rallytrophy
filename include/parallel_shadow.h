/* ParallelShadow (0x46fdf0-0x472c8f): the car shadow renderer owned by the Stage at +0x20ec
 * (0x330 bytes, vtable 0x4e1fc8), its software scan converter and the file statics.
 * Map: analysis/range-46fdf0.md.
 * Include after rallytrophy.h, race.h, car_particles.h, car_debris.h and snow_fall.h. */
#ifndef PARALLEL_SHADOW_H
#define PARALLEL_SHADOW_H

// Abstract base with vtable 0x4e1fb4 (slot 0 the scalar deleting destructor 0x46fe90, slot 1
// _purecall). The destructor body 0x46fe80 is emitted out of line without callers. The real
// name is unknown.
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

// A clear colour passed by value to the renderer (empty ctor/dtor: gives its users an EH state).
#include "color_f.h"

struct ShadowMesh;

#include "scene_object.h"
#include "view_frustum.h"

// The casters are ModelObjects: mesh list nodes MeshNode, meshes MeshChunk, face table MeshTriangleCache::records.

// The shadow plane state written by Prepare (0x470940) and read by the back ends and ProjectMeshes
// (original statics at 0x509500-0x5096f8).
extern Vec3 g_shadowAxisY;  // 0x509560
extern Vec3 g_shadowAxisX;  // 0x509570

extern SceneTransform g_shadowCarWorld;  // 0x5095c0
extern SceneTransform g_shadowObjectToLight;  // 0x509600
extern SceneTransform g_shadowViewInverse;  // 0x509640
extern SceneTransform g_shadowView;  // 0x509680
extern float g_shadowScaleY;  // 0x5096d4
extern float g_shadowScaleX;  // 0x5096d8
extern float g_shadowHalfHeight, g_shadowHalfWidth;  // 0x5096dc, 0x5096e0

// Not the Vec3: with its constructor g_shadowAxes gets an initialiser function, which the original does not have.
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

class ParallelShadow : public SceneNode {
public:
    ParallelShadow();                  // 0x4703c0
    virtual ~ParallelShadow();         // 0x470560 (scalar deleting dtor 0x470540)
    void Create(RenderDevice* device, int size); // 0x470610: allocate the shadow texture (hardware target or system memory)
    virtual void Render(RenderDevice* device, Camera* camera); // 0x4708e0 (slot 5)
    // The fourth parameter is the lead caster (Car::DrawCar passes the car body or its caster copy; Prepare hands it
    // on to RenderToTexture / RasteriseSoftware as their lead).
    void Prepare(RenderDevice* device, void* unused, DrawContext* context, ModelObject* lead, int unused2); // 0x470940
    void RasteriseSoftware(ModelObject* lead);   // 0x471650: software back end
    void RenderToTexture(ModelObject* lead);     // 0x4717e0: hardware back end
    void ProjectMeshes(ModelObject* caster);     // 0x471ab0
    void RasteriseObject(ModelObject* obj);      // 0x4721b0
    void DrawCaster(ModelObject* caster);        // 0x472bb0
    void SetLightMatrix(const float* m);          // 0x472c20
    void SetCaster(ModelObject* caster, int index); // 0x472c40

    ModelObject* casters[4];           // 0x124
    Sprite shadowMaterial;             // 0x134: the shadow texture ("ParallelShadow") as a material
    VidImage* surface;            // 0x208: locked system texture (software back end)
    Texture* sysTexture;               // 0x20c: system-memory texture ("sys")
    SceneTransform lightMatrix;               // 0x210: SetLightMatrix copy (rows right/up/forward)
    MeshChunk* mesh;                        // 0x250
    int format;                        // 0x254: texture format 1..6, 7
    Sprite casterMaterial;             // 0x258: material of the hardware pass; its unk60[0..2] (0x2b8) is the shadow colour, 0..1
    BYTE is32bit;                      // 0x32c: the software path writes 32-bit pixels (formats 4 and 7)
    BYTE ready;                        // 0x32d: Create succeeded
    BYTE unk32e[2];

    Vec3& LightRow(int i) { return lightMatrix.Row(i); } // rows right/up/forward (row 2 = light direction)
};

void FillTriangle(ProjVertex** tri);      // 0x472710 (cdecl, 16-bit pixels)
void StepEdgeA();                         // 0x4728b0: advance the edge that walks the triangle forwards
void StepEdgeB();                         // 0x472970: advance the edge that walks it backwards
void FillTriangleFlat(ProjVertex** tri);  // 0x472a30 (cdecl, 32-bit pixels)

void BuildColourLuts(const Vec3* light); // 0x4701b0

// An inline function of a header of the game's units: 0x472c90 stands behind the guard of parallel_shadow.cpp;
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
