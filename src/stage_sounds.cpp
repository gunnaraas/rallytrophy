// Stage checkpoint / zone helpers 0x414750-0x414fb0.
// Formerly src/unk_414fe0.cpp.
// 2026-12-14 (iteration 173): split off unk_414750.cpp: zone/checkpoint helpers 0x414870..0x414fb0 (segment 0x414861..0x416de0).
// 2026-12-15 (iteration 234): the full Stage first (Stage::AddPoint, the TrackOwner view is retired).
#include "stage.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "rallytrophy.h"
#include "stage_base.h"
#include <stddef.h>
#include "stage_sounds.h"
#include <string>
#include "stage_sound_loader.h"
#include "sound.h"
#include "float_to_int.h"
#include "config_type.h"
#include "debug_log.h"
#include <vector>
#include "stage_zone_lookup.h"
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): SndPath's shared std::string part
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
// 2026-12-24 (iteration 345): the tables stand behind the precompiled part: with /Yu the compiler drops unread statics of precompiled headers,
// and the original has every copy (0x4f52c8, 0x4ff918, 0x500180).
#pragma hdrstop
#include "editor_note_icons.h"   // the tables 0x4f52c8..0x4f56ec
#include "editor_stage_icons.h"

// 2026-12-25 (iteration 355): F3 was the RawVec3. Previous lines: commit de751bd2.

