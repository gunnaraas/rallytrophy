// The sounds of a car: engine, exhaust, surfaces, crashes and the speech of the pace notes.
#include "stage.h"             // Stage
#include "car.h"
#include "race.h"
#include "rallytrophy.h"
#include "drivetrain.h"
#include "car_sounds.h"
#include "config_type.h"
#include <math.h>
#include <stdlib.h>
#include <stddef.h>
#include "debug_log.h"
#include "x87_xform.h"

float SoundRangeFade(float x, const SoundRange* r, float fade, int lowSide, int highSide); // 0x468410
float SoundVolumeCurve(float x, const SampleHolder* c);   // 0x4684b0
float SoundPitchCurve(float x, const SampleHolder* c);   // 0x468500

// A constant of this file (the literal 1 / 256 is at 0x4e16f8).
static const float kFadeStep = 1.0f / 256.0f;  // 0x4e1e98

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

// Gives sound slot k its 3D parameters: the sample, silent, looping, nearly flat range.
// fakematch: 2026-12-24: takes the Car and an index; with a SoundSource reference InitSounds is 2289 of 2361 bytes and
// 503 of them differ.
static inline void InitSlot(Car* car, int k, Sample* sample, unsigned priority)
{
    car->Slot(k).source.SetSample(sample);
    car->Slot(k).source.SetVolume(0);
    car->Slot(k).source.SetLoop(true);
    car->Slot(k).source.Set3D(true);
    car->Slot(k).source.SetRange(0.1f, 1.0f);
    car->Slot(k).source.priorityClass = priority;
    car->Slot(k).surface = 0;
}

// Gives crash source k its 3D parameters: silent, one-shot.
static inline void InitCrash(Car* car, int k, unsigned priority)
{
    car->CrashSound(k).SetVolume(0);
    car->CrashSound(k).SetLoop(false);
    car->CrashSound(k).Set3D(true);
    car->CrashSound(k).SetRange(5.0f, 300.0f);
    car->CrashSound(k).priorityClass = priority;
}

// Reads Sounds.ini in the directory of the car and loads the engine, exhaust and crash samples.
// The slot and crash sources must be set up through InitSlot and InitCrash with an int index for the match.
// FUNCTION: RALLYTROPHY 0x4666a0
// History: analysis/history/car_sounds.md
void Car::InitSounds(const std::string& dir)
{
    int i;
    DEBUG_LOG("audioinit");
    for (i = 0; i < 4; i++) {
        engineLayer[i].sample = 0;
        engineLayer[i].source.Set3D(true);
        engineLayer[i].source.SetLoop(true);
        engineLayer[i].source.SetRange(5.0f, 150.0f);
        engineLayer[i].source.priorityClass = 0xf;
        exhaustLayer[i].sample = 0;
        exhaustLayer[i].source.Set3D(true);
        exhaustLayer[i].source.SetLoop(true);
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
        engineLoc = config.GetVector3("EngineLoc");
        exhaustLoc = config.GetVector3("ExhaustLoc");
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
        windowSmashSample[0] = g_soundSystem->LoadSample("data/soundfx/window_smash1.wav");
        windowSmashSample[1] = g_soundSystem->LoadSample("data/soundfx/window_smash2.wav");
        lightSmashSample = g_soundSystem->LoadSample("data/soundfx/light_smash.wav");
        hardCrashSample[0] = g_soundSystem->LoadSample("data/soundfx/hard_crash1.wav");
        hardCrashSample[1] = g_soundSystem->LoadSample("data/soundfx/hard_crash2.wav");
        softCrashSample[0] = g_soundSystem->LoadSample("data/soundfx/soft_crash1.wav");
        softCrashSample[1] = g_soundSystem->LoadSample("data/soundfx/soft_crash2.wav");
        InitCrash(this, 1, 3);
        InitCrash(this, 2, 1);
        InitCrash(this, 0, 2);
    }
}

// FUNCTION: RALLYTROPHY 0x466fe0
void Car::ReleaseSounds()
{
    DEBUG_LOG("audiodeinit");
    StopSounds();
    if (g_soundSystem) {
        int i;
        for (i = 0; i < 3; i++) {
            g_soundSystem->ReleaseSample(engineLayer[i + 1].sample);
            g_soundSystem->ReleaseSample(engineLayer[i + 5].sample);
            engineLayer[i + 1].sample = 0;
            engineLayer[i + 5].sample = 0;
        }
        g_soundSystem->ReleaseSample(windowSmashSample[0]);
        g_soundSystem->ReleaseSample(windowSmashSample[1]);
        g_soundSystem->ReleaseSample(lightSmashSample);
        g_soundSystem->ReleaseSample(hardCrashSample[0]);
        g_soundSystem->ReleaseSample(hardCrashSample[1]);
        g_soundSystem->ReleaseSample(softCrashSample[0]);
        g_soundSystem->ReleaseSample(softCrashSample[1]);
    }
}

