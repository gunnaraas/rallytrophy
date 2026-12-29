// Save-game file code (0x44d260-0x44ea5f). Map: analysis/range-44b930.md section 2; classes in include/save_game.h.
#include <string>
#include "car.h"
#include "race.h"
#include "rallytrophy.h"
#include "menu_screen.h"
#include "slot_menu.h"
#include "save_game.h"

#include <string.h>
#include <stdlib.h>
#include <vector>
#include "car_snapshot.h"
#include "debug_log.h"


// One 0x74-byte player record of a slot file (written by SaveSlot, read by LoadSlot); the tail mirrors Player::resultCount and the members after it.
struct SlotPlayerRecord {
    int size;                          // 0x00: 0x74
    char name[0x20];                   // 0x04
    int nationality;                   // 0x24: Player::nationality
    int automaticGears;                // 0x28: Player::automaticGears
    int carModel;                      // 0x2c: Player::carModel (an even number is a car of an FTC race)
    int results[10];                   // 0x30: Player::results (stage results)
    int resultCount;                   // 0x58: Player::resultCount (entries used in results)
    int points;                        // 0x5c: Player::points
    int place;                         // 0x60: Player::place
    int rank;                          // 0x64: Player::rank (championship rank)
    int startSlot;                     // 0x68
    int savedPoints;                   // 0x6c: Player::savedPoints
    int savedRank;                     // 0x70: Player::savedRank
};
#ifdef RT_LAYOUT_CHECKS
typedef char SlotPlayerRecord_size[(sizeof(SlotPlayerRecord) == 0x74) ? 1 : -1];
#endif

DWORD g_relayCipherKey[4] = {0x87fa658f, 0xae89b2c4, 0x7ab568e1, 0x1871a5a};           // cipher key of relay.sav [0x4fa2e4]

// The file cipher (empty class; 0x4010f0 / 0x401180).
#include "file_cipher.h"
#include "game_options.h"

// One player's stage results in the relay save (written by SaveRelay, read by LoadRelay).
struct RelayResults {
    int times[10];
};

SaveGame::SaveGame() {}
SaveGame::~SaveGame() {}

// FUNCTION: RALLYTROPHY 0x44d260
// The itoa buffer is `char buf[2]` at function scope (original slot map); per-branch `RaceMode* race` locals.
// History: analysis/history/save_game.md
void SaveGame::SaveSlot(int slot)
{
    FillHeader();
    File* file;
    std::string path;
    SlotPlayerRecord rec;
    if (g_race.arcadeMode) {
        path = "savegame/arcade";
    } else {
        path = "savegame/rally";
    }
    char buf[2]; // one digit and the terminator: slots are 0..9
    itoa(slot, buf, 10);
    path += buf;
    path += ".SAV";
    file = new File(path.c_str(), 0x82);
    int magic = 0x8195;
    file->Write(&magic, 4);
    magic = 0x20011010;
    file->Write(&magic, 4);
    file->Write(this, 0x6c);
    rec.size = 0x74;
    if (g_race.arcadeMode) {
        RaceMode* race = g_race.netRace;
        for (int i = 0; i < (int)race->m_players.size(); i++) {
            Player* p = race->m_players[i];
            strcpy(rec.name, p->GetName());
            rec.nationality = p->GetNationality();
            rec.automaticGears = p->GetAutomaticGears();
            rec.carModel = p->GetCarModel();
            for (int j = 0; j < 10; j++) {
                rec.results[j] = p->GetResult(j);
            }
            rec.resultCount = p->GetResultCount();
            rec.points = p->GetPoints();
            rec.place = p->GetPlace();
            rec.rank = p->GetRank();
            rec.startSlot = p->GetStartSlot();
            rec.savedPoints = p->GetSavedPoints();
            rec.savedRank = p->GetSavedRank();
            file->Write(&rec, 0x74);
        }
    } else {
        RaceMode* race = g_race.netRace;
        for (int i = 0; i < (int)race->m_players.size(); i++) {
            Player* p = race->m_players[i];
            strcpy(rec.name, p->GetName());
            rec.nationality = p->GetNationality();
            rec.automaticGears = p->GetAutomaticGears();
            rec.carModel = p->GetCarModel();
            for (int j = 0; j < 10; j++) {
                rec.results[j] = p->GetResult(j);
            }
            rec.resultCount = p->GetResultCount();
            rec.points = p->GetPoints();
            rec.place = p->GetPlace();
            rec.rank = p->GetRank();
            rec.startSlot = p->GetStartSlot();
            rec.savedPoints = p->GetSavedPoints();
            rec.savedRank = p->GetSavedRank();
            file->Write(&rec, 0x74);
            if (p->local) {
                CarSnapshot* stats = p->car->GetSnapshot(2);
                file->Write(stats, 0x8c);
                if (stats->floatCount[0]) {
                    file->Write(stats->buffer[0], stats->floatCount[0] * 4);
                }
                if (stats->floatCount[1]) {
                    file->Write(stats->buffer[1], stats->floatCount[1] * 4);
                }
                if (stats->floatCount[2]) {
                    file->Write(stats->buffer[2], stats->floatCount[2] * 4);
                }
            }
        }
    }
    file->Close();
    delete file;
}

