// Network race mode (0x481390-0x4843df): race-mode class for network games.
#include "unk_481390.h"
#include "gamespy.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "dplay8.h"
#include <stdlib.h>
#include <string.h>
#include "debug_log.h"

const char* DXErrorString(HRESULT hr);  // 0x49e390 in the 1.00 build

#pragma auto_inline(off)
unsigned int PlayerVector::Size() const { return size(); }
// FUNCTION: RALLYTROPHY 0x484380
PlayerVector::iterator PlayerVector::Erase(iterator first, iterator last) { return erase(first, last); }
void PlayerVector::Destroy(iterator first, iterator last) { _Destroy(first, last); }
void PlayerVector::Insert(iterator pos, unsigned int n, Player* const& x) { insert(pos, n, x); }
unsigned int IntVector::Size() const { return size(); }
IntVector::iterator IntVector::Erase(iterator first, iterator last) { return erase(first, last); }
#pragma auto_inline(on)

// FUNCTION: RALLYTROPHY 0x481390
// EraseY keeps the (dead for n == 0) insert branch so the default-argument temporary stays.
// The store to the volatile unk844 orders `mov ecx,esi` before ClearMessages.
// History: analysis/history/unk_481390.md
NetRace::NetRace()
{
    unk7a8 = 0;
    m_hostPlayer = 0;
    m_host = 0;
    unk85c = 0;
    unk860 = 0;
    unk850 = 1;
    showStandings = 0;
    unk854 = 0;
    unk858 = 0;
    InitializeCriticalSection(&m_lock);
    m_removed.EraseY(0);
    unk844 = 0;
    unk880 = 0;
    ClearMessages();
    DAT_00501450 = this;
    m_pingSprite = new Sprite("MenuItems");
    m_pingSprite->texture = new Texture("data/menu/pingindicators.tga", 0x45, 1);
    m_pingSprite->texture->Upload(DAT_0056b0ac);
    m_pingSprite->unk9c = 2;
    m_pingSprite->unk98 = 15;
    m_pingSprite->unk60[0] = 1.0f;
    m_pingSprite->unk60[1] = 1.0f;
    m_pingSprite->unk60[2] = 1.0f;
    m_pingSprite->unk60[3] = 1.0f;
    m_pingSprite->unk40[0] = 1.0f;
    m_pingSprite->unk40[1] = 1.0f;
    m_pingSprite->unk40[2] = 1.0f;
    m_pingSprite->unk40[3] = 1.0f;
    m_pingSprite->unk18 = 5;
    m_pingSprite->unk1c = 6;
    m_pingSprite->unk24 = 2;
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
    m_players.ResizeA(0);
    Unlock();
    DeleteCriticalSection(&m_lock);
    delete m_pingSprite->texture;
    delete m_pingSprite;
    m_pingSprite = 0;
}

// FUNCTION: RALLYTROPHY 0x481700
// Volatile stores and a volatile mode read preserve the initializer order.
void NetRace::Slot4(int mode)
{
    unk7a8 = 0;
    m_time = -3000;
    *(volatile int*)&unk868 = -5000;
    *(volatile int*)&unk86c = -5000;
    unk874 = -4000;
    intro = 0;
    running = 0;
    *(volatile int*)&held = *(volatile int*)&mode;
    frozen = 1;
    unk864 = 0;
    unk87c = 0;
    showStandings = 0;
    unk828 = 0;
    unk870 = 0;
    unk880 = 0;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        car->FUN_0048e660();
        if (!mode) {
            m_players[i]->startSlot = m_players[i]->unk1a70;
            m_players[i]->unk1a74 = 0;
        }
        car->FUN_0045cc30(&m_stage->starts[m_players[i]->startSlot], DAT_0057b980);
        car->FUN_004654f0(0);
        m_players[i]->FUN_004912a0();
        if (!mode) {
            m_players[i]->FUN_00491370();
        }
        if (DAT_00501314 && !m_players[i]->local) {
            m_players[i]->FUN_00491110(1, -3000);
        }
    }
    unk8d0 = 0;
    unk8d4 = 0;
    for (int j = 0; j < 8; j++) {
        unk8d8[j] = 0;
    }
    m_stage->FUN_00411260();
    if (m_host) {
        ClearMessages();
    }
}

