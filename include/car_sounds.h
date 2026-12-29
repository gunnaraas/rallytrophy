/* Car sounds (0x4666a0-0x46871f, stub 0x4686f0). Map: analysis/range-4666a0.md section 2.
 * Include after race.h and rallytrophy.h (sound.h comes with rallytrophy.h). */
#ifndef CAR_SOUNDS_H
#define CAR_SOUNDS_H
#include "drivetrain.h"                // Drivetrain; include after race.h and rallytrophy.h

// A configuration vector as a point.
inline void SetVector(Vec3& vector, const Vec3& value)
{
    vector.x = value.x;
    vector.y = value.y;
    vector.z = value.z;
}

#include "raw_vec3.h"

// A range-fade record (0xc bytes): full volume between low and high.
struct SoundRange {
    float low;
    float rateDivisor;                        // the rate divisor of the layer (pitch = rate * rpm / rateDivisor)
    float high;
};

// A sound layer of a Car (0x8c bytes): a sample, its 3D source and the per-layer settings
// read from Sounds.ini. Car+0x1c2b4 + k*0x8c: engine idle, engine 1-3, exhaust idle, exhaust 1-3.
struct SoundLayer {
    // Written out: both stand behind the ctype guard of src/car.cpp, where VC6 puts explicit inline members.
    SoundLayer() {}                    // 0x464a90
    ~SoundLayer() {}                   // 0x464aa0
    Sample* sample;                    // 0x00
    SoundSource source;                // 0x04 (0x70 bytes)
    SoundRange range;                  // 0x74: EngineSound<n>Range (low, rate divisor, high)
    float fade;                        // 0x80: SoundFadeRange
    float volume;                      // 0x84: SoundVolume
    float acc;                         // 0x88: SoundVolumeAcc
};
#ifdef RT_LAYOUT_CHECKS
typedef char SoundLayer_size_check[sizeof(SoundLayer) == 0x8c ? 1 : -1];
#endif

// A SoundSource followed by the surface sound it plays (0x74 bytes): the looped sources of the own car.
struct SoundSlot {
    SoundSource source;                // 0x00; source.fadeLevel is the fade level (0..0x100)
    class SampleHolder* surface;       // 0x70 (set by UpdateSounds, cleared by the start/stop code)
};

#include "surface_zone.h"

#include "trail_queue.h"

#endif