// FUNCTION: RALLYTROPHY 0x44d6a0
// Inline budget: the path destructor stays a call at the failure exit and is expanded at the success exit, and the second path assignment is
// expanded. That needs the setters of Player and RaceMode, and Player::GetCar called at both places where the car is used.
int SaveGame::LoadSlot(int slot)
{
    int magic1, magic2;
    SlotPlayerRecord rec;
    std::string path;
    if (g_race.arcadeMode) {
        path = "savegame/arcade";
    } else {
        path = "savegame/rally";
    }
    char number[2]; // as in SaveSlot (0x44d260)
    itoa(slot, number, 10);
    path += number;
    path += ".SAV";
    File* file;
    if (!File::Exists(path.c_str())) {
        DEBUG_LOG("savefile not found!");
        return 0;
    }
    file = new File(path.c_str(), 0x81);
    file->Read(&magic1, 4);
    if (magic1 != 0x8195) return 0;
    file->Read(&magic2, 4);
    if (magic2 != 0x20011010) return 0;
    file->Read(this, 0x6c);
    g_options.difficulty = difficulty;
    int n = playerCount;
    g_options.playerCount = n;
    g_race.ftcRace = 0;
    if (g_race.arcadeMode) {
        RaceMode* race = g_race.netRace;
        race->SetStage(rally, stage);
        rec.size = 0x74;
        for (int i = 0; i < n; i++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(i + 1, 0);
            p->SetName(rec.name);
            p->SetNationality(rec.nationality);
            strcpy(g_options.playerNames[i], rec.name);
            g_options.playerNationalities[i] = rec.nationality;
            p->SetAutomaticGears(rec.automaticGears);
            p->SetCarModel(rec.carModel);
            for (int k = 0; k < 10; k++) {
                p->SetResult(k, rec.results[k]);
            }
            p->SetResultCount(rec.resultCount);
            p->SetPoints(rec.points);
            p->SetPlace(rec.place);
            p->SetRank(rec.rank);
            p->SetStartSlot(rec.startSlot);
            p->SetSavedPoints(rec.savedPoints);
            p->SetSavedRank(rec.savedRank);
            race->AddPlayer(p);
        }
        for (int j = remaining; j > 0; j--) {
            file->Read(&rec, 0x74);
            Player* p = new Player((int)"data/AI/ai1.ini");
            p->SetName(rec.name);
            p->SetNationality(rec.nationality);
            p->SetAutomaticGears(rec.automaticGears);
            p->SetCarModel(rec.carModel);
            for (int k = 0; k < 10; k++) {
                p->SetResult(k, rec.results[k]);
            }
            p->SetResultCount(rec.resultCount);
            p->SetPoints(rec.points);
            p->SetPlace(rec.place);
            p->SetRank(rec.rank);
            p->SetStartSlot(rec.startSlot);
            p->SetSavedPoints(rec.savedPoints);
            p->SetSavedRank(rec.savedRank);
            p->CreateCar();
            race->AddPlayer(p);
        }
    } else {
        RaceMode* race = g_race.netRace;
        race->SetStage(rally, stage);
        rec.size = 0x74;
        for (int i = 0; i < n; i++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(i + 1, 0);
            p->SetName(rec.name);
            p->SetNationality(rec.nationality);
            strcpy(g_options.playerNames[i], rec.name);
            g_options.playerNationalities[i] = rec.nationality;
            p->SetAutomaticGears(rec.automaticGears);
            p->SetCarModel(rec.carModel);
            if (n == 1 && !(rec.carModel & 1)) {
                g_race.ftcRace = 1;
            }
            for (int k = 0; k < 10; k++) {
                p->SetResult(k, rec.results[k]);
            }
            p->SetResultCount(rec.resultCount);
            p->SetPoints(rec.points);
            p->SetPlace(rec.place);
            p->SetRank(rec.rank);
            p->SetStartSlot(rec.startSlot);
            p->SetSavedPoints(rec.savedPoints);
            p->SetSavedRank(rec.savedRank);
            p->CreateCar();
            race->AddPlayer(p);
            CarSnapshot* s = p->GetCar()->GetSnapshot(2);
            s->Clear();
            file->Read(s, 0x8c);
            if (s->floatCount[0]) {
                s->buffer[0] = (float*)operator new(s->floatCount[0] * 4);
                file->Read(s->buffer[0], s->floatCount[0] * 4);
            }
            if (s->floatCount[1]) {
                s->buffer[1] = (float*)operator new(s->floatCount[1] * 4);
                file->Read(s->buffer[1], s->floatCount[1] * 4);
            }
            if (s->floatCount[2]) {
                s->buffer[2] = (float*)operator new(s->floatCount[2] * 4);
                file->Read(s->buffer[2], s->floatCount[2] * 4);
            }
            p->GetCar()->RestoreSnapshot(2);
        }
        for (int j = 0; j < remaining; j++) {
            file->Read(&rec, 0x74);
            Player* p = new Player(PLAYER_AI, j + 1);
            p->SetName(rec.name);
            p->SetNationality(rec.nationality);
            p->SetAutomaticGears(rec.automaticGears);
            p->SetCarModel(rec.carModel);
            for (int k = 0; k < 10; k++) {
                p->SetResult(k, rec.results[k]);
            }
            p->SetResultCount(rec.resultCount);
            p->SetPoints(rec.points);
            p->SetPlace(rec.place);
            p->SetRank(rec.rank);
            p->SetStartSlot(rec.startSlot);
            p->SetSavedPoints(rec.savedPoints);
            p->SetSavedRank(rec.savedRank);
            race->AddPlayer(p);
        }
    }
             
             
             
    EmptyStub();
    file->Close();
    delete file;
    return 1;
}

