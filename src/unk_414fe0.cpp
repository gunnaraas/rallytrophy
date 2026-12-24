// Stage helpers 0x414fe0-0x416220.
// 2026-12-14 (iteration 168): one TU with the former unk_415370.cpp (StageSoundLoader::LoadSounds 0x415370 sits between
// 0x4150b0 and 0x416000 in the original; its key tables/strings are file-statics already). Bytes identical.
#include "stage.h" // 2026-12-15 (iteration 237): the StageSounds methods are Stage members
#include <stddef.h>
#include "nullstr.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "unk_414fe0.h"
// Stage sound loader (0x415370). Map: analysis/range-409690.md. Offsets are raw (the Stage class is declared elsewhere).
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): LoadSoundsPath's shared std::string part
#include "unk_415370.h"
#include "rallytrophy.h"
#include "sound.h"

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h.
#include "float_to_int.h"
#include "config_type.h"


// VC6 basic_string::_Refcnt, _Grow (n, no trim) and _Freeze, with max_size/_Copy/_Eos/_Tidy left out of line.
static __forceinline unsigned char& Refcnt(const char* p) { return ((unsigned char*)p)[-1]; }

static __forceinline bool Grow(PlaceStr* s, unsigned int n)
{
    if (s->MaxSize() < n)
        PlaceStr::Xlen();
    if (s->ptr != 0 && Refcnt(s->ptr) != 0 && Refcnt(s->ptr) != 255) {
        if (n == 0) {
            --Refcnt(s->ptr), s->Tidy(0);
            return false;
        }
        s->Copy(n);
        return true;
    }
    if (n == 0) {
        if (s->ptr != 0)
            s->Eos(0);
        return false;
    }
    if (s->res < n)
        s->Copy(n);
    return true;
}

static __forceinline void Freeze(PlaceStr* s)
{
    if (s->ptr != 0 && Refcnt(s->ptr) != 0 && Refcnt(s->ptr) != 255)
        Grow(s, s->len);
    if (s->ptr != 0)
        Refcnt(s->ptr) = 255;
}

__forceinline const char* PlaceStr::Chars6()
{
    if (len < 6 || ptr == 0)
        return NullStr::Get();
    Freeze(this);
    return ptr + 6;
}

extern int g_effectsVolume;   // sound volume percent [0x50143c]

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

struct V2 { float a, b; V2& operator=(const V2& o) { a = o.a; b = o.b; return *this; } void operator*=(const float& f) { a *= f; b *= f; } };

// One surface sound (0x2c bytes).
struct SurfSlot {
    Sample* sample;
    V2 pitchRange, pitchMinMax, volRange, volMinMax, atten;
};

#define FLD(T, o) (*(T*)((unsigned char*)this + (o)))

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

// Raw view of the surface sound members (the Stage class is declared elsewhere).
struct StageSurfaceSounds {
    char pad[0x1608];
    SurfSlot roll[16], ground[16], slide[16], brake[16], acc[16];   // 0x1608, 0x18c8, 0x1b88, 0x1e48, 0x2108
    std::string surfaceName[16];                                    // 0x23c8
};

#define SURF_SET(SET, KIND)                                                         \
    fx = cfg.GetString(KIND);                                                       \
    if (fx.length() > 1) {                                                          \
        SET.sample = g_soundSystem->LoadSample((base.Str() + fx).c_str());           \
    }                                                                               \
    SET.pitchRange = *(V2*)&cfg.GetVector2(KIND "PitchRange");                      \
    SET.pitchMinMax = *(V2*)&cfg.GetVector2(KIND "PitchMinMax");                    \
    SET.volRange = *(V2*)&cfg.GetVector2(KIND "VolumeRange");                       \
    SET.volMinMax = *(V2*)&cfg.GetVector2(KIND "VolumeMinMax");                     \
    SET.atten = *(V2*)&cfg.GetVector2(KIND "Attenuation");                          \
    SET.pitchRange *= 0.2777778f; \
    SET.volRange *= 0.2777778f;

