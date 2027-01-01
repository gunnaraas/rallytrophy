// Stage zone, checkpoint and sound helpers (0x414861..0x416de0; one object in the original, no ctype guard between them).
#include "stage.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "stage_base.h"
#include <stddef.h>
#include "stage_sounds.h"
#include "x87_cross.h"
#include "x87_xform.h"
#include <string>
#include "sound.h"
#include "float_to_int.h"
#include "config_type.h"
#include "debug_log.h"
#include <vector>
#include <new>
#include "stage_pace_notes.h"
#include "menu_screen.h"
#include "replay_files.h"
#include "slot_menu.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
// The tables stand behind the precompiled part: with /Yu the compiler drops unread statics of precompiled headers, and
// the original has every copy (0x4f52c8, 0x4ff918, 0x500180).
#pragma hdrstop
#include "editor_note_icons.h"   // the tables 0x4f52c8..0x4f56ec
#include "editor_stage_icons.h"

// FUNCTION: RALLYTROPHY 0x414870
// The camera zone nearest to p among those whose farPlane reaches p, or null. A zone with flag 0 has a fixed pose: p must also lie in the
// 90-degree pyramid in front of it, widened by 3 units.
// Each dot product is summed in three statements like d2 (one expression makes VC6 emit the z term first).
// History: analysis/history/unk_414750.md
Camera* Stage::FindCameraZone(const float* p)
{
    Camera* found = 0;
    float best = 1000000.0f;
    float d2;
    for (Camera** it = cameraZones.begin(); it != cameraZones.end(); ++it) {
        Camera* z = *it;
        RawVec3 d;
        d.x = p[0];
        d.y = p[1];
        d.z = p[2];
        d.x -= z->position.x;
        d.y -= z->position.y;
        d.z -= z->position.z;
        d2 = d.y * d.y;
        d2 += d.z * d.z;
        d2 += d.x * d.x;
        if (d2 < best && d2 < z->farPlane * z->farPlane) {
            if (!z->flag) {
                float t = d.y * z->local.m[9];
                t += d.z * z->local.m[10];
                t += d.x * z->local.m[8];
                if (!(*(unsigned*)&t & 0x80000000)) {
                    float a = d.y * z->local.m[1];
                    a += d.z * z->local.m[2];
                    a += d.x * z->local.m[0];
                    if (fabsf(a) - 3.0f < t) {
                        float b = d.y * z->local.m[5];
                        b += d.z * z->local.m[6];
                        b += d.x * z->local.m[4];
                        if (fabsf(b) - 3.0f < t) {
                            best = d2;
                            found = z;
                        }
                    }
                }
            } else {
                best = d2;
                found = z;
            }
        }
    }
    return found;
}

// Vec3's operator- (0x414330) is called out of line; its live result gives the original its EH frame.
// Appends a track point at the body's current position once it is more than 10 units from the last one.
// FUNCTION: RALLYTROPHY 0x4149d0
// History: analysis/history/unk_414750.md
void Stage::AddPoint()
{
    int n = trackPoints.size();
    int i = n - 1;
    CarBody* body = trackObj->body;
    Vec3 pos(body->world.translation());
    TrackPoint* p = trackPoints.begin();
    Vec3 d = pos - p[i].matrix.translation();
    if (d.SquaredLength() > 100.0f) {
        TrackPoint tp;
        tp.index = n;
        memcpy(&tp, &trackObj->body->world, 0x40);
        tp.distance = d.Length() + trackPoints[i].distance;
        trackPoints.push_back(tp);
    }
}

char g_resetStageNumberText[16];  // 0x5084e4: _itoa scratch buffer

// FUNCTION: RALLYTROPHY 0x414b20
void Stage::LoadReset()
{
    std::string path = name + "data/reset";
    char* num = g_resetStageNumberText;
    _itoa(stageNumber, num, 10);
    path += num;
    path += ".bin";
    if (!File::Exists(path.c_str())) return;
    File f;
    f.Open(path.c_str(), 0x81);
    int count;
    f.Read(&count, 4);
    ResetPoint* recs = new ResetPoint[count];
    resetPoints = recs;
    for (int i = 0; i < count; i++) f.Read(&recs[i], 0x48);
    f.Close();
    resetPointCount = count;
    if (0 < count) trackLength = recs[count - 1].distance;
}

