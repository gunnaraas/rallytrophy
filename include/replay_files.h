// Replay file writer/reader on the 0x70-byte object at Game+0x2dd0 (0x404100-0x404b9f); this object doubles as the
// scratch header record (layout: ReplayRecord below). Round-trips through savegame/replay<N>.dat.
#ifndef REPLAY_FILES_H
#define REPLAY_FILES_H
#include <windows.h>

class File;
// The 0x70-byte header of a savegame/replay<N>.dat (also the replay list's row, ReplayMenu::records, and the
// name menu's slots). A plain record: ReplayMenu embeds eight of them without a constructor loop.
struct ReplayRecord {
    char label[0x20];                                       // 0x00: replay name (printed in the list)
    int carModel;                                           // 0x20: the local player's carModel (text id 0x138 + value)
    int rally;                                              // 0x24: RaceMode::m_rally (text id 0xb4 + value)
    int stage;                                              // 0x28: RaceMode::m_stageNumber
    int difficulty;                                         // 0x2c: g_options.difficulty
    int gameMode;                                           // 0x30: g_race.gameMode
    int lapCount;                                           // 0x34: g_race.lapCount
    SYSTEMTIME date;                                        // 0x38: when the replay was saved
    char driver[0x20];                                      // 0x48: the local player's name (shown in the list and the detail panel)
    int otherPlayers;                                       // 0x68: players besides the local one (network and arcade races)
    BYTE damageEnabled;                                     // 0x6c: g_race.damageEnabled != 0
    BYTE networkGame;                                       // 0x6d: g_race.networkGame != 0 (selects text 0x1a2 over 0x1a1)
    BYTE arcadeMode;                                        // 0x6e: g_race.arcadeMode != 0 (selects text 0x2a over 0x1b, subtracts the rally table entry)
    BYTE empty;                                             // 0x6f: slot unused (1 when the header could not be read)
    // Accessors: ReplayMenu::DrawReplayDetails needs their inline call sites for the original's std::string calls.
    int GetRally() const { return rally; }
    int GetStage() const { return stage; }
    // Accessors, as Player's; with g_screenScale as one Vec2 DrawReplayDetails needs IsNetworkGame's call site.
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
