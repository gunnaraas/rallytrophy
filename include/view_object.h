#ifndef VIEW_OBJECT_H
#define VIEW_OBJECT_H

#include "scene_object.h"

// The engine's camera node (SceneNode type 3; ctor 0x4b77b0, vtable 0x4e29c8, dtor 0x4b78e0, 0x1cc bytes;
// ModelFile::ReadCamera 0x4b18b0 creates it). previous / basis are SceneTransform like SceneNode's local and world;
// SceneNode::UpdateWorldTransforms copies basis over both.
//
// Its world matrix (SceneNode::world, 0x60) is the view; rows right / up / forward and the eye
// position (the translation row). The camera step (ViewManager::UpdatePose) keeps the previous frame's pose at
// 0x134..0x183 and the frame time at 0x1c4; the particle and rain renderers stretch their sprites along that motion.
class Camera : public SceneNode {
public:
    Camera();                       // 0x4b77b0
    virtual ~Camera();              // 0x4b78e0 (scalar deleting destructor 0x4b78c0)
    void UpdateBasis();             // 0x4b78f0
    Vec3& Right() { return world.Row(0); }   // 0x60: camera x axis
    Vec3& Up() { return world.Row(1); }      // 0x70: camera y axis
    Vec3& Forward() { return world.Row(2); } // 0x80: camera z axis
    // The projection getters (Stage::RenderSky passes them to the device: fld / fstp argument copies, where a plain member read is an
    // integer move).
    float NearPlane() { return nearPlane; }
    float FarPlane() { return farPlane; }
    // The local keeps the returned value a float copy (the original's fld / fstp in ViewManager::UpdatePose, where it is assigned to a
    // variable). In Stage::RenderSky's arguments both forms give the same bytes, so the other two getters show nothing either way.
    float Fov()
    {
        float value = fov;
        return value;
    }
    // Inferred inline call sites of RaceSession::Run / RunAttract (include/game_state.h); the names are ours.
    void SetNearPlane(float distance) { nearPlane = distance; }
    void SetFarPlane(float distance) { farPlane = distance; }
    void SetFov(float angle) { fov = angle; }
    float nearPlane;                // 0x124
    float farPlane;                 // 0x128
    float fov;                      // 0x12c
    int autoFov;                    // 0x130: nonzero = the field of view follows the target distance (ViewManager::UpdatePose);
                                    //        copied from the stage camera zone (ViewManager::UpdateZone)
    int hasPrevious;                // 0x134: the previous-frame pose below is valid (cleared when the camera is reset)
    Vec3 previousPosition;          // 0x138: last frame's position
    SceneTransform previous;        // 0x144: last frame's matrix (identity by the ctor)
    SceneTransform basis;           // 0x184
    float frameTime;                // 0x1c4: the frame time of the camera step (the renderers' sprite stretch scale)
    unsigned char flag;             // 0x1c8: 1 by the ctor; a stage camera zone with 0 keeps its own fixed pose
};

#endif
