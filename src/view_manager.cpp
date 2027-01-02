// For Stage::FindCameraZone and CollectInSphere.
#include "stage.h"
#include <string>
#include "car.h"
#include "race.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include "car_setup.h"
#include "camera_preset.h"
#include "config_type.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "x87_xform.h"
#include "x87_cross.h"

// The nine camera presets.
CameraPreset CameraTable::presets[9];

// The configured in-car look-at.
Vec3 g_hoodCameraLookAt;   // 0x508c98


void G1_ConstructPtr(Car** p, Car* const& v); // 0x403140 (std::_Construct, cdecl)

// Initializers and destructors of the two file-scope statics.

// FUNCTION: RALLYTROPHY 0x4563e0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x4563f0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x456410
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x456420
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x456450
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x456460
// SYMBOL: _$E25

// FUNCTION: RALLYTROPHY 0x456470
// SYMBOL: _$E27

// FUNCTION: RALLYTROPHY 0x456480
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x456490
// SYMBOL: ??0ViewManager@@QAE@XZ
ViewManager::ViewManager()
{
    localPlayer = 1;
    target = 0;
    stage = 0;
    view = 0;
    reset = 1;
    autoZone = 0;
    zone = 0;
    candidateZone = 0;
    candidateFrames = 0;
    buffer.Reserve(0x400);
    g_hoodCameraLookAt.Set(0.0f, -0.1f, 10.0f);
}
// Scalar deleting destructor (vtable slot 0).
// FUNCTION: RALLYTROPHY 0x456600
// SYMBOL: ??_GViewManager@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x456620
ViewManager::~ViewManager()
{
}

// Sets the followed Car and Stage; the previous Car leaves the cockpit view.
// FUNCTION: RALLYTROPHY 0x456660
void ViewManager::SetTarget(Car* car, Stage* s)
{
    if (target && car != target)
        target->SetCockpitView(0);
    if (!localPlayer && view == 8)
        view = 7;
    target = car;
    stage = s;
}

// Places the camera at the preset of the current view and restarts the smoothing.
// FUNCTION: RALLYTROPHY 0x4566e0
void ViewManager::PlaceCamera()
{
    CarBody* body = target->body;
    GetPresetPosition((float*)&look, (float*)&eye);
    smoothLook = look - body->position;
    smoothEye = eye - body->position;
    reset = 1;
    UpdatePose(0);
}

// Selects the camera view 0..8, or -1 for the automatic zone-driven selection.
// FUNCTION: RALLYTROPHY 0x456780
void ViewManager::SelectView(int v)
{
    if (v == -1) {
        autoZone = 1;
        zone = 0;
        candidateZone = 0;
        if (!localPlayer && view == 8)
            view = 7;
    } else {
        autoZone = 0;
        zone = 0;
        candidateZone = 0;
        view = v;
        PlaceCamera();
        if (v == 8 && target) {
            target->SetCockpitView(1);
            goto done;
        }
    }
    if (target)
        target->SetCockpitView(0);
done:
    hasPrevious = 0;
    reset = 1;
}

// Follow step, every 4 ms car step: eases the smoothed eye and look offsets (relative to the car) toward those of the
// preset by 1 - stiffness^dt, then places the camera at the car position plus these offsets. Does nothing while a zone
// camera is active.
// The two statements that compute dt matter for the match.
// FUNCTION: RALLYTROPHY 0x456820
// History: analysis/history/view_manager.md
void ViewManager::UpdateFollowCamera(float dt)
{
    CarBody* body = target->body;
    if (!autoZone || !zone) {
        Vec3 l, e;
        GetPresetPosition((float*)&l, (float*)&e);
        float stiffness = CameraTable::presets[view].stiffness;
        dt = (float)pow(stiffness, dt);
        dt = 1.0f - dt;
        Vec3* pos = &body->position;
        l -= *pos;
        e -= *pos;
        smoothLook += (l - smoothLook) * dt;
        smoothEye += (e - smoothEye) * dt;
        look = *pos + smoothLook;
        eye = *pos + smoothEye;
    }
}

// With the automatic camera, finds the camera zone at the car position and switches to it after it has been found for
// more than five frames (without a zone: to a random preset).
// FUNCTION: RALLYTROPHY 0x4569e0
void ViewManager::UpdateZone()
{
    if (autoZone) {
        CarBody* body = target->body;
        Vec3 position(body->position);
        Camera* z = stage->FindCameraZone(&position.x);
        if (z != zone) {
            if (z != candidateZone) {
                candidateFrames = 0;
            } else if (++candidateFrames > 5) {
                reset = 1;
                hasPrevious = 0;
                zone = z;
                candidateFrames = 0;
                if (z == 0) {
                    if ((rand() & 0xff) > 0x80)
                        view = 8;
                    else
                        view = rand() % 9;
                    if (!localPlayer && view == 8)
                        view = 7;
                    PlaceCamera();
                } else {
                    autoFov = z->autoFov;
                }
            }
            candidateZone = z;
        }
    }
}

