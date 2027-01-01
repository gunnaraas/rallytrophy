// Writes and reads the replay files (ReplayFiles).
#include "stage.h"               // Stage (Save 0x416e70), RaceMode / Player
#include <windows.h>
#include <stdlib.h>
#include <string.h>
#include <stddef.h>
#include "rallytrophy.h"
#include "car_snapshot.h"
#include "replay_files.h"
#include "car.h"          // the Car (recorder 0x1bed0, snapshot[2] 0x1c874)

void* __cdecl operator new(unsigned int bytes);
#include "loading_replay.h"
// FUNCTION: RALLYTROPHY 0x403c90
ReplayFiles::ReplayFiles() {}
ReplayFiles::~ReplayFiles() {}

static inline void ReadInt(File* f, int& v) { f->Read(&v, 4); }
static inline void ReadArray(File* f, float*& dst, int n)  // allocate n floats and read them
{
    dst = (float*)operator new(n * 4);
    f->Read(dst, n * 4);
}

// One car's record in the replay file: an int with the size, then this, 0x1d4 bytes in all. The members have the
// names of the Player members they go to.
struct CarRecord {
    char name[0x20];                                  // 0x00: Player::SetName
    int nationality, automaticGears, carModel;
    float maxSpeed;
    int splitTimes[90];
    int results[10];
    int resultCount, stagePlace, timeDifference, startSlot;
};

static inline void CloseReplay(File* f) { f->Close(); delete f; }

