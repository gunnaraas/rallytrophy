/* Game (0x4303e0-0x437e9f): the 0x139894-byte front-end/game singleton at DAT_0056b0c8 that embeds every menu
 * screen. Map: analysis/range-4303e0.md. Nonpolymorphic. Members are declared in construction order: the ctor's
 * unwind states (0x4e7840) number them 0x00..0x18 (HudPoint scale and the rects vector have no ctor call but an
 * unwind entry). Other views of the same object: GameView (race.h) and Game (menu_screen.h).
 * Include after race.h, net_session.h, rallytrophy.h, menu_screen.h, service_menu.h, race_options_menu.h, network_options_menu.h,
 * menu_manager.h, lobby_screen.h, player_name_menu.h, slot_menu.h, replay_menu.h, track_select_menu.h and car.h. */
// Formerly include/unk_4303e0.h.
// 2026-12-15 (iteration 241): GameView (unk_481390.h) is retired: it was this class (its methods are declared below); MenuGame stays a view.
// 2026-12-16 (iteration 248): MenuGame (unk_450ee0.h) is retired too: `typedef Game MenuGame;` (its methods are declared below).
#ifndef GAME_H
#define GAME_H
#include "replay_files.h"
#include "save_game.h"

// The embedded screens with their own modules (load_game_menu.h needs slot_menu.h first).
#include "game_settings_menu.h"
#include "high_score_menu.h"
#include "load_game_menu.h"
#include "game_mode_menu.h"

// 2026-12-16 (iteration 246): the screen at Game+0x59e4 is StageScreen (include/unk_420490.h: ctor 0x4205e0, dtor 0x420730, Start 0x421e30 = Run,
// selected = carSel[0], entries = list, value = pairIndex 0x22c, numCars = count 0x23c); GameScreen59E4 below is retired.
#include "car_select_menu.h"

// Embedded screens whose modules are not reconstructed yet (all MenuScreen subclasses: their ctors call 0x4381c0).
// Only ctor/dtor are named; the rest is padding of the right size.
#if 0 // 2026-12-16 (iteration 246): StageScreen (include/unk_420490.h)
class GameScreen59E4 : public MenuScreen {  // 0x24c bytes at Game+0x59e4 (the StageTable view of race.h)
public:
    GameScreen59E4();                  // 0x4205e0
    virtual ~GameScreen59E4();         // 0x420730
    virtual void Setup(MenuGame* game);
    virtual void Release();
    virtual void Slot3(int unused);
    int Run(MenuGame* game, int player, NetRace* net); // 0x421e30: -1 on back (net is 0 in the single-player front end)
    BYTE unk20[0x124 - 0x20];
    int selected;                      // 0x124: selected entry
    BYTE unk128[4];
    struct { int carClass; int value; } entries[32]; // 0x12c
    int value;                         // 0x22c
    BYTE unk230[0x23c - 0x230];
    int numCars;                       // 0x23c: game.ini NumberOfCars
    BYTE unk240[0x24c - 0x240];
    int SelectedClass() { return entries[selected].carClass; }
    int SelectedValue() { return value; }
};
#endif

// The two heap objects at Game+0x2dcc / +0x2dd0 (SaveGame / ReplayStore views elsewhere). Both have an empty
// out-of-line ctor (folded to 0x403c90) and dtor (folded to 0x48e660).
// 2026-12-15 (iteration 206): GameSave is gone; the object at +0x2dcc is SaveGame (include/unk_44d260.h: SlotRecord header + career body, 0x614 bytes,
// empty ctor 0x403c90 and dtor 0x48e660). Old text:
// class GameSave {                       // 0x614 bytes
// public:
//     GameSave();                        // 0x403c90 (empty, folded)
//     ~GameSave();                       // 0x48e660 (empty, folded)
//     BYTE data[0x614];
// };
// 2026-12-15 (iteration 206): GameReplays is gone; the object at +0x2dd0 is ReplayFiles (include/unk_404100.h, same 0x70 bytes, empty ctor 0x403c90
// and dtor 0x48e660). Old text:
// class GameReplays {                    // 0x70 bytes
// public:
//     GameReplays();                     // 0x403c90 (empty, folded)
//     ~GameReplays();                    // 0x48e660 (empty, folded)
//     BYTE data[0x70];
// };

