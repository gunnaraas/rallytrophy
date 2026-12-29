/* ReplayMenu (0x44b930-0x44d25f): the replay-list screen embedded in the Game object at +0x29e4. Map:
 * analysis/range-44b930.md section 1. Include after race.h, rallytrophy.h and menu_screen.h (MenuScreen,
 * MenuLabel, UIRect, Game). */
#ifndef REPLAY_MENU_H
#define REPLAY_MENU_H
#include "replay_files.h"

#include "hud_pair.h"

// The replay screen (0x3e8 bytes; vtable 0x4e19c4).
class ReplayMenu : public MenuScreen {
public:
    ReplayMenu();                      // 0x44b930
    virtual ~ReplayMenu();             // 0x44b9c0 (deleting form 0x44b9a0)
    virtual void Setup(Game* game); // 0x44ba30
    virtual void Release();            // 0x43ff80 (folded with the other screens' copies)
    virtual void Draw(int skipPresent); // 0x44cfb0: Draw
    int Run(Game* game);           // 0x44bc00
    int Frame();                       // 0x44bc30: blocking screen loop
    void BuildRects();                 // 0x44c320
    void DrawReplayDetails(int k);     // 0x44c580
    void RefreshRecords();             // 0x44cf80

    MenuLabel labels[2];               // 0x20: title (text 0x19f), back (text 0x18)
    ReplayRecord records[8];           // 0x68: stride 0x70
};

#endif
