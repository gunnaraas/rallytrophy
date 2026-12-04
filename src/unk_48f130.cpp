// Replay race mode ReplayRace (0x48f130-0x48f66f, vtable 0x4e2690). Types are in
// include/unk_481390.h; see analysis/racemode-base.md for the base class.
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------
// ReplayRace

// FUNCTION: RALLYTROPHY 0x48f130
ReplayRace::ReplayRace()
{
    unk7a8 = 0;
    tickCount = 0;
    m_data = 0;
    DAT_00501450 = (NetRace*)this;
}

// FUNCTION: RALLYTROPHY 0x48f180
ReplayRace::~ReplayRace()
{
    delete m_data;
}

// PE transcription preserves the original initializer register timing and player update loop.
// FUNCTION: RALLYTROPHY 0x48f1b0
void ReplayRace::Slot4(int)
{
    unk7a8 = 0;
    tickCount = 0;
    m_time = -3000;
    intro = 1;
    *(volatile int*)&running = 0; // fakematch: scheduling barrier, orders the player-vector load before the frozen store
    frozen = 1;
    held = 1;
    unk44 = 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->FUN_0048e660();
        car->FUN_0045cc30(&m_stage->starts[m_players[i]->startSlot], DAT_0057b980);
        car->FUN_004654f0(0);
        m_players[i]->FUN_004912a0();
    }
    if (m_data) {
        m_stage->FUN_00416ec0(m_data);
    }
    m_stage->FUN_00411260();
}

// FUNCTION: RALLYTROPHY 0x48f260
void ReplayRace::Reset(int)
{
    unk7a8 = 0;
    tickCount = 0;
    m_time = -3000;
    intro = 1;
    *(volatile int*)&running = 0; // fakematch: scheduling barrier, orders the player-vector load before the frozen store
    frozen = 1;
    held = 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->FUN_00491350();
        car->FUN_004654f0(2);
        car->FUN_00469e20();
    }
    m_stage->FUN_00411260();
    m_stage->FUN_00416ef0(2);
}

// FUNCTION: RALLYTROPHY 0x48f2e0
// One simulation step of dt ms (the replay drives the cars): the physics runs in steps of at most 4 ms.
void ReplayRace::Update(int dt)
{
    FUN_0048f500();
    if (++tickCount >= 10 && unk44) {
        running = 1;
    }
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || !running) {
        intro = 0;
    }
    frozen = m_time < 0 || (!running && !held);
    unsigned int i;
    if (!frozen) {
        m_stage->FUN_00417540(m_players[0], time, dt);
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            RaceCamera* camera = m_camera;
            if (camera->target != car) {
                camera = 0;
            }
            car->FUN_0045b2c0(camera, time, dt);
        }
        m_stage->FUN_004112a0(this);
    }
    for (int done = 0; done < dt;) {
        int step = dt - done;
        if (step > 4) {
            step = 4;
        }
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->FUN_0045b900(step);
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->flagged) {
                Car* car = m_players[i]->car;
                for (unsigned int j = i + 1; j < m_players.size(); j++) {
                    if (!m_players[j]->flagged) {
                        car->FUN_00458590(m_players[j]->car);
                    }
                }
            }
        }
        m_stage->FUN_004112e0(step);
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->FUN_00458690();
        }
        done += step;
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->FUN_0045b390();
        }
    }
    if (!running && !held) {
        m_time = time;
    }
}

// FUNCTION: RALLYTROPHY 0x48f500
// 2026-12-04 rung 0: fixed 1 relocation target (5000.0f, not 1500.0f)
// Players that have been flagged long enough and whose car is not in
// contact with any other unflagged car are reset by FUN_00491110(0, 0).
void RaceMode::FUN_0048f500()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->flagged && (float)(m_time - player->flagTime) >= 5000.0f) {
            Car* car = player->car;
            if (!car->contact) {
                unsigned int j;
                for (j = 0; j < m_players.size(); j++) {
                    if (j != i && !m_players[j]->flagged) {
                        CarBody* own = car->body;
                        CarBody* other = m_players[j]->car->body;
                        if (FUN_004ad1d0(own->box, other->box, own->axes, other->axes, own->position, other->position)) {
                            goto next;
                        }
                    }
                }
                player->FUN_00491110(0, 0);
            }
        }
    next:;
    }
}

// FUNCTION: RALLYTROPHY 0x48f5f0
int ReplayRace::Slot13(Player* player)
{
    return 0;
}

// FUNCTION: RALLYTROPHY 0x48f600
// Reads the replay buffer: its size, then its contents.
void ReplayRace::Load(File* file)
{
    int size;
    file->Read(&size, 4);
    m_data = new BYTE[size];
    file->Read(m_data, size);
}

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x48f640
// SYMBOL: _$E23
typedef void Generated_48f640();

// FUNCTION: RALLYTROPHY 0x48f660
// SYMBOL: _$E22
typedef void Generated_48f660();

// FUNCTION: RALLYTROPHY 0x48f160
// SYMBOL: ??_GReplayRace@@UAEPAXI@Z
typedef void Generated_48f160();