// FUNCTION: RALLYTROPHY 0x414870
// Nearest-zone scan. Use `continue` exits with the `always` case in an else arm (gives the original's edi/ebx
// registers). Sum each dot product in three statements like d2 (one expression makes VC6 emit the z term first);
// `double best` seeded from DAT_004e13e0.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was ZoneStage::FindZone; first / last = Stage::cameraZones).
// 2026-12-15 (iteration 236): the zones are Cameras (ZoneInfo retired): position, local rows, farPlane (the range), flag.
// 2026-12-23 (iteration 319): cameraZones is a std::vector (begin() / end(); was first / last). Previous line: commit 73a3db46.
Camera* Stage::FindCameraZone(const float* p)
{
    Camera* found = 0;
    float best = 1000000.0f;   // 2026-12-24 (iteration 339): was a double. Previous line: commit 49036c08.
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

// Vector with an empty destructor and the out-of-line operator- (0x414330); the live copies give the original its EH frame.
// 2026-12-15 (iteration 230): TrkVec retired; AddPoint uses Vec3 (operator- 0x414330; `Vec3 pos(*(Vec3*)&body->m[12])` copies as ints like the original, the three-float constructor gives fld/fstp: 32 bytes differ). Exact:
#if 0
struct TrkVec { float x, y, z; ~TrkVec() {} TrkVec operator-(const TrkVec& o) const; };
#endif

// fakematch: y*y is computed into its own statement first so VC6 squares the deeper x87 value (y) before z.
static __forceinline double SumSq(double z, double y) { double yy = y * y; return yy + z * z; }

// Appends a track point at the body's current position once it is more than 10 units from the last one.
// FUNCTION: RALLYTROPHY 0x4149d0
// Exact through three fakematch shapes: x*x as a shared double, the float-cast compare (fcomp dword), and SumSq
// computing y*y in its own statement (VC6 otherwise squares the top-of-stack z first). Keeps push_back for the insert.
// 2026-12-09 (iteration 114): ~35 compiles of fakematch-free forms (plain sum compared and sqrt'd, float/double locals, LenSq/Len forceinline helpers, every x/y/z association): all 296-318 bytes vs 324, 116-154 differing; VC6 CSEs the squares, only the xx double temp + SumSq keep the original's partial reuse.
// 2026-12-24 (iteration 344, ~90 compiles). LEAD, not merged: `if (d.SquaredLength() > 100.0f)` and `d.Length() + trackPoints[i].distance`, no steering at all, is the right size
// and 4 bytes off: Length() squares z before y, the original y before z. The order of the terms in Length() does not change that; what does is not known.
// History: analysis/history/unk_414750.md
// 2026-12-15 (iteration 234): Stage member (was TrackOwner::AddPoint: obj = trackObj, pts = trackPoints).
void Stage::AddPoint()
{
    // 2026-12-23 (iteration 322): Stage::trackPoints is a std::vector<TrackPoint>. Previous lines: commit 0ef44b3d.
    int n = trackPoints.size();
    int i = n - 1;
    TrackObj* o = trackObj;
    TrackBody* body = o->body;
    Vec3 pos(body->m.translation());
    TrackPoint* p = trackPoints.begin();
    Vec3 d = pos - p[i].matrix.translation();
    double xx = d.x * d.x;  // fakematch: double temp keeps x*x live on the x87 stack across the sqrt
    if ((float)(d.z * d.z + d.y * d.y + xx) > 100.0f) {  // fakematch: float cast gives the fcomp dword compare
        TrackPoint tp;
        tp.index = n;
        memcpy(&tp, &o->body->m, 0x40);
        tp.distance = (float)sqrt(xx + SumSq(d.z, d.y)) + trackPoints[i].distance;
        trackPoints.push_back(tp);
    }
}

char g_resetStageNumberText[16];  // 0x5084e4: _itoa scratch buffer
// 2026-12-15 (iteration 234): ResetRec is Stage's StE48 (same empty ctor / dtor, 0x48 bytes); old line:
#if 0
struct ResetRec { char b[0x48]; ResetRec() {} ~ResetRec() {} };   // ctor/dtor are the folded empty 0x402c90
#endif

// FUNCTION: RALLYTROPHY 0x414b20
// 2026-12-15 (iteration 234): Stage member (was StageResetLoader::LoadReset on raw offsets: 8 = name, 4 = stageCount, 0xa08 = arra08,
// 0xa04 = resetPointCount, 0xa00 = unka00, the last record's word at 0x40). The track directory is the StString stand-in of a std::string.
// 2026-12-17 (iteration 262): the `*(std::string*)&name` view stays: Stage::name as a real std::string (include/stage.h) breaks
// Stage::~Stage 0x40ebc0 (2001 B / 237 differing, orig 1975: the member's destructor expands differently) in src/unk_40c790.cpp.
void Stage::LoadReset()
{
    std::string path = name + "data/reset";   // 2026-12-23 (iteration 322): Stage::name is a std::string. Previous line: commit 0ef44b3d.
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

// 2026-12-24 (iteration 336): CpStage was the Stage, its CpCell the TimedLists of the grid cell (StageLoader::lists, include/unk_40c280.h). Previous lines: commit f36ec135.

// The checkpoint handed out when there is none: the layout of Checkpoint (include/race.h) in plain floats. 2026-12-24 (iteration 343): was TrackPoint, whose matrix has a
// constructor and a destructor; a Checkpoint itself (its position is a Vec3) or a TrackPoint gives a constructor call that the original does not have.
// LEAD (2026-12-25, iteration 355): the layout of the ResetPoint; as a ResetPoint NearestResetPoint has 488 of 478 bytes.
struct DefaultResetPoint {
    float m[12];                          // 0x00 matrix rows
    float pos[3];                         // 0x30
    float m3c;                            // 0x3c
    float distance;                       // 0x40
    int index;                            // 0x44
    DefaultResetPoint() {}
    ~DefaultResetPoint() {}
};

// Nearest reset point to position among those of its cell, then moved back by flag steps (clamped to the stage).
// FUNCTION: RALLYTROPHY 0x414dc0
// 2026-12-22 (iteration 303): exact, no steering. The count is one local used by the guard and by the clamp: a global register web that is split
// around the loop (first part edi, the clamp reads it from memory again). `best` belongs inside the guard: declared before it, its
// colouring priority is -18 against the count's -16 and the count takes ebp. CpTable::Clamp is gone. Previous lines: commit 416f2662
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
    def.m[3] = 0; def.m[2] = 0; def.m[1] = 0;
    def.m[7] = 0; def.m[6] = 0; def.m[4] = 0;
    def.m[11] = 0; def.m[9] = 0; def.m[8] = 0;
    def.m3c = 1; def.m[10] = 1; def.m[5] = 1; def.m[0] = 1;
    def.pos[0] = 0; def.pos[1] = 5; def.pos[2] = 3;

    return (ResetPoint*)&def;
}

// FUNCTION: RALLYTROPHY 0x414fb0
ResetPoint* Stage::GetResetPoint(int index)
{
    ResetPoint* r = 0;
    if (index >= 0 && index < resetPointCount) r = &resetPoints[index];
    return r;
}


// 2026-12-24 (units): from here on the former src/unk_414fe0.cpp, the same object of the original (no ctype guard between them).
// Stage helpers 0x414fe0-0x416220.
// 2026-12-14 (iteration 168): one TU with the former unk_415370.cpp (StageSoundLoader::LoadSounds 0x415370 sits between
// 0x4150b0 and 0x416000 in the original; its key tables/strings are file-statics already). Bytes identical.
// 2026-12-15 (iteration 237): the StageSounds methods are Stage members
// Stage sound loader (0x415370). Map: analysis/range-409690.md. Offsets are raw (the Stage class is declared elsewhere).

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h.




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

// LEAD (2026-12-25, iteration 355): V2 has the layout of the Vec2. LoadSounds is exact with it when Vec2 has this operator= and operator*=, but with a user operator=
// SlotMenu::Frame (3334 of 3386 bytes) and LobbyScreen::Draw (4927 of 5003) are not; without operator= LoadSounds has 3347 of 3209 bytes. SurfSlot as the SampleHolder: 3178.
struct V2 { float a, b; V2& operator=(const V2& o) { a = o.a; b = o.b; return *this; } void operator*=(const float& f) { a *= f; b *= f; } };

// One surface sound (0x2c bytes).
struct SurfSlot {
    Sample* sample;
    V2 pitchRange, pitchMinMax, volRange, volMinMax, atten;
};

// 2026-12-24 (iteration 341): LoadSounds reads the Stage members; the raw offset macro FLD is gone. Previous lines: commit a8c87605.

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// 2026-12-24 (iteration 341): the view StageSurfaceSounds is gone (Stage::samples1608 .. samples2108, names23c8). Previous lines: commit a8c87605.

#define SURF_SET(SET, KIND)                                                         \
    fx = cfg.GetString(KIND);                                                       \
    if (fx.length() > 1) {                                                          \
        SET.sample = g_soundSystem->LoadSample((base + fx).c_str());           \
    }                                                                               \
    SET.pitchRange = *(V2*)&cfg.GetVector2(KIND "PitchRange");                      \
    SET.pitchMinMax = *(V2*)&cfg.GetVector2(KIND "PitchMinMax");                    \
    SET.volRange = *(V2*)&cfg.GetVector2(KIND "VolumeRange");                       \
    SET.volMinMax = *(V2*)&cfg.GetVector2(KIND "VolumeMinMax");                     \
    SET.atten = *(V2*)&cfg.GetVector2(KIND "Attenuation");                          \
    SET.pitchRange *= 0.2777778f; \
    SET.volRange *= 0.2777778f;

// 2026-12-24 (iteration 340): LoadSounds uses std::string (its stand-in LoadSoundsPath: commit 14e29c31).

// FUNCTION: RALLYTROPHY 0x414fe0
// Stores the placement's position (f[5..7]) into the checkpoint slot numbered by the 7th character of its 7-character
// name ('0'-based digit; slot 0 for other names).
// 2026-12-24 (iteration 340): the name is a std::string (PlaceStr with its own _Grow, _Freeze and Chars6: commit 14e29c31).
// History: analysis/history/stage_sounds.md
// 2026-12-15 (iteration 237): Stage member (was StageSounds::FUN_00414fe0; `Vector3* slot = &slots[n];` and slot->x / y / z)
void Stage::AddStart(PlaceObj* o)
{
    int n = 0;
    if (o->name.size() == 7)
        n = o->name[6] - '0';
    // 2026-12-23 (iteration 322): the start positions are Vec3. Previous lines: commit 0ef44b3d.
    starts[n] = o->position;
}

// point * rotation rows (stride 16) + trans into result, a hand-written x87 block in the original
inline void PlaceTransform(const float* point, const float* matrix, float* result, const float* trans)
{
    __asm mov ecx, point
    __asm mov edx, matrix
    __asm mov eax, result
    __asm mov ebx, trans
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+16]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+20]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+24]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+32]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+36]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+40]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fxch st(2)
    __asm fadd dword ptr [ebx]
    __asm fxch st(1)
    __asm fadd dword ptr [ebx+4]
    __asm fxch st(2)
    __asm fadd dword ptr [ebx+8]
    __asm fxch st(1)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+8]
    __asm fstp dword ptr [eax+4]
}

