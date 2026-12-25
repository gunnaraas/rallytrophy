// Car sounds (0x4666a0-0x46871f, stub 0x4686f0). Map: analysis/range-4666a0.md section 2.
// Formerly src/unk_4666a0.cpp.
#include "stage.h"             // 2026-12-24 (iteration 336): the Stage (was the SoundStage view)
#include "car.h"
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include "car_sounds.h"
#include "config_type.h"
#include <math.h>
#include <stdlib.h>
#include <stddef.h>

// 2026-12-25 (iteration 357): private to this file; was in include/car_sounds.h. Previous lines: commit 6ddca828.
// The body velocity with the second speed sound's length: (y*y + z*z) + x*x.
// LEAD (2026-12-25, iteration 355): Vec3::Length() here is 6 of 4039 bytes off in Car::UpdateSounds (the order of the sum).
struct SoundVelocity : Vec3 {
    // fakematch: 2026-12-25 (iteration 361, untagged until now): the class and the order of the sum are ours; with Vec3::Length() 6 bytes of UpdateSounds differ.
    float LengthYZX() const { return (float)sqrt((y * y + z * z) + x * x); }
};

float SoundRangeFade(float x, const SoundRange* r, float fade, int lowSide, int highSide); // 0x468410
float SoundVolumeCurve(float x, const SampleHolder* c);   // 0x4684b0
float SoundPitchCurve(float x, const SampleHolder* c);   // 0x468500

// 2026-12-24 (iteration 345): a constant of this file (the literal 1 / 256 is at 0x4e16f8). Previous lines: commit e4b59d99.
static const float kFadeStep = 1.0f / 256.0f;  // 0x4e1e98

// The Car as the sound update sees it: the drivetrain at +0xdb8 (CarSoundView has no member there).
// 2026-12-15 (iteration 199): CarSoundView::drive (unk_4666a0.h) is that member now; the CarDriveView struct is gone.

// Keys of the car Sounds.ini (0x4fdba0, 25 entries).
ConfigKey SoundKeys[25] = {
    { "EngineThrottleRpm", CONFIG_FLOAT },
    { "EngineSoundIdle", CONFIG_STRING },
    { "EngineSound1", CONFIG_STRING },
    { "EngineSound2", CONFIG_STRING },
    { "EngineSound3", CONFIG_STRING },
    { "EngineSound1Range", CONFIG_VECTOR3 },
    { "EngineSound2Range", CONFIG_VECTOR3 },
    { "EngineSound3Range", CONFIG_VECTOR3 },
    { "EngineSoundFadeRange", CONFIG_FLOAT },
    { "EngineSoundVolume", CONFIG_FLOAT },
    { "EngineSoundVolumeAcc", CONFIG_FLOAT },
    { "EngineLoc", CONFIG_VECTOR3 },
    { "EngineAttenuation", CONFIG_VECTOR2 },
    { "ExhaustSoundIdle", CONFIG_STRING },
    { "ExhaustSound1", CONFIG_STRING },
    { "ExhaustSound2", CONFIG_STRING },
    { "ExhaustSound3", CONFIG_STRING },
    { "ExhaustSound1Range", CONFIG_VECTOR3 },
    { "ExhaustSound2Range", CONFIG_VECTOR3 },
    { "ExhaustSound3Range", CONFIG_VECTOR3 },
    { "ExhaustSoundFadeRange", CONFIG_FLOAT },
    { "ExhaustSoundVolume", CONFIG_FLOAT },
    { "ExhaustSoundVolumeAcc", CONFIG_FLOAT },
    { "ExhaustLoc", CONFIG_VECTOR3 },
    { "ExhaustAttenuation", CONFIG_VECTOR2 },
};

static inline void SetSoundRange(SoundRange& range, const Vec3& value)
{
    range.low = value.x;
    range.rateDivisor = value.y;
    range.high = value.z;
}