// One of the 32 sound-effect records at Game+0x139490, loaded from data/soundfx/3dsounds.ini (0x20 bytes). Its
// ctor/dtor are the std::string ones (0x430700 / 0x430720 after folding).
class SfxRecord {
public:
    SfxRecord() {}
    ~SfxRecord() {}
    std::string file;                  // 0x00: "SfxNNFile"
    float height;                      // 0x10: "SfxNNHeight"
    int volume;                        // 0x14: "SfxNNVolume"
    float attenuation[2];              // 0x18: "SfxNNAttenuation" (near, far)
};

// One menu music set (0x10 bytes, table at 0x4f7ae8): the tracks are played in turn.
struct MusicSet {
    int count;                         // 0x00: number of tracks in use
    int current;                       // 0x04: next track
    const char* tracks[2];             // 0x08
};
// 2026-12-24 (iteration 343): g_musicSets is declared in its only user, src/unk_4303e0.cpp.

class Game {
public:
    Game();                            // 0x4303e0
    ~Game();                           // 0x430760
    void Run();               // 0x4309d0: runs the game (menus and races)
    void RunNetworkGame();               // 0x434300: alternative entry (network)
    void SaveHighscores();               // 0x4309b0: save the highscore table when dirty
    void LoadMainMenuLayout();               // 0x434e00: read data/extras/mainmenu.ini into the button rectangles
    void DeleteTextRenderers();               // 0x430eb0: release the five TextRenderers
    void BuildFrontEnd();               // 0x430f60: build the front-end UI resources and labels (once)
    void CreateTextRenderers();               // 0x430cf0: create the five TextRenderers
    void ReleaseFrontEnd();               // 0x431c50: release the UI/resource state
    void CreateUiResources();               // 0x431f40: create the sprites, hit rectangles and sounds
    void ReleaseMenus();               // 0x4327d0: frees what CreateUiResources made and unloads the screens
    void RunCredits();                 // 0x425e50: the credits screen (src/credits.cpp)
    void StopMusic();                  // 0x432b00: close the menu music stream (2026-12-15, iteration 240: was G5_endFrame)
    void DrawCursor(Vec2 p);     // 0x435430: draw the mouse cursor
    void DrawMainLine(float x, float y); // 0x4355a0
    void DrawQuitLine(float x, float y); // 0x435710
    void DrawSelectLine(float x, float y); // 0x435880
    void DrawLongLine(float x, float y); // 0x4359f0
    void DrawMenuFrame(int a, int b, int c, int d, int e, float f); // 0x435b60
    void DrawMenuFrameLong(int a, int b, int c, int d, int e, float f); // 0x435ca0
    void DrawBarStep(float x, float y, float size); // 0x437cc0
    void DrawConfirmBackground();               // 0x436ed0: background/overlay draw helper
    int ConfirmDialog(int a);           // 0x437220: first confirmation dialog, -1 while open (ret 4)
    int FrameConfirmDialog(int unused);      // 0x437770: second confirmation dialog (same body, other title)

