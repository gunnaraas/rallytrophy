// ViewManager camera file (0x4563e0-0x4581ef, module end 0x4581c0): the camera preset table, the ViewManager
// constructor/destructor and its per-frame helpers, the camera step, the camera offsets, the preset loader. Map:
// analysis/range-4563e0.md section 1; layout: ViewManager in include/race.h, CameraPreset in
// include/camera_preset.h.
// The full Stage first (Stage::FindCameraZone / CollectInSphere).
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

// The nine camera presets (static array with an empty constructor and destructor).
CameraPreset CameraTable::presets[9];

// The configured in-car look-at. As a Vec3 it has an empty constructor and an empty destructor: 0x456460 and 0x456480.
Vec3 g_hoodCameraLookAt;   // 0x508c98


// std::_Construct for a Car*; nothing here uses the declaration.
void G1_ConstructPtr(Car** p, Car* const& v); // 0x403140 (std::_Construct, cdecl)

// Compiler-generated pieces of the two file-scope statics (four per static: init-table wrapper, constructor,
// atexit registration, destructor thunk). Symbols: objdump -t.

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
// FUNCTION: RALLYTROPHY 0x456600
// SYMBOL: ??_GViewManager@@UAEPAXI@Z
// Scalar deleting destructor (vtable slot 0).

// FUNCTION: RALLYTROPHY 0x456620
ViewManager::~ViewManager()
{
}

// FUNCTION: RALLYTROPHY 0x456660
// Sets the followed Car and Stage; the previous Car leaves the cockpit view.
void ViewManager::SetTarget(Car* car, Stage* s)
{
    if (target && car != target)
        target->SetCockpitView(0);
    if (!localPlayer && view == 8)
        view = 7;
    target = car;
    stage = s;
}

// FUNCTION: RALLYTROPHY 0x4566e0
// Places the camera at the preset of the current view and restarts the smoothing.
void ViewManager::PlaceCamera()
{
    CarBody* body = target->body;
    GetPresetPosition((float*)&look, (float*)&eye);
    smoothLook = look - body->position;
    smoothEye = eye - body->position;
    reset = 1;
    UpdatePose(0);
}

// FUNCTION: RALLYTROPHY 0x456780
// Selects the camera view 0..8, or -1 for the automatic zone-driven selection.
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

// FUNCTION: RALLYTROPHY 0x456820
// Follow step (every 4 ms car step): eases the smoothed eye/look offsets towards the preset's offsets (relative to the car) by
// 1 - stiffness^dt, then places the camera at the car position plus the smoothed offsets.
// Keep `dt = (float)pow(stiffness, dt); dt = 1.0f - dt;` as two statements: it moves the scheduler's `push ebp` slot.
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

// FUNCTION: RALLYTROPHY 0x4569e0
// Zone scan: with the automatic camera, finds the camera zone at the car position and, after the same zone has been
// seen for more than five frames, switches to it (no zone: a random preset).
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

// Near planes of the camera modes: file-scope constants (loaded from memory in the original).
static const float G2_kNearRigid = 0.1f;   // 0x4e1b48
static const float G2_kNearCockpit = 0.15f; // 0x4e1b4c
static const float G2_kNearMount = 0.3f;   // 0x4e1b50
static const float kDegToRad = 0.017453292f; // 0x4e1b54 (named; the literal is at 0x4e1e84)
static const char kCameraConfigFile[] = "data/settings/camera.txt";  // 0x4e1b58: a constant array, in .rdata

// sqrtf as in G2_UnitDir.
// fakematch: 2026-12-25 (iteration 361, untagged until now): the order of the sum is for the bytes only; with MatrixRow::Normalize 112 bytes of UpdatePose differ
// (9 lines, all from this sum: x, y, z in place of z, x, y).
inline void G2_NormalizeZXY(float* p)
{
    float z = p[2];
    float y = p[1];
    float x = p[0];
    float s = z * z;
    s = x * x + s;
    s = y * y + s;
    float inv = 1.0f / sqrtf(s);
    p[0] *= inv;
    p[1] *= inv;
    p[2] *= inv;
}

// The unit direction from `to` towards `from` written into a matrix row (row = from - to, normalised). View 6 and the look-at tail
// both build their forward row this way (row2 = look - position): as one shared inline function the two expansions give the
// frame of the original (the this home at [ebp-0x1c], the three asm-operand slot groups at -0x10 / -0x14 / -0x18).
// Each component of the difference is a local that is stored and then used for the length, and the normalisation is written out
// here: named locals sort after inv, temps before it (key 0x10000 + 32 * number against 64 * number), which gives the original's
// `fld inv; fmul y` and its -0x10 / -0x20 slots. sqrtf as Normalize of the exact Sky::Update: one x87 copy entry more, which
// places the load of `position` in view 6.
inline void G2_UnitDir(float* row, const Vec3& from, const Vec3& to)
{
    row[0] = from.x;
    row[1] = from.y;
    row[2] = from.z;
    float x = row[0] - to.x;
    row[0] = x;
    float y = row[1] - to.y;
    row[1] = y;
    float z = row[2] - to.z;
    row[2] = z;
    float len = sqrtf(x * x + y * y + z * z);
    float inv = 1.0f / len;
    row[0] *= inv;
    row[1] *= inv;
    row[2] *= inv;
}