// Gives sound slot k its 3D parameters: the sample, silent, looping, nearly flat range. The slot is
// addressed by index: through a slot pointer VC6 sinks the flag stores below the SetRange pushes.
// Gives a sound slot its 3D parameters: the sample, silent, looping, nearly flat range.
// fakematch: 2026-12-24 (iteration 341): the sources go in as a view of the Car plus an index. With a SoundSource reference as the parameter the
// is3D / loop stores sink below the SetRange pushes (InitSounds 2289 of 2361 bytes, 503 differ; pointer to the first element: 491 differ).
static inline void InitSlot(Car* car, int k, Sample* sample, unsigned priority)
{
    car->Slot(k).source.SetSample(sample);
    car->Slot(k).source.SetVolume(0);
    car->Slot(k).source.is3D = car->Slot(k).source.loop = true;
    car->Slot(k).source.SetRange(0.1f, 1.0f);
    car->Slot(k).source.priorityClass = priority;
    car->Slot(k).surface = 0;
}

// Gives crash source k its 3D parameters: silent, one-shot.
static inline void InitCrash(Car* car, int k, unsigned priority)
{
    car->CrashSound(k).SetVolume(0);
    car->CrashSound(k).loop = false;
    car->CrashSound(k).is3D = true;
    car->CrashSound(k).SetRange(5.0f, 300.0f);
    car->CrashSound(k).priorityClass = priority;
}

// FUNCTION: RALLYTROPHY 0x4666a0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Exact, no steering: the slot/crash sources are set up through InitSlot/InitCrash with an int index, which makes
// VC6 interleave the is3D/loop byte stores with the SetRange argument pushes as the original does (a constant
// element address or a pointer local sinks them below the pushes).
// History: analysis/history/car_sounds.md
void Car::InitSounds(const std::string& dir)
{
    int i;
    for (i = 0; i < 4; i++) {
        engineLayer[i].sample = 0;
        engineLayer[i].source.loop = engineLayer[i].source.is3D = true;
        engineLayer[i].source.SetRange(5.0f, 150.0f);
        engineLayer[i].source.priorityClass = 0xf;
        exhaustLayer[i].sample = 0;
        exhaustLayer[i].source.loop = exhaustLayer[i].source.is3D = true;
        exhaustLayer[i].source.SetRange(7.0f, 300.0f);
        exhaustLayer[i].source.priorityClass = 0xf;
    }
    Config config;
    config.Define(SoundKeys, 25);
    config.Load((dir + "Sounds.ini").c_str(), true, false, 0);
    Vec2 engineAtt = config.GetVector2("EngineAttenuation");
    Vec2 exhaustAtt = config.GetVector2("ExhaustAttenuation");
    for (i = 0; i < 4; i++) {
        engineLayer[i].source.SetRange(engineAtt.x, engineAtt.y);
        exhaustLayer[i].source.SetRange(exhaustAtt.x, exhaustAtt.y);
    }
    if (g_soundSystem) {
        std::string name;
        name = dir + config.GetString("EngineSound1");
        engineLayer[1].source.SetSample(engineLayer[1].sample = g_soundSystem->LoadSample(name.c_str()));
        name = dir + config.GetString("EngineSound2");
        engineLayer[2].source.SetSample(engineLayer[2].sample = g_soundSystem->LoadSample(name.c_str()));
        name = dir + config.GetString("EngineSound3");
        engineLayer[3].source.SetSample(engineLayer[3].sample = g_soundSystem->LoadSample(name.c_str()));
        name = dir + config.GetString("ExhaustSound1");
        exhaustLayer[1].source.SetSample(exhaustLayer[1].sample = g_soundSystem->LoadSample(name.c_str()));
        name = dir + config.GetString("ExhaustSound2");
        exhaustLayer[2].source.SetSample(exhaustLayer[2].sample = g_soundSystem->LoadSample(name.c_str()));
        name = dir + config.GetString("ExhaustSound3");
        exhaustLayer[3].source.SetSample(exhaustLayer[3].sample = g_soundSystem->LoadSample(name.c_str()));
        SetVector(engineLoc, config.GetVector3("EngineLoc"));
        SetVector(exhaustLoc, config.GetVector3("ExhaustLoc"));
        SetSoundRange(engineLayer[1].range, config.GetVector3("EngineSound1Range"));
        SetSoundRange(engineLayer[2].range, config.GetVector3("EngineSound2Range"));
        SetSoundRange(engineLayer[3].range, config.GetVector3("EngineSound3Range"));
        SetSoundRange(exhaustLayer[1].range, config.GetVector3("ExhaustSound1Range"));
        SetSoundRange(exhaustLayer[2].range, config.GetVector3("ExhaustSound2Range"));
        SetSoundRange(exhaustLayer[3].range, config.GetVector3("ExhaustSound3Range"));
        float engineFade = config.GetFloat("EngineSoundFadeRange");
        float engineVolume = config.GetFloat("EngineSoundVolume");
        float engineAcc = config.GetFloat("EngineSoundVolumeAcc");
        float exhaustFade = config.GetFloat("ExhaustSoundFadeRange");
        float exhaustVolume = config.GetFloat("ExhaustSoundVolume");
        float exhaustAcc = config.GetFloat("ExhaustSoundVolumeAcc");
        throttleRpm = config.GetFloat("EngineThrottleRpm");
        for (i = 0; i < 4; i++) {
            engineLayer[i].fade = engineFade;
            engineLayer[i].volume = engineVolume;
            engineLayer[i].acc = engineAcc;
            exhaustLayer[i].fade = exhaustFade;
            exhaustLayer[i].volume = exhaustVolume;
            exhaustLayer[i].acc = exhaustAcc;
        }
        Sample* idle = engineLayer[1].sample;
        InitSlot(this, 0, idle, 0xe);
        InitSlot(this, 1, idle, 0xa);
        InitSlot(this, 2, idle, 0xe);
        InitSlot(this, 4, idle, 0xa);
        InitSlot(this, 3, idle, 0xa);
        crashSample[0] = g_soundSystem->LoadSample("data/soundfx/window_smash1.wav");
        crashSample[1] = g_soundSystem->LoadSample("data/soundfx/window_smash2.wav");
        crashSample[2] = g_soundSystem->LoadSample("data/soundfx/light_smash.wav");
        crashSample[3] = g_soundSystem->LoadSample("data/soundfx/hard_crash1.wav");
        crashSample[4] = g_soundSystem->LoadSample("data/soundfx/hard_crash2.wav");
        crashSample[5] = g_soundSystem->LoadSample("data/soundfx/soft_crash1.wav");
        crashSample[6] = g_soundSystem->LoadSample("data/soundfx/soft_crash2.wav");
        InitCrash(this, 1, 3);
        InitCrash(this, 2, 1);
        InitCrash(this, 0, 2);
    }
}

