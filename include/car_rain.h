/* CarRain (0x46d830-0x46e84f): rain drops running over the car body, owned by the Viewport at
 * +0x2008 (0x300 bytes, vtable 0x4e1f3c). Map: analysis/range-46d830.md section 3.
 * Include after rallytrophy.h, race.h, car_particles.h, tex_scroller.h and window_rain.h. */
// Formerly include/unk_46d830.h.
#ifndef CAR_RAIN_H
#define CAR_RAIN_H

// 2026-12-17 (iteration 258): CarMatrix is SceneTransform (include/scene_object.h: the same empty ctor/dtor, each matrix member one
// unwind state of CarRain; Multiply 0x4b55e0 is SceneTransform::Multiply).

// 2026-12-15 (iteration 237): CarBounds is SceneBounds (include/scene_object.h: min a, max b, centre c, radius d, e, flags; the same member-wise
// operator=) and CarPoint its ScenePoint; CarRain's own copy is SceneNode::boundsA.

// A scene object as SetBounds and Render read it: the world matrix at +0x60, the bounds block at +0xa0.
struct CarBodyObject {
    BYTE unk0[0x60];
    SceneTransform world;              // 0x60
    SceneBounds bounds;                // 0xa0
};

// One drop (0x18 bytes, new[] with the empty ctor/dtor folded to 0x490ad0/0x402c90).
struct CarDrop {
    CarDrop() {}
    ~CarDrop() {}
    float phase;                       // 0x00: 0..1, the drop respawns when it reaches 1
    float size;                        // 0x04
    Vec3 pos;                          // 0x08: vertex of one of the three rain meshes
    SceneTransform* matrix;            // 0x14: the live matrix that places the vertex
};

// 2026-12-15 (iteration 237): the base is SceneNode (EffectBase was its stand-in): unk8 is SceneNode::id, bounds (0xa0) is SceneNode::boundsA.
class CarRain : public SceneNode {
public:
    CarRain(int dropCount);            // 0x46d830 (scalar deleting dtor 0x46dc50)
    ~CarRain();                        // 0x46dc70
    void Init(RainScene* scene);       // 0x46dd80
    void SetBounds(CarBodyObject* body, CarBodyObject* trunk, CarBodyObject* hood); // 0x46e1a0
    void Update(float dt);             // 0x46e2d0
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46e430
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // slot 6 (0x477080, folded)
    void Respawn(CarDrop* drop);       // inlined into Init and Update

    Sprite* texture;                   // 0x124: set by the viewport (base setter 0x4b2b30)
    MeshChunk* mesh;                 // 0x128: 4 vertices and 6 indices per drop
    int dropCount;                     // 0x12c
    CarDrop* drops;                    // 0x130
    Vec3* bodyVerts;                   // 0x134: counted copies of the rain_body/hood/trunk vertices
    Vec3* hoodVerts;                   // 0x138
    Vec3* trunkVerts;                  // 0x13c
    int bodyCount;                     // 0x140
    int hoodCount;                     // 0x144
    int trunkCount;                    // 0x148
    int totalCount;                    // 0x14c
    // Nine members with empty ctors/dtors: the nine unwind states of the ctor and dtor (separate
    // members, not arrays, which would use the vector iterators).
    SceneTransform liveBody;           // 0x150: matrices of this frame
    SceneTransform liveHood;           // 0x190
    SceneTransform liveTrunk;          // 0x1d0
    SceneTransform savedBody;          // 0x210: matrices of the rain meshes (hood and trunk start as identity)
    SceneTransform savedHood;          // 0x250
    SceneTransform savedTrunk;         // 0x290
    Vec3 bodyPos;                      // 0x2d0: translations of the rain meshes
    Vec3 hoodPos;                      // 0x2dc
    Vec3 trunkPos;                     // 0x2e8
    CarBodyObject* bodyObject;         // 0x2f4
    CarBodyObject* hoodObject;         // 0x2f8
    CarBodyObject* trunkObject;        // 0x2fc
};

#endif