// cresult = ca x cb.
// asm-kept: the original's hand-written x87 block: six products, then fxch st(2); fsubp st(5); fsubp st(3); fsubp st(1), the same instructions at 57 places
// of the binary, and no fsubp st(5) anywhere else in it. VC6 compiles the plain C++ differences one at a time (fsubp st(1) only; control compile 2026-12-24, iteration 344).
inline void PlaceCross(const float* ca, const float* cb, float* cresult)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

// 2026-12-24 (iteration 341): AddSplit's two plain locals (no destructor, so no unwind state); the gate's members are Vec3 now. Previous lines: commit 14e29c31.
// 2026-12-25 (iteration 355): PlaceVec was the Vec3. Previous lines: commit de751bd2.
// 2026-12-15 (iteration 237): PlaceVec and PlaceRec moved to include/stage.h (Stage::splits / arra08). Old text:
#if 0
struct PlaceVec {
    float x, y, z;
    void operator-=(const PlaceVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void operator*=(float k)
    {
        x = k * x;
        y = k * y;
        z = k * z;
    }
    float Length() const
    {
        float c = z, b = y, a = x;
        return (float)sqrt(a * a + b * b + c * c);
    }
};

// One 0x48-byte placed record: a segment from start to end, its frame and radius.
struct PlaceRec {
    PlaceVec start;                    // 0x00
    PlaceVec end;                      // 0x0c
    PlaceVec pos;                      // 0x18
    PlaceVec side;                     // 0x24
    PlaceVec dir;                      // 0x30
    float length;                      // 0x3c
    float radius, radius2;             // 0x40, 0x44
};
#endif

// FUNCTION: RALLYTROPHY 0x4150b0
// pd is declared after the scale; `double inv = 1.0f / len; rec->dir *= (float)inv;` places the store one gap later.
// History: analysis/history/stage_sounds.md
// 2026-12-15 (iteration 237): Stage member (was StageSounds::AddSplit with `PlaceRec* rec = (PlaceRec*)&placed[n * 0x12];`)
void Stage::AddSplit(PlaceObj* o)
{
    if (strlen(o->name.c_str()) < 8)
        return;
    const char* t = o->name.c_str();
    int n = t[6] * 10 + t[7] - 0x210;
    PlaceRec* rec = &splits[n];
        Vec3 ext;
    ext.z = 0.0f;
    ext.y = 0.0f;
    float* dst = &rec->start.x;
    ext.x = o->boundsMin.x;
    float* pt1 = &o->position.x;
    float* pm1 = o->matrix;
    float* pe1 = &ext.x;
    PlaceTransform(pe1, pm1, dst, pt1);
    rec->start.y = o->position.y;
    ext.x = o->boundsMax.x;
    float* pm = o->matrix;
    float* pt = &o->position.x;
    float* pe = &ext.x;
    float* pd2 = &rec->end.x;
    PlaceTransform(pe, pm, pd2, pt);
    rec->end.y = o->position.y;
    rec->pos = o->position;
    rec->dir = rec->end;
    rec->dir -= rec->start;
    float len = rec->dir.Length();
    rec->length = len;
    double inv = 1.0f / len;
    rec->dir *= (float)inv;
    Vec3 up;
    float* pd = &rec->dir.x;
    float* pu = &up.x;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    PlaceCross(pd, pu, &rec->side.x);
    double bb = ext.y, c = ext.z;
    float rad = (float)sqrt(ext.x * ext.x + (bb * bb + c * c)) * 1.1f;
    rec->radius = rad;
    rec->radius2 = rad * rad;
    int m = n + 1;
    if (m > splitsPerLap)
        splitsPerLap = m;
}

// FUNCTION: RALLYTROPHY 0x415370
// 2026-12-24 (iteration 341): on the Stage's own members (were raw offsets). Previous lines: commit a8c87605.
// Surface sets are five SurfSlot[16] member arrays indexed `roll[k]`; scales use an inline V2::operator*=(const
// float&).
// History: analysis/history/unk_415370.md
// 2026-12-15 (iteration 240): a Stage member (was StageSoundLoader::LoadSounds, a data-less view; the raw FLD offsets are the Stage's).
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
            e->eventSample = smp; // 2026-12-15 (iteration 237): was `*(Sample**)((unsigned char*)e + 0x70) = smp;`
            e->SetSample(smp);
            *(V2*)&e->minTime = *(V2*)&cfg.GetVector2(Event1Delay);
            *(V2*)&e->minVol = *(V2*)&cfg.GetVector2(Event1Volume);
            // 2026-12-24 (iteration 348): a division, as in CarEmitterC::SpawnOne, which reads the same constant 0x4e13ec. Was: * 3.0518509e-05f.
            float rt = (float)(rand() & 0x7fff) / (float)RAND_MAX;
            rt = rt * e->maxTime;
            ambient[i].timer = RoundF(rt * 1000.0f);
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
// 2026-12-25 (iteration 356): the implicit constructor of AmbientSound, which this file emits; the stand-in class SoundHolder416000 is gone. Previous lines: commit 6ddca828.


// FUNCTION: RALLYTROPHY 0x416010
// 2026-12-15 (iteration 237): Stage member (was StageSounds::PlayAll: ambientTrack / pointCount / points)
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
// 2026-12-15 (iteration 237): Stage member (was StageSounds::StopAll; points is sounds24d4)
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
// 2026-12-24 (iteration 341): the events are indexed. Previous lines: commit a8c87605.
// 2026-12-15 (iteration 237): Stage member (was StageSounds::UpdateAmbient)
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

// The four 16-entry sound tables of the stage (0x2c bytes each) inside the header's unk1604 gap.
// 2026-12-15 (iteration 199): StageSoundSlot and the four tables are members of StageSounds now (unk_414fe0.h);
// the StageSoundTables view struct is gone.
// 2026-12-15 (iteration 237): the tables are Stage's SampleHolder arrays (samples1608 / 18c8 / 1b88 / 1e48); old lines:
#if 0
#ifdef RT_LAYOUT_CHECKS
typedef char StageSoundSlot_size_check[sizeof(StageSoundSlot) == 0x2c ? 1 : -1];
typedef char StageSounds_brake_check[offsetof(StageSounds, brake) == 0x1e48 ? 1 : -1];
#endif
#endif
#ifdef RT_LAYOUT_CHECKS
typedef char SampleHolder_size_check[sizeof(SampleHolder) == 0x2c ? 1 : -1];
typedef char Stage_brake_check[offsetof(Stage, brakeSounds) == 0x1e48 ? 1 : -1];
#endif

// FUNCTION: RALLYTROPHY 0x4161c0
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetRollSound returning `(BYTE*)&roll[i]`)
SampleHolder* Stage::GetRollSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &rollSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x4161e0
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetGroundSound returning `(BYTE*)&ground[i]`)
SampleHolder* Stage::GetGroundSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &groundSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416200
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetSlideSound returning `(BYTE*)&slide[i]`)
SampleHolder* Stage::GetSlideSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &slideSounds[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416220
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetBrakeSound returning `(BYTE*)&brake[i]`)
SampleHolder* Stage::GetBrakeSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &brakeSounds[i];
    return r;
}



