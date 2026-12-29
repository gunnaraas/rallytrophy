// Player (0x490950-0x491f7f, class Player, 0x1a88 bytes): one driver of a race with his car, times and results.
// Map: analysis/range-48fe20.md.
#include <string.h>
#include "car.h"
#include "stage.h"
#include "race.h"
#include "net_messages.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "model_triangle_cache.h"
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
#include "config_type.h"
#include "debug_log.h"

// 0x491c10 (cdecl): derive the interpolation slopes between two samples.
void BuildSampleSlopes(SampleBuffer* buffer, PlayerSample* from, PlayerSample* to, int copyFrom);

ConfigKey g_cpuKeys[58] = {   // 0x4ff3e8
    { "Name", CONFIG_STRING },
    { "Nationality", CONFIG_INT },
    { "CarModelNovice", CONFIG_INT },
    { "CarModelFTCNovice", CONFIG_INT },
    { "CarModelIntermediate", CONFIG_INT },
    { "CarModelFTCIntermediate", CONFIG_INT },
    { "CarModelExpert", CONFIG_INT },
    { "CarModelFTCExpert", CONFIG_INT },
    { "Track1Errors", CONFIG_FLOAT },
    { "Track2Errors", CONFIG_FLOAT },
    { "Track3Errors", CONFIG_FLOAT },
    { "Track4Errors", CONFIG_FLOAT },
    { "Track5Errors", CONFIG_FLOAT },
    { "Track1Fatals", CONFIG_FLOAT },
    { "Track2Fatals", CONFIG_FLOAT },
    { "Track3Fatals", CONFIG_FLOAT },
    { "Track4Fatals", CONFIG_FLOAT },
    { "Track5Fatals", CONFIG_FLOAT },
    { "Track1Rate1", CONFIG_FLOAT },
    { "Track1Rate2", CONFIG_FLOAT },
    { "Track1Rate3", CONFIG_FLOAT },
    { "Track1Rate4", CONFIG_FLOAT },
    { "Track1Rate5", CONFIG_FLOAT },
    { "Track1Rate6", CONFIG_FLOAT },
    { "Track1Rate7", CONFIG_FLOAT },
    { "Track1Rate8", CONFIG_FLOAT },
    { "Track2Rate1", CONFIG_FLOAT },
    { "Track2Rate2", CONFIG_FLOAT },
    { "Track2Rate3", CONFIG_FLOAT },
    { "Track2Rate4", CONFIG_FLOAT },
    { "Track2Rate5", CONFIG_FLOAT },
    { "Track2Rate6", CONFIG_FLOAT },
    { "Track2Rate7", CONFIG_FLOAT },
    { "Track2Rate8", CONFIG_FLOAT },
    { "Track3Rate1", CONFIG_FLOAT },
    { "Track3Rate2", CONFIG_FLOAT },
    { "Track3Rate3", CONFIG_FLOAT },
    { "Track3Rate4", CONFIG_FLOAT },
    { "Track3Rate5", CONFIG_FLOAT },
    { "Track3Rate6", CONFIG_FLOAT },
    { "Track3Rate7", CONFIG_FLOAT },
    { "Track3Rate8", CONFIG_FLOAT },
    { "Track4Rate1", CONFIG_FLOAT },
    { "Track4Rate2", CONFIG_FLOAT },
    { "Track4Rate3", CONFIG_FLOAT },
    { "Track4Rate4", CONFIG_FLOAT },
    { "Track4Rate5", CONFIG_FLOAT },
    { "Track4Rate6", CONFIG_FLOAT },
    { "Track4Rate7", CONFIG_FLOAT },
    { "Track4Rate8", CONFIG_FLOAT },
    { "Track5Rate1", CONFIG_FLOAT },
    { "Track5Rate2", CONFIG_FLOAT },
    { "Track5Rate3", CONFIG_FLOAT },
    { "Track5Rate4", CONFIG_FLOAT },
    { "Track5Rate5", CONFIG_FLOAT },
    { "Track5Rate6", CONFIG_FLOAT },
    { "Track5Rate7", CONFIG_FLOAT },
    { "Track5Rate8", CONFIG_FLOAT },
};
char g_cpuIniPath[] = "data/settings/cpu01.ini";  // 0x4ff5b8: the digits are patched in place
char g_trackRateKey[] = "Track1Rate1";  // 0x4ff5d0: the digits are patched in place