// The Game class and its remaining prerequisite headers are included after SaveGame::LoadSlot 0x44d6a0 (whose register tie
// follows the symbol count before it; the first Game member read is below).
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"

// FUNCTION: RALLYTROPHY 0x44deb0
// Reads savegame/relay.sav and rebuilds the race of a relay from it. ftcRace is set only while the opponents are made.
// The target deletes the file (dtor 0x4a4d90 + operator delete, no Close call) on bad headers; it Closes only on success.
// Scope decides the stack layout: the size/read/close/delete/decrypt steps and the cipher share one block, and the
// stats temp `tmp` is declared in the else block, so the stage==1 loop temp reuses the cipher's slot (NOTES-log.md).
// History: analysis/history/save_game.md
int SaveGame::LoadRelay()
{
    g_race.relayRace = 0;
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
        Cipher cipher;
        cipher.Decrypt((DWORD*)buffer, g_relayCipherKey, size >> 2);
    }
    memcpy(&body, buffer, RELAY_BODY_SIZE);
    BYTE* in = buffer + RELAY_BODY_SIZE;
    if (body.done) {
        delete[] buffer;
        return false;
    }
    g_race.gameMode = MODE_SINGLE_RALLY;
    g_options.difficulty = body.difficulty;
    int rally = body.rally;
    int stage = body.stage;
    if (g_game->trackSelect.GetStageCount(rally) < stage) {
        delete[] buffer;
        return false;
    }
    RaceMode* race = g_race.netRace;
    race->SetStage(rally, stage);
    Player* player = new Player(1, 0);
    player->SetName(body.name);
    int nationality = body.nationality;
    strcpy(g_options.playerNames[0], body.name);
    player->nationality = nationality;
    g_options.playerNationalities[0] = nationality;
    int automaticGears = body.automaticGears;
    player->automaticGears = automaticGears;
    player->carModel = body.carModel & 0xff;
    player->CreateCar();
    race->AddPlayer(player);
    if (!(body.carModel & 1)) {
        g_race.ftcRace = 1;
    }
    if (body.stage == 1) {
        for (int i = 0; i < 0x13; i++) {
            race->AddPlayer(new Player(PLAYER_AI, i + 1));
        }
    } else {
        RelayResults tmp;
        Car* car = player->car;
        CarSnapshot* s = car->GetSnapshot(2);
        s->Clear();
        CarSnapshot* saved = (CarSnapshot*)in;
        *s = *saved;
        in = (BYTE*)(saved + 1);
        if (s->floatCount[0]) {
            s->buffer[0] = new float[s->floatCount[0]];
            memcpy(s->buffer[0], in, s->floatCount[0] * 4);
            in += s->floatCount[0] * 4;
        }
        if (s->floatCount[1]) {
            s->buffer[1] = new float[s->floatCount[1]];
            memcpy(s->buffer[1], in, s->floatCount[1] * 4);
            in += s->floatCount[1] * 4;
        }
        if (s->floatCount[2]) {
            s->buffer[2] = new float[s->floatCount[2]];
            memcpy(s->buffer[2], in, s->floatCount[2] * 4);
            in += s->floatCount[2] * 4;
        }
        car->RestoreSnapshot(2);
        memcpy(&tmp, in, sizeof(RelayResults));
        in += sizeof(RelayResults);
        for (int k = 0; k < 10; k++) { int t = tmp.times[k]; player->results[k] = t; } // the temp keeps VC6 from turning the loop into rep movs
        int used = body.stage - 1;
        player->resultCount = used;
        for (int i = 0; i < 0x13; i++) {
            Player* ai = new Player(PLAYER_AI, i + 1);
            memcpy(&tmp, in, sizeof(RelayResults));
            in += sizeof(RelayResults);
            memcpy(ai->results, &tmp, sizeof(RelayResults));
            ai->resultCount = used;
            race->AddPlayer(ai);
        }
    }
    delete[] buffer;
    g_race.damageEnabled = 1;
    g_race.arcadeMode = 0;
    g_race.networkGame = 0;
    g_options.difficulty = body.difficulty;
    g_race.ftcRace = 0;
    g_race.lapCount = 1;
    g_race.gameMode = MODE_SINGLE_RALLY;
    g_options.playerCount = 1;
    g_race.relayRace = 1;
    return true;
}


