// Single-player race mode SingleRace (0x4807d0-0x48138f, vtable 0x4e23ac): the
// race-mode class for a normal race. It derives from RaceMode (base ctor
// 0x485bb0, dtor 0x485da0) like the network race mode.
#include "unk_481390.h"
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
    unk7a8 = 0;
    unk844 = 0;
    warmupTicks = 0;
    DAT_00501450 = (NetRace*)this; // the global is typed for NetRace in this header
}

// FUNCTION: RALLYTROPHY 0x480820
SingleRace::~SingleRace()
{
}

// FUNCTION: RALLYTROPHY 0x480830
// Starts a race: countdown time -3000 ms, intro on, race frozen; resets every car and AI, puts each car on its
// start slot, makes every AI driver listen to the other players and finally sets the stage's lap count.
void SingleRace::Slot4(int mode)
{
    unsigned int i, j, k;
    unk7a8 = 0;
    warmupTicks = 0;
    m_time = -3000;
    intro = 1;
    *(volatile int*)&running = 0; // scheduling barrier: puts the begin-pointer load before the frozen store
    frozen = 1;
    held = mode;
    for (i = 0; i < m_players.size(); i++) {
        m_players[i]->ai->FUN_0049ba70();
    }
    if (!mode) {
        unk44 = 0;
    }
    for (i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->FUN_0048e660();
        car->FUN_0045cc30(&m_stage->starts[m_players[i]->startSlot], DAT_0057b980);
        car->FUN_004654f0(0);
        m_players[i]->unk1a7c = -1;
        m_players[i]->FUN_004912a0();
        if (!mode) {
            m_players[i]->FUN_00491370();
        }
        if (!m_players[i]->local) {
            for (j = 0; j < m_players.size(); j++) {
                if (i != j) {
                    m_players[i]->ai->AddListener(m_players[j]);
                }
            }
        }
    }
    m_stage->FUN_00411260();
    for (k = 0; k < m_players.size(); k++) {
        m_players[k]->car->FUN_00465e90(unk844);
        m_players[k]->ai->FUN_0049f790(m_stage->unk0 - 1);
    }
}

// PE transcription preserves the original reset-store and player-loop scheduling.
// FUNCTION: RALLYTROPHY 0x4809d0
void SingleRace::Reset(int mode)
{
    unk7a8 = 0;
    warmupTicks = 0;
    m_time = -3000;
    intro = 1;
    *(volatile int*)&running = 0; // fakematch: scheduling barrier, orders the player-vector load before the frozen store
    frozen = 1;
    held = mode;
    int state = (mode != 0) + 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->FUN_00491350();
        car->FUN_004654f0(state);
        car->FUN_00469e20();
    }
    m_stage->FUN_00411260();
}

// FUNCTION: RALLYTROPHY 0x480a50
// One race tick: advances the clock (the race starts once running is set, after 10 ticks), then runs the cars in
// steps of at most 4 ms (player input, collisions between unflagged cars, stage update) and finally lets finished
// non-local players do their end handling.
void SingleRace::Update(int dt)
{
    unsigned int i, j;
    FUN_0048f500();
    warmupTicks++;
    if (warmupTicks >= 10 && unk44) {
        running = 1;
    }
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || ((volatile SingleRace*)this)->running == 0) {
        intro = 0;
    }
    frozen = m_time < 0 || (!running && !held);
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            Car* car = m_players[i]->car;
            RaceCamera* camera = m_camera;
            if (camera->target != car) {
                camera = 0;
            }
            if (!held) {
                int skip = frozen;
                if (m_players[i]->unk30) {
                    skip = 1;
                }
                if (car) {
                    car->skipInput = skip;
                    car->FUN_0045b2c0(camera, time, dt);
                }
            } else {
                car->FUN_0045b2c0(camera, time, dt);
            }
        }
        m_stage->FUN_004112a0(this);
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
                    m_players[i]->FUN_00491df0((float)step, 0);
                }
            } else {
                if (!held) {
                    m_players[i]->FUN_00491df0((float)step, 1);
                }
            }
            car->FUN_0045b900(step);
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->flagged) {
                Car* car = m_players[i]->car;
                for (j = i + 1; j < m_players.size(); j++) {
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
            Player* player = m_players[i];
            player->car->FUN_0045b390();
            if (player->unk30 && player != m_localPlayer) {
                player->FUN_00491110(1, m_time);
            }
        }
    }
    if (!running && !held) {
        m_time = time;
    }
}

// Float to int with the x87 default rounding (inline assembler, as in the original).
inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