// FUNCTION: RALLYTROPHY 0x466fe0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::ReleaseSounds()
{
    StopSounds();
    if (g_soundSystem) {
        int i;
        for (i = 0; i < 3; i++) {
            g_soundSystem->ReleaseSample(engineLayer[i + 1].sample);
            g_soundSystem->ReleaseSample(engineLayer[i + 5].sample);
            engineLayer[i + 1].sample = 0;
            engineLayer[i + 5].sample = 0;
        }
        g_soundSystem->ReleaseSample(crashSample[0]);
        g_soundSystem->ReleaseSample(crashSample[1]);
        g_soundSystem->ReleaseSample(crashSample[2]);
        g_soundSystem->ReleaseSample(crashSample[3]);
        g_soundSystem->ReleaseSample(crashSample[4]);
        g_soundSystem->ReleaseSample(crashSample[5]);
        g_soundSystem->ReleaseSample(crashSample[6]);
    }
}

// FUNCTION: RALLYTROPHY 0x4670c0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::StartSounds()
{
    int i;
    speechQueueHead = 0;
    for (i = 0; i < 8; i++) {
        speechQueue[i].id = 0;
    }
    for (i = 1; i <= 3; i++) {
        engineLayer[i].source.SetVolume(0);
        exhaustLayer[i].source.SetVolume(0);
        g_soundSystem->AddSource(&engineLayer[i].source);
        g_soundSystem->AddSource(&exhaustLayer[i].source);
        engineLayer[i].source.Play();
        exhaustLayer[i].source.Play();
    }
    Sample* idle = engineLayer[1].sample;
    slotSound0.SetSample(idle);
    slotSound2.SetSample(idle);
    slotSound3.SetSample(idle);
    slotSound4.SetSample(idle);
    slotSound1.SetSample(idle);
    slotSurface0 = 0;
    slotSurface2 = 0;
    slotSurface3 = 0;
    slotSurface4 = 0;
    slotSurface1 = 0;
    if (player->local) {
        g_soundSystem->AddSource(&slotSound0);
        g_soundSystem->AddSource(&slotSound2);
        g_soundSystem->AddSource(&slotSound3);
        g_soundSystem->AddSource(&slotSound4);
        g_soundSystem->AddSource(&slotSound1);
        g_soundSystem->AddSource(&windowSmashSound);
        g_soundSystem->AddSource(&impactSound);
        g_soundSystem->AddSource(&lightSmashSound);
        slotSound0.fadeLevel = 0;
        slotSound0.Play();
        slotSound0.SetVolume(0);
        slotSound2.fadeLevel = 0;
        slotSound2.Play();
        slotSound2.SetVolume(0);
        slotSound3.fadeLevel = 0;
        slotSound3.Play();
        slotSound3.SetVolume(0);
        slotSound4.fadeLevel = 0;
        slotSound4.Play();
        slotSound4.SetVolume(0);
        slotSound1.fadeLevel = 0;
        slotSound1.Play();
        slotSound1.SetVolume(0);
    }
}