// The reset point handed out when a cell has none. It has the layout of ResetPoint (include/race.h), but not its type: a member with a
// constructor of its own leaves a constructor call in NearestResetPoint, which the original does not have. The original does register a
// destructor for it at exit (0x414fa0), so its matrix has a destructor and no constructor.
struct DefaultMatrix {
    ~DefaultMatrix() {}
    float m[16];
};
struct DefaultResetPoint {
    DefaultMatrix matrix;                // 0x00
    float distance;                       // 0x40
    int index;                            // 0x44
};

// Nearest reset point to position among those of its cell, then moved back by flag steps (clamped to the stage).
// FUNCTION: RALLYTROPHY 0x414dc0
// The count is one local used by the guard and by the clamp: a global register web that is split around the loop (first
// part edi, the clamp reads it from memory again). `best` belongs inside the guard: declared before it, its colouring
// priority is -18 against the count's -16 and the count takes ebp.
// History: analysis/history/unk_414870.md
ResetPoint* Stage::NearestResetPoint(Vec3* position, int flag)
{
    static DefaultResetPoint def;
    NearbyLists* lists = &Cell(&position->x)->lists;   // resetPoints: those that were put into the cell
    int count = resetPointCount;
    if (count != 0 && lists->resetPoints.size() != 0) {
        ResetPoint* best = 0;
        float bestD2 = 1000000000.0f;
        for (int i = 0; i < (int)lists->resetPoints.size(); i++) {
            float q[3] = {position->x, position->y, position->z};
            const float* c = (const float*)&((ResetPoint*)lists->resetPoints[i])->position;
            RawVec3 d = {q[0] - c[0], q[1] - c[1], q[2] - c[2]};
            float d2 = d.y * d.y + d.z * d.z + d.x * d.x;
            if (d2 < bestD2) {
                bestD2 = d2;
                best = (ResetPoint*)lists->resetPoints[i];
            }
        }
        int idx = best->index - flag;
        if (idx < 0) idx = 0;
        else if (idx >= count) idx = count - 1;
        return &resetPoints[idx];
    }
    def.index = 0; def.distance = 0;
    def.matrix.m[3] = 0; def.matrix.m[2] = 0; def.matrix.m[1] = 0;
    def.matrix.m[7] = 0; def.matrix.m[6] = 0; def.matrix.m[4] = 0;
    def.matrix.m[11] = 0; def.matrix.m[9] = 0; def.matrix.m[8] = 0;
    def.matrix.m[15] = 1; def.matrix.m[10] = 1; def.matrix.m[5] = 1; def.matrix.m[0] = 1;
    def.matrix.m[12] = 0; def.matrix.m[13] = 5; def.matrix.m[14] = 3;

    return (ResetPoint*)&def;
}

// FUNCTION: RALLYTROPHY 0x414fb0
ResetPoint* Stage::GetResetPoint(int index)
{
    ResetPoint* r = 0;
    if (index >= 0 && index < resetPointCount) r = &resetPoints[index];
    return r;
}






static ConfigKey AmbientKeys[0x1b] = {   // 0x4f56f0
    { "AmbientSound", CONFIG_STRING }, { "AmbientVolume", CONFIG_INT }, { "NumberOfEvents", CONFIG_INT },
    { "Event1File", CONFIG_STRING }, { "Event1Volume", CONFIG_VECTOR2 }, { "Event1Delay", CONFIG_VECTOR2 },
    { "Event2File", CONFIG_STRING }, { "Event2Volume", CONFIG_VECTOR2 }, { "Event2Delay", CONFIG_VECTOR2 },
    { "Event3File", CONFIG_STRING }, { "Event3Volume", CONFIG_VECTOR2 }, { "Event3Delay", CONFIG_VECTOR2 },
    { "Event4File", CONFIG_STRING }, { "Event4Volume", CONFIG_VECTOR2 }, { "Event4Delay", CONFIG_VECTOR2 },
    { "Event5File", CONFIG_STRING }, { "Event5Volume", CONFIG_VECTOR2 }, { "Event5Delay", CONFIG_VECTOR2 },
    { "Event6File", CONFIG_STRING }, { "Event6Volume", CONFIG_VECTOR2 }, { "Event6Delay", CONFIG_VECTOR2 },
    { "Event7File", CONFIG_STRING }, { "Event7Volume", CONFIG_VECTOR2 }, { "Event7Delay", CONFIG_VECTOR2 },
    { "Event8File", CONFIG_STRING }, { "Event8Volume", CONFIG_VECTOR2 }, { "Event8Delay", CONFIG_VECTOR2 },
};

