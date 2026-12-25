/* GameScreen24FC (0x42e930-0x4303df): the second eight-slot list screen (twin of SlotMenu, include/slot_menu.h)
 * embedded in the Game object at +0x24fc (0x4e8 bytes, vtable 0x4e1688). Map: analysis/range-4266c0.md module 5.
 * Members from the ctor (labels: the only unwind state of FuncInfo 0x4e7670) and the record reads of 0x42ec70 /
 * 0x42f5c0 (kind at +0x1a8, count2 at +0x1cc). Include after race.h, rallytrophy.h, menu_screen.h (MenuScreen,
 * MenuLabel, UIRect, Game) and slot_menu.h (SlotRecord). */
// Formerly include/unk_42e930.h.
#ifndef LOAD_GAME_MENU_H
#define LOAD_GAME_MENU_H

// 2026-12-24 (iteration 348): was GameScreen24FC (the list of save slots; calls SaveGame::LoadSlot). Previous lines: commit 136fa465.
class LoadGameMenu : public MenuScreen {
public:
    LoadGameMenu();                  // 0x42e930
    virtual ~LoadGameMenu();         // 0x42e9c0 (deleting form 0x42e9a0)
    virtual void Setup(Game* game); // 0x42ea30
    virtual void Release();            // 0x43ff80 (folded with the other screens' copies)
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int skipPresent); // 0x4301b0: Draw
#endif
    virtual void Draw(int skipPresent); // 0x4301b0: Draw
    int Run(Game* game);           // 0x42ec40
    int Frame();                       // 0x42ec70: blocking screen loop
    void BuildRects();                 // 0x42f360
    void DrawField(int slot);          // 0x42f5c0: one slot of the list
    void RefreshSlots();               // 0x450920 (folded with SlotMenu::RefreshSlots)

    MenuLabel labels[10];              // 0x20: title (0x99), back (0x18), eight slot names
    SlotRecord records[8];             // 0x188: stride 0x6c
};

#endif
