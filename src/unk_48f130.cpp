// Replay race mode ReplayRace (0x48f130-0x48f66f, vtable 0x4e2690). Types are in
// include/unk_481390.h; see analysis/racemode-base.md for the base class.
#include "unk_45e480.h"
#include "stage.h"
#include "unk_481390.h"
#include "basis_matrix.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------
// ReplayRace

// FUNCTION: RALLYTROPHY 0x48f130
ReplayRace::ReplayRace()
{
    m_splitsShown = 0;
    tickCount = 0;
    m_data = 0;
    g_race.netRace = (NetRace*)this;
}

// FUNCTION: RALLYTROPHY 0x48f180
ReplayRace::~ReplayRace()
{
    delete m_data;
}

// PE transcription preserves the original initializer register timing and player update loop.
// FUNCTION: RALLYTROPHY 0x48f1b0
void ReplayRace::PlaceAtStart(int)  // 0x10
{
    m_splitsShown = 0;
    tickCount = 0;
    m_time = -3000;
    intro = 1;
    running = 0;
    frozen = 1;
    held = 1;
    startReady = 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->EmptyStub();
        car->PlaceAt(m_stage->starts[m_players[i]->startSlot], BasisMatrix::identity);
        car->SetReplayMode(0);
        m_players[i]->ResetRaceState();
    }
    if (m_data) {
        m_stage->LoadSaveBlock(m_data);
    }
    m_stage->SyncElements();
}

// FUNCTION: RALLYTROPHY 0x48f260
void ReplayRace::Reset(int)
{
    m_splitsShown = 0;
    tickCount = 0;
    m_time = -3000;
    intro = 1;
    running = 0;
    frozen = 1;
    held = 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->ClearGhosted();
        car->SetReplayMode(2);
        car->ClearPartPositions();
    }
    m_stage->SyncElements();
    m_stage->SetReplayMode(2);
}

// FUNCTION: RALLYTROPHY 0x48f2e0
// One simulation step of dt ms (the replay drives the cars): the physics runs in steps of at most 4 ms.
void ReplayRace::Update(int dt)
{
    ClearGhostedPlayers();
    if (++tickCount >= 10 && startReady) {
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
        // 2026-12-18 (iteration 271): FUN_00417540 is Stage::UpdateAnimal (previous line `m_stage->FUN_00417540(m_players[0], time, dt);`: commit da8e196).
        m_stage->UpdateAnimal(m_players[0], time, dt);
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            ViewManager* camera = m_camera;   // 2026-12-15 (iteration 236): was RaceCamera* (the ViewManager)
            if (camera->target != car) {
                camera = 0;
            }
            car->BeginFrame(camera, time, dt);
        }
        m_stage->SetRace(this);
    }
    for (int done = 0; done < dt;) {
        int step = dt - done;
        if (step > 4) {
            step = 4;
        }
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->Update(step);
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->ghosted) {
                Car* car = m_players[i]->car;
                for (unsigned int j = i + 1; j < m_players.size(); j++) {
                    if (!m_players[j]->ghosted) {
                        car->CollideWithCar(m_players[j]->car);
                    }
                }
            }
        }
        m_stage->StepElements(step);
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->ApplyCarCollisions();
        }
        done += step;
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->car->EndFrame();
        }
    }
    if (!running && !held) {
        m_time = time;
    }
}

// FUNCTION: RALLYTROPHY 0x48f500
// Players that have been flagged long enough and whose car is not in contact with any other unflagged car are reset
// by FUN_00491110(0, 0).
// 2026-12-24 (iteration 342): "flagged" is Player::ghosted, FUN_00491110 is Player::SetGhosted: the ghost state ends.
// History: analysis/history/unk_48f130.md
void RaceMode::ClearGhostedPlayers()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->ghosted && (float)(m_time - player->ghostTime) >= 5000.0f) {
            Car* car = player->car;
            if (!car->stageRef.applied) {
                unsigned int j;
                for (j = 0; j < m_players.size(); j++) {
                    if (j != i && !m_players[j]->ghosted) {
                        CarBody* own = car->body;
                        CarBody* other = m_players[j]->car->body;
                        if (BoxesOverlap(&own->boundsA.a.x, &other->boundsA.a.x, own->local.m, other->local.m, &own->position.x, &other->position.x)) {
                            goto next;
                        }
                    }
                }
                player->SetGhosted(0, 0);
            }
        }
    next:;
    }
}

// FUNCTION: RALLYTROPHY 0x48f5f0
int ReplayRace::RespawnPlayer(Player* player)  // 0x34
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
// SYMBOL: _$E24
typedef void Generated_48f640();

// FUNCTION: RALLYTROPHY 0x48f660
// SYMBOL: _$E23
typedef void Generated_48f660();

// FUNCTION: RALLYTROPHY 0x48f160
// SYMBOL: ??_GReplayRace@@UAEPAXI@Z
typedef void Generated_48f160();
