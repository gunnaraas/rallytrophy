// Single-player race mode SingleRace (0x4807d0-0x48138f, vtable 0x4e23ac): the
// race-mode class for a normal race. It derives from RaceMode (base ctor
// 0x485bb0, dtor 0x485da0) like the network race mode.
#include "unk_45e480.h"
#include "stage.h"
#include "unk_481390.h"
#include "basis_matrix.h"
#include "rallytrophy.h"
#include <stdlib.h>
#include <math.h>
#include "debug_log.h"

// A 3D point with an empty destructor and a member-wise (float by float) copy constructor.
class Pos3 {
public:
    Pos3() {}
    Pos3(const Pos3& o) { x = o.x; y = o.y; z = o.z; }
    ~Pos3() {}
    Pos3& operator-=(const Vec3& o)
    {
        x -= o.x;
        y -= o.y;
        z -= o.z;
        return *this;
    }
    float Length() const { return (float)sqrt(x * x + y * y + z * z); }
    float x, y, z;
};

// FUNCTION: RALLYTROPHY 0x4807d0
SingleRace::SingleRace()
{
    m_splitsShown = 0;
    tyreDynamics = 0;
    warmupTicks = 0;
    g_race.netRace = (NetRace*)this; // the global is typed for NetRace in this header
}

// FUNCTION: RALLYTROPHY 0x480820
SingleRace::~SingleRace()
{
}

// FUNCTION: RALLYTROPHY 0x480830
// Starts a race: countdown time -3000 ms, intro on, race frozen; resets every car and AI, puts each car on its
// start slot, makes every AI driver listen to the other players and finally sets the stage's lap count.
void SingleRace::PlaceAtStart(int mode)  // 0x10
{
    unsigned int i, j, k;
    m_splitsShown = 0;
    warmupTicks = 0;
    m_time = -3000;
    intro = 1;
    running = 0;
    frozen = 1;
    held = mode;
    for (i = 0; i < m_players.size(); i++) {
        m_players[i]->ai->Reset();
    }
    if (!mode) {
        startReady = 0;
    }
    for (i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->EmptyStub();
        car->PlaceAt(m_stage->starts[m_players[i]->startSlot], BasisMatrix::identity);
        car->SetReplayMode(0);
        m_players[i]->segmentIndex = -1;
        m_players[i]->ResetRaceState();
        if (!mode) {
            m_players[i]->ResetStageTimes();
        }
        if (!m_players[i]->local) {
            for (j = 0; j < m_players.size(); j++) {
                if (i != j) {
                    m_players[i]->ai->AddListener(m_players[j]);
                }
            }
        }
    }
    m_stage->SyncElements();
    for (k = 0; k < m_players.size(); k++) {
        m_players[k]->car->LoadTyreDynamics(tyreDynamics);
        m_players[k]->ai->SetSkill(m_stage->trackNumber - 1);
    }
}

// PE transcription preserves the original reset-store and player-loop scheduling.
// FUNCTION: RALLYTROPHY 0x4809d0
void SingleRace::Reset(int mode)
{
    m_splitsShown = 0;
    warmupTicks = 0;
    m_time = -3000;
    intro = 1;
    running = 0;
    frozen = 1;
    held = mode;
    int state = (mode != 0) + 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->ClearGhosted();
        car->SetReplayMode(state);
        car->ClearPartPositions();
    }
    m_stage->SyncElements();
}

// FUNCTION: RALLYTROPHY 0x480a50
// One race tick: advances the clock (the race starts once running is set, after 10 ticks), then runs the cars in
// steps of at most 4 ms (player input, collisions between unflagged cars, stage update) and finally lets finished
// non-local players do their end handling.
void SingleRace::Update(int dt)
{
    unsigned int i, j;
    ClearGhostedPlayers();
    warmupTicks++;
    if (warmupTicks >= 10 && startReady) {
        running = 1;
    }
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || !running) {
        intro = 0;
    }
    frozen = m_time < 0 || (!running && !held);
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            ViewManager* camera = m_camera;   // 2026-12-15 (iteration 236): was RaceCamera* (the ViewManager)
            if (camera->target != car) {
                camera = 0;
            }
            if (!held) {
                int skip = frozen;
                if (m_players[i]->finished) {
                    skip = 1;
                }
                if (car) {
                    car->skipInput = skip;
                    car->BeginFrame(camera, time, dt);
                }
            } else {
                car->BeginFrame(camera, time, dt);
            }
        }
        m_stage->SetRace(this);
    }
    for (int done = 0; done < dt; ) {
        int step = dt - done;
        if (step > 4) {
            step = 4;
        }
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            if (m_players[i] != m_localPlayer) {
                if (!held) {
                    m_players[i]->UpdateAI((float)step, 0);
                }
            } else {
                if (!held) {
                    m_players[i]->UpdateAI((float)step, 1);
                }
            }
            car->Update(step);
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->ghosted) {
                Car* car = m_players[i]->car;
                for (j = i + 1; j < m_players.size(); j++) {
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
            Player* player = m_players[i];
            player->car->EndFrame();
            if (player->finished && player != m_localPlayer) {
                player->SetGhosted(1, m_time);
            }
        }
    }
    if (!running && !held) {
        m_time = time;
    }
}

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"

