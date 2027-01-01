// SlotMenu: the list of eight save slots, a screen embedded in the Game object at +0x2008. Include after race.h,
// rallytrophy.h and menu_screen.h (MenuScreen, MenuLabel, UIRect, Game).
#ifndef SLOT_MENU_H
#define SLOT_MENU_H

// One slot record (0x6c bytes) filled by SaveGame::GetSlotInfo (0x44e6a0).
struct SlotRecord {
    char name[0x20];                   // 0x00: slot name (edited text is copied here)
    int playerCount;                   // 0x20: number of local players, 0 = slot unused; with 1 the details also show
                                       // name, place and rank
    int rally;                         // 0x24: text index (+0xb4) / game table index
    int stage;                         // 0x28
    int difficulty;                    // 0x2c
    SYSTEMTIME when;                   // 0x30: date and time shown in the last row
    int place;                         // 0x40
    int rank;                          // 0x44
    char playerName[0x20];             // 0x48: pre-built value text (the first player's name in a slot file header)
    int remaining;                     // 0x68: number of players that are not local (SaveGame::FillHeader)
    // The accessors must stay for the match of the DrawSlotDetails functions.
    int GetRally() const { return rally; }
    int GetStage() const { return stage; }
    int GetPlace() const { return place; }
    int GetRank() const { return rank; }
};


#include "hud_pair.h"

// The slot screen (0x4f4 bytes; vtable 0x4e1a4c).
class SlotMenu : public MenuScreen {
public:
    SlotMenu();                        // 0x44ea60
    virtual ~SlotMenu();               // 0x44eaf0 (deleting form 0x44ead0)
    virtual void Setup(Game* game); // 0x44eb60
    virtual void Release();            // 0x43ff80 (folded with the other screens' copies)
    virtual void Draw(int skipPresent); // 0x450be0
    int Run(Game* game);           // 0x44ed70
    int Frame();                       // 0x44ed90: blocking screen loop
    void BuildRects();                 // 0x44fad0
    void DrawSlotDetails(int slot);    // 0x44fd30
    void RefreshSlots();               // 0x450920
    void DrawCaret(RenderDevice* device, float x, float y, Color color); // 0x450a70

    MenuLabel labels[10];              // 0x20: title (0x170), back (0x18), eight slot names
    SlotRecord records[8];             // 0x188: stride 0x6c
    int clock;                         // 0x4e8: timeGetTime of the last caret toggle
    int caretOn;                       // 0x4ec: caret visible
    int editing;                       // 0x4f0: a slot name is being typed
};

#endif