// Near planes of the camera modes.
static const float G2_kNearRigid = 0.1f;   // 0x4e1b48
static const float G2_kNearCockpit = 0.15f; // 0x4e1b4c
static const float G2_kNearMount = 0.3f;   // 0x4e1b50
static const float kDegToRad = 0.017453292f; // 0x4e1b54
static const char kCameraConfigFile[] = "data/settings/camera.txt";  // 0x4e1b58

// Runs the full camera step for the current view: zone, chase, cockpit, mounted and look-at cameras.
// FUNCTION: RALLYTROPHY 0x456b10
// History: analysis/history/view_manager.md
void ViewManager::UpdatePose(float dt)
{
    frameTime = dt;
    previousPosition = position;
    previous = local;
    if (reset) {
        hasPrevious = 0;
        reset = 0;
    } else {
        hasPrevious = 1;
    }
    Car* car = target;
    if (car) {
        int cockpit = 0;
        if (zone == 0 && view == 8) {
            cockpit = 1;
        }
        car->SetCockpitView(cockpit);
    }
    if (zone) {
        // A stage camera zone: follow the car with the zone's own camera.
        CarBody* body = car->body;
        Vec3 point(body->ownBounds.center);
        point.z = body->ownBounds.max.z * 0.75f + body->ownBounds.min.z * 0.25f;
        point.y = body->ownBounds.max.y * 0.8f + body->ownBounds.min.y * 0.2f;
        X87XformT(&look.x, &point.x, &body->local.Row(0).x, &body->position.x);
        eye = zone->position;
        fov = zone->Fov();
        if (autoFov) {
            Vec3 d = look;
            d -= eye;
            float angle = d.Length();
            if (angle > 1.0f) {
                angle = target->body->ownBounds.radius * 3.0f / angle * 1.5707964f;
                if (angle > fov) {
                    angle = fov;
                } else if (angle < 0.28274336f) {
                    angle = 0.28274336f;
                }
                fov = angle;
            } else {
                fov = 0.28274336f;
            }
        }
        if (!zone->flag) {
            memcpy(local.m, zone->local.m, sizeof(zone->local.m));
            position = zone->position;
            goto finish;
        }
    } else {
        fov = CameraTable::presets[view].fov;
        if (view < 6) {
            // Chase cameras: keep the camera position clear of the track geometry (ray cast).
            CarBody* body = car->body;
            Vec3 p0;
            X87XformT(&p0.x, &body->ownBounds.center.x, &body->local.Row(0).x, &body->position.x);
            // Declaring d, lo, hi and hit first and assigning them later matters for the match.
            // History: analysis/history/view_manager.md
            Vec3 d;
            d = eye;
            d -= p0;
            // fakematch: 2026-12-28: two statements, as `e` below; `Vec3 c = d * 0.5f;` is 11 bytes shorter, `e = hit - p0;`
            // 16 longer. The original calls neither of the two operators, which are out of line, here.
            Vec3 c = d;
            c *= 0.5f;
            c += p0;
            SceneSphere sph;
            sph.center = c;
            sph.radius = d.Length() * 0.5f;
            Vec3 lo;
            Vec3 hi;
            lo = eye;
            hi = eye;
            for (int i = 0; i < 3; i++) {
                float a = eye[i] - 0.1f;
                float b = eye[i] + 0.1f;
                if (a < lo[i]) {
                    lo[i] = a;
                }
                if (b > hi[i]) {
                    hi[i] = b;
                }
                a = p0[i] - 0.1f;
                b = p0[i] + 0.1f;
                if (a < lo[i]) {
                    lo[i] = a;
                }
                if (b > hi[i]) {
                    hi[i] = b;
                }
            }
            TriCollector* trace = &buffer;
            trace->Reset();
            trace->SetBox(lo, hi);
            buffer.SetSphere(&sph);
            stage->CollectInSphere(trace, &sph);
            float t = trace->Cast(0.1f, &p0, &d, 0, 0);
            if (t < 0.999f) {
                Vec3 hit;
                Vec3 e;
                hit = p0;
                hit += d * t;
                hit.y = eye.y;
                e = hit;
                e -= p0;
                if (trace->Cast(0.1f, &p0, &e, 0, 0) < 0.999f) {
                    eye = p0;
                    eye += d * t;
                } else {
                    eye = hit;
                }
            }
        }
        if (view == 8) {
            // Cockpit view: the head moves with the car's acceleration.
            CarBody* body = target->body;
            Vec3 p = CameraTable::presets[8].position;
            p.x -= target->cockpitCameraSway.x * 0.024f;
            p.y -= target->cockpitCameraSway.y * 0.027f;
            p.z -= target->cockpitCameraSway.z * 0.024f;
            X87XformT(&position.x, &p.x, &body->local.Row(0).x, &body->position.x);
            memcpy(local.m, body->local.m, sizeof(local.m));
            Vec3 n = -target->cockpitCameraSway;
            n.x *= 0.1f;
            n.y = 1.0f;
            n.z = n.z * 0.05f + 0.02f;
            n *= 1.0f / n.Length();
            SceneTransform rows;
            // The scope of f matters for the match.
            // History: analysis/history/view_manager.md
            {
                Vec3 f(0.0f, 0.0f, 1.0f);
                X87Cross(&rows.Row(0).x, &n.x, &f.x);
            }
            rows.Row(1) = n;
            X87Cross(&rows.Row(2).x, &rows.Row(0).x, &rows.Row(1).x);
            local.Multiply(&rows);
            nearPlane = G2_kNearCockpit;
            return;
        }
        if (view == 7) {
            // Mounted camera 2: fixed offset from the car.
            CarBody* body = target->body;
            Vec3 q = CameraTable::presets[7].position;
            X87XformT(&position.x, &q.x, &body->local.Row(0).x, &body->position.x);
            memcpy(local.m, body->local.m, sizeof(local.m));
            nearPlane = G2_kNearMount;
            return;
        }
        if (view == 6) {
            // Rigid mounted camera that looks at the car's target point.
            CarBody* body = target->body;
            X87XformT(&position.x, &CameraTable::presets[6].position.x, &body->local.Row(0).x, &body->position.x);
            // This store comes before the rows; the order matters for the match.
            nearPlane = G2_kNearRigid;
            Vec3& right = local.Row(0);
            Vec3& up = local.Row(1);
            Vec3& forward = local.Row(2);
            forward = look;
            forward -= position;
            forward *= 1.0f / forward.Length();
            float dot = forward.Dot(body->local.Row(1));
            if ((float)fabs(dot) < 0.9f) {
                X87Cross(&right.x, &body->local.Row(1).x, &forward.x);
                right *= 1.0f / right.Length();
            } else if (dot < 0.0f) {
                X87Cross(&right.x, &body->local.Row(2).x, &forward.x);
            } else {
                X87Cross(&right.x, &((const Vec3&)-body->Forward()).x, &forward.x);
            }
            X87Cross(&up.x, &forward.x, &right.x);
            return;
        }
    }
    // Look-at camera: right = up x forward, up = forward x right.
    {
        position = eye;
        Vec3& right = local.Row(0);
        Vec3& up = local.Row(1);
        Vec3& forward = local.Row(2);
        Vec3 worldUp(0.0f, 1.0f, 0.0f);
        forward = look;
        forward -= position;
        forward *= 1.0f / forward.Length();
        X87Cross(&right.x, &worldUp.x, &forward.x);
        right *= 1.0f / right.Length();
        X87Cross(&up.x, &forward.x, &right.x);
    }
finish:
    nearPlane = G2_kNearMount;
}


