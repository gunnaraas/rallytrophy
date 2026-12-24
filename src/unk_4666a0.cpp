// Car sounds (0x4666a0-0x46871f, stub 0x4686f0). Map: analysis/range-4666a0.md section 2.
#include "stage.h"             // 2026-12-24 (iteration 336): the Stage (was the SoundStage view)
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_46a8a0.h"
#include "unk_4666a0.h"
#include "config_type.h"
#include <math.h>
#include <stdlib.h>
#include <stddef.h>

// The Car as the sound update sees it: the drivetrain at +0xdb8 (CarSoundView has no member there).
// 2026-12-15 (iteration 199): CarSoundView::drive (unk_4666a0.h) is that member now; the CarDriveView struct is gone.
typedef char CarSoundView_drive_check[offsetof(CarSoundView, drivetrain) == 0xdb8 ? 1 : -1];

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

#define COPYR(dst, src) \
    do { \
        const ConfigVector3& c_ = (src); \
        (dst).low = c_.values[0]; \
        (dst).rateDivisor = c_.values[1]; \
        (dst).high = c_.values[2]; \
    } while (0)

#define COPY3(dst, src) \
    do { \
        const ConfigVector3& c_ = (src); \
        (dst).x = c_.values[0]; \
        (dst).y = c_.values[1]; \
        (dst).z = c_.values[2]; \
    } while (0)

// Gives sound slot k its 3D parameters: the sample, silent, looping, nearly flat range. The slot is
// addressed by index: through a slot pointer VC6 sinks the flag stores below the SetRange pushes.
// Gives a sound slot its 3D parameters: the sample, silent, looping, nearly flat range.
static inline void InitSlot(CarSoundView* v, int k, Sample* sample, unsigned priority)
{
    v->slot[k].source.SetSample(sample);
    v->slot[k].source.SetVolume(0);
    v->slot[k].source.is3D = v->slot[k].source.loop = true;
    v->slot[k].source.SetRange(0.1f, 1.0f);
    v->slot[k].source.priorityClass = priority;
    v->slot[k].surface = 0;
}

// Gives crash source k its 3D parameters: silent, one-shot.
static inline void InitCrash(CarSoundView* v, int k, unsigned priority)
{
    v->crash[k].SetVolume(0);
    v->crash[k].loop = false;
    v->crash[k].is3D = true;
    v->crash[k].SetRange(5.0f, 300.0f);
    v->crash[k].priorityClass = priority;
}

