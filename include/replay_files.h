// Replay file writer/reader on the 0x70-byte object at Game+0x2dd0 (0x404100-0x404b9f); this object doubles as the
// scratch header record (layout: ReplayRecord in replay_menu.h). Round-trips through savegame/replay<N>.dat.
// Formerly include/unk_404100.h.
#ifndef REPLAY_FILES_H
#define REPLAY_FILES_H
#include <windows.h>

class File;
// 2026-12-15 (iteration 206): the replay store is one class. The former ReplayFiles (fields now in ReplayRecord, methods on the
// derived ReplayFiles below), kept as it was:
// class ReplayFiles {
// public:
//     bool SaveReplay(int index, const char* label);          // 0x404100: savegame/replay<index>.dat
//     bool SaveChamp(void);                                   // 0x4042c0: savegame/champ<a>_<b>.dat, label "autosave"
//     bool Write(const char* filename, const char* label);    // 0x404590: header + player/car/stage state
//     void WriteState(class Player* player, File* f);         // 0x4047c0: per-player block
//     char Load(int index, ReplayFiles* record);              // 0x404930: read the header of savegame/replay<index>.dat
//     char label[0x20];                                       // 0x00: replay name
//     int carClass;                                           // 0x20: the local player's +0x2c (car class)
//     int rally;                                              // 0x24: race +0x28
//     int unk28;                                              // 0x28: race +0x2c
//     int difficulty;                                         // 0x2c: DAT_0050132c
//     int unk30;                                              // 0x30: DAT_00501464
//     int unk34;                                              // 0x34: DAT_00501468
//     SYSTEMTIME date;                                        // 0x38: when the replay was saved
//     char driver[0x20];                                      // 0x48: the local player's name
//     int otherPlayers;                                       // 0x68: players besides the local one (when recorded with ghosts)
//     BYTE unk6c;                                             // 0x6c: DAT_0050145c != 0
//     BYTE unk6d;                                             // 0x6d: DAT_00501454 != 0
//     BYTE unk6e;                                             // 0x6e: DAT_00501458 != 0
//     BYTE empty;                                             // 0x6f: slot unused (1 when the header could not be read)
// };
// The 0x70-byte header of a savegame/replay<N>.dat (also the replay list's row, ReplayMenu::records, and the
// name menu's slots). A plain record: ReplayMenu embeds eight of them without a constructor loop.
// 2026-12-15 (iteration 206): ReplayRecord (include/unk_44b930.h, the menu's names: name, textIndex, value, when, text,
// flagD, flagE) and ReplayFiles' own field names are one layout; the names below are ReplayFiles' (value was unk28).
struct ReplayRecord {
    char label[0x20];                                       // 0x00: replay name (printed in the list)
    // 2026-12-24 (iteration 342): the car model, not a class.
    int carModel;                                           // 0x20: the local player's +0x2c (car class; text id 0x138 + value)
    int rally;                                              // 0x24: race +0x28 (text id 0xb4 + value; index into the Game stage records at +0x3680)
    int stage;                                              // 0x28: race +0x2c
    int difficulty;                                         // 0x2c: DAT_0050132c
    int gameMode;                                           // 0x30: DAT_00501464
    int lapCount;                                           // 0x34: DAT_00501468
    SYSTEMTIME date;                                        // 0x38: when the replay was saved
    char driver[0x20];                                      // 0x48: the local player's name (shown in the list and the detail panel)
    int otherPlayers;                                       // 0x68: players besides the local one (when recorded with ghosts)
    BYTE damageEnabled;                                     // 0x6c: DAT_0050145c != 0
    BYTE networkGame;                                       // 0x6d: DAT_00501454 != 0 (selects text 0x1a2 over 0x1a1)
    BYTE arcadeMode;                                        // 0x6e: DAT_00501458 != 0 (selects text 0x2a over 0x1b, subtracts the rally table entry)
    BYTE empty;                                             // 0x6f: slot unused (1 when the header could not be read)
    // 2026-12-24 (iteration 340): accessors; ReplayMenu::DrawField needs their inline call sites for the original's std::string calls.
    int GetRally() const { return rally; }
    int GetStage() const { return stage; }
    // 2026-12-24 (iteration 347): accessors, as Player's; with g_screenScale as one Vec2 DrawField needs IsNetworkGame's call site.
    int GetCarModel() const { return carModel; }
    int IsArcadeMode() const { return arcadeMode; }
    int IsNetworkGame() const { return networkGame; }
};

// The replay store at Game+0x2dd0 (0x70-byte heap object, `new ReplayFiles` in the Game constructor). Its constructor
// (0x403c90, empty, the first function of the TU) and destructor (0x48e660, empty, folded) are out of line; Write uses
// the object itself as the scratch header.
class ReplayFiles : public ReplayRecord {
public:
    ReplayFiles();                                          // 0x403c90 (empty)
    ~ReplayFiles();                                         // 0x48e660 (empty, folded)
    bool Load(int index);                                   // 0x403ca0: read savegame/replay<index>.dat into the race (false: unusable)
    bool SaveReplay(int index, const char* label);          // 0x404100: savegame/replay<index>.dat
    bool SaveChamp(void);                                   // 0x4042c0: savegame/champ<a>_<b>.dat, label "autosave"
    bool Write(const char* filename, const char* label);    // 0x404590: header + player/car/stage state
    void WriteState(class Player* player, File* f);         // 0x4047c0: per-player block
    char Load(int index, ReplayRecord* record);             // 0x404930: read the header of savegame/replay<index>.dat
};
#endif
