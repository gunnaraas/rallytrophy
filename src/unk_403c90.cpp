// 2026-12-14 (TU split, iteration 172): fourth TU of the former unk_404ba0.cpp (0x403c90..0x404ba0, pair 0x404c40): the replay file code.
#include "nullstr.h"
#include "stage.h"               // 2026-12-16 (iteration 247): the real Stage (Save 0x416e70), RaceMode / Player (include/unk_481390.h)
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "rallytrophy.h"
#include "unk_46bb90.h"
#include "unk_403270.h"
#include "unk_404100.h"
#include "unk_4018f0.h"
#include "unk_416240.h"
#include "unk_45e480.h"          // 2026-12-16 (iteration 247): the Car (recorder 0x1bed0, snapshot[2] 0x1c874)

template class std::basic_string<char>;

extern void* __cdecl PoolAlloc(unsigned int bytes); // 0x4c1276 (operator new)
extern int g_difficulty, g_gameMode, g_arcadeMode, g_lapCount, g_damageEnabled;  // 0x50132c, 0x501464, 0x501458, 0x501468, 0x50145c
#include "loading_replay.h"
// 2026-12-15 (iteration 244): include/loading_replay.h's NetRace copy, moved here verbatim (the real class is include/unk_481390.h: session is
// RaceMode::m_localPlayer, FUN_00485f60 RaceMode::AddPlayer, FUN_0048f600 ReplayRace::Load). This TU cannot include unk_481390.h yet: its
// CarBody (Car), ReplayCar (Player) and Stage views clash with it (probed: C2011 CarBody, Stage).
// 2026-12-16 (iteration 247): the TU includes unk_481390.h (via stage.h); its NetRace is the one definition. The local copy follows, disabled.
#if 0
class NetRace {                               // see include/unk_481390.h
public:
    BYTE pad[0x24];
    BYTE* session;                            // +0x24: progress percent at +0x17ec
    int unk28, unk2c;                         // replay header +0x24, +0x28
    void SendByte(BYTE value);                // 0x483040
    void FUN_00485f60(class ReplayCar* car);
#if 0   // 2026-12-15 (iteration 227): the replay file is File (rallytrophy.h)
    void FUN_0048f600(class ReplayFile* f);
#endif
    void FUN_0048f600(File* f);
};
extern NetRace* DAT_00501450;
#endif

// Twin of PathText for ReplayHeader::Load alone: the destructor is _Tidy(true) with _Tidy defined inline, so each exit
// can expand it or call it. A _Tidy that an earlier function of the TU has used loses the `mov state, -1` before the
// out-of-line call (the target has it), hence a class of its own. See study/FINDINGS.md.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-23 (iteration 322): ReplayPath is retired, Load uses std::string. Previous lines: commit 0ef44b3d.

// FUNCTION: RALLYTROPHY 0x403c90
void* LoadScreen::Self()
{
    return this;
}

// Opaque types for the replay loader (savegame/replay<n>.dat).
// 2026-12-15 (iteration 227): ReplayFile is File (rallytrophy.h: ctor 0x4a4e00, dtor 0x4a4d90, Read 0x4a5e00, Close 0x4a5d00); the two
// helpers are free functions (File gains no member for them: header-count effect).
static __forceinline void ReadInt(File* f, int& v) { f->Read(&v, 4); }
// 2026-12-15 (iteration 237): CarSnapshot::buffer is float* (MeshModel::Save's weights); the BYTE* form follows, disabled.
#if 0
static __forceinline void ReadArray(File* f, BYTE*& dst, int n)   // allocate n ints and read them
{
    dst = (BYTE*)PoolAlloc(n * 4);
    f->Read(dst, n * 4);
}
#endif
static __forceinline void ReadArray(File* f, float*& dst, int n)  // allocate n floats and read them
{
    dst = (float*)PoolAlloc(n * 4);
    f->Read(dst, n * 4);
}
#if 0
class ReplayFile {                                    // 0x4078 bytes; 0x4a4e00 ctor(path, mode 0x81), 0x4a4d90 dtor
public:
    ReplayFile(const char* path, int mode);
    ~ReplayFile();
    void Read(void* dst, int bytes);                  // 0x4a5e00
    void Close();                                     // 0x4a5d00
    void ReadInt(int& v) { Read(&v, 4); }
#if 0   // 2026-12-15 (iteration 226): old line (the buffers are CarSnapshot::buffer, BYTE*)
    void ReadArray(int*& dst, int n)                  // allocate n ints and read them
#endif
    void ReadArray(BYTE*& dst, int n)                 // allocate n ints and read them
    {
        dst = (BYTE*)PoolAlloc(n * 4);
        Read(dst, n * 4);
    }
    BYTE data[0x4078];
};
#endif
extern bool FileExists(const char* path);             // 0x4a6050

