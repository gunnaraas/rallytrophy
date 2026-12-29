// NetSession (0x4843e0-0x4856ef): the DirectPlay 8 session of a network game.
#include "race.h"
#include "gamespy.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "dplay8.h"
#include "debug_log.h"

const char* DXErrorString(HRESULT hr);  // 0x49e390 in the 1.00 build

// DPN_PLAYER_INFO.
struct PlayerInfo {
    DWORD size;
    DWORD infoFlags;
    WCHAR* name;
    void* data;
    DWORD dataSize;
    DWORD playerFlags;
};

// Session settings, the application data of the session description (0x14 bytes).
struct SessionSettings {
    int rally;
    int ghostMode;
    int damage;
    int cars;
    int kickoutTime;
};

// Message type 2: the host's session settings (0x16 bytes, packed).
#pragma pack(push, 1)
struct SettingsMessage {
    BYTE type;
    BYTE sub;
    SessionSettings settings;
};
#pragma pack(pop)

// DPN_APPLICATION_DESC (0x48 bytes).
struct SessionDesc {
    DWORD size;
    DWORD flags;
    GUID instance;
    GUID application;
    DWORD maxPlayers;
    DWORD currentPlayers;
    WCHAR* sessionName;
    WCHAR* password;
    void* reserved;
    DWORD reservedSize;
    void* applicationData;
    DWORD applicationDataSize;
};

// DPL_CONNECTION_SETTINGS.
struct LobbyConnectSettings {
    DWORD size;
    DWORD flags; // 1: host
    SessionDesc session;
    IDirectPlay8Address* hostAddress;
    IDirectPlay8Address** deviceAddresses;
    DWORD deviceAddressCount;
    WCHAR* playerName;
};

// DPL_MESSAGE_CONNECT: a lobby launched the game.
struct LobbyConnectMessage {
    DWORD size;
    DWORD connection;
    LobbyConnectSettings* settings;
};

// DPN_SERVICE_PROVIDER_INFO (0x20 bytes).
struct ServiceProviderInfo {
    DWORD flags;
    GUID guid;
    WCHAR* name;
    void* reserved;
    DWORD reserved2;
};

// DPN_CAPS.
struct PeerCaps {
    DWORD size;
    DWORD flags;
    DWORD connectTimeout;
    DWORD connectRetries;
    DWORD timeoutUntilKeepAlive;
};

// DPN_SP_CAPS.
struct ProviderCaps {
    DWORD size;
    DWORD flags;
    DWORD threads;
    DWORD defaultEnumCount;
    DWORD defaultEnumRetryInterval;
    DWORD defaultEnumTimeout;
    DWORD maxEnumPayloadSize;
    DWORD buffersPerThread;
    DWORD systemBufferSize;
};

// One entry of the rally table at 0x4fe7c0 (0x14 bytes, 54 entries). info: rally 1..5, first stage, 1 = arcade, and the
// kind (0 championship, 1 rally, 2 single stage).
struct RallyEntry {
    const char* name;
    DWORD info[4]; // copied to NetSession::m_rallyInfo
};

extern NetSession* g_callbackSession;  // the networking object [0x565368]
extern const DWORD g_connectVersion; // 0x10002: connect data (checked by the host's INDICATE_CONNECT) [0x4e24c4]
extern char g_connectArgument[]; // "+connect" argument scratch buffer [0x564f68]
extern GUID g_serviceProvider;       // the chosen service provider [0x564758]
extern RallyEntry g_rallyTable[54];  // 0x4fe7c0

// The definitions without initialiser are in the original's order: with a precompiled header the compiler
// lays them out from the last to the first.
NetSession* g_callbackSession;  // 0x565368
char g_connectArgument[1024];  // 0x564f68: "+connect" argument scratch buffer
char g_unusedNetText[2048];  // 0x564768: nothing reads or writes it
GUID g_serviceProvider;  // 0x564758
// Nothing reads these four (the names are ours).
wchar_t g_unusedGameTitle[] = L"Rally Trophy";  // 0x4fe6e0
wchar_t g_unusedCopyright[] = L"Rally Trophy (c) 2001 Bugbear Entertainment Ltd.";  // 0x4fe6fc
wchar_t g_unusedExecutable0[] = L"RallyTrophy.exe";  // 0x4fe760
wchar_t g_unusedExecutable1[] = L"RallyTrophy.exe";  // 0x4fe780

