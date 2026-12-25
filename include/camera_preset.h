/* ViewManager camera file (0x4563e0-0x4581ef): the camera preset table and the statics of the chase/replay camera.
 * Map: analysis/range-4563e0.md section 1. Include after race.h and rallytrophy.h. */
// Formerly include/unk_4563e0.h.
#ifndef CAMERA_PRESET_H
#define CAMERA_PRESET_H

// One of the nine camera presets (0x20 bytes) filled from data/settings/camera.txt by 0x457b10. The empty
// constructor and destructor give the array its EH vector constructor/destructor iterators (folded 0x490ad0/0x402c90).
struct CameraPreset {
    CameraPreset() {}
    ~CameraPreset() {}
    // 2026-12-24 (iteration 338): the two vectors are Vec3 (were float[3]). Previous lines: commit 4b5812f9.
    Vec3 lookAt;                       // 0x00: CameraNLookAt
    Vec3 position;                     // 0x0c: CameraNPosition
    float stiffness;                   // 0x18: CameraNStiffness
    float fov;                         // 0x1c: CameraNFov (radians)
};

// The preset table (0x508ca8, 9 x 0x20 bytes). A static data member: its guarded destructor registration (guard bit 0
// of the byte at 0x508ca4) differs from a file-scope array's.
class CameraTable {
public:
    static CameraPreset presets[9];    // 0x508ca8
};

// The Vec3 {0, -0.1, 10} the ViewManager constructor stores into three globals on every construction; the loader
// 0x457b10 overwrites them with the Camera7 vector.
// 2026-12-24 (iteration 338): a Vec3 like the vectors it is added to; its empty constructor and destructor are the static initialiser 0x456450 behind the
// preset table's (it was a struct CameraOffset beside an empty stand-in object). Previous lines: commit 4b5812f9.
extern Vec3 g_inCarCameraLookAt;  // 0x508c98

#endif