// FUNCTION: RALLYTROPHY 0x481940
// One simulation step of dt ms: clock correction, lag/ping classification of remote players, then physics in steps
// of at most 4 ms.
// Two FUN_0045b2c0 call sites (each branch calls and continues).
// History: analysis/history/unk_481390.md
void NetRace::Update(int dt)
{
    unk8d8[unk8d4] = dt;
    unk8d4 = (unk8d4 + 1) & 7;
    unk8d0++;
    int started = running;
    ServiceNetwork();
    if (unk870) {
        int step = dt;
        if (abs(unk870) < dt) {
            step = unk870;
        }
        if (unk870 > 0) {
            unk870 -= step;
            dt += step;
        } else {
            unk870 += step;
            dt -= step;
        }
    }
    if (unk8d0 == 10 && !held) {
        SendState(5);
    }
    if (*(volatile int*)&unk87c) {
        int elapsed = timeGetTime() - unk878;
        if (elapsed >= 4) {
            dt = elapsed - (elapsed & 3);
            running = 1;
            started = 1;
            *(volatile int*)&unk87c = 0;
        }
    }
    FUN_00481e20();
    int time = m_time;
    m_time = time + dt;
    if (m_time >= 1000 || !started) {
        intro = 0;
    }
    frozen = m_time < 0 || (!started && !held);
    unsigned int i;
    if (dt > 0) {
        int localBit = 1 << (m_localPlayer->startSlot - 1);
        for (i = 0; i < m_players.size(); i++) {
            if (!Slot14(m_players[i])) {
                continue;
            }
            bool local = m_players[i] == m_localPlayer;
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
                if (!car) {
                    continue;
                }
                if (!local) {
                    m_players[i]->FUN_004916a0(time);
                    if (time > 1000) {
                        int age = time - m_players[i]->samples.time;
                        if (m_host && DAT_00501324 && age > DAT_004e2424[DAT_00501324]) {
                            AddUnk8c0((int)m_players[i]);
                        }
                        int ping = 0;
                        if (age > 450) {
                            ping = 2;
                        } else if (age > 250) {
                            ping = 1;
                        }
                        m_players[i]->ping = ping;
                        int lag = 0;
                        if (age > 500) {
                            lag = 2;
                        } else if (age > 300) {
                            lag = 1;
                        }
                        m_players[i]->unk4c = lag;
                        if (lag || (m_players[i]->unk50 & localBit)) {
                            m_players[i]->FUN_00491110(1, time);
                        }
                    }
                }
                car->skipInput = skip;
                if (m_players[i]->unk4c == 2) {
                    continue;
                }
                car->FUN_0045b2c0(camera, time, dt);
                continue;
            } else {
                m_players[i]->unk4c = 0;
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
            if (Slot14(m_players[i])) {
                Car* car = m_players[i]->car;
                if (m_players[i] != m_localPlayer && !held) {
                    m_players[i]->FUN_00491950(time + done);
                }
                if (m_players[i]->unk4c != 2) {
                    car->FUN_0045b900(step);
                }
            }
        }
        for (i = 0; i < m_players.size(); i++) {
            if (!m_players[i]->flagged && Slot14(m_players[i])) {
                Car* car = m_players[i]->car;
                for (unsigned int j = i + 1; j < m_players.size(); j++) {
                    if (!m_players[j]->flagged && Slot14(m_players[j])) {
                        car->FUN_00458590(m_players[j]->car);
                    }
                }
            }
        }
        m_stage->FUN_004112e0(step);
        for (i = 0; i < m_players.size(); i++) {
            if (Slot14(m_players[i])) {
                m_players[i]->car->FUN_00458690();
            }
        }
        done += step;
    }
    if (dt > 0) {
        for (i = 0; i < m_players.size(); i++) {
            if (Slot14(m_players[i]) && m_players[i]->unk4c != 2) {
                m_players[i]->car->FUN_0045b390();
            }
        }
    }
    if (m_localPlayer->car->unk1f138) {
        m_localPlayer->FUN_00491110(1, m_time);
    }
    if (started) {
        if (!held) {
            SendUpdate();
        }
    } else if (!held) {
        m_time = time;
    }
}

// FUNCTION: RALLYTROPHY 0x481860
// The volatile `running` store stops the scheduler hoisting the mode load above the zero stores.
// History: analysis/history/unk_481390.md
void NetRace::Reset(int mode)
{
    unk868 = -5000;
    unk86c = -5000;
    unk7a8 = 0;
    showStandings = 0;
    unk828 = 0;
    m_time = -3000;
    unk874 = -4000;
    intro = 1;
    running = 0;
    frozen = 1;
    held = mode;
    unk864 = 0;
    unk87c = 0;
    unk870 = 0;
    unk880 = 0;
    int state = (mode != 0) + 1;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Car* car = m_players[i]->car;
        m_players[i]->FUN_00491350();
        car->FUN_004654f0(state);
        car->FUN_00469e20();
    }
    unk8d0 = 0;
    unk8d4 = 0;
    for (int j = 0; j < 8; j++) {
        unk8d8[j] = 0;
    }
    m_stage->FUN_00411260();
    ClearMessages();
}

// FUNCTION: RALLYTROPHY 0x482010
// Rebuilds the standings for the local player's stage: players who reached
// it sorted by their time there, then the rest by progress.
void NetRace::FUN_00482010()
{
    int stage = m_localPlayer->unk1a18;
    int behindCount;
    Player* behind[6];
    unk828 = stage;
    showStandings = 1;
    behindCount = 0;
    DAT_00565490 = 0;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->active) {
            if (player->unk1a18 >= stage) {
                DAT_00565494[DAT_00565490++] = player;
            } else {
                behind[behindCount++] = player;
            }
        }
    }
    DAT_00564754 = stage - 1;
    qsort(DAT_00565494, DAT_00565490, 4, ComparePlayers1884);
    int count = DAT_00565490;
    int j;
    for (j = 0; j < count; j++) {
        m_entries[j].player = DAT_00565494[j];
    }
    qsort(behind, behindCount, 4, ComparePlayersStanding);
    for (j = 0; j < behindCount; j++) {
        m_entries[count + j].player = behind[j];
    }
    if (count) {
        int best = m_entries[0].player->unk1884[stage];
        FormatTime(best, m_entries[0].time);
        for (j = 1; j < count; j++) {
            FormatTimeDelta(m_entries[j].player->unk1884[stage] - best, m_entries[j].time);
        }
    }
    for (j = count; j < 6; j++) {
        m_entries[j].time[0] = 0;
    }
    unk82c = count + behindCount;
    for (j = 0; j < unk82c; j++) {
        m_entries[j].rank = j + 1;
    }
}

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