    void DrawLineBox(float x, float y);
    void DrawLineLoadSave(float x, float y);
    void DrawFlag(float x, float y, float w, float h, int flag); // 0x4360c0: draws one 64x16 cell of the flags atlas
    void DrawMainMenu(int noPresent);
    int RunMainMenu();                // 0x432e10: the front-end menu loop; returns the chosen entry (0..6)
    int ConfirmExit(MenuScreen* screen); // 0x4368a0: Yes/No confirmation dialog (1 = confirmed)
    int RunConfirmDialog(MenuScreen* screen); // 0x436250: question / Yes / No dialog (1 = Yes; the profile screen's)
    void DrawBarSteps(float x, float y, float size, float step, int count); // 0x437e20: FUN_00437cc0 cells down a column
    int StartRace();                   // 0x433220: front-end race start (single player, career, championship)
    // 2026-12-18 (iteration 269): FUN_00433bc0 is RunArcade, the main menu's arcade entry (src/unk_4303e0.cpp, evidence at the definition). Old line:
#if 0
    int FUN_00433bc0();                // 0x433bc0: career / championship continuation
#endif
    int RunArcade();                   // 0x433bc0: arcade mode: mode / settings / name / car / track screens, then the stages against five AI cars
    int RunReplays();                  // 0x434a50: replay (attract) race from the front end
    int RunDemo();                     // 0x434ba0: demo ghost race
    int RunOptionsMenu();              // 0x434dd0
    int RunHighscores();               // 0x434df0
    void PlayVictoryVideo();           // 0x452530: front_end_videos.cpp (2026-12-15, iteration 240: was the free PlayVictoryVideo())
    // 2026-12-15 (iteration 241): the GameView view of include/unk_481390.h is this class; its methods are Game's:
#if 0 // 2026-12-19 (iteration 277): returns the Sprite member (its callers select it as the device material, RenderDevice::vf35). Old line:
    void* GetMenuItems();              // 0x432a00: returns menuItems
#endif
    Sprite* GetMenuItems();            // 0x432a00: returns menuItems
    void StartMusic();                 // 0x432aa0: starts music set 0 (was the free G5_beginFrame / FUN_00432aa0 stand-in)
    void SwitchMusic(int mode, int value); // 0x432b30
    void Update();                     // 0x432c00: per-frame update (music fade, effect volumes)
    int UnlockCarsForRank(int rank, Player* player); // 0x452380: stores the stage result; bit 0/1 = new record
    int UnlockCarsForRankEach(int rank, Player* player); // 0x452470
    void ShowCountryVideo(int n);      // 0x4526e0: plays data/video/country<n>.bik with captions
    // 2026-12-16 (iteration 248): the MenuGame view (include/unk_450ee0.h) is this class; its video methods and sound helper are Game's:
    Vec2* GetScale();              // 0x4329e0: sets and returns scale (1, 1)
    void UpdateVideo();                // 0x432a10: advance the background video
    void RenderVideo();                // 0x432a40: draw the background video frame (if one is loaded)
    void DrawVideo(int flag);          // 0x432a60: draw the background image (flag 1: other blend)
    // Plays menu sound index: 0 soundMove, 1 soundSelect, 2 soundBack, 3 soundLimit (consecutive members, 0x70 apart).
    // 2026-12-17 (iteration 250): kept. Not an array: Game::Game's unwind map (ehmap.py 0x4303e0) gives the four sounds their own states
    // 16..19 (SoundSource::~SoundSource at 0x139224/0x139294/0x139304/0x139374), while the real member arrays labels[7] and sfx[32] are
    // one state each through the eh vector destructor iterator, so `SoundSource sounds[4]` would change the constructor. The callers'
    // bytes do show indexed address arithmetic: Play(0) sites are `mov eax,game; lea ecx,[eax+0x139224]`, Play(1..3) sites
    // `mov ecx,game; add ecx,0x139294` (GameScreen2DD4::Frame 0x4267a0); direct `soundMove.Play()` calls give `add` at the 0 sites and a
    // switch over the four members gives `lea` at the 1..3 sites (both DIFF), so the original helper indexed from the first member.
    void Play(int index) { (&soundMove)[index].Play(); }

