#ifndef VIEW_OBJECT_H
#define VIEW_OBJECT_H

#include "scene_object.h"

struct ViewMatrix {
    void ClearOffDiagonal()
    {
        m[1] = m[2] = m[3] = 0;
        m[4] = m[6] = m[7] = 0;
        m[8] = m[9] = m[11] = 0;
        m[12] = m[13] = m[14] = 0;
    }
    void SetIdentityDiagonal() { m[0] = m[5] = m[10] = m[15] = 1; }
    float m[16];
};

// 2026-12-15 (iteration 236): one camera class. ViewObject (the class below, under its old name) is the engine's camera node
// (SceneNode type 3; ctor 0x4b77b0, vtable 0x4e29c8, dtor 0x4b78e0, 0x1cc bytes; ModelFile::ReadCamera 0x4b18b0 creates it).
// Its views were MirrorView (include/unk_481390.h: the rear-view mirror's static 0x509080 and the base of ViewManager), the
// Camera field view of the renderers (include/unk_47c460.h: world rows 0x60..0x90, near / far bits, the previous-frame pose),
// ViewPoint (include/unk_481390.h: position only) and G2_View (src/unk_4563e0.cpp: the camera step's view of ViewManager).
// The class is now Camera (the name the 60 Render / Update parameters already used). Old text:
#if 0
class ViewObject : public SceneNode {
public:
    ViewObject();
    virtual ~ViewObject();
    void UpdateBasis();
    float nearPlane;                // 0x124
    float farPlane;                 // 0x128
    float fov;                      // 0x12c
    int zone;                       // 0x130
    int resetSmoothing;             // 0x134
    float savedPosition[3];         // 0x138
    ViewMatrix previous;            // 0x144
    ViewMatrix basis;               // 0x184
    int stepArg;                    // 0x1c4
    unsigned char flag;             // 0x1c8
};
#endif

// The camera axes as the renderers that copy them read them: Vec3 members at 0x60 / 0x70 (SceneNode::world rows 0 / 1). The original's
// copy `Vec3 right = camera-><row>` compiles to CarRain::Render 0x46e430's bytes only as a direct Vec3 member of the camera pointer:
// Camera::Right() (an inline accessor), a cast float pointer, or a nested rows struct (`camera->world` seen as Vec3 rows) move one fadd
// operand order (4 bytes; not count-driven: k-probes unchanged). Interim view (tagged at its two uses, CarRain::Render and
// CityLight::Render); lead: SceneNode's world matrix declared with Vec3 row members.
// 2026-12-20 (iteration 282): CarRain::Render reads camera->Right() / Up() (exact with its translation row named once); CityLight::Render
// (src/unk_46eec0.cpp) is the one use left.
// 2026-12-20 (iteration 283): CityLight::Render reads camera->Right() / Up() too (bytes unchanged); the view is retired. Old lines (6fad110):
#if 0
struct CameraAxes {
    unsigned char unk0[0x60];
    Vec3 right;                     // 0x60: world row 0
    float rightW;
    Vec3 up;                        // 0x70: world row 1
};
#endif

// The camera: a scene node whose world matrix (SceneNode::world, 0x60) is the view; rows right / up / forward and the eye
// position (the translation row). The camera step (ViewManager::FUN_00456b10) keeps the previous frame's pose at
// 0x134..0x183 and the frame time at 0x1c4; the particle and rain renderers stretch their sprites along that motion.
// 2026-12-18 (iteration 270): the camera step ViewManager::FUN_00456b10 is now named ViewManager::UpdatePose.
class Camera : public SceneNode {
public:
    Camera();                       // 0x4b77b0
    virtual ~Camera();              // 0x4b78e0 (scalar deleting destructor 0x4b78c0)
    void UpdateBasis();             // 0x4b78f0
#if 0 // 2026-12-20 (iteration 281): the rows through SceneTransform::Row (include/scene_object.h). Old lines:
    Vec3& Right() { return *(Vec3*)&world.m[0]; }   // 0x60: camera x axis
    Vec3& Up() { return *(Vec3*)&world.m[4]; }      // 0x70: camera y axis
    Vec3& Forward() { return *(Vec3*)&world.m[8]; } // 0x80: camera z axis
#endif
    Vec3& Right() { return world.Row(0); }   // 0x60: camera x axis
    Vec3& Up() { return world.Row(1); }      // 0x70: camera y axis
    Vec3& Forward() { return world.Row(2); } // 0x80: camera z axis
    // The projection getters (Stage::RenderSky passes them to the device: fld / fstp argument copies, where a plain member read is an
    // integer move).
    float NearPlane() { return nearPlane; }
    float FarPlane() { return farPlane; }
#if 0 // 2026-12-22 (iteration 308): with a local copy (see below). Old line:
    float Fov() { return fov; }
#endif
    // The local keeps the returned value a float copy (the original's fld / fstp in ViewManager::UpdatePose, where it is assigned to a
    // variable). In Stage::RenderSky's arguments both forms give the same bytes, so the other two getters show nothing either way.
    float Fov()
    {
        float value = fov;
        return value;
    }
    // 2026-12-24 (iteration 343): inferred inline call sites of RaceSession::Run / RunAttract (include/game_state.h); the names are ours.
    void SetNearPlane(float distance) { nearPlane = distance; }
    void SetFarPlane(float distance) { farPlane = distance; }
    void SetFov(float angle) { fov = angle; }
    float nearPlane;                // 0x124
    float farPlane;                 // 0x128
    float fov;                      // 0x12c
    int autoFov;                    // 0x130: nonzero = the field of view follows the target distance (ViewManager::FUN_00456b10);
                                    //        copied from the stage camera zone (ViewManager::UpdateZone)
                                    //        (2026-12-18, iteration 270: FUN_00456b10 is now UpdatePose)
    int hasPrevious;                // 0x134: the previous-frame pose below is valid (cleared when the camera is reset)
    Vec3 previousPosition;          // 0x138: last frame's position
                                    //        (2026-12-24, iteration 335: was float[3]; previous lines: commit a23fb416)
    ViewMatrix previous;            // 0x144: last frame's matrix (identity by the ctor)
    ViewMatrix basis;               // 0x184
    float frameTime;                // 0x1c4: the frame time of the camera step (the renderers' sprite stretch scale)
    unsigned char flag;             // 0x1c8: 1 by the ctor; a stage camera zone with 0 keeps its own fixed pose
};

#endif
