/* TrackSelectMenu (0x441370-0x445e7f): the "Select Track" screen (country list, special stage list, Continue / Back),
 * a MenuScreen subclass embedded in the Game object at +0x3aec (0x1ef8 bytes, vtable 0x4e18b4). Map:
 * analysis/range-441370.md section 1. Include after race.h, rallytrophy.h and menu_screen.h (MenuScreen,
 * MenuGame). The same object is seen as `StageTable` in race.h (GameView::stageTable); that view is left alone. */
// Formerly include/unk_441370.h.
// 2026-12-15 (iteration 241): StageTable is retired with GameView: its FUN_00443620 / FUN_00443580 callers call Game::trackSelect's
// GetStageCount / GetRallyCount (src/unk_4856e0.cpp, src/unk_44d260.cpp).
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
    std::string recordTopSpeed[12];    // 0x4e8
    BYTE recordCarModel[12];             // 0x5a8: per-stage record car class (LoadRallyData)
    Sprite* photo;                     // 0x5b4: Sprite+0 InfoPhotoWire.tga, Sprite+4 InfoPhotoFull.tga
    Sprite* stageInfo[12];             // 0x5b8: StageInfo<k+1>.tga
};


#include "menu_point.h"

// 2026-12-24 (iteration 343): g_trackInfoKeys is declared in its only user, src/unk_441370.cpp.

class TrackSelectMenu : public MenuScreen {
public:
    TrackSelectMenu();                 // 0x4413b0
    virtual ~TrackSelectMenu();        // 0x441760 (deleting form 0x4414d0)
    virtual void Setup(MenuGame* game); // 0x4418d0
    virtual void Release();            // 0x443480 (own implementation)
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);    // 0x4414c0 (empty, folded with the other screens' copies)
#endif
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    void LoadRallyData();              // 0x442b20
    int GetRallyCount();               // 0x443580
    int GetStageCount(int rally);      // 0x443620
    int GetArcadeStageCount(int rally); // 0x4436b0
    // 2026-12-24 (iteration 340): the "per-stage records" at Game+0x3680 (stride 0x5e8, index from 1) are this field of rally[n - 1].
    int GetFirstArcadeStage(int n) { return rally[n - 1].firstArcade; }
    int GetNumExpert(int n) { return rally[n - 1].numExpert; }
    int GetNumArcade(int n) { return rally[n - 1].numArcade; }
    // 2026-12-24 (iteration 340): the stage record texts of rally n, stage m (both from 1), as ServiceMenu::DrawInfo reads them.
    std::string& GetRecordTime(int n, int m) { return rally[n - 1].recordTime[m - 1]; }
    std::string& GetRecordSpeed(int n, int m) { return rally[n - 1].recordSpeed[m - 1]; }
    std::string& GetRecordTopSpeed(int n, int m) { return rally[n - 1].recordTopSpeed[m - 1]; }
    int GetRecordCarModel(int n, int m) { return rally[n - 1].recordCarModel[m - 1]; }
    int Open(MenuGame* game, int mode); // 0x443700
    int Run();                         // 0x443790
    void DrawDetails();                // 0x444c40
    void DrawDescription();            // 0x4450e0
    void BuildRects();                 // 0x4451c0
    void DrawRally(RallyInfo info);    // 0x445870 (ret 0x5e8: the copy is destroyed by the callee)
    void DrawTrackBook();              // 0x445c90
    // MenuScreen methods, declared here like the sibling screens do
// 2026-12-15 (iteration 232): the phantom declarations of MenuScreen::DrawSelector, AdjustValue (FUN_00438c40), DeleteItemRects removed; calls resolve to MenuScreen (include/unk_450ee0.h). Removing every MenuScreen-method phantom of the
// screen headers winmain.cpp includes (-61 symbols) keeps FUN_004a2440 0x4a2440 exact (NOTES iteration 232). Old lines:
#if 0
    void DrawSelector(TextRenderer* text, std::string* value, float x, float y, float width, int selected, int current,
                      int lo, int hi); // 0x438dc0
    void FUN_00438c40(int* value, int delta, int lo, int hi); // 0x438c40
    void DeleteItemRects();               // 0x438d00
#endif

    std::string title;                 // 0x20: text 0x101 "Select Track"
    // 2026-12-24 (iteration 340): points, see MenuPoint.
    // Previous lines (`int unk30, unk34; float textScaleX, textScaleY;`): commit 1a8123d8.
    MenuPoint unk30;                      // 0x30
    MenuPoint textScale;                  // 0x38: screen width / 1024 * 32, height / 768 * 16
    int selection;                      // 0x40: -1 after Setup (guess: highlighted item)
    std::string continueText;                 // 0x44: text 0x17 "Continue"
    std::string backText;                 // 0x54: text 0x18 "Back"
    std::string countryText;                 // 0x64: text 0x19 "Country"
    std::string specialStageText;                 // 0x74: text 0x1a "Special Stage"
    std::string labels[12];            // 0x84: Location, Length, Time, Surface, Stage Record, "" ...
    Sprite* trackBook;                 // 0x144: data/menu/TrackBook.tga
    RallyInfo rally[5];                // 0x148
    int curRally;                      // 0x1ed0
    int curStage;                      // 0x1ed4
    int lastStageArcade;               // 0x1ed8
    int lastStage;                     // 0x1edc
    int mode;                          // 0x1ee0: 0 = rally stages, else special/arcade stages
    int rallyCount;                    // 0x1ee4: constant 3
    int availableRallies;              // 0x1ee8
    int animStartTick;                 // 0x1eec
    int slideTick;                     // 0x1ef0
    int slideDir;                      // 0x1ef4
};

#endif
