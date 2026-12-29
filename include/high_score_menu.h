/* HighScoreMenu (0x42c2b0-0x42e92f): a MenuScreen subclass embedded in the Game object at +0x1e9c (0x16c bytes,
 * vtable 0x4e1630 {0x42c360, Setup 0x42c400, Release 0x42c860, Slot3 0x4414c0}). It shows the high-score box
 * (data/menu/highscorebox.tga) and country flags. Map: analysis/range-4266c0.md module 4. Include after
 * race.h, rallytrophy.h and menu_screen.h (MenuScreen, MenuLabel, Game, Sprite). Members recovered from the
 * ctor (unwind 0x4e7420: base, items), the dtor (0x4e7450: base, items, toggle) and Setup. */
#ifndef HIGH_SCORE_MENU_H
#define HIGH_SCORE_MENU_H

// data/menu/highscorebox.tga and the ranking.
class HighScoreMenu : public MenuScreen {
public:
    HighScoreMenu();                  // 0x42c2b0
    virtual ~HighScoreMenu();         // 0x42c380 (deleting form 0x42c360)
    virtual void Setup(Game* game); // 0x42c400
    virtual void Release();            // 0x42c860
    virtual void Draw(int unused) {}    // 0x4414c0 (empty, folded with the other screens' copies)
    void Run(Game* game);          // 0x42c8c0: Setup, then the screen loop (result ignored by Game 0x434df0)
    int Frame();                // 0x42c8e0: the screen loop
    void LimitRallyStage();          // inline, in the .cpp
    void BuildRects();               // 0x42d710: called at the end of Setup
    void DrawRanking();                // 0x42ddc0: the ranking table
    void DrawFlag(float x, float y, int flag); // 0x42e760: one 32x16 cell of Flags.tga (4 columns x 16 rows)

    MenuLabel items[5];               // 0x20: texts 0xb1, 0x29, 0x1b, 0x61 and 0x18 "Back" (positioned in Setup)
    MenuLabel modeTexts[2];             // 0xd4: texts 0x35 and 0x2a (not positioned)
    Sprite* box;                       // 0x11c: data/menu/highscorebox.tga
    Sprite* flags;                     // 0x120: the Game's flag sheet (Game+0x1390f8)
    int unk124;                        // 0x124: 0 (ctor, never read)
    int rally;                        // 0x128: 1 (ctor): rally 1..5 (selector, indexes numExpert/numArcade, text 0xb4 + rally)
    int stage;                        // 0x12c: 1 (ctor): value of the stage row, from 1; in rally mode 1..3 are the totals of the three difficulties, then the stages
    int carFilter;                     // 0x130: 0 (ctor): the car the ranking is filtered by (g_carByRankingFilter; 0 = all, 1..22), item 3
    int mode;                        // 0x134: 0 (Setup)
    int rallyStage;                    // 0x138: 1 (ctor)
    int arcadeStage;                   // 0x13c: 1 (ctor)
    int numExpert[5];               // 0x140: RallyInfo::numExpert of each rally, copied in Setup
    int numArcade[5];               // 0x154: RallyInfo::numArcade of each rally
    int unk168;                        // 0x168: unused
};

#endif
