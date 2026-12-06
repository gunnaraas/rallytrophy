// Networking T_56b0b8 (0x4843e0-0x4856ef): DirectPlay 8.
#include "unk_481390.h"
#include "gamespy.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "dplay8.h"

extern const char* DAT_004fe7a0[8]; // command names (first: "connect")

// FUNCTION: RALLYTROPHY 0x4843e0
// original: FUN_004843e0
// The volatile m_joined store pins the scheduling boundary before the first string copy.
// Assembly: ev_e7edf0c1386c788396302f812d79cb68be449215a9f3002adddd2dfbabb39df6
// Pseudocode: ev_1afaf7da59c895b3f9bed067f57010ad1a993c52ce4efac8acc63aa16cd3d8f5
T_56b0b8::T_56b0b8()
{
    m_peer = 0;
    m_lobby = 0;
    m_lobbyConnection = 0;
    m_asyncOperation = 0;
    m_race = 0;
    m_host = 0;
    m_lobbied = 0;
    unk18 = 0;
    *(volatile int*)&m_joined = 0; // fakematch: scheduling barrier before the first string copy
    m_connected = 0;
    m_providerFound = 0;
    m_port = 0;
    m_hostName[0] = 0;
    wcscpy(m_playerName, L"Default player");
    wcscpy(m_sessionName, L"Default Session");
    m_ghostMode = DAT_00501314;
    m_rally = 0;
    m_damage = DAT_00501318;
    m_cars = DAT_00501320;
    m_option4 = DAT_00501324;
    unk10 = 0;
    m_asyncOperation = 0;
    m_result = 0x80158480;
    DAT_00565368 = this;
    Initialize();
    ParseCommandLine();
}

// FUNCTION: RALLYTROPHY 0x4844a0
T_56b0b8::~T_56b0b8()
{
    Release();
    DAT_00565368 = 0;
}

