// 2026-12-14 (iteration 168): one TU with the former unk_416260.cpp (LoadSoundFiles 0x416260 sits between 0x416240 and
// 2026-12-14 (iteration 173): segment 0x414861..0x416de0 only; StageBase 0x416df0.. moved to unk_416df0.cpp, S10Stage::Save.. to unk_416e70.cpp.
// 0x416980 in the original). LoadSoundFiles' DAT_0056b0c8 use now goes through the header's GameView* (cast to char*).
#include "nullstr.h"
#include "debug_log.h"
#include "stage.h"
#include <vector>
#include "rallytrophy.h"
#include "unk_414750.h"
#include "unk_416240.h"
// Stage sound-point loader (0x416260): data/stage<N>.npf (0x2c-byte records at +0x24c8, count +0x24cc)
// and data/stage<N>.spf (SoundSource array at +0x24d4, count +0x24d0).
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): SndPath's shared std::string part
#include <new>
#include <stdlib.h>
#include <string.h>
#include "unk_416260.h"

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
struct SfxRec {            // sound table entry (stride 0x20) in the Game object at +0x139490
    std::string name;
    float height;          // +0x10
    int volume;            // +0x14
    float nearDist;        // +0x18
    float farDist;         // +0x1c
};
extern int g_effectsVolume;  // 0x50143c
extern char g_stageNumberText[];   // _itoa scratch buffer [0x508440]

// The one path string of LoadSoundFiles, in the flavours the original has at each site: default ctor and the
// first appends out of line, then appends expanded around _Grow (0x402980) / _Eos (0x402960) calls, and the
// in-loop assign/append expanded with _Eos inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h).

// 2026-12-23 (iteration 323): SndPath retired: the path is a std::string and SfxRec::name is one too. Previous lines: commit 1a3dffb7.
static inline T_56b0b0* Snd() { return g_soundSystem; }   // the sound system, at every use in LoadSoundFiles
// fakematch: 2026-12-23 (iteration 323): one use. The original's calls of _Grow / _Eos / append need this many inline sites behind the .spf path (inlsim.py).
static inline SfxRec* Sfx(int i) { return &((SfxRec*)((char*)g_game + 0x139490))[i]; }

// FUNCTION: RALLYTROPHY 0x416240
// Surface sound slot i of the stage (0..15), or null when out of range.
// 2026-12-15 (iteration 221): was S10Stage::SoundForRoll (S10Sound* / sounds[i]); the object is the Stage.
SampleHolder* Stage::SoundForRoll(int i)
{
    SampleHolder* r = 0;
    if (i >= 0 && i < 0x10) {
        r = &samples2108[i];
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
    npfRecs = 0;
    npfCount = 0;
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
                npfCount = count;
                SurfaceZone* recs = new SurfaceZone[count];
                npfRecs = recs;
                for (int i = 0; i < count; i++) {
                    SurfaceZone* r = recs + i;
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
            pointCount = count2;
            SoundSource* src = new SoundSource[pointCount];
            sounds24d4 = src;
            for (int i = 0; i < pointCount; i++) {
                Vector3 pos;
                f2.Read(&pos, 0xc);
                f2.Read(&idx, 4);
                SfxRec* r = Sfx(idx);
                path = "data/soundfx/";
                path += r->name;
                src[i].is3D = true;
                src[i].loop = true;
                src[i].SetSample(Snd()->LoadSample(path.c_str()));
                src[i].SetVolume(r->volume * g_effectsVolume / 100);
                src[i].SetRange(r->nearDist, r->farDist);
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
SurfaceZone* Stage::FindZone(float* p)
{
    SurfaceZone* found = 0;
    TimedLists* lists = &Cell(p)->lists;
    if (npfCount != 0 && lists->e.size() != 0) {   // 2026-12-15 (iteration 234): signCount renamed npfCount
        float best = 1000000.0f;
        for (int i = 0; i < (int)lists->e.size(); i++) {
            float q[3] = {p[0], p[1], p[2]};
            const float* c = &((SurfaceZone*)lists->e[i])->position.x;
            float dx = q[0] - c[0];
            float dz = q[2] - c[2];
            float d2 = dx * dx + dz * dz;
            if (d2 < best) {
                found = (SurfaceZone*)lists->e[i];
                best = d2;
            }
        }
    }
    return found;
}

// FUNCTION: RALLYTROPHY 0x416a40
// SYMBOL: ?insert@?$vector@US10Elem@@V?$allocator@US10Elem@@@std@@@std@@QAEXPAUS10Elem@@IABU3@@Z
// std::vector<S10Elem>::insert(iterator, size_type, const S10Elem&): the real VC6 template instance (the hand-written
// S10Vec::Insert copy of it never matched). The element is a 16-float block with an element-wise copy constructor,
// then a float and an int, with an out-of-line destructor. The float matters: VC6 hoists the int out of the fill
// loop but re-reads the float each iteration, as the original does.
typedef void Inst_416a40();

struct S10Raw { int d[16]; int a; int b; };

// FUNCTION: RALLYTROPHY 0x416d40
// Copy-constructs a 0x48-byte record from b into a (no-op for a null a).
void __cdecl S10Copy(S10Rec* a, const S10Rec* b)
{
    if (a) {
        a->d[0] = b->d[0];
        a->d[1] = b->d[1];
        a->d[2] = b->d[2];
        a->d[3] = b->d[3];
        a->d[4] = b->d[4];
        a->d[5] = b->d[5];
        a->d[6] = b->d[6];
        a->d[7] = b->d[7];
        a->d[8] = b->d[8];
        a->d[9] = b->d[9];
        a->d[10] = b->d[10];
        a->d[11] = b->d[11];
        a->d[12] = b->d[12];
        a->d[13] = b->d[13];
        a->d[14] = b->d[14];
        a->d[15] = b->d[15];
        int t = b->d[17];
        a->d[16] = b->d[16];
        a->d[17] = t;
    }
}
struct S10Mat {
    float f[16];
    S10Mat() {}
    S10Mat& operator=(const S10Mat& o) { memcpy(this, &o, sizeof(*this)); return *this; }
    S10Mat(const S10Mat& o)
    {
        f[0] = o.f[0];
        f[1] = o.f[1];
        f[2] = o.f[2];
        f[3] = o.f[3];
        f[4] = o.f[4];
        f[5] = o.f[5];
        f[6] = o.f[6];
        f[7] = o.f[7];
        f[8] = o.f[8];
        f[9] = o.f[9];
        f[10] = o.f[10];
        f[11] = o.f[11];
        f[12] = o.f[12];
        f[13] = o.f[13];
        f[14] = o.f[14];
        f[15] = o.f[15];
    }
};
struct S10Elem {
    S10Mat m;
    float a;
    int b;
    ~S10Elem();
};
typedef std::vector<S10Elem> S10ElemVec;
typedef void (S10ElemVec::*S10ElemInsert)(S10Elem*, unsigned int, const S10Elem&);
S10ElemInsert g_s10ElemInsert_416a40 = &S10ElemVec::insert; // the address-of forces the out-of-line instance

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
S10Elem::~S10Elem() {}