static ConfigKey SurfaceKeys[0x1e] = {   // 0x4f57c8
    { "Roll", CONFIG_STRING }, { "RollPitchRange", CONFIG_VECTOR2 }, { "RollPitchMinMax", CONFIG_VECTOR2 }, { "RollVolumeRange", CONFIG_VECTOR2 }, { "RollVolumeMinMax", CONFIG_VECTOR2 }, { "RollAttenuation", CONFIG_VECTOR2 },
    { "Ground", CONFIG_STRING }, { "GroundPitchRange", CONFIG_VECTOR2 }, { "GroundPitchMinMax", CONFIG_VECTOR2 }, { "GroundVolumeRange", CONFIG_VECTOR2 }, { "GroundVolumeMinMax", CONFIG_VECTOR2 }, { "GroundAttenuation", CONFIG_VECTOR2 },
    { "Slide", CONFIG_STRING }, { "SlidePitchRange", CONFIG_VECTOR2 }, { "SlidePitchMinMax", CONFIG_VECTOR2 }, { "SlideVolumeRange", CONFIG_VECTOR2 }, { "SlideVolumeMinMax", CONFIG_VECTOR2 }, { "SlideAttenuation", CONFIG_VECTOR2 },
    { "Brake", CONFIG_STRING }, { "BrakePitchRange", CONFIG_VECTOR2 }, { "BrakePitchMinMax", CONFIG_VECTOR2 }, { "BrakeVolumeRange", CONFIG_VECTOR2 }, { "BrakeVolumeMinMax", CONFIG_VECTOR2 }, { "BrakeAttenuation", CONFIG_VECTOR2 },
    { "Acc", CONFIG_STRING }, { "AccPitchRange", CONFIG_VECTOR2 }, { "AccPitchMinMax", CONFIG_VECTOR2 }, { "AccVolumeRange", CONFIG_VECTOR2 }, { "AccVolumeMinMax", CONFIG_VECTOR2 }, { "AccAttenuation", CONFIG_VECTOR2 },
};

// Patched in place with the event digit (0x4f58b8, 0x4f58c4, 0x4f58d4).
static char Event1File[] = "Event1File";
static char Event1Volume[] = "Event1Volume";
static char Event1Delay[] = "Event1Delay";

// One surface sound (0x2c bytes).
struct SurfSlot {
    Sample* sample;
    Vec2 pitchRange, pitchMinMax, volRange, volMinMax, atten;
};

#define SURF_SET(SET, KIND)                                                         \
    fx = cfg.GetString(KIND);                                                       \
    if (fx.length() > 1) {                                                          \
        SET.sample = g_soundSystem->LoadSample((base + fx).c_str());           \
    }                                                                               \
    CopyVector(SET.pitchRange, cfg.GetVector2(KIND "PitchRange"));                      \
    CopyVector(SET.pitchMinMax, cfg.GetVector2(KIND "PitchMinMax"));                    \
    CopyVector(SET.volRange, cfg.GetVector2(KIND "VolumeRange"));                       \
    CopyVector(SET.volMinMax, cfg.GetVector2(KIND "VolumeMinMax"));                     \
    CopyVector(SET.atten, cfg.GetVector2(KIND "Attenuation"));                          \
    SET.pitchRange *= 0.2777778f; \
    SET.volRange *= 0.2777778f;

// FUNCTION: RALLYTROPHY 0x414fe0
// Stores the object's position as a start position; the slot is the digit at the end of a 7-character name (slot 0 for
// other names).
// History: analysis/history/stage_sounds.md
void Stage::AddStart(PlaceObj* o)
{
    int n = 0;
    if (o->name.size() == 7)
        n = o->name[6] - '0';
    starts[n] = o->position;
}

