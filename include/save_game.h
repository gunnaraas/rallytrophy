/* Save-game file code (0x44d260-0x44ea5f): the 0x614-byte object at Game+0x2dcc. Map: analysis/range-44b930.md
 * section 2. Include after race.h, rallytrophy.h, menu_screen.h and slot_menu.h (SlotRecord). */
// Formerly include/unk_44d260.h.
#ifndef SAVE_GAME_H
#define SAVE_GAME_H

// The save object: the slot-file header (SlotRecord, 0x6c bytes) followed by the career state.
// The career state of a saved game (SaveGame+0x6c, 0x5a5 bytes: exactly what relay.sav stores). The two tables have one entry per career
// step (stage number + six per rally, two more after the first).
enum { SAVE_STEPS = 32, SAVE_SPLITS = 10, RELAY_BODY_SIZE = 0x5a5 };   // career steps, split times per step, bytes of the body in relay.sav
#pragma pack(push, 1)
struct SaveBody {
    char name[0x1e];                   // 0x6c
    // 2026-12-24 (iteration 342): was kind; two bytes on, unk8c is automaticGears (LoadRelay 0x44deb0).
    BYTE nationality;                  // 0x8a
    BYTE carModel;                     // 0x8b
    BYTE automaticGears;               // 0x8c
    BYTE rally;                        // 0x8d
    BYTE stage;                        // 0x8e
    BYTE done;                         // 0x8f
    BYTE level;                        // 0x90
    int splitTimes[SAVE_STEPS][SAVE_SPLITS];          // 0x91
    float topSpeed[SAVE_STEPS];            // 0x591
};
#pragma pack(pop)

class SaveGame : public SlotRecord {
public:
    SaveGame();                        // 0x403c90 (empty, folded; `new SaveGame` in the Game constructor)
    ~SaveGame();                       // 0x48e660 (empty, folded)
    void SaveSlot(int slot);           // 0x44d260: write savegame/{arcade|rally}<slot>.SAV
    int LoadSlot(int slot);            // 0x44d6a0: returns 0/1
    void SetName(const char* newName); // 0x490fb0 (folded with Player::SetName): the slot name
    void FillHeader();                 // 0x44e960: describe the running race in the header
    void EmptyStub();               // 0x48e660 (empty, folded)
    // LoadRelay 0x44deb0, SaveRelay 0x44e3e0 and SaveStats 0x44e650 are written as SlotStore methods
    // (include/slot_menu.h): the same object, viewed through FB3_Body in src/save_game.cpp.
    // 2026-12-15 (iteration 239): they are SaveGame methods now (SlotStore, a view without data, is retired):
    int LoadRelay();                   // 0x44deb0: savegame/relay.sav -> body at +0x6c, rebuilds the race
    void SaveRelay(int level, bool advance); // 0x44e3e0 (Game::StartRace pushes the level from an int)
    void SaveStats();                  // 0x44e650
    void GetSlotInfo(int index, SlotRecord* record); // 0x44e6a0

    // 2026-12-24 (iteration 341): the body has its named members. Previous line: commit a8c87605.
    SaveBody body;                     // 0x6c: career state (relay.sav body starts here)
};

#endif
