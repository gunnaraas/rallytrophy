// 2026-12-14 (iteration 168): one TU with the former unk_416260.cpp (LoadSoundFiles 0x416260 sits between 0x416240 and
// 2026-12-14 (iteration 173): segment 0x414861..0x416de0 only; StageBase 0x416df0.. moved to unk_416df0.cpp, S10Stage::Save.. to unk_416e70.cpp.
// 0x416980 in the original). LoadSoundFiles' DAT_0056b0c8 use now goes through the header's GameView* (cast to char*).
#include "nullstr.h"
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
typedef char NpfRec_size_check[sizeof(NpfRec) == 0x2c ? 1 : -1];
struct SfxRec {            // sound table entry (stride 0x20) in the Game object at +0x139490
    BYTE alloc;
    const char* ptr;       // +4
    unsigned int len;      // +8
    unsigned int res;      // +0xc
    float height;          // +0x10
    int volume;            // +0x14
    float nearDist;        // +0x18
    float farDist;         // +0x1c
};
extern int DAT_0050143c;
extern char DAT_00508440[];   // _itoa scratch buffer

// The one path string of LoadSoundFiles, in the flavours the original has at each site: default ctor and the
// first appends out of line, then appends expanded around _Grow (0x402980) / _Eos (0x402960) calls, and the
// in-loop assign/append expanded with _Eos inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h).
struct SndPath : XStringRep {
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    SndPath(const std::string& x) : alloc(*(const std::allocator<char>*)&x) { Tidy(false); Assign(x, 0, std::string::npos); }
#endif
#if 0 // 2026-12-17 (iteration 262): the source is Stage::name (StString, same layout; as PropPath in src/unk_416f30.cpp), no longer a
      // std::string view of it (the casts at both LoadSoundFiles sites and of the allocator are gone). Old line:
    SndPath(const std::string& x) : XStringRep(*(const std::allocator<char>*)&x) { Tidy(false); Assign(x, 0, std::string::npos); }
#endif
    SndPath(const StString& x) : XStringRep(x.alloc) { Tidy(false); Assign(x, 0, std::string::npos); }
    // 2026-12-17 (iteration 260): the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` with _Tidy's body inline
    // (TidyIn, the same function as the out-of-line Tidy 0x402700, as VC6 expands it here), not the real destructor called
    // through a cast: that extra inline level put path.len before path.ptr at all five append copies of LoadSoundFiles
    // (10 B -> exact). Old line:
#if 0
    ~SndPath() { ((std::string*)this)->~basic_string(); }
#endif
    ~SndPath() { TidyIn(true); }
#if 0 // 2026-12-17 (iteration 261): now XStringRep's (include/xstring_rep.h). Old lines:
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }   // xstring's _Refcnt
    void TidyIn(bool built)                                              // xstring's _Tidy, expanded
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
#endif
    void Tidy(bool built);                                               // 0x402700
#if 0 // 2026-12-17 (iteration 262): old line
    SndPath& Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
#endif
    SndPath& Assign(const StString& x, unsigned int pos, unsigned int n); // 0x4024f0
    SndPath& AppendOut(const char* s, unsigned int n);                   // 0x403ba0
    bool Grow(unsigned int n, bool trim);                                // 0x402980
    void Eos(unsigned int n);                                            // 0x402960
    void AppendA(const char* s)                                          // append(s): _Grow and _Eos as calls
    {
        unsigned int m = strlen(s);
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            // 2026-12-17 (iteration 259): xstring's _Tr::copy (was `memcpy(ptr + len, s, m);`): the original's count copy in eax.
            std::char_traits<char>::copy(ptr + len, s, m);
            Eos(n);
        }
    }
    void AssignB(const char* s)                                          // assign(s): _Grow as a call, _Eos inline
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
    void AppendB(const char* s, unsigned int m)                          // append(s, n): _Grow as a call, _Eos inline
    {
        if (std::string::npos - len <= m) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < m && Grow(n = m + len, false)) {
            memcpy(ptr + len, s, m);
            ptr[len = n] = 0;
        }
    }
    void AppendS(const SfxRec* x)                                        // append(*(string*)x, 0, npos)
    {
        unsigned int n = std::string::npos;
        unsigned int k = x->len;
        if (k < n) n = k;
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        unsigned int e;
        if (0 < n && Grow(e = n + len, false)) {
            // 2026-12-17 (iteration 259): xstring's _Tr::copy (was `memcpy(len + ptr, x->ptr == 0 ? NullStr::Get() : x->ptr, n);`).
            std::char_traits<char>::copy(ptr + len, x->ptr == 0 ? NullStr::Get() : x->ptr, n);
            ptr[len = e] = 0;
        }
    }
    const char* c_str() const { return ptr == 0 ? NullStr::Get() : ptr; }