// Keys of camera.txt (0x4fa8f0, 9 cameras x 4 keys).
ConfigKey G3CameraKeys[36] = {
    { "Camera1LookAt", CONFIG_VECTOR3 },
    { "Camera1Position", CONFIG_VECTOR3 },
    { "Camera1Stiffness", CONFIG_FLOAT },
    { "Camera1Fov", CONFIG_FLOAT },
    { "Camera2LookAt", CONFIG_VECTOR3 },
    { "Camera2Position", CONFIG_VECTOR3 },
    { "Camera2Stiffness", CONFIG_FLOAT },
    { "Camera2Fov", CONFIG_FLOAT },
    { "Camera3LookAt", CONFIG_VECTOR3 },
    { "Camera3Position", CONFIG_VECTOR3 },
    { "Camera3Stiffness", CONFIG_FLOAT },
    { "Camera3Fov", CONFIG_FLOAT },
    { "Camera4LookAt", CONFIG_VECTOR3 },
    { "Camera4Position", CONFIG_VECTOR3 },
    { "Camera4Stiffness", CONFIG_FLOAT },
    { "Camera4Fov", CONFIG_FLOAT },
    { "Camera5LookAt", CONFIG_VECTOR3 },
    { "Camera5Position", CONFIG_VECTOR3 },
    { "Camera5Stiffness", CONFIG_FLOAT },
    { "Camera5Fov", CONFIG_FLOAT },
    { "Camera6LookAt", CONFIG_VECTOR3 },
    { "Camera6Position", CONFIG_VECTOR3 },
    { "Camera6Stiffness", CONFIG_FLOAT },
    { "Camera6Fov", CONFIG_FLOAT },
    { "Camera7LookAt", CONFIG_VECTOR3 },
    { "Camera7Position", CONFIG_VECTOR3 },
    { "Camera7Stiffness", CONFIG_FLOAT },
    { "Camera7Fov", CONFIG_FLOAT },
    { "Camera8LookAt", CONFIG_VECTOR3 },
    { "Camera8Position", CONFIG_VECTOR3 },
    { "Camera8Stiffness", CONFIG_FLOAT },
    { "Camera8Fov", CONFIG_FLOAT },
    { "Camera9LookAt", CONFIG_VECTOR3 },
    { "Camera9Position", CONFIG_VECTOR3 },
    { "Camera9Stiffness", CONFIG_FLOAT },
    { "Camera9Fov", CONFIG_FLOAT },
};