// VC6 std::string layout twin for LoadSounds' mixed out-of-line and inline path operations.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members and the destructor's TidyIn are the shared XStringRep
// (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of the real
// destructor called through a cast.
struct LoadSoundsPath : XStringRep {
#if 0 // 2026-12-17 (iteration 261): XStringRep base, xstring's destructor shape. Old lines:
    LoadSoundsPath() : alloc(std::allocator<char>()) { Tidy(false); }
    LoadSoundsPath(const std::string& x) : alloc(*(const std::allocator<char>*)&x)
    ~LoadSoundsPath() { ((std::string*)this)->~basic_string(); }
#endif
    LoadSoundsPath() : XStringRep(std::allocator<char>()) { Tidy(false); }
    LoadSoundsPath(const std::string& x) : XStringRep(*(const std::allocator<char>*)&x)
    {
        Tidy(false);
        Assign(x, 0, std::string::npos);
    }
    ~LoadSoundsPath() { TidyIn(true); }
    void Tidy(bool built);                                                        // 0x402700
    LoadSoundsPath& Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    LoadSoundsPath& AppendOut(const char* s, unsigned int n);                     // 0x403ba0
    LoadSoundsPath& AssignOut(const char* s, unsigned int n);                     // 0x404ba0
    LoadSoundsPath& AppendStringCall(const std::string& s, unsigned int pos, unsigned int n); // 0x408ef0
    bool Grow(unsigned int n, bool trim);                                         // 0x402980
    void Eos(unsigned int n);                                                     // 0x402960
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    void AppendCString(const char* s) { AppendOut(s, strlen(s)); }
    void AppendString(const std::string& s) { AppendStringCall(s, 0, std::string::npos); }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
    std::string& Str() { return *(std::string*)this; }
#if 0 // 2026-12-17 (iteration 261): XStringRep's. Old lines:
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len, res;
#endif
};