// FUNCTION: RALLYTROPHY 0x4666a0
// Exact, no steering: the slot/crash sources are set up through InitSlot/InitCrash with an int index, which makes
// VC6 interleave the is3D/loop byte stores with the SetRange argument pushes as the original does (a constant
// element address or a pointer local sinks them below the pushes).
// History: analysis/history/unk_4666a0.md
void Car::InitSounds(const std::string& dir)
{
    CarSoundView* v = (CarSoundView*)this;
    int i;
    for (i = 0; i < 4; i++) {
        v->layer[i].sample = 0;
        v->layer[i].source.loop = v->layer[i].source.is3D = true;
        v->layer[i].source.SetRange(5.0f, 150.0f);
        v->layer[i].source.priorityClass = 0xf;
        v->layer[i + 4].sample = 0;
        v->layer[i + 4].source.loop = v->layer[i + 4].source.is3D = true;
        v->layer[i + 4].source.SetRange(7.0f, 300.0f);
        v->layer[i + 4].source.priorityClass = 0xf;
    }
    Config config;
    config.Define(SoundKeys, 25);
    config.Load(SoundPath(dir, "Sounds.ini").c_str(), true, false, 0);
    ConfigVector2 engineAtt = config.GetVector2("EngineAttenuation");
    ConfigVector2 exhaustAtt = config.GetVector2("ExhaustAttenuation");
    for (i = 0; i < 4; i++) {
        v->layer[i].source.SetRange(engineAtt.values[0], engineAtt.values[1]);
        v->layer[i + 4].source.SetRange(exhaustAtt.values[0], exhaustAtt.values[1]);
    }
    if (g_soundSystem) {
        NameString name;
        name.Assign(SoundPath(dir, config.GetString("EngineSound1")), 0, std::string::npos);
        v->layer[1].source.SetSample(v->layer[1].sample = g_soundSystem->LoadSample(name.c_str()));
        name.Assign(SoundPath(dir, config.GetString("EngineSound2")), 0, std::string::npos);
        v->layer[2].source.SetSample(v->layer[2].sample = g_soundSystem->LoadSample(name.c_str()));
        name.Assign(SoundPath(dir, config.GetString("EngineSound3")), 0, std::string::npos);
        v->layer[3].source.SetSample(v->layer[3].sample = g_soundSystem->LoadSample(name.c_str()));
        name.Assign(SoundPath(dir, config.GetString("ExhaustSound1")), 0, std::string::npos);
        v->layer[5].source.SetSample(v->layer[5].sample = g_soundSystem->LoadSample(name.c_str()));
        name.Assign(SoundPath(dir, config.GetString("ExhaustSound2")), 0, std::string::npos);
        v->layer[6].source.SetSample(v->layer[6].sample = g_soundSystem->LoadSample(name.c_str()));
        name.Assign(SoundPath(dir, config.GetString("ExhaustSound3")), 0, std::string::npos);
        v->layer[7].source.SetSample(v->layer[7].sample = g_soundSystem->LoadSample(name.c_str()));
        COPY3(v->engineLoc, config.GetVector3("EngineLoc"));
        COPY3(v->exhaustLoc, config.GetVector3("ExhaustLoc"));
        COPYR(v->layer[1].range, config.GetVector3("EngineSound1Range"));
        COPYR(v->layer[2].range, config.GetVector3("EngineSound2Range"));
        COPYR(v->layer[3].range, config.GetVector3("EngineSound3Range"));
        COPYR(v->layer[5].range, config.GetVector3("ExhaustSound1Range"));
        COPYR(v->layer[6].range, config.GetVector3("ExhaustSound2Range"));
        COPYR(v->layer[7].range, config.GetVector3("ExhaustSound3Range"));
        float engineFade = config.GetFloat("EngineSoundFadeRange");
        float engineVolume = config.GetFloat("EngineSoundVolume");
        float engineAcc = config.GetFloat("EngineSoundVolumeAcc");
        float exhaustFade = config.GetFloat("ExhaustSoundFadeRange");
        float exhaustVolume = config.GetFloat("ExhaustSoundVolume");
        float exhaustAcc = config.GetFloat("ExhaustSoundVolumeAcc");
        v->throttleRpm = config.GetFloat("EngineThrottleRpm");
        for (i = 0; i < 4; i++) {
            v->layer[i].fade = engineFade;
            v->layer[i].volume = engineVolume;
            v->layer[i].acc = engineAcc;
            v->layer[i + 4].fade = exhaustFade;
            v->layer[i + 4].volume = exhaustVolume;
            v->layer[i + 4].acc = exhaustAcc;
        }
        Sample* idle = v->layer[1].sample;
        InitSlot(v, 0, idle, 0xe);
        InitSlot(v, 1, idle, 0xa);
        InitSlot(v, 2, idle, 0xe);
        InitSlot(v, 4, idle, 0xa);
        InitSlot(v, 3, idle, 0xa);
        v->crashSample[0] = g_soundSystem->LoadSample("data/soundfx/window_smash1.wav");
        v->crashSample[1] = g_soundSystem->LoadSample("data/soundfx/window_smash2.wav");
        v->crashSample[2] = g_soundSystem->LoadSample("data/soundfx/light_smash.wav");
        v->crashSample[3] = g_soundSystem->LoadSample("data/soundfx/hard_crash1.wav");
        v->crashSample[4] = g_soundSystem->LoadSample("data/soundfx/hard_crash2.wav");
        v->crashSample[5] = g_soundSystem->LoadSample("data/soundfx/soft_crash1.wav");
        v->crashSample[6] = g_soundSystem->LoadSample("data/soundfx/soft_crash2.wav");
        InitCrash(v, 1, 3);
        InitCrash(v, 2, 1);
        InitCrash(v, 0, 2);
    }
}

