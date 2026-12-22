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
extern int DAT_0050132c, DAT_00501464, DAT_00501458, DAT_00501468, DAT_0050145c;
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
class ReplayPath {
public:
    ReplayPath(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ReplayPath(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~ReplayPath() { Tidy(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    bool Grow(size_t n, bool trim);    // 0x402980
    void Eos(size_t n);                // 0x402960
    void Append(const char* s, size_t n); // 0x403ba0
    void AppendCall(const char* s) { Append(s, strlen(s)); }
    void AssignGrow(const char* s)     // assign with _Grow and _Eos out of line
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignInline(const char* s)   // assign with _Eos expanded
    {
        size_t n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            len = n, ptr[n] = 0;
        }
    }
    void AppendInline(const char* s)   // append expanded around _Grow and _Eos
    {
        size_t n = strlen(s);
        if (std::string::npos - len <= n)
            std::_Xlen();
        if (0 < n) {
            size_t m = len + n;
            if (Grow(m, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(m);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    size_t len;
    size_t reserve;
};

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
// 2026-12-16 (iteration 247 merge): these three inline helpers stand in for the retired views' accessors (ReplayCar/CarBody); ReplayFiles::Load (NONMATCHING) needs their inline call sites (direct member access: 1117/27 -> 1155/708). Re-examine when Load is worked on; if it goes exact, tag them `// fakematch:`.
static inline Car* PlayerCar(Player* p) { return p->car; }
static inline CarSnapshot* ReplaySnapshot(Car* car) { return &car->snapshot[2]; }
static inline RecPool* Recorder(Car* car) { return &car->recorder; }

// NONMATCHING: RALLYTROPHY 0x403ca0
// 2026-11-16: `double t = rec.r.a2c; car->unk1a20 = (float)t;` gives the original's fld/fstp copy, but the int copies then rotate registers (edx for eax), 22 insns. The mov esi,eax placement (car bound before the Read pushes) is the real blocker; ~65 car-form variants leave it.
// Calling convention (thiscall on the header, bool result), object sizes, constructor arguments, the PathText
// string calls and block order follow the target. Direct singleton field stores before taking the `race` alias
// improve the object comparison (158 differing bytes vs. 589 in the prior form), but the frame remains four
// bytes smaller and the target's shared failure cleanup calls out-of-line _Tidy(true) (here expanded inline).
// Tried 2026-10-30 night: record is {int hdr; CarRecord} (0x1d4 read, ReadSetup gets +4), global store order, cars/decl-order/pragma/early-return variants; still differs: name sits 4 bytes higher (target's cars/new temp is above PathText), fld/fstp float copy, failure-path out-of-line _Tidy(true).
// Tried 2026-10-31 re-pass: hoisting cars/f/race/i/num/magic/has/new-temp locals above PathText, nf/nc temp-var forms, volatile cars: the new-temp slot stays at [esp+0x1c] below name (target [esp+0x2c] above it), all unchanged at 79 diff lines; volatile forms worse (164-205); 9 other diffs (fld/fstp float copy, failure-path _Tidy) untouched; too far (>10 insns) for permute.
// 2026-11-16 round 23: ~35 variants, none better (39 insns/100 bytes). FSet(float&,float) forceinline gives the fld/fstp but reorders loads (51 insns); a PathText twin with ~Tidy(true) matches the failure exit but then the success exit is out of line too (1100 bytes, 44 insns; explicit Free(true) first: 1150); Bal(1) padding, early returns, ok-flag single exit, new-expression if/else forms: no effect or worse.
// 2026-11-16 round 27 (exit study): the failure exit now calls _Tidy(true) out of line and the success exit expands it, as the target
// (39 -> 10 insns, 100 -> 27 bytes, size equal). Needed: two plain `return false` exits (the failure exit textually first), ReplayPath (twin
// with an inline _Tidy), ten discarded Bal() calls before the success cleanup. Left: `mov esi,eax` placement after the Read pushes in the
// car loop and the fld/fstp float copy.
// 2026-11-16 round 27b: ~55 more variants, none better (10 insns). A float temp (`float q = rec.r.a2c; car->unk1a20 = q;`) gives the fld/fstp but shifts register choice (22 insns); car as t/car copy, if/else, hoisted car, const car, casts, Read(&rec.r), rec/car order, reorder.py: `mov esi,eax` stays before the Read pushes.
// 2026-11-16 F10: inline helpers (Pick(car) after Read, SetCar, CopyF/CopyI/CopyD for the a2c and a20 copies): 8 variants, car helpers 10 insns unchanged (compiler still hoists mov esi,eax), CopyF(float&,const float&) stays mov/mov, CopyD(double) gives fld/fstp but 22 insns.
// 2026-11-16 F13: group helpers (PickCar ternary, ReadRec/ReadCar/ReadGroup Read+ReadSetup, CopyRec field copies, PickInto out-param, New0/NewD arms), all 2^3 combinations + ~12 more: 10 insns unchanged, mov esi,eax still hoisted.
// 2026-11-18: real std::string members tried, no gain: RpStd derived local with real ctor/append (1162-1075 bytes at every N 0..20, 744+ differing; real ctor calls assign out of line 0x404ba0 where the target expands Grow/memcpy/Eos); real append(s) via cast twin for the two AppendCall sites (N>=10-11 gives the identical 1117 bytes/27 differing, no change).
// 2026-12-04 (rung 10): the late `mov esi,eax` is a register-choice effect, not a source position: VC6's post-RA scheduler sinks the copy to the call whenever the Read's `lea` does not reuse eax (ReadLight 0x4b16eb shows the same sink). With `float d = rec.r.a2c; car->unk1a20 = d;` plus ONE extra scratch temp at the loop top (probe `DAT_probe = DAT_probe2;` before the ternary, or between `race` and `cars`), every byte except the probe matches: lea ecx/edx, copy sunk, fld/fstp, all later registers. So the original allocated one more scratch register there with no surviving instruction. Not found in ~600 compiles: prelude orders with/without temps (400 random), typed header view with bool/BYTE flags (identical code), `new ReplayCar(i + 1, 0)` (VC6 folds i+1 to 1 in the i==0 arm, identical code), first/human flags, index copies, loop forms (do/while, count+1 bounds, ++i), if/else, chained/out-param/member-inline car forms (also in a mini bench). No 1.00 witness (replay code is new in 1.01). Kept the 27-byte form.
// 2026-12-08 (rung 1, ~60 compiles): LoadRelay-style scoping did not move the car copy: blocks around rec/has/body/g, j/has/body/rec/car hoists, car declared outside the loop, ctor arms as if/else with temps or swapped/negated tests, CarRecord* rp alias, dead locals (hdr, float, car, f, race copies; all eliminated early), `int a`/`float d` copy temps: all stay 44 diff lines (float d) or worse; `mov esi,eax` still hoisted before the Read pushes and lea takes eax.
// 2026-12-08 (rung 1, y2, ~17 compiles): loop-top pointer locals (body/g/gd, race/file/this copies, first flag), void*/placement-new car forms, per-arm temps, i/cars locals, null-checks: all stay 27 (no float d) or 38 (float d); the extra scratch register before the Read lea is still unfound.
// 2026-12-09 (rung 7, types, ~20 compiles): the car is a Player (ReadSetup = Player::FUN_00490fb0(name), 0x1a88 bytes, unk1a20 is the float distance, as in SaveReplay's rec.d); file-local twin already mirrors its members. Tested: File::Read returning int like the real File (rallytrophy.h), ReplayCar with a dtor, ctor args (int)"dummy"/default arg, const CarRecord& alias, ReadSetup(const char*), sizeof rec, `int t` loop temps (the 44d260 idiom), unsigned/short/<= loop forms (size moves 1115-1119, 166+ differing), if/else car, double temp: all identical to the 27-byte form (insdiff 16) or worse (double: 38/48). Real unk_481390.h cannot be included (NetRace/CarBody/TextRenderer redefinitions). No type hypothesis changes eax liveness at the Read lea; lead stays the unfound scratch register.
// 2026-12-08 steering cleanup (merge): the discarded Bal() inline-budget ballast calls removed (dummy statements in a non-exact function, LOOP.md rule; same ruling as 2026-12-06): 1117/27 -> 1177/830 (built/differing). The ballast stood in for inline expansions the original spends here and we lack (NOTES 'VC6 inline budget': spent from the end backwards); finding those real inline sites (hand-expanded STL, inline accessors/ctors) is the lead, and the ballast count is the measure of how many are missing.
// 2026-12-08 (inline sites, iteration 84): the ten Bal() were real inline expansions the original spends: ReadInt(magic1/magic2/has), car->Body(), CloseReplay(f) at both exits, ReplayFile::ReadArray at the three ghost arrays, CarBody::Track()/Log(): 1177/830 -> 1117/27 (back to the ballast result, no dummies). Header field reads must stay raw (HI/HB accessors reorder the loads); indexed Count(k)/Data(k) accessors reload and grow the code.
// 2026-12-08 (rung 1, n2, ~30 compiles): float accessors (`CarRecord::A2c()`, `ReplayCar::SetRate(float)` forceinline) give fld/fstp like `float d` but stay at 38 with the hoisted `mov esi,eax`; accessor `this` temps for a20/a24, struct Rec with R()/All() helpers (size 1122+, 400+ differing), negated ternary (65), rec declared after car, ++i, sz local, race inside the loop: no gain; kept the 27-byte form.
// 2026-12-09 (rung 9): no 1.00 witness exists. The 1.00 exe has no "savegame/replay" or "dummy" string (only savegame/rally, savegame/arcade, replay/demo.ini), so the replay save/load code is new in 1.01 and v100 "none" is correct; no compiles spent, source unchanged.
// 2026-12-13 (iteration 126, rung 3b, ~40 compiles): levers (i)/(j): folded second reads of car/f, car/f as references, race read directly from the global (18-35 insns), rec hoisted before the loop or after race, car/cars declaration order, float d (48), dead scratch locals at the loop top (int/ptr/unsigned/const), (void)d / d reassigned: all stay at 16 insns/27 bytes (or worse); the late `mov esi,eax` and the fld/fstp copy are unchanged. Source unchanged.
// 2026-12-13 (iteration 128, rung 3b, ~55 compiles): lever (l)/(k): int copies of a20/a24/a28/a1c0/a1c4/id/a1cc (every subset, with and without float d) after ReadSetup: 34-50 insns or worse; dead int temps before the Read (i, cars, f, race, this, j, 0x1d4 size, car-as-int) are eliminated, identical 16 insns; copies before the Read of rec fields: 48; volatile stores as barriers on a20/a24/a28/id/a2c dst (with and without float d): 16 (no change) or 46; volatile z temps: 1125 bytes. Source unchanged; mov esi,eax still hoisted, fld/fstp copy still missing.
// 2026-12-13 (iteration 141, rung 3b, ~63 compiles): car forms (void* ternary, switch, Read before new, null-check return, first flag) 16-40 insns; with `float d` (48 baseline) one dead initialised scratch local (int/float/double/ptr of i, 0, f, this, race, cars, &rec, rec fields, car, sizeof) at three positions (before new, before Read, before ReadSetup): none below 48, none below 16 without float d. Source unchanged; the hidden scratch register is still unfound.
// 2026-12-15 (iteration 228, rung 1, ~29 compiles): still 1117/27 (38 with float d). Probe re-measured with float d: the global load/store probe fixes the rest only at the loop top or between race and cars; after f->Read(this, 0x70) 58 insns, after the loop 34, before FileExists / after the File open 62-65, so it is an interference tie at the loop entry, not a temp count. No change (27, or 38 with float d): forceinline CurRace()/CarCount(this) for race/cars (alone and both); ReadRecord/ReadCar helpers (inline and forceinline); a named record struct with an inline ReadFrom(File*); class-level ReplayCar edits: ~ReplayCar() declared (Player's dtor 0x490ee0), ReplayCar(int) with (int)"dummy" (the real Player(int) 0x490b90), inline class operator new/delete; separate j/k block counters. Worse: loop test re-reading otherPlayers + 1 (1119/554), memcpy for the two int blocks (1095/422).
// 2026-12-17 (iteration 251, 2 compiles): 0x1d4 is the Read size of the car record ({int hdr; CarRecord} = sizeof 0x1d4), not a second object: the original diff is the same late `mov esi,eax`. New forms: rec/j declared before car (27, same), if/else arms with `!= 0` first (54). No change.
// 2026-12-22 (iteration 297, ~17 compiles, nothing kept): scratch-register ROTATION finding. With `float d` the loop block's scratch registers are the original's shifted back by one (ours lea eax / lea ecx / mov edx after the Reads, original ecx / edx / eax), and the `mov esi,eax` placement follows: a probe `g1 = g2;` at the loop top fixes the block (one more scratch allocation), the same probe right after the ternary does not. `RaceMode* race = DAT_00501450; race->unk28 = rally; race->unk2c = t2c;` (header or before Read(this)) sinks `mov esi,eax` to the call as in the original, but race then takes edi for the whole loop and the block rotates by two (edx / eax / ecx; 1118 B / 525). No change at 38 (float d): header temps t6e / t2c inlined (78 / 42), race declared after cars, `!i ?`, a p0 copy of the car. Lead stays: one natural scratch value at the loop top / preheader that leaves no instruction.
// SYMBOL: ?Load@ReplayFiles@@QAE_NH@Z
bool ReplayFiles::Load(int index)
{
    ReplayPath name("savegame/replay");
    char num[2];                                      // the target reserves only two bytes for _itoa
    _itoa(index, num, 10);
    name.AppendCall(num);
    name.AppendCall(".dat");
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
            DAT_0050132c = difficulty;
            DAT_00501464 = unk30;
            DAT_00501468 = unk34;
            DAT_00501458 = t6e;
            DAT_0050145c = unk6c;
            int t2c = value;
            DAT_00501450->unk28 = rally;
            DAT_00501450->unk2c = t2c;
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
            RaceMode* race = DAT_00501450;
            int cars = otherPlayers + 1;
            for (int i = 0; i < cars; i++) {
                // Player(int) 0x490b90 ignores its argument; the original passes the string "dummy" (SaveGame passes an ini path, src/unk_44d260.cpp).
                Player* car = i == 0 ? new Player(1, 0) : new Player((int)"dummy");
                struct { int hdr; CarRecord r; } rec;
                int j;
                f->Read(&rec, 0x1d4);
                car->SetName(rec.r.name);
                car->unk20 = rec.r.a20;
                car->unk1a20 = rec.r.a2c;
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
                CarSnapshot* g = ReplaySnapshot(body);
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
                    Recorder(body)->ReadFrom(f);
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
extern H6Race* DAT_00501450_;
extern int DAT_0050132c, DAT_00501454, DAT_00501458, DAT_0050145c, DAT_00501464, DAT_00501468;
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

// FUNCTION: RALLYTROPHY 0x404100
// Exact only because this file also holds the TU's earlier functions: VC6 clones the epilogue at the dec-refcount
// arm of the
// inlined string dtor in the first function emitted of a TU, so do not split this into a file of its own.
// History: analysis/history/unk_403270.md
bool ReplayFiles::SaveReplay(int index, const char* label)
{
    H6Player* player = DAT_00501450_->player;
    if (player == 0)
        return false;
    char num[2];
    H6Str s("savegame/replay");
    FUN_004c1902(index, num, 10);
    s.AppendC(num);
    s.AppendC(".dat");
    return Write(s.c_str(), label);
}

// FUNCTION: RALLYTROPHY 0x4042c0
bool ReplayFiles::SaveChamp(void)
{
    H6Race* race = DAT_00501450_;
    H6Player* pl = DAT_00501450_->player;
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
    H6Player* player = DAT_00501450_->player;
    if (player == 0)
        return false;
    File* f = new File(filename, 0x82);
    int magic = 0x198bf3ae;
    f->Write(&magic, 4);
    magic = 0x20020109;
    f->Write(&magic, 4);
    memset(this, 0, 0x70);
    strcpy(this->label, label);
    rally = DAT_00501450_->unk28;
    value = DAT_00501450_->unk2c;
    difficulty = DAT_0050132c;
    unk30 = DAT_00501464;
    unk34 = DAT_00501468;
    unk6c = DAT_0050145c != 0;
    GetSystemTime(&date);
    strcpy(driver, DAT_00501450_->player->name);
    carClass = player->unk2c;
    if (DAT_00501454 != 0)
        unk6d = 1;
    if (DAT_00501458 != 0)
        unk6e = 1;
    empty = 0;
    if (unk6d != 0 || unk6e != 0) {
        int n;
        if (DAT_00501450_->first == 0)
            n = 0;
        else
            n = DAT_00501450_->last - DAT_00501450_->first;
        otherPlayers = n - 1;
    }
    f->Write(this, 0x70);
    H6Player* local = DAT_00501450_->player;
    WriteState(local, f);
    if (otherPlayers != 0) {
        for (int i = 0;; i++) {
            int n;
            if (DAT_00501450_->first == 0)
                n = 0;
            else
                n = DAT_00501450_->last - DAT_00501450_->first;
            if (i >= n)
                break;
            // shortcut: volatile read keeps the original's second load of the vector start
            H6Player* p = (H6Player*)(*(int* volatile*)&DAT_00501450_->first)[i];
            if (p != local)
                WriteState(p, f);
        }
    }
    DAT_00501450_->stage->Save(f);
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
    rec.d = H6AT(float, p, 0x1a20);  // fakematch: raw cast is what makes VC6 emit the original fld (member form gives mov); 2026-12-15 *(float*)&p->unk1a20 also loses the match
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

// FUNCTION: RALLYTROPHY 0x404930
// SYMBOL: ?Load@ReplayFiles@@QAEDHPAUReplayRecord@@@Z
char ReplayFiles::Load(int index, ReplayRecord* record)
{
    record->empty = 1;
    H6Str s("savegame/replay", 'C');
    char num[2];
    FUN_004c1902(index, num, 10);
    s.AppendD(num);
    s.AppendD(".dat");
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