// Adds the sound sources of the car to the sound system and starts the loops silent; surfaces and crashes only for a
// local player.
// FUNCTION: RALLYTROPHY 0x4670c0
void Car::StartSounds()
{
    int i;
    speechQueueHead = 0;
    for (i = 0; i < 8; i++) {
        speechQueue[i].id = 0;
    }
    DEBUG_LOG("audiostart");
    for (i = 1; i <= 3; i++) {
        DEBUG_LOG("set volumes");
        engineLayer[i].source.SetVolume(0);
        exhaustLayer[i].source.SetVolume(0);
        DEBUG_LOG("add engine sounds");
        g_soundSystem->AddSource(&engineLayer[i].source);
        g_soundSystem->AddSource(&exhaustLayer[i].source);
        DEBUG_LOG("play");
        engineLayer[i].source.Play();
        exhaustLayer[i].source.Play();
    }
    DEBUG_LOG("dummy samples");
    Sample* idle = engineLayer[1].sample;
    slot0.source.SetSample(idle);
    slot2.source.SetSample(idle);
    slot3.source.SetSample(idle);
    slot4.source.SetSample(idle);
    slot1.source.SetSample(idle);
    slot0.surface = 0;
    slot2.surface = 0;
    slot3.surface = 0;
    slot4.surface = 0;
    slot1.surface = 0;
    if (player->local) {
        DEBUG_LOG("add surface sounds");
        g_soundSystem->AddSource(&slot0.source);
        g_soundSystem->AddSource(&slot2.source);
        g_soundSystem->AddSource(&slot3.source);
        g_soundSystem->AddSource(&slot4.source);
        g_soundSystem->AddSource(&slot1.source);
        g_soundSystem->AddSource(&windowSmashSound);
        g_soundSystem->AddSource(&impactSound);
        g_soundSystem->AddSource(&lightSmashSound);
        DEBUG_LOG("start sounds");
        slot0.source.fadeLevel = 0;
        slot0.source.Play();
        slot0.source.SetVolume(0);
        slot2.source.fadeLevel = 0;
        slot2.source.Play();
        slot2.source.SetVolume(0);
        slot3.source.fadeLevel = 0;
        slot3.source.Play();
        slot3.source.SetVolume(0);
        slot4.source.fadeLevel = 0;
        slot4.source.Play();
        slot4.source.SetVolume(0);
        slot1.source.fadeLevel = 0;
        slot1.source.Play();
        slot1.source.SetVolume(0);
        DEBUG_LOG("audio start ok");
    }
}

// FUNCTION: RALLYTROPHY 0x4672c0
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
        slot0.source.Stop();
        slot2.source.Stop();
        slot3.source.Stop();
        slot4.source.Stop();
        slot1.source.Stop();
        windowSmashSound.Stop();
        lightSmashSound.Stop();
        impactSound.Stop();
        g_soundSystem->RemoveSource(&slot0.source);
        g_soundSystem->RemoveSource(&slot2.source);
        g_soundSystem->RemoveSource(&slot3.source);
        g_soundSystem->RemoveSource(&slot4.source);
        g_soundSystem->RemoveSource(&slot1.source);
        g_soundSystem->RemoveSource(&windowSmashSound);
        g_soundSystem->RemoveSource(&impactSound);
        g_soundSystem->RemoveSource(&lightSmashSound);
    }
}

#include "float_to_int.h"