// FUNCTION: RALLYTROPHY 0x466fe0
void Car::ReleaseSounds()
{
    CarSoundView* v = (CarSoundView*)this;
    StopSounds();
    if (g_soundSystem) {
        int i;
        for (i = 0; i < 3; i++) {
            g_soundSystem->ReleaseSample(v->layer[i + 1].sample);
            g_soundSystem->ReleaseSample(v->layer[i + 5].sample);
            v->layer[i + 1].sample = 0;
            v->layer[i + 5].sample = 0;
        }
        g_soundSystem->ReleaseSample(v->crashSample[0]);
        g_soundSystem->ReleaseSample(v->crashSample[1]);
        g_soundSystem->ReleaseSample(v->crashSample[2]);
        g_soundSystem->ReleaseSample(v->crashSample[3]);
        g_soundSystem->ReleaseSample(v->crashSample[4]);
        g_soundSystem->ReleaseSample(v->crashSample[5]);
        g_soundSystem->ReleaseSample(v->crashSample[6]);
    }
}

// FUNCTION: RALLYTROPHY 0x4670c0
void Car::StartSounds()
{
    CarSoundView* v = (CarSoundView*)this;
    int i;
    v->crashHead = 0;
    for (i = 0; i < 8; i++) {
        v->crashSlot[i].id = 0;
    }
    for (i = 1; i <= 3; i++) {
        v->layer[i].source.SetVolume(0);
        v->layer[i + 4].source.SetVolume(0);
        g_soundSystem->AddSource(&v->layer[i].source);
        g_soundSystem->AddSource(&v->layer[i + 4].source);
        v->layer[i].source.Play();
        v->layer[i + 4].source.Play();
    }
    Sample* idle = v->layer[1].sample;
    v->slot[0].source.SetSample(idle);
    v->slot[2].source.SetSample(idle);
    v->slot[3].source.SetSample(idle);
    v->slot[4].source.SetSample(idle);
    v->slot[1].source.SetSample(idle);
    v->slot[0].surface = 0;
    v->slot[2].surface = 0;
    v->slot[3].surface = 0;
    v->slot[4].surface = 0;
    v->slot[1].surface = 0;
    if (v->player->local) {
        g_soundSystem->AddSource(&v->slot[0].source);
        g_soundSystem->AddSource(&v->slot[2].source);
        g_soundSystem->AddSource(&v->slot[3].source);
        g_soundSystem->AddSource(&v->slot[4].source);
        g_soundSystem->AddSource(&v->slot[1].source);
        g_soundSystem->AddSource(&v->crash[1]);
        g_soundSystem->AddSource(&v->crash[0]);
        g_soundSystem->AddSource(&v->crash[2]);
        v->slot[0].source.fadeLevel = 0;
        v->slot[0].source.Play();
        v->slot[0].source.SetVolume(0);
        v->slot[2].source.fadeLevel = 0;
        v->slot[2].source.Play();
        v->slot[2].source.SetVolume(0);
        v->slot[3].source.fadeLevel = 0;
        v->slot[3].source.Play();
        v->slot[3].source.SetVolume(0);
        v->slot[4].source.fadeLevel = 0;
        v->slot[4].source.Play();
        v->slot[4].source.SetVolume(0);
        v->slot[1].source.fadeLevel = 0;
        v->slot[1].source.Play();
        v->slot[1].source.SetVolume(0);
    }
}

