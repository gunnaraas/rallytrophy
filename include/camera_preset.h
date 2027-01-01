// The camera presets of ViewManager, and statics of its chase and replay camera. Include after race.h and
// rallytrophy.h.
#ifndef CAMERA_PRESET_H
#define CAMERA_PRESET_H

// One of the nine camera presets (0x20 bytes), filled from data/settings/camera.txt by 0x457b10. The empty constructor
// and destructor must stay for the match.
struct CameraPreset {
    CameraPreset() {}
    ~CameraPreset() {}
    Vec3 lookAt;                       // 0x00: CameraNLookAt
    Vec3 position;                     // 0x0c: CameraNPosition
    float stiffness;                   // 0x18: CameraNStiffness
    float fov;                         // 0x1c: CameraNFov (radians)
};

// The preset table (0x508ca8, 9 x 0x20 bytes). `presets` must stay a static data member for the match.
class CameraTable {
public:
    static CameraPreset presets[9];    // 0x508ca8
};

// The look-at point of the hood camera. The ViewManager constructor sets it to {0, -0.1, 10} on every construction; the
// loader 0x457b10 overwrites it with the Camera7 vector.
extern Vec3 g_hoodCameraLookAt;   // 0x508c98

#endif