const char* g_commandNames[8] = {   // 0x4fe7a0
    "+connect",
    "+name",
    "+host",
    "+hostname",
    "+game",
    "+ghostmode",
    "+damage",
    "+cars",
};
RallyEntry g_rallyTable[54] = {   // 0x4fe7c0
    { "Rally Championship", { 1, 1, 0, 0 } },
    { "Arcade Championship", { 1, 1, 1, 0 } },
    { "Rally Russia", { 1, 1, 0, 1 } },
    { "Rally Kenya", { 2, 1, 0, 1 } },
    { "Rally Finland", { 3, 1, 0, 1 } },
    { "Rally Sweden", { 4, 1, 0, 1 } },
    { "Rally Switzerland", { 5, 1, 0, 1 } },
    { "Arcade Russia", { 1, 1, 1, 1 } },
    { "Arcade Kenya", { 2, 1, 1, 1 } },
    { "Arcade Finland", { 3, 1, 1, 1 } },
    { "Arcade Sweden", { 4, 1, 1, 1 } },
    { "Arcade Switzerland", { 5, 1, 1, 1 } },
    { "Russia Stage 1", { 1, 1, 0, 2 } },
    { "Russia Stage 2", { 1, 2, 0, 2 } },
    { "Russia Stage 3", { 1, 3, 0, 2 } },
    { "Russia Stage 4", { 1, 4, 0, 2 } },
    { "Russia Stage 5", { 1, 5, 0, 2 } },
    { "Russia Stage 6", { 1, 6, 0, 2 } },
    { "Russia Stage 7", { 1, 7, 0, 2 } },
    { "Russia Stage 8", { 1, 8, 0, 2 } },
    { "Russia Arcade 1", { 1, 1, 1, 2 } },
    { "Russia Arcade 2", { 1, 2, 1, 2 } },
    { "Kenya Stage 1", { 2, 1, 0, 2 } },
    { "Kenya Stage 2", { 2, 2, 0, 2 } },
    { "Kenya Stage 3", { 2, 3, 0, 2 } },
    { "Kenya Stage 4", { 2, 4, 0, 2 } },
    { "Kenya Stage 5", { 2, 5, 0, 2 } },
    { "Kenya Stage 6", { 2, 6, 0, 2 } },
    { "Kenya Arcade 1", { 2, 1, 1, 2 } },
    { "Kenya Arcade 2", { 2, 2, 1, 2 } },
    { "Finland Stage 1", { 3, 1, 0, 2 } },
    { "Finland Stage 2", { 3, 2, 0, 2 } },
    { "Finland Stage 3", { 3, 3, 0, 2 } },
    { "Finland Stage 4", { 3, 4, 0, 2 } },
    { "Finland Stage 5", { 3, 5, 0, 2 } },
    { "Finland Stage 6", { 3, 6, 0, 2 } },
    { "Finland Arcade 1", { 3, 1, 1, 2 } },
    { "Finland Arcade 2", { 3, 2, 1, 2 } },
    { "Sweden Stage 1", { 4, 1, 0, 2 } },
    { "Sweden Stage 2", { 4, 2, 0, 2 } },
    { "Sweden Stage 3", { 4, 3, 0, 2 } },
    { "Sweden Stage 4", { 4, 4, 0, 2 } },
    { "Sweden Stage 5", { 4, 5, 0, 2 } },
    { "Sweden Stage 6", { 4, 6, 0, 2 } },
    { "Sweden Arcade 1", { 4, 1, 1, 2 } },
    { "Sweden Arcade 2", { 4, 2, 1, 2 } },
    { "Switzerland Stage 1", { 5, 1, 0, 2 } },
    { "Switzerland Stage 2", { 5, 2, 0, 2 } },
    { "Switzerland Stage 3", { 5, 3, 0, 2 } },
    { "Switzerland Stage 4", { 5, 4, 0, 2 } },
    { "Switzerland Stage 5", { 5, 5, 0, 2 } },
    { "Switzerland Stage 6", { 5, 6, 0, 2 } },
    { "Switzerland Arcade 1", { 5, 1, 1, 2 } },
    { "Switzerland Arcade 2", { 5, 2, 1, 2 } },
};