// FUNCTION: RALLYTROPHY 0x4150b0
// Adds a split line from an object whose name ends in its two-digit number: the two ends of the object's x extent at the height of its position, the
// unit direction and length between them, the side vector and a radius around it.
// History: analysis/history/stage_sounds.md
void Stage::AddSplit(PlaceObj* o)
{
    if (strlen(o->name.c_str()) < 8)
        return;
    const char* t = o->name.c_str();
    int n = t[6] * 10 + t[7] - 0x210;
    Vec3 ext;
    ext.z = 0.0f;
    ext.y = 0.0f;
    // fakematch: 2026-12-28: only the place of this line, between two stores of ext; in front of ext it gives 15 differing bytes.
    SplitGate* rec = &splits[n];
    ext.x = o->boundsMin.x;
    X87XformT(&rec->start.x, &ext.x, o->matrix, &o->position.x);
    rec->start.y = o->position.y;
    ext.x = o->boundsMax.x;
    X87XformT(&rec->end.x, &ext.x, o->matrix, &o->position.x);
    rec->end.y = o->position.y;
    rec->pos = o->position;
    rec->dir = rec->end;
    rec->dir -= rec->start;
    rec->length = rec->dir.Length();
    rec->dir *= 1.0f / rec->length;
    DEBUG_LOG("loc: %f %f %f", rec->pos.x, rec->pos.y, rec->pos.z);
    DEBUG_LOG("axis: %f %f %f", rec->dir.x, rec->dir.y, rec->dir.z);
    Vec3 up(0.0f, 1.0f, 0.0f);
    X87Cross(&rec->side.x, &rec->dir.x, &up.x);
    float rad = ext.Length() * 1.1f;
    rec->radius = rad;
    rec->radiusSquared = rad * rad;
    int m = n + 1;
    if (m > splitsPerLap)
        splitsPerLap = m;
}

// FUNCTION: RALLYTROPHY 0x415370
// Loads the ambient sounds of data/stage<N>.snd (one loop and the random events) and the five sounds of each road surface. The speeds of the
// ranges are turned from km/h into m/s (0.2777778); volumes are in percent of the effects volume.
// History: analysis/history/unk_415370.md
void Stage::LoadSounds()
{
    ambientTrack = 0;
    ambient = 0;
    ambientCount = 0;
    std::string base(name);
    base += "data/stage";
    char num[4];
    itoa(stageNumber, num, 10);
    base += num;
    base += ".snd";
    Config cfg;
    if (File::Exists(base.c_str())) {
        std::string path;
        cfg.Define(AmbientKeys, 0x1b);
        cfg.Load(base.c_str(), true, false, 0);
        path = "data/soundfx/";
        path += cfg.GetString("AmbientSound");
        int vol = cfg.GetInt("AmbientVolume");
        SoundSource* amb = new SoundSource;
        ambientTrack = amb;
        amb->SetSample(g_soundSystem->LoadSample(path.c_str()));
        amb->SetVolume(g_volumes.effects * vol / 100);
        amb->loop = true;
        int n = cfg.GetInt("NumberOfEvents");
        ambientCount = n;
        AmbientSound* ev = new AmbientSound[n];
        ambient = ev;
        for (int i = 0; i < ambientCount; i++) {
            Event1File[5] = (char)i + '1';
            Event1Volume[5] = Event1File[5];
            Event1Delay[5] = Event1File[5];
            path = "data/soundfx/";
            path += cfg.GetString(Event1File);
            Sample* smp = g_soundSystem->LoadSample(path.c_str());
            AmbientSound* e = &ambient[i];
            e->eventSample = smp;
            e->SetSample(smp);
            CopyVector(*(Vec2*)&e->minTime, cfg.GetVector2(Event1Delay));
            CopyVector(*(Vec2*)&e->minVol, cfg.GetVector2(Event1Volume));
            // A division; the original's CarSparks::SpawnOne reads the same constant 0x4e13ec.
            float rt = (float)(rand() & 0x7fff) / (float)RAND_MAX;
            rt = rt * e->maxTime;
            ambient[i].timer = FloatToInt(rt * 1000.0f);
        }
        unk1604 = 0;
        cfg.Close();
    }
    std::string fx;
    for (int k = 0; k < 15; k++) {
        if (surfaceSounds[k].length() >= 2) {
            base = "data/global/surfacesounds/";
            base += surfaceSounds[k];
            cfg.Define(SurfaceKeys, 0x1e);
            cfg.Load(base.c_str(), true, false, 0);
            base = "data/soundfx/";
            SURF_SET(((SurfSlot&)rollSounds[k]), "Roll")
            SURF_SET(((SurfSlot&)groundSounds[k]), "Ground")
            SURF_SET(((SurfSlot&)slideSounds[k]), "Slide")
            SURF_SET(((SurfSlot&)brakeSounds[k]), "Brake")
            SURF_SET(((SurfSlot&)accelerationSounds[k]), "Acc")
            cfg.Close();
        }
    }
}


