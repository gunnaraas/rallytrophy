// Network race mode (0x481390-0x4843df): race-mode class for network games.
#include "car.h"
#include "stage.h"
#include "race.h"
#include "basis_matrix.h"
#include "net_messages.h"
#include "gamespy.h"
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
#include "dplay8.h"
#include <stdlib.h>
#include <string.h>
// ComparePlayersTotal (0x482850) sits between 0x4825d0 and 0x4828d0 of this file in the original.
#include "debug_log.h"

extern char g_randomName[];            // RandomName buffer [0x564718]
extern int g_compareSplitColumn;               // column compared by ComparePlayersBySplit [0x564754]
extern Player* g_gridPlayers[];         // grid order buffer [0x56473c]
extern const int g_kickoutLimits[7];       // lag limit (ms) per GameOptions::kickoutTime 0..6 [0x4e2424]
void ServiceCallback(int, int status, const char*, void* instance); // 0x483980 (gcd_authenticate_user callback; instance is the Player)

// Nothing reads it.
int g_unusedNetworkRace = 1;  // 0x4fe6a0

// Inline: the original keeps this body beside the identical out-of-line one at 0x485ad0, which the linker would fold otherwise.
inline int ComparePlayersTotal(const void* a, const void* b);
int ComparePlayersBySplit(const void* a, const void* b);   // these two are only used here as well
int ComparePlayersStanding(const void* a, const void* b);

const char* DXErrorString(HRESULT hr);  // 0x49e390 in the 1.00 build

// This file uses the real push_back / erase / resize; the accessors of Player and NetRace::IsHost are the inline call sites
// that make the compiler call insert, size and erase here.
// FUNCTION: RALLYTROPHY 0x484380
// SYMBOL: ?erase@?$vector@PAVPlayer@@V?$allocator@PAVPlayer@@@std@@@std@@QAEPAPAVPlayer@@PAPAV3@0@Z

// FUNCTION: RALLYTROPHY 0x481390
// History: analysis/history/net_race.md
NetRace::NetRace()
{
    m_splitsShown = 0;
    m_hostPlayer = 0;
    m_host = 0;
    statesChanged = 0;
    playerInfoChanged = 0;
    removalAllowed = 1;
    showStandings = 0;
    hostChanged = 0;
    challengeReceived = 0;
    InitializeCriticalSection(&m_lock);
    m_removed.resize(0);
    hostState = 0;
    lastSentSplit = 0;
    ClearMessages();
    g_race.netRace = this;
    m_pingSprite = new Sprite("MenuItems");
    m_pingSprite->texture = new Texture("data/menu/pingindicators.tga", 0x45, 1);
    m_pingSprite->texture->Upload(g_renderDevice);
    m_pingSprite->flags = 2;
    m_pingSprite->materialSources = 15;
    m_pingSprite->emissive[0] = 1.0f;
    m_pingSprite->emissive[1] = 1.0f;
    m_pingSprite->emissive[2] = 1.0f;
    m_pingSprite->emissive[3] = 1.0f;
    m_pingSprite->diffuse[0] = 1.0f;
    m_pingSprite->diffuse[1] = 1.0f;
    m_pingSprite->diffuse[2] = 1.0f;
    m_pingSprite->diffuse[3] = 1.0f;
    m_pingSprite->srcBlend = 5;
    m_pingSprite->destBlend = 6;
    m_pingSprite->alphaOp = 2;
}

// FUNCTION: RALLYTROPHY 0x4815a0
// The player list is emptied with resize(0): its default argument is the zeroed stack slot before the
// out-of-line erase (0x484380).
NetRace::~NetRace()
{
    Lock();
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player) {
            delete player;
        }
    }
    m_players.resize(0);
    Unlock();
    DeleteCriticalSection(&m_lock);
    delete m_pingSprite->texture;
    delete m_pingSprite;
    m_pingSprite = 0;
}

// Puts all cars on their start places and the clock to -3000 ms. mode 0: a race, with the start slots the host assigned and cleared
// times, and the clock stands until the start; otherwise a replay: slots and times stay and the clock runs at once.
// FUNCTION: RALLYTROPHY 0x481700
void NetRace::PlaceAtStart(int replay)  // 0x10
{
    m_splitsShown = 0;
    m_time = -3000;
    lastStateSend = -5000;
    lastExtendedSend = -5000;
    lastClockSend = -4000;
    intro = 0;
    running = 0;
    replaying = replay;
    frozen = 1;
    startTimesSent = 0;
    startPending = 0;
    showStandings = 0;
    standingsSplit = 0;
    syncAdjust = 0;
    lastSentSplit = 0;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->EmptyStub();
        if (!replay) {
            m_players[i]->startSlot = m_players[i]->assignedStartSlot;
            m_players[i]->startSlotAssigned = 0;
        }
        car->PlaceAt(m_stage->starts[m_players[i]->startSlot], BasisMatrix::identity);
        car->SetReplayMode(0);
        m_players[i]->ResetRaceState();
        if (!replay) {
            m_players[i]->ResetStageTimes();
        }
        if (g_options.ghostMode && !m_players[i]->local) {
            m_players[i]->SetGhosted(1, -3000);
        }
    }
    frameDeltaCount = 0;
    frameDeltaPos = 0;
    for (int j = 0; j < 8; j++) {
        frameDeltas[j] = 0;
    }
    m_stage->ResetSignsAndAnimal();
    if (m_host) {
        ClearMessages();
    }
}

// FUNCTION: RALLYTROPHY 0x481860
// The volatile `running` store stops the scheduler hoisting the replay load above the zero stores.
// History: analysis/history/net_race.md
void NetRace::Reset(int replay)
{
    lastStateSend = -5000;
    lastExtendedSend = -5000;
    m_splitsShown = 0;
    showStandings = 0;
    standingsSplit = 0;
    m_time = -3000;
    lastClockSend = -4000;
    intro = 1;
    running = 0;
    frozen = 1;
    replaying = replay;
    startTimesSent = 0;
    startPending = 0;
    syncAdjust = 0;
    lastSentSplit = 0;
    int state = (replay != 0) + 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->ClearGhosted();
        car->SetReplayMode(state);
        car->ClearDirt();
    }
    frameDeltaCount = 0;
    frameDeltaPos = 0;
    for (int j = 0; j < 8; j++) {
        frameDeltas[j] = 0;
    }
    m_stage->ResetSignsAndAnimal();
    ClearMessages();
}

