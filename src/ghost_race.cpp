// The ghost race mode (GhostRace, vtable 0x4e2708): the player against a recorded ghost. Types are in include/race.h;
// see analysis/racemode-base.md for the base class.
#include "car.h"
#include "stage.h"
#include "race.h"
#include "time_format.h"
#include "standings.h"
#include "basis_matrix.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "game.h"
#include "game_options.h"
#include <stdlib.h>
#include <string.h>
#include "debug_log.h"

int CompareSplits(const void* a, const void* b); // 0x48fcf0
extern int g_ghostCompareSplitColumn;  // 0x5654e8

// A screen position that nothing reads.
Vec2 g_unusedScreenPos(768.0f, 96.0f);  // 0x5654f0

// FUNCTION: RALLYTROPHY 0x48f6c0
GhostRace::GhostRace()
{
    g_race.netRace = (NetRace*)this;
    showStandings = 0;
}

// FUNCTION: RALLYTROPHY 0x48f710
GhostRace::~GhostRace()
{
    DeleteGhost();
}

// One simulation step of dt ms: the local player's car, then the ghost's.
// FUNCTION: RALLYTROPHY 0x48f760
void GhostRace::Update(int dt)
{
    if (++tickCount >= 10 && startReady) {
        running = 1;
    }
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || !running) {
        intro = 0;
    }
    frozen = m_time < 0 || !running;
    Player* local = m_localPlayer;
    Car* car = local->car;
    int skip = frozen;
    if (local->finished) {
        skip = 1;
    }
    if (!frozen) {
        m_stage->UpdateAnimal(local, time, dt);
    }
    if (car) {
        car->skipInput = skip;
        car->BeginFrame(m_camera, time, dt);
        m_stage->SetRace(this);
        for (int done = 0; done < dt;) {
            int step = dt - done;
            if (step > 4) {
                step = 4;
            }
            car->Update(step);
            m_stage->StepSigns(step);
            car->ApplyCarCollisions();
            done += step;
        }
        car->EndFrame();
    }
    if (running && m_ghost) {
        Car* ghost = m_ghost->car;
        ghost->skipInput = 0;
        ghost->BeginFrame(0, time, dt);
        for (int done = 0; done < dt;) {
            int step = dt - done;
            if (step > 4) {
                step = 4;
            }
            ghost->Update(step);
            done += step;
        }
        ghost->EndFrame();
    }
    if (!running) {
        m_time = time;
    }
}

// Puts the player and the ghost on the start line, 3 s before the start, and deletes the old ghost. replay 0 is a new
// race: the times are cleared and, in a time trial with the ghost car enabled, the ghost is loaded.
// FUNCTION: RALLYTROPHY 0x48f8d0
void GhostRace::PlaceAtStart(int replay)  // 0x10
{
    m_splitsShown = 0;
    showStandings = 0;
    standingsSplit = 0;
    DeleteGhost();
    if (!replay && g_race.gameMode == MODE_TIME_TRIAL && g_options.ghostCarEnabled) {
        LoadReplay();
    }
    intro = 0;
    Player* player = m_localPlayer;
    Car* car = player->car;
    m_time = -3000;
    car->EmptyStub();
    car->PlaceAt(m_stage->starts[player->startSlot], BasisMatrix::identity);
    car->SetReplayMode(0);
    player->ResetRaceState();
    if (!replay) {
        player->ResetStageTimes();
        startReady = 0;
    }
    if (m_ghost) {
        Car* ghostCar = m_ghost->car;
        ghostCar->EmptyStub();
        ghostCar->PlaceAt(m_stage->starts[m_ghost->startSlot], BasisMatrix::identity);
        ghostCar->SetReplayMode(2);
        m_ghost->ResetRaceState();
    }
    m_stage->ResetSignsAndAnimal();
    tickCount = 0;
    running = 0;
    frozen = 1;
    m_localRank = -1;
}
// Sets the clock to 3 s before the start and starts recording (replay 0) or playing back (else) from the beginning.
// FUNCTION: RALLYTROPHY 0x48f9e0
void GhostRace::Reset(int replay)
{
    int state = (replay != 0) + 1;
    Player* player = m_localPlayer;
    Car* car = player->car;
    m_splitsShown = 0;
    m_time = -3000;
    intro = 1;
    player->ClearGhosted();
    car->SetReplayMode(state);
    car->ClearDirt();
    m_stage->ResetSignsAndAnimal();
    m_stage->SetReplayMode(state);
    tickCount = 0;
    running = 0;
    frozen = 1;
    m_localRank = -1;
}

// Works out the times of the computer players that do not drive on the stage.
// FUNCTION: RALLYTROPHY 0x48fa60
void GhostRace::SimulateStageTimes()  // 0x20
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->kind == 3) {
            m_players[i]->SimulateStageTimes(m_stage);
        }
    }
}