// FUNCTION: RALLYTROPHY 0x44e3e0
// Writes savegame/relay.sav: `stage` is the stage to start with. `legRunning` is 1 before a leg is driven (LoadRelay refuses such a file) and 0 after it.
// ONE function-scope `RelayResults tmp` filled by an element loop through a `Player* p` local, written with memcpy.
// The three size blocks read `snap->floatCount` uniformly (no n0 local); `out` is taken after the header memcpy.
// History: analysis/history/save_game.md
void SaveGame::SaveRelay(int stage, bool legRunning)
{
    RelayResults tmp;
    int magic0 = 0x63777472;
    int magic1 = 0x20020109;
    RaceMode* race = g_race.netRace;
    Car* car = race->m_localPlayer->car;
    int slot = 1;
    if (legRunning) {
        slot = 2;
    }
    // fakematch: the snapshot offset in dwords as its own statement (the original computes slot * 35 before the
    // stage store and adds the base after it; `&car->snapshot[slot]` gives other registers)
    int words = slot * (sizeof(CarSnapshot) / sizeof(int));
    CarSnapshot* snap = (CarSnapshot*)((int*)car->snapshot + words);
    body.stage = stage;
    if (!legRunning) {
        body.done = legRunning;
    } else {
        body.done++;
    }
    File* file = new File("savegame/relay.sav", 0x82);
    int size = (snap->floatCount[0] + snap->floatCount[1] + snap->floatCount[2]) * 4 + 0x631;
    size = (size + race->m_players.size() * sizeof(RelayResults) + 3) & ~3;
    file->Write(&magic0, 4);
    file->Write(&magic1, 4);
    BYTE* buffer = new BYTE[size];
    memcpy(buffer, &body, RELAY_BODY_SIZE);
    BYTE* out = buffer + RELAY_BODY_SIZE;
    memcpy(out, snap, sizeof(CarSnapshot));
    out += sizeof(CarSnapshot);
    if (snap->floatCount[0]) {
        int bytes = snap->floatCount[0] * 4;
        memcpy(out, snap->buffer[0], bytes);
        out += bytes;
    }
    if (snap->floatCount[1]) {
        int bytes = snap->floatCount[1] * 4;
        memcpy(out, snap->buffer[1], bytes);
        out += bytes;
    }
    if (snap->floatCount[2]) {
        int bytes = snap->floatCount[2] * 4;
        memcpy(out, snap->buffer[2], bytes);
        out += bytes;
    }
    for (int i = 0; i < (int)race->m_players.size(); i++) {
        Player* p = race->m_players[i];
        for (int k = 0; k < 10; k++) tmp.times[k] = p->results[k];
        memcpy(out, &tmp, sizeof(RelayResults));
        out += sizeof(RelayResults);
    }
    Cipher cipher;
    cipher.Encrypt((DWORD*)buffer, g_relayCipherKey, size >> 2);
    file->Write(buffer, size);
    delete[] buffer;
    file->Close();
    delete file;
}

