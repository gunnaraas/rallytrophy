/* TrackSelectMenu (0x441370-0x445e7f): the "Select Track" screen (country list, special stage list, Continue / Back),
 * a MenuScreen subclass embedded in the Game object at +0x3aec (0x1ef8 bytes, vtable 0x4e18b4). Map:
 * analysis/range-441370.md section 1. Include after race.h, rallytrophy.h and menu_screen.h (MenuScreen,
 * Game). */
#ifndef TRACK_SELECT_MENU_H
#define TRACK_SELECT_MENU_H

// The per-rally info block (0x5e8 bytes, five of them in the screen). Constructor 0x4414f0 and destructor 0x441620
// are the implicit ones; DrawRally (0x445870) takes it by value.
struct RallyInfo {
    std::string name;                  // 0x00: text 0xb5 + rally (RUSSIA ...)
    std::string description;           // 0x10: text 0xba + rally
    int numStages;                     // 0x20: NumberOfStages
    int numNovice;                     // 0x24: NumberOfNoviceStages
    int numIntermediate;               // 0x28: NumberOfIntermediateStages
    int numExpert;                     // 0x2c: NumberOfExpertStages
    int numArcade;                     // 0x30: NumberOfArcadeStages
    int firstArcade;                   // 0x34: FirstArcadeStage - 1
    float length[12];                  // 0x38: km (miles when the miles flag is set)
    std::string stageName[12];         // 0x68
    std::string lengthText[12];        // 0x128
    std::string timeText[12];          // 0x1e8
    std::string surfaceText[12];       // 0x2a8
    std::string recordTime[12];        // 0x368
    std::string recordSpeed[12];       // 0x428
    std::string recordName[12];        // 0x4e8
    BYTE recordCarModel[12];             // 0x5a8: per-stage record car class (LoadRallyData)
    Sprite* photo;                     // 0x5b4: Sprite+0 InfoPhotoWire.tga, Sprite+4 InfoPhotoFull.tga
    Sprite* stageInfo[12];             // 0x5b8: StageInfo<k+1>.tga
};


#include "menu_point.h"

class TrackSelectMenu : public MenuScreen {
public:
    TrackSelectMenu();                 // 0x4413b0
    virtual ~TrackSelectMenu();        // 0x441760 (deleting form 0x4414d0)
    virtual void Setup(Game* game); // 0x4418d0
    virtual void Release();            // 0x443480 (own implementation)
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    void LoadRallyData();              // 0x442b20
    int GetRallyCount();               // 0x443580
    int GetStageCount(int rally);      // 0x443620
    int GetArcadeStageCount(int rally); // 0x4436b0
    // Accessors of rally[n - 1] (n from 1).
    int GetFirstArcadeStage(int n) { return rally[n - 1].firstArcade; }
    int GetNumExpert(int n) { return rally[n - 1].numExpert; }
    int GetNumArcade(int n) { return rally[n - 1].numArcade; }
    void StartSlide(int direction);   // inline, in the .cpp
    // The stage record texts of rally n, stage m (both from 1), as ServiceMenu::DrawInfo reads them.
    std::string& GetRecordTime(int n, int m) { return rally[n - 1].recordTime[m - 1]; }
    std::string& GetRecordSpeed(int n, int m) { return rally[n - 1].recordSpeed[m - 1]; }
    std::string& GetRecordName(int n, int m) { return rally[n - 1].recordName[m - 1]; }
    int GetRecordCarModel(int n, int m) { return rally[n - 1].recordCarModel[m - 1]; }
    // The chosen rally and stage (from 0), read by Game after Open; the counterpart of CarSelectMenu::SelectedCar.
    int SelectedRally() { return curRally; }
    int SelectedStage() { return curStage; }
    int Open(Game* game, int mode); // 0x443700
    int Run();                         // 0x443790
    void DrawDetails();                // 0x444c40
    void DrawDescription();            // 0x4450e0
    void BuildRects();                 // 0x4451c0
    void DrawRally(RallyInfo info);    // 0x445870 (ret 0x5e8: the copy is destroyed by the callee)
    void DrawTrackBook();              // 0x445c90

    std::string title;                 // 0x20: text 0x101 "Select Track"
    MenuPoint unk30;                      // 0x30
    MenuPoint titlePosition;              // 0x38: screen width / 1024 * 32, height / 768 * 16
    int unk40;                          // 0x40: -1 after Setup, never read
    std::string continueText;                 // 0x44: text 0x17 "Continue"
    std::string backText;                 // 0x54: text 0x18 "Back"
    std::string countryText;                 // 0x64: text 0x19 "Country"
    std::string specialStageText;                 // 0x74: text 0x1a "Special Stage"
    std::string labels[12];            // 0x84: Location, Length, Time, Surface, Stage Record, "" ...
    Sprite* trackBook;                 // 0x144: data/menu/TrackBook.tga
    RallyInfo rally[5];                // 0x148
    int curRally;                      // 0x1ed0
    int curStage;                      // 0x1ed4
    int lastStageArcade;               // 0x1ed8: last arcade stage chosen, counted from firstArcade
    int lastStage;                     // 0x1edc: last rally stage chosen
    int mode;                          // 0x1ee0: 0 = rally stages, else special/arcade stages
    int rallyCount;                    // 0x1ee4: game.ini NumberOfTracks (the constructor sets 3)
    int availableRallies;              // 0x1ee8
    int animStartTick;                 // 0x1eec
    int slideTick;                     // 0x1ef0
    int slideDir;                      // 0x1ef4
};

#endif