// FUNCTION: RALLYTROPHY 0x481940
// One simulation step of dt ms: clock correction, lag/ping classification of remote players, then physics in steps
// of at most 4 ms.
// Two Car::BeginFrame call sites (each branch calls and continues).
// History: analysis/history/net_race.md
void NetRace::Update(int dt)
{
    frameDeltas[frameDeltaPos] = dt;
    frameDeltaPos = (frameDeltaPos + 1) & 7;
    frameDeltaCount++;
    int started = running;
    ServiceNetwork();
    // Pays off the host's clock correction, at most dt per step. As in the original a negative rest smaller than dt has the wrong sign in
    // `step`: it doubles and this step gets longer instead of shorter; the following steps make up for it.
    if (syncAdjust) {
        int step = dt;
        if (abs(syncAdjust) < dt) {
            step = syncAdjust;
        }
        if (syncAdjust > 0) {
            syncAdjust -= step;
            dt += step;
        } else {
            syncAdjust += step;
            dt -= step;
        }
    }
    if (frameDeltaCount == 10 && !replaying) {
        SendState(5);
    }
    if (startPending) {
        int elapsed = timeGetTime() - startStamp;
        if (elapsed >= 4) {
            dt = elapsed - (elapsed & 3);
            running = 1;
            started = 1;
            startPending = 0;
        }
    }
    UpdateGhostedPlayers();
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || !started) {
        intro = 0;
    }
    frozen = m_time < 0 || (!started && !replaying);
    unsigned int i;
    if (dt > 0) {
        int localBit = 1 << (m_localPlayer->startSlot - 1);
        for (i = 0; i < m_players.size(); i++) {
            if (!IsPlayerActive(m_players[i])) {
                continue;
            }
            bool local = m_players[i] == m_localPlayer;
            Car* car = m_players[i]->car;
            ViewManager* camera = m_camera;
            if (camera->target != car) {
                camera = 0;
            }
            if (!replaying) {
                int skip = frozen;
                if (m_players[i]->finished) {
                    skip = 1;
                }
                if (!car) {
                    continue;
                }
                if (!local) {
                    m_players[i]->ApplyReceivedSamples(time);
                    if (time > 1000) {
                        int age = time - m_players[i]->samples.time;
                        if (m_host && g_options.kickoutTime && age > g_kickoutLimits[g_options.kickoutTime]) {
                            QueueRemoval((int)m_players[i]);
                        }
                        int ageLevel = 0;
                        if (age > 450) {
                            ageLevel = 2;
                        } else if (age > 250) {
                            ageLevel = 1;
                        }
                        m_players[i]->sampleAgeLevel = ageLevel;
                        int lag = 0;
                        if (age > 500) {
                            lag = 2;
                        } else if (age > 300) {
                            lag = 1;
                        }
                        m_players[i]->lagLevel = lag;
                        if (lag || (m_players[i]->remoteMask & localBit)) {
                            m_players[i]->SetGhosted(1, time);
                        }
                    }
                }
                car->skipInput = skip;
                if (m_players[i]->lagLevel == 2) {
                    continue;
                }
                car->BeginFrame(camera, time, dt);
                continue;
            } else {
                m_players[i]->lagLevel = 0;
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
            if (IsPlayerActive(m_players[i])) {
                Car* car = m_players[i]->car;
                if (m_players[i] != m_localPlayer && !replaying) {
                    m_players[i]->InterpolateInput(time + done);
                }
                if (m_players[i]->lagLevel != 2) {
                    car->Update(step);
                }
            }
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->ghosted && IsPlayerActive(m_players[i])) {
                Car* car = m_players[i]->car;
                for (unsigned int j = i + 1; j < m_players.size(); j++) {
                    if (!m_players[j]->ghosted && IsPlayerActive(m_players[j])) {
                        car->CollideWithCar(m_players[j]->car);
                    }
                }
            }
        }
        m_stage->StepSigns(step);
        for (i = 0; i < m_players.size(); i++) {
            if (IsPlayerActive(m_players[i])) {
                m_players[i]->car->ApplyCarCollisions();
            }
        }
        done += step;
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            if (IsPlayerActive(m_players[i]) && m_players[i]->lagLevel != 2) {
                m_players[i]->car->EndFrame();
            }
        }
    }
    if (m_localPlayer->car->wrongWay) {
        m_localPlayer->SetGhosted(1, m_time);
    }
    if (started) {
        if (!replaying) {
            SendUpdate();
        }
    } else if (!replaying) {
        m_time = time;
    }
}
// FUNCTION: RALLYTROPHY 0x481e20
// Keeps remote players ghosts all the time in ghost mode. Any other ghost becomes solid again after 5000 ms, once its
// car no longer overlaps the box of a car that is not a ghost.
// A while loop with i++ at the label (a for loop enregisters the outer index in edi).
// History: analysis/history/net_race.md
void NetRace::UpdateGhostedPlayers()
{
    unsigned int i = 0;
    while (i < m_players.size()) {
        Player* player = m_players[i];
        if (IsPlayerActive(player)) {
            if (g_options.ghostMode && !player->local) {
                player->SetGhosted(1, m_time);
            } else if (player->ghosted && (float)(m_time - player->ghostTime) >= 5000.0f) {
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
        }
    next:
        i++;
    }
}

// FUNCTION: RALLYTROPHY 0x481f40
int NetRace::RespawnPlayer(Player* player)  // 0x34
{
    Car* car = player->car;
    if (player->finished) {
        return 0;
    }
    int index = car->resetPoint - 3;
    if (index < 0) {
        if (g_race.arcadeMode) {
            index += m_stage->resetPointCount;
        } else {
            index = 0;
        }
    }
    player->SetGhosted(1, m_time);
    car->RespawnAtIndex(index);
    return 1;
}

// FUNCTION: RALLYTROPHY 0x481fa0
void NetRace::Draw()
{
    DrawBars();
    DrawRaceTime();
    if (g_race.arcadeMode) {
        DrawLapCounter();
    } else {
        DrawDistance();
    }
    UpdateSplit();
    if (m_localPlayer->splitsPassed != standingsSplit || showStandings) {
        BuildStandings();
        if (showStandings) {
            DrawStandings();
            DrawPingIcons();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x482010
// Rebuilds the standings for the local player's split: players who reached
// it sorted by their time there, then the rest by progress.
void NetRace::BuildStandings()
{
    int stage = m_localPlayer->splitsPassed;
    int behindCount;
    Player* behind[6];
    standingsSplit = stage;
    showStandings = 1;
    behindCount = 0;
    g_sortedPlayerCount = 0;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->active) {
            if (player->splitsPassed >= stage) {
                g_sortedPlayers[g_sortedPlayerCount++] = player;
            } else {
                behind[behindCount++] = player;
            }
        }
    }
    g_compareSplitColumn = stage - 1;
    qsort(g_sortedPlayers, g_sortedPlayerCount, 4, ComparePlayersBySplit);
    int count = g_sortedPlayerCount;
    int j;
    for (j = 0; j < count; j++) {
        m_entries[j].player = g_sortedPlayers[j];
    }
    qsort(behind, behindCount, 4, ComparePlayersStanding);
    for (j = 0; j < behindCount; j++) {
        m_entries[count + j].player = behind[j];
    }
    if (count) {
        int best = m_entries[0].player->splitTimes[stage];
        FormatTime(best, m_entries[0].time);
        for (j = 1; j < count; j++) {
            FormatTimeDelta(m_entries[j].player->splitTimes[stage] - best, m_entries[j].time);
        }
    }
    for (j = count; j < 6; j++) {
        m_entries[j].time[0] = 0;
    }
    entryCount = count + behindCount;
    for (j = 0; j < entryCount; j++) {
        m_entries[j].rank = j + 1;
    }
}

// Writes a time in ms as "MM:SS:hh".
// FUNCTION: RALLYTROPHY 0x4821d0
void FormatTime(int time, char* text)
{
    int minutes = time / 60000;
    text[0] = minutes / 10 % 10 + '0';
    text[1] = minutes % 10 + '0';
    text[2] = ':';
    text[3] = time / 10000 % 6 + '0';
    text[4] = time / 1000 % 10 + '0';
    text[5] = ':';
    text[6] = time / 100 % 10 + '0';
    text[7] = time / 10 % 10 + '0';
    text[8] = 0;
}

// Writes a time difference in ms as "+M:SS:hh" without leading zeros.
// FUNCTION: RALLYTROPHY 0x4822b0
// Same shape as FormatSignedTimeDelta 0x486be0; `started = 1` comes first in the first two digit blocks, the third has none.
// History: analysis/history/net_race.md
void FormatTimeDelta(int time, char* text)
{
    int i = 1;
    text[0] = '+';
    int minutes = time / 60000;
    int tens = minutes / 10;
    minutes %= 10;
    tens %= 10;
    int secTens = time / 10000 % 6;
    int secOnes = time / 1000 % 10;
    int tenths = time / 100 % 10;
    int hundredths = time / 10 % 10;
    char started = 0;
    if (tens > 0) {
        started = 1;
        text[i++] = tens + '0';
    }
    if (minutes > 0 || started) {
        started = 1;
        text[i++] = minutes + '0';
        text[i++] = ':';
    }
    if (secTens > 0 || started) {
        text[i++] = secTens + '0';
    }
    text[i++] = secOnes + '0';
    text[i++] = ':';
    text[i++] = tenths + '0';
    text[i++] = hundredths + '0';
    text[i] = 0;
}

// FUNCTION: RALLYTROPHY 0x4823f0
// qsort comparators over Player* arrays.
int ComparePlayersBySplit(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int result = 0;
    if (right->splitTimes[g_compareSplitColumn + 1] < left->splitTimes[g_compareSplitColumn + 1]) {
        result = 1;
    } else if (left->splitTimes[g_compareSplitColumn + 1] < right->splitTimes[g_compareSplitColumn + 1]) {
        result = -1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x482430
int ComparePlayersStanding(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    if (right->laps < left->laps) {
        return -1;
    }
    if (left->laps < right->laps) {
        return 1;
    }
    if (right->splitsPassed < left->splitsPassed) {
        return -1;
    }
    if (left->splitsPassed < right->splitsPassed) {
        return 1;
    }
    Car* rightCar = right->car;
    Car* leftCar = left->car;
    if (leftCar && rightCar) {
        if (rightCar->resetPoint < leftCar->resetPoint) {
            return -1;
        }
        if (leftCar->resetPoint < rightCar->resetPoint) {
            return 1;
        }
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x4824b0
void NetRace::Lock()
{
    EnterCriticalSection(&m_lock);
}

// FUNCTION: RALLYTROPHY 0x4824c0
void NetRace::Unlock()
{
    LeaveCriticalSection(&m_lock);
}

// FUNCTION: RALLYTROPHY 0x4824d0
int NetRace::StartSession()
{
    int result = 0;
    if (g_netSession->Start() >= 0) {
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4824f0
void NetRace::CloseSession()
{
    g_netSession->Close();
}

// FUNCTION: RALLYTROPHY 0x482500
int NetRace::IsJoined()
{
    return g_netSession->m_joined;
}

// FUNCTION: RALLYTROPHY 0x482510
void NetRace::CloseLobbyAndSendGrid()
{
    if (m_host) {
        g_netSession->m_joinable = 0;
        AssignStartSlots(1);
    }
}

// FUNCTION: RALLYTROPHY 0x482530
// True when every active player has a result for each stage up to the current one.
bool NetRace::HasAllResults()  // 0x1c
{
    bool result = true;
    int stages = m_stage->stageNumber;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->active && player->resultCount != stages) {
            result = false;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x482580
// Round-trip latency to a remote player in ms (0 for local players).
int NetRace::GetLatency(Player* player)
{
    int latency = 0;
    DWORD info[0x17];
    info[0] = sizeof(info);
    if (!player->local) {
        IDirectPlay8Peer* peer = g_netSession->m_peer;
        if (peer) {
            if (peer->GetConnectionInfo(player->id, info, 0) == 0) {
                latency = info[1];
            }
        }
    }
    return latency;
}

// FUNCTION: RALLYTROPHY 0x4825d0
// Host: assigns start positions. For a new race, players that are not ready (state 2, player check answered) are dropped and the
// rest shuffled; otherwise the grid is ordered by total time, the shortest one with the highest slot. In ghost mode every slot is 0.
void NetRace::AssignStartSlots(int newRace)
{
    if (!m_host) {
        return;
    }
    int count = 0;
    int dropCount = 0;
    Player* players[6];
    DWORD drop[6];
    MsgGridSlot ordered[6];
    MsgGridSlot shuffled[6];
    BufferDesc buffer;
    BufferDesc orderedBuffer;
    DWORD handle;
    DWORD orderedHandle;
    int j;
    if (newRace) {
        Lock();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player->state == 2 && (player->authFlags & 2)) {
                players[count++] = player;
            } else {
                drop[dropCount++] = player->id;
            }
        }
        Unlock();
        for (j = 0; j < dropCount; j++) {
            g_netSession->m_peer->DestroyPeer(drop[j], 0, 0, 0);
        }
        g_netSession->SetSessionDesc(count);
        for (j = 0; j < count; j++) {
            Player* player = players[j];
            int other = rand() % count;
            if (other != j) {
                players[j] = players[other];
                players[other] = player;
            }
        }
        IDirectPlay8Peer* peer = g_netSession->m_peer;
        for (j = 0; j < count; j++) {
            shuffled[j].type = 0;
            shuffled[j].sub = 3;
            shuffled[j].id = players[j]->id;
            if (g_options.ghostMode) {
                shuffled[j].slot = 0;
            } else {
                shuffled[j].slot = j + 1;
            }
        }
        buffer.size = count * sizeof(MsgGridSlot);
        buffer.data = shuffled;
        peer->SendTo(0, &buffer, 1, 0, 0, &handle, 8);
    } else {
        Lock();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player->active) {
                players[count++] = player;
            }
        }
        Unlock();
        IDirectPlay8Peer* peer = g_netSession->m_peer;
        orderedBuffer.size = count * sizeof(MsgGridSlot);
        orderedBuffer.data = ordered;
        if (g_options.ghostMode) {
            for (j = 0; j < count; j++) {
                ordered[j].type = 0;
                ordered[j].sub = 3;
                ordered[j].id = players[j]->id;
                ordered[j].slot = 0;
            }
        } else {
            for (j = 0; j < count; j++) {
                g_gridPlayers[j] = players[j];
            }
            qsort(g_gridPlayers, count, 4, ComparePlayersTotal);
            for (j = 0; j < count; j++) {
                ordered[j].type = 0;
                ordered[j].sub = 3;
                ordered[j].id = g_gridPlayers[j]->id;
                ordered[j].slot = count - j;
            }
        }
        peer->SendTo(0, &orderedBuffer, 1, 0, 0, &orderedHandle, 8);
    }
}

// Orders the Player* array of the net grid by total stage time, then by name.
#include <string.h>

// FUNCTION: RALLYTROPHY 0x482850
inline int ComparePlayersTotal(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int leftTotal = 0;
    int rightTotal = 0;
    for (int i = 0; i < left->resultCount; i++) {
        leftTotal += left->results[i];
        rightTotal += right->results[i];
    }
    if (leftTotal > rightTotal) {
        return 1;
    }
    if (leftTotal < rightTotal) {
        return -1;
    }
    return strcmp(left->name, right->name);
}

// FUNCTION: RALLYTROPHY 0x4828d0
void NetRace::SetRemovalAllowed(int value)
{
    removalAllowed = value;
}

// Adds a joined player. When the host has closed the session for new players the player is removed again.
// FUNCTION: RALLYTROPHY 0x4828e0
Player* NetRace::AddPlayer(const WCHAR* name, DWORD id, int host, int local)
{
    Player* player = new Player(name, id, host, local);
    Lock();
    if (host) {
        m_hostPlayer = player;
    }
    if (local) {
        m_localPlayer = player;
        m_localPlayers.push_back(player);
    }
    m_players.push_back(player);
    statesChanged = 1;
    playerInfoChanged = 1;
    if (IsHost() && !g_netSession->m_joinable) {
        RemovePlayer(player);
    }
    Unlock();
    return player;
}
// FUNCTION: RALLYTROPHY 0x4829e0
// Queues the player in m_removed (the insert stays the shared out-of-line fill-insert instance).
void NetRace::RemovePlayer(Player* player)
{
    Lock();
    player->active = 0;
    player->leaveAnnounced = 0;
    m_removed.push_back(player);
    if (IsHost()) {
        gcd_disconnect_user(player->id);
    }
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x482a40
void NetRace::QueueRemoval(int value)
{
    removeQueue.push_back(value);
}

// The bits of authFlags: 1 challenge sent, 2 answer received, 4 check started, 8 failed. ServiceNetwork disconnects a player with bit 8.
// FUNCTION: RALLYTROPHY 0x482bf0
void NetRace::FlagAuthFailure(Player* player)
{
    Lock();
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i] == player) {
            player->authFlags = 15;
            break;
        }
    }
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x482c40
void NetRace::SetHost(Player* player)
{
    Lock();
    m_hostPlayer = player;
    player->isHost = 1;
    if (player == m_localPlayer) {
        m_host = 1;
        statesChanged = 1;
        g_netSession->m_host = m_host;
    }
    hostChanged = 1;
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x482c90
// Splits a received buffer into messages: type 0 for the race, type 1 for
// the sending player.
void NetRace::OnReceive(Player* sender, const BYTE* data, DWORD size)
{
    if (size > 1) {
        while ((int)size > 0) {
            int length = size;
            switch (*data) {
            case 0:
                length = OnMessage(data, size);
                break;
            case 1:
                length = sender->HandleMessage(data, size);
                break;
            }
            size -= length;
            data += length;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x482ce0
// Handles one race message; returns its size.
// `length` is set at the top of cases 5 and 6 (the original's mov ebp,K positions); case 2 reads data[2] in the
// loop condition.
// History: analysis/history/net_race.md
int NetRace::OnMessage(const BYTE* data, int size)
{
    int length = size;
    switch (data[1]) {
    case 0: {
        const MsgState* msg = (const MsgState*)data;
        DWORD id = msg->id;
        int state = msg->state;
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->state = state;
            if (state == 4) {
                player->loadProgress = 0;
            }
            if (player == m_hostPlayer) {
                hostState = state;
            }
            if (player == m_localPlayer) {
                localState = state;
            }
            statesChanged = 1;
        }
        Unlock();
        length = sizeof(MsgState);
        break;
    }
    case 1: {
        const MsgPlayerInfo* msg = (const MsgPlayerInfo*)data;
        DWORD id = msg->id;
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->Lock();
            player->carModel = msg->carModel;
            player->automaticGears = msg->automaticGears != 0;
            player->SetName(msg->name);
            player->nationality = msg->nationality;
            player->Unlock();
            playerInfoChanged = 1;
        }
        Unlock();
        length = sizeof(MsgPlayerInfo);
        break;
    }
    case 2: {
        const MsgStartTimes* msg = (const MsgStartTimes*)data;
        DWORD now = timeGetTime();
        DWORD id = m_localPlayer->id;
        startStamp = now;
        startPending = 1;
        for (int i = 0; i < msg->count; i++) {
            if (msg->ids[i] == id) {
                startStamp = msg->delays[i] + now;
                break;
            }
        }
        length = sizeof(MsgStartTimes);
        break;
    }
    case 3: {
        const MsgGridSlot* msg = (const MsgGridSlot*)data;
        DWORD id = msg->id;
        int value = msg->slot;
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->Lock();
            player->assignedStartSlot = value;
            player->startSlotAssigned = 1;
            player->Unlock();
        }
        Unlock();
        length = sizeof(MsgGridSlot);
        break;
    }
    case 4:
        DEBUG_LOG("-RTNET_HCMD_SYNC: %i", ((const MsgClock*)data)->offset);
        syncAdjust = ((const MsgClock*)data)->offset;
        length = sizeof(MsgClock);
        break;
    case 5:
        length = sizeof(MsgKeyChallenge);
        if (m_localPlayer) {
            Lock();
            m_localPlayer->challenge = *(int*)&((const MsgKeyChallenge*)data)->challenge[0];
            m_localPlayer->challengeHigh = *(int*)&((const MsgKeyChallenge*)data)->challenge[4];
            challengeReceived = 1;
            Unlock();
        }
        break;
    case 6: {
        length = sizeof(MsgKeyResponse);
        Lock();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            if (m_players[i]->id == ((const MsgKeyResponse*)data)->id) {
                Player* player = m_players[i];
                strcpy(player->keyResponse, ((const MsgKeyResponse*)data)->response);
                player->authFlags = 3;
                break;
            }
        }
        Unlock();
        break;
    }
    }
    return length;
}

// FUNCTION: RALLYTROPHY 0x482fe0
// Tells the host this player's state.
void NetRace::SendState(int state)
{
    MsgState message;
    BufferDesc buffer;
    DWORD handle;
    message.type = 0;
    message.sub = 0;
    message.id = m_localPlayer->id;
    message.state = state;
    buffer.size = sizeof(message);
    buffer.data = &message;
    g_netSession->m_peer->SendTo(m_hostPlayer->id, &buffer, 1, 0, 0, &handle, 8);
}

// FUNCTION: RALLYTROPHY 0x483040
void NetRace::SendLoadProgress(BYTE value)
{
    MsgLoadProgress message;
    BufferDesc buffer;
    DWORD handle;
    message.type = 1;
    message.sub = 4;
    message.progress = value;
    buffer.size = sizeof(message);
    buffer.data = &message;
    g_netSession->m_peer->SendTo(0, &buffer, 1, 150, 0, &handle, 0x32);
}

// FUNCTION: RALLYTROPHY 0x483090
// Tells the host the local player's name, car, gearbox and nationality.
void NetRace::SendPlayerInfo()
{
    MsgPlayerInfo message;
    BufferDesc buffer;
    DWORD handle;
    Player* player = m_localPlayer;
    message.type = 0;
    message.sub = 1;
    message.carModel = player->carModel;
    message.automaticGears = player->automaticGears;
    message.id = player->id;
    message.nationality = player->nationality;
    strcpy(message.name, player->name);
    buffer.size = sizeof(message);
    buffer.data = &message;
    g_netSession->m_peer->SendTo(m_hostPlayer->id, &buffer, 1, 0, 0, &handle, 8);
}

// FUNCTION: RALLYTROPHY 0x483130
// Sends the local car's setup to everyone.
void NetRace::SendSetup(BYTE repairBody)
{
    MsgSetup message;
    BufferDesc buffer;
    DWORD handle;
    Car* car = m_localPlayer->car;
    message.type = 1;
    message.sub = 3;
    message.setup[0] = car->setup[0];
    message.setup[1] = car->setup[1];
    message.setup[2] = car->setup[2];
    message.setup[3] = car->setup[3];
    message.setup[4] = car->setup[4];
    message.repairBody = repairBody;
    buffer.size = sizeof(message);
    buffer.data = &message;
    g_netSession->m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
}

// FUNCTION: RALLYTROPHY 0x4831b0
int NetRace::GetHostState()
{
    return hostState;
}

// FUNCTION: RALLYTROPHY 0x4831c0
// Per-frame network service: removes dropped players, sends the answer of the player check,
// the host's player list, state, clock corrections and player check challenges.
// The removal test is one condition (`removalAllowed && m_removed.size() > 0`), so the player check is a plain `if`.
// History: analysis/history/net_race.md
void NetRace::ServiceNetwork()
{
    BufferDesc buffer;
    DWORD handle;
    unsigned int i;
    if (g_netSession) {
        g_netSession->ResendSettings();
    }
    UpdateMessages();
    if (IsHost()) {
        if (removeQueue.size() > 0) {
            for (i = 0; i < removeQueue.size(); i++) {
                RemovePlayer((Player*)removeQueue[i]);
            }
            removeQueue.resize(0);
        }
    }
    if (removalAllowed && m_removed.size() > 0) {
        Lock();
        for (i = 0; i < m_removed.size(); i++) {
            Player* player = m_removed[i];
            std::vector<Player*>::iterator it;
            for (it = m_players.begin(); it != m_players.end(); it++) {
                if (player == *it) {
                    delete player;
                    m_players.erase(it);
                    break;
                }
            }
        }
        m_removed.resize(0);
        Unlock();
    }
    if (challengeReceived && m_hostPlayer && m_localPlayer) {
        MsgKeyResponse message;
        BufferDesc buffer;
        DWORD handle;
        message.sub = 6;
        message.type = 0;
        Lock();
        Player* local = m_localPlayer;
        gcd_compute_response(GetProductKey(), (const char*)local->GetChallenge(), message.response);
        buffer.size = sizeof(message);
        buffer.data = &message;
        IDirectPlay8Peer* peer = g_netSession->GetPeer(); // fakematch: one-use local, m_peer load after the buffer setup as in the original
        message.id = local->GetId();
        peer->SendTo(m_hostPlayer->GetId(), &buffer, 1, 0, 0, &handle, 8);
        challengeReceived = 0;
        Unlock();
    }
    if (IsHost()) {
        Lock();
        for (unsigned int h = 0; h < m_players.size(); h++) {
            Player* player = m_players[h];
            int flags = player->GetAuthFlags();
            if (!(flags & 1)) {
                MsgKeyChallenge message;
                BufferDesc buffer;
                DWORD handle;
                message.sub = 5;
                message.type = 0;
                memcpy(message.challenge, RandomName(8), 8);
                message.end = 0;
                buffer.size = sizeof(message);
                buffer.data = &message;
                memcpy(player->GetChallenge(), message.challenge, 8);
                player->SetAuthFlags(1);
                g_netSession->GetPeer()->SendTo(player->GetId(), &buffer, 1, 0, 0, &handle, 8);
            } else if (flags == 3) {
                IDirectPlay8Address* address = 0;
                IDirectPlay8Peer* peer = g_netSession->GetPeer();
                IDirectPlay8Address** addresses;
                DWORD size;
                DWORD type;
                struct { char ansi[0x100]; WCHAR wide[0x100]; } text;
                player->SetAuthFlags(7);
                size = 0x100;
                text.wide[0] = 0;
                text.ansi[0] = 0;
                if (!player->IsLocal() || !player->IsHost()) {
                    HRESULT hr = peer->GetPeerAddress(player->GetId(), &address, 0);
                    if (hr < 0) {
                        DEBUG_LOG("error: %s", DXErrorString(hr));
                    } else if (address) {
                        address->GetComponentByName(L"hostname", text.wide, &size, &type);
                        CopyWideToAnsi(text.ansi, text.wide, -1);
                        address->Release();
                    }
                } else {
                    DWORD count = 0;
                    HRESULT hr = peer->GetLocalHostAddresses(0, &count, 0);
                    if (hr != (HRESULT)0x80158100) {
                        DEBUG_LOG("error: %s", DXErrorString(hr));
                    } else {
                        addresses = new IDirectPlay8Address*[count];
                        if (peer->GetLocalHostAddresses(addresses, &count, 0) >= 0) {
                            address = addresses[0];
                            address->GetComponentByName(L"hostname", text.wide, &size, &type);
                            CopyWideToAnsi(text.ansi, text.wide, -1);
                            for (DWORD j = 0; j < count; j++) {
                                addresses[j]->Release();
                            }
                        }
                        delete[] addresses;
                        addresses = 0;
                    }
                }
                unsigned long address_ = inet_addr(text.ansi);
                gcd_authenticate_user(player->GetId(), address_, (const char*)player->GetChallenge(), player->GetKeyResponse(), ServiceCallback, player);
            } else if (flags & 8) {
                IDirectPlay8Peer* peer = g_netSession->GetPeer();
                player->SetAuthFlags(0);
                if (!IsHost() || !player->IsLocal()) {
                    peer->DestroyPeer(player->GetId(), 0, 0, 0);
                } else {
                    g_netSession->Close();
                    Unlock();
                    return;
                }
            }
        }
        Unlock();
        gcd_think();
        IDirectPlay8Peer* peer = g_netSession->GetPeer();
        if (playerInfoChanged) {
            MsgPlayerInfo messages[19];
            Lock();
            playerInfoChanged = 0;
            int count = m_players.size();
            for (i = 0; (int)i < count; i++) {
                messages[i].type = 0;
                messages[i].sub = 1;
                messages[i].carModel = m_players[i]->GetCarModel();
                messages[i].automaticGears = m_players[i]->GetAutomaticGears();
                messages[i].id = m_players[i]->GetId();
                messages[i].nationality = m_players[i]->GetNationality();
                strcpy(messages[i].name, m_players[i]->GetName());
            }
            Unlock();
            buffer.size = count * sizeof(MsgPlayerInfo);
            buffer.data = messages;
            peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
        }
        if (statesChanged) {
            MsgState messages[8];
            Lock();
            statesChanged = 0;
            int count = m_players.size();
            for (i = 0; (int)i < count; i++) {
                messages[i].type = 0;
                messages[i].sub = 0;
                messages[i].id = m_players[i]->GetId();
                messages[i].state = m_players[i]->GetState();
            }
            Unlock();
            buffer.size = count * sizeof(MsgState);
            buffer.data = messages;
            peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
        }
        if (running && m_time - lastClockSend > 2000) {
            lastClockSend = m_time;
            int sum = 0;
            for (int k = 0; k < 8; k++) {
                sum += frameDeltas[k];
            }
            sum >>= 3;
            MsgClock message;
            message.type = 0;
            message.sub = 4;
            buffer.size = sizeof(message);
            buffer.data = &message;
            Lock();
            int count = m_players.size();
            for (i = 0; (int)i < count; i++) {
                Player* player = m_players[i];
                if (!player->IsHost()) {
                    int offset = player->GetAverageClockOffset();
                    int other = player->GetReportedClockOffset();
                    int delta = abs(offset) - sum;
                    if (delta > 0) {
                        if (offset < 0) {
                            delta = -delta;
                        }
                        if (delta * other < 0) {
                            DWORD id = player->GetId(); // fakematch: one-use local, loads id after the delta*other test as the original
                            int half = (delta - other) >> 1;
                            if (abs(half) > 20) {
                                if (half > 300) {
                                    half = 300;
                                } else if (half < -300) {
                                    half = -300;
                                }
                                message.offset = (short)half;
                                peer->SendTo(id, &buffer, 1, 0, 0, &handle, 0x32);
                            }
                        }
                    }
                }
            }
            Unlock();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x483930
// A random lower-case name of up to 32 letters (static buffer).
char* NetRace::RandomName(int length)
{
    if (length > 32) {
        length = 32;
    }
    g_randomName[length] = 0;
    while (length--) {
        g_randomName[length] = rand() % 26 + 'a';
    }
    return g_randomName;
}

// FUNCTION: RALLYTROPHY 0x483980
// Completion callback of gcd_authenticate_user: flags the player when the check fails.
void ServiceCallback(int, int status, const char*, void* instance)
{
    Player* player = (Player*)instance;
    if (!status) {
        g_race.netRace->FlagAuthFailure(player);
    }
}

// FUNCTION: RALLYTROPHY 0x4839a0
// Per-frame sends: the split time when the local player passes a split gate, and the car state every 100 ms (once a second with
// the extension).
void NetRace::SendUpdate()
{
    Player* local = m_localPlayer;
    BufferDesc buffer;
    DWORD handle;
    int split = local->splitsPassed;
    if (split != lastSentSplit) {
        MsgSplit message(split - 1, local->splitTimes[split], local->maxSpeed);
        lastSentSplit = split;
        buffer.size = sizeof(message);
        buffer.data = &message;
        g_netSession->m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
    }
    int now = m_time;
    if (now - lastStateSend > 100) {
        IDirectPlay8Peer* peer = g_netSession->m_peer;
        MsgCarState message;
        lastStateSend = now;
        Car* car = local->car;
        message.type = 1;
        message.sub = 0;
        car->GetState(&message.state);
        message.state.time = now;
        message.ghostTime = local->ghostTime;
        message.remoteMask = 0;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != local && player->lagLevel) {
                message.remoteMask |= 1 << (player->startSlot - 1);
            }
        }
        buffer.data = &message;
        buffer.size = 0x5e;
        if (now - lastExtendedSend > 1000) {
            message.wearType = 1;
            message.wearSub = 1;
            lastExtendedSend = now;
            buffer.size = sizeof(message);
            car->GetWear(&message.wear);
            message.wear.time = now;
            if (m_host) {
                message.clockOffset = 0;
            } else {
                int sum = 0;
                for (int j = 0; j < 8; j++) {
                    sum += frameDeltas[j];
                }
                int offset = m_hostPlayer->averageClockOffset;
                int delta = abs(offset) - (sum >> 3);
                if (delta < 0) {
                    delta = 0;
                } else {
                    if (offset < 0) {
                        delta = -delta;
                    }
                    if (delta > 0x7fff) {
                        delta = 0x7fff;
                    } else if (delta < -0x8000) {
                        delta = -0x8000;
                    }
                }
                message.clockOffset = delta;
            }
        }
        peer->SendTo(0, &buffer, 1, 200, 0, &handle, 0x32);
    }
}

// FUNCTION: RALLYTROPHY 0x483bb0
// True when every active player has loaded the stage and waits at the start (state 5, which Update sends after
// ten frames).
int NetRace::AllLoaded()
{
    int result = 1;
    Lock();
    int count = m_players.size();
    for (int i = 0; i < count; i++) {
        if (m_players[i]->active && m_players[i]->state != 5) {
            result = 0;
            break;
        }
    }
    Unlock();
    return result;
}

// FUNCTION: RALLYTROPHY 0x483c10
// Host: tells every player how long to wait before starting so that all
// starts line up despite latency (half the round trip, at most 300 ms).
void NetRace::SendStartTimes()
{
    IDirectPlay8Peer* peer = g_netSession->m_peer;
    MsgStartTimes message;
    BufferDesc buffer;
    DWORD handle;
    DWORD latency[6];
    DWORD info[0x17];
    DWORD maxLatency;
    message.type = 0;
    message.sub = 2;
    buffer.size = sizeof(message);
    buffer.data = &message;
    memset(info, 0, sizeof(info));
    info[0] = sizeof(info);
    maxLatency = 0;
    Lock();
    message.count = (BYTE)m_players.size();
    int i;
    for (i = 0; i < message.count; i++) {
        message.ids[i] = m_players[i]->id;
        latency[i] = 0;
        if (peer->GetConnectionInfo(message.ids[i], info, 0) >= 0) {
            latency[i] = info[1] / 2;
            if (latency[i] > maxLatency) {
                maxLatency = latency[i];
            }
        }
    }
    Unlock();
    for (i = 0; i < message.count; i++) {
        int delay = maxLatency - latency[i];
        if (delay < 0) {
            delay = 0;
        } else if (delay > 300) {
            delay = 300;
        }
        message.delays[i] = delay;
    }
    startTimesSent = 1;
    peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x88);
}

// A player who left still counts in a replay while the car's recording lasts.
// FUNCTION: RALLYTROPHY 0x483d60
int NetRace::IsPlayerActive(Player* player)  // 0x38
{
    int result = player->active;
    if (!result && replaying && player->car && player->car->recorder.lastTime >= m_time) {
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x483da0
void NetRace::DrawOverlay()
{
    DrawMessages();
}

// FUNCTION: RALLYTROPHY 0x483db0
void NetRace::ClearMessages()
{
    m_nextMessage = 0;
    for (int i = 0; i < 4; i++) {
        m_messages[i].active = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x483de0
// Adds "name: left" / "name: is host" lines to the message log and expires
// lines older than five seconds.
void NetRace::UpdateMessages()
{
    if (running) {
        if (m_removed.size() > 0) {
            Lock();
            for (unsigned int i = 0; i < m_removed.size(); i++) {
                Player* player = m_removed[i];
                if (!player->leaveAnnounced) {
                    NetMessage* message = &m_messages[m_nextMessage];
                    sprintf(message->text, "%s: %s", player->name, GetText(0x135));
                    message->time = m_time;
                    message->active = 1;
                    player->leaveAnnounced = 1;
                    if (++m_nextMessage >= 4) {
                        m_nextMessage = 0;
                    }
                }
            }
            Unlock();
        }
        if (hostChanged) {
            hostChanged = 0;
            NetMessage* message = &m_messages[m_nextMessage];
            sprintf(message->text, "%s: %s", m_hostPlayer->name, GetText(0x123));
            message->time = m_time;
            message->active = 1;
            if (++m_nextMessage >= 4) {
                m_nextMessage = 0;
            }
        }
        for (int i = 0; i < 4; i++) {
            if (m_messages[i].active && m_time - m_messages[i].time > 5000) {
                m_messages[i].active = 0;
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x483f60
// Draws the message log, oldest line first, fading lines out after four
// seconds.
void NetRace::DrawMessages()
{
    int count = 0;
    for (int i = 0; i < 4; i++) {
        if (m_messages[i].active) {
            count++;
        }
    }
    if (count) {
        WrappedGlyphFont* text = g_game->text;
        text->scaleX = g_screenScale.x * 0.85f;
        text->scaleY = g_screenScale.y * 0.85f;
        Color color(0xffff0000);
        float step = g_screenScale.y * 28.0f;
        float x = g_screenScale.y * 44.0f;
        float y = g_screenScale.y * 700.0f - count * step;
        for (int line = 0; line < 4; line++) {
            int index = m_nextMessage + line;
            if (index >= 4) {
                index -= 4;
            }
            NetMessage* message = &m_messages[index];
            if (message->active) {
                int age = m_time - message->time;
                if (age < 4000) {
                    color.a = 0xff;
                } else {
                    int fade = (age - 4000) * 255 / 1000;
                    if (fade > 255) {
                        fade = 255;
                    }
                    color.a = 0xff - fade;
                }
                text->color.value = color.value;
                text->Print(g_renderDevice, x, y, message->text, 0, 1.0f, 1.0f);
                y += step;
            }
        }
        text->SetScale(g_screenScale.x, g_screenScale.y);
    }
}

// FUNCTION: RALLYTROPHY 0x484100
void NetRace::DrawPingIcons()
{
    float y = g_screenScale.y * 12.0f;
    float step = g_screenScale.y * 20.0f;
    for (int i = 0; i < entryCount; i++) {
        DrawPingIcon(g_screenScale.x * 5.0f, y, 2 - m_entries[i].player->sampleAgeLevel);
        y += step;
    }
}

// FUNCTION: RALLYTROPHY 0x484190
// Right/bottom edges are stored in place (not via SetQuad) so x+w is computed before y+h; w is declared first.
// Draws one 16x16 icon from the 2x2 sheet of m_pingSprite (kind 0..2, 2 = the best connection).
void NetRace::DrawPingIcon(float x, float y, int kind)
{
    Vec2 uv[4];
    Vec2 position[4];
    int selectedKind = kind;
    Color color;
    color.value = 0xffffffff;
    if (selectedKind == 0) {
        SetQuad(uv, 0.0f, 0.5f, 0.5f, 1.0f);
    } else if (selectedKind == 1) {
        SetQuad(uv, 0.5f, 0.0f, 1.0f, 0.5f);
    } else {
        SetQuad(uv, 0.0f, 0.0f, 0.5f, 0.5f);
    }
    float w = g_screenScale.x * 16.0f;
    float h = g_screenScale.y * 16.0f;
    position[0].x = position[3].x = x;
    position[0].y = position[1].y = y;
    position[1].x = position[2].x = x + w;
    position[2].y = position[3].y = y + h;
    g_renderDevice->SetMaterial(m_pingSprite);
    g_renderDevice->DrawTexturedQuad(position, uv, color, 1.0f, 1.0f);
}

// Compiler-generated functions VC6 emits for this module. Each marker names the exact COFF symbol.

// FUNCTION: RALLYTROPHY 0x481580
// SYMBOL: ??_GNetRace@@UAEPAXI@Z
// NetRace scalar deleting destructor

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x4843b0
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x4843d0
// SYMBOL: _$E23

// Seven entries: 60000 at 0x4e2424 belongs to kickoutTime 0, and the index is kickoutTime itself.
extern const int g_kickoutLimits[7] = {60000, 500, 1000, 1500, 2000, 2500, 3000};  // 0x4e2424
char g_randomName[36];  // 0x564718
Player* g_gridPlayers[6];  // 0x56473c: grid order buffer
int g_compareSplitColumn;  // 0x564754
