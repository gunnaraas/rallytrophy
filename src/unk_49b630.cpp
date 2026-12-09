// SoundSource member functions (0x49b630-0x49b8df). The class is declared in
// sound.h; the sound system that drives it is in sound.cpp.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x49b630
SoundSource::SoundSource()
{
    Reset();
}

// fakematch: int-indexed store (VC6 schedules it after the sample/flag stores, like the original)
static __forceinline void SetDistance(SoundSource* s, int k, float v)
{
    (&s->baseMinDistance)[k] = v;
}

// FUNCTION: RALLYTROPHY 0x49b670
// Exact: the 0.1f distance pair goes through the int-indexed SetDistance helper, which VC6 schedules after the
// sample/flag stores like the original (constant member addresses are scheduled first).
// History: analysis/history/unk_49b630.md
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
    SetDistance(this, 1, 0.1f); // baseMaxDistance
    SetDistance(this, 3, 0.1f); // farDistance
    position.z = 0.0f;
    position.y = 0.0f;
    position.x = 0.0f;
    loopStart = 0;
    volume = 0;
    rate = 0;
    pan = 0x40;
    rolloff = 0.0f;
    minDistance = -1.0f;
    maxDistance = -1.0f;
    velocity.z = 0.0f;
    velocity.y = 0.0f;
    velocity.x = 0.0f;
    SoundFlags none = {0, 0, 0, 0};
    flags = none;
    playing = 0;
    culled = 0;
    state = 0;
    priorityClass = 0;
    unk54 = 0;
}

// FUNCTION: RALLYTROPHY 0x49b6e0
SoundSource::~SoundSource()
{
    if (DAT_0056b0b0) {
        DAT_0056b0b0->RemoveSource(this);
    }
}

// FUNCTION: RALLYTROPHY 0x49b730
void SoundSource::Play()
{
    if (DAT_0056b0b0) {
        if (!is3D) {
            DAT_0056b0b0->Play(this);
        } else {
            state = 1;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49b760
void SoundSource::Stop()
{
    if (DAT_0056b0b0) {
        if (!is3D) {
            DAT_0056b0b0->Stop(this);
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
        *(volatile unsigned*)&flags |= 0x100;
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
            rolloff = v * (1.0f / 127.0f);
            baseMinDistance = nearDistance * rolloff + 0.001f;
            baseMaxDistance = farDistance * rolloff + 0.1f;
            *(volatile unsigned*)&flags |= 0x24;
        } else {
            *(volatile unsigned*)&flags |= 0x4;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49b820
void SoundSource::SetRate(int r)
{
    if (r != rate) {
        rate = r;
        *(volatile unsigned*)&flags |= 0x8;
    }
}

// FUNCTION: RALLYTROPHY 0x49b840
void SoundSource::SetRange(float nearDist, float farDist)
{
    nearDistance = nearDist;
    farDistance = farDist;
    baseMinDistance = nearDist * rolloff + 0.001f;
    baseMaxDistance = farDist * rolloff + 0.1f;
    *(volatile unsigned*)&flags |= 0x20;
}

// FUNCTION: RALLYTROPHY 0x49b880
void SoundSource::SetPosition(const Vector3* p)
{
    position.x = p->x;
    position.y = p->y;
    position.z = p->z;
    *(volatile unsigned*)&flags |= 0x40;
}

// Module-end guard pair VC6 emits for files that include the STL headers:
// guard bit 0 of 0x5826d5, then atexit(0x402c90).

// FUNCTION: RALLYTROPHY 0x49b8b0
// SYMBOL: _$E23
typedef void Generated_49b8b0();

// FUNCTION: RALLYTROPHY 0x49b8d0
// SYMBOL: _$E22
typedef void Generated_49b8d0();