// FUNCTION: RALLYTROPHY 0x4672c0
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::StopSounds()
{
    int i;
    speechQueueHead = 0;
    for (i = 0; i < 8; i++) {
        speechQueue[i].id = 0;
    }
    for (i = 1; i <= 3; i++) {
        engineLayer[i].source.Stop();
        exhaustLayer[i].source.Stop();
    }
    for (i = 1; i <= 3; i++) {
        g_soundSystem->RemoveSource(&engineLayer[i].source);
        g_soundSystem->RemoveSource(&exhaustLayer[i].source);
    }
    if (player->local) {
        slotSound0.Stop();
        slotSound2.Stop();
        slotSound3.Stop();
        slotSound4.Stop();
        slotSound1.Stop();
        windowSmashSound.Stop();
        lightSmashSound.Stop();
        impactSound.Stop();
        g_soundSystem->RemoveSource(&slotSound0);
        g_soundSystem->RemoveSource(&slotSound2);
        g_soundSystem->RemoveSource(&slotSound3);
        g_soundSystem->RemoveSource(&slotSound4);
        g_soundSystem->RemoveSource(&slotSound1);
        g_soundSystem->RemoveSource(&windowSmashSound);
        g_soundSystem->RemoveSource(&impactSound);
        g_soundSystem->RemoveSource(&lightSmashSound);
    }
}

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// Transforms *point by the rotation *matrix (rows 0x10 apart) and adds *trans into *result.
// asm-kept: the original's hand-written x87 block (fxch/faddp st(n) schedule VC6 does not emit from C or C++).
#define TRANSFORM_ADD() \
    __asm mov ecx, point \
    __asm mov edx, matrix \
    __asm mov eax, result \
    __asm mov ebx, trans \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+4] \
    __asm fld dword ptr [ecx] \
    __asm fmul dword ptr [edx+8] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+16] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+20] \
    __asm fld dword ptr [ecx+4] \
    __asm fmul dword ptr [edx+24] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+32] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+36] \
    __asm fld dword ptr [ecx+8] \
    __asm fmul dword ptr [edx+40] \
    __asm fxch st(2) \
    __asm faddp st(5), st \
    __asm faddp st(3), st \
    __asm faddp st(1), st \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx] \
    __asm fxch st(1) \
    __asm fadd dword ptr [ebx+4] \
    __asm fxch st(2) \
    __asm fadd dword ptr [ebx+8] \
    __asm fxch st(1) \
    __asm fstp dword ptr [eax] \
    __asm fstp dword ptr [eax+8] \
    __asm fstp dword ptr [eax+4]

// One looped surface source: fades the stage's surface sound for `x` in or out and applies the curves.
#define SURFACE_BLOCK(SRC, GETTER, XEXPR, GUARD) \
    { \
        entry = stage->GETTER(bestId); \
        sample = entry->sample; \
        if (sample && GUARD) { \
            int level = slotSound##SRC.fadeLevel; \
            if (sample != slotSound##SRC.sample) { \
                level -= dt; \
                if (level < 0) { \
                    level = 0; \
                    slotSound##SRC.SetSample(sample); \
                    slotSurface##SRC = entry; \
                } \
            } else { \
                level += dt; \
            } \
            if (level > 0x100) \
                level = 0x100; \
            slotSound##SRC.fadeLevel = level; \
            SampleHolder* ref = slotSurface##SRC; \
            if (ref) { \
                float x = XEXPR; \
                float volume = SoundVolumeCurve(x, ref) * g_volumes.engine / 100.0f; \
                float pitch = SoundPitchCurve(x, ref); \
                float f = (float)level * kFadeStep; \
                if (*(int*)&f < 0) \
                    f = 0.0f; \
                else if (*(int*)&f > 0x3f800000) \
                    f = 1.0f; \
                slotSound##SRC.SetVolume(FloatToInt(f * volume)); \
                slotSound##SRC.SetRate((int)((float)sample->rate * pitch)); \
                slotSound##SRC.SetRange(slotSurface##SRC->atten.x, slotSurface##SRC->atten.y); \
            } \
        } else { \
            slotSound##SRC.SetVolume(0); \
            slotSound##SRC.fadeLevel = 0; \
        } \
    }

