/* Module 1 of range 0x420490-0x4243af (analysis/range-420490.md): body helpers, car selection screen, STL stubs. */
#ifndef CAR_SELECT_MENU_H
#define CAR_SELECT_MENU_H
#include <string>
#include "scene_object.h"

#include "hud_pair.h"

#include "menu_point.h"
// One listed car (0xa8 bytes; ctor 0x421a80, dtor 0x421b80): the texts and pictures from data/cars/car_<N>;
// elements of CarSelectMenu::entries.
class CarMenuEntry {
public:
    CarMenuEntry();                      // 0x421a80
    ~CarMenuEntry();                     // 0x421b80
    std::string name, fullName, year, engine, power, transmission; // 0x00..0x50
    std::string length;                // 0x60
    std::string width;                 // 0x70
    std::string height;                // 0x80
    std::string weight;                // 0x90
    Sprite* photo;                     // 0xa0: InfoPhotoWire.tga (texture2 InfoPhotoFull.tga)
    Sprite* book;                      // 0xa4: carbook.tga
};

// The car selection screen (data/menu/carmenu.ini; Game+0x59e4, 0x24c bytes, vtable 0x4e14ac = {dtor 0x420730, Setup, Release, Slot3}).
class CarSelectMenu : public MenuScreen {
public:
    CarSelectMenu();                      // 0x4205e0
    virtual ~CarSelectMenu();             // 0x420730 (deleting form 0x420710)
    virtual void Setup(Game* game);
    virtual void Release();             // 0x421d00: release the stage entries and the item rectangles
    virtual void Draw(int unused) {}
    int Run(Game* game, int index, NetRace* race);   // 0x421e30: build the car list, then lay it out; -1 on back (Frame's result)
    int Frame();                       // 0x421fa0: 1 once a car is chosen, -1 on back/quit
    int IsOddCar(int car);              // 0x4242a0 (reads only its stack argument)
    void RefreshUnits();               // 0x423b90: rewrite the four car-info strings of every entry in the chosen units
    void LoadCars();                   // 0x420db0: read the per-car info.ini files and load the photo sprites
    void LoadLayout();                 // 0x422fc0: hit rectangles from data/menu/carmenu.ini
    void DrawPhoto(CarMenuEntry* e, int flag); // 0x423670
    void DrawBook(CarMenuEntry* e, int flag);  // 0x4239c0

    std::string title;                     // 0x20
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
    Sprite* carBookNo;                 // 0x230: carbook_no.tga item
    Sprite* carNo;                     // 0x234: car_no.tga item
    int player;                        // 0x238: the player choosing a car (Run)
    // Name ours; inferred from RefreshUnits (0x423b90): the loop's end condition is one inline call, which leaves _Eos a call in
    // the last assignment, as in the original.
    int GetCount() const { return count; }
    int count;                         // 0x23c
    CarMenuEntry* entries;               // 0x240
    int photoFadeStart;  // 0x244
    NetRace* net;                      // 0x248: the network race (Run), serviced every frame by Frame
    // The chosen car and its two-valued option, read by Game after Run. Inline accessors as in the original: with the members
    // themselves Game::StartRace 0x433220 is 860 instruction lines off and 0x433bc0 281.
    int SelectedCar() { return cars[carSel[0]].car; }
    int SelectedAutomaticGears() { return automaticGears; }
};

#endif