// FUNCTION: RALLYTROPHY 0x416000
// SYMBOL: ??0AmbientSound@@QAE@XZ
// The implicit constructor of AmbientSound, which this file emits.


// FUNCTION: RALLYTROPHY 0x416010
void Stage::PlayAll()
{
    SoundSource* p;
    int n;
    int c;
    if (ambientTrack != 0)
        g_soundSystem->Play(ambientTrack);
    c = positionalSoundCount;
    if (0 < c) {
        p = positionalSounds;
        n = c;
        do {
            p->Play();
            p = p + 1;
            n = n - 1;
        } while (n != 0);
    }
}

// FUNCTION: RALLYTROPHY 0x416050
void Stage::StopAll()
{
    if (ambientTrack != 0)
        g_soundSystem->Stop(ambientTrack);
    int n1 = ambientCount;
    if (0 < n1) {
        AmbientSound* p = ambient;
        int i = n1;
        do {
            g_soundSystem->Stop(p);
            p++;
            i--;
        } while (i != 0);
    }
    int n2 = positionalSoundCount;
    if (0 < n2) {
        SoundSource* q = positionalSounds;
        int j = n2;
        do {
            q->Stop();
            q++;
            j--;
        } while (j != 0);
    }
}

// FUNCTION: RALLYTROPHY 0x4160c0
// Counts the random events down by dt ms; one that is due plays with a random volume and gets a new random delay (seconds).
void Stage::UpdateAmbient(int dt)
{
    for (int i = 0; i < ambientCount; i++) {
            AmbientSound* a = &ambient[i];
            a->timer = a->timer - dt;
            if (a->timer < 0) {
                int t = FloatToInt((((float)(rand() & 0x7fff) / (float)RAND_MAX) * (a->maxTime - a->minTime) + a->minTime) * 1000.0f);
                a->timer += t;
                a->SetVolume(g_volumes.effects * FloatToInt(((float)(rand() & 0x7fff) / (float)RAND_MAX) * (a->maxVol - a->minVol) + a->minVol) / 100);
                g_soundSystem->Play(a);
            }
    }
}

// The five 16-entry sound tables of the stage (0x2c bytes per entry): roll, ground, slide, brake, acceleration.
#ifdef RT_LAYOUT_CHECKS
typedef char SampleHolder_size_check[sizeof(SampleHolder) == 0x2c ? 1 : -1];
typedef char Stage_brake_check[offsetof(Stage, brakeSounds) == 0x1e48 ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x4161c0
SampleHolder* Stage::GetRollSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &rollSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x4161e0
SampleHolder* Stage::GetGroundSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &groundSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416200
SampleHolder* Stage::GetSlideSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &slideSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416220
SampleHolder* Stage::GetBrakeSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &brakeSounds[i];
    return r;
}



// LoadSoundFiles (0x416260) reads the pace notes of data/stage<N>.npf (0x2c-byte records at +0x24c8, count +0x24cc) and the
// positional sounds of data/stage<N>.spf (SoundSource array at +0x24d4, count +0x24d0).

extern void* __cdecl S10Alloc(int bytes);   // 0x4c1276
extern void __cdecl S10Free(void* p);       // 0x4bd000



// fakematch: 2026-12-28 (untagged until now): ours, and used by LoadSoundFiles only: the appends to `path` need four more inline calls behind them (these three and
// Game::GetSfx); with fewer the third append is expanded, which the original calls. Any four would do, so which ones the original had is open.
static inline SoundSystem* Snd() { return g_soundSystem; }   // the sound system, at every use in LoadSoundFiles