// FUNCTION: RALLYTROPHY 0x4843e0
// The store to the volatile m_joined pins the scheduling boundary before the first string copy.
// Assembly: ev_e7edf0c1386c788396302f812d79cb68be449215a9f3002adddd2dfbabb39df6
// Pseudocode: ev_1afaf7da59c895b3f9bed067f57010ad1a993c52ce4efac8acc63aa16cd3d8f5
NetSession::NetSession()
{
    m_peer = 0;
    m_lobby = 0;
    m_lobbyConnection = 0;
    m_asyncOperation = 0;
    m_race = 0;
    m_host = 0;
    m_networkStart = 0;
    unk18 = 0;
    m_joined = 0;
    m_connected = 0;
    m_providerFound = 0;
    m_port = 0;
    m_hostName[0] = 0;
    wcscpy(m_playerName, L"Default player");
    wcscpy(m_sessionName, L"Default Session");
    m_ghostMode = g_options.ghostMode;
    m_rally = 0;
    m_damage = g_options.damageEffects;
    m_cars = g_options.availableCars;
    m_kickoutTime = g_options.kickoutTime;
    settingsChanged = 0;
    m_asyncOperation = 0;
    m_result = 0x80158480;
    g_callbackSession = this;
    Initialize();
    ParseCommandLine();
}

// FUNCTION: RALLYTROPHY 0x4844a0
NetSession::~NetSession()
{
    Release();
    g_callbackSession = 0;
}