// FUNCTION: RALLYTROPHY 0x480ce0
// Estimates the stage time of every player still driving: distance along the stage interpolated between the
// nearest checkpoints.
// Has an __asm block (ebp frame); `before += progress` at the end of each of the three branches; restored 1.00
// debug-log calls are byte-neutral.
// History: analysis/history/unk_4807d0.md
void SingleRace::Slot6()
{
    unsigned int i;
    DEBUG_LOG("finish race");
    Stage* stage = m_stage;
    int count = stage->unka04;
    if (count < 1) {
        return;
    }
    int last = count - 1;
    float closing = (stage->FUN_00414fb0(last)->position - stage->FUN_00414fb0(0)->position).Length();
    int rally = DAT_00501468;
    float total = closing + stage->FUN_00414fb0(last)->distance;
    float scaled = rally * total;
    DEBUG_LOG("laplen/totlen: %f/%f", total, scaled);
    for (i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        int finished = player->unk30;
        if (finished || player->unk40 != 1) {
            continue;
        }
        CarBody* body = player->car->body;
        Pos3 position;
        position.x = body->position[0];
        position.y = body->position[1];
        position.z = body->position[2];
        int laps = player->unk1a1c;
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
            a -= stage->FUN_00414fb0(prev)->position;
            b -= stage->FUN_00414fb0(next)->position;
            float d1 = a.Length();
            float d2 = b.Length();
            progress = stage->FUN_00414fb0(next)->distance;
            progress -= stage->FUN_00414fb0(prev)->distance;
            DEBUG_LOG("rp distance: %f", progress);
            progress *= d1 / (d2 + d1);
            DEBUG_LOG("modulated: %f", progress);
            progress += stage->FUN_00414fb0(prev)->distance;
            DEBUG_LOG("this lap len: %f", progress);
            before += progress;
        } else if (player->unk1a18 % 10 < 2) {
            span = closing + stage->FUN_00414fb0(1)->distance;
            a -= stage->FUN_00414fb0(last)->position;
            b -= stage->FUN_00414fb0(1)->position;
            float d1 = a.Length();
            float d2 = b.Length();
            span *= d2 / (d1 + d2);
            progress = stage->FUN_00414fb0(1)->distance - span;
            if (progress < 0.0f) {
                progress = 0.0f;
            }
            before += progress;
        } else {
            prev = last - 1;
            float base = stage->FUN_00414fb0(prev)->distance;
            span = closing + stage->FUN_00414fb0(last)->distance - stage->FUN_00414fb0(prev)->distance;
            a -= stage->FUN_00414fb0(prev)->position;
            b -= stage->FUN_00414fb0(0)->position;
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
        ((int*)&player->stageTimes)[stage->stageCount] = rounded;
        player->unk1a1c = DAT_00501468;
        player->unk1a50 = stage->stageCount;
        player->unk30 = 1;
    }
    DEBUG_LOG("finish done");
}

// FUNCTION: RALLYTROPHY 0x481120
// Draws the race scene (seven draw passes of the base class).
void SingleRace::Draw()
{
    FUN_00487200();
    FUN_004877a0();
    FUN_00487b50();
    FUN_004873b0();
    FUN_00487e00();
    FUN_004880f0();
    FUN_00488420();
}

// FUNCTION: RALLYTROPHY 0x481160
// Finishes a player who has not finished yet: marks the finish time and sends the car back to the checkpoint
// three before its current one (wrapping). Returns 1 when the player was handled.
int SingleRace::Slot13(Player* player)
{
    int result = 0;
    if (!player->unk30) {
        Car* car = player->car;
        int lap = car->unk1f120 - 3;
        if (lap < 0) {
            lap += m_stage->unka04;
        }
        player->FUN_00491110(1, m_time);
        car->FUN_00468980(lap);
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4811b0
// Stores unk844, which Slot4 later passes to every car (FUN_00465e90).
void SingleRace::SetUnk844(int value)
{
    unk844 = value;
}

// FUNCTION: RALLYTROPHY 0x4811c0
// Assigns the start slots: by the previous result when there is one, else in order and then shuffled.
void SingleRace::SendGrid(int newRace)
{
    unsigned int i;
    if (!newRace && (m_players[0]->unk1a5c || m_players[0]->unk1a60)) {
        unsigned int count = m_players.size();
        if (m_players[0]->unk1a5c) {
            for (i = 0; i < m_players.size(); i++) {
                m_players[i]->startSlot = count - m_players[i]->unk1a5c + 1;
            }
        } else {
            for (i = 0; i < m_players.size(); i++) {
                m_players[i]->startSlot = count - m_players[i]->unk1a60 + 1;
            }
        }
        for (i = 0; i < m_players.size(); i++) {
            m_players[i]->unk1a70 = m_players[i]->startSlot;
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
            m_players[i]->unk1a70 = m_players[i]->startSlot;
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
// SYMBOL: _$E23
typedef void Generated_481360();

// FUNCTION: RALLYTROPHY 0x481380
// SYMBOL: _$E22
typedef void Generated_481380();