// One looped surface source: fades the stage's surface sound for `x` in or out and applies the curves.
#define SURFACE_BLOCK(SRC, GETTER, XEXPR, GUARD) \
    { \
        entry = stage->GETTER(bestId); \
        sample = entry->sample; \
        if (sample && GUARD) { \
            int level = slot##SRC.source.fadeLevel; \
            if (sample != slot##SRC.source.sample) { \
                level -= dt; \
                if (level < 0) { \
                    level = 0; \
                    slot##SRC.source.SetSample(sample); \
                    slot##SRC.surface = entry; \
                } \
            } else { \
                level += dt; \
            } \
            if (level > 0x100) \
                level = 0x100; \
            slot##SRC.source.fadeLevel = level; \
            SampleHolder* ref = slot##SRC.surface; \
            if (ref) { \
                float x = XEXPR; \
                float volume = SoundVolumeCurve(x, ref) * g_volumes.engine / 100.0f; \
                float pitch = SoundPitchCurve(x, ref); \
                float f = (float)level * kFadeStep; \
                if (*(int*)&f < 0) \
                    f = 0.0f; \
                else if (*(int*)&f > 0x3f800000) \
                    f = 1.0f; \
                slot##SRC.source.SetVolume(FloatToInt(f * volume)); \
                slot##SRC.source.SetRate((int)((float)sample->rate * pitch)); \
                slot##SRC.source.SetRange(slot##SRC.surface->atten.x, slot##SRC.surface->atten.y); \
            } \
        } else { \
            slot##SRC.source.SetVolume(0); \
            slot##SRC.source.fadeLevel = 0; \
        } \
    }