// FUNCTION: RALLYTROPHY 0x416240
// Surface sound slot i of the stage (0..15), or null when out of range.
SampleHolder* Stage::GetAccelerationSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) {
        r = &accelerationSounds[i];
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x416260
// Both phases sit inside one `do { ... } while (0)`, with `break` for the missing .spf: f and f2 keep separate slots and the
// early exit jumps into the one path-destructor tail. One function-scope `char num[4]` serves both _itoa calls, with separate
// magic/ver ints (the original's frame); as in the original, the buffer overflows for stage numbers >= 1000 (stages are
// single digits). The source array is allocated by the member count (with the local count2 the loop bound is hoisted and
// i counts down). The three log calls stand at the places of the 1.00 build.
// History: analysis/history/unk_416240.md
void Stage::LoadSoundFiles()
{
    int idx, count2;
    char num[4];
    int magic, ver;
    paceNotes = 0;
    paceNoteCount = 0;
    DEBUG_LOG("Load pacenotes");
    std::string path = name;
    do {
        path += "data/stage";
        _itoa(stageNumber, num, 10);
        path += num;
        path += ".npf";
        if (File::Exists(path.c_str())) {
            File f;
            f.Open(path.c_str(), 0x81);
            f.Read(&magic, 4);
            f.Read(&ver, 4);
            if (magic == 0x1234 && ver == 100) {
                DEBUG_LOG("Loading pacenotes");
                int count;
                f.Read(&count, 4);
                paceNoteCount = count;
                PaceNote* recs = new PaceNote[count];
                paceNotes = recs;
                for (int i = 0; i < count; i++) {
                    PaceNote* r = recs + i;
                    for (int j = 0; j < 4; j++) {
                        int tmp;
                        f.Read(&tmp, 4);
                        r->sound[j] = (char)tmp;
                        if (tmp != -1)
                            Snd()->LoadSpeech(tmp);
                    }
                    f.Read(&r->position, 0xc);
                    f.Read(&r->direction, 0xc);
                }
            }
            f.Close();
        }
        path = name;
        path += "data/stage";
        _itoa(stageNumber, num, 10);
        path += num;
        path += ".spf";
        DEBUG_LOG("load soundfile %s", path.c_str());
        if (!File::Exists(path.c_str()))
            break;
        File f2;
        f2.Open(path.c_str(), 0x81);
        f2.Read(&magic, 4);
        f2.Read(&ver, 4);
        if (magic == 0x3100 && ver == 100) {
            f2.Read(&count2, 4);
            positionalSoundCount = count2;
            SoundSource* src = new SoundSource[positionalSoundCount];
            positionalSounds = src;
            for (int i = 0; i < positionalSoundCount; i++) {
                Vec3 pos;
                f2.Read(&pos, 0xc);
                f2.Read(&idx, 4);
                // fakematch: 2026-12-25 (iteration 358): GetSfx is an accessor of ours with this one user; &g_game->sfx[idx] is one inline site short (145 lines).
                SfxRecord* r = g_game->GetSfx(idx);
                path = "data/soundfx/";
                path += r->file;
                src[i].is3D = true;
                src[i].loop = true;
                src[i].SetSample(Snd()->LoadSample(path.c_str()));
                src[i].SetVolume(r->volume * g_volumes.effects / 100);
                src[i].SetRange(r->attenuation[0], r->attenuation[1]);
                pos.y = pos.y + r->height;
                src[i].SetPosition(&pos);
                Snd()->AddSource(&src[i]);
            }
        }
        f2.Close();
    } while (0);
}


// FUNCTION: RALLYTROPHY 0x416980
// Nearest pace note (XZ distance squared < 1e6) of the stage cell under p, or null.
// lists->paceNotes is a std::vector and p is copied into a local float[3] per iteration.
// History: analysis/history/unk_416240.md
PaceNote* Stage::FindPaceNote(float* p)
{
    PaceNote* found = 0;
    NearbyLists* lists = &Cell(p)->lists;
    if (paceNoteCount != 0 && lists->paceNotes.size() != 0) {
        float best = 1000000.0f;
        for (int i = 0; i < (int)lists->paceNotes.size(); i++) {
            float q[3] = {p[0], p[1], p[2]};
            const float* c = &((PaceNote*)lists->paceNotes[i])->position.x;
            float dx = q[0] - c[0];
            float dz = q[2] - c[2];
            float d2 = dx * dx + dz * dz;
            if (d2 < best) {
                found = (PaceNote*)lists->paceNotes[i];
                best = d2;
            }
        }
    }
    return found;
}

// FUNCTION: RALLYTROPHY 0x416a40
// SYMBOL: ?insert@?$vector@UTrackPoint@@V?$allocator@UTrackPoint@@@std@@@std@@QAEXPAUTrackPoint@@IABU3@@Z
// std::vector<TrackPoint>::insert(iterator, size_type, const TrackPoint&): the VC6 template instance. The element is a
// 16-float block with an element-wise copy constructor, then a float and an int, with an out-of-line destructor. The float
// matters: VC6 hoists the int out of the fill loop but re-reads the float each iteration, as the original does.

// FUNCTION: RALLYTROPHY 0x416d40
// SYMBOL: ?_Construct@std@@YAXPAUTrackPoint@@ABU2@@Z
// Copy-constructs a 0x48-byte record from b into a (no-op for a null a).

