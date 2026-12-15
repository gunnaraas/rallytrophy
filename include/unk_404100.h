// Replay file writer/reader on the 0x70-byte object at Game+0x2dd0 (0x404100-0x404b9f); this object doubles as the
// scratch header record (layout: ReplayRecord in unk_44b930.h). Round-trips through savegame/replay<N>.dat.
#ifndef UNK_404100_H
#define UNK_404100_H
#include <windows.h>

class File;
class ReplayFiles {
public:
    bool SaveReplay(int index, const char* label);          // 0x404100: savegame/replay<index>.dat
    bool SaveChamp(void);                                   // 0x4042c0: savegame/champ<a>_<b>.dat, label "autosave"
    bool Write(const char* filename, const char* label);    // 0x404590: header + player/car/stage state
    void WriteState(class H6Player* player, File* f);       // 0x4047c0: per-player block
    char Load(int index, ReplayFiles* record);              // 0x404930: read the header of savegame/replay<index>.dat
    char label[0x20];                                       // 0x00: replay name
    int carClass;                                           // 0x20: the local player's +0x2c (car class)
    int rally;                                              // 0x24: race +0x28
    int unk28;                                              // 0x28: race +0x2c
    int difficulty;                                         // 0x2c: DAT_0050132c
    int unk30;                                              // 0x30: DAT_00501464
    int unk34;                                              // 0x34: DAT_00501468
    SYSTEMTIME date;                                        // 0x38: when the replay was saved
    char driver[0x20];                                      // 0x48: the local player's name
    int otherPlayers;                                       // 0x68: players besides the local one (when recorded with ghosts)
    BYTE unk6c;                                             // 0x6c: DAT_0050145c != 0
    BYTE unk6d;                                             // 0x6d: DAT_00501454 != 0
    BYTE unk6e;                                             // 0x6e: DAT_00501458 != 0
    BYTE empty;                                             // 0x6f: slot unused (1 when the header could not be read)
};
#endif
