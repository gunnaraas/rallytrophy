// SoundSource member functions. The class is declared in sound.h; the sound system that drives it is in sound.cpp.
#include "race.h"
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x49b630
SoundSource::SoundSource()
{
    Reset();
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
    position.Clear();
    loopStart = 0;
    volume = 0;
    rate = 0;
    pan = 0x40;
    volumeScale = 0.0f;
    minDistance = -1.0f;
    maxDistance = -1.0f;
    velocity.Clear();
    flags = 0;
    playing = 0;
    culled = 0;
    request = 0;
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
            request = 1;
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
            request = 2;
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
            // `v / 127.0f` must stay a division for the match.
            volumeScale = v / 127.0f;
            baseMinDistance = nearDistance * volumeScale + 0.001f;
            baseMaxDistance = farDistance * volumeScale + 0.1f;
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
    baseMinDistance = nearDist * volumeScale + 0.001f;
    baseMaxDistance = farDist * volumeScale + 0.1f;
    flags |= SOUND_CHANGED_DISTANCES;
}

// FUNCTION: RALLYTROPHY 0x49b880
void SoundSource::SetPosition(const Vec3* p)
{
    position = *p;
    flags |= SOUND_CHANGED_POSITION;
}



// FUNCTION: RALLYTROPHY 0x49b8b0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x49b8d0
// SYMBOL: _$E22
