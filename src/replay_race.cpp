// ReplayRace: the race mode that plays a replay back. Types are in include/race.h.
#include "car.h"
#include "stage.h"
#include "race.h"
#include "basis_matrix.h"
#include "net_session.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <string.h>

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

// Puts every car on its start slot, holds the clock at -3000 ms and loads the stage state of the replay.
// FUNCTION: RALLYTROPHY 0x48f1b0
void ReplayRace::PlaceAtStart(int)  // 0x10
{
    m_splitsShown = 0;
    tickCount = 0;
    m_time = -3000;
    intro = 1;
    running = 0;
    frozen = 1;
    replaying = 1;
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
    m_stage->ResetSignsAndAnimal();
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
    replaying = 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->ClearGhosted();
        car->SetReplayMode(2);
        car->ClearDirt();
    }
    m_stage->ResetSignsAndAnimal();
    m_stage->SetReplayMode(2);
}

// One simulation step of dt ms (the replay drives the cars): the physics runs in steps of at most 4 ms.
// FUNCTION: RALLYTROPHY 0x48f2e0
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
    frozen = m_time < 0 || (!running && !replaying);
    unsigned int i;
    if (!frozen) {
        m_stage->UpdateAnimal(m_players[0], time, dt);
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            ViewManager* camera = m_camera;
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
        m_stage->StepSigns(step);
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
    if (!running && !replaying) {
        m_time = time;
    }
}

// Ends the ghost state of the players that have been ghosts for 5 s, have not hit a car or a sign and whose car does
// not overlap the car of any player that is not a ghost.
// FUNCTION: RALLYTROPHY 0x48f500
// History: analysis/history/replay_race.md
void RaceMode::ClearGhostedPlayers()
{
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->ghosted && (float)(m_time - player->ghostTime) >= 5000.0f) {
            Car* car = player->car;
            if (!car->hitCarOrSign) {
                unsigned int j;
                for (j = 0; j < m_players.size(); j++) {
                    if (j != i && !m_players[j]->ghosted) {
                        CarBody* own = car->body;
                        CarBody* other = m_players[j]->car->body;
                        if (BoxesOverlap(&own->ownBounds.min.x, &other->ownBounds.min.x, own->local.m, other->local.m, &own->position.x, &other->position.x)) {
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

// Reads the replay buffer: its size, then its contents.
// FUNCTION: RALLYTROPHY 0x48f600
void ReplayRace::Load(File* file)
{
    int size;
    file->Read(&size, 4);
    m_data = new BYTE[size];
    file->Read(m_data, size);
}


// FUNCTION: RALLYTROPHY 0x48f640
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x48f660
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x48f160
// SYMBOL: ??_GReplayRace@@UAEPAXI@Z