// FUNCTION: RALLYTROPHY 0x4844b0
// Creates the peer and lobby objects and selects the TCP/IP provider.
HRESULT NetSession::Initialize()
{
    m_lobbyConnection = 0;
    HRESULT hr = CoCreateInstance(CLSID_DirectPlay8Peer, 0, 1, IID_IDirectPlay8Peer, (void**)&m_peer);
    if (hr < 0) {
        return hr;
    }
    hr = CoCreateInstance(CLSID_DirectPlay8LobbiedApplication, 0, 1, IID_IDirectPlay8LobbiedApplication, (void**)&m_lobby);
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
        if (memcmp(&info->guid, &CLSID_DP8SP_TCPIP, sizeof(GUID)) == 0) {
            g_serviceProvider = info->guid;
            m_providerFound = 1;
            break;
        }
    }
    operator delete(providers);
    ProviderCaps providerCaps;
    providerCaps.size = sizeof(providerCaps);
    peer->GetSPCaps(&g_serviceProvider, &providerCaps, 0);
    DEBUG_LOG("num threads: %i", providerCaps.threads);
    DEBUG_LOG("sysbuf size: %i", providerCaps.systemBufferSize);
    providerCaps.systemBufferSize = 0;
    hr = peer->SetSPCaps(&g_serviceProvider, &providerCaps, 0);
    DEBUG_LOG("setcaps: %s", DXErrorString(hr));
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484680
// Reads the network options from the command line. "+connect" or "+host"
// marks the game as launched for a network session.
void NetSession::ParseCommandLine()
{
    int connect = 0;
    int host = 0;
    for (int i = 0; i < g_commandLine->GetCount(); i++) {
        int command = FindCommand(g_commandLine->GetArg(i));
        int hasArg = 0;
        if (i + 1 < g_commandLine->GetCount()) {
            if (FindCommand(g_commandLine->GetArg(i + 1)) == 8) {
                hasArg = 1;
            }
        }
        switch (command) {
        case 0:
            if (hasArg) {
                const char* address = g_commandLine->GetArg(i + 1);
                int length = strlen(address);
                memcpy(g_connectArgument, address, length + 1);
                char* port = 0;
                for (int j = 0; j < length; j++) {
                    if (g_connectArgument[j] == ':') {
                        g_connectArgument[j] = 0;
                        if (j + 1 < length) {
                            port = &g_connectArgument[j + 1];
                        }
                        break;
                    }
                }
                CopyAnsiToWide(m_hostName, g_connectArgument, -1);
                if (port) {
                    m_port = atoi(port);
                }
                if (!m_port) {
                    m_port = 0x7274;
                }
                DEBUG_LOG("connecting to: %s  (%i)", g_connectArgument, m_port);
                i++;
                connect = 1;
            }
            break;
        case 1:
            if (hasArg) {
                CopyAnsiToWide(m_playerName, g_commandLine->GetArg(i + 1), -1);
                i++;
            }
            break;
        case 2:
            m_host = 1;
            host = 1;
            if (hasArg) {
                m_port = atoi(g_commandLine->GetArg(i + 1));
                i++;
            }
            if (!m_port) {
                m_port = 0x7274;
            }
            DEBUG_LOG("host at: %i", m_port);
            break;
        case 3:
            if (hasArg) {
                CopyAnsiToWide(m_sessionName, g_commandLine->GetArg(i + 1), -1);
                i++;
            }
            break;
        case 4:
            if (hasArg) {
                const char* name = g_commandLine->GetArg(i + 1);
                for (int rally = 0; rally < 54; rally++) {
                    if (stricmp(g_rallyTable[rally].name, name) == 0) {
                        m_rally = rally;
                        break;
                    }
                }
                i++;
            }
            break;
        case 5:
            if (hasArg) {
                if (stricmp(g_commandLine->GetArg(i + 1), "1") == 0) {
                    g_options.ghostMode = m_ghostMode = 1;
                } else {
                    g_options.ghostMode = m_ghostMode = 0;
                }
                i++;
            }
            break;
        case 6:
            if (hasArg) {
                if (stricmp(g_commandLine->GetArg(i + 1), "0") == 0) {
                    g_options.damageEffects = m_damage = 0;
                } else {
                    g_options.damageEffects = m_damage = 1;
                }
                i++;
            }
            break;
        case 7:
            if (hasArg) {
                const char* cars = g_commandLine->GetArg(i + 1);
                if (stricmp(cars, "novice") == 0) {
                    g_options.availableCars = m_cars = 0;
                } else if (stricmp(cars, "intermediate") == 0) {
                    g_options.availableCars = m_cars = 1;
                } else if (stricmp(cars, "expert") == 0) {
                    g_options.availableCars = m_cars = 2;
                } else if (stricmp(cars, "all") == 0) {
                    g_options.availableCars = m_cars = 3;
                }
                i++;
            }
            break;
        }
    }
    if (host || connect) {
        m_networkStart = 1;
    }
}

// FUNCTION: RALLYTROPHY 0x484a90
// Index of a command name in the table (case-insensitive), 8 if unknown.
int NetSession::FindCommand(const char* name)
{
    int i;
    if (name) {
        DEBUG_LOG(name);
    }
    for (i = 0; i < 8; i++) {
        if (stricmp(g_commandNames[i], name) == 0) {
            break;
        }
    }
    return i;
}

