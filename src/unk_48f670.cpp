// Ghost race mode GhostRace (0x48f670-0x48fe1f, vtable 0x4e2708). Types are in
// include/unk_481390.h; see analysis/racemode-base.md for the base class.
#include "unk_45e480.h"
#include "stage.h"
#include "unk_481390.h"
#include "basis_matrix.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
// 2026-12-15 (iteration 241): DAT_0056b0c8 is the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_4303e0.h"
#include "game_options.h"
#include <stdlib.h>
#include <string.h>

// File-scope screen position (original: 0x48f670-0x48f6bf, the same four-function
// pair per object as the base's statics).
class ScreenPoint {
public:
    ScreenPoint(float px, float py) { x = px; y = py; }
    ~ScreenPoint() {}
    float x, y;
};
ScreenPoint g_unusedScreenPos(768.0f, 96.0f);  // 0x5654f0

// ---------------------------------------------------------------------------
// GhostRace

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

// FUNCTION: RALLYTROPHY 0x48f760
// One simulation step of dt ms: the local player's car, then the ghost's.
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
        // 2026-12-18 (iteration 271): FUN_00417540 is Stage::UpdateAnimal (previous line `m_stage->FUN_00417540(local, time, dt);`: commit da8e196).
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
            m_stage->StepElements(step);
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

// FUNCTION: RALLYTROPHY 0x48f8d0
void GhostRace::PlaceAtStart(int mode)  // 0x10
{
    m_splitsShown = 0;
    showStandings = 0;
    standingsSplit = 0;
    DeleteGhost();
    if (!mode && g_race.gameMode == MODE_TIME_TRIAL && g_options.ghostCarEnabled) {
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
    if (!mode) {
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
    m_stage->SyncElements();
    tickCount = 0;
    running = 0;
    frozen = 1;
    m_localRank = -1;
}
// FUNCTION: RALLYTROPHY 0x48f9e0
void GhostRace::Reset(int mode)
{
    int state = (mode != 0) + 1;
    Player* player = m_localPlayer;
    Car* car = player->car;
    m_splitsShown = 0;
    m_time = -3000;
    intro = 1;
    player->ClearGhosted();
    car->SetReplayMode(state);
    car->ClearPartPositions();
    m_stage->SyncElements();
    m_stage->SetReplayMode(state);
    tickCount = 0;
    running = 0;
    frozen = 1;
    m_localRank = -1;
}

// FUNCTION: RALLYTROPHY 0x48fa60
void GhostRace::SimulateStageTimes()  // 0x20
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->roundState == 3) {
            m_players[i]->SimulateStageTimes(m_stage);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48faa0
// Draws the HUD, the standings and the split difference to the reference.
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

// FUNCTION: RALLYTROPHY 0x48fb10
// The rank search is driven by rank itself (`rank - 1 < count`, `DAT_00565494[rank - 1]`): the zero-based index is then
// a derived induction variable, set up after the count test and stepped after the pointer, as in the original.
// Rebuilds the standings when the local player passes a split: the leader
// and the players around the local one, with their time differences.
void GhostRace::UpdateStandings()
{
    Player* local = m_localPlayer;
    int split = local->splitsPassed;
    standingsSplit = split;
    if (g_race.gameMode == MODE_TIME_TRIAL) {
        RecordTable* table = &g_game->records;
        RecordEntry* record = table->GetRecordSkip3(m_rally - 1, m_stageNumber - 1, 0, 0);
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

// FUNCTION: RALLYTROPHY 0x48fcf0
// qsort comparator: by the split time selected by DAT_005654e8.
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

// FUNCTION: RALLYTROPHY 0x48fd30
void GhostRace::SaveSnapshots(int a, int b)  // 0x28
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->roundState != 3 && (b || player->active)) {
            car->SaveSnapshot(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48fd90
void GhostRace::RestoreSnapshots(int a, int b)  // 0x2c
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->roundState != 3 && (b || player->active)) {
            car->RestoreSnapshot(a);
        }
    }
}

// File-scope static DAT_005654f0 (original: 0x48f670-0x48f6b0): wrapper (_$E), initialiser,
// atexit registration and the empty destructor thunk.

// FUNCTION: RALLYTROPHY 0x48f670
// SYMBOL: _$E22
typedef void Generated_48f670();

// FUNCTION: RALLYTROPHY 0x48f680
// SYMBOL: _$E19
typedef void Generated_48f680();

// FUNCTION: RALLYTROPHY 0x48f6a0
// SYMBOL: _$E21
typedef void Generated_48f6a0();

// FUNCTION: RALLYTROPHY 0x48f6b0
// SYMBOL: _$E20
typedef void Generated_48f6b0();

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x48fdf0
// SYMBOL: _$E29
typedef void Generated_48fdf0();

// FUNCTION: RALLYTROPHY 0x48fe10
// SYMBOL: _$E28
typedef void Generated_48fe10();

// FUNCTION: RALLYTROPHY 0x48f6f0
// SYMBOL: ??_GGhostRace@@UAEPAXI@Z
typedef void Generated_48f6f0();

int g_ghostCompareSplitColumn;  // 0x5654e8
