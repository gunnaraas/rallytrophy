/* Car sounds (0x4666a0-0x46871f, stub 0x4686f0). Map: analysis/range-4666a0.md section 2.
 * Include after unk_481390.h and rallytrophy.h (sound.h comes with rallytrophy.h).
 * The Car members of this module are written against CarSoundView, a raw view of the Car
 * fields the sound code touches (Car itself is not restructured). */
#ifndef UNK_4666A0_H
#define UNK_4666A0_H
#include "nullstr.h"
#include "unk_46a8a0.h"                // Drivetrain (CarSoundView::drive); include after unk_481390.h and rallytrophy.h

// A configuration vector as a point.
inline void SetVector(Vec3& vector, const ConfigVector3& value)
{
    vector.x = value.values[0];
    vector.y = value.values[1];
    vector.z = value.values[2];
}

// 2026-12-24 (iteration 340): Car::InitSounds uses std::string (the stand-ins TmpString and NameString: commit 14e29c31).
// 2026-12-15 (iteration 207): RawVec3 is the one in include/raw_vec3.h.
#include "raw_vec3.h"

// A range-fade record (0xc bytes): full volume between low and high.
struct SoundRange {
    float low;
    float rateDivisor;                        // the rate divisor of the layer (pitch = rate * rpm / unk4)
    float high;
};

// A surface sound of the stage (0x2c bytes at least): the looped sample and its two curves over the car speed.
// 2026-12-24 (iteration 336): SurfaceSound is SampleHolder (include/unk_40c280.h). Previous lines: commit f36ec135.

// A sound layer of a Car (0x8c bytes): a sample, its 3D source and the per-layer settings
// read from Sounds.ini. Car+0x1c2b4 + k*0x8c: engine idle, engine 1-3, exhaust idle, exhaust 1-3.
struct SoundLayer {
    // 2026-12-24 (iteration 344): written out: both stand behind the ctype guard of src/unk_45e480.cpp, where VC6 puts explicit inline members.
    SoundLayer() {}                    // 0x464a90
    ~SoundLayer() {}                   // 0x464aa0
    Sample* sample;                    // 0x00
    SoundSource source;                // 0x04 (0x70 bytes)
    SoundRange range;                  // 0x74: EngineSound<n>Range (low, rate divisor, high)
    float fade;                        // 0x80: SoundFadeRange
    float volume;                      // 0x84: SoundVolume
    float acc;                         // 0x88: SoundVolumeAcc
};
typedef char SoundLayer_size_check[sizeof(SoundLayer) == 0x8c ? 1 : -1];

// A SoundSource followed by the surface sound it plays (0x74 bytes): the looped sources of the own car.
struct SoundSlot {
    SoundSource source;                // 0x00; source.unk54 is the fade level (0..0x100)
    class SampleHolder* surface;       // 0x70 (set by UpdateSounds, cleared by the start/stop code)
};

// A queued speech/effect entry of the own car (8-slot ring at Car+0x1f24c; 12 bytes). id = speech sample index, 0 = free;
// aux = priority; timeout = queue time.
struct CrashSlot {
    int id;
    int aux;
    int timeout;
};

// A surface zone with up to four sound ids, found under the car by Stage::0x416980 (0x28+ bytes).
// 2026-12-24 (iteration 336): SurfaceZone moved to include/surface_zone.h. Previous lines: commit f36ec135.
#include "surface_zone.h"

// The stage as the sound code sees it.
// 2026-12-24 (iteration 336): SoundStage is Stage (include/stage.h). Previous lines: commit f36ec135.

// The message queue at Car+0x1f160 (0x40b580 pushes an event with its time).
// 2026-12-24 (iteration 336): CarMessageQueue was the TrailQueue. Previous lines: commit f36ec135.
#include "unk_40b560.h"

// A wheel as the sound code sees it (stride 0x330, at Car+0x28; the CarWheel of unk_481390.h starts at +0x298).
// 2026-12-24 (iteration 343): SoundWheel was the Wheel. Previous lines: commit 8124cf5a.

// The body velocity with the second speed sound's length: (y*y + z*z) + x*x.
struct SoundVelocity : Vec3 {
    float LengthYZX() const { return (float)sqrt((y * y + z * z) + x * x); }
};

// The rigid body as the sound code sees it (CarBody of unk_481390.h).
// 2026-12-24 (iteration 343): SoundBody was the CarBody. Previous lines: commit 8124cf5a.

// The Car as the sound code sees it (view; the real class is Car in unk_481390.h).
// 2026-12-24 (iteration 343): CarSoundView was the Car. Previous lines: commit 8124cf5a.

float SoundRangeFade(float x, const SoundRange* r, float fade, int lowSide, int highSide); // 0x468410
float SoundCurveA(float x, const SampleHolder* c);   // 0x4684b0
float SoundCurveB(float x, const SampleHolder* c);   // 0x468500

#endif