// FUNCTION: RALLYTROPHY 0x484ac0
// Leaves the current session (ending it when hosting) and releases DirectPlay.
void NetSession::Close()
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
HRESULT NetSession::Release()
{
    g_callbackSession = 0;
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
HRESULT __stdcall NetSession::PeerCallback(void* context, DWORD type, void* message)
{
    if (g_callbackSession) {
        g_callbackSession->OnPeerMessage(type, message);
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484b90
HRESULT __stdcall NetSession::LobbyCallback(void* context, DWORD type, void* message)
{
    if (g_callbackSession) {
        return g_callbackSession->OnLobbyMessage(type, message);
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484bc0
// The volatile m_joined store keeps the target's TERMINATE_SESSION store order,
// including the saved-EDI pop between the joined and result writes.
HRESULT NetSession::OnPeerMessage(DWORD type, void* message)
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
        InterlockedExchange(&settingsChanged, 1);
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
                g_options.ghostMode = m_ghostMode = data->settings.ghostMode;
                g_options.damageEffects = m_damage = data->settings.damage;
                g_options.availableCars = m_cars = data->settings.cars;
                g_options.kickoutTime = m_kickoutTime = data->settings.kickoutTime;
                m_rally = rally;
                m_rallyInfo[0] = g_rallyTable[rally].info[0];
                m_rallyInfo[1] = g_rallyTable[rally].info[1];
                m_rallyInfo[2] = g_rallyTable[rally].info[2];
                m_rallyInfo[3] = g_rallyTable[rally].info[3];
                return 0;
            }
            m_race->OnReceive((Player*)msg[2], (const BYTE*)data, size);
            return 0;
        }
        break;
    }
    case 0xffff0016: // DPN_MSGID_TERMINATE_SESSION
        m_joined = 0;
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
        } else {
            DEBUG_LOG("Connect failed");
        }
        m_result = hr;
        break;
    }
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x484e70
// Each branch has its own size/valueType locals (the host one inside its `if`); read settings->deviceAddresses[0] in
// the test and the call. The rally info is indexed as plain g_rallyTable[rally].info[k], like OnPeerMessage's copy.
// History: analysis/history/net_session.md
HRESULT NetSession::OnLobbyMessage(DWORD type, void* message)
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
                address->GetComponentByName(L"hostname", m_hostName, &size, &valueType);
                size = 4;
                address->GetComponentByName(L"port", &m_port, &size, &valueType);
                m_networkStart = 1;
                unk18 = 1;
            }
        } else {
            if (settings->deviceAddresses[0]) {
                DWORD size;
                DWORD valueType;
                size = 4;
                settings->deviceAddresses[0]->GetComponentByName(L"port", &m_port, &size, &valueType);
                m_networkStart = 1;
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
            g_options.ghostMode = m_ghostMode = data->ghostMode;
            g_options.damageEffects = m_damage = data->damage;
            g_options.availableCars = m_cars = data->cars;
            g_options.kickoutTime = m_kickoutTime = data->kickoutTime;
            m_rally = rally;
            m_rallyInfo[0] = g_rallyTable[rally].info[0];
            m_rallyInfo[1] = g_rallyTable[rally].info[1];
            m_rallyInfo[2] = g_rallyTable[rally].info[2];
            m_rallyInfo[3] = g_rallyTable[rally].info[3];
        }
        break;
    }
    case 0x8003: // DPL_MSGID_DISCONNECT
        m_lobbyConnection = 0;
        break;
    }
    return 0;
}