// FUNCTION: RALLYTROPHY 0x4672c0
void Car::StopSounds()
{
    CarSoundView* v = (CarSoundView*)this;
    int i;
    v->crashHead = 0;
    for (i = 0; i < 8; i++) {
        v->crashSlot[i].id = 0;
    }
    for (i = 1; i <= 3; i++) {
        v->layer[i].source.Stop();
        v->layer[i + 4].source.Stop();
    }
    for (i = 1; i <= 3; i++) {
        g_soundSystem->RemoveSource(&v->layer[i].source);
        g_soundSystem->RemoveSource(&v->layer[i + 4].source);
    }
    if (v->player->local) {
        v->slot[0].source.Stop();
        v->slot[2].source.Stop();
        v->slot[3].source.Stop();
        v->slot[4].source.Stop();
        v->slot[1].source.Stop();
        v->crash[1].Stop();
        v->crash[2].Stop();
        v->crash[0].Stop();
        g_soundSystem->RemoveSource(&v->slot[0].source);
        g_soundSystem->RemoveSource(&v->slot[2].source);
        g_soundSystem->RemoveSource(&v->slot[3].source);
        g_soundSystem->RemoveSource(&v->slot[4].source);
        g_soundSystem->RemoveSource(&v->slot[1].source);
        g_soundSystem->RemoveSource(&v->crash[1]);
        g_soundSystem->RemoveSource(&v->crash[0]);
        g_soundSystem->RemoveSource(&v->crash[2]);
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
        entry = v->stage->GETTER(bestId); \
        sample = entry->sample; \
        if (sample && GUARD) { \
            int level = v->slot[SRC].source.fadeLevel; \
            if (sample != v->slot[SRC].source.sample) { \
                level -= dt; \
                if (level < 0) { \
                    level = 0; \
                    v->slot[SRC].source.SetSample(sample); \
                    v->slot[SRC].surface = entry; \
                } \
            } else { \
                level += dt; \
            } \
            if (level > 0x100) \
                level = 0x100; \
            v->slot[SRC].source.fadeLevel = level; \
            SampleHolder* ref = v->slot[SRC].surface; \
            if (ref) { \
                float x = XEXPR; \
                float volume = SoundCurveA(x, ref) * g_soundVolumes[0] * 0.01f; \
                float pitch = SoundCurveB(x, ref); \
                float f = (float)level * 0.00390625f; \
                if (*(int*)&f < 0) \
                    f = 0.0f; \
                else if (*(int*)&f > 0x3f800000) \
                    f = 1.0f; \
                v->slot[SRC].source.SetVolume(FloatToInt(f * volume)); \
                v->slot[SRC].source.SetRate((int)((float)sample->rate * pitch)); \
                v->slot[SRC].source.SetRange(v->slot[SRC].surface->atten.x, v->slot[SRC].surface->atten.y); \
            } \
        } else { \
            v->slot[SRC].source.SetVolume(0); \
            v->slot[SRC].source.fadeLevel = 0; \
        } \
    }

// FUNCTION: RALLYTROPHY 0x467440
// Car::UpdateSounds(dt): per-frame update of the speech/crash one-shots, the engine and exhaust layers and the surface loops.
// Exact: viewOffset is a float read twice in the cockpit branch, the second speed uses SoundVelocity::LengthYZX
// ((y*y + z*z) + x*x as a member, z read before the pointer add), the averages overwrite the sums, the world
// positions are named engine/exhaust (VC6 breaks their slot tie by name). The TRANSFORM_ADD macros are inline asm.
// History: analysis/history/unk_4666a0.md
void Car::UpdateSounds(int dt)
{
    CarSoundView* v = (CarSoundView*)this;
    int i;
    SampleHolder* entry;
    Sample* sample;
    int own = v->player->local;
    if (own) {
        for (i = 0; i < 8; i++) {
            CrashSlot* q = &v->crashSlot[i];
            if (q->id > 0 && q->timeout >= v->raceTime) {
                g_soundSystem->QueueSpeech(q->id, q->aux, 0);
                q->id = 0;
            }
        }
        if (v->replayMode != 2) {
            if (g_speechEnabled) {
                if (v->flagA && v->raceTime - v->lastA > 5000) {
                    int id;
                    if ((rand() & 0xff) < 0x5c)
                        id = 0x2f;
                    else
                        id = rand() % 10 + 0x2f;
                    int slot = v->crashHead;
                    v->crashSlot[slot].id = id;
                    v->crashSlot[slot].aux = 0;
                    v->crashSlot[slot].timeout = v->raceTime + 1000;
                    v->crashHead = (v->crashHead + 1) & 7;
                    v->lastA = v->raceTime;
                }
                if (v->flagB) {
                    int t = v->raceTime;
                    if (t - v->lastB > 5000) {
                        int id;
                        if ((rand() & 0xff) < 0x5c)
                            id = 0x39;
                        else
                            id = rand() % 7 + 0x39;
                        g_soundSystem->QueueSpeech(id, 0, 0);
                        v->lastB = t;
                    }
                }
            }
            int t = v->raceTime;
            if (t - v->lastC > 10000) {
                if (v->stage->NearSphere(&v->body->position.x, 80.0f)) {
                    if ((rand() & 0xff) < 0x80) {
                        int r = rand() % 2;
                        g_soundSystem->QueueSpeech(r + 0x40, 2, 0);
                    }
                    v->lastC = t;
                }
            }
        }
        if (v->light) {
            SoundSource* src = &v->crash[2];
            src->SetSample(v->crashSample[2]);
            src->SetVolume(g_soundVolumes[1] * 127 / 100);
            src->SetPosition((const Vector3*)&v->lightPos);
            src->Play();
        }
        if (v->window) {
            SoundSource* src = &v->crash[1];
            src->SetSample(v->crashSample[rand() & 1]);
            src->SetVolume(g_soundVolumes[1] * 127 / 100);
            src->SetPosition((const Vector3*)&v->windowPos);
            src->Play();
        }
        if (v->hard) {
            SoundSource* src = &v->crash[0];
            src->SetSample(v->crashSample[3 + (rand() & 1)]);
            src->SetVolume(v->hardVolume * g_soundVolumes[1] / 100);
            src->SetPosition((const Vector3*)&v->hardPos);
            src->Play();
        } else if (v->soft) {
            SoundSource* src = &v->crash[0];
            src->SetSample(v->crashSample[5 + (rand() & 1)]);
            src->SetVolume(v->softVolume * g_soundVolumes[1] / 100);
            src->SetPosition((const Vector3*)&v->softPos);
            src->Play();
        }
    }
    v->flagA = 0;
    v->flagB = 0;
    v->window = 0;
    v->light = 0;
    v->hard = 0;
    v->hardVolume = 0;
    v->soft = 0;
    v->softVolume = 0;

    {
        float smoothed = v->drivetrain.GetSmoothedRpm();
        float rpm = smoothed + v->throttleRpm * v->throttle;
        float fade[3];
        int volumes[3];
        fade[0] = SoundRangeFade(rpm, &v->layer[1].range, v->layer[1].fade, 0, 1);
        fade[1] = SoundRangeFade(rpm, &v->layer[2].range, v->layer[2].fade, 1, 1);
        fade[2] = SoundRangeFade(rpm, &v->layer[3].range, v->layer[3].fade, 1, 0);
        for (i = 0; i < 3; i++) {
            SoundLayer* layer = &v->layer[1 + i];
            int volume = FloatToInt((layer->acc * v->throttle + layer->volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer->sample->rate;
                layer->source.SetRate((int)((float)rate * rpm / layer->range.rateDivisor));
            }
            layer->source.SetVolume(volume * g_soundVolumes[0] / 100);
        }
        fade[0] = SoundRangeFade(rpm, &v->layer[5].range, v->layer[5].fade, 0, 1);
        fade[1] = SoundRangeFade(rpm, &v->layer[6].range, v->layer[6].fade, 1, 1);
        fade[2] = SoundRangeFade(rpm, &v->layer[7].range, v->layer[7].fade, 1, 0);
        for (i = 0; i < 3; i++) {
            SoundLayer* layer = &v->layer[5 + i];
            int volume = FloatToInt((layer->acc * v->throttle + layer->volume) * fade[i]);
            volumes[i] = volume;
            if (volume) {
                int rate = layer->sample->rate;
                layer->source.SetRate((int)((float)rate * rpm / layer->range.rateDivisor));
            }
            layer->source.SetVolume(volume * g_soundVolumes[0] / 100);
        }

    }
    Vec3 engine; // world positions of the engine and exhaust sounds (VC6 breaks their slot tie by name)
    Vec3 exhaust;
    Vec3 engineLoc = v->engineLoc;
    Vec3 exhaustLoc = v->exhaustLoc;
    if (v->cockpit) {
        engineLoc.x = v->viewOffset;
        exhaustLoc.x = v->viewOffset;
    }
    {
        const float* trans = (const float*)&v->body->position;
        const float* matrix = &v->body->matrix[0][0];
        const float* point = (const float*)&engineLoc;
        float* result = (float*)&engine;
        TRANSFORM_ADD();
    }
    {
        const float* trans = (const float*)&v->body->position;
        const float* matrix = &v->body->matrix[0][0];
        const float* point = (const float*)&exhaustLoc;
        float* result = (float*)&exhaust;
        TRANSFORM_ADD();
    }
    for (i = 0; i < 4; i++) {
        v->layer[i].source.SetPosition((const Vector3*)&engine);
        v->layer[4 + i].source.SetPosition((const Vector3*)&exhaust);
    }

    if (v->player->local) {
        int nIds = 0;
        int best = 0;
        int bestId = -1;
        int counts[4];
        int ids[4];
        for (i = 0; i < 4; i++) {
            if (v->wheel[i].active && v->wheelSurface[i] < 15) {
                int surf = v->wheelSurface[i];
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
            v->slot[0].source.SetVolume(0);
            v->slot[1].source.SetVolume(0);
            v->slot[2].source.SetVolume(0);
            v->slot[3].source.SetVolume(0);
            v->slot[4].source.SetVolume(0);
            return;
        }
        v->slot[0].source.SetVolume(0);
        v->slot[1].source.SetVolume(0);
        v->slot[2].source.SetVolume(0);
        v->slot[3].source.SetVolume(0);
        v->slot[4].source.SetVolume(0);
        v->slot[0].source.SetPosition((const Vector3*)&v->body->position);
        v->slot[1].source.SetPosition((const Vector3*)&v->body->position);
        v->slot[2].source.SetPosition((const Vector3*)&v->body->position);
        v->slot[3].source.SetPosition((const Vector3*)&v->body->position);
        v->slot[4].source.SetPosition((const Vector3*)&v->body->position);

        float sum68 = 0, sum64 = 0, sum6c = 0, sum70 = 0;
        int n = 0;
        for (i = 0; i < 4; i++) {
            SoundWheel* w = &v->wheel[i];
            if (w->active) {
                sum68 += w->value;
                // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the three temps are the members in parentheses (redundant parentheses keep the value's own x87 copy). Previous lines: commit 4b5812f9.
                sum64 += (w->slipAngle);
                sum6c += (w->lonSlipSpeed);
                sum70 += (w->latSlipSpeed);
                n++;
            }
        }
        float inv = 1.0f / (float)n;
        sum64 *= inv;
        sum6c *= inv;
        sum70 *= inv;

        SURFACE_BLOCK(0, GetRollSound, v->body->velocity.Length(), 1)
        SURFACE_BLOCK(1, GetGroundSound, v->body->velocity.LengthYZX(), 1)
        SURFACE_BLOCK(2, GetSlideSound, (float)(fabs(sum70) * fabs(sum64) * 0.6366197546520227), 1) // the original's double 0x3fe45f306446f9b4
        SURFACE_BLOCK(3, SoundForRoll, sum6c, sum6c > 0)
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
float SoundCurveA(float x, const SampleHolder* c)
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
float SoundCurveB(float x, const SampleHolder* c)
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

static inline float LengthSquared(const Vec3& v)
{
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

// FUNCTION: RALLYTROPHY 0x468550
void Car::UpdateSurfaceSound()
{
    CarSoundView* v = (CarSoundView*)this;
    int i;
    const Vec3* pos = &v->body->position;
    SurfaceZone* z = v->stage->FindZone(&v->body->position.x);
    if (z && z != v->lastZone) {
        Vec3 d(*pos);
        d -= z->position;
        d.y = 0;
        if (LengthSquared(d) < 100.0f) {
            d.y = 0;
            if ((float)fabs(d.x * z->direction.x + d.y * z->direction.y + d.z * z->direction.z) < 0.5f) {
                v->ring[v->ringHead] = z;
                v->ringHead = (v->ringHead + 1) & 15;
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
                v->lastZone = z;
            }
        }
    }
    for (int n = 0; n < 16; n++) {
        SurfaceZone* queued = v->ring[n];
        if (queued) {
            for (i = 0; i < 4; i++) {
                if (queued->done[i]) {
                    queued->done[i] = 0;
                    v->queue.Push(queued->sound[i], v->raceTime);
                }
            }
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x4686f0
// SYMBOL: _$E23
typedef void Generated_4686f0();

// FUNCTION: RALLYTROPHY 0x468710
// SYMBOL: _$E22
typedef void Generated_468710();