// One car's record in the replay file (0x1d4 bytes).
struct CarRecord {
#if 0 // 2026-12-16 (iteration 247): the player's name (Player::SetName 0x490fb0)
    BYTE setup[0x20];                                 // read by ReplayCar::ReadSetup
#endif
    char name[0x20];                                  // 0x00: Player::SetName
    int a20, a24, a28;
    float a2c;
    int blk[90];
    int blk2[10];
    int a1c0, a1c4, id, a1cc;
    // fakematch: 2026-12-23 (iteration 322): one-use accessor; the distance is copied as a float (fld / fstp) in the original, a plain member read gives mov / mov.
    float A2c() const { return a2c; }
};
// 2026-12-16 (iteration 247): ReplayCar is Player (include/unk_481390.h: ctors 0x4909b0 / 0x490b90, ReadSetup = SetName 0x490fb0, Finish = CreateCar 0x491130,
// Body() = car; blk = splitTimes[1..90], id = bestLapTime 0x1a14, blk2 = results, unk1a6c = startSlot). Old text:
#if 0
class ReplayCar {                                     // 0x1a88 bytes
public:
    ReplayCar(int first, int unk);                    // 0x4909b0 (first car)
    ReplayCar(const char* name);                      // 0x490b90 (other cars)
    void ReadSetup(CarRecord* r);                     // 0x490fb0
    void Finish();                                    // 0x491130
    BYTE* Body() const { return body; }
    BYTE unk0[0x20];
    int unk20, unk24;
    BYTE* body;                                       // +0x28: car body
    int unk2c;
    BYTE unk30[0x1888 - 0x30];
    int blk[90];                                      // +0x1888
    BYTE unk19f0[0x1a14 - 0x19f0];
    int id;                                           // +0x1a14
    BYTE unk1a18[8];
    float unk1a20;
    int stageTimes;
    int blk2[10];                                     // +0x1a28
    int unk1a50, unk1a54, unk1a58;
    BYTE unk1a5c[0x1a6c - 0x1a5c];
    int unk1a6c;
    BYTE unk1a70[0x1a88 - 0x1a70];
};
#endif
#if 0   // 2026-12-15 (iteration 226): phantom view of CarSnapshot (Reset is CarSnapshot::Clear 0x46bbc0, include/unk_46bb90.h: size[3] / buffer[3]); old lines:
struct GhostTrack {                                   // car body +0x1c874
    BYTE unk0[0x74];
    int count[3];                                     // +0x74
    int* data[3];                                     // +0x80
    void Reset();                                     // 0x46bbc0
};
#endif
#if 0   // 2026-12-15 (iteration 227): GhostLog::Read is RecList::ReadFrom(File*) 0x401b00 (include/unk_4018f0.h); old line:
struct GhostLog { void Read(ReplayFile* f); };        // car body +0x1bed0, 0x401b00
#endif
// 2026-12-16 (iteration 247): the CarBody view is the Car (include/unk_45e480.h: recorder 0x1bed0 is RecPool, track is snapshot[2] 0x1c874); old text:
#if 0
class CarBody {
public:
    void RestoreSnapshot(int mode);
    BYTE unk0[0x1bed0];
#if 0   // 2026-12-15 (iteration 227): old lines (GhostLog was a phantom view of RecList)
    GhostLog log;                                     // 0x1bed0 (the recorder)
    BYTE unk1bed1[0x1c874 - 0x1bed1];
#endif
    RecList log;                                      // 0x1bed0 (the recorder)
    BYTE unk1bed1[0x1c874 - 0x1bed0 - sizeof(RecList)];
#if 0   // 2026-12-15 (iteration 226): old line (GhostTrack was a phantom view of CarSnapshot)
    GhostTrack track;                                 // 0x1c874
#endif
    CarSnapshot track;                                // 0x1c874 (Car::snapshot[2])
    CarSnapshot* Track() { return &track; }
    RecList* Log() { return &log; }
};
typedef char CarBody_log_check[offsetof(CarBody, log) == 0x1bed0 ? 1 : -1];
typedef char CarBody_track_check[offsetof(CarBody, track) == 0x1c874 ? 1 : -1];
#endif