// Hosts or joins the session that the command line or the lobby gave. Returns a failure code below 0. A join that is still under
// way returns 0 through the last lines: 0x15800e (pending) is not negative, so the test for it in the hr < 0 branch never applies.
// FUNCTION: RALLYTROPHY 0x485020
// Store order: hostAddress, deviceAddress; playerName before hostAddress; maxPlayers/sessionName before ss.rally.
// deviceAddressCount = 1 before memset(&info); pending arm is `if (hr == PENDING) hr = 0; return hr;`; delete[].
// History: analysis/history/net_session.md
HRESULT NetSession::Start()
{
    if (!m_networkStart || !m_providerFound) {
        return 0x80070057; // E_INVALIDARG
    }
    int host = m_host;
    if (host) {
        gcd_init(0x1f7);
    }
    m_rallyInfo[0] = g_rallyTable[m_rally].info[0];
    m_rallyInfo[1] = g_rallyTable[m_rally].info[1];
    m_rallyInfo[2] = g_rallyTable[m_rally].info[2];
    m_rallyInfo[3] = g_rallyTable[m_rally].info[3];
    DEBUG_LOG("Connecting");
    PlayerInfo info;
    LobbyConnectSettings ls;
    SessionSettings ss;
    IDirectPlay8Address* deviceAddress;
    IDirectPlay8Address* hostAddress;
    memset(&ls, 0, sizeof(ls));
    m_networkStart = 0;
    hostAddress = 0;
    deviceAddress = 0;
    HRESULT hr = CoCreateInstance(CLSID_DirectPlay8Address, 0, 1, IID_IDirectPlay8Address, (void**)&deviceAddress);
    if (hr < 0) {
        DEBUG_LOG("Failed to create device address: %s", DXErrorString(hr));
        return hr;
    }
    hr = deviceAddress->SetSP(&g_serviceProvider);
    if (hr < 0) {
        DEBUG_LOG("Failed to set service provider: %s", DXErrorString(hr));
        return hr;
    }
    if (host && m_port) {
        DEBUG_LOG("create host port");
        hr = deviceAddress->AddComponent(L"port", &m_port, 4, 2);
        if (hr < 0) {
            DEBUG_LOG("Failed to set port: %s", DXErrorString(hr));
            return hr;
        }
    } else {
        DEBUG_LOG("create host address");
        hr = CoCreateInstance(CLSID_DirectPlay8Address, 0, 1, IID_IDirectPlay8Address, (void**)&hostAddress);
        if (hr < 0) {
            DEBUG_LOG("Failed to create host address: %s", DXErrorString(hr));
            return hr;
        }
        hr = hostAddress->SetSP(&g_serviceProvider);
        if (hr < 0) {
            DEBUG_LOG("Failed to set service provider: %s", DXErrorString(hr));
            return hr;
        }
        hr = hostAddress->AddComponent(L"hostname", m_hostName, (wcslen(m_hostName) + 1) * 2, 1);
        if (hr < 0) {
            DEBUG_LOG("Failed to set ip address: %s", DXErrorString(hr));
            return hr;
        }
        if (m_port) {
            hr = hostAddress->AddComponent(L"port", &m_port, 4, 2);
            if (hr < 0) {
                DEBUG_LOG("Failed to set port: %s", DXErrorString(hr));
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
    ls.session.application = g_applicationGuid;
    ls.session.maxPlayers = 6;
    ls.session.sessionName = m_sessionName;
    ss.rally = m_rally;
    ss.ghostMode = m_ghostMode;
    ss.damage = m_damage;
    ss.cars = m_cars;
    ss.kickoutTime = m_kickoutTime;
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
        DEBUG_LOG("Hosting...");
        ls.session.flags |= 4;
        m_race->m_host = m_host;
        hr = m_peer->Host(&ls.session, ls.deviceAddresses, ls.deviceAddressCount, 0, 0, 0, 0);
        m_result = hr;
        if (hr < 0) {
            DEBUG_LOG("failed");
            return hr;
        }
        DEBUG_LOG("hosting ok");
        m_joined = 1;
    } else {
        DEBUG_LOG("Connecting host...");
        hr = m_peer->Connect(&ls.session, ls.hostAddress, *ls.deviceAddresses, 0, 0, &g_connectVersion, 4, 0, 0,
                             &m_asyncOperation, 0);
        DEBUG_LOG("connect hr: %s", DXErrorString(hr));
        m_result = hr;
        if (hr < 0) {
            switch (hr) {
            case 0x80158320: DEBUG_LOG("invalid device address"); break;
            case 0x80158300: DEBUG_LOG("invalid application"); break;
            case 0x80158260: DEBUG_LOG("host rejected connection"); break;
            case 0x80158340: DEBUG_LOG("invalid flags"); break;
            case 0x80158380: DEBUG_LOG("invalid instance"); break;
            case 0x80158370: DEBUG_LOG("invalid host address"); break;
            case 0x80158390: DEBUG_LOG("invalid interface"); break;
            case 0x80158480: DEBUG_LOG("no connection"); break;
            case 0x80158410: DEBUG_LOG("invalid password"); break;
            case 0x80158530: DEBUG_LOG("not host"); break;
            case 0x80158610: DEBUG_LOG("session full"); break;
            case 0x15800e: DEBUG_LOG("pending..."); break;
            default:
                DEBUG_LOG(DXErrorString(hr));
                DEBUG_LOG("unknown error code %x", hr);
                DEBUG_LOG("nothost %x", 0x80158530);
                DEBUG_LOG("invalid flags %x", 0x80158340);
            }
            if (hr == 0x15800e) {
                DEBUG_LOG("Pending");
                hr = 0;
            }
            return hr;
        }
        if (hr == 0x15800e) {
            DEBUG_LOG("Pending");
        }
        result = 0;
    }
    DEBUG_LOG("Connection OK.");
    if (hostAddress) {
        hostAddress->Release();
        hostAddress = 0;
    }
    if (deviceAddress) {
        deviceAddress->Release();
        deviceAddress = 0;
    }
    delete[] ls.deviceAddresses;
    DEBUG_LOG("ConnectResult: %s", DXErrorString(result));
    return result;
}

// FUNCTION: RALLYTROPHY 0x4853d0
int NetSession::IsNetworkStart()
{
    return m_networkStart;
}

// 1 connected, 0 still connecting (0x15800e, pending), -1 failed or no session.
// FUNCTION: RALLYTROPHY 0x4853e0
int NetSession::GetStatus()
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
void NetSession::HostSendSettings()
{
    if (m_host) {
        DEBUG_LOG("update session settings");
        SessionDesc desc;
        SessionSettings settings;
        memset(&desc, 0, sizeof(desc));
        desc.size = sizeof(desc);
        desc.flags = 4;
        desc.application = g_applicationGuid;
        desc.maxPlayers = 6;
        desc.sessionName = m_sessionName;
        settings.rally = m_rally;
        settings.ghostMode = g_options.ghostMode;
        settings.damage = g_options.damageEffects;
        settings.cars = g_options.availableCars;
        settings.kickoutTime = g_options.kickoutTime;
        desc.applicationData = &settings;
        desc.applicationDataSize = sizeof(settings);
        if (m_peer) {
            HRESULT hr = m_peer->SetApplicationDesc(&desc, 0);
            DEBUG_LOG("hr: %s", DXErrorString(hr));
        }
        SettingsMessage message;
        BufferDesc buffer;
        DWORD handle;
        message.type = 2;
        message.sub = 0;
        message.settings.rally = m_rally;
        message.settings.ghostMode = g_options.ghostMode;
        message.settings.damage = g_options.damageEffects;
        message.settings.cars = g_options.availableCars;
        message.settings.kickoutTime = g_options.kickoutTime;
        buffer.size = sizeof(message);
        buffer.data = &message;
        if (m_peer) {
            m_peer->SendTo(0, &buffer, 1, 0, 0, &handle, 8);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x485540
void NetSession::SetSessionDesc(DWORD maxPlayers)
{
    if (m_host) {
        SessionDesc desc;
        SessionSettings settings;
        memset(&desc, 0, sizeof(desc));
        desc.size = sizeof(desc);
        desc.flags = 4;
        desc.application = g_applicationGuid;
        desc.maxPlayers = maxPlayers;
        desc.sessionName = m_sessionName;
        settings.rally = m_rally;
        settings.ghostMode = g_options.ghostMode;
        settings.damage = g_options.damageEffects;
        settings.cars = g_options.availableCars;
        settings.kickoutTime = g_options.kickoutTime;
        desc.applicationData = &settings;
        desc.applicationDataSize = sizeof(settings);
        if (m_peer) {
            m_peer->SetApplicationDesc(&desc, 0);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x485610
void NetSession::ResendSettings()
{
    if (m_host && GetStatus() == 1 && InterlockedExchange(&settingsChanged, 0)) {
        SettingsMessage message;
        BufferDesc buffer;
        DWORD handle;
        message.type = 2;
        message.sub = 0;
        message.settings.rally = m_rally;
        message.settings.ghostMode = g_options.ghostMode;
        message.settings.damage = g_options.damageEffects;
        message.settings.cars = g_options.availableCars;
        message.settings.kickoutTime = g_options.kickoutTime;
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

// FUNCTION: RALLYTROPHY 0x4856d0
// SYMBOL: _$E22

// Empty or one-line members the linker folded with an identical function of another class.
void NetSession::EmptyStub() {}

extern const DWORD g_connectVersion = 0x10002;  // 0x4e24c4
// The GUIDs of dplay8.h are in src/dxguid.cpp.
