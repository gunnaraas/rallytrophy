/* LobbyScreen (0x43a390-0x43c58f): a menu screen embedded in the Game object at +0x1378 (at most 0x154 bytes), vtable
 * 0x4e1764. Map: analysis/range-439080.md section 3. Include after race.h, rallytrophy.h, menu_screen.h and
 * menu_manager.h (MenuScreen, Game). The network lobby screen (player list, session description, ready state). */
#ifndef LOBBY_SCREEN_H
#define LOBBY_SCREEN_H

#include "hud_pair.h"


// One lobby row (0x30 bytes, six of them), filled from the NetRace player vector by Draw.
struct LobbyEntry {
    char name[0x20];                   // 0x00: Player::name
    int nationality;                   // 0x20: Player::nationality (the flag)
    int state;                         // 0x24: Player::state
    int carModel;                      // 0x28: Player::carModel, copied when state == 2
    int ping;                          // 0x2c: NetRace latency
};

class LobbyScreen : public MenuScreen {
public:
    LobbyScreen();                      // 0x43a3c0
    virtual ~LobbyScreen();             // 0x43a440 (deleting form 0x43a420)
    virtual void Setup(Game* game); // 0x43a490
    virtual void Release();            // 0x43a640
    virtual void Draw(int noPresent); // 0x43b1d0: Draw (Present unless the argument is 1)
    int Open(Game* game, NetRace* net); // 0x43a6b0
    int Frame();                       // 0x43a6e0
    void DrawBoxes();                  // 0x43ad80: draws the two boxes
    void BuildRects();                 // 0x43afa0: builds the hit rectangles

    NetRace* net;                      // 0x20
    Sprite* networkBox1;               // 0x24
    Sprite* networkBox2;               // 0x28
    int readySent;                     // 0x2c: set once a start/ready message was sent
    LobbyEntry entries[6];             // 0x30
    int count;                         // 0x150: valid entries (player count)
};

#endif
