/* Module 1 of range 0x420490-0x4243af (analysis/range-420490.md): body helpers, StageScreen screen, STL stubs. */
// Formerly include/unk_420490.h.
#ifndef CAR_SELECT_MENU_H
#define CAR_SELECT_MENU_H
#include <string>
#include "scene_object.h"

// Reciprocal-scale holder at +0x134 of the body (0x420490).
// 2026-12-24 (iteration 341): ScaleBody was a view of CarBody (include/unk_41b9e0.h: scale, scaleInv, SetScale). Previous lines: commit a8c87605.

// 2026-12-24 (iteration 346): F3 (a local vector struct nothing used) removed. Previous lines: commit 0a468f49.

// 2026-12-19 (iteration 275): BodyAxis is the CarBody (include/unk_41b9e0.h): axis = CarBody::angVel (0x1d8), pos =
// CarBody::centre (0x224); 0x4204f0 is CarBody::PointVel (src/unk_420490.cpp). Old text:
#if 0
// Body fields read by 0x4204f0 (same object as BodyObject of race.h).
struct BodyAxis {
    BYTE unk0[0x1d8];
    ScenePoint axis;                           // 0x1d8
    BYTE unk1e4[0x224 - 0x1e4];
    ScenePoint pos;                            // 0x224
    ScenePoint PointVel(const ScenePoint& point); // 0x4204f0
};
#endif

struct PtrArray {                      // vector<T*>-like: element array pointer at +4 (0x4242f0)
    BYTE alloc;
    DWORD* first;                      // 0x04
    DWORD* At(int i);                  // 0x4242f0
};

// 2026-12-15 (iteration 227): Pair is include/hud_pair.h (the point with the out-of-line copy, floats x / y).
#include "hud_pair.h"
#if 0
struct Pair {                          // 0x424300: copy two dwords
    DWORD a, b;
    Pair* Assign(const Pair* o);
};
#endif

// 2026-12-24 (iteration 340): the title and the four labels are std::string (their stand-ins StrT and InlStr: commit 14e29c31).

// 2026-12-17 (iteration 262): OutStr and FullStr are no longer used (StageEntry's strings are std::string); retiring them flips
// the reactor FUN_004a2440 (src/winmain.cpp, 0 -> 1973 differing: the symbol count before it), so they stay declared.
// Inline constructor, out-of-line destructor (_Tidy(true), 0x402700).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): OutStr (unused) is retired. Previous lines: commit f36ec135.
// Out-of-line constructor and destructor (the plain std::string layout).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-24 (iteration 336): FullStr (unused) is retired. Previous lines: commit f36ec135.

// Polymorphic parts owned by a stage entry. The holders are the 0xd4-byte sprite (ctor 0x4a8580): Free deletes their
// textures, then the holder itself (`delete` runs the out-of-line sprite destructor 0x4a86d0).
// 2026-12-20 (iteration 278): retired: the holders are the Sprite (include/sprite.h; `new` 0xd4 bytes with ctor 0x4a8580, dtor
// 0x4a86d0), Holder1::a / Holder2::a is Sprite::texture, Holder2::b Sprite::texture2 (both Texture: its virtual destructor is the
// `push 1; call [edx]` Poly stood for). Old text:
#if 0
class Poly {
public:
    virtual ~Poly();
};
class Holder1 {
public:
    ~Holder1();                        // 0x4a86d0
    Poly* a;
};
class Holder2 {
public:
    ~Holder2();                        // 0x4a86d0
    Poly* a;
    Poly* b;
};
#endif

#include "menu_point.h"
// One stage entry (0xa8 bytes; ctor 0x421a80, dtor 0x421b80), elements of StageScreen::entries.
// 2026-12-24 (iteration 348): was StageEntry (the texts and pictures of one car from data/cars/car_<N>). Previous lines: commit 136fa465.
class CarMenuEntry {
public:
    CarMenuEntry();                      // 0x421a80
    ~CarMenuEntry();                     // 0x421b80
    // 2026-12-17 (iteration 262): the ten strings are real std::string members (were the StrT / OutStr / FullStr stand-ins, read
    // through `*(std::string*)&e->f` casts in StageScreen::LoadCars / RefreshUnits); every function of src/unk_420490.cpp keeps its
    // bytes (StageEntry's constructor 0x421a80 and destructor 0x421b80 included). Old lines:
#if 0
    StrT s0, s1, s2, s3, s4, s5;       // 0x00..0x50
    OutStr a;                          // 0x60
    OutStr b;                          // 0x70
    FullStr c;                         // 0x80
    OutStr d;                          // 0x90
#endif
    std::string name, fullName, year, engine, power, transmission; // 0x00..0x50
    std::string length;                // 0x60
    std::string width;                 // 0x70
    std::string height;                // 0x80
    std::string weight;                // 0x90
    // 2026-12-20 (iteration 278): the two photos are Sprites (InfoPhotoWire / InfoPhotoFull and carbook.tga, built in LoadCars and
    // selected with RenderDevice::vf35 in DrawPhoto / DrawBook). Old lines:
#if 0
    Holder2* h0;                       // 0xa0
    Holder1* h1;                       // 0xa4
#endif
    Sprite* photo;                     // 0xa0: InfoPhotoWire.tga (texture2 InfoPhotoFull.tga)
    Sprite* book;                      // 0xa4: carbook.tga
};