#if 0 // 2026-12-17 (iteration 261): XStringRep's. Old lines:
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
#endif
};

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
// History: analysis/history/unk_416240.md
void Stage::LoadSoundFiles()
{
    int idx, count2;
    char num[4];
    int magic, ver;
    npfRecs = 0;
    npfCount = 0;
#if 0 // 2026-12-17 (iteration 262): old line (Stage::name viewed as a std::string)
    SndPath path(*(std::string*)&name);
#endif
    SndPath path(name);
    do {
        path.AppendOut("data/stage", strlen("data/stage"));
        _itoa(stageCount, num, 10);
        path.AppendOut(num, strlen(num));
        path.AppendA(".npf");
        if (File::Exists(path.c_str())) {
            File f;
            f.Open(path.c_str(), 0x81);
            f.Read(&magic, 4);
            f.Read(&ver, 4);
            if (magic == 0x1234 && ver == 100) {
                int count;
                f.Read(&count, 4);
                npfCount = count;
                NpfRec* recs = new NpfRec[count];
                npfRecs = recs;
                for (int i = 0; i < count; i++) {
                    NpfRec* r = recs + i;
                    for (int j = 0; j < 4; j++) {
                        int tmp;
                        f.Read(&tmp, 4);
                        r->id[j] = (char)tmp;
                        if (tmp != -1)
                            DAT_0056b0b0->LoadSpeech(tmp);
                    }
                    f.Read(r->pointA, 0xc);
                    f.Read(r->pointB, 0xc);
                }
            }
            f.Close();
        }
#if 0 // 2026-12-17 (iteration 262): old line
        path.Assign(*(std::string*)&name, 0, std::string::npos);
#endif
        path.Assign(name, 0, std::string::npos);
        path.AppendA("data/stage");
        _itoa(stageCount, num, 10);
        path.AppendA(num);
        path.AppendA(".spf");
        if (!File::Exists(path.c_str()))
            break;
        File f2;
        f2.Open(path.c_str(), 0x81);
        f2.Read(&magic, 4);
        f2.Read(&ver, 4);
        if (magic == 0x3100 && ver == 100) {
            f2.Read(&count2, 4);
            pointCount = count2;
            SoundSource* src = new SoundSource[count2];
            sounds24d4 = src;
            for (int i = 0; i < pointCount; i++) {
                Vector3 pos;
                f2.Read(&pos, 0xc);
                f2.Read(&idx, 4);
                SfxRec* r = (SfxRec*)((char*)DAT_0056b0c8 + idx * 0x20 + 0x139490);
                path.AssignB("data/soundfx/");
                path.AppendS(r);
                src[i].is3D = true;
                src[i].loop = true;
                src[i].SetSample(DAT_0056b0b0->LoadSample(path.c_str()));
                src[i].SetVolume(r->volume * DAT_0050143c / 100);
                src[i].SetRange(r->nearDist, r->farDist);
                pos.y = pos.y + r->height;
                src[i].SetPosition(&pos);
                DAT_0056b0b0->AddSource(&src[i]);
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
S10Zone* Stage::FindZone(float* p)
{
    S10Zone* found = 0;
    TimedLists* lists = &Cell(p)->lists;
    if (npfCount != 0 && lists->e.size() != 0) {   // 2026-12-15 (iteration 234): signCount renamed npfCount
        float best = 1000000.0f;
        for (int i = 0; i < (int)lists->e.size(); i++) {
            float q[3] = {p[0], p[1], p[2]};
            const float* c = ((S10Zone*)lists->e[i])->pos;
            float dx = q[0] - c[0];
            float dz = q[2] - c[2];
            float d2 = dx * dx + dz * dz;
            if (d2 < best) {
                found = (S10Zone*)lists->e[i];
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
