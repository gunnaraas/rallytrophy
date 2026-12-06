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
    unk848 = 0;
    DAT_00501450 = (NetRace*)this; // the global is typed for NetRace in this header
}

// FUNCTION: RALLYTROPHY 0x480820
SingleRace::~SingleRace()
{
}

// FUNCTION: RALLYTROPHY 0x480830
void SingleRace::Slot4(int mode)
{
    unsigned int i, j, k;
    unk7a8 = 0;
    unk848 = 0;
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
    unk848 = 0;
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
void SingleRace::Update(int dt)
{
    unsigned int i, j, k;
    FUN_0048f500();
    unk848++;
    if (unk848 >= 10 && unk44) {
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
                    car->unk1334 = skip;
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
// Was: NONMATCHING, 1069 vs 1076 bytes; logic complete. The ebp frame, the stack copies of the two ints before
// fild and the fistp come out as in the original (the function has an __asm block). Remaining
// differences: stack slot numbering, the first copy of the body position (this build adds 0x14
// to the pointer first), and the vector arithmetic of branches 2/3 which the original keeps in
// FPU registers.
// Tried 2026-10-30 night: member-wise copies of position/a/b, named la plus a progress temp in branch 2 (149 -> 91 insns), next/prev inline, declaration hoisting, permuter; still differs: stack slot order (next/before/closing), branch 2 evaluates b.Length() before a.Length() and stores them, and lea/test scheduling after NearestCheckpoint.
// Re-pass 2026-11-01 (91 -> 47 insns): doubles la/lb keep both lengths on the FPU, span reuses the dead next slot (float& alias), duplicate FUN_00414fb0(1) call removed, branch 3 subtracts b before a.Length(); still differs: stack slot order of stage/i/closing/before/d2 and i/eax register swap, declaration order has no effect.
// Pass 2026-11-16 (r21, 47 insns unchanged): no source gain; i stays in eax (orig ecx), tried int/unsigned i, unused j/k removal, ++i, while loop, != bound, prev/next/a/b statement orders (96-98 bytes but 48-55 insns), swapped 1a1c/1a50 stores, hoisted stageCount.
// 2026-11-18: `Pos3 a = position;` (copy ctor) plus member-wise b: 100 -> 81 bytes at exact size 1076. Failed: both copy-ctor (1070 bytes), b by ctor/helper/from a (no gain), next/prev reorders (88-100), if-condition spellings, i=0/accumulator/pointer-local forms for `total` (xor stays after fadd; accumulator puts it after fld but frees eax so i stays in eax, 80 bytes but x87 order differs). Remaining: i in eax not ecx (xor must land between fld and fadd while eax live), test/BYTE-state after b copy, slot numbering.
// 2026-12-05 (rung 10): 81 -> 49 bytes at 1076. Evidence: the 1.00 build prints progress after each of three statements in branch 1 (`progress = next distance; progress -= prev distance; progress *= ratio; progress += prev distance`), which puts progress in the original's slot; the original sets EH state 2 after b's stores and re-reads the source floats, i.e. a user copy constructor (`Pos3(const Pos3&)` float by float) with `Pos3 a = position; Pos3 b = a;` (fixes the test/BYTE hunk); fld/fistp through the house FloatToInt helper instead of a raw __asm block (same code). Left: i lives in eax (orig ecx; begin pointer gets eax there) and `before` shares the FloatToInt argument slot (orig: own slot -0x24, argument shares d2's -0x34). Failed: reused counter (rally/int n), size() > i, begin()[i], break/while/nested-if loop forms, i = 0 hoisted, natural float span locals (72; the next-slot alias is still needed), loop-scope d1/d2 or one shared temp for d2/estimate (worse), before +=/2-step/cast forms, Laps(int, float) helper (1072), Fraction helper (159+).
// 2026-12-05 (rung 10, second pass): 49 -> 0, exact. The eight 1.00 debug-log calls restored (no byte change on their own). Levers: (1) `before += progress` at the end of each of the three branches instead of once after them: VC6 orders the frame slots by reference count before it tail-merges the three copies, which gives `before` its own slot -0x24 and leaves the FloatToInt argument in the d2 temp slot; 1.00 agrees (after the join it stores `before` with fstp and reloads it for the 'driven dist' log, where the in-block logs use fst). (2) `int finished = player->unk30;` as a named local takes eax first, so the loop counter gets ecx. With those in place the older steering went: a plain loop-scope `float span` (was a float& alias on next), `prev = last - 1;` as a statement, float d1/d2 in branch 2 (were doubles).
// Estimates the stage time of every player who is still driving: the distance along
// the stage is interpolated between the nearest checkpoints.
void SingleRace::Slot6()
{
    unsigned int i, j, k;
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
        ((int*)&player->unk1a24)[stage->stageCount] = rounded;
        player->unk1a1c = DAT_00501468;
        player->unk1a50 = stage->stageCount;
        player->unk30 = 1;
    }
    DEBUG_LOG("finish done");
}

// FUNCTION: RALLYTROPHY 0x481120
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
void SingleRace::SetUnk844(int value)
{
    unk844 = value;
}

// FUNCTION: RALLYTROPHY 0x4811c0
// Assigns the start slots: by the previous result when there is one, else in order and then shuffled.
void SingleRace::SendGrid(int newRace)
{
    unsigned int i, j, k;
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
