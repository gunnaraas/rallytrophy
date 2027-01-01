// The car selection screen and one of its listed cars.
#ifndef CAR_SELECT_MENU_H
#define CAR_SELECT_MENU_H
#include <string>
#include "scene_object.h"

#include "hud_pair.h"

#include "menu_point.h"
// One listed car (0xa8 bytes): the texts and pictures from data/cars/car_<N>. The elements of CarSelectMenu::entries.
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

// The car selection screen (data/menu/carmenu.ini; Game+0x59e4, 0x24c bytes, vtable 0x4e14ac).
class CarSelectMenu : public MenuScreen {
public:
    CarSelectMenu();                      // 0x4205e0
    virtual ~CarSelectMenu();             // 0x420730 (deleting form 0x420710)
    virtual void Setup(Game* game);
    virtual void Release();             // 0x421d00: release the car entries and the item rectangles
    virtual void Draw(int unused) {}
    int Run(Game* game, int index, NetRace* race);   // 0x421e30: builds the car list, then runs the screen;
                                                     // returns the result of Frame
    int Frame();                       // 0x421fa0: 1 once a car is chosen, -1 on back/quit
    int IsOddCar(int car);              // 0x4242a0: 1 for the odd car numbers
    void RefreshUnits();               // 0x423b90: rewrite the four car-info strings of every entry in the chosen units
    void LoadCars();                   // 0x420db0: read the per-car info.ini files and load the photo sprites
    void LoadLayout();                 // 0x422fc0: hit rectangles from data/menu/carmenu.ini
    void DrawPhoto(CarMenuEntry* e, int flag); // 0x423670
    void DrawBook(CarMenuEntry* e, int flag);  // 0x4239c0

    std::string title;                     // 0x20
    MenuPoint unk30;                   // 0x30
    MenuPoint titlePosition;           // 0x38: screen width / 1024 * 32, height / 768 * 16
    int unk40;                         // 0x40: -1 after Setup
    std::string infoLabels[8];         // 0x44
    std::string continueText;            // 0xc4
    std::string carSelectionText;        // 0xd4
    std::string transmissionText;        // 0xe4
    std::string gearboxTexts[2];       // 0xf4
    std::string backText;                // 0x114
    int carSel[2];                     // 0x124: selected index, number of listed cars
    struct { int car; int available; } cars[32]; // 0x12c: car id and availability flag

    int automaticGears;                // 0x22c: 0 / 1: index into gearboxTexts
    Sprite* carBookNo;                 // 0x230: carbook_no.tga item
    Sprite* carNo;                     // 0x234: car_no.tga item
    int player;                        // 0x238: the player choosing a car (Run)
    int count;                         // 0x23c
    CarMenuEntry* entries;               // 0x240
    int photoFadeStart;  // 0x244
    NetRace* net;                      // 0x248: the network race (Run), serviced every frame by Frame
    // The chosen car and its two-valued option, read by Game after Run. The accessors must stay for the match of
    // Game::StartRace.

    int SelectedCar() { return cars[carSel[0]].car; }
    int SelectedAutomaticGears() { return automaticGears; }
};

#endif