// Draws the HUD, the standings and the split difference to the reference.
// FUNCTION: RALLYTROPHY 0x48faa0
void GhostRace::Draw()
{
    DrawBars();
    DrawRaceTime();
    DrawDistance();
    Player* local = m_localPlayer;
    int split = local->splitsPassed;
    if (split != standingsSplit) {
        UpdateStandings();
    }
    if (split > 0) {
        int time = local->splitTimes[split];
        int since = m_time - time;
        if (since >= 0 && since < 3000) {
            DrawSplitDelta(time - splitTime);
        }
    }
    if (showStandings) {
        DrawStandings();
    }
}

// Rebuilds the standings when the local player passes a split: the leader and the players around the local one, with
// their time differences. splitTime is the time to compare with: the leader's, or the second's if the local player
// leads. In a time trial it is the record's, and there are no standings.
// The rank search must be driven by `rank` for the match.
// FUNCTION: RALLYTROPHY 0x48fb10
// History: analysis/history/ghost_race.md
void GhostRace::UpdateStandings()
{
    int split = m_localPlayer->splitsPassed;
    standingsSplit = split;
    if (g_race.gameMode == MODE_TIME_TRIAL) {
        // fakematch: 2026-12-25: the pointer is read once; g_game->records.GetStageRecord(..) gives 472 bytes, not 471.
        RecordTable* table = &g_game->records;
        RecordEntry* record = table->GetStageRecord(m_rally - 1, m_stageNumber - 1, 0, 0);
        splitTime = record->splits[split];
        return;
    }
    showStandings = 1;
    g_sortedPlayerCount = 0;
    unsigned int i;
    for (i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->splitsPassed >= split) {
            g_sortedPlayers[g_sortedPlayerCount++] = player;
        }
    }
    g_ghostCompareSplitColumn = split - 1;
    qsort(g_sortedPlayers, g_sortedPlayerCount, 4, CompareSplits);
    int count = g_sortedPlayerCount;
    int rank;
    for (rank = 1; rank - 1 < count; rank++) {
        if (g_sortedPlayers[rank - 1] == m_localPlayer) break;
    }
    int ref = 0;
    if (rank == 1) {
        ref = rank;
    }
    splitTime = g_sortedPlayers[ref]->splitTimes[split];
    m_localRank = rank;
    int shown = count < 6 ? count : 6;
    entryCount = shown;
    int k;
    if (rank <= 4) {
        for (k = 0; k < entryCount; k++) {
            m_entries[k].rank = k + 1;
        }
    } else if (rank <= count - 2) {
        for (k = 1; k < 6; k++) {
            m_entries[k].rank = rank + k - 3;
        }
    } else {
        for (k = 1; k < 6; k++) {
            m_entries[k].rank = count + k - 5;
        }
    }
    Player* leader = g_sortedPlayers[0];
    m_entries[0].player = leader;
    m_entries[0].rank = 1;
    FormatTime(leader->splitTimes[split], m_entries[0].time);
    int best = leader->splitTimes[split];
    for (k = 1; k < 6; k++) {
        Player* player = g_sortedPlayers[m_entries[k].rank - 1];
        m_entries[k].player = player;
        FormatTimeDelta(player->splitTimes[split] - best, m_entries[k].time);
    }
}

// qsort comparator: by the time at split g_ghostCompareSplitColumn + 1.
// FUNCTION: RALLYTROPHY 0x48fcf0
int CompareSplits(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int result = 0;
    if (right->splitTimes[g_ghostCompareSplitColumn + 1] < left->splitTimes[g_ghostCompareSplitColumn + 1]) {
        result = 1;
    } else if (left->splitTimes[g_ghostCompareSplitColumn + 1] < right->splitTimes[g_ghostCompareSplitColumn + 1]) {
        result = -1;
    }
    return result;
}

// Stores the cars of the human and other driving players in snapshot slot a; b = also those of inactive players.
// FUNCTION: RALLYTROPHY 0x48fd30
void GhostRace::SaveSnapshots(int a, int b)  // 0x28
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->kind != 3 && (b || player->active)) {
            DEBUG_LOG("host:save snapshot for car[%i]", i);
            car->SaveSnapshot(a);
        }
    }
}

// Takes the cars back to snapshot slot a, for the same players.
// FUNCTION: RALLYTROPHY 0x48fd90
void GhostRace::RestoreSnapshots(int a, int b)  // 0x2c
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->kind != 3 && (b || player->active)) {
            DEBUG_LOG("host:load snapshot for car[%i]", i);
            car->RestoreSnapshot(a);
        }
    }
}

// Static initializer of g_unusedScreenPos: wrapper, constructor, registration at exit, destructor.

// FUNCTION: RALLYTROPHY 0x48f670
// SYMBOL: _$E22

// FUNCTION: RALLYTROPHY 0x48f680
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x48f6a0
// SYMBOL: _$E21

// FUNCTION: RALLYTROPHY 0x48f6b0
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x48fdf0
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x48fe10
// SYMBOL: _$E28

// FUNCTION: RALLYTROPHY 0x48f6f0
// SYMBOL: ??_GGhostRace@@UAEPAXI@Z

int g_ghostCompareSplitColumn;  // 0x5654e8