// The StageScreen screen (Game+0x59e4, 0x24c bytes, vtable 0x4e14ac = {dtor 0x420730, Setup, Release, Slot3}).
// 2026-12-24 (iteration 348): was StageScreen (data/menu/carmenu.ini; lists the cars, no stages). Previous lines: commit 136fa465.
class CarSelectMenu : public MenuScreen {
public:
    CarSelectMenu();                      // 0x4205e0
    virtual ~CarSelectMenu();             // 0x420730 (deleting form 0x420710)
    virtual void Setup(Game* game);
    virtual void Release();             // 0x421d00: release the stage entries and the item rectangles
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);
#endif
    virtual void Draw(int unused) {}
#if 0 // 2026-12-16 (iteration 246): Start ends in a tail call to Layout (`call 0x421fa0; pop esi; pop ebp; ret 0xc`), so it returns Layout()'s result;
      // Game::FUN_00433bc0 / RunNetworkGame pass the game, the player index and the network race (0 in the single-player front end)
    void Start(DWORD game, int a, int b); // 0x421e30: build the car list, then lay it out
#endif
    int Run(Game* game, int index, NetRace* race);   // 0x421e30: build the car list, then lay it out; -1 on back (Frame's result)
    int Frame();                       // 0x421fa0: 1 once a car is chosen, -1 on back/quit
    int IsOddCar(int car);              // 0x4242a0 (reads only its stack argument)
    void RefreshUnits();               // 0x423b90: rewrite the four car-info strings of every entry in the chosen units
    void LoadCars();                   // 0x420db0: read the per-car info.ini files and load the photo sprites
    void LoadLayout();                 // 0x422fc0: hit rectangles from data/menu/carmenu.ini
    void DrawPhoto(CarMenuEntry* e, int flag); // 0x423670
    void DrawBook(CarMenuEntry* e, int flag);  // 0x4239c0

    std::string title;                     // 0x20
    // 2026-12-24 (iteration 340): points, as in TrackSelectMenu (they were `int unk30[2]; float textScaleX, textScaleY;`).
    MenuPoint unk30;                   // 0x30
    MenuPoint titlePosition;           // 0x38: screen width / 1024 * 32, height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    std::string infoLabels[8];         // 0x44: eh vector ctor 0x4c11f4
    std::string continueText;            // 0xc4
    std::string carSelectionText;        // 0xd4
    std::string transmissionText;        // 0xe4
    std::string gearboxTexts[2];       // 0xf4
    std::string backText;                // 0x114
    int carSel[2];                     // 0x124: selected index, number of listed cars
    struct { int car; int available; } cars[32]; // 0x12c: car id and availability flag

    int automaticGears;                // 0x22c: index into pair[] (two-valued option of the chosen car)
    // 2026-12-20 (iteration 278): Sprites (see StageEntry::h0). Old lines:
#if 0
    Holder1* carBookNo;                // 0x230: carbook_no.tga item
    Holder1* carNo;                    // 0x234: car_no.tga item
#endif
    Sprite* carBookNo;                 // 0x230: carbook_no.tga item
    Sprite* carNo;                     // 0x234: car_no.tga item
    // 2026-12-16 (iteration 246): was `int unk238;` (Start's player index; Layout prints "%s %i: %s" with it)
    int player;                        // 0x238: the player choosing a car (Start)
    // 2026-12-24 (iteration 348): name ours; inferred from RefreshUnits (0x423b90): the loop's end condition is one inline call, which leaves _Eos a call in
    // the last assignment, as in the original.
    int GetCount() const { return count; }
    int count;                         // 0x23c
    CarMenuEntry* entries;               // 0x240
    int photoFadeStart;  // 0x244
    // 2026-12-16 (iteration 246): was `int unk248;` (Layout cast it to NetRace* for ServiceNetwork)
    NetRace* net;                      // 0x248: the network race (Run), serviced every frame by Frame
    // 2026-12-16 (iteration 246): the chosen car and its two-valued option, read by Game after Start (were GameScreen59E4::SelectedClass / SelectedValue)
    // fakematch: 2026-12-16 (iteration 246 merge): inline accessors kept because Game::StartRace (exact) goes 2456 -> 2444 B with direct member access; no out-of-line copy exists in the binary.
    int SelectedCar() { return cars[carSel[0]].car; }
    int SelectedAutomaticGears() { return automaticGears; }
};


// Ini reader used by StageScreen::LoadCars (ctor 0x405580, dtor 0x4055a0).
// 2026-12-24 (iteration 336): IniFile was the Config (include/rallytrophy.h). Previous lines: commit f36ec135.
// 2026-12-24 (iteration 346): UiItem was a partial copy of the Sprite (include/sprite.h). Previous lines: commit 0a468f49.
#endif