// FUNCTION: RALLYTROPHY 0x44e650
// Keeps the top speed and the split times of the stage just driven. Rally 1 has eight stages in the table, the others six.
void SaveGame::SaveStats()
{
    RaceMode* race = g_race.netRace;
    int stage = race->m_rally;
    Player* player = race->m_localPlayer;
    int step = race->m_stageNumber;
    int index = stage * 6 - 6;
    if (stage > 1) {
        index += 2;
    }
    step += index;
    body.topSpeed[step - 1] = player->GetMaxSpeed();
    memcpy(body.splitTimes[step - 1], &player->splitTimes[1], sizeof(body.splitTimes[0]));
}

// FUNCTION: RALLYTROPHY 0x44e6a0
// Reads only the header of a slot file; playerCount = 0 when there is no file.
void SaveGame::GetSlotInfo(int index, SlotRecord* record)
{
    std::string path;
    if (g_race.arcadeMode) {
        path = "savegame/arcade";
    } else {
        path = "savegame/rally";
    }
    char buf[2];
    itoa(index, buf, 10);
    path += buf;
    path += ".SAV";
    if (!File::Exists(path.c_str())) {
        record->playerCount = 0;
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

// FUNCTION: RALLYTROPHY 0x44e960
// Fills the header from the running race and the service menu.
// The rally and stage are read through one reference: that keeps the game pointer in esi.
// History: analysis/history/save_game.md
void SaveGame::FillHeader()
{
    RaceMode* race = g_race.netRace;
    const ServiceMenu& service = g_game->service;
    playerCount = race->m_localPlayers.size();
    rally = service.rally + 1;
    stage = service.stage + 1;
    difficulty = g_options.difficulty;
    Player* local = race->m_localPlayer;
    place = local->place;
    rank = local->rank;
    strcpy(playerName, local->name);
    remaining = race->m_players.size() - race->m_localPlayers.size();
    GetSystemTime(&when);
}

// FUNCTION: RALLYTROPHY 0x44ea30
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x44ea50
// SYMBOL: _$E22

// Empty or one-line members the linker folded with an identical function of another class.
void SaveGame::EmptyStub() {}
void SaveGame::SetName(const char* newName) { strcpy(name, newName); }
