// SoundSource member functions (0x49b630-0x49b8df). The class is declared in
// sound.h; the sound system that drives it is in sound.cpp.
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x49b630
SoundSource::SoundSource()
{
    Reset();
}

// Zeroes a vector.
static inline void Clear(Vec3& v)
{
    v.x = v.y = v.z = 0.0f;
}

// FUNCTION: RALLYTROPHY 0x49b670
// History: analysis/history/sound_source.md
void SoundSource::Reset()
{
    sample = 0;
    registered = false;
    is3D = false;
    loop = false;
    voice = -1;
    loopEnd = -1;
    baseMinDistance = 0.001f;
    nearDistance = 0.001f;
    baseMaxDistance = 0.1f;
    farDistance = 0.1f;
    Clear(position);
    loopStart = 0;
    volume = 0;
    rate = 0;
    pan = 0x40;
    rolloff = 0.0f;
    minDistance = -1.0f;
    maxDistance = -1.0f;
    Clear(velocity);
    flags = 0;
    playing = 0;
    culled = 0;
    state = 0;
    priorityClass = 0;
    fadeLevel = 0;
}

// FUNCTION: RALLYTROPHY 0x49b6e0
SoundSource::~SoundSource()
{
    if (g_soundSystem) {
        g_soundSystem->RemoveSource(this);
    }
}

// FUNCTION: RALLYTROPHY 0x49b730
void SoundSource::Play()
{
    if (g_soundSystem) {
        if (!is3D) {
            g_soundSystem->Play(this);
        } else {
            state = 1;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49b760
void SoundSource::Stop()
{
    if (g_soundSystem) {
        if (!is3D) {
            g_soundSystem->Stop(this);
        } else {
            state = 2;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49b790
void SoundSource::SetSample(Sample* s)
{
    if (s != sample) {
        sample = s;
        flags |= SOUND_CHANGED_SAMPLE;
    }
}

// FUNCTION: RALLYTROPHY 0x49b7b0
void SoundSource::SetVolume(int v)
{
    if (v != volume) {
        if (v < 0) {
            v = 0;
        } else if (v > 127) {
            v = 127;
        }
        volume = v;
        if (is3D) {
            // The original divides (the constant has its own place in .rdata, 0x4e27b0: VC6 names an unrounded reciprocal differently).
            rolloff = v / 127.0f;
            baseMinDistance = nearDistance * rolloff + 0.001f;
            baseMaxDistance = farDistance * rolloff + 0.1f;
            flags |= SOUND_CHANGED_VOLUME | SOUND_CHANGED_DISTANCES;
        } else {
            flags |= SOUND_CHANGED_VOLUME;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49b820
void SoundSource::SetRate(int r)
{
    if (r != rate) {
        rate = r;
        flags |= SOUND_CHANGED_RATE;
    }
}

// FUNCTION: RALLYTROPHY 0x49b840
void SoundSource::SetRange(float nearDist, float farDist)
{
    nearDistance = nearDist;
    farDistance = farDist;
    baseMinDistance = nearDist * rolloff + 0.001f;
    baseMaxDistance = farDist * rolloff + 0.1f;
    flags |= SOUND_CHANGED_DISTANCES;
}

// FUNCTION: RALLYTROPHY 0x49b880
void SoundSource::SetPosition(const Vec3* p)
{
    position = *p;
    flags |= SOUND_CHANGED_POSITION;
}

// Module-end guard pair VC6 emits for files that include the STL headers:
// guard bit 0 of 0x5826d5, then atexit(0x402c90).

// FUNCTION: RALLYTROPHY 0x49b8b0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x49b8d0
// SYMBOL: _$E22