// FUNCTION: RALLYTROPHY 0x480ce0
// Estimates the stage time of every player still driving: distance along the stage interpolated between the
// nearest checkpoints.
// Has an __asm block (ebp frame); `before += progress` at the end of each of the three branches; restored 1.00
// debug-log calls are byte-neutral.
// History: analysis/history/unk_4807d0.md
void SingleRace::FinishRace()  // 0x18
{
    unsigned int i;
    DEBUG_LOG("finish race");
    Stage* stage = m_stage;
    int count = stage->checkpointCount;
    if (count < 1) {
        return;
    }
    int last = count - 1;
    float closing = (stage->GetCheckpoint(last)->position - stage->GetCheckpoint(0)->position).Length();
    int rally = g_race.lapCount;
    float total = closing + stage->GetCheckpoint(last)->distance;
    float scaled = rally * total;
    DEBUG_LOG("laplen/totlen: %f/%f", total, scaled);
    for (i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        int finished = player->finished;
        if (finished || player->roundState != 1) {
            continue;
        }
        CarBody* body = player->car->body;
        Pos3 position;
        position.x = body->position.x;
        position.y = body->position.y;
        position.z = body->position.z;
        int laps = player->laps;
        float before = laps * total;
        DEBUG_LOG("lapped dist: %f", before);
        int index = stage->NearestCheckpoint((Vec3*)&position, 0)->index;
        int next = index + 1;
        int prev = index - 1;
        Pos3 a = position;
        Pos3 b = a;
        float progress;
        float span;
        if (index != 0 && index != last) {
            a -= stage->GetCheckpoint(prev)->position;
            b -= stage->GetCheckpoint(next)->position;
            float d1 = a.Length();
            float d2 = b.Length();
            progress = stage->GetCheckpoint(next)->distance;
            progress -= stage->GetCheckpoint(prev)->distance;
            DEBUG_LOG("rp distance: %f", progress);
            progress *= d1 / (d2 + d1);
            DEBUG_LOG("modulated: %f", progress);
            progress += stage->GetCheckpoint(prev)->distance;
            DEBUG_LOG("this lap len: %f", progress);
            before += progress;
        } else if (player->splitsPassed % 10 < 2) {
            span = closing + stage->GetCheckpoint(1)->distance;
            a -= stage->GetCheckpoint(last)->position;
            b -= stage->GetCheckpoint(1)->position;
            float d1 = a.Length();
            float d2 = b.Length();
            span *= d2 / (d1 + d2);
            progress = stage->GetCheckpoint(1)->distance - span;
            if (progress < 0.0f) {
                progress = 0.0f;
            }
            before += progress;
        } else {
            prev = last - 1;
            float base = stage->GetCheckpoint(prev)->distance;
            span = closing + stage->GetCheckpoint(last)->distance - stage->GetCheckpoint(prev)->distance;
            a -= stage->GetCheckpoint(prev)->position;
            b -= stage->GetCheckpoint(0)->position;
            float d1 = a.Length();
            progress = d1 / (b.Length() + d1) * span + base;
            if (progress > total) {
                progress = total;
            }
            before += progress;
        }
        DEBUG_LOG("driven dist: %f", before);
        int rounded = FloatToInt(scaled / before * m_time);
        stage = m_stage;
        ((int*)&player->stageTimes)[stage->stageNumber] = rounded;
        player->laps = g_race.lapCount;
        player->resultCount = stage->stageNumber;
        player->finished = 1;
    }
    DEBUG_LOG("finish done");
}

// FUNCTION: RALLYTROPHY 0x481120
// Draws the race scene (seven draw passes of the base class).
void SingleRace::Draw()
{
    DrawBars();
    DrawRaceTime();
    DrawLapCounter();
    DrawBarsLeft();
    DrawLapTimes();
    DrawPosition();
    UpdateSplit();
}

// FUNCTION: RALLYTROPHY 0x481160
// Finishes a player who has not finished yet: marks the finish time and sends the car back to the checkpoint
// three before its current one (wrapping). Returns 1 when the player was handled.
int SingleRace::RespawnPlayer(Player* player)  // 0x34
{
    int result = 0;
    if (!player->finished) {
        Car* car = player->car;
        int lap = car->checkpoint - 3;
        if (lap < 0) {
            lap += m_stage->checkpointCount;
        }
        player->SetGhosted(1, m_time);
        car->RespawnAtIndex(lap);
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4811b0
// Stores unk844, which Slot4 later passes to every car (FUN_00465e90).
void SingleRace::SetTyreDynamics(int value)
{
    tyreDynamics = value;
}

// FUNCTION: RALLYTROPHY 0x4811c0
// Assigns the start slots: by the previous result when there is one, else in order and then shuffled.
void SingleRace::SendGrid(int newRace)
{
    unsigned int i;
    if (!newRace && (m_players[0]->place || m_players[0]->rank)) {
        unsigned int count = m_players.size();
        if (m_players[0]->place) {
            for (i = 0; i < m_players.size(); i++) {
                m_players[i]->startSlot = count - m_players[i]->place + 1;
            }
        } else {
            for (i = 0; i < m_players.size(); i++) {
                m_players[i]->startSlot = count - m_players[i]->rank + 1;
            }
        }
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->assignedStartSlot = m_players[i]->startSlot;
        }
    } else {
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->startSlot = i + 1;
        }
        for (i = 0; i < m_players.size(); i++) {
            int saved = m_players[i]->startSlot;
            unsigned int j = rand() % m_players.size();
            if (j != i) {
                m_players[i]->startSlot = m_players[j]->startSlot;
                m_players[j]->startSlot = saved;
            }
        }
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->assignedStartSlot = m_players[i]->startSlot;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x480800
// SYMBOL: ??_GSingleRace@@UAEPAXI@Z
// SingleRace scalar deleting destructor
typedef void Generated_480800();

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x481360
// SYMBOL: _$E24
typedef void Generated_481360();

// FUNCTION: RALLYTROPHY 0x481380
// SYMBOL: _$E23
typedef void Generated_481380();