// Loads savegame/replay<index>.dat: checks the magic numbers, sets the rally, stage and option globals, then creates
// each recorded car and reads its setup, snapshot and recorder data. Returns false when the file is missing or not a
// replay.
// FUNCTION: RALLYTROPHY 0x403ca0
// SYMBOL: ?Load@ReplayFiles@@QAE_NH@Z
// History: analysis/history/replay_files.md
bool ReplayFiles::Load(int index)
{
    std::string name("savegame/replay");
    char num[2];                                      // one digit and the terminator
    itoa(index, num, 10);
    name += num;
    name += ".dat";
    File* f;
    if (!File::Exists(name.c_str())) return false;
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
            int t6e = arcadeMode;
            g_options.difficulty = difficulty;
            g_race.gameMode = gameMode;
            g_race.lapCount = lapCount;
            g_race.arcadeMode = t6e;
            g_race.damageEnabled = damageEnabled;
            g_race.netRace->SetStage(rally, stage);
            RaceMode* race = g_race.netRace;
            int cars = otherPlayers + 1;
            for (int i = 0; i < cars; i++) {
                // Player(int) 0x490b90 ignores its argument; the original passes the string "dummy".
                Player* car = i == 0 ? new Player(1, 0) : new Player((int)"dummy");
                struct { int hdr; CarRecord r; } rec;
                int j;
                f->Read(&rec, 0x1d4);
                car->SetName(rec.r.name);
                car->nationality = rec.r.nationality;
                car->SetMaxSpeed(rec.r.maxSpeed);
                for (j = 0; j < 90; j++)
                    car->splitTimes[j + 1] = rec.r.splitTimes[j];
                car->automaticGears = rec.r.automaticGears;
                car->carModel = rec.r.carModel;
                for (j = 0; j < 10; j++)
                    car->results[j] = rec.r.results[j];
                car->resultCount = rec.r.resultCount;
                car->stagePlace = rec.r.stagePlace;
                car->timeDifference = rec.r.timeDifference;
                car->startSlot = rec.r.startSlot;
                car->CreateCar();
                race->AddPlayer(car);
                Car* body = car->GetCar();
                CarSnapshot* g = body->GetSnapshot(2);
                g->Clear();
                f->Read(g, 0x8c);
                if (g->floatCount[0]) {
                    ReadArray(f, g->buffer[0], g->floatCount[0]);
                }
                if (g->floatCount[1]) {
                    ReadArray(f, g->buffer[1], g->floatCount[1]);
                }
                if (g->floatCount[2]) {
                    ReadArray(f, g->buffer[2], g->floatCount[2]);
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

// Saves the replay as savegame/replay<index>.dat with `label`; returns false without a local player.
// This function must stay in this file, behind the ones above, for the match.
// FUNCTION: RALLYTROPHY 0x404100
// History: analysis/history/unk_403270.md
bool ReplayFiles::SaveReplay(int index, const char* label)
{
    Player* player = g_race.netRace->m_localPlayer;
    if (player == 0)
        return false;
    char num[2];
    std::string s("savegame/replay");
    itoa(index, num, 10);
    s += num;
    s += ".dat";
    return Write(s.c_str(), label);
}

// Saves the replay as savegame/champ<rally>_<stage>.dat with the label "autosave".
// FUNCTION: RALLYTROPHY 0x4042c0
bool ReplayFiles::SaveChamp(void)
{
    NetRace* race = g_race.netRace;
    Player* pl = g_race.netRace->m_localPlayer;
    if (pl == 0)
        return false;
    std::string s("savegame/champ");
    char num[8];
    itoa(race->GetRally(), num, 10);
    s += num;
    s += "_";
    itoa(race->GetStage(), num, 10);
    s += num;
    s += ".dat";
    return Write(s.c_str(), "autosave");
}

// Writes the header, the local player, the other players (only in network and arcade races) and the state of the stage.
// FUNCTION: RALLYTROPHY 0x404590
// History: analysis/history/unk_403270.md
bool ReplayFiles::Write(const char* filename, const char* label)
{
    Player* player = g_race.netRace->m_localPlayer;
    if (player == 0)
        return false;
    File* f = new File(filename, 0x82);
    int magic = 0x198bf3ae;
    f->Write(&magic, 4);
    magic = 0x20020109;
    f->Write(&magic, 4);
    memset(this, 0, 0x70);
    strcpy(this->label, label);
    rally = g_race.netRace->m_rally;
    stage = g_race.netRace->m_stageNumber;
    difficulty = g_options.difficulty;
    gameMode = g_race.gameMode;
    lapCount = g_race.lapCount;
    damageEnabled = g_race.damageEnabled != 0;
    GetSystemTime(&date);
    strcpy(driver, g_race.netRace->m_localPlayer->name);
    carModel = player->carModel;
    if (g_race.networkGame != 0)
        networkGame = 1;
    if (g_race.arcadeMode != 0)
        arcadeMode = 1;
    empty = 0;
    if (networkGame != 0 || arcadeMode != 0) {
        otherPlayers = g_race.netRace->m_players.size() - 1;
    }
    f->Write(this, 0x70);
    Player* local = g_race.netRace->m_localPlayer;
    WriteState(local, f);
    if (otherPlayers != 0) {
        for (int i = 0; i < (int)g_race.netRace->m_players.size(); i++) {
            Player* p = g_race.netRace->m_players[i];
            if (p != local)
                WriteState(p, f);
        }
    }
    g_race.netRace->m_stage->Save(f);
    f->Close();
    delete f;
    return true;
}

// Writes the block of one player, then snapshot 0 of the player's car and the recorded drive.
// FUNCTION: RALLYTROPHY 0x4047c0
void ReplayFiles::WriteState(Player* p, File* f)
{
    // The per-player block, in the layout of CarRecord with its size in front.
    struct {
        int size;
        char name[0x20];
        int a, b, c;                   // nationality, automaticGears, carModel
        float d;                       // maxSpeed
        int block[0x5a];               // splitTimes[1..90]
        int tail[10];                  // results
        int e, g, h, i;                // resultCount, stagePlace, timeDifference, startSlot
    } rec;
    strcpy(rec.name, p->name);
    rec.a = p->nationality;
    rec.b = p->automaticGears;
    rec.c = p->carModel;
    memcpy(rec.tail, p->results, 0x28);
    rec.e = p->resultCount;
    memcpy(rec.block, &p->splitTimes[1], 0x168);
    rec.d = p->GetMaxSpeed();
    rec.g = p->stagePlace;
    rec.h = p->timeDifference;
    rec.i = p->startSlot;
    rec.size = 0x1d4;
    f->Write(&rec, 0x1d4);
    Car* car = p->car;
    CarSnapshot* sub = &car->snapshot[0];
    f->Write(sub, 0x8c);
    if (sub->floatCount[0] != 0)
        f->Write(sub->buffer[0], sub->floatCount[0] << 2);
    if (sub->floatCount[1] != 0)
        f->Write(sub->buffer[1], sub->floatCount[1] * 4);
    if (sub->floatCount[2] != 0)
        f->Write(sub->buffer[2], sub->floatCount[2] * 4);
    int v = car->recorder.count;
    f->Write(&v, 4);
    car->recorder.WriteTo(f);
}

// Reads only the header of a replay file; returns record->empty.
// FUNCTION: RALLYTROPHY 0x404930
// SYMBOL: ?Load@ReplayFiles@@QAEDHPAUReplayRecord@@@Z
char ReplayFiles::Load(int index, ReplayRecord* record)
{
    record->empty = 1;
    std::string s("savegame/replay");
    char num[2];
    itoa(index, num, 10);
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


// FUNCTION: RALLYTROPHY 0x404ba0
// SYMBOL: ?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z