// FUNCTION: RALLYTROPHY 0x490950
// Empties both sample rings and sets every time to one before the start of the race.
// History: analysis/history/player.md
void SampleBuffer::Reset()
{
    pendingCount = 0;
    time = -5000;
    timeFrom = -6000;
    timeTo = -6000;
    lastFixTime = -5000;
    lastFix.value[0] = -6000;
    newestFix.value[0] = -6000;
    count = 0;
    interpolating = 0;
    for (int i = 0; i < 32; i++) {
        pending[i].time = -3000;
        received[i].time = -3000;
    }
}

// FUNCTION: RALLYTROPHY 0x4909b0
// SYMBOL: ??0Player@@QAE@HH@Z
// Player created by the session: a remote one is not driven locally.
Player::Player(int a, int remote)
{
    Init();
    id = a;
    if (remote) {
        kind = 2;
        isHost = 0;
        local = 0;
    } else {
        kind = 0;
    }
    DEBUG_LOG("pl type: %i", kind);
}

// FUNCTION: RALLYTROPHY 0x490ae0
// SYMBOL: ??0Player@@QAE@PBGKHH@Z
// Player of a network session member.
Player::Player(const WCHAR* playerName, DWORD playerId, int host, int isLocal)
{
    Init();
    id = playerId;
    isHost = host;
    local = isLocal;
    CopyWideToAnsi(name, playerName, 0x1e);
    kind = 0;
}

// FUNCTION: RALLYTROPHY 0x490b90
// SYMBOL: ??0Player@@QAE@H@Z
Player::Player(int unused)
{
    Init();
    kind = 1;
    isHost = 0;
    local = 0;
}

// FUNCTION: RALLYTROPHY 0x490c30
// SYMBOL: ??0Player@@QAE@W4PlayerKind@@H@Z
// AI opponent: name, nationality, car model and skill tables come from
// data/settings/cpuNN.ini (NN = index, 1-based).
Player::Player(PlayerKind tag, int index)
{
    Init();
    isHost = 0;
    local = 0;
    kind = 3;
    aiTable = new float[50];
    DEBUG_LOG("Create cpu driver");
    g_cpuIniPath[0x11] = '0' + index / 10;
    g_cpuIniPath[0x12] = '0' + index % 10;
    Config config;
    config.Define(g_cpuKeys, 58);
    config.Load(g_cpuIniPath, true, false, 0);
    strcpy(name, config.GetString("Name"));
    nationality = config.GetInt("Nationality");
    if (g_race.ftcRace) {
        switch (g_options.difficulty) {
        case 0: carModel = config.GetInt("CarModelFTCNovice"); break;
        case 2: carModel = config.GetInt("CarModelFTCExpert"); break;
        default: carModel = config.GetInt("CarModelFTCIntermediate"); break;
        }
    } else {
        switch (g_options.difficulty) {
        case 0: carModel = config.GetInt("CarModelNovice"); break;
        case 2: carModel = config.GetInt("CarModelExpert"); break;
        default: carModel = config.GetInt("CarModelIntermediate"); break;
        }
    }
    float* ai = aiTable;
    ai[0] = config.GetFloat("Track1Errors");
    ai[1] = config.GetFloat("Track2Errors");
    ai[2] = config.GetFloat("Track3Errors");
    ai[3] = config.GetFloat("Track4Errors");
    ai[4] = config.GetFloat("Track5Errors");
    ai[5] = config.GetFloat("Track1Fatals");
    ai[6] = config.GetFloat("Track2Fatals");
    ai[7] = config.GetFloat("Track3Fatals");
    ai[8] = config.GetFloat("Track4Fatals");
    ai[9] = config.GetFloat("Track5Fatals");
    float* rate;
    int t;
    for (t = 0, rate = ai + 10; t < 5; t++) {
        g_trackRateKey[5] = '1' + t;
        for (int r = 0; r < 8; r++, rate++) {
            g_trackRateKey[10] = '1' + r;
            *rate = config.GetFloat(g_trackRateKey);
        }
    }
    config.Close();
}