// FUNCTION: RALLYTROPHY 0x4822b0
// Same shape as FormatSessionTime 0x486be0: q, ones, tens; dead clamp; started = 1 first in each digit block.
// 2026-12-09 (iteration 114, ~16 compiles): tried replacing the dead clamp with tens = minutes / 10 % 10 (either order, one-use q local, ones = minutes - q * 10, div(), ternary mod, shared helper idea): all leave q recomputed after ones (277 differing bytes vs 0); the clamp stays.
// History: analysis/history/unk_481390.md
void FormatTimeDelta(int time, char* text)
{
    int i = 1;
    text[0] = '+';
    int minutes = time / 60000;
    int tensOfMinutes = minutes / 10;
    int ones = minutes % 10;
    int tens = tensOfMinutes % 10;
    // fakematch: dead clamp (after the only use of tensOfMinutes); its extra use orders the minutes / 10 first.
    if (tensOfMinutes > 9)
        tensOfMinutes = 9;
    int secTens = time / 10000 % 6;
    int secOnes = time / 1000 % 10;
    int hundredths = time / 100 % 10;
    int thousandths = time / 10 % 10;
    char started = 0;
    if (tens > 0) {
        started = 1;
        text[i++] = tens + '0';
    }
    if (ones > 0 || started) {
        started = 1;
        text[i++] = ones + '0';
        text[i++] = ':';
    }
    if (secTens > 0 || started) {
        text[i++] = secTens + '0';
    }
    text[i++] = secOnes + '0';
    text[i++] = ':';
    text[i++] = hundredths + '0';
    text[i++] = thousandths + '0';
    text[i] = 0;
}
// FUNCTION: RALLYTROPHY 0x481e20
// Flagged players are reset by FUN_00491110: at once for a remote player (DAT_00501314), else when flagged long
// enough and not in contact.
// A while loop with i++ at the label (a for loop enregisters the outer index in edi).
// History: analysis/history/unk_481390.md
void NetRace::FUN_00481e20()
{
    unsigned int i = 0;
    while (i < m_players.size()) {
        Player* player = m_players[i];
        if (Slot14(player)) {
            if (DAT_00501314 && !player->local) {
                player->FUN_00491110(1, m_time);
            } else if (player->flagged && (float)(m_time - player->flagTime) >= 5000.0f) {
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
        }
    next:
        i++;
    }
}

// FUNCTION: RALLYTROPHY 0x481f40
int NetRace::Slot13(Player* player)
{
    Car* car = player->car;
    if (player->unk30) {
        return 0;
    }
    int lap = car->unk1f120 - 3;
    if (lap < 0) {
        if (DAT_00501458) {
            lap += m_stage->unka04;
        } else {
            lap = 0;
        }
    }
    player->FUN_00491110(1, m_time);
    car->FUN_00468980(lap);
    return 1;
}

// FUNCTION: RALLYTROPHY 0x481fa0
void NetRace::Draw()
{
    FUN_00487200();
    FUN_004877a0();
    if (DAT_00501458) {
        FUN_00487b50();
    } else {
        FUN_00487920();
    }
    FUN_00488420();
    if (m_localPlayer->unk1a18 != unk828 || showStandings) {
        FUN_00482010();
        if (showStandings) {
            FUN_00487560();
            FUN_00484100();
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4823f0
// qsort comparators over Player* arrays.
int ComparePlayers1884(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int result = 0;
    if (right->unk1884[DAT_00564754 + 1] < left->unk1884[DAT_00564754 + 1]) {
        result = 1;
    } else if (left->unk1884[DAT_00564754 + 1] < right->unk1884[DAT_00564754 + 1]) {
        result = -1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x482430
int ComparePlayersStanding(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    if (right->unk1a1c < left->unk1a1c) {
        return -1;
    }
    if (left->unk1a1c < right->unk1a1c) {
        return 1;
    }
    if (right->unk1a18 < left->unk1a18) {
        return -1;
    }
    if (left->unk1a18 < right->unk1a18) {
        return 1;
    }
    Car* rightCar = right->car;
    Car* leftCar = left->car;
    if (leftCar && rightCar) {
        if (rightCar->unk1f120 < leftCar->unk1f120) {
            return -1;
        }
        if (leftCar->unk1f120 < rightCar->unk1f120) {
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
    if (DAT_0056b0b8->Start() >= 0) {
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4824f0
void NetRace::CloseSession()
{
    DAT_0056b0b8->Close();
}

// FUNCTION: RALLYTROPHY 0x482500
int NetRace::IsJoined()
{
    return DAT_0056b0b8->m_joined;
}

// FUNCTION: RALLYTROPHY 0x482510
void NetRace::FUN_00482510()
{
    if (m_host) {
        DAT_0056b0b8->m_connected = 0;
        SendGrid(1);
    }
}

// FUNCTION: RALLYTROPHY 0x482530
// True when every active player has driven all stages.
bool NetRace::Slot7()
{
    bool result = true;
    int stages = m_stage->stageCount;
    for (unsigned int i = 0; i < m_players.size(); i++) {
        Player* player = m_players[i];
        if (player->active && player->unk1a50 != stages) {
            result = false;
            break;
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4825d0
// Host: assigns start positions. For a new race, players not ready are
// dropped and the rest shuffled; otherwise the grid is ordered by total
// time (any position in ghost mode).
void NetRace::SendGrid(int newRace)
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
            if (player->state == 2 && (player->unk182c & 2)) {
                players[count++] = player;
            } else {
                drop[dropCount++] = player->id;
            }
        }
        Unlock();
        for (j = 0; j < dropCount; j++) {
            DAT_0056b0b8->m_peer->DestroyPeer(drop[j], 0, 0, 0);
        }
        DAT_0056b0b8->SetSessionDesc(count);
        for (j = 0; j < count; j++) {
            Player* player = players[j];
            int other = rand() % count;
            if (other != j) {
                players[j] = players[other];
                players[other] = player;
            }
        }
        IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
        for (j = 0; j < count; j++) {
            shuffled[j].type = 0;
            shuffled[j].sub = 3;
            shuffled[j].id = players[j]->id;
            if (DAT_00501314) {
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
        IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
        orderedBuffer.size = count * sizeof(MsgGridSlot);
        orderedBuffer.data = ordered;
        if (DAT_00501314) {
            for (j = 0; j < count; j++) {
                ordered[j].type = 0;
                ordered[j].sub = 3;
                ordered[j].id = players[j]->id;
                ordered[j].slot = 0;
            }
        } else {
            for (j = 0; j < count; j++) {
                DAT_0056473c[j] = players[j];
            }
            qsort(DAT_0056473c, count, 4, ComparePlayersTotal);
            for (j = 0; j < count; j++) {
                ordered[j].type = 0;
                ordered[j].sub = 3;
                ordered[j].id = DAT_0056473c[j]->id;
                ordered[j].slot = count - j;
            }
        }
        peer->SendTo(0, &orderedBuffer, 1, 0, 0, &orderedHandle, 8);
    }
}

// FUNCTION: RALLYTROPHY 0x482580
// Round-trip latency to a remote player in ms (0 for local players).
int NetRace::GetLatency(Player* player)
{
    int latency = 0;
    DWORD info[0x17];
    info[0] = sizeof(info);
    if (!player->local) {
        IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
        if (peer) {
            if (peer->GetConnectionInfo(player->id, info, 0) == 0) {
                latency = info[1];
            }
        }
    }
    return latency;
}

// FUNCTION: RALLYTROPHY 0x4828d0
void NetRace::SetUnk850(int value)
{
    unk850 = value;
}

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
        m_localPlayers.PushBack(player);
    }
    m_players.PushBack(player);
    unk85c = 1;
    unk860 = 1;
    if (m_host && !DAT_0056b0b8->m_connected) {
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
    player->unk1828 = 0;
    m_removed.PushBack(player);
    if (m_host) {
        gcd_disconnect_user(player->id);
    }
    Unlock();
}

// FUNCTION: RALLYTROPHY 0x482a40
void NetRace::AddUnk8c0(int value)
{
    unk8c0.push_back(value);
}

// FUNCTION: RALLYTROPHY 0x482bf0
void NetRace::FUN_00482bf0(Player* player)
{
    Lock();
    for (unsigned int i = 0; i < m_players.size(); i++) {
        if (m_players[i] == player) {
            player->unk182c = 15;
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
    player->unk34 = 1;
    if (player == m_localPlayer) {
        m_host = 1;
        unk85c = 1;
        DAT_0056b0b8->m_host = m_host;
    }
    unk854 = 1;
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
                length = sender->FUN_00491490(data, size);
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
// History: analysis/history/unk_481390.md
int NetRace::OnMessage(const BYTE* data, int size)
{
    int length = size;
    switch (data[1]) {
    case 0: {
        DWORD id = *(DWORD*)(data + 2);
        int state = *(int*)(data + 6);
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->state = state;
            if (state == 4) {
                player->unk17ec = 0;
            }
            if (player == m_hostPlayer) {
                unk844 = state;
            }
            if (player == m_localPlayer) {
                unk848 = state;
            }
            unk85c = 1;
        }
        Unlock();
        length = 10;
        break;
    }
    case 1: {
        DWORD id = *(DWORD*)(data + 4);
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->Lock();
            player->unk2c = data[2];
            player->unk24 = data[3] != 0;
            player->FUN_00490fb0((const char*)data + 9);
            player->unk20 = data[8];
            player->Unlock();
            unk860 = 1;
        }
        Unlock();
        length = 0x27;
        break;
    }
    case 2: {
        DWORD now = timeGetTime();
        DWORD id = m_localPlayer->id;
        unk878 = now;
        unk87c = 1;
        for (int i = 0; i < data[2]; i++) {
            if (((DWORD*)(data + 3))[i] == id) {
                unk878 = ((WORD*)(data + 0x1b))[i] + now;
                break;
            }
        }
        length = 0x27;
        break;
    }
    case 3: {
        DWORD id = *(DWORD*)(data + 2);
        int value = data[6];
        Lock();
        Player* player = FindPlayer(id);
        if (player) {
            player->Lock();
            player->unk1a70 = value;
            player->unk1a74 = 1;
            player->Unlock();
        }
        Unlock();
        length = 7;
        break;
    }
    case 4:
        DEBUG_LOG("-RTNET_HCMD_SYNC: %i", *(short*)(data + 2));
        unk870 = *(short*)(data + 2);
        length = 4;
        break;
    case 5:
        length = 0xb;
        if (m_localPlayer) {
            Lock();
            m_localPlayer->unk1830 = *(int*)(data + 2);
            m_localPlayer->unk1834 = *(int*)(data + 6);
            unk858 = 1;
            Unlock();
        }
        break;
    case 6: {
        length = 0x4f;
        Lock();
        for (unsigned int i = 0; i < m_players.size(); i++) {
            if (m_players[i]->id == *(DWORD*)(data + 2)) {
                Player* player = m_players[i];
                strcpy(player->unk1839, (const char*)data + 6);
                player->unk182c = 3;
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
    DAT_0056b0b8->m_peer->SendTo(m_hostPlayer->id, &buffer, 1, 0, 0, &handle, 8);
}

// FUNCTION: RALLYTROPHY 0x483040
void NetRace::SendByte(BYTE value)
{
    MsgByte message;
    BufferDesc buffer;
    DWORD handle;
    message.type = 1;
    message.sub = 4;
    message.value = value;
    buffer.size = sizeof(message);
    buffer.data = &message;
    DAT_0056b0b8->m_peer->SendTo(0, &buffer, 1, 150, 0, &handle, 0x32);
}

// FUNCTION: RALLYTROPHY 0x483090
// Tells the host the local player's name and options.
void NetRace::SendPlayerInfo()
{
    MsgPlayerInfo message;
    BufferDesc buffer;
    DWORD handle;
    Player* player = m_localPlayer;
    message.type = 0;
    message.sub = 1;
    message.unk2c = player->unk2c;
    message.unk24 = player->unk24;
    message.id = player->id;
    message.unk20 = player->unk20;
    strcpy(message.name, player->name);
    buffer.size = sizeof(message);
    buffer.data = &message;
    DAT_0056b0b8->m_peer->SendTo(m_hostPlayer->id, &buffer, 1, 0, 0, &handle, 8);
}

// FUNCTION: RALLYTROPHY 0x483130
// Sends the local car's setup to everyone.
void NetRace::SendSetup(BYTE value)
{
    MsgSetup message;
    BufferDesc buffer;
    DWORD handle;
    Car* car = m_localPlayer->car;
    message.type = 1;
    message.sub = 3;
    message.setup[0] = car->unk0;
    message.setup[1] = car->unk4;
    message.setup[2] = car->unk8;
    message.setup[3] = car->unkc;
    message.setup[4] = car->unk10;
    message.value = value;
    buffer.size = sizeof(message);
    buffer.data = &message;
    DAT_0056b0b8->m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
}

// FUNCTION: RALLYTROPHY 0x4831b0
int NetRace::GetUnk844()
{
    return unk844;
}

// NONMATCHING: RALLYTROPHY 0x4831c0
// Per-frame network service: removes dropped players, sends the chat line,
// the host's player list, state, clock corrections and name handshakes.
// Close (1924 vs 1898 bytes): control flow and call sequence match; what
// differs is `this` in ebp instead of ebx (so the original's cached zero
// register is lost), the stack layout (frame 0x568 vs 0x390: the original
// overlaps the message arrays with the ansi/wide buffers) and the 0x1c/0x24
// temps. Tried inline_depth, auto_inline, local references: no effect.
// Tried 2026-10-30 night: !x/else restructure of the Close arm, volatile/plain/dead-store zero locals (VC6 folds them, original caches xor ebp,ebp), self volatile, peer uncached, loop forms, union overlay of ansi/wide with message arrays (frame 0x368, 320 insns); all stay ~323 because this stays in ebp.
// Tried 2026-11-01 re-pass: 9 variants of a volatile/plain/pointer-read zero local `z` (function top, before UpdateMessages, before the chat block, before the host loop) used for the unk858/860/85c compares and stores, SendTo/DestroyPeer zero args, plus self volatile; all 323-346 insns differ (323 best), `this` stays in ebp, so no improvement.
// 2026-11-11: frame 0x568 -> 0x36c (original 0x390) and 1924 -> 1918 bytes by following the stack-slot sharing
// rule (NOTES "Stack slot sharing"): ansi/wide as one 0x200-byte struct (shares the 0x2e8 player-info slot, as
// the original's addresses esp+0xa0 / esp+0x1a0 show), MsgState messages[8] (the original keeps it at the chat
// line's 0x50 slot), and a BufferDesc/handle per sending block. Still 0x24 short, and `this` is in ebp, not ebx.
// 2026-11-13: 330 -> 196 insns differ (this now in ebx like the original): the unk860/unk85c send loops read
// m_players[i]->field directly (original reloads the element after each message byte store) and the clock loop
// counts down from a hoisted size (no per-iteration size()/bounds check). Still missing: the original caches a
// zero register (xor ebp,ebp) from the chat block through the host loop; we only cache it in sub-ranges.
// 2026-12-06 rung 10 (Sonnet, ~55 compiles, no byte change; still 1929 vs 1898, 350 normalised diff lines): the 1.00 twin starts at
// 0x47efb0's function head (v100.py mis-locates it; real head ~0x47ed00..0x47f360, frame also 0x390) and has TWO "error: %s" logger calls
// (v100log sees one: its size is truncated): GetLocalHostAddresses != 0x80158100 and GetPeerAddress < 0, both with the dxerr string
// 0x49e390; restored with DEBUG_LOG, byte-neutral here. 1.00 also keeps a cached zero (ebx there, ebp in 1.01) and the dead pre-call
// `addresses = 0` slot store that 1.01 keeps (we drop it; addresses as call argument, init at declaration, hr locals, volatile: no
// effect or regime B). Mechanism (NOTES "Zero-constant register"): the 31 extra bytes are all the missing zero register
// (push 0 / mov [m],0 / test+cmp vs push ebp / mov [m],ebp / cmp [m],ebp). One extra zero store in the chat block flips the allocation
// to a different regime (zero beats `this`: this=ebp, zero=esi/edi; 677+ diff lines), so the original sits between: zero cached from the
// chat block with this=ebx. Message byte stores are sub-then-type descending in the original (ascending in ours even with the source
// order swapped), probably another symptom of the zero register. Also tried: nested ifs for the chat guard, DWORD handle=0, address=0.
// 2026-12-09 rung 2 (Sonnet, ~100 compiles): 151 -> 93 normalised diff lines, size 1929 -> 1943 (the zero register is still missing, see below).
// Worked: the name copied as one 8-byte NameKey (the original keeps the first dword in a register across the message store), message arrays
// indexed `messages[i].f` instead of a walking `out` pointer (the original reloads the element pointer after every message byte store; ours
// CSE'd it), int temps for the three BYTE fields (the original reads dwords), `address = 0` at declaration with `count = 0` just before the
// first GetLocalHostAddresses (the original's dead top-of-branch zero store is the address slot), peer read after the message buffer setup.
// LEAD (steering, not merged): wrapping the chat block in `do { ... } while (0);` moves the cached zero's start to the chat guard and gives
// 1902 vs 1898 bytes, 316 differing bytes, 30 diff lines (a real `while` flips to the other regime, 321 lines); no natural source form found.
// Merge review 2026-12-09: merged only the messages[i] indexing and the address/count declarations (1941 bytes, insdiff 151 -> 124). NOT merged (steering in a non-exact function): the NameKey struct puns on message.name and Player::unk1830/1834, the one-use int temps a/b/c for the BYTE fields (if the original reads dwords, the Player field types are the lead), and the one-use `peer` local in the chat block. All together: 1943, 93 lines.
// 2026-12-09 iteration 113 (rung 7, 3 compiles): RaceMode::running is now volatile: byte-neutral here (1941/1410, insdiff 124). The original tests every volatile flag as `xor ebp,ebp; cmp [m],ebp` (unk85c, running): the per-block zero register, ours `mov eax,[m]; test`. unk858 volatile breaks NetRace ctor/OnMessage (not volatile); `int sum = 0` above the running test: 1930/1407 but insdiff 140 (not kept).
// 2026-12-09 iteration 120 (rung 3b, ~85 compiles, volatile running/unk844 already in): kept the natural parts only (peer read after the message buffer setup in the chat block, `Player* player` hoisted above the clock loop's unk34 test, `DWORD id = player->id` read after the delta*other test where the original loads it): 1941 -> 1937 bytes, insdiff 124 -> 96. STEERED variant (scratch only, not merged) is size-EXACT 1898/1898, insdiff 10, 164 differing bytes (1410 before): the chat block wrapped in `do { if (...) {...} } while (0);` (any other wrapper, break/goto/for-once/while, gives 73 lines; the do-while moves the cached zero's start to the chat guard, as the 2026-12-09 rung 2 lead), the name read as `struct NameKey { int a, b; } name = *(NameKey*)RandomName(8);` (value copy; a pointer copy re-reads), message.name[0..7] and player->unk1830 stored from it, and one-use int temps for the three BYTE message fields (the original loads dwords: Player fields are int, MsgPlayerInfo's BYTE; an int temp keeps the dword load). Frame 0x36c vs 0x390: MsgPlayerInfo messages[20] gives 0x390 (164 bytes) but the original's text/array base is 0xa0 vs ours 0x84. Left in the steered variant: (1) `mov [esp+N],eax` of name[0] sinks after the SendTo pushes (original stores it right after the load; 120 statement orders of the six name/buffer stores all give 10 lines), (2) the vtable load `mov edx,[edi]` of the unk860/unk85c SendTo sits right after Unlock in ours, after the buffer.data store in the original (size/data order, one-use peer locals, DAT_0056b0b8->m_peer: no effect or +60 lines). Tried and failed: free inline function for the chat block (107), `m_players[i]->` repeated instead of a player local in the clock loop (42-59), nested/guarded forms of the chat block (73).
// 2026-12-09 iteration 121 (rung 3b, ~330 compiles incl. sweeps): kept natural parts only (1941 bytes, insdiff 124 -> 116): `WCHAR wide[0x100]` (the text struct is 0x300 bytes, so the frame is 0x390 with MsgPlayerInfo messages[19]; no pad needed), message.sub stored before message.type (original order), host loop index its own variable (the original keeps it at a different slot from the first loops' i and from peer). STEERED variant is now 2 insdiff lines, 22 differing bytes, 1898/1898 (scratch best_2lines.cpp, not merged): iteration-120 steering plus (a) ONE function-scope `BufferDesc buffer; DWORD handle;` shared by the unk860/unk85c/clock blocks while the chat and name blocks keep block-local ones (all five local or all shared: 125-164 bytes; this reproduces the original's slots 0x28/0x30 and 0x40/0x48), (b) `WCHAR wide[0x100]` + messages[19] (frame 0x390 exactly, no messages[20] pad), (c) a separate loop index for the host player loop (peer no longer shares i's slot), (d) message.sub before message.type. Only left: `mov [msg+2],eax` (name[0]) sinks below the SendTo pushes (original stores it right after the load); 120 orders of the five later stores, memcpy, struct copy, seq/pointer forms, one extra copy, buffer stores before the name copy: all keep it (or break size).
// Merge review 2026-12-09: the kept `peer` and `id` locals are one-use temps (steering, function not exact); without them
// (only `Player* player` hoisted) it is 144 lines, worse than the current 124, so the source is unchanged. Steered variant:
// analysis lead file not in repo (scratch leads/servicenetwork_4831c0_10lines.cpp, 1898 bytes, 164 differing, 10 lines).
void NetRace::ServiceNetwork()
{
    BufferDesc buffer;
    DWORD handle;
    unsigned int i;
    if (DAT_0056b0b8) {
        DAT_0056b0b8->FUN_00485610();
    }
    UpdateMessages();
    if (m_host) {
        if (unk8c0.size() > 0) {
            for (i = 0; i < unk8c0.size(); i++) {
                RemovePlayer((Player*)unk8c0[i]);
            }
            unk8c0.Resize(0);
        }
    }
    if (unk850) {
        if (m_removed.size() > 0) {
            Lock();
            for (i = 0; i < m_removed.size(); i++) {
                Player* player = m_removed[i];
                std::vector<Player*>::iterator it;
                for (it = m_players.begin(); it != m_players.end(); it++) {
                    if (player == *it) {
                        delete player;
                        m_players.Erase1(it);
                        break;
                    }
                }
            }
            m_removed.Resize(0);
            Unlock();
        }
    }
    if (unk858 && m_hostPlayer && m_localPlayer) {
        MsgChatLine message;
        BufferDesc buffer; DWORD handle;
        message.sub = 6;
        message.type = 0;
        Lock();
        Player* local = m_localPlayer;
        gcd_compute_response(FUN_004a1820(), (const char*)&local->unk1830, message.text);
        buffer.size = sizeof(message);
        buffer.data = &message;
        message.id = local->id;
        DAT_0056b0b8->m_peer->SendTo(m_hostPlayer->id, &buffer, 1, 0, 0, &handle, 8);
        unk858 = 0;
        Unlock();
    }
    if (m_host) {
        Lock();
        for (unsigned int h = 0; h < m_players.size(); h++) {
            Player* player = m_players[h];
            int flags = player->unk182c;
            if (!(flags & 1)) {
                MsgName message;
                BufferDesc buffer; DWORD handle;
                message.sub = 5;
                message.type = 0;
                int* name = (int*)RandomName(8);
                int b = name[1];
                int a = name[0];
                *(int*)&message.name[0] = a;
                *(int*)&message.name[4] = b;
                message.end = 0;
                buffer.size = sizeof(message);
                buffer.data = &message;
                player->unk1830 = a;
                player->unk1834 = b;
                player->unk182c = 1;
                DAT_0056b0b8->m_peer->SendTo(player->id, &buffer, 1, 0, 0, &handle, 8);
            } else if (flags == 3) {
                IDirectPlay8Address* address = 0;
                IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
                IDirectPlay8Address** addresses;
                DWORD size;
                DWORD type;
                struct { char ansi[0x100]; WCHAR wide[0x100]; } text;
                player->unk182c = 7;
                size = 0x100;
                text.wide[0] = 0;
                text.ansi[0] = 0;
                if (!player->local || !player->unk34) {
                    HRESULT hr = peer->GetPeerAddress(player->id, &address, 0);
                    if (hr < 0) {
                        DEBUG_LOG("error: %s", DXErrorString(hr));
                    } else if (address) {
                        address->GetComponentByName(L"hostname", text.wide, &size, &type);
                        FUN_004b7730(text.ansi, text.wide, -1);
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
                            FUN_004b7730(text.ansi, text.wide, -1);
                            for (DWORD j = 0; j < count; j++) {
                                addresses[j]->Release();
                            }
                        }
                        delete[] addresses;
                        addresses = 0;
                    }
                }
                unsigned long address_ = inet_addr(text.ansi);
                gcd_authenticate_user(player->id, address_, (const char*)&player->unk1830, player->unk1839, ServiceCallback, player);
            } else if (flags & 8) {
                IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
                player->unk182c = 0;
                if (!m_host || !player->local) {
                    peer->DestroyPeer(player->id, 0, 0, 0);
                } else {
                    DAT_0056b0b8->Close();
                    Unlock();
                    return;
                }
            }
        }
        Unlock();
        gcd_think();
        IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
        if (unk860) {
            MsgPlayerInfo messages[19];
            Lock();
            unk860 = 0;
            int count = m_players.size();
            for (i = 0; (int)i < count; i++) {
                messages[i].type = 0;
                messages[i].sub = 1;
                messages[i].unk2c = m_players[i]->unk2c;
                messages[i].unk24 = m_players[i]->unk24;
                messages[i].id = m_players[i]->id;
                messages[i].unk20 = m_players[i]->unk20;
                strcpy(messages[i].name, m_players[i]->name);
            }
            Unlock();
            buffer.size = count * sizeof(MsgPlayerInfo);
            buffer.data = messages;
            peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
        }
        if (unk85c) {
            MsgState messages[8];
            Lock();
            unk85c = 0;
            int count = m_players.size();
            for (i = 0; (int)i < count; i++) {
                messages[i].type = 0;
                messages[i].sub = 0;
                messages[i].id = m_players[i]->id;
                messages[i].state = m_players[i]->state;
            }
            Unlock();
            buffer.size = count * sizeof(MsgState);
            buffer.data = messages;
            peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
        }
        if (running && m_time - unk874 > 2000) {
            unk874 = m_time;
            int sum = 0;
            for (int k = 0; k < 8; k++) {
                sum += unk8d8[k];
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
                if (!m_players[i]->unk34) {
                    Player* player = m_players[i];
                    int offset = player->unk181c;
                    int other = player->unk1820;
                    int delta = abs(offset) - sum;
                    if (delta > 0) {
                        if (offset < 0) {
                            delta = -delta;
                        }
                        if (delta * other < 0) {
                            int half = (delta - other) >> 1;
                            if (abs(half) > 20) {
                                if (half > 300) {
                                    half = 300;
                                } else if (half < -300) {
                                    half = -300;
                                }
                                message.offset = (short)half;
                                peer->SendTo(player->id, &buffer, 1, 0, 0, &handle, 0x32);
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
    DAT_00564718[length] = 0;
    while (length--) {
        DAT_00564718[length] = rand() % 26 + 'a';
    }
    return DAT_00564718;
}

// FUNCTION: RALLYTROPHY 0x483980
// Completion callback of gcd_authenticate_user: flags the player when the check fails.
void ServiceCallback(int, int status, const char*, void* instance)
{
    Player* player = (Player*)instance;
    if (!status) {
        DAT_00501450->FUN_00482bf0(player);
    }
}

// FUNCTION: RALLYTROPHY 0x4839a0
// Per-frame sends: the stage time when the local player finishes a stage,
// and the car state ten times a second (once a second with the extension).
void NetRace::SendUpdate()
{
    Player* local = m_localPlayer;
    BufferDesc buffer;
    DWORD handle;
    int stage = local->unk1a18;
    if (stage != unk880) {
        MsgStage message(stage - 1, local->unk1884[stage], local->unk1a20);
        unk880 = stage;
        buffer.size = sizeof(message);
        buffer.data = &message;
        DAT_0056b0b8->m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x28);
    }
    int now = m_time;
    if (now - unk868 > 100) {
        IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
        MsgCarState message;
        unk868 = now;
        Car* car = local->car;
        message.type = 1;
        message.sub = 0;
        car->GetState(&message.state);
        message.state.time = now;
        message.unk44 = local->flagTime;
        message.remoteMask = 0;
        for (unsigned int i = 0; i < m_players.size(); i++) {
            Player* player = m_players[i];
            if (player != local && player->unk4c) {
                message.remoteMask |= 1 << (player->startSlot - 1);
            }
        }
        buffer.data = &message;
        buffer.size = 0x5e;
        if (now - unk86c > 1000) {
            message.extended = 1;
            message.unk5f = 1;
            unk86c = now;
            buffer.size = sizeof(message);
            car->GetState2(&message.state2);
            message.state2.time = now;
            if (m_host) {
                message.clockOffset = 0;
            } else {
                int sum = 0;
                for (int j = 0; j < 8; j++) {
                    sum += unk8d8[j];
                }
                int offset = m_hostPlayer->unk181c;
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
// True when every active player has finished (state 5).
int NetRace::AllFinished()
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
    IDirectPlay8Peer* peer = DAT_0056b0b8->m_peer;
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
    unk864 = 1;
    peer->SendTo(0, &buffer, 1, 0, 0, &handle, 0x88);
}

// FUNCTION: RALLYTROPHY 0x483d60
int NetRace::Slot14(Player* player)
{
    int result = player->active;
    if (!result && held && player->car && player->car->unk1bef4 >= m_time) {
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
                if (!player->unk1828) {
                    NetMessage* message = &m_messages[m_nextMessage];
                    sprintf(message->text, "%s: %s", player->name, FUN_00405380(0x135));
                    message->time = m_time;
                    message->active = 1;
                    player->unk1828 = 1;
                    if (++m_nextMessage >= 4) {
                        m_nextMessage = 0;
                    }
                }
            }
            Unlock();
        }
        if (unk854) {
            unk854 = 0;
            NetMessage* message = &m_messages[m_nextMessage];
            sprintf(message->text, "%s: %s", m_hostPlayer->name, FUN_00405380(0x123));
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

// FUNCTION: RALLYTROPHY 0x484100
void NetRace::FUN_00484100()
{
    float y = DAT_0056aeac * 12.0f;
    float step = DAT_0056aeac * 20.0f;
    for (int i = 0; i < unk82c; i++) {
        DrawEntry(DAT_0056aea8 * 5.0f, y, 2 - m_entries[i].player->ping);
        y += step;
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
        TextRenderer* text = DAT_0056b0c8->text;
        text->scaleX = DAT_0056aea8 * 0.85f;
        text->scaleY = DAT_0056aeac * 0.85f;
        Color color(0xffff0000);
        float step = DAT_0056aeac * 28.0f;
        float x = DAT_0056aeac * 44.0f;
        float y = DAT_0056aeac * 700.0f - count * step;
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
                text->color = color.value;
                text->Print(DAT_0056b0ac, x, y, message->text, 0, 1.0f, 1.0f);
                y += step;
            }
        }
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
    }
}

// FUNCTION: RALLYTROPHY 0x484190
// Right/bottom edges are stored in place (not via SetQuad) so x+w is computed before y+h; w is declared first.
// Draws one 16x16 icon from the 2x2 sheet at unk8f8 (kind 0..2).
void NetRace::DrawEntry(float x, float y, int kind)
{
    Vec2 uv[4];
    Vec2 position[4];
    int selectedKind = *(volatile int*)&kind;
    Color color;
    color.value = 0xffffffff;
    if (selectedKind == 0) {
        SetQuad(uv, 0.0f, 0.5f, 0.5f, 1.0f);
    } else if (selectedKind == 1) {
        SetQuad(uv, 0.5f, 0.0f, 1.0f, 0.5f);
    } else {
        SetQuad(uv, 0.0f, 0.0f, 0.5f, 0.5f);
    }
    float w = DAT_0056aea8 * 16.0f;
    float h = DAT_0056aeac * 16.0f;
    position[0].x = position[3].x = x;
    position[0].y = position[1].y = y;
    position[1].x = position[2].x = x + w;
    position[2].y = position[3].y = y + h;
    ((RaceDeviceSlots*)DAT_0056b0ac)->SetTexture(m_pingSprite);
    ((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(position, uv, color, 1.0f, 1.0f);
}

// Compiler-generated functions VC6 emits for this module. Each marker names
// the exact COFF symbol; the typedef only gives match.py a definition line.

// FUNCTION: RALLYTROPHY 0x481580
// SYMBOL: ??_GNetRace@@UAEPAXI@Z
// NetRace scalar deleting destructor
typedef void Generated_481580();

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x4843b0
// SYMBOL: _$E23
typedef void Generated_4843b0();

// FUNCTION: RALLYTROPHY 0x4843d0
// SYMBOL: _$E22
typedef void Generated_4843d0();
