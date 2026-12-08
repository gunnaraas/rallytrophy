// Ghost race mode GhostRace (0x48f670-0x48fe1f, vtable 0x4e2708). Types are in
// include/unk_481390.h; see analysis/racemode-base.md for the base class.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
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
ScreenPoint DAT_005654f0(768.0f, 96.0f);

// ---------------------------------------------------------------------------
// GhostRace

// FUNCTION: RALLYTROPHY 0x48f6c0
GhostRace::GhostRace()
{
    DAT_00501450 = (NetRace*)this;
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
    if (++tickCount >= 10 && unk44) {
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
    if (local->unk30) {
        skip = 1;
    }
    if (!frozen) {
        m_stage->FUN_00417540(local, time, dt);
    }
    if (car) {
        car->skipInput = skip;
        car->FUN_0045b2c0(m_camera, time, dt);
        m_stage->FUN_004112a0(this);
        for (int done = 0; done < dt;) {
            int step = dt - done;
            if (step > 4) {
                step = 4;
            }
            car->FUN_0045b900(step);
            m_stage->FUN_004112e0(step);
            car->FUN_00458690();
            done += step;
        }
        car->FUN_0045b390();
    }
    if (running && m_ghost) {
        Car* ghost = m_ghost->car;
        ghost->skipInput = 0;
        ghost->FUN_0045b2c0(0, time, dt);
        for (int done = 0; done < dt;) {
            int step = dt - done;
            if (step > 4) {
                step = 4;
            }
            ghost->FUN_0045b900(step);
            done += step;
        }
        ghost->FUN_0045b390();
    }
    if (!running) {
        m_time = time;
    }
}

// FUNCTION: RALLYTROPHY 0x48f8d0
void GhostRace::Slot4(int mode)
{
    unk7a8 = 0;
    showStandings = 0;
    unk828 = 0;
    DeleteGhost();
    if (!mode && DAT_00501464 == 3 && DAT_00501304) {
        LoadReplay();
    }
    intro = 0;
    Player* player = m_localPlayer;
    Car* car = player->car;
    m_time = -3000;
    car->FUN_0048e660();
    car->FUN_0045cc30(&m_stage->starts[player->startSlot], DAT_0057b980);
    car->FUN_004654f0(0);
    player->FUN_004912a0();
    if (!mode) {
        player->FUN_00491370();
        unk44 = 0;
    }
    if (m_ghost) {
        Car* ghostCar = m_ghost->car;
        ghostCar->FUN_0048e660();
        ghostCar->FUN_0045cc30(&m_stage->starts[m_ghost->startSlot], DAT_0057b980);
        ghostCar->FUN_004654f0(2);
        m_ghost->FUN_004912a0();
    }
    m_stage->FUN_00411260();
    tickCount = 0;
    *(volatile int*)&running = 0; // fakematch: scheduling barrier, pins the late "pop edi" between the running and frozen stores
    frozen = 1;
    unk7ac = -1;
}
// FUNCTION: RALLYTROPHY 0x48f9e0
void GhostRace::Reset(int mode)
{
    int state = (mode != 0) + 1;
    Player* player = m_localPlayer;
    Car* car = player->car;
    unk7a8 = 0;
    m_time = -3000;
    intro = 1;
    player->FUN_00491350();
    car->FUN_004654f0(state);
    car->FUN_00469e20();
    m_stage->FUN_00411260();
    m_stage->FUN_00416ef0(state);
    tickCount = 0;
    *(volatile int*)&running = 0; // fakematch: scheduling barrier, pins the late "pop edi" between the running and frozen stores
    frozen = 1;
    unk7ac = -1;
}

// FUNCTION: RALLYTROPHY 0x48fa60
void GhostRace::Slot8()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i]->unk40 == 3) {
            m_players[i]->FUN_00491e20(m_stage);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48faa0
// Draws the HUD, the standings and the split difference to the reference.
void GhostRace::Draw()
{
    FUN_00487200();
    FUN_004877a0();
    FUN_00487920();
    Player* local = m_localPlayer;
    int split = local->unk1a18;
    if (split != unk828) {
        FUN_0048fb10();
    }
    if (split > 0) {
        int time = local->unk1884[split];
        int since = m_time - time;
        if (since >= 0 && since < 3000) {
            SplitDelta(time - splitTime);
        }
    }
    if (showStandings) {
        FUN_00487560();
    }
}

// FUNCTION: RALLYTROPHY 0x48fb10
// The rank search is driven by rank itself (`rank - 1 < count`, `DAT_00565494[rank - 1]`): the zero-based index is then
// a derived induction variable, set up after the count test and stepped after the pointer, as in the original.
// Rebuilds the standings when the local player passes a split: the leader
// and the players around the local one, with their time differences.
void GhostRace::FUN_0048fb10()
{
    Player* local = m_localPlayer;
    int split = local->unk1a18;
    unk828 = split;
    if (DAT_00501464 == 3) {
        RecordTable* table = &DAT_0056b0c8->records;
        RecordEntry* record = table->FUN_0048ffd0(unk28 - 1, unk2c - 1, 0, 0);
        splitTime = record->splits[split];
        return;
    }
    showStandings = 1;
    DAT_00565490 = 0;
    unsigned int i;
    for (i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->unk1a18 >= split) {
            DAT_00565494[DAT_00565490++] = player;
        }
    }
    DAT_005654e8 = split - 1;
    qsort(DAT_00565494, DAT_00565490, 4, CompareSplits);
    int count = DAT_00565490;
    int rank;
    for (rank = 1; rank - 1 < count; rank++) {
        if (DAT_00565494[rank - 1] == m_localPlayer) break;
    }
    int ref = 0;
    if (rank == 1) {
        ref = rank;
    }
    splitTime = DAT_00565494[ref]->unk1884[split];
    unk7ac = rank;
    int shown = count < 6 ? count : 6;
    unk82c = shown;
    int k;
    if (rank <= 4) {
        for (k = 0; k < unk82c; k++) {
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
    Player* leader = DAT_00565494[0];
    m_entries[0].player = leader;
    m_entries[0].rank = 1;
    FormatTime(leader->unk1884[split], m_entries[0].time);
    int best = leader->unk1884[split];
    for (k = 1; k < 6; k++) {
        Player* player = DAT_00565494[m_entries[k].rank - 1];
        m_entries[k].player = player;
        FormatTimeDelta(player->unk1884[split] - best, m_entries[k].time);
    }
}

// FUNCTION: RALLYTROPHY 0x48fcf0
// qsort comparator: by the split time selected by DAT_005654e8.
int CompareSplits(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int result = 0;
    if (right->unk1884[DAT_005654e8 + 1] < left->unk1884[DAT_005654e8 + 1]) {
        result = 1;
    } else if (left->unk1884[DAT_005654e8 + 1] < right->unk1884[DAT_005654e8 + 1]) {
        result = -1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x48fd30
void GhostRace::Slot10(int a, int b)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->unk40 != 3 && (b || player->active)) {
            car->FUN_0046bc90(a);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x48fd90
void GhostRace::Slot11(int a, int b)
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        Car* car = player->car;
        if (car && player->unk40 != 3 && (b || player->active)) {
            car->FUN_0046be50(a);
        }
    }
}

// File-scope static DAT_005654f0 (original: 0x48f670-0x48f6b0): wrapper (_$E), initialiser,
// atexit registration and the empty destructor thunk.

// FUNCTION: RALLYTROPHY 0x48f670
// SYMBOL: _$E21
typedef void Generated_48f670();

// FUNCTION: RALLYTROPHY 0x48f680
// SYMBOL: _$E18
typedef void Generated_48f680();

// FUNCTION: RALLYTROPHY 0x48f6a0
// SYMBOL: _$E20
typedef void Generated_48f6a0();

// FUNCTION: RALLYTROPHY 0x48f6b0
// SYMBOL: _$E19
typedef void Generated_48f6b0();

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x48fdf0
// SYMBOL: _$E28
typedef void Generated_48fdf0();

// FUNCTION: RALLYTROPHY 0x48fe10
// SYMBOL: _$E27
typedef void Generated_48fe10();

// FUNCTION: RALLYTROPHY 0x48f6f0
// SYMBOL: ??_GGhostRace@@UAEPAXI@Z
typedef void Generated_48f6f0();