// FUNCTION: RALLYTROPHY 0x456b10
// What makes it match is described at G2_UnitDir, the rows and the collision query.
// History: analysis/history/view_manager.md
void ViewManager::UpdatePose(float dt)
{
    float* matrix = local.m;
    frameTime = dt;
    float* pos = &position.x;
    // fakematch: 2026-12-28 (untagged until now): by component; `previousPosition = position;` gives 2 differing bytes.
    previousPosition.x = pos[0];
    previousPosition.y = pos[1];
    previousPosition.z = pos[2];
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
        Vec3 local(body->ownBounds.center);
        local.z = body->ownBounds.max.z * 0.75f + body->ownBounds.min.z * 0.25f;
        local.y = body->ownBounds.max.y * 0.8f + body->ownBounds.min.y * 0.2f;
        X87XformT(&look.x, &local.x, body->local.m, &body->position.x);
        eye = zone->position;
        // fakematch: 2026-12-28: the local; zone->Fov() at each use gives 3493 bytes instead of 3489.
        float zoneFov = zone->Fov();
        // Read after the look copy.
        fov = zoneFov;
        if (autoFov) {
            Vec3 d(look);
            d -= eye;
            float angle = d.Length();
            if (angle > 1.0f) {
                angle = target->body->ownBounds.radius * 3.0f / angle * 1.5707964f;
                if (angle > zoneFov) {
                    angle = zoneFov;
                } else if (angle < 0.28274336f) {
                    angle = 0.28274336f;
                }
                fov = angle;
            } else {
                fov = 0.28274336f;
            }
        }
        if (!zone->flag) {
            memcpy(matrix, zone->local.m, sizeof(zone->local.m));
            position = zone->position;
            goto finish;
        }
    } else {
        fov = CameraTable::presets[view].fov;
        if (view < 6) {
            // Chase cameras: keep the camera position clear of the track geometry (ray cast).
            CarBody* body = car->body;
            Vec3 p0;
            X87XformT(&p0.x, &body->ownBounds.center.x, body->local.m, &body->position.x);
            // d subtracts p0 per field, as the exact sibling SweepSphereEdge 0x4b4090 (`e = *b; e.x -= va.x; e.y -= va.y; e.z -= va.z;`).
            // p0's fields are then named before c's, so in `c += p0` c is the newer leaf and is loaded first (`fld c.y; fadd p0.y`),
            // as the original. d, lo, hi and hit are declared first and assigned after (fewer differing bytes; probably because
            // constructor markers are scheduling barriers, not traced).
            // fakematch: 2026-12-28 (untagged until now): by component; `d -= p0;` gives 6 differing bytes.
            Vec3 d;
            d = eye;
            d.x -= p0.x;
            d.y -= p0.y;
            d.z -= p0.z;
            Vec3 c;
            // fakematch: 2026-12-28: in two statements, as `e` below; `c = d * 0.5f;` gives 3491 bytes instead of 3489, `e = hit - p0;` 3507.
            c = d;
            c *= 0.5f;
            c += p0;
            SceneSphere sph;
            sph.center = c;
            sph.radius = d.Length() * 0.5f;
            Vec3 lo;
            Vec3 hi;
            lo = eye;
            hi = eye;
            {
                float* l = &lo.x;
                float* h = &hi.x;
                const float* cp = &eye.x;
                const float* pp = &p0.x;
                for (int i = 0; i < 3; i++, cp++) {
                    float a = *cp - 0.1f;
                    float b = *cp + 0.1f;
                    if (a < l[i]) {
                        l[i] = a;
                    }
                    if (b > h[i]) {
                        h[i] = b;
                    }
                    a = pp[i] - 0.1f;
                    b = pp[i] + 0.1f;
                    if (a < l[i]) {
                        l[i] = a;
                    }
                    if (b > h[i]) {
                        h[i] = b;
                    }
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
            // fakematch: 2026-12-28 (untagged until now): the four locals, here and in views 7 and 6; the operands written in the call give 3502 bytes instead of 3489
            // for each of the three, 3483 for all together.
            {
                const float* trans = &body->position.x;
                const float* mtx = body->local.m;
                const float* point = (const float*)&p;
                float* result = pos;
                X87XformT(result, point, mtx, trans);
            }
            memcpy(matrix, body->local.m, sizeof(local.m));
            Vec3 n = -target->cockpitCameraSway;
            n.x = n.x * 0.1f;
            n.y = 1.0f;
            n.z = n.z * 0.05f + 0.02f;
            n *= 1.0f / n.Length();
            SceneTransform rows;
            // f is scoped to the cross that reads it: it then shares the [ebp-0x48] slot with the chase
            // block's c, view 7's q and the look-at's worldUp as in the original.
            {
                Vec3 f(0.0f, 0.0f, 1.0f);
                // fakematch: 2026-12-28: the three locals; `X87Cross(&rows.m[0], &n.x, &f.x)` gives 2 differing bytes (the second cross is exact so).
                const float* b = &f.x;
                const float* a = &n.x;
                float* dst = &rows.m[0];
                X87Cross(dst, a, b);
            }
            rows.Row(1) = n;
            X87Cross(&rows.m[8], &rows.m[0], &rows.m[4]);
            local.Multiply(&rows);
            nearPlane = G2_kNearCockpit;
            return;
        }
        if (view == 7) {
            // Mounted camera 2: fixed offset from the car.
            CarBody* body = target->body;
            Vec3 q = CameraTable::presets[7].position;
            const float* trans = &body->position.x;
            const float* mtx = body->local.m;
            const float* point = (const float*)&q;
            float* result = pos;
            X87XformT(result, point, mtx, trans);
            memcpy(matrix, body->local.m, sizeof(local.m));
            nearPlane = G2_kNearMount;
            return;
        }
        if (view == 6) {
            // Rigid mounted camera looking at the car's target point.
            CarBody* body = target->body;
            const float* trans = &body->position.x;
            const float* mtx = body->local.m;
            const float* point = (const float*)&CameraTable::presets[6].position;
            float* result = pos;
            X87XformT(result, point, mtx, trans);
            // The forward row through G2_UnitDir (shared with the look-at tail). nearPlane is stored before the rows, and the first
            // branch's cross operand is its own `a` like the other two branches (the original keeps the up-row pointer of the dot
            // in ecx and stores it into the [ebp+8] operand only inside the branch).
            nearPlane = G2_kNearRigid;
            float* row0 = &local.m[0];
            float* row1 = &local.m[4];
            float* row2 = &local.m[8];
            G2_UnitDir(row2, look, position);
            const float* up = &body->local.m[4];
            float dot = row2[0] * up[0] + row2[1] * up[1] + row2[2] * up[2];
            if ((float)fabs(dot) < 0.9f) {
                X87Cross(row0, &body->local.m[4], row2);
                local.Row(0) *= 1.0f / local.Row(0).Length();
            } else if (dot < 0.0f) {
                X87Cross(row0, &body->local.m[8], row2);
            } else {
                X87Cross(row0, &((const Vec3&)-body->Forward()).x, row2);
            }
            X87Cross(row1, row2, row0);
            return;
        }
    }
    // Look-at camera: right = up x forward, up = forward x right.
    {
        position = eye;
        float* row0 = &local.m[0];
        float* row1 = &local.m[4];
        float* row2 = &local.m[8];
        // The forward row through G2_UnitDir (shared with view 6).
        Vec3 worldUp(0.0f, 1.0f, 0.0f);
        G2_UnitDir(row2, look, position);
        X87Cross(row0, &worldUp.x, row2);
        G2_NormalizeZXY(row0);
        X87Cross(row1, row2, row0);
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

// FUNCTION: RALLYTROPHY 0x4578c0
// The point looked at and the camera position of the current preset in world space. View 6 is fixed to the car; the others follow only its
// heading. Without a car: from the origin along z.
// The forward vector is a Vec3 (the matrix row with its y cleared) normalised by the member operator. The first test needs the
// X() / Z() accessors (their results are values of their own, as in the original).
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

// FUNCTION: RALLYTROPHY 0x457b10
// Loads the nine camera presets from data/settings/camera.txt; the field of view is given there in degrees.
void LoadCameraPresets()
{
    Config config;
    config.Define(G3CameraKeys, 36);
    if (!config.Load(kCameraConfigFile, true, false, 0)) {
        throw std::runtime_error((std::string("Missing variables in file: ") + kCameraConfigFile).c_str());
    }
// Reads one camera's four settings.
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

// FUNCTION: RALLYTROPHY 0x458150
// Camera7 (presets[6], hood view) follows the car's hood position: position = pos, look-at = pos + Camera7 look-at from the config.
// History: analysis/history/view_manager.md
void ViewManager::SetHoodCamera(void* hoodPosition)
{
    const Vec3* pos = (const Vec3*)hoodPosition;
    // Whole vectors, every access through the table (exact with reloccheck, member by member it is not).
    CameraTable::presets[6].position = *pos;
    CameraTable::presets[6].lookAt = *pos;
    CameraTable::presets[6].lookAt += g_hoodCameraLookAt;
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4581c0
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x4581e0
// SYMBOL: _$E34
