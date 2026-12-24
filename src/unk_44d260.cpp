// Save-game file code (0x44d260-0x44ea5f). Map: analysis/range-44b930.md section 2; classes in include/unk_44d260.h.
// Work groups: FB-1 (SaveSlot, GetSlotInfo, FillHeader, module end: prefix FB1_), FB-2 (LoadSlot), FB-3 (LoadRelay,
// SaveRelay, SaveStats).
#include "nullstr.h"
#include <string>
// 2026-12-14 (iteration 180) fakematch: declaration-count tie. unk_41b9e0.h forward-declares MeshList (LoadConfig 0x411600 needs that with the single Texture layout); LoadSlot 0x44d6a0 needs the complete class, as it had before.
// 2026-12-14 (iteration 181): with one RenderDevice layout unk_41b9e0.h includes mesh_list.h itself (LoadConfig exact again), so the tagged include here is gone.
#include "unk_45e480.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_44ea60.h"
#include "unk_44d260.h"

extern void (__stdcall *DAT_0059b2f8)(SYSTEMTIME*); // GetLocalTime
#include <string.h>
#include <stdlib.h>
#include <vector>
#include "unk_46bb90.h"

// ---- Group FB-1 ----
// The path string as the original builds it: constructor calls the out-of-line _Tidy (0x402700), the destructor is
// std::string::_Tidy(true) expanded inline (the first site in a function may call it instead), and assign/append
// sites are pinned: out of line (0x404ba0/0x403ba0) or expanded around _Grow (0x402980) and _Eos (0x402960).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class FB1_Path {
public:
    FB1_Path(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    ~FB1_Path() { Free(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);                             // 0x402700
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AppendD(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            std::_Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

// ---- Group FB-2: LoadSlot ----
extern int g_playerCount;               // player count of the loaded slot [0x501334]
extern int DAT_00501460;
extern char g_playerNames[][30];        // player names of the loaded slot [0x501338]
extern int g_playerIcons[];             // player ids of the loaded slot [0x5013ec]

// The VC6 std::string layout with the original's inline-expansion choices: _Tidy, assign(const char*, n) (0x404ba0)
// and append (0x403ba0) are separate functions.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class FB2_Path {
public:
    FB2_Path(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~FB2_Path()
    {
        if (ptr == 0) {
        } else if (Rc() == 0 || Rc() == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Rc();
        }
        ptr = 0, len = 0, reserve = 0;
    }
    unsigned char& Rc() { return ((unsigned char*)ptr)[-1]; }
    void Tidy(bool built);             // 0x402700
    void Assign(const char* s, unsigned int n); // 0x404ba0
    void Append(const char* s, unsigned int n); // 0x403ba0
    void Add(const char* s) { Append(s, strlen(s)); }
    void Set(const char* s) { Assign(s, strlen(s)); }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

static inline int Bal(int a) { return a + 1; }  // discarded calls: inline-budget ballast (see LoadSlot)

// Twin of FB2_Path used only by SaveGame::LoadSlot.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class FB2_LoadPath {
public:
    FB2_LoadPath(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~FB2_LoadPath() { Tidy(true); }
    unsigned char& Rc() { return ((unsigned char*)ptr)[-1]; }
    void Tidy(bool built)              // 0x402700 (std::string::_Tidy), inline-defined so exits can call it or expand it
    {
        if (!built || ptr == 0) {
        } else if (Rc() == 0 || Rc() == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Rc();
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Assign(const char* s, unsigned int n); // 0x404ba0
    void Append(const char* s, unsigned int n); // 0x403ba0
    void Add(const char* s) { Append(s, strlen(s)); }
    void Set(const char* s) { Assign(s, strlen(s)); }
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

// One 0x74-byte player record of a slot file (written by SaveSlot, read by LoadSlot); the tail mirrors Player+0x1a50.
struct SlotPlayerRecord {
    int size;                          // 0x00: 0x74
    char name[0x20];                   // 0x04
    int id;                            // 0x24: Player::unk20
    int unk28;                         // 0x28: Player::unk24
    int flags;                         // 0x2c: Player::unk2c (bit 0 = LoadSlot's single-player test)
    int results[10];                   // 0x30: stage results (Player+0x1a28)
    int resultCount;                   // 0x58: entries used in results (Player::unk1a50)
    int unk5c;                         // 0x5c: Player::unk1a54
    int place;                         // 0x60: Player::unk1a5c
    int rank;                          // 0x64: Player::unk1a60 (championship rank)
    int startSlot;                     // 0x68
    int unk6c;                         // 0x6c: Player::unk1a68
    int unk70;                         // 0x70: Player::unk1a64
};
typedef char SlotPlayerRecord_size[(sizeof(SlotPlayerRecord) == 0x74) ? 1 : -1];

// ---- Group FB-3: LoadRelay, SaveRelay, SaveStats ----
extern int DAT_00501460;
extern int g_damageEnabled;  // 0x50145c
extern int g_playerCount;  // 0x501334
extern int g_playerIcons[];             // one dword per player [0x5013ec]
extern DWORD g_relayCipherKey[];           // cipher key of relay.sav [0x4fa2e4]

// The file cipher (empty class; 0x4010f0 / 0x401180).
class FB3_Cipher {
public:
    FB3_Cipher() {}
    ~FB3_Cipher() {}
    void Encrypt(DWORD* data, DWORD* key, int count);   // 0x4010f0
    void Decrypt(DWORD* data, DWORD* key, int count);   // 0x401180
};

// The career body at SlotStore+0x6c as the relay code sees it.
struct FB3_Body {
    char name[0x1e];                   // 0x6c
    BYTE kind;                         // 0x8a
    BYTE flags;                        // 0x8b
    BYTE unk8c;                        // 0x8c
    BYTE rally;                        // 0x8d
    BYTE stage;                        // 0x8e
    BYTE done;                         // 0x8f
    BYTE level;                        // 0x90
};
struct FB3_Save {
    BYTE header[0x6c];
    FB3_Body body;
};
// Career arrays addressed from the object start: per-step times at +0x58d, 0x28-byte split blocks from +0x69.
struct FB3_Splits {
    BYTE v[0x28];
};
#pragma pack(push, 1)              // the float array starts at an unaligned +0x58d
struct FB3_Career {
    BYTE unk0[0x69];
    FB3_Splits splits[1];              // 0x69: indexed by step
    BYTE unk91[0x58d - 0x91];
    float stageTime[1];                // 0x58d: indexed by step
};
#pragma pack(pop)
#define FB3_BODY(self) (&((FB3_Save*)(self))->body)

enum { FB3_BODY_SIZE = 0x5a5 };         // bytes of the career body stored in relay.sav

// A per-player stage result block (10 dwords at Player+0x1a28).
struct FB3_Stats {
    int v[10];
};

// original: FUN_0044d260
// FUNCTION: RALLYTROPHY 0x44d260
// The itoa buffer is `char buf[2]` at function scope (original slot map); per-branch `RaceMode* race` locals.
// History: analysis/history/unk_44d260.md
void SaveGame::SaveSlot(int slot)
{
    FillHeader();
    File* file;
    FB1_Path path;
    SlotPlayerRecord rec;
    if (g_arcadeMode) {
        path.AssignCall("savegame/arcade", strlen("savegame/arcade"));
    } else {
        path.AssignCall("savegame/rally", strlen("savegame/rally"));
    }
    char buf[2]; // one digit and the terminator: slots are 0..9
    itoa(slot, buf, 10);
    path.AppendCall(buf, strlen(buf));
    path.AppendCall(".SAV", strlen(".SAV"));
    file = new File(path.c_str(), 0x82);
    int magic = 0x8195;
    file->Write(&magic, 4);
    magic = 0x20011010;
    file->Write(&magic, 4);
    file->Write(this, 0x6c);
    rec.size = 0x74;
    if (g_arcadeMode) {
        RaceMode* race = g_netRace;
        for (int i = 0; i < (int)race->m_players.size(); i++) {
            Player* p = race->m_players[i];
            strcpy(rec.name, p->name);
            rec.id = p->unk20;
            rec.unk28 = p->unk24;
            rec.flags = p->carModel;
            for (int j = 0; j < 10; j++) {
                rec.results[j] = p->results[j];
            }
            rec.resultCount = p->resultCount;
            rec.unk5c = p->unk1a54;
            rec.place = p->place;
            rec.rank = p->rank;
            rec.startSlot = p->startSlot;
            rec.unk6c = p->unk1a68;
            rec.unk70 = p->unk1a64;
            file->Write(&rec, 0x74);
        }
    } else {
        RaceMode* race = g_netRace;
        for (int i = 0; i < (int)race->m_players.size(); i++) {
            Player* p = race->m_players[i];
            strcpy(rec.name, p->name);
            rec.id = p->unk20;
            rec.unk28 = p->unk24;
            rec.flags = p->carModel;
            for (int j = 0; j < 10; j++) {
                rec.results[j] = p->results[j];
            }
            rec.resultCount = p->resultCount;
            rec.unk5c = p->unk1a54;
            rec.place = p->place;
            rec.rank = p->rank;
            rec.startSlot = p->startSlot;
            rec.unk6c = p->unk1a68;
            rec.unk70 = p->unk1a64;
            file->Write(&rec, 0x74);
            if (p->local) {
                CarSnapshot* stats = &p->car->snapshot[2];
                file->Write(stats, 0x8c);
                if (stats->size[0]) {
                    file->Write(stats->buffer[0], stats->size[0] * 4);
                }
                if (stats->size[1]) {
                    file->Write(stats->buffer[1], stats->size[1] * 4);
                }
                if (stats->size[2]) {
                    file->Write(stats->buffer[2], stats->size[2] * 4);
                }
            }
        }
    }
    file->Close();
    delete file;
}

// original: FUN_0044d6a0
// FUNCTION: RALLYTROPHY 0x44d6a0
// The path destructor is _Tidy(true): the failure exit (the `fail:` label sits inside the third header check, i.e. textually
// before the success exit) calls it out of line and the success exit expands it. VC6 spends its inline budget per call site, last site
// first: the 30 empty Bal() calls before the final cleanup use up the budget that the early failure exit and the
// constructor's _Tidy(false) would otherwise expand with. FB2_LoadPath is a twin of FB2_Path that only this function uses: a
// _Tidy that the TU already compiled elsewhere is known not to throw and loses the `mov state, -1` before the call
// (study/FINDINGS.md).
int SaveGame::LoadSlot(int slot)
{
    int magic1, magic2;
    SlotPlayerRecord rec;
    FB2_LoadPath path;
    if (g_arcadeMode) {
        path.Set("savegame/arcade");
    } else {
        path.Set("savegame/rally");
    }
    char number[2]; // as in SaveSlot (0x44d260)
    itoa(slot, number, 10);
    path.Add(number);
    path.Add(".SAV");
    File* file;
    if (!File::Exists(path.c_str())) goto fail;
    file = new File(path.c_str(), 0x81);
    file->Read(&magic1, 4);
    if (magic1 != 0x8195) goto fail;
    file->Read(&magic2, 4);
    if (magic2 != 0x20011010) {
fail:
        return 0;
    }
    file->Read(this, 0x6c);
    g_difficulty = pad2c;
    int n = kind;
    g_playerCount = n;
    DAT_00501460 = 0;
    if (g_arcadeMode) {
        RaceMode* race = g_netRace;
        int vl = value;
        int ix = index;
        race->unk28 = ix;
        race->unk2c = vl;
        rec.size = 0x74;
        for (int i = 0; i < n; i++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(i + 1, 0);
            p->SetName(rec.name);
            p->unk20 = rec.id;
            strcpy(g_playerNames[i], rec.name);
            g_playerIcons[i] = rec.id;
            p->unk24 = rec.unk28;
            p->carModel = rec.flags;
            for (int k = 0; k < 10; k++) {
                int t = rec.results[k];
                p->results[k] = t;
            }
            p->resultCount = rec.resultCount;
            p->unk1a54 = rec.unk5c;
            p->place = rec.place;
            p->rank = rec.rank;
            p->startSlot = rec.startSlot;
            p->unk1a68 = rec.unk6c;
            p->unk1a64 = rec.unk70;
            race->AddPlayer(p);
        }
        for (int j = remaining; j > 0; j--) {
            file->Read(&rec, 0x74);
            Player* p = new Player((int)"data/AI/ai1.ini");
            p->SetName(rec.name);
            p->unk20 = rec.id;
            p->unk24 = rec.unk28;
            p->carModel = rec.flags;
            for (int k = 0; k < 10; k++) {
                int t = rec.results[k];
                p->results[k] = t;
            }
            p->resultCount = rec.resultCount;
            p->unk1a54 = rec.unk5c;
            p->place = rec.place;
            p->rank = rec.rank;
            p->startSlot = rec.startSlot;
            p->unk1a68 = rec.unk6c;
            p->unk1a64 = rec.unk70;
            p->CreateCar();
            race->AddPlayer(p);
        }
    } else {
        RaceMode* race = g_netRace;
        int vl = value;
        int ix = index;
        race->unk28 = ix;
        race->unk2c = vl;
        rec.size = 0x74;
        for (int i = 0; i < n; i++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(i + 1, 0);
            p->SetName(rec.name);
            p->unk20 = rec.id;
            strcpy(g_playerNames[i], rec.name);
            g_playerIcons[i] = rec.id;
            p->unk24 = rec.unk28;
            p->carModel = rec.flags;
            if (n == 1 && !(rec.flags & 1)) {
                DAT_00501460 = 1;
            }
            for (int k = 0; k < 10; k++) {
                int t = rec.results[k];
                p->results[k] = t;
            }
            p->resultCount = rec.resultCount;
            p->unk1a54 = rec.unk5c;
            p->place = rec.place;
            p->rank = rec.rank;
            p->startSlot = rec.startSlot;
            p->unk1a68 = rec.unk6c;
            p->unk1a64 = rec.unk70;
            p->CreateCar();
            race->AddPlayer(p);
            Car* car = p->car;
            CarSnapshot* s = &car->snapshot[2];
            s->Clear();
            file->Read(s, 0x8c);
            if (s->size[0]) {
                s->buffer[0] = (float*)operator new(s->size[0] * 4); // 2026-12-15 (iteration 237): float buffer (was `(BYTE*)`)
                file->Read(s->buffer[0], s->size[0] * 4);
            }
            if (s->size[1]) {
                s->buffer[1] = (float*)operator new(s->size[1] * 4); // 2026-12-15 (iteration 237): float buffer (was `(BYTE*)`)
                file->Read(s->buffer[1], s->size[1] * 4);
            }
            if (s->size[2]) {
                s->buffer[2] = (float*)operator new(s->size[2] * 4); // 2026-12-15 (iteration 237): float buffer (was `(BYTE*)`)
                file->Read(s->buffer[2], s->size[2] * 4);
            }
            car->RestoreSnapshot(2);
        }
        for (int j = 0; j < remaining; j++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(PLAYER_AI, j + 1);
            p->SetName(rec.name);
            p->unk20 = rec.id;
            p->unk24 = rec.unk28;
            p->carModel = rec.flags;
            for (int k = 0; k < 10; k++) {
                int t = rec.results[k];
                p->results[k] = t;
            }
            p->resultCount = rec.resultCount;
            p->unk1a54 = rec.unk5c;
            p->place = rec.place;
            p->rank = rec.rank;
            p->startSlot = rec.startSlot;
            p->unk1a68 = rec.unk6c;
            p->unk1a64 = rec.unk70;
            race->AddPlayer(p);
        }
    }
    Bal(0); Bal(1); Bal(2); Bal(3); Bal(4); Bal(5); Bal(6); Bal(7); Bal(8); Bal(9);
    Bal(10); Bal(11); Bal(12); Bal(13); Bal(14); Bal(15); Bal(16); Bal(17); Bal(18); Bal(19);
    Bal(20); Bal(21); Bal(22); Bal(23); Bal(24); Bal(25); Bal(26); Bal(27); Bal(28); Bal(29);
    FUN_0048e660();
    file->Close();
    delete file;
    return 1;
}

// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers, included
// after SaveGame::LoadSlot 0x44d6a0 (whose register tie follows the symbol count before it; the first Game member read is below).
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_4303e0.h"

// FUNCTION: RALLYTROPHY 0x44deb0
// The target deletes the file (dtor 0x4a4d90 + operator delete, no Close call) on bad headers; it Closes only on success.
// Scope decides the stack layout: the size/read/close/delete/decrypt steps and the cipher share one block, and the
// stats temp `tmp` is declared in the else block, so the stage==1 loop temp reuses the cipher's slot (NOTES.md, iteration 67).
// History: analysis/history/unk_44d260.md
int SaveGame::LoadRelay()
{
    g_relayRace = 0;
    if (!File::Exists("savegame/relay.sav")) {
        return false;
    }
    File* file = new File("savegame/relay.sav", 0x81);
    int magic0;
    int magic1;
    file->Read(&magic0, 4);
    if (magic0 != 0x63777472) {
        delete file;
        return false;
    }
    file->Read(&magic1, 4);
    if (magic1 != 0x20020109) {
        delete file;
        return false;
    }
    BYTE* buffer;
    {
        int size = file->GetSize() - 8;
        buffer = new BYTE[size];
        file->Read(buffer, size);
        file->Close();
        delete file;
        FB3_Cipher cipher;
        cipher.Decrypt((DWORD*)buffer, g_relayCipherKey, size >> 2);
    }
    FB3_Save* save = (FB3_Save*)this;
    memcpy(&save->body, buffer, FB3_BODY_SIZE);
    BYTE* in = buffer + FB3_BODY_SIZE;
    if (save->body.done) {
        delete[] buffer;
        return false;
    }
    g_gameMode = 1;
    g_difficulty = save->body.level;
    int rally = save->body.rally;
    int stage = save->body.stage;
    // 2026-12-15 (iteration 241): was `if (((StageTable*)DAT_0056b0c8->stageTable)->FUN_00443620(rally) < stage) {` (GameView view).
    if (g_game->trackSelect.GetStageCount(rally) < stage) {
        delete[] buffer;
        return false;
    }
    RaceMode* race = g_netRace;
    race->unk28 = rally;
    race->unk2c = stage;
    Player* player = new Player(1, 0);
    player->SetName(save->body.name);
    int kind = save->body.kind;
    strcpy(g_playerNames[0], save->body.name);
    player->unk20 = kind;
    g_playerIcons[0] = kind;
    int u8 = save->body.unk8c;
    player->unk24 = u8;
    player->carModel = save->body.flags & 0xff;
    player->CreateCar();
    race->AddPlayer(player);
    if (!(save->body.flags & 1)) {
        DAT_00501460 = 1;
    }
    if (save->body.stage == 1) {
        for (int i = 0; i < 0x13; i++) {
            race->AddPlayer(new Player(PLAYER_AI, i + 1));
        }
    } else {
        FB3_Stats tmp;
        Car* car = player->car;
        CarSnapshot* s = &car->snapshot[2];
        s->Clear();
        CarSnapshot* saved = (CarSnapshot*)in;
        *s = *saved;
        in = (BYTE*)(saved + 1);
        if (s->size[0]) {
            s->buffer[0] = new float[s->size[0]]; // 2026-12-15 (iteration 237): was `new BYTE[s->size[0] * 4]`
            memcpy(s->buffer[0], in, s->size[0] * 4);
            in += s->size[0] * 4;
        }
        if (s->size[1]) {
            s->buffer[1] = new float[s->size[1]]; // 2026-12-15 (iteration 237): was `new BYTE[s->size[1] * 4]`
            memcpy(s->buffer[1], in, s->size[1] * 4);
            in += s->size[1] * 4;
        }
        if (s->size[2]) {
            s->buffer[2] = new float[s->size[2]]; // 2026-12-15 (iteration 237): was `new BYTE[s->size[2] * 4]`
            memcpy(s->buffer[2], in, s->size[2] * 4);
            in += s->size[2] * 4;
        }
        car->RestoreSnapshot(2);
        memcpy(&tmp, in, sizeof(FB3_Stats));
        in += sizeof(FB3_Stats);
        for (int k = 0; k < 10; k++) { int t = tmp.v[k]; player->results[k] = t; } // the temp keeps VC6 from turning the loop into rep movs
        int used = save->body.stage - 1;
        player->resultCount = used;
        for (int i = 0; i < 0x13; i++) {
            Player* ai = new Player(PLAYER_AI, i + 1);
            memcpy(&tmp, in, sizeof(FB3_Stats));
            in += sizeof(FB3_Stats);
            memcpy(ai->results, &tmp, sizeof(FB3_Stats));
            ai->resultCount = used;
            race->AddPlayer(ai);
        }
    }
    delete[] buffer;
    g_damageEnabled = 1;
    g_arcadeMode = 0;
    g_networkGame = 0;
    g_difficulty = save->body.level;
    DAT_00501460 = 0;
    g_lapCount = 1;
    g_gameMode = 1;
    g_playerCount = 1;
    g_relayRace = 1;
    return true;
}


// FUNCTION: RALLYTROPHY 0x44e3e0
// ONE function-scope `FB3_Stats tmp` filled by an element loop through a `Player* p` local, written with memcpy.
// The three size blocks read `snap->size[k]` uniformly (no n0 local); `out` is taken after the header memcpy.
// History: analysis/history/unk_44d260.md
void SaveGame::SaveRelay(int level, bool advance)
{
    FB3_Stats tmp;
    int magic0 = 0x63777472;
    int magic1 = 0x20020109;
    RaceMode* race = g_netRace;
    Car* car = race->m_localPlayer->car;
    int slot = 1;
    if (advance) {
        slot = 2;
    }
    // fakematch: the snapshot offset in dwords as its own statement (the original computes slot * 35 before the
    // stage store and adds the base after it; `&car->snapshot[slot]` gives other registers)
    int words = slot * (sizeof(CarSnapshot) / sizeof(int));
    CarSnapshot* snap = (CarSnapshot*)((int*)car->snapshot + words);
    FB3_BODY(this)->stage = level;
    if (!advance) {
        FB3_BODY(this)->done = advance;
    } else {
        FB3_BODY(this)->done++;
    }
    File* file = new File("savegame/relay.sav", 0x82);
    int size = (snap->size[0] + snap->size[1] + snap->size[2]) * 4 + 0x631;
    size = (size + race->m_players.size() * sizeof(FB3_Stats) + 3) & ~3;
    file->Write(&magic0, 4);
    file->Write(&magic1, 4);
    BYTE* buffer = new BYTE[size];
    memcpy(buffer, FB3_BODY(this), FB3_BODY_SIZE);
    BYTE* out = buffer + FB3_BODY_SIZE;
    memcpy(out, snap, sizeof(CarSnapshot));
    out += sizeof(CarSnapshot);
    if (snap->size[0]) {
        int bytes = snap->size[0] * 4;
        memcpy(out, snap->buffer[0], bytes);
        out += bytes;
    }
    if (snap->size[1]) {
        int bytes = snap->size[1] * 4;
        memcpy(out, snap->buffer[1], bytes);
        out += bytes;
    }
    if (snap->size[2]) {
        int bytes = snap->size[2] * 4;
        memcpy(out, snap->buffer[2], bytes);
        out += bytes;
    }
    for (int i = 0; i < (int)race->m_players.size(); i++) {
        Player* p = race->m_players[i];
        for (int k = 0; k < 10; k++) tmp.v[k] = p->results[k];
        memcpy(out, &tmp, sizeof(FB3_Stats));
        out += sizeof(FB3_Stats);
    }
    FB3_Cipher cipher;
    cipher.Encrypt((DWORD*)buffer, g_relayCipherKey, size >> 2);
    file->Write(buffer, size);
    delete[] buffer;
    file->Close();
    delete file;
}

inline float FB3_PassFloat(float v) { return v; }

// FUNCTION: RALLYTROPHY 0x44e650
void SaveGame::SaveStats()
{
    RaceMode* race = g_netRace;
    int stage = race->unk28;
    Player* player = race->m_localPlayer;
    int step = race->unk2c;
    int index = stage * 6 - 6;
    if (stage > 1) {
        index += 2;
    }
    step += index;
    FB3_Career* career = (FB3_Career*)this;
    career->stageTime[step] = FB3_PassFloat(player->unk1a20);
    memcpy(&career->splits[step], &player->splitTimes[1], sizeof(FB3_Splits));
}

// original: FUN_0044e6a0 (never reads this)
// FUNCTION: RALLYTROPHY 0x44e6a0
void SaveGame::GetSlotInfo(int index, SlotRecord* record)
{
    FB1_Path path;
    if (g_arcadeMode) {
        path.AssignB("savegame/arcade");
    } else {
        path.AssignB("savegame/rally");
    }
    char buf[2];
    itoa(index, buf, 10);
    path.AppendD(buf);
    path.AppendD(".SAV");
    if (!File::Exists(path.c_str())) {
        record->kind = 0;
        return;
    }
    File* file = new File(path.c_str(), 0x81);
    int magic1;
    file->Read(&magic1, 4);
    int magic2;
    file->Read(&magic2, 4);
    file->Read(record, 0x6c);
    file->Close();
    delete file;
}

// The game object's career position (Game+0xd40, +0xd44).
struct FB1_GameView {
    BYTE unk0[0xd40];
    int position[2];                   // 0xd40: index, value (read as a pair)
};
#define FB1_GAME ((FB1_GameView*)g_game)

// std::vector::size() as the original expands it inline (null begin -> 0).
inline int FB1_Count(const PlayerVector& v) { return v.begin() == 0 ? 0 : (int)(v.end() - v.begin()); }

// original: FUN_0044e960
// FUNCTION: RALLYTROPHY 0x44e960
// Read the two career counters through one int* (position[0], position[1]): that keeps the game pointer in esi.
// History: analysis/history/unk_44d260.md
void SaveGame::FillHeader()
{
    RaceMode* race = g_netRace;
    int* position = FB1_GAME->position;
    kind = FB1_Count(race->m_localPlayers);
    index = position[0] + 1;
    value = position[1] + 1;
    pad2c = g_difficulty;
    Player* local = race->m_localPlayer;
    count1 = local->place;
    count2 = local->rank;
    strcpy(text, local->name);
    remaining = FB1_Count(race->m_players) - FB1_Count(race->m_localPlayers);
    DAT_0059b2f8(&when);
}

// FUNCTION: RALLYTROPHY 0x44ea30
// SYMBOL: _$E23
typedef void Generated_44ea30();

// FUNCTION: RALLYTROPHY 0x44ea50
// SYMBOL: _$E22
typedef void Generated_44ea50();