// FUNCTION: RALLYTROPHY 0x490ee0
Player::~Player()
{
    DeleteCriticalSection(&section);
    if (car) {
        delete car;
    }
    delete aiTable;
    if (ai) {
        delete ai;
    }
}

// FUNCTION: RALLYTROPHY 0x490fb0
// Sets the player's name.
void Player::SetName(const char* newName)
{
    strcpy(name, newName);
}
// FUNCTION: RALLYTROPHY 0x490fe0
// Common constructor body: lock, defaults, name "Player 1", result tables.
void Player::Init()
{
    InitializeCriticalSection(&section);
    timeDifference = 0;
    aiTable = 0;
    ai = 0;
    name[0] = 0;
    nationality = 0;
    isHost = 1;
    local = 1;
    active = 1;
    authFlags = 0;
    challengeEnd = 0;
    leaveAnnounced = 1;
    kind = 0;
    id = 0;
    state = 0;
    loadProgress = 0;
    lagLevel = 0;
    sampleAgeLevel = 0;
    remoteMask = 0;
    setupReceived = 0;
    ghosted = 0;
    ghostTime = -60000;
    car = 0;
    carModel = 0;
    splitsPassed = 0;
    finished = 0;
    automaticGears = 1;
    samples.Reset();
    strcpy(name, "Player 1");
    maxSpeed = 0;
    stageTimes = 0;
    minClockOffset = 10000;
    maxClockOffset = 0;
    averageClockOffset = 0;
    reportedClockOffset = 0;
    ResetRallyProgress();
    ClearChampionship();
    place = 0;
    rank = 0;
    savedRank = 0;
    startSlot = 0;
    assignedStartSlot = 0;
    startSlotAssigned = 0;
    int t = 60000;
    int* p = &splitTimes[(0x1888 - 0x1884) / 4];
    do {
        *p = t;
        t += 60000;
        p++;
    } while (t < 0x535020);
}

// FUNCTION: RALLYTROPHY 0x491110
// Sets or clears the ghost state (transparent, no car collisions) with the given time; the player goes on racing.
void Player::SetGhosted(int ghost, int time)
{
    ghosted = ghost;
    if (ghost) {
        ghostTime = time;
    } else {
        ghostTime = -60000;
    }
}

int g_opponentReflectionLimit[5] = {0, 0, 1, 1, 2};  // 0x4ff5dc
int g_opponentEffectLimit[5] = {0, 1, 1, 1, 1};  // 0x4ff5f0

// FUNCTION: RALLYTROPHY 0x491130
// Creates the player's car (not for a player of kind 3) with the detail his kind allows: the cars of other players are
// limited by the g_opponent*Limit tables, a ghost (kind 2) gets no effects. A single arcade race adds an AIDriver.
// History: analysis/history/player.md
void Player::CreateCar()
{
    if (car || kind == 3) {
        return;
    }
    if (g_race.arcadeMode && !g_race.networkGame) {
        ai = new AIDriver(this);
    }

    int a = g_detail.effects, b = g_detail.reflections, mode = 0, flag = 1, index;
    TextureCacheState* setup;
    if (IsLocal()) {
        index = g_detail.player;
        setup = &g_game->textures1;
        mode = 1;
    } else {
        index = g_detail.opponents;
        if (b > g_opponentReflectionLimit[index]) b = g_opponentReflectionLimit[index];
        if (a > g_opponentEffectLimit[index]) a = g_opponentEffectLimit[index];
        setup = &g_game->textures2;
    }
    if (kind == 2) { mode = 4; flag = 0; b = 0; a = 0; setup = 0; }
    Car* c = new Car(setup, carModel, index, b, flag, a, mode);
    car = c;
    c->player = this;
}