// 2026-12-24 (units): from here on the former src/unk_416240.cpp, the same object of the original (no ctype guard between them).
// 2026-12-14 (iteration 168): one TU with the former unk_416260.cpp (LoadSoundFiles 0x416260 sits between 0x416240 and
// 2026-12-14 (iteration 173): segment 0x414861..0x416de0 only; StageBase 0x416df0.. moved to unk_416df0.cpp, S10Stage::Save.. to unk_416e70.cpp.
// 0x416980 in the original). LoadSoundFiles' DAT_0056b0c8 use now goes through the header's GameView* (cast to char*).
// Stage sound-point loader (0x416260): data/stage<N>.npf (0x2c-byte records at +0x24c8, count +0x24cc)
// and data/stage<N>.spf (SoundSource array at +0x24d4, count +0x24d0).

extern void* __cdecl S10Alloc(int bytes);   // 0x4c1276
extern void __cdecl S10Free(void* p);       // 0x4bd000


// 2026-12-15 (iteration 234): NpfRec moved to include/stage.h (Stage::npfRecs). Old text:
#if 0
struct NpfRec {            // 0x2c bytes: 4 speech ids, two Vector3 at 0x14 and 0x20 (array through the EH iterators)
    char id[4];
    char pad4[0x10];
    float pointA[3];       // 0x14
    float pointB[3];       // 0x20
    NpfRec() {}
    ~NpfRec();             // 0x40b480
};
#endif
// 2026-12-24 (iteration 336): the size check is in include/surface_zone.h.
// 2026-12-25 (iteration 355): SfxRec was the SfxRecord of Game::sfx. Previous lines: commit de751bd2.
extern char g_stageNumberText[];   // _itoa scratch buffer [0x508440]

