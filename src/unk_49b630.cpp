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

// NONMATCHING: RALLYTROPHY 0x49b670
// Same stores; the compiler schedules the 0.1f stores before the sample/flag stores (20 bytes differ).
// 2026-12-03 tried: group reorders (46 worse), chained assigns, float lo/hi locals, __forceinline store-group helpers (no change), volatile barriers (25-71 worse).
// 2026-12-04 (rung 7) tried ~60 more: random statement swaps, 8 hand orders, chained assigns for bools/min/max, float hi local, 0.1 stores moved after position; VC6 canonicalizes the order (20 bytes unchanged) or worsens (22-65). No typed-member lever: all members already typed, no raw offsets here.
// 2026-12-04 (loop): the original loads 0.1f into edx before the sample/bool stores but sinks the two 0.1f stores after them; forceinline SetDistances/SetNear/SetFar helpers in six placements: 20 bytes at best (44-46 when the near pair moves first).
// 2026-12-04 (rung 10): ~1800 bench compiles, still 20. It is the /G6 scheduler: zero stores have no successors, so the sample/bool group waits until every edx chain (store pair -> next constant load) has gone. The original layout needs that group and the 0.1f pair to be level, which our build gives only when the -1.0f pair is absent/unregistered, or when a basic-block boundary sits before position (a real `if (this == 0) return;` there gives the exact order plus the branch). No code-free source form makes that boundary: 630 group orders, 900 random statement moves, {}/do-while/switch/for/label/__asm/try wrappers, folded ifs, inline Vector3 Zero/Fill/Set/operator=, memset, temp Vector3, this-copy, static inline second half, char/bitfield bools, 24 compiler flags.
// 2026-12-05 (rung 10, after the DrawField tail-merge lever): ~15 more: member copies (far = baseMax, near = baseMin, max = min, loopEnd = voice, near-first copies) all 20 (22 for the copy-first order); identical-arm if/else around the position group or sample store (this/loopStart/state/position.x conditions) keep the branch (114-132B) or stay at 20.
// 2026-12-08 (rung 1): ~22 more, none new: chained position/velocity/rate/state assigns (z,y,x stores), 8 hand group orders, lo/hi float locals, local struct {lo,hi}, near=base chains, bool order; all 20 or 21-53 worse.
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