// FUNCTION: RALLYTROPHY 0x4912a0
void Player::ResetRaceState()
{
    Lock();
    splitTimes[0] = 0;
    finished = 0;
    samples.Reset();
    for (int i = 0; i < 8; i++) {
        ring[i] = 0;
    }
    ringPos = 0;
    averageClockOffset = 0;
    maxClockOffset = 0;
    minClockOffset = 0;
    reportedClockOffset = 0;
    Unlock();
    Car* c = car;
    c->ResetState();
    if (kind != 2) {
        c->SetTransparent(0);
    }
    c->throttle = 0;
    c->SetBrake(1.0f);
    c->handbrake = 0;
    c->steerAnalog = 0;
    c->analog = 1;
    remoteMask = 0;
    lagLevel = 0;
    sampleAgeLevel = 0;
    ghosted = 0;
    ghostTime = -60000;
}

// FUNCTION: RALLYTROPHY 0x491350
void Player::ClearGhosted()
{
    ghosted = 0;
    ghostTime = -60000;
    if (car) {
        car->SetTransparent(0);
    }
}

// FUNCTION: RALLYTROPHY 0x491370
void Player::ResetStageTimes()
{
    Lock();
    splitTimes[0] = 0;
    finished = 0;
    splitsPassed = 0;
    laps = 0;
    remoteMask = 0;
    lagLevel = 0;
    sampleAgeLevel = 0;
    stagePlace = 0;
    maxSpeed = 0;
    stageTimes = 0;
    for (int i = 0; i < 9; i++) {
        lapTimes[i] = 0;
    }
    int time = 60000;
    int* split = &splitTimes[1];
    do {
        *split = time;
        time += 60000;
        split++;
    } while (time < 0x535020);
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x4913e0
void Player::ResetRallyProgress()
{
    resultCount = 0;
    place = 0;
    memset(results, 0, sizeof results);
    ResetStageTimes();
}

// FUNCTION: RALLYTROPHY 0x491410
void Player::ClearChampionship()
{
    DEBUG_LOG("player::ResetChampionship()");
    points = 0;
    rank = 0;
    savedPoints = 0;
    savedRank = 0;
}

// FUNCTION: RALLYTROPHY 0x491430
void Player::RestoreChampionship()
{
    DEBUG_LOG("restore championship: rank/points %i/%i", savedRank, savedPoints);
    rank = savedRank;
    points = savedPoints;
}

// FUNCTION: RALLYTROPHY 0x491450
void Player::SaveChampionship()
{
    DEBUG_LOG("backup championship: rank/points %i/%i", rank, points);
    savedRank = rank;
    savedPoints = points;
}

// FUNCTION: RALLYTROPHY 0x491470
void Player::Lock()
{
    EnterCriticalSection(&section);
}

// FUNCTION: RALLYTROPHY 0x491480
void Player::Unlock()
{
    LeaveCriticalSection(&section);
}

// FUNCTION: RALLYTROPHY 0x491490
// Handles one network message about this player and returns its length. Types: 0 car state (queued), 1 exact car position,
// 2 split time (also lap and finish), 3 car setup, 4 load progress.
// History: analysis/history/player.md
int Player::HandleMessage(const void* data, int size)
{
    const BYTE* p = (const BYTE*)data;
    int length = size;
    switch (p[1]) {
    case 0:
        splitTimes[0]++;
        QueueSample(p);
        DEBUG_LOG("-RTNET_PCMD_KEYFRAME: id/time [%i / %i]", id, ((const MsgCarState*)p)->state.time);
        return offsetof(MsgCarState, fixType);
    case 1: {
        const MsgCarFix* msg = (const MsgCarFix*)p;
        DEBUG_LOG("-RTNET_PCMD_DAMAGEFRAME: %i / %i", id, msg->fix.value[0]);
        Lock();
        if (msg->fix.value[0] > samples.newestFix.value[0]) {
            samples.newestFix = msg->fix;
        }
        reportedClockOffset = msg->clockOffset;
        Unlock();
        return sizeof(MsgCarFix);
    }
    case 2: {
        const MsgSplit* msg = (const MsgSplit*)p;
        Lock();
        DEBUG_LOG("-RTNET_PCMD_CHECKPOINT %i %i", id, msg->split);
        float distance = msg->maxSpeed;
        splitTimes[1 + msg->split] = msg->time;
        splitsPassed = msg->split + 1;
        maxSpeed = distance;
        Stage* stage = g_race.netRace->m_stage;
        int perSection = stage->splitsPerLap;
        int total = g_race.lapCount * perSection;
        if (splitsPassed % perSection == 0) {
            int sections = laps;
            int delta = msg->time;
            if (sections > 0)
                delta -= splitTimes[sections * perSection];
            lapTimes[sections] = delta;
            laps++;
        }
        if (splitsPassed >= total) {
            int index = stage->stageNumber;
            finished = 1;
            (&stageTimes)[index] = msg->time;
            resultCount = index;
        }
        Unlock();
        return sizeof(MsgSplit);
    }
    case 3:
        Lock();
        DEBUG_LOG("-RTNET_PCMD_SETUP %i", id);
        memcpy(setupMessage, data, sizeof(setupMessage));
        setupReceived = 1;
        Unlock();
        return 8;
    case 4:
        DEBUG_LOG("-RTNET_PCMD_PROGRESS %i: %i", id, p[2]);
        loadProgress = p[2];
        length = 3;
        break;
    }
    return length;
}

// Constants of this file, not shared literals (their own places in .rdata).
static const float K255 = 1.0f / 255; // 0x4e2780
static const float K127 = 1.0f / 127; // 0x4e2784

// FUNCTION: RALLYTROPHY 0x491620
// Queues the sample of a type 0 message: into a free slot of the pending ring, else over the
// oldest slot that is older than the new sample.
void Player::QueueSample(const void* packet)
{
    PlayerSample* sample = (PlayerSample*)&((const MsgCarState*)packet)->state;
    int slot = -1;
    Lock();
    if (samples.pendingCount < 32) {
        slot = samples.pendingCount++;
    } else {
        int oldest = sample->time;
        for (int i = 0; i < 32; i++) {
            int t = samples.pending[i].time;
            if (sample->time > t && t < oldest) {
                oldest = t;
                slot = i;
            }
        }
    }
    if (slot != -1) {
        samples.pending[slot] = *sample;
    }
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x4916a0
// Takes the received samples over, then moves the car up to the newest sample not later than
// `time`, stepping the physics and interpolating in between.
void Player::ApplyReceivedSamples(int time)
{
    Lock();
    int n = samples.pendingCount;
    memcpy(samples.received, samples.pending, sizeof(samples.received));
    samples.count = n;
    BYTE setupPending = setupReceived;
    samples.lastFix = samples.newestFix;
    if (setupPending && car) {
        Car* c = car;
        setupReceived = 0;
        c->LoadTyreDynamics(setupMessage[2]);
        c->SetGearingPreset(setupMessage[3]);
        c->SetSuspensionPreset(setupMessage[4]);
        c->SetBalancePreset(setupMessage[5]);
        c->SetSteeringPreset(setupMessage[6]);
        if (setupMessage[7]) {
            c->RepairBody();
        }
        c->SaveSnapshot(2);
        c->SaveSnapshot(0);
    }
    Unlock();
    int newest = samples.time;
    int latest = newest;
    PlayerSample* best = 0;
    for (int i = 0; i < samples.count; i++) {
        PlayerSample* s = &samples.received[i];
        if (s->time > latest) {
            latest = s->time;
        }
        if (s->time > newest && s->time <= time) {
            newest = s->time;
            best = s;
        }
    }
    if (latest != samples.time) {
        int delta = time - latest;
        ring[ringPos] = delta;
        ringPos = (ringPos + 1) & 7;
        averageClockOffset = 0;
        for (int i = 0; i < 8; i++) {
            averageClockOffset += ring[i];
        }
        averageClockOffset = averageClockOffset >> 3;
        if (delta > maxClockOffset) {
            maxClockOffset = delta;
        }
        if (delta < minClockOffset) {
            minClockOffset = delta;
        }
    }
    if (best) {
        int sent = best->ghostTime;
        int age = time - sent;
        remoteMask = best->remoteMask;
        int limit = 60000;
        if (ghosted) {
            limit = time - ghostTime;
        }
        if ((float)age < 5000.0f && age < limit) {
            SetGhosted(1, sent);
        }
        samples.time = newest;
        car->SuspendEffects();
        car->SetState(best);
        int dt = time - newest;
        if (dt > 300) {
            dt = 300;
            SetGhosted(1, time);
        }
        int step = dt >> 4;
        if (step <= 4) {
            step = 4;
        } else {
            step = step >= 12 ? 12 : 8;
        }
        if (dt > 0) {
            car->BeginFrame(0, newest, dt);
            for (int done = 0; done < dt; ) {
                int chunk = dt - done;
                if (chunk > step) {
                    chunk = step;
                }
                InterpolateInput(newest + done);
                car->Update(chunk);
                done += chunk;
            }
            car->EndFrame();
        }
        car->ResumeEffects();
    }
    if (samples.lastFix.value[0] > samples.lastFixTime) {
        samples.lastFixTime = samples.lastFix.value[0];
        car->SetState2(&samples.lastFix);
    }
}

#define CLAMP01(v) \
    if (*(int*)&(v) < 0) (v) = 0.0f; \
    else if (*(int*)&(v) > 0x3f800000) (v) = 1.0f;

// FUNCTION: RALLYTROPHY 0x491950
// Sets the car's steering/throttle inputs for the time `t` by interpolating (or extrapolating)
// the two received samples around it.
void Player::InterpolateInput(int t)
{
    int nextTime = t + 1500;
    int i;
    PlayerSample* cur = 0;
    PlayerSample* prev = 0;
    PlayerSample* next = 0;
    int latest, before;
    latest = before = -999999;
    for (i = 0; i < samples.count; i++) {
        PlayerSample* s = &samples.received[i];
        int st = s->time;
        if (st > t) {
            if (st < nextTime) {
                nextTime = st;
                next = s;
            }
        } else if (st > latest) {
            if (cur && latest > before) {
                before = latest;
                prev = cur;
            }
            latest = st;
            cur = s;
        }
        if (st < latest && st > before) {
            before = st;
            prev = s;
        }
    }
    if (!cur || !prev) {
        return;
    }
    if (next) {
        if (!samples.interpolating || samples.timeFrom != latest || samples.timeTo != nextTime) {
            BuildSampleSlopes(&samples, cur, next, 1);
            samples.timeFrom = latest;
            samples.timeTo = nextTime;
            samples.interpolating = 1;
        }
    } else if (samples.timeTo != before || samples.timeFrom != latest) {
        BuildSampleSlopes(&samples, prev, cur, 0);
        short word = cur->steerRate;
        samples.timeFrom = latest;
        samples.timeTo = before;
        samples.interpolating = 0;
        float direction = (float)word * (1.0f / 16383);
        samples.line[4].slope = direction * (1.0f / 128);
    }
    t -= samples.timeFrom;
    float dt = (float)t;
    float v0 = dt * samples.line[0].slope + samples.line[0].offset;
    float v1 = dt * samples.line[1].slope + samples.line[1].offset;
    float v2 = dt * samples.line[2].slope + samples.line[2].offset;
    float v3 = dt * samples.line[3].slope + samples.line[3].offset;
    float v4 = dt * samples.line[4].slope + samples.line[4].offset;
    if (*(int*)&v0 < 0) {
        v0 = 0.0f;
    } else if (*(int*)&v0 > 0x3f800000) {
        v0 = 1.0f;
    }
    CLAMP01(v1)
    CLAMP01(v2)
    CLAMP01(v3)
    if (v4 > 1.0f) {
        v4 = 1.0f;
    } else if (v4 < -1.0f) {
        v4 = -1.0f;
    }
    Car* c = car;
    c->throttle = v0;
    c->SetBrake(v1);
    float t2 = v2;
    float t3 = v3;
    c->handbrake = t2;
    c->steerAnalog = v4;
    c->drivetrain.clutch = t3;
    c->analog = 1;
}

// FUNCTION: RALLYTROPHY 0x491c10
// Convert the biased field in two steps (`float a4 = value[4] - 128; a4 *= K127;`, both samples) plus a float `dt`.
// Turns the u8 fields of two samples into per-field slopes (per ms) and offsets. cdecl.
// History: analysis/history/player.md
void BuildSampleSlopes(SampleBuffer* buffer, PlayerSample* from, PlayerSample* to, int copyFrom)
{
    float dt = to->time - from->time;
    float inv = 1.0f / dt;
    float a0 = from->controls[0] * K255;
    float a1 = from->controls[1] * K255;
    float a2 = from->controls[2] * K255;
    float a3 = from->controls[3] * K255;
    float a4 = from->controls[4] - 128; a4 *= K127;
    float b0 = to->controls[0] * K255;
    float b1 = to->controls[1] * K255;
    float b2 = to->controls[2] * K255;
    float b3 = to->controls[3] * K255;
    float b4 = to->controls[4] - 128; b4 *= K127;
    float s0 = (b0 - a0) * inv;
    float s1 = (b1 - a1) * inv;
    float s2 = (b2 - a2) * inv;
    float s3 = (b3 - a3) * inv;
    float s4 = (b4 - a4) * inv;
    buffer->line[0].slope = s0;
    buffer->line[1].slope = s1;
    buffer->line[2].slope = s2;
    buffer->line[3].slope = s3;
    buffer->line[4].slope = s4;
    if (copyFrom) {
        buffer->line[0].offset = a0;
        buffer->line[1].offset = a1;
        buffer->line[2].offset = a2;
        buffer->line[3].offset = a3;
        buffer->line[4].offset = a4;
    } else {
        buffer->line[0].offset = b0;
        buffer->line[1].offset = b1;
        buffer->line[2].offset = b2;
        buffer->line[3].offset = b3;
        buffer->line[4].offset = b4;
    }
}

// FUNCTION: RALLYTROPHY 0x491df0
void Player::UpdateAI(float dt, int local)
{
    ai->Update(dt, local);
}

// FUNCTION: RALLYTROPHY 0x491e10
AiPath* Player::GetAiPath()
{
    return car->stage->aiPath;
}

// Computes the stage times of a simulated opponent from its skill table. Each of the ten splits is the reference time plus
// the spread scaled by (1 - skill) and by a random error, with a chance of `fatal` percent up to 4095 ms more, rounded
// down to 10 ms; the times are summed up. target[i] is written out twice, which raises its use weight in VC6.
// FUNCTION: RALLYTROPHY 0x491e20
void Player::SimulateStageTimes(Stage* stage)
{
    int rally = stage->trackNumber;
    finished = 1;
    laps = 1;
    int* base = stage->aiBaseTimes;
    int index = stage->stageNumber;
    resultCount = index;
    int* target = stage->aiTimeSpread;
    float* ai = aiTable;
    splitsPassed = 10;
    // The original divides (the constant has its own place in .rdata, 0x4e15c8: VC6 names an unrounded reciprocal
    // differently).
    float skill = ai[rally * 8 + index + 1] / 100.0f;
    float error = ai[rally - 1] / 100.0f;
    float fatal = ai[rally + 4] * 163.84f;
    int fatalLimit = FloatToInt(fatal);
    float rest = 1.0f - skill;
    int i;
    for (i = 0; i < 10; i++) {
        float t = (float)target[i];
        float r = (float)(rand() & 0x3ff) * (1.0f / 1023);
        t = r * (float)target[i] * error + ((float)base[i] + t * rest);
        if ((rand() & 0x3fff) < fatalLimit) {
            t += (float)(rand() & 0xfff);
        }
        int rounded = FloatToInt(t);
        splitTimes[1 + i] = rounded - rounded % 10;
        if (i > 0) {
            splitTimes[1 + i] += splitTimes[i];
        }
    }
    (&stageTimes)[index] = splitTimes[10];
}

// FUNCTION: RALLYTROPHY 0x491f70
int Player::GetStageTime()
{
    return (&stageTimes)[resultCount];
}


// Compiler-generated functions.

// FUNCTION: RALLYTROPHY 0x490a60
// SYMBOL: ??1SampleBuffer@@QAE@XZ
// Implicit destructor of SampleBuffer (destroys both sample rings); every caller inlines it.

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x491f80
// SYMBOL: _$E23

// FUNCTION: RALLYTROPHY 0x491fa0
// SYMBOL: _$E22