// The one path string of LoadSoundFiles, in the flavours the original has at each site: default ctor and the
// first appends out of line, then appends expanded around _Grow (0x402980) / _Eos (0x402960) calls, and the
// in-loop assign/append expanded with _Eos inline.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h).

// 2026-12-23 (iteration 323): SndPath retired: the path is a std::string and SfxRec::name is one too. Previous lines: commit 1a3dffb7.
static inline SoundSystem* Snd() { return g_soundSystem; }   // the sound system, at every use in LoadSoundFiles
// fakematch: 2026-12-23 (iteration 323): one use. The original's calls of _Grow / _Eos / append need this many inline sites behind the .spf path (inlsim.py).
static inline SfxRecord* Sfx(int i) { return &g_game->sfx[i]; }

// FUNCTION: RALLYTROPHY 0x416240
// Surface sound slot i of the stage (0..15), or null when out of range.
// 2026-12-15 (iteration 221): was S10Stage::SoundForRoll (S10Sound* / sounds[i]); the object is the Stage.
SampleHolder* Stage::GetAccelerationSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) {
        r = &accelerationSounds[i];
    }
    return r;
}

// FUNCTION: RALLYTROPHY 0x416260
// 2026-12-15 (iteration 234): Stage member (was StageSoundLoader::LoadSoundFiles: number = stageCount, dir = name (the StString
// stand-in of the std::string), npfRecs / npfCount, sfxCount = pointCount, sfx = sounds24d4).
// 2026-12-17 (iteration 260): exact. What it needs (each lever's removal breaks the match):
// (1) both phases inside one `do { ... } while (0)`, `break` for the missing .spf: f and f2 keep separate slots and the early
//     exit jumps into the one path-dtor tail;
// (2) one function-scope `char num[4]` for both _itoa calls and separate magic/ver ints (the original's frame). Behaviour: as in
//     the original, the buffer overflows for stage numbers >= 1000 (stages are single digits);
// (3) SndPath copies through std::char_traits<char>::copy (count copy in eax);
// (4) SndPath's destructor is xstring's _Tidy(true) expanded (see SndPath), which gives the ptr-before-len loads at the copies.
// 2026-12-23 (iteration 323): exact on real std::strings (Stage::name is one now) with the three log calls of the 1.00 build at their places; levers 3 and 4 above
// are gone with SndPath. The source array is allocated by the member pointCount (with the local count2 the loop bound is hoisted and i counts down).
// Previous lines: commit 1a3dffb7.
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
                SfxRecord* r = Sfx(idx);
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
// Nearest zone (XZ distance squared < 1e6) of the stage cell under p, or null.
// The cell list must be a real std::vector<S10Zone*> and p is copied into a local float[3] per iteration.
// History: analysis/history/unk_416240.md
// 2026-12-15 (iteration 221): was S10Stage::FindZone (S10CellSub zones, soundPointCount); the object is the Stage, the cell an StCell whose
// vector<int> lists.e (cell + 0x4c) holds the zone pointers, and the 0x24cc word is Stage::signCount.
PaceNote* Stage::FindPaceNote(float* p)
{
    PaceNote* found = 0;
    NearbyLists* lists = &Cell(p)->lists;
    if (paceNoteCount != 0 && lists->paceNotes.size() != 0) {   // 2026-12-15 (iteration 234): signCount renamed npfCount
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
// std::vector<S10Elem>::insert(iterator, size_type, const S10Elem&): the real VC6 template instance (the hand-written
// S10Vec::Insert copy of it never matched). The element is a 16-float block with an element-wise copy constructor,
// then a float and an int, with an out-of-line destructor. The float matters: VC6 hoists the int out of the fill
// loop but re-reads the float each iteration, as the original does.
// 2026-12-24 (iteration 343): the element is TrackPoint (include/unk_414750.h); S10Elem, S10Mat, S10Rec, S10Copy and the pointer that forced the
// instance (an initialiser the original does not have) are gone. Previous lines: commit 34835ac4.

// FUNCTION: RALLYTROPHY 0x416d40
// SYMBOL: ?_Construct@std@@YAXPAUTrackPoint@@ABU2@@Z
// Copy-constructs a 0x48-byte record from b into a (no-op for a null a).

// Forces the instance into this object (Stage::AddPoint in src/unk_414870.cpp is what calls it); nothing calls this function.