static inline void CloseReplay(File* f) { f->Close(); delete f; }
// 2026-12-16 (iteration 247): the replay's accessors of the car (the retired views' Body() / Track() / Log(), inline sites the original spends here)
// fakematch: 2026-12-23 (iteration 322): one-use accessor, an inline site that Load needs to be exact.
// 2026-12-16 (iteration 247 merge): these three inline helpers stand in for the retired views' accessors (ReplayCar/CarBody); ReplayFiles::Load (NONMATCHING) needs their inline call sites (direct member access: 1117/27 -> 1155/708). Re-examine when Load is worked on; if it goes exact, tag them `// fakematch:`.
static inline Car* PlayerCar(Player* p) { return p->car; }
// 2026-12-23 (iteration 322): with std::string one accessor is enough (any one of the three); ReplaySnapshot and Recorder are retired.

// fakematch: 2026-12-23 (iteration 322): one-use setter of the race mode's two replay header values; it gives the original's extra scratch pick before the car
// loop, so the Read `lea` takes ecx and `mov esi,eax` sinks to the call.  Previous lines: commit 0ef44b3d.
static inline void SetReplayValues(RaceMode* race, int rally, int value) { race->unk28 = rally; race->unk2c = value; }

// 2026-12-23 (iteration 322): EXACT. The scratch rotor was at eax at the first Read `lea` (original: ecx). SetReplayValues() for the two stores through
// DAT_00501450 and the `int t2c` temp, plus CarRecord::A2c(). Then ReplayPath retired: `std::string name` with `+=` is exact, and of the three car
// accessors only PlayerCar is still needed as an inline site (fakematch).
// FUNCTION: RALLYTROPHY 0x403ca0
// Loads savegame/replay<index>.dat: checks the magic numbers, sets the rally, stage and option globals, then creates each recorded car and reads its
// setup, snapshot and recorder data. Returns false when the file is missing or not a replay.
// SYMBOL: ?Load@ReplayFiles@@QAE_NH@Z
// History: analysis/history/unk_403c90.md
bool ReplayFiles::Load(int index)
{
    std::string name("savegame/replay");
    char num[2];                                      // the target reserves only two bytes for _itoa
    _itoa(index, num, 10);
    name += num;
    name += ".dat";
    File* f;
    if (!FileExists(name.c_str())) return false;
    {
        f = new File(name.c_str(), 0x81);
        int magic2, magic1;
        ReadInt(f, magic1);
        ReadInt(f, magic2);
        if (magic1 != 0x198bf3ae || magic2 != 0x20020109) {
            CloseReplay(f);
            return false;
        }
        {
            f->Read(this, 0x70);
            int t6e = unk6e;
            g_difficulty = difficulty;
            g_gameMode = unk30;
            g_lapCount = unk34;
            g_arcadeMode = t6e;
            g_damageEnabled = unk6c;
            SetReplayValues(g_netRace, rally, value);
            // 2026-12-16 (iteration 247): on the real Player / Car / RaceMode (the ReplayCar, CarBody and NetRace views are retired); old lines:
#if 0
            NetRace* race = DAT_00501450;
            int cars = otherPlayers + 1;
            for (int i = 0; i < cars; i++) {
                ReplayCar* car = i == 0 ? new ReplayCar(1, 0) : new ReplayCar("dummy");
                struct { int hdr; CarRecord r; } rec;
                int j;
                f->Read(&rec, 0x1d4);
                car->ReadSetup(&rec.r);
                car->unk20 = rec.r.a20;
                car->unk1a20 = rec.r.a2c;
                for (j = 0; j < 90; j++)
                    car->blk[j] = rec.r.blk[j];
                car->unk24 = rec.r.a24;
                car->unk2c = rec.r.a28;
                for (j = 0; j < 10; j++)
                    car->blk2[j] = rec.r.blk2[j];
                car->unk1a50 = rec.r.a1c0;
                car->unk1a58 = rec.r.a1c4;
                car->id = rec.r.id;
                car->unk1a6c = rec.r.a1cc;
                car->Finish();
                race->FUN_00485f60(car);
                CarBody* body = (CarBody*)car->Body();
                CarSnapshot* g = body->Track();
                g->Clear();
                f->Read(g, 0x8c);
                if (g->size[0]) {
                    ReadArray(f, g->buffer[0], g->size[0]);
                }
                if (g->size[1]) {
                    ReadArray(f, g->buffer[1], g->size[1]);
                }
                if (g->size[2]) {
                    ReadArray(f, g->buffer[2], g->size[2]);
                }
                body->RestoreSnapshot(2);
                int has;
                ReadInt(f, has);
                if (has)
                    body->Log()->ReadFrom(f);
            }
            race->FUN_0048f600(f);
#endif
            RaceMode* race = g_netRace;
            int cars = otherPlayers + 1;
            for (int i = 0; i < cars; i++) {
                // Player(int) 0x490b90 ignores its argument; the original passes the string "dummy" (SaveGame passes an ini path, src/unk_44d260.cpp).
                Player* car = i == 0 ? new Player(1, 0) : new Player((int)"dummy");
                struct { int hdr; CarRecord r; } rec;
                int j;
                f->Read(&rec, 0x1d4);
                car->SetName(rec.r.name);
                car->unk20 = rec.r.a20;
                car->unk1a20 = rec.r.A2c();
                for (j = 0; j < 90; j++)
                    car->splitTimes[j + 1] = rec.r.blk[j];
                car->unk24 = rec.r.a24;
                car->carModel = rec.r.a28;
                for (j = 0; j < 10; j++)
                    car->results[j] = rec.r.blk2[j];
                car->resultCount = rec.r.a1c0;
                car->unk1a58 = rec.r.a1c4;
                car->bestLapTime = rec.r.id;
                car->startSlot = rec.r.a1cc;
                car->CreateCar();
                race->AddPlayer(car);
                Car* body = PlayerCar(car);
                CarSnapshot* g = &body->snapshot[2];
                g->Clear();
                f->Read(g, 0x8c);
                if (g->size[0]) {
                    ReadArray(f, g->buffer[0], g->size[0]);
                }
                if (g->size[1]) {
                    ReadArray(f, g->buffer[1], g->size[1]);
                }
                if (g->size[2]) {
                    ReadArray(f, g->buffer[2], g->size[2]);
                }
                body->RestoreSnapshot(2);
                int has;
                ReadInt(f, has);
                if (has)
                    body->recorder.ReadFrom(f);
            }
            static_cast<ReplayRace*>(race)->Load(f);   // the race mode of a replay is a ReplayRace

            CloseReplay(f);
            return true;
        }
    }
}

