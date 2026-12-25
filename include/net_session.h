/* Networking T_56b0b8 (0x4843e0-0x4856ef): DirectPlay 8 peer sessions and
 * lobby launches. Only src/net_session.cpp includes this, before
 * rallytrophy.h; other files use the opaque declaration there (see the
 * controller module for why). */
// Formerly include/unk_4843e0.h.
// 2026-12-15 (iteration 244): rallytrophy.h's opaque NetSession is retired (a forward declaration there now): this is the one definition, and
// it may be included before or after rallytrophy.h.
#ifndef NET_SESSION_H
#define NET_SESSION_H

#include <windows.h>

struct IDirectPlay8Peer;
struct IDirectPlay8LobbiedApplication;

class NetRace; // the network race mode (include/race.h)

// 2026-12-15 (iteration 196): renamed from T_56b0b8: the DirectPlay 8 peer/lobby session (host or join, session description, settings message, +connect/+host command line).
class NetSession { // 0x4a0 bytes
public:
    NetSession();  // 0x4843e0
    ~NetSession(); // 0x4844a0

    static HRESULT __stdcall PeerCallback(void* context, DWORD type, void* message);  // 0x484b70
    static HRESULT __stdcall LobbyCallback(void* context, DWORD type, void* message); // 0x484b90
    HRESULT OnPeerMessage(DWORD type, void* message);  // 0x484bc0
    HRESULT OnLobbyMessage(DWORD type, void* message); // 0x484e70

    HRESULT Initialize();          // 0x4844b0: create DirectPlay objects, pick the TCP/IP provider
    void ParseCommandLine();       // 0x484680: +connect +name +host +hostname +game +ghostmode +damage +cars
    static int FindCommand(const char* name); // 0x484a90: index in the 8-entry command table, 8 if none
    void Close();                  // 0x484ac0
    HRESULT Release();             // 0x484b20
    int IsLobbied();            // 0x4853d0: launched from a lobby (skip the front end)
    int GetStatus();               // 0x4853e0: 1 ok, 0 0x15800e, -1 otherwise
    HRESULT Start();               // 0x485020: host or join the session given on the command line or by the lobby
    void HostSendSettings();           // 0x485400: host: publish the session description, send the settings
    void SetSessionDesc(DWORD maxPlayers); // 0x485540
    void ResendSettings();           // 0x485610: host: resend the settings when flagged
    void EmptyStub();           // 0x48e660 (another module)
    IDirectPlay8Peer* GetPeer() const { return m_peer; }
    // 2026-12-24 (iteration 344): inferred from LobbyScreen::Draw, which reads the settings through accessors (names ours).
    int IsJoined() const { return m_joined; }
    int GetGhostMode() const { return m_ghostMode; }
    int GetDamage() const { return m_damage; }
    int GetCars() const { return m_cars; }
    int GetKickoutTime() const { return m_kickoutTime; }
    int GetRallyInfo(int index) const { return m_rallyInfo[index]; }

    IDirectPlay8Peer* m_peer;                  // 0x000
    IDirectPlay8LobbiedApplication* m_lobby;   // 0x004
    DWORD m_lobbyConnection;                   // 0x008
    DWORD m_asyncOperation;                    // 0x00c
    LONG settingsChanged;                      // 0x010: set when the session settings must be resent
    int m_lobbied;                             // 0x014
    // 2026-12-25 (iteration 355): set to 1 with m_lobbied when the lobby gives an address; nothing reads it.
    int unk18;                                 // 0x018
    int m_providerFound;                       // 0x01c
    int m_connected;                           // 0x020
    NetRace* m_race;                           // 0x024: the race receiving player events
    volatile int m_joined;                     // 0x028: connect completed, cleared on terminate (DirectPlay thread)
    HRESULT m_result;                          // 0x02c
    WCHAR m_hostName[0x100];                   // 0x030: "connect host[:port]" / lobby hostname
    int m_port;                                // 0x230: 0x7274 by default
    int m_host;                                // 0x234: hosting rather than joining
    WCHAR m_playerName[30];                    // 0x238
    WCHAR m_sessionName[0x104];                // 0x274
    int m_rally;                               // 0x47c: index into the rally table at 0x4fe7c0
    int m_ghostMode;                           // 0x480: mirrors DAT_00501314 (+ghostmode 1)
    int m_damage;                              // 0x484: mirrors DAT_00501318 (+damage 0 turns it off)
    int m_cars;                                // 0x488: mirrors DAT_00501320 (novice, intermediate, expert, all)
    int m_kickoutTime;                         // 0x48c: mirrors DAT_00501324
    DWORD m_rallyInfo[4];                      // 0x490: copied from the rally table entry
};

extern const GUID IID_IDirectPlay8LobbiedApplication; // IID_IDirectPlay8LobbiedApplication [0x4e27d0]
extern const GUID CLSID_DirectPlay8LobbiedApplication; // CLSID_DirectPlay8LobbiedApplication [0x4e27e0]
extern const GUID CLSID_DP8SP_TCPIP; // CLSID_DP8SP_TCPIP [0x4e27f0]
extern const GUID IID_IDirectPlay8Address; // IID_IDirectPlay8Address [0x4e2820]
extern const GUID CLSID_DirectPlay8Address; // CLSID_DirectPlay8Address [0x4e2830]
extern const GUID IID_IDirectPlay8Peer; // IID_IDirectPlay8Peer [0x4e2800]
extern const GUID CLSID_DirectPlay8Peer; // CLSID_DirectPlay8Peer [0x4e2810]

// DPN_BUFFER_DESC.
struct BufferDesc {
    DWORD size;
    void* data;
};

extern GUID g_applicationGuid; // the game's application GUID [0x5012d0]

#endif