    int unk0;                          // 0x00
    ServiceMenu service;               // 0x04 (state 0x00)
    GameScreen11A4 screen11a4;         // 0x11a4 (0x01)
#if 0 // 2026-12-19 (iteration 273): Screen1378 is LobbyScreen (Game::lobby, the network lobby). Old line:
    Screen1378 lobby;                  // 0x1378 (0x02)
#endif
    LobbyScreen lobby;                  // 0x1378 (0x02)
    PlayerNameMenu playerName;         // 0x14cc (0x03)
    GameScreen1E9C screen1e9c;         // 0x1e9c (0x04)
    SlotMenu slots;                    // 0x2008 (0x05)
    GameScreen24FC screen24fc;         // 0x24fc (0x06)
    ReplayMenu replays;                // 0x29e4 (0x07)
    // 2026-12-15 (iteration 206): was `GameSave* save;                    // 0x2dcc: new'd in the ctor (0x614 bytes)`
    SaveGame* save;                    // 0x2dcc: new'd in the ctor (0x614 bytes)
    SaveGame* GetSave() { return save; } // 2026-12-24 (iteration 340): SlotMenu::Frame reads it through this call (before the argument)
    // 2026-12-15 (iteration 206): was `GameReplays* replayStore;          // 0x2dd0: new'd in the ctor (0x70 bytes)`
    ReplayFiles* replayStore;          // 0x2dd0: new'd in the ctor (0x70 bytes)
    GameScreen2DD4 screen2dd4;         // 0x2dd4 (0x08)
    MenuManager menu;                  // 0x2df4 (0x09)
    TrackSelectMenu trackSelect;       // 0x3aec (0x0a)
    // 2026-12-16 (iteration 246): was `GameScreen59E4 screen59e4;         // 0x59e4 (0x0b)`
    StageScreen screen59e4;            // 0x59e4 (0x0b): the car selection screen
    RecordTable records;               // 0x5c30 (0x0c)
    RecordTable* remoteRecords;        // 0x139074: only when DAT_00501471
    int selection;                     // 0x139078: front-end state 0..6
    int screensActive;                 // 0x13907c: 1 while the screens are set up (FUN_00430f60 .. FUN_00431c50)
    RaceSession session;               // 0x139080 (0x0d)
    // 2026-12-15 (iteration 235): the five fonts were declared TextRenderer* (the same class; include/glyph_font.h).
    WrappedGlyphFont* GetBigText() const { return bigText; }
    WrappedGlyphFont* bigText;         // 0x1390b8
    // 2026-12-15 (iteration 241): was `WrappedGlyphFont* text1390bc;      // 0x1390bc` (the views GameView / MenuGame name it rankText).
    WrappedGlyphFont* rankText;        // 0x1390bc: ranking / name text (mpFont16)
    WrappedGlyphFont* text1390c0;      // 0x1390c0
    WrappedGlyphFont* smallText;       // 0x1390c4
    WrappedGlyphFont* text;            // 0x1390c8
    Vec2 scale;                    // 0x1390cc (0x0e: no ctor code, inline empty dtor)
    Sprite* menuItems;                 // 0x1390d4: data/menu/MenuItems.tga
    Sprite* sprite1390d8;              // 0x1390d8: "MouseCursor"
    Sprite* sprite1390dc;              // 0x1390dc
    Sprite* sprite1390e0;              // 0x1390e0
    Sprite* sprite1390e4;              // 0x1390e4
    Sprite* sprite1390e8;              // 0x1390e8
    Sprite* sprite1390ec;              // 0x1390ec
    Sprite* sprite1390f0;              // 0x1390f0
    Sprite* sureBox;                   // 0x1390f4: data/menu/surebox.tga
    Sprite* flags;                     // 0x1390f8: data/extras/Flags.tga
    Sprite* indicators;                // 0x1390fc: overlayIndicators.tga
    Sprite* gearFonts;                 // 0x139100: overlayGearFonts.tga
    Sprite* meters;                    // 0x139104: overlayMetersDis.tga
    // 2026-12-16 (iteration 246): was `OverlayImage* background;` (OverlayImage is LoadingScreen)
    LoadingScreen* background;         // 0x139108: data/menu/ImageMainMenu.tga
    BinkVideo* video;                  // 0x13910c: data/video/menu<1..11>.bik
    MenuLabel labels[7];               // 0x139110 (0x0f)
    int fadeState;                     // 0x13920c: music fade 0 = none, 1 = out, 2 = in (starts at 2)
    int fadeStart;                     // 0x139210: tick count when the current fade phase began
    int musicSet;                      // 0x139214: music set playing (-1 = none)
    int nextMusicSet;                  // 0x139218: set being faded to
    int musicVolume;                   // 0x13921c: last stream volume set
    int defaultMusicVolume;            // 0x139220: game.ini DefaultMusicVolume (starts at 100)
    SoundSource soundMove;             // 0x139224 (0x10)
    SoundSource soundSelect;           // 0x139294 (0x11)
    SoundSource soundBack;             // 0x139304 (0x12)
    SoundSource soundLimit;            // 0x139374 (0x13)
    CarTextureCache textures1;         // 0x1393e4 (0x14)
    CarTextureCache textures2;         // 0x139404 (0x15)
    CarModelCache models;              // 0x139424 (0x16)
    std::vector<UIRect*> rects;        // 0x139460 (0x17)
    UIRect* yesRect;                   // 0x139470
    UIRect* noRect;                    // 0x139474
    float cursorWidth;                 // 0x139478: 24.0, the mouse cursor quad (FUN_00435430)
    float cursorHeight;                // 0x13947c: 24.0
    int unk139480;                     // 0x139480
    int dialogChoice;                  // 0x139484: highlighted answer of the confirmation dialogs (0/1, starts at 1)
    Sprite* paceNotes;                 // 0x139488: data/global/overlay/pacenotes.tga
    float torqueMultiplier;           // 0x13948c: game.ini TorqueMultiplier
    SfxRecord sfx[32];                 // 0x139490 (0x18)
    int videoFinished;                 // 0x139890
};

#endif