// FUNCTION: RALLYTROPHY 0x414fe0
// Stores the placement's position (f[5..7]) into the checkpoint slot numbered by the 7th character of its 7-character
// name ('0'-based digit; slot 0 for other names).
// Chars6 is written as VC6 operator[] (len < 6 || ptr == 0), _Freeze and _Grow(len) with an unsigned char& Refcnt
// helper.
// History: analysis/history/unk_414fe0.md
// 2026-12-15 (iteration 237): Stage member (was StageSounds::FUN_00414fe0; `Vector3* slot = &slots[n];` and slot->x / y / z)
void Stage::AddStart(PlaceObj* o)
{
    int n = 0;
    if (o->name.len == 7)
        n = *o->name.Chars6() - '0';
    // 2026-12-23 (iteration 322): the start positions are Vec3. Previous lines: commit 0ef44b3d.
    Vec3* slot = &starts[n];
    slot->x = o->f[5];
    slot->y = o->f[6];
    slot->z = o->f[7];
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

__forceinline const char* CS(PlaceStr* s) { return s->ptr ? s->ptr : NullStr::Get(); }

// FUNCTION: RALLYTROPHY 0x4150b0
// pd is declared after the scale; `double inv = 1.0f / len; rec->dir *= (float)inv;` places the store one gap later.
// History: analysis/history/unk_414fe0.md
// 2026-12-15 (iteration 237): Stage member (was StageSounds::AddSplit with `PlaceRec* rec = (PlaceRec*)&placed[n * 0x12];`)
void Stage::AddSplit(PlaceObj* o)
{
    if (strlen(CS(&o->name)) < 8)
        return;
    const char* t = CS(&o->name);
    int n = t[6] * 10 + t[7] - 0x210;
    PlaceRec* rec = &splits[n];
        PlaceVec ext;
    ext.z = 0.0f;
    ext.y = 0.0f;
    float* dst = &rec->start.x;
    ext.x = o->f[40];
    float* pt1 = &o->f[5];
    float* pm1 = &o->f[8];
    float* pe1 = &ext.x;
    PlaceTransform(pe1, pm1, dst, pt1);
    rec->start.y = o->f[6];
    ext.x = o->f[43];
    float* pm = &o->f[8];
    float* pt = &o->f[5];
    float* pe = &ext.x;
    float* pd2 = &rec->end.x;
    PlaceTransform(pe, pm, pd2, pt);
    rec->end.y = o->f[6];
    { PlaceVec* p=(PlaceVec*)&o->f[5]; PlaceVec* q=&rec->pos; q->x=p->x; q->y=p->y; q->z=p->z; }
    { PlaceVec* d=&rec->dir; PlaceVec* s=&rec->end; d->x=s->x; d->y=s->y; d->z=s->z; }
    rec->dir -= rec->start;
    float len = rec->dir.Length();
    rec->length = len;
    double inv = 1.0f / len;
    rec->dir *= (float)inv;
    PlaceVec up;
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
    if (m > sectionCount)
        sectionCount = m;
}

// FUNCTION: RALLYTROPHY 0x415370
// Surface sets are five SurfSlot[16] member arrays indexed `roll[k]`; scales use an inline V2::operator*=(const
// float&).
// History: analysis/history/unk_415370.md
// 2026-12-15 (iteration 240): a Stage member (was StageSoundLoader::LoadSounds, a data-less view; the raw FLD offsets are the Stage's).
void Stage::LoadSounds()
{
    FLD(int, 0x15f8) = 0;
    FLD(int, 0x15fc) = 0;
    FLD(int, 0x1600) = 0;
    LoadSoundsPath base(FLD(std::string, 8));
    base.AppendOut("data/stage", strlen("data/stage"));
    char num[4];
    itoa(FLD(int, 4), num, 10);
    base.AppendOut(num, strlen(num));
    base.AppendOut(".snd", strlen(".snd"));
    Config cfg;
    if (File::Exists(base.c_str())) {
        LoadSoundsPath path;
        cfg.Define(AmbientKeys, 0x1b);
        cfg.Load(base.c_str(), true, false, 0);
        path.AssignOut("data/soundfx/", strlen("data/soundfx/"));
        path.AppendCString(cfg.GetString("AmbientSound"));
        int vol = cfg.GetInt("AmbientVolume");
        SoundSource* amb = new SoundSource;
        FLD(SoundSource*, 0x15f8) = amb;
        amb->SetSample(g_soundSystem->LoadSample(path.c_str()));
        amb->SetVolume(g_effectsVolume * vol / 100);
        amb->loop = true;
        int n = cfg.GetInt("NumberOfEvents");
        FLD(int, 0x1600) = n;
        AmbientSound* ev = new AmbientSound[n];
        FLD(AmbientSound*, 0x15fc) = ev;
        for (int i = 0; i < FLD(int, 0x1600); i++) {
            Event1File[5] = (char)i + '1';
            Event1Volume[5] = Event1File[5];
            Event1Delay[5] = Event1File[5];
            path.AssignOut("data/soundfx/", strlen("data/soundfx/"));
            path.AppendCString(cfg.GetString(Event1File));
            Sample* smp = g_soundSystem->LoadSample(path.c_str());
            AmbientSound* e = &FLD(AmbientSound*, 0x15fc)[i];
            e->eventSample = smp; // 2026-12-15 (iteration 237): was `*(Sample**)((unsigned char*)e + 0x70) = smp;`
            e->SetSample(smp);
            *(V2*)&e->minTime = *(V2*)&cfg.GetVector2(Event1Delay);
            *(V2*)&e->minVol = *(V2*)&cfg.GetVector2(Event1Volume);
            float rt = (float)(rand() & 0x7fff) * 3.0518509e-05f;
            rt = rt * e->maxTime;
            FLD(AmbientSound*, 0x15fc)[i].timer = RoundF(rt * 1000.0f);
        }
        FLD(int, 0x1604) = 0;
        cfg.Close();
    }
    std::string fx;
    StageSurfaceSounds* s = (StageSurfaceSounds*)this;
    for (int k = 0; k < 15; k++) {
        if (s->surfaceName[k].length() >= 2) {
            base.AssignB("data/global/surfacesounds/");
            base.AppendString(s->surfaceName[k]);
            cfg.Define(SurfaceKeys, 0x1e);
            cfg.Load(base.c_str(), true, false, 0);
            base.AssignB("data/soundfx/");
            SURF_SET(s->roll[k], "Roll")
            SURF_SET(s->ground[k], "Ground")
            SURF_SET(s->slide[k], "Slide")
            SURF_SET(s->brake[k], "Brake")
            SURF_SET(s->acc[k], "Acc")
            cfg.Close();
        }
    }
}


// FUNCTION: RALLYTROPHY 0x416000
SoundHolder416000::SoundHolder416000()
{
}

extern int g_effectsVolume;  // 0x50143c

// FUNCTION: RALLYTROPHY 0x416010
// 2026-12-15 (iteration 237): Stage member (was StageSounds::PlayAll: ambientTrack / pointCount / points)
void Stage::PlayAll()
{
    SoundSource* p;
    int n;
    int c;
    if (ambientTrack != 0)
        g_soundSystem->Play(ambientTrack);
    c = pointCount;
    if (0 < c) {
        p = sounds24d4;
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
    int n2 = pointCount;
    if (0 < n2) {
        SoundSource* q = sounds24d4;
        int j = n2;
        do {
            q->Stop();
            q++;
            j--;
        } while (j != 0);
    }
}

// FUNCTION: RALLYTROPHY 0x4160c0
// 2026-12-15 (iteration 237): Stage member (was StageSounds::UpdateAmbient)
void Stage::UpdateAmbient(int dt)
{
    int i = 0;
    int off = 0;
    if (0 < ambientCount) {
        do {
            AmbientSound* a = (AmbientSound*)((BYTE*)ambient + off);
            a->timer = a->timer - dt;
            if (a->timer < 0) {
                int t = FloatToInt((((float)(rand() & 0x7fff) * 3.0518509e-05f) * (a->maxTime - a->minTime) + a->minTime) * 1000.0f);
                a->timer += t;
                a->SetVolume(g_effectsVolume * FloatToInt(((float)(rand() & 0x7fff) * 3.0518509e-05f) * (a->maxVol - a->minVol) + a->minVol) / 100);
                g_soundSystem->Play(a);
            }
            i++;
            off += 0x88;
        } while (i < ambientCount);
    }
}

// The four 16-entry sound tables of the stage (0x2c bytes each) inside the header's unk1604 gap.
// 2026-12-15 (iteration 199): StageSoundSlot and the four tables are members of StageSounds now (unk_414fe0.h);
// the StageSoundTables view struct is gone.
// 2026-12-15 (iteration 237): the tables are Stage's SampleHolder arrays (samples1608 / 18c8 / 1b88 / 1e48); old lines:
#if 0
typedef char StageSoundSlot_size_check[sizeof(StageSoundSlot) == 0x2c ? 1 : -1];
typedef char StageSounds_brake_check[offsetof(StageSounds, brake) == 0x1e48 ? 1 : -1];
#endif
typedef char SampleHolder_size_check[sizeof(SampleHolder) == 0x2c ? 1 : -1];
typedef char Stage_brake_check[offsetof(Stage, samples1e48) == 0x1e48 ? 1 : -1];

// FUNCTION: RALLYTROPHY 0x4161c0
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetRollSound returning `(BYTE*)&roll[i]`)
SampleHolder* Stage::GetRollSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &samples1608[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x4161e0
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetGroundSound returning `(BYTE*)&ground[i]`)
SampleHolder* Stage::GetGroundSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &samples18c8[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416200
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetSlideSound returning `(BYTE*)&slide[i]`)
SampleHolder* Stage::GetSlideSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &samples1b88[i];
    return r;
}

// FUNCTION: RALLYTROPHY 0x416220
// 2026-12-15 (iteration 237): Stage member (was StageSounds::GetBrakeSound returning `(BYTE*)&brake[i]`)
SampleHolder* Stage::GetBrakeSound(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) r = &samples1e48[i];
    return r;
}