#define H6AT(type, base, off) (*(type*)((char*)(base) + (off)))

// 2026-12-15 (iteration 221): the stage of the race mode is the Stage (include/stage.h); this TU cannot include it (unk_481390.h clashes with the
// local mirrors), so only the declaration of the real method 0x416e70 is repeated; it was S10Stage::Save (S10Stage view retired).
#if 0 // 2026-12-16 (iteration 247): the TU includes stage.h (the real Stage::Save)
class Stage { public: void Save(File* f); };   // 0x416e70
#endif

// Current race mode DAT_00501450 (RaceMode in unk_481390.h): players vector at +8/+0xc, local player +0x24, stage +0x30.
struct H6Race {
    char pad0[8];
    int* first;                        // 0x08
    int* last;                         // 0x0c
    char pad10[0x14];
    class H6Player* player;            // 0x24
    int unk28;                         // 0x28
    int unk2c;                         // 0x2c
#if 0   // 2026-12-15 (iteration 221): the Stage; old line:
    S10Stage* stage;                   // 0x30
#endif
    Stage* stage;                      // 0x30
};
// The sound/recording part of a car as the replay writer sees it (offsets from CarObject in unk_45e480.h).
struct H6Snapshot {                    // CarSnapshot (0x8c bytes, Car+0x1c75c)
    BYTE unk0[0x74];
    int size[3];                       // 0x74: byte sizes of the three deformation buffers
    void* buffer[3];                   // 0x80
};
struct H6Car {
    BYTE unk0[0x1bed0];
#if 0 // 2026-12-16 (iteration 247): RecList is RecPool (include/unk_401000.h)
    RecList recorder;                  // 0x1bed0
#endif
    RecPool recorder;                  // 0x1bed0
    BYTE unk1befc[0x1c75c - 0x1befc];
    H6Snapshot snapshot;               // 0x1c75c
};
class H6Player {
public:
    char name[0x20];                   // 0x00
    int unk20;                         // 0x20
    int unk24;                         // 0x24
    H6Car* car;                        // 0x28
    int unk2c;                         // 0x2c
    BYTE unk30[0x1888 - 0x30];
    int block[0x5a];                   // 0x1888
    BYTE unk19f0[0x1a14 - 0x19f0];
    int unk1a14;                       // 0x1a14
    BYTE unk1a18[0x1a20 - 0x1a18];
    float unk1a20;                     // 0x1a20
    BYTE unk1a24[4];
    int tail[10];                      // 0x1a28
    int unk1a50;                       // 0x1a50
    BYTE unk1a54[4];
    int unk1a58;                       // 0x1a58
    BYTE unk1a5c[0x1a6c - 0x1a5c];
    int unk1a6c;                       // 0x1a6c
};
extern H6Race* g_netRace_;  // 0x501450
extern int g_difficulty, g_networkGame, g_arcadeMode, g_damageEnabled, g_gameMode, g_lapCount;  // 0x50132c, 0x501454, 0x501458, 0x50145c, 0x501464, 0x501468
extern char* __cdecl FUN_004c1902(int value, char* buf, int radix); // _itoa