// FUNCTION: RALLYTROPHY 0x467440
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
// Car::UpdateSounds(dt): per-frame update of the speech/crash one-shots, the engine and exhaust layers and the surface loops.
// Exact: viewOffset is a float read twice in the cockpit branch, the second speed uses SoundVelocity::LengthYZX
// ((y*y + z*z) + x*x as a member, z read before the pointer add), the averages overwrite the sums, the world
// positions are named engine/exhaust (VC6 breaks their slot tie by name). The TRANSFORM_ADD macros are inline asm.
// History: analysis/history/car_sounds.md
void Car::UpdateSounds(int dt)
{
    int i;
    SampleHolder* entry;
    Sample* sample;
    int own = player->local;
    if (own) {
        for (i = 0; i < 8; i++) {
            QueuedSpeech* q = &speechQueue[i];
            if (q->id > 0 && q->timeout >= raceTime) {
                g_soundSystem->QueueSpeech(q->id, q->aux, 0);
                q->id = 0;
            }
        }
        if (replayMode != 2) {
            if (g_assists.speechEnabled) {
                if (hardHits && raceTime - hitSpeechTime > 5000) {
                    int id;
                    if ((rand() & 0xff) < 0x5c)
                        id = 0x2f;
                    else
                        id = rand() % 10 + 0x2f;
                    int slot = speechQueueHead;
                    speechQueue[slot].id = id;
                    speechQueue[slot].aux = 0;
                    speechQueue[slot].timeout = raceTime + 1000;
                    speechQueueHead = (speechQueueHead + 1) & 7;
                    hitSpeechTime = raceTime;
                }
                if (respawnCount) {
                    int t = raceTime;
                    if (t - respawnSpeechTime > 5000) {
                        int id;
                        if ((rand() & 0xff) < 0x5c)
                            id = 0x39;
                        else
                            id = rand() % 7 + 0x39;
                        g_soundSystem->QueueSpeech(id, 0, 0);
                        respawnSpeechTime = t;
                    }
                }
            }
            int t = raceTime;
            if (t - placeSpeechTime > 10000) {
                if (stage->NearSphere(&body->position.x, 80.0f)) {
                    if ((rand() & 0xff) < 0x80) {
                        int r = rand() % 2;
                        g_soundSystem->QueueSpeech(r + 0x40, 2, 0);
                    }
                    placeSpeechTime = t;
                }
            }
        }
        if (lightBreaks) {
            SoundSource* src = &lightSmashSound;
            src->SetSample(crashSample[2]);
            src->SetVolume(g_volumes.effects * 127 / 100);
            src->SetPosition(&lightPos);
            src->Play();
        }
        if (windowBreaks) {
            SoundSource* src = &windowSmashSound;
            src->SetSample(crashSample[rand() & 1]);
            src->SetVolume(g_volumes.effects * 127 / 100);
            src->SetPosition(&windowPos);
            src->Play();
        }
        if (hardCount) {
            SoundSource* src = &impactSound;
            src->SetSample(crashSample[3 + (rand() & 1)]);
            src->SetVolume(hardVolume * g_volumes.effects / 100);
            src->SetPosition(&hardPos);
            src->Play();
        } else if (softCount) {
            SoundSource* src = &impactSound;
            src->SetSample(crashSample[5 + (rand() & 1)]);
            src->SetVolume(softVolume * g_volumes.effects / 100);
            src->SetPosition(&softPos);
            src->Play();
        }
    }
    hardHits = 0;
    respawnCount = 0;
    windowBreaks = 0;
    lightBreaks = 0;
    hardCount = 0;
    hardVolume = 0;
    softCount = 0;
    softVolume = 0;

    {
        float smoothed = drivetrain.GetSmoothedRpm();
        float rpm = smoothed + throttleRpm * throttle;
        float fade[3];
        int volumes[3];
        fade[0] = SoundRangeFade(rpm, &engineLayer[1].range, engineLayer[1].fade, 0, 1);
        fade[1] = SoundRangeFade(rpm, &engineLayer[2].range, engineLayer[2].fade, 1, 1);
        fade[2] = SoundRangeFade(rpm, &engineLayer[3].range, engineLayer[3].fade, 1, 0);
        for (i = 0; i < 3; i++) {
            SoundLayer* layer = &engineLayer[1 + i];
            int volume = FloatToInt((layer->acc * throttle + layer->volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer->sample->rate;
                layer->source.SetRate((int)((float)rate * rpm / layer->range.rateDivisor));
            }
            layer->source.SetVolume(volume * g_volumes.engine / 100);
        }
        fade[0] = SoundRangeFade(rpm, &exhaustLayer[1].range, exhaustLayer[1].fade, 0, 1);
        fade[1] = SoundRangeFade(rpm, &exhaustLayer[2].range, exhaustLayer[2].fade, 1, 1);
        fade[2] = SoundRangeFade(rpm, &exhaustLayer[3].range, exhaustLayer[3].fade, 1, 0);
        for (i = 0; i < 3; i++) {
            SoundLayer* layer = &exhaustLayer[1 + i];
            int volume = FloatToInt((layer->acc * throttle + layer->volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer->sample->rate;
                layer->source.SetRate((int)((float)rate * rpm / layer->range.rateDivisor));
            }
            layer->source.SetVolume(volume * g_volumes.engine / 100);
        }

    }
    Vec3 engine; // world positions of the engine and exhaust sounds (VC6 breaks their slot tie by name)
    Vec3 exhaust;
    Vec3 engineLoc = this->engineLoc;
    Vec3 exhaustLoc = this->exhaustLoc;
    if (cockpit) {
        engineLoc.x = interiorLoc.x;
        exhaustLoc.x = interiorLoc.x;
    }
    {
        const float* trans = (const float*)&body->position;
        const float* matrix = body->local.m;
        const float* point = (const float*)&engineLoc;
        float* result = (float*)&engine;
        TRANSFORM_ADD();
    }
    {
        const float* trans = (const float*)&body->position;
        const float* matrix = body->local.m;
        const float* point = (const float*)&exhaustLoc;
        float* result = (float*)&exhaust;
        TRANSFORM_ADD();
    }
    for (i = 0; i < 4; i++) {
        engineLayer[i].source.SetPosition(&engine);
        exhaustLayer[i].source.SetPosition(&exhaust);
    }

    if (player->local) {
        int nIds = 0;
        int best = 0;
        int bestId = -1;
        int counts[4];
        int ids[4];
        for (i = 0; i < 4; i++) {
            if (wheel[i].active && wheelSurface[i] < 15) {
                int surf = wheelSurface[i];
                int j;
                for (j = 0; j < nIds; j++) {
                    if (ids[j] == surf) {
                        if (++counts[j] > best) {
                            best = counts[j];
                            bestId = surf;
                        }
                        break;
                    }
                }
                if (j >= nIds) {
                    ids[nIds] = surf;
                    counts[nIds] = 1;
                    nIds++;
                    if (!best) {
                        best = 1;
                        bestId = surf;
                    }
                }
            }
        }
        if (!best) {
            slotSound0.SetVolume(0);
            slotSound1.SetVolume(0);
            slotSound2.SetVolume(0);
            slotSound3.SetVolume(0);
            slotSound4.SetVolume(0);
            return;
        }
        slotSound0.SetVolume(0);
        slotSound1.SetVolume(0);
        slotSound2.SetVolume(0);
        slotSound3.SetVolume(0);
        slotSound4.SetVolume(0);
        slotSound0.SetPosition(&body->position);
        slotSound1.SetPosition(&body->position);
        slotSound2.SetPosition(&body->position);
        slotSound3.SetPosition(&body->position);
        slotSound4.SetPosition(&body->position);

        float sum68 = 0, sum64 = 0, sum6c = 0, sum70 = 0;
        int n = 0;
        for (i = 0; i < 4; i++) {
            Wheel* w = &wheel[i];
            if (w->active) {
                sum68 += w->lonSlipRatio;
                // 2026-12-24 (iteration 344): the three slips through accessors of the wheel (were members in parentheses). Previous lines: commit fe3d8011.
                sum64 += w->GetSlipAngle();
                sum6c += w->GetLonSlipSpeed();
                sum70 += w->GetLatSlipSpeed();
                n++;
            }
        }
        float inv = 1.0f / (float)n;
        sum64 *= inv;
        sum6c *= inv;
        sum70 *= inv;

        SURFACE_BLOCK(0, GetRollSound, body->vel.Length(), 1)
        SURFACE_BLOCK(1, GetGroundSound, ((SoundVelocity&)body->vel).LengthYZX(), 1)
        SURFACE_BLOCK(2, GetSlideSound, (float)(fabs(sum70) * fabs(sum64) * 0.6366197546520227), 1) // the original's double 0x3fe45f306446f9b4
        SURFACE_BLOCK(3, GetAccelerationSound, sum6c, sum6c > 0)
        SURFACE_BLOCK(4, GetBrakeSound, (float)fabs(sum6c), sum6c < 0)
    }
}

// FUNCTION: RALLYTROPHY 0x468410
float SoundRangeFade(float x, const SoundRange* r, float fade, int lowSide, int highSide)
{
    float result = 1.0f;
    if (!(x < r->low) && x <= r->high) {
        return 1.0f;
    }
    if (x < r->low && lowSide) {
        float d = r->low - x;
        if (d >= fade) {
            return 0.0f;
        }
        result = 1.0f - d / fade;
    } else if (x > r->high && highSide) {
        float d = x - r->high;
        if (d >= fade) {
            return 0.0f;
        }
        result = 1.0f - d / fade;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4684b0
float SoundVolumeCurve(float x, const SampleHolder* c)
{
    if (x > c->volRange.x) {
        if (x > c->volRange.y) {
            return c->volMinMax.y;
        }
        float t = (x - c->volRange.x) / (c->volRange.y - c->volRange.x);
        return (1.0f - t) * c->volMinMax.x + t * c->volMinMax.y;
    }
    return c->volMinMax.x;
}

// FUNCTION: RALLYTROPHY 0x468500
float SoundPitchCurve(float x, const SampleHolder* c)
{
    if (x > c->pitchRange.x) {
        if (x > c->pitchRange.y) {
            return c->pitchMinMax.y;
        }
        float t = (x - c->volRange.x) / (c->pitchRange.y - c->pitchRange.x);
        return (1.0f - t) * c->pitchMinMax.x + t * c->pitchMinMax.y;
    }
    return c->pitchMinMax.x;
}

// 2026-12-25 (iteration 361): LengthSquared is gone, Vec3::SquaredLength() (same bytes). Previous lines: commit a957b479.

// FUNCTION: RALLYTROPHY 0x468550
// 2026-12-24 (iteration 341): on the Car's own members (was a view cast of `this`). Previous lines: commit a8c87605.
void Car::UpdateSurfaceSound()
{
    int i;
    const Vec3* pos = &body->position;
    PaceNote* z = stage->FindPaceNote(&body->position.x);
    if (z && z != lastPaceNote) {
        Vec3 d(*pos);
        d -= z->position;
        d.y = 0;
        if (d.SquaredLength() < 100.0f) {
            d.y = 0;
            if ((float)fabs(d.x * z->direction.x + d.y * z->direction.y + d.z * z->direction.z) < 0.5f) {
                paceNoteRing[paceNoteRingHead] = z;
                paceNoteRingHead = (paceNoteRingHead + 1) & 15;
                for (i = 0; i < 4; i++) {
                    z->done[i] = 0;
                    int id = z->sound[i];
                    if (id != -1) {
                        int* done = 0;
                        if (id < 14 || id > 15) {
                            done = &z->done[i];
                        }
                        g_soundSystem->QueueSpeech(id, 1, done);
                    }
                }
                lastPaceNote = z;
            }
        }
    }
    for (int n = 0; n < 16; n++) {
        PaceNote* queued = paceNoteRing[n];
        if (queued) {
            for (i = 0; i < 4; i++) {
                if (queued->done[i]) {
                    queued->done[i] = 0;
                    queue.Push(queued->sound[i], raceTime);
                }
            }
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4686f0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x468710
// SYMBOL: _$E22