// Gets the point looked at and the camera position of the current preset in world space. View 6 is fixed to the car;
// the others follow only its heading. Without a car, it looks from the origin along z.
// The Vec3 forward and the X() / Z() accessors matter for the match.
// FUNCTION: RALLYTROPHY 0x4578c0
// History: analysis/history/view_manager.md
void ViewManager::GetPresetPosition(float* look, float* eye)
{
    Car* car = target;
    if (car == 0) {
        look[0] = 0;
        look[1] = 0;
        look[2] = 100.0f;
        eye[0] = 0;
        eye[1] = 0;
        eye[2] = 0;
        return;
    }
    CarBody* body = car->body;
    if (view == 6) {
        X87XformT(look, &CameraTable::presets[6].lookAt.x, body->local.m, &body->position.x);
        X87XformT(eye, &CameraTable::presets[view].position.x, body->local.m, &body->position.x);
        return;
    }
    Vec3 right;
    Vec3 fwd = body->local.Row(2);
    fwd.y = 0.0f;
    if (fwd.X() * fwd.X() + fwd.Z() * fwd.Z() <= 0.001f) {
        // looking straight up or down: the up axis gives the direction
        if (*(unsigned int*)&body->local.m[9] & 0x80000000) {
            fwd.x = body->local.Row(1).x;
            fwd.z = body->local.Row(1).z;
        } else {
            fwd.x = -body->local.Row(1).x;
            fwd.z = -body->local.Row(1).z;
        }
    }
    fwd *= 1.0f / fwd.Length();
    right.x = fwd.z;
    right.z = -fwd.x;
#define P CameraTable::presets[view]
    look[0] = right.x * P.lookAt.x + fwd.x * P.lookAt.z + body->position.x;
    look[1] = P.lookAt.y + body->position.y;
    look[2] = right.z * P.lookAt.x + fwd.z * P.lookAt.z + body->position.z;
    eye[0] = right.x * P.position.x + fwd.x * P.position.z + body->position.x;
    eye[1] = P.position.y + body->position.y;
    eye[2] = right.z * P.position.x + fwd.z * P.position.z + body->position.z;
#undef P
}

// Loads the nine camera presets from data/settings/camera.txt; the file gives the field of view in degrees.
// FUNCTION: RALLYTROPHY 0x457b10
void LoadCameraPresets()
{
    Config config;
    config.Define(G3CameraKeys, 36);
    if (!config.Load(kCameraConfigFile, true, false, 0)) {
        throw std::runtime_error((std::string("Missing variables in file: ") + kCameraConfigFile).c_str());
    }
// Reads the four settings of one camera.
#define LOAD_CAMERA(n) \
    do { \
        CameraPreset& preset = CameraTable::presets[n - 1]; \
        preset.lookAt = config.GetVector3("Camera" #n "LookAt"); \
        preset.position = config.GetVector3("Camera" #n "Position"); \
        preset.stiffness = config.GetFloat("Camera" #n "Stiffness"); \
        preset.fov = config.GetFloat("Camera" #n "Fov") * kDegToRad; \
    } while (0)
    LOAD_CAMERA(1);
    LOAD_CAMERA(2);
    LOAD_CAMERA(3);
    LOAD_CAMERA(4);
    LOAD_CAMERA(5);
    LOAD_CAMERA(6);
    LOAD_CAMERA(7);
    LOAD_CAMERA(8);
    LOAD_CAMERA(9);
    g_hoodCameraLookAt = CameraTable::presets[6].lookAt;
}

// Sets Camera7 (presets[6], hood view) from the car's hood position: position = pos, look-at = pos + the configured
// Camera7 look-at.
// FUNCTION: RALLYTROPHY 0x458150
// History: analysis/history/view_manager.md
void ViewManager::SetHoodCamera(void* hoodPosition)
{
    const Vec3* pos = (const Vec3*)hoodPosition;
    // Copying whole vectors through the table matters for the match.
    CameraTable::presets[6].position = *pos;
    CameraTable::presets[6].lookAt = *pos;
    CameraTable::presets[6].lookAt += g_hoodCameraLookAt;
}


// FUNCTION: RALLYTROPHY 0x4581c0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x4581e0
// SYMBOL: _$E34