// std::string seen through its layout; each site is pinned to the expansion depth the compiler used there.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct H6Str {
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);                              // 0x402700
    void AssignCall(const char* s, unsigned int n);     // 0x404ba0
    bool Grow(unsigned int n, bool trim);               // 0x402980
    void Eos(unsigned int n);                           // 0x402960
    static void Xlen();                                 // 0x4bd00b
    H6Str(const char* s, char mode, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        if (mode == 'B')
            AssignB(s);
        else
            AssignC(s);
    }
    H6Str(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        ptr = 0;
        len = 0;
        res = 0;
        AssignCall(s, strlen(s));
    }
    ~H6Str() { Free(); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free()
    {
        if (ptr != 0) {
            if (Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
                --Refcnt(ptr);
            } else {
                alloc.deallocate(ptr - 1, res + 2);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    __forceinline void AssignC(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
    void AppendD(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
    void AppendC(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                len = total;
                ptr[total] = 0;
            }
        }
    }
};

// 2026-12-23 (iteration 322): real std::string, exact. Previous lines: commit 0ef44b3d.
// FUNCTION: RALLYTROPHY 0x404100
// Exact only because this file also holds the TU's earlier functions: VC6 clones the epilogue at the dec-refcount
// arm of the
// inlined string dtor in the first function emitted of a TU, so do not split this into a file of its own.
// History: analysis/history/unk_403270.md
bool ReplayFiles::SaveReplay(int index, const char* label)
{
    H6Player* player = g_netRace_->player;
    if (player == 0)
        return false;
    char num[2];
    std::string s("savegame/replay");
    FUN_004c1902(index, num, 10);
    s += num;
    s += ".dat";
    return Write(s.c_str(), label);
}

// 2026-12-23 (iteration 322): H6Str stays here only: plain std::string (also with `+=`, `=` init, direct return) gives 201 diff lines.
// FUNCTION: RALLYTROPHY 0x4042c0
bool ReplayFiles::SaveChamp(void)
{
    H6Race* race = g_netRace_;
    H6Player* pl = g_netRace_->player;
    if (pl == 0)
        return false;
    H6Str s("savegame/champ", 'B');
    char num[8];
    FUN_004c1902(race->unk28, num, 10);
    s.AppendD(num);
    s.AppendD("_");
    FUN_004c1902(race->unk2c, num, 10);
    s.AppendC(num);
    s.AppendC(".dat");
    bool r = Write(s.c_str(), "autosave");
    return r;
}

// FUNCTION: RALLYTROPHY 0x404590
// History: analysis/history/unk_403270.md
bool ReplayFiles::Write(const char* filename, const char* label)
{
    H6Player* player = g_netRace_->player;
    if (player == 0)
        return false;
    File* f = new File(filename, 0x82);
    int magic = 0x198bf3ae;
    f->Write(&magic, 4);
    magic = 0x20020109;
    f->Write(&magic, 4);
    memset(this, 0, 0x70);
    strcpy(this->label, label);
    rally = g_netRace_->unk28;
    value = g_netRace_->unk2c;
    difficulty = g_difficulty;
    unk30 = g_gameMode;
    unk34 = g_lapCount;
    unk6c = g_damageEnabled != 0;
    GetSystemTime(&date);
    strcpy(driver, g_netRace_->player->name);
    carClass = player->unk2c;
    if (g_networkGame != 0)
        unk6d = 1;
    if (g_arcadeMode != 0)
        unk6e = 1;
    empty = 0;
    if (unk6d != 0 || unk6e != 0) {
        int n;
        if (g_netRace_->first == 0)
            n = 0;
        else
            n = g_netRace_->last - g_netRace_->first;
        otherPlayers = n - 1;
    }
    f->Write(this, 0x70);
    H6Player* local = g_netRace_->player;
    WriteState(local, f);
    if (otherPlayers != 0) {
        for (int i = 0;; i++) {
            int n;
            if (g_netRace_->first == 0)
                n = 0;
            else
                n = g_netRace_->last - g_netRace_->first;
            if (i >= n)
                break;
            // shortcut: volatile read keeps the original's second load of the vector start
            H6Player* p = (H6Player*)(*(int* volatile*)&g_netRace_->first)[i];
            if (p != local)
                WriteState(p, f);
        }
    }
    g_netRace_->stage->Save(f);
    f->Close();
    delete f;
    return true;
}

// FUNCTION: RALLYTROPHY 0x4047c0
void ReplayFiles::WriteState(H6Player* p, File* f)
{
    // The 0x1d4-byte per-player block, in the order the original fills it.
    struct {
        int size;
        char name[0x20];
        int a, b, c;                   // player +0x20, +0x24, +0x2c
        float d;                       // player +0x1a20
        int block[0x5a];               // player +0x1888
        int tail[10];                  // player +0x1a28
        int e, g, h, i;                // player +0x1a50, +0x1a58, +0x1a14, +0x1a6c
    } rec;
    strcpy(rec.name, (char*)p);
    rec.a = p->unk20;
    rec.b = p->unk24;
    rec.c = p->unk2c;
    memcpy(rec.tail, p->tail, 0x28);
    rec.e = p->unk1a50;
    memcpy(rec.block, p->block, 0x168);
    // 2026-12-14: the member form p->unk1a20 copies with mov; the original loads it with fld (hoisted), only the raw cast does
    // fakematch: 2026-12-24 (iteration 338, replaces an older steered form; the parentheses mean nothing to a reader): the member in parentheses is the fld; the raw cast is gone. Previous lines: commit 4b5812f9.
    rec.d = (p->unk1a20);
    rec.g = p->unk1a58;
    rec.h = p->unk1a14;
    rec.i = p->unk1a6c;
    rec.size = 0x1d4;
    f->Write(&rec, 0x1d4);
    H6Car* car = p->car;
    H6Snapshot* sub = &car->snapshot;
    f->Write(sub, 0x8c);
    if (sub->size[0] != 0)
        f->Write(sub->buffer[0], sub->size[0] << 2);
    if (sub->size[1] != 0)
        f->Write(sub->buffer[1], sub->size[1] * 4);
    if (sub->size[2] != 0)
        f->Write(sub->buffer[2], sub->size[2] * 4);
    int v = car->recorder.count;
    f->Write(&v, 4);
    car->recorder.WriteTo(f);
}

// 2026-12-23 (iteration 322): real std::string, exact. Previous lines: commit 0ef44b3d.
// FUNCTION: RALLYTROPHY 0x404930
// SYMBOL: ?Load@ReplayFiles@@QAEDHPAUReplayRecord@@@Z
char ReplayFiles::Load(int index, ReplayRecord* record)
{
    record->empty = 1;
    std::string s("savegame/replay");
    char num[2];
    FUN_004c1902(index, num, 10);
    s += num;
    s += ".dat";
    if (File::Exists(s.c_str())) {
        File* f = new File(s.c_str(), 0x81);
        int magic1, magic2;
        f->Read(&magic1, 4);
        f->Read(&magic2, 4);
        if (magic1 == 0x198bf3ae && magic2 == 0x20020109)
            f->Read(record, 0x70);
        f->Close();
        delete f;
    }
    return record->empty;
}


// original: FUN_00404ba0
// FUNCTION: RALLYTROPHY 0x404ba0
// SYMBOL: ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z
typedef void Inst_404ba0();

