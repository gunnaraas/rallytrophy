// CarRain: rain drops running over the car body, owned by the Car at +0x2008 (0x300 bytes, vtable 0x4e1f3c). Include
// after rallytrophy.h, race.h, car_particles.h, tex_scroller.h and window_rain.h.
#ifndef CAR_RAIN_H
#define CAR_RAIN_H

// One drop (0x18 bytes).
struct CarDrop {
    CarDrop() {}
    ~CarDrop() {}
    float phase;                       // 0x00: 0..1, the drop respawns when it reaches 1
    float size;                        // 0x04
    Vec3 pos;                          // 0x08: vertex of one of the three rain meshes
    SceneTransform* matrix;            // 0x14: the live matrix that places the vertex
};

class CarRain : public SceneNode {
public:
    CarRain(int dropCount);            // 0x46d830 (scalar deleting dtor 0x46dc50)
    ~CarRain();                        // 0x46dc70
    void Init(RainModelFile* scene);   // 0x46dd80
    void SetBounds(SceneNode* body, SceneNode* trunk, SceneNode* hood); // 0x46e1a0
    void Update(float dt);             // 0x46e2d0
    virtual void Render(RenderDevice* device, Camera* camera); // 0x46e430
    virtual void Draw(RenderDevice* device, Camera* camera, class DrawQueue* queue) { Render(device, camera); } // 0x477080
    void Respawn(CarDrop* drop);

    Sprite* texture;                   // 0x124: set by Car::AttachStage (base setter 0x4b2b30)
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
    // These nine must stay separate members, not arrays, for the match.
    SceneTransform liveBody;           // 0x150: matrices of this frame
    SceneTransform liveHood;           // 0x190
    SceneTransform liveTrunk;          // 0x1d0
    SceneTransform savedBody;          // 0x210: matrices of the rain meshes (hood and trunk start as identity)
    SceneTransform savedHood;          // 0x250
    SceneTransform savedTrunk;         // 0x290
    Vec3 bodyPos;                      // 0x2d0: translations of the rain meshes
    Vec3 hoodPos;                      // 0x2dc
    Vec3 trunkPos;                     // 0x2e8
    SceneNode* bodyObject;         // 0x2f4
    SceneNode* hoodObject;         // 0x2f8
    SceneNode* trunkObject;        // 0x2fc
};

#endif
