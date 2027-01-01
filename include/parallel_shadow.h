// ParallelShadow, the car shadow renderer owned by Car, with its software scan converter and file statics.
// Include after rallytrophy.h, race.h, car_particles.h, car_debris.h and snow_fall.h.
#ifndef PARALLEL_SHADOW_H
#define PARALLEL_SHADOW_H

// The abstract base of ParallelShadow. Its real name is unknown.
#include "stage_animator.h"
#include "model_object.h"
#include "model_triangle_cache.h"

// A projected shadow vertex (0x14 bytes).
struct ProjVertex {
    ProjVertex() {}
    ~ProjVertex() {}
    float x;                           // 0x00: shadow-plane x
    float y;                           // 0x04: shadow-plane y, non-negative
    int fx;                            // 0x08: x in 16.16 fixed point
    int fy;                            // 0x0c: y in 16.16 fixed point
    int visited;                       // 0x10: projected this frame
    int yBits() const { return *(const int*)&y; }
};

// A clip plane: normal and distance.

// The color lookup tables built by BuildColourLuts from a light color, read by the car code and by ProjectMeshes.
struct ShadowLight {
    ShadowLight() {}
    ~ShadowLight() {}
    float r, g, b, average;
};
extern ShadowLight g_shadowLight;      // 0x561af8
extern BYTE g_shadowLutR[256];         // 0x5619f8
extern BYTE g_shadowLutG[256];         // 0x5618f8
extern BYTE g_shadowLutB[256];         // 0x5617f8

// A clear color passed by value to the renderer.
#include "color_f.h"

struct ReflectionMesh;

#include "scene_object.h"
#include "view_frustum.h"

// The casters are ModelObjects.

// The shadow plane state that Prepare writes and the back ends and ProjectMeshes read.
extern Vec3 g_shadowAxisY;  // 0x509560
extern Vec3 g_shadowAxisX;  // 0x509570

extern SceneTransform g_shadowCarWorld;  // 0x5095c0
extern SceneTransform g_shadowObjectToLight;  // 0x509600
extern SceneTransform g_shadowViewInverse;  // 0x509640
extern SceneTransform g_shadowView;  // 0x509680
extern float g_shadowScaleY;  // 0x5096d4
extern float g_shadowScaleX;  // 0x5096d8
extern float g_shadowHalfHeight, g_shadowHalfWidth;  // 0x5096dc, 0x5096e0

// Not a Vec3: a constructor would give g_shadowAxes an initializer that the original doesn't have.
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

// State of the scan converter, written by the software back end.
extern ProjVertex* g_tri[3];           // 0x5094d0: the three projected vertices of the current triangle
extern int g_fillColor32;              // 0x509530
extern WORD g_fillColor16;             // 0x509534
extern int g_pitch;                    // 0x509538
extern BYTE* g_scanline;               // 0x50953c

// Shadow transform used by the rasterizer.
extern SceneTransform g_shadowLightToObject;  // 0x509580
extern ProjVertex g_proj[0x4000];      // 0x5096f8

class ParallelShadow : public SceneNode {
public:
    ParallelShadow();                  // 0x4703c0
    virtual ~ParallelShadow();         // 0x470560 (scalar deleting dtor 0x470540)
    void Create(RenderDevice* device, int size); // 0x470610: allocates the shadow texture
    virtual void Render(RenderDevice* device, Camera* camera); // 0x4708e0 (slot 5)
    // The fourth parameter is the lead caster (the car body or its caster copy).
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
    SceneTransform lightMatrix;               // 0x210: copy set by SetLightMatrix (rows right, up, forward)
    MeshChunk* mesh;                        // 0x250
    int format;                        // 0x254: texture format 1..6, 7
    Sprite casterMaterial; // 0x258: material of the hardware pass; emissive[0..2] is the shadow color, 0 to 1
    BYTE is32bit;                      // 0x32c: the software path writes 32-bit pixels (formats 4 and 7)
    BYTE ready;                        // 0x32d: Create succeeded
    BYTE unk32e[2];

    Vec3& LightRow(int i) { return lightMatrix.Row(i); } // rows right/up/forward (row 2 = light direction)
};

void FillTriangle16(ProjVertex** tri);    // 0x472710: 16-bit pixels
void StepEdgeA();                         // 0x4728b0: advance the edge that walks the triangle forwards
void StepEdgeB();                         // 0x472970: advance the edge that walks it backwards
void FillTriangle32(ProjVertex** tri);    // 0x472a30: 32-bit pixels

void BuildColourLuts(const Vec3* light); // 0x4701b0

// The definition is here so that it ends up where the original has it; code of the engine doesn't see its body.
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