// FUNCTION: RALLYTROPHY 0x4844b0
// Creates the peer and lobby objects and selects the TCP/IP provider.
HRESULT T_56b0b8::Initialize()
{
    m_lobbyConnection = 0;
    HRESULT hr = CoCreateInstance(DAT_004e2810, 0, 1, DAT_004e2800, (void**)&m_peer);
    if (hr < 0) {
        return hr;
    }
    hr = CoCreateInstance(DAT_004e27e0, 0, 1, DAT_004e27d0, (void**)&m_lobby);
    if (hr < 0) {
        return hr;
    }
    hr = m_peer->Initialize(this, PeerCallback, 1);
    if (hr < 0) {
        return hr;
    }
    IDirectPlay8Peer* peer = m_peer;
    PeerCaps caps;
    caps.size = sizeof(caps);
    peer->GetCaps(&caps, 0);
    caps.connectTimeout = 3000;
    caps.connectRetries = 20;
    peer->SetCaps(&caps, 0);
    DWORD connection;
    hr = m_lobby->Initialize(this, LobbyCallback, &connection, 1);
    if (hr < 0) {
        return hr;
    }
    peer = m_peer;
    DWORD count = 0;
    DWORD size = 0;
    hr = peer->EnumServiceProviders(0, 0, 0, &size, &count, 0);
    if (hr != 0x80158100) {
        return hr;
    }
    ServiceProviderInfo* providers = (ServiceProviderInfo*)operator new(size);
    hr = peer->EnumServiceProviders(0, 0, providers, &size, &count, 0);
    if (hr < 0) {
        return hr;
    }
    ServiceProviderInfo* info = providers;
    for (DWORD i = 0; i < count; info++, i++) {
        if (memcmp(&info->guid, &DAT_004e27f0, sizeof(GUID)) == 0) {
            DAT_00564758 = info->guid;
            m_providerFound = 1;
            break;
        }
    }
    operator delete(providers);
    ProviderCaps providerCaps;
    providerCaps.size = sizeof(providerCaps);
    peer->GetSPCaps(&DAT_00564758, &providerCaps, 0);
    providerCaps.systemBufferSize = 0;
    peer->SetSPCaps(&DAT_00564758, &providerCaps, 0);
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484680
// Reads the network options from the command line. "+connect" or "+host"
// marks the game as launched for a network session.
void T_56b0b8::ParseCommandLine()
{
    int connect = 0;
    int host = 0;
    for (int i = 0; i < DAT_0056b0c4->GetCount(); i++) {
        int command = FindCommand(DAT_0056b0c4->GetArg(i));
        int hasArg = 0;
        if (i + 1 < DAT_0056b0c4->GetCount()) {
            if (FindCommand(DAT_0056b0c4->GetArg(i + 1)) == 8) {
                hasArg = 1;
            }
        }
        switch (command) {
        case 0:
            if (hasArg) {
                const char* address = DAT_0056b0c4->GetArg(i + 1);
                int length = strlen(address);
                memcpy(DAT_00564f68, address, length + 1);
                char* port = 0;
                for (int j = 0; j < length; j++) {
                    if (DAT_00564f68[j] == ':') {
                        DAT_00564f68[j] = 0;
                        if (j + 1 < length) {
                            port = &DAT_00564f68[j + 1];
                        }
                        break;
                    }
                }
                FUN_004b7710(m_hostName, DAT_00564f68, -1);
                if (port) {
                    m_port = atoi(port);
                }
                if (!m_port) {
                    m_port = 0x7274;
                }
                i++;
                connect = 1;
            }
            break;
        case 1:
            if (hasArg) {
                FUN_004b7710(m_playerName, DAT_0056b0c4->GetArg(i + 1), -1);
                i++;
            }
            break;
        case 2:
            m_host = 1;
            host = 1;
            if (hasArg) {
                m_port = atoi(DAT_0056b0c4->GetArg(i + 1));
                i++;
            }
            if (!m_port) {
                m_port = 0x7274;
            }
            break;
        case 3:
            if (hasArg) {
                FUN_004b7710(m_sessionName, DAT_0056b0c4->GetArg(i + 1), -1);
                i++;
            }
            break;
        case 4:
            if (hasArg) {
                const char* name = DAT_0056b0c4->GetArg(i + 1);
                for (int rally = 0; rally < 54; rally++) {
                    if (_stricmp(DAT_004fe7c0[rally].name, name) == 0) {
                        m_rally = rally;
                        break;
                    }
                }
                i++;
            }
            break;
        case 5:
            if (hasArg) {
                if (_stricmp(DAT_0056b0c4->GetArg(i + 1), "1") == 0) {
                    DAT_00501314 = m_ghostMode = 1;
                } else {
                    DAT_00501314 = m_ghostMode = 0;
                }
                i++;
            }
            break;
        case 6:
            if (hasArg) {
                if (_stricmp(DAT_0056b0c4->GetArg(i + 1), "0") == 0) {
                    DAT_00501318 = m_damage = 0;
                } else {
                    DAT_00501318 = m_damage = 1;
                }
                i++;
            }
            break;
        case 7:
            if (hasArg) {
                const char* cars = DAT_0056b0c4->GetArg(i + 1);
                if (_stricmp(cars, "novice") == 0) {
                    DAT_00501320 = m_cars = 0;
                } else if (_stricmp(cars, "intermediate") == 0) {
                    DAT_00501320 = m_cars = 1;
                } else if (_stricmp(cars, "expert") == 0) {
                    DAT_00501320 = m_cars = 2;
                } else if (_stricmp(cars, "all") == 0) {
                    DAT_00501320 = m_cars = 3;
                }
                i++;
            }
            break;
        }
    }
    if (host || connect) {
        m_lobbied = 1;
    }
}

// FUNCTION: RALLYTROPHY 0x484a90
// Index of a command name in the table (case-insensitive), 8 if unknown.
int T_56b0b8::FindCommand(const char* name)
{
    int i;
    for (i = 0; i < 8; i++) {
        if (_stricmp(DAT_004fe7a0[i], name) == 0) {
            break;
        }
    }
    return i;
}

// FUNCTION: RALLYTROPHY 0x484ac0
// Leaves the current session (ending it when hosting) and releases DirectPlay.
void T_56b0b8::Close()
{
    IDirectPlay8Peer* peer = m_peer;
    if (peer) {
        int host = m_host;
        if (host && m_connected) {
            peer->TerminateSession(0, 0, 0);
        }
        if (m_asyncOperation) {
            peer->CancelAsyncOperation(m_asyncOperation, 0x8000);
        }
        m_connected = 0;
        if (host) {
            gcd_shutdown();
        }
    }
    Release();
}

// FUNCTION: RALLYTROPHY 0x484b20
HRESULT T_56b0b8::Release()
{
    DAT_00565368 = 0;
    if (m_peer) {
        m_peer->Close(0);
        m_peer->Release();
        m_peer = 0;
    }
    if (m_lobby) {
        m_lobby->Close(0);
        m_lobby->Release();
        m_lobby = 0;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484b70
HRESULT __stdcall T_56b0b8::PeerCallback(void* context, DWORD type, void* message)
{
    if (DAT_00565368) {
        DAT_00565368->OnPeerMessage(type, message);
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484b90
HRESULT __stdcall T_56b0b8::LobbyCallback(void* context, DWORD type, void* message)
{
    if (DAT_00565368) {
        return DAT_00565368->OnLobbyMessage(type, message);
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484bc0
// The volatile joined store keeps the target's TERMINATE_SESSION store order,
// including the saved-EDI pop between the joined and result writes.
HRESULT T_56b0b8::OnPeerMessage(DWORD type, void* message)
{
    switch (type) {
    case 0xffff000e: { // DPN_MSGID_INDICATE_CONNECT
        DWORD* msg = (DWORD*)message;
        if (!m_connected || msg[2] < 4 || *(DWORD*)msg[1] < 0x10002) {
            return 0x80158260;
        }
        break;
    }
    case 0xffff0007: { // DPN_MSGID_CREATE_PLAYER
        DWORD* msg = (DWORD*)message;
        IDirectPlay8Peer* peer = m_peer;
        DWORD size = 0;
        HRESULT hr = peer->GetPeerInfo(msg[1], 0, &size, 0);
        if (hr < 0 && hr != 0x80158100) {
            return hr;
        }
        DWORD* info = (DWORD*)operator new(size);
        memset(info, 0, size);
        info[0] = 0x18;
        DWORD id = msg[1];
        hr = peer->GetPeerInfo(id, info, &size, 0);
        if (hr < 0) {
            operator delete(info);
            return hr;
        }
        int host = 0;
        int local = 0;
        if (info[5] & 2) {
            local = 1;
            wcscpy(m_playerName, (WCHAR*)info[2]);
        }
        if (info[5] & 4) {
            host = 1;
        }
        msg[2] = (DWORD)m_race->AddPlayer((WCHAR*)info[2], id, host, local);
        operator delete(info);
        InterlockedExchange(&unk10, 1);
        return 0;
    }
    case 0xffff0009: // DPN_MSGID_DESTROY_PLAYER
        m_race->RemovePlayer(((Player**)message)[2]);
        return 0;
    case 0xffff0011: { // DPN_MSGID_RECEIVE
        DWORD* msg = (DWORD*)message;
        DWORD size = msg[4];
        if (size > 1) {
            SettingsMessage* data = (SettingsMessage*)msg[3];
            if (data->type == 2) {
                int rally = data->settings.rally;
                DAT_00501314 = m_ghostMode = data->settings.ghostMode;
                DAT_00501318 = m_damage = data->settings.damage;
                DAT_00501320 = m_cars = data->settings.cars;
                DAT_00501324 = m_option4 = data->settings.option4;
                m_rally = rally;
                m_rallyInfo[0] = DAT_004fe7c0[rally].info[0];
                m_rallyInfo[1] = DAT_004fe7c0[rally].info[1];
                m_rallyInfo[2] = DAT_004fe7c0[rally].info[2];
                m_rallyInfo[3] = DAT_004fe7c0[rally].info[3];
                return 0;
            }
            m_race->OnReceive((Player*)msg[2], (const BYTE*)data, size);
            return 0;
        }
        break;
    }
    case 0xffff0016: // DPN_MSGID_TERMINATE_SESSION
        *(volatile int*)&m_joined = 0;
        m_result = 0x80158480;
        break;
    case 0xffff000d: // DPN_MSGID_HOST_MIGRATE
        m_race->SetHost(((Player**)message)[2]);
        return 0;
    case 0xffff0005: { // DPN_MSGID_CONNECT_COMPLETE
        HRESULT hr = ((HRESULT*)message)[3];
        m_asyncOperation = 0;
        if (hr >= 0) {
            m_joined = 1;
        }
        m_result = hr;
        break;
    }
    }
    return 0;
}

static const WCHAR kLobbyHostname[] = L"hostname";
static const WCHAR kLobbyPort[] = L"port";
// FUNCTION: RALLYTROPHY 0x484e70
// Each branch has its own size/valueType locals (the host one inside its `if`, which lets VC6 keep the tested
// device address for the call); the rally info is indexed like OnPeerMessage's copy.
// Old history:
// Was: NONMATCHING: built 400 vs orig 417 bytes: VC6 allocates registers differently (message pointer/ebx order, wcscpy arg regs, rally-info copy pipeline); tried temps, entry pointer, store order
// 2026-12-06 (rung 10, ~60 compiles): exact. Plain DAT_004fe7c0[rally].info[k] fixed the rally copy (408/225); the host
// call had been tail-merged with the non-host one (`call [edx+0x40]`): branch-scoped size/valueType locals and
// settings->deviceAddresses[0] read in the test and the call give the original's ecx test/mov eax,ecx and no merge.
// Evidence: ev_095ffe785c74068aa82ae19ebf68dd5d1ceb7e2c287d0ff10ac3637b492a46f9
HRESULT T_56b0b8::OnLobbyMessage(DWORD type, void* message)
{
    switch (type) {
    case 0x8002: { // DPL_MSGID_CONNECT
        LobbyConnectMessage* msg = (LobbyConnectMessage*)message;
        DWORD connection = msg->connection;
        LobbyConnectSettings* settings = msg->settings;
        m_lobbyConnection = connection;
        int host = settings->flags & 1;
        m_host = host;
        HRESULT hr = m_peer->RegisterLobby(connection, m_lobby, 1);
        if (hr < 0) {
            return hr;
        }
        if (!host) {
            DWORD size;
            DWORD valueType;
            IDirectPlay8Address* address = settings->hostAddress;
            if (address) {
                size = 0x104;
                address->GetComponentByName(kLobbyHostname, m_hostName, &size, &valueType);
                size = 4;
                address->GetComponentByName(kLobbyPort, &m_port, &size, &valueType);
                m_lobbied = 1;
                unk18 = 1;
            }
        } else {
            if (settings->deviceAddresses[0]) {
                DWORD size;
                DWORD valueType;
                size = 4;
                settings->deviceAddresses[0]->GetComponentByName(kLobbyPort, &m_port, &size, &valueType);
                m_lobbied = 1;
                unk18 = 1;
            }
        }
        if (settings->playerName) {
            wcscpy(m_playerName, settings->playerName);
        }
        if (settings->session.sessionName) {
            wcscpy(m_sessionName, settings->session.sessionName);
        }
        SessionSettings* data = (SessionSettings*)settings->session.applicationData;
        if (data) {
            int rally = data->rally;
            DAT_00501314 = m_ghostMode = data->ghostMode;
            DAT_00501318 = m_damage = data->damage;
            DAT_00501320 = m_cars = data->cars;
            DAT_00501324 = m_option4 = data->option4;
            m_rally = rally;
            m_rallyInfo[0] = DAT_004fe7c0[rally].info[0];
            m_rallyInfo[1] = DAT_004fe7c0[rally].info[1];
            m_rallyInfo[2] = DAT_004fe7c0[rally].info[2];
            m_rallyInfo[3] = DAT_004fe7c0[rally].info[3];
        }
        break;
    }
    case 0x8003: // DPL_MSGID_DISCONNECT
        m_lobbyConnection = 0;
        break;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x485020
// Was: NONMATCHING: built 939 vs orig 944 bytes: original keeps a zero in ebp (push ebp/cmp ebp) and has two dead zero stores to the settings block; locals layout/ordering of struct inits differs
// 2026-12-04: deviceAddress/hostAddress = 0 after m_lobbied = 0 gives the ebp zero and dead stores; result = SetPeerInfo() directly fixed the size (939 -> 944 exact, 440 -> 260 differing); remaining: ls/ss store order.
// 2026-12-05: exact. hostAddress zeroed before deviceAddress; playerName before hostAddress; maxPlayers/sessionName before ss.rally; deviceAddressCount = 1 before memset(&info) (imm store, not the edi 1); pending arm as `if (hr == PENDING) hr = 0; return hr;` (two-return forms all became sete/dec/and); delete[].
// Evidence: ev_5e1b51e2b6264b98a6ffab61f5ea16e1a79cc405cd1f8495a0388a700751e0c2
HRESULT T_56b0b8::Start()
{
    if (!m_lobbied || !m_providerFound) {
        return 0x80070057; // E_INVALIDARG
    }
    int host = m_host;
    if (host) {
        gcd_init(0x1f7);
    }
    m_rallyInfo[0] = DAT_004fe7c0[m_rally].info[0];
    m_rallyInfo[1] = DAT_004fe7c0[m_rally].info[1];
    m_rallyInfo[2] = DAT_004fe7c0[m_rally].info[2];
    m_rallyInfo[3] = DAT_004fe7c0[m_rally].info[3];
    PlayerInfo info;
    LobbyConnectSettings ls;
    SessionSettings ss;
    IDirectPlay8Address* deviceAddress;
    IDirectPlay8Address* hostAddress;
    memset(&ls, 0, sizeof(ls));
    m_lobbied = 0;
    hostAddress = 0;
    deviceAddress = 0;
    HRESULT hr = CoCreateInstance(DAT_004e2830, 0, 1, DAT_004e2820, (void**)&deviceAddress);
    if (hr < 0) {
        return hr;
    }
    hr = deviceAddress->SetSP(&DAT_00564758);
    if (hr < 0) {
        return hr;
    }
    if (host && m_port) {
        hr = deviceAddress->AddComponent(kLobbyPort, &m_port, 4, 2);
        if (hr < 0) {
            return hr;
        }
    } else {
        hr = CoCreateInstance(DAT_004e2830, 0, 1, DAT_004e2820, (void**)&hostAddress);
        if (hr < 0) {
            return hr;
        }
        hr = hostAddress->SetSP(&DAT_00564758);
        if (hr < 0) {
            return hr;
        }
        hr = hostAddress->AddComponent(kLobbyHostname, m_hostName, (wcslen(m_hostName) + 1) * 2, 1);
        if (hr < 0) {
            return hr;
        }
        if (m_port) {
            hr = hostAddress->AddComponent(kLobbyPort, &m_port, 4, 2);
            if (hr < 0) {
                return hr;
            }
        }
    }
    ls.size = sizeof(ls);
    ls.flags = m_host != 0;
    ls.playerName = m_playerName;
    ls.hostAddress = hostAddress;
    IDirectPlay8Address** devices = new IDirectPlay8Address*[1];
    ls.deviceAddresses = devices;
    devices[0] = deviceAddress;
    ls.session.application = DAT_005012d0;
    ls.session.maxPlayers = 6;
    ls.session.sessionName = m_sessionName;
    ss.rally = m_rally;
    ss.ghostMode = m_ghostMode;
    ss.damage = m_damage;
    ss.cars = m_cars;
    ss.option4 = m_option4;
    ls.session.applicationData = &ss;
    ls.deviceAddressCount = 1;
    memset(&info, 0, sizeof(info));
    ls.session.size = sizeof(SessionDesc);
    ls.session.flags = 4;
    ls.session.applicationDataSize = sizeof(ss);
    info.size = sizeof(info);
    info.infoFlags = 1;
    info.name = m_playerName;
    HRESULT result = m_peer->SetPeerInfo(&info, 0, 0, 0x80000000);
    if (result < 0) {
        return result;
    }
    m_connected = 1;
    if (m_host) {
        ls.session.flags |= 4;
        m_race->m_host = m_host;
        hr = m_peer->Host(&ls.session, ls.deviceAddresses, ls.deviceAddressCount, 0, 0, 0, 0);
        m_result = hr;
        if (hr < 0) {
            return hr;
        }
        m_joined = 1;
    } else {
        hr = m_peer->Connect(&ls.session, ls.hostAddress, *ls.deviceAddresses, 0, 0, &DAT_004e24c4, 4, 0, 0,
                             &m_asyncOperation, 0);
        m_result = hr;
        if (hr < 0) {
            if (hr == 0x15800e) {
                hr = 0;
            }
            return hr;
        }
        result = 0;
    }
    if (hostAddress) {
        hostAddress->Release();
        hostAddress = 0;
    }
    if (deviceAddress) {
        deviceAddress->Release();
        deviceAddress = 0;
    }
    delete[] ls.deviceAddresses;
    return result;
}

// FUNCTION: RALLYTROPHY 0x4853d0
int T_56b0b8::FUN_004853d0()
{
    return m_lobbied;
}

// FUNCTION: RALLYTROPHY 0x4853e0
int T_56b0b8::GetStatus()
{
    int status = -1;
    if (m_result == 0x15800e) {
        return 0;
    }
    if (m_result == 0) {
        status = 1;
    }
    return status;
}

// FUNCTION: RALLYTROPHY 0x485400
void T_56b0b8::FUN_00485400()
{
    if (m_host) {
        SessionDesc desc;
        SessionSettings settings;
        memset(&desc, 0, sizeof(desc));
        desc.size = sizeof(desc);
        desc.flags = 4;
        desc.application = DAT_005012d0;
        desc.maxPlayers = 6;
        desc.sessionName = m_sessionName;
        settings.rally = m_rally;
        settings.ghostMode = DAT_00501314;
        settings.damage = DAT_00501318;
        settings.cars = DAT_00501320;
        settings.option4 = DAT_00501324;
        desc.applicationData = &settings;
        desc.applicationDataSize = sizeof(settings);
        if (m_peer) {
            m_peer->SetApplicationDesc(&desc, 0);
        }
        SettingsMessage message;
        BufferDesc buffer;
        DWORD handle;
        message.type = 2;
        message.unk1 = 0;
        message.settings.rally = m_rally;
        message.settings.ghostMode = DAT_00501314;
        message.settings.damage = DAT_00501318;
        message.settings.cars = DAT_00501320;
        message.settings.option4 = DAT_00501324;
        buffer.size = sizeof(message);
        buffer.data = &message;
        if (m_peer) {
            m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 8);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x485540
void T_56b0b8::SetSessionDesc(DWORD maxPlayers)
{
    if (m_host) {
        SessionDesc desc;
        SessionSettings settings;
        memset(&desc, 0, sizeof(desc));
        desc.size = sizeof(desc);
        desc.flags = 4;
        desc.application = DAT_005012d0;
        desc.maxPlayers = maxPlayers;
        desc.sessionName = m_sessionName;
        settings.rally = m_rally;
        settings.ghostMode = DAT_00501314;
        settings.damage = DAT_00501318;
        settings.cars = DAT_00501320;
        settings.option4 = DAT_00501324;
        desc.applicationData = &settings;
        desc.applicationDataSize = sizeof(settings);
        if (m_peer) {
            m_peer->SetApplicationDesc(&desc, 0);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x485610
void T_56b0b8::FUN_00485610()
{
    if (m_host && GetStatus() == 1 && InterlockedExchange(&unk10, 0)) {
        SettingsMessage message;
        BufferDesc buffer;
        DWORD handle;
        message.type = 2;
        message.unk1 = 0;
        message.settings.rally = m_rally;
        message.settings.ghostMode = DAT_00501314;
        message.settings.damage = DAT_00501318;
        message.settings.cars = DAT_00501320;
        message.settings.option4 = DAT_00501324;
        buffer.size = sizeof(message);
        buffer.data = &message;
        if (m_peer) {
            m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 8);
        }
    }
}

// Module end: the guard-bit initialiser of the STL header statics and its
// atexit registration, which VC6 emits for every file including <string>/<vector>.

// FUNCTION: RALLYTROPHY 0x4856b0
// SYMBOL: _$E23
typedef void Generated_4856b0();

// FUNCTION: RALLYTROPHY 0x4856d0
// SYMBOL: _$E22
typedef void Generated_4856d0();