// Updates per frame (dt in ms) the speech and crash one-shots, the engine and exhaust layers and the surface loops. The
// one-shots, speech and surface loops are only for a local player.
// The second read of viewOffset and the names `engine` and `exhaust` must stay for the match.
// fakematch: 2027-01-02: which expressions have a name is picked: the layers and wheels have one, the queue entries and
// sound slots are written out, and the first loop has its own `i`; with any other choice 6 bytes differ.
// FUNCTION: RALLYTROPHY 0x467440
// History: analysis/history/car_sounds.md
void Car::UpdateSounds(int dt)
{
    int i;
    SampleHolder* entry;
    Sample* sample;
    int own = player->local;
    if (own) {
        for (int i = 0; i < 8; i++) {
            if (speechQueue[i].id > 0 && speechQueue[i].timeout >= raceTime) {
                DEBUG_LOG("pending: %i", speechQueue[i].id);
                g_soundSystem->QueueSpeech(speechQueue[i].id, speechQueue[i].aux, 0);
                speechQueue[i].id = 0;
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
                if (stage->AnimalWithin(&body->position.x, 80.0f)) {
                    if ((rand() & 0xff) < 0x80) {
                        int r = rand() % 2;
                        g_soundSystem->QueueSpeech(r + 0x40, 2, 0);
                    }
                    placeSpeechTime = t;
                }
            }
        }
        if (lightBreaks) {
            lightSmashSound.SetSample(lightSmashSample);
            lightSmashSound.SetVolume(g_volumes.effects * 127 / 100);
            lightSmashSound.SetPosition(&lightPos);
            lightSmashSound.Play();
        }
        if (windowBreaks) {
            windowSmashSound.SetSample(windowSmashSample[rand() & 1]);
            windowSmashSound.SetVolume(g_volumes.effects * 127 / 100);
            windowSmashSound.SetPosition(&windowPos);
            windowSmashSound.Play();
        }
        if (hardCount) {
            impactSound.SetSample(hardCrashSample[rand() & 1]);
            impactSound.SetVolume(hardVolume * g_volumes.effects / 100);
            impactSound.SetPosition(&hardPos);
            impactSound.Play();
        } else if (softCount) {
            impactSound.SetSample(softCrashSample[rand() & 1]);
            impactSound.SetVolume(softVolume * g_volumes.effects / 100);
            impactSound.SetPosition(&softPos);
            impactSound.Play();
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
            SoundLayer& layer = engineLayer[1 + i];
            int volume = FloatToInt((layer.acc * throttle + layer.volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer.sample->rate;
                layer.source.SetRate((int)((float)rate * rpm / layer.range.rateDivisor));
            }
            layer.source.SetVolume(volume * g_volumes.engine / 100);
        }
        fade[0] = SoundRangeFade(rpm, &exhaustLayer[1].range, exhaustLayer[1].fade, 0, 1);
        fade[1] = SoundRangeFade(rpm, &exhaustLayer[2].range, exhaustLayer[2].fade, 1, 1);
        fade[2] = SoundRangeFade(rpm, &exhaustLayer[3].range, exhaustLayer[3].fade, 1, 0);
        for (i = 0; i < 3; i++) {
            SoundLayer& layer = exhaustLayer[1 + i];
            int volume = FloatToInt((layer.acc * throttle + layer.volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer.sample->rate;
                layer.source.SetRate((int)((float)rate * rpm / layer.range.rateDivisor));
            }
            layer.source.SetVolume(volume * g_volumes.engine / 100);
        }

    }
    Vec3 engine; // world positions of the engine and exhaust sounds
    Vec3 exhaust;
    Vec3 engineLoc = this->engineLoc;
    Vec3 exhaustLoc = this->exhaustLoc;
    if (cockpit) {
        engineLoc.x = interiorLoc.x;
        exhaustLoc.x = interiorLoc.x;
    }
    X87XformT(&engine.x, &engineLoc.x, body->local.m, &body->position.x);
    X87XformT(&exhaust.x, &exhaustLoc.x, body->local.m, &body->position.x);
    for (i = 0; i < 4; i++) {
        engineLayer[i].source.SetPosition(&engine);
        exhaustLayer[i].source.SetPosition(&exhaust);
    }

    if (player->local) {
        int nIds = 0;
        // The surface under most wheels gives the five loops (roll, ground, slide, acceleration, brake).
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
            slot0.source.SetVolume(0);
            slot1.source.SetVolume(0);
            slot2.source.SetVolume(0);
            slot3.source.SetVolume(0);
            slot4.source.SetVolume(0);
            return;
        }
        slot0.source.SetVolume(0);
        slot1.source.SetVolume(0);
        slot2.source.SetVolume(0);
        slot3.source.SetVolume(0);
        slot4.source.SetVolume(0);
        slot0.source.SetPosition(&body->position);
        slot1.source.SetPosition(&body->position);
        slot2.source.SetPosition(&body->position);
        slot3.source.SetPosition(&body->position);
        slot4.source.SetPosition(&body->position);

        float sum68 = 0, sum64 = 0, sum6c = 0, sum70 = 0;
        int n = 0;
        for (i = 0; i < 4; i++) {
            Wheel& w = wheel[i];
            if (w.active) {
                sum68 += w.lonSlipRatio;
                sum64 += w.GetSlipAngle();
                sum6c += w.GetLonSlipSpeed();
                sum70 += w.GetLatSlipSpeed();
                n++;
            }
        }
        float inv = 1.0f / (float)n;
        sum64 *= inv;
        sum6c *= inv;
        sum70 *= inv;

        SURFACE_BLOCK(0, GetRollSound, body->vel.Length(), 1)
        SURFACE_BLOCK(1, GetGroundSound, body->vel.Length(), 1)
        // The original's double 0x3fe45f306446f9b4.
        SURFACE_BLOCK(2, GetSlideSound, (float)(fabs(sum70) * fabs(sum64) * 0.6366197546520227), 1)
        SURFACE_BLOCK(3, GetAccelerationSound, sum6c, sum6c > 0)
        SURFACE_BLOCK(4, GetBrakeSound, (float)fabs(sum6c), sum6c < 0)
    }
}

// The volume factor 0..1 of an engine or exhaust layer at engine speed x: 1 inside its range, falling to 0 over `fade`
// outside, on the sides asked for.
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

// Maps x from volRange to volMinMax, limited at both ends.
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

// Maps x from pitchRange to pitchMinMax, limited at both ends. The original subtracts volRange.x instead of
// pitchRange.x in between.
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

// Pace notes: when the car passes a new one (within 10 m of it, and at most 0.5 m before or behind it along its
// direction), queues its up to four speech samples. The picture of each goes to the queue on the screen when the sound
// system reports the sample through `started`; samples 14 and 15 have no picture.
// FUNCTION: RALLYTROPHY 0x468550
void Car::UpdatePaceNotes()
{
    int i;
    PaceNote* z = stage->FindPaceNote(&body->position.x);
    if (z && z != lastPaceNote) {
        Vec3 d(body->position);
        d -= z->position;
        d.y = 0;
        if (d.SquaredLength() < 100.0f) {
            d.y = 0;
            if ((float)fabs(d.x * z->direction.x + d.y * z->direction.y + d.z * z->direction.z) < 0.5f) {
                paceNoteRing[paceNoteRingHead] = z;
                paceNoteRingHead = (paceNoteRingHead + 1) & 15;
                for (i = 0; i < 4; i++) {
                    z->started[i] = 0;
                    int id = z->sound[i];
                    if (id != -1) {
                        int* started = 0;
                        if (id < 14 || id > 15) {
                            started = &z->started[i];
                        }
                        g_soundSystem->QueueSpeech(id, 1, started);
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
                if (queued->started[i]) {
                    queued->started[i] = 0;
                    queue.Push(queued->sound[i], raceTime);
                }
            }
        }
    }
}

// The guard of the STL headers.

// FUNCTION: RALLYTROPHY 0x4686f0
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x468710
// SYMBOL: _$E22
