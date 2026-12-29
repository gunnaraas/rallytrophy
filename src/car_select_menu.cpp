// CarBody::SetScale and PointVel, and the car selection screen CarSelectMenu (0x420490-0x4243af). Types: include/car_select_menu.h.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "car_select_menu.h"
#include "profile_names.h"
#include "service_menu.h"
#include "slot_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "hud_prims.h"
#include "game.h"
#include "input_state.h"
#include "stage_cell.h"

#include "color.h"
#include "config_type.h"
#include "car_body.h"
#include "game_options.h"

// FUNCTION: RALLYTROPHY 0x420490
void CarBody::SetScale(Vec3 s)
{
    scale = s;
    scaleInv.x = 1.0f / scale.x;
    scaleInv.y = 1.0f / scale.y;
    scaleInv.z = 1.0f / scale.z;
}

// Inline x87 cross helper (same shape as PlaceCross in stage_sounds.cpp): pointer args land in ebp slots.
inline void CrossAsm(float* cresult, const float* ca, const float* cb)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

// FUNCTION: RALLYTROPHY 0x4204f0
// CrossAsm must take the result pointer first (inline params get slots in declaration order); returns Vec3
// by value.
// History: analysis/history/car_select_menu.md
// CarBody::PointVel, the rotational part of the velocity of a world point: (point - centre) x angVel, as CrossAsm(r, rel, angVel)
// computes it. The callers add the velocity of the body themselves.
// Callers: the contact code of CarBody (CarBody::Respond 0x41ef60), the wheels (0x46c2c0), the particles (0x47c460).
Vec3 CarBody::PointVel(const Vec3& point)
{
    Vec3 rel = point;
    rel -= centre;
    Vec3 r;
    CrossAsm(&r.x, &rel.x, &angVel.x);
    return r;
}

// FUNCTION: RALLYTROPHY 0x424300
// SYMBOL: ??0Vec2@@QAE@ABV0@@Z
// Vec2's own inline copy constructor (include/vec2.h), called where the inline budget is used up.

// The next two are the helpers of std::vector<UIRect*>::insert, which this file expands.
// FUNCTION: RALLYTROPHY 0x424320
// SYMBOL: ?_Ucopy@?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@IAEPAPAVUIRect@@PBQAV3@0PAPAV3@@Z

// FUNCTION: RALLYTROPHY 0x424350
// SYMBOL: ?_Ufill@?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@IAEXPAPAVUIRect@@IABQAV3@@Z

// The _$E block is the initialiser of this global colour (wrapper 0x4205a0, ctor thunk 0x4205b0, atexit registration
// 0x4205c0, empty destructor 0x4205d0).
static Color g_opaqueBlack(0xff000000);  // 0x50892c

// FUNCTION: RALLYTROPHY 0x4205a0
// SYMBOL: _$E32

// FUNCTION: RALLYTROPHY 0x4205b0
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x4205c0
// SYMBOL: _$E31

// FUNCTION: RALLYTROPHY 0x4205d0
// SYMBOL: _$E30

// FUNCTION: RALLYTROPHY 0x4205e0
CarSelectMenu::CarSelectMenu()
{
    carSel[0] = 0;
    carSel[1] = 0;
    entries = 0;
    count = 3;
    automaticGears = 1;
}

// FUNCTION: RALLYTROPHY 0x420710
// SYMBOL: ??_GCarSelectMenu@@UAEPAXI@Z

// FUNCTION: RALLYTROPHY 0x420730
CarSelectMenu::~CarSelectMenu()
{
    Release();
}

extern const char* __cdecl GetText(int id);              // string-table lookup

// FUNCTION: RALLYTROPHY 0x4208c0
void CarSelectMenu::Setup(Game* game)
{
    if (m_state) {
        return;
    }
    int width = g_renderDevice->GetWidth();
    int height = g_renderDevice->GetHeight();
    title = GetText(0x65);
    float xs = width * 0.0009765625f;
    float ys = height * 0.0013020834f;
    titlePosition.x = xs * 32.0f;
    unk40 = -1;
    titlePosition.y = ys * 16.0f;
    infoLabels[0] = GetText(0x66);
    infoLabels[1] = GetText(0x67);
    infoLabels[2] = GetText(0x6c);
    infoLabels[3] = GetText(0x47);
    infoLabels[4] = GetText(0x68);
    infoLabels[5] = GetText(0x69);
    infoLabels[6] = GetText(0x6a);
    infoLabels[7] = GetText(0x6b);
    continueText = GetText(0x17);
    backText = GetText(0x18);
    carSelectionText = GetText(0x61);
    transmissionText = GetText(0x62);
    gearboxTexts[0] = GetText(0x63);
    gearboxTexts[1] = GetText(0x64);
    m_game = game;
    m_state = 1;
    LoadCars();
    LoadLayout();
}

static inline void SetItem(Sprite* sprite)
{
    sprite->flags = 2;
    sprite->materialSources = 0xf;
    Sprite::SetColor(sprite->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
    Sprite::SetColor(sprite->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
    sprite->srcBlend = 5;
    sprite->destBlend = 6;
    sprite->alphaOp = 2;
}
extern "C" char* __cdecl _itoa(int v, char* buf, int radix);
// Nothing reads this copy.
static char s_digits[] = "0123456789";  // 0x4f6068
ConfigKey g_carInfoKeys[11] = {   // 0x4f6078
    { "Name", CONFIG_STRING },
    { "FullName", CONFIG_STRING },
    { "Year", CONFIG_INT },
    { "EngineCyl", CONFIG_INT },
    { "EngineCC", CONFIG_INT },
    { "Power", CONFIG_INT },
    { "Transmission", CONFIG_INT },
    { "Length", CONFIG_INT },
    { "Width", CONFIG_INT },
    { "Height", CONFIG_INT },
    { "Weight", CONFIG_INT },
};

// FUNCTION: RALLYTROPHY 0x420db0
// History: analysis/history/car_select_menu.md
// Reads info.ini of every car (data/cars/car_<N>) into the texts of its entry and loads its pictures.
void CarSelectMenu::LoadCars()
{
    entries = new CarMenuEntry[count];
    for (int k = 0; k < count; k++) {
        entries[k].photo = 0;
        entries[k].book = 0;
    }
    for (int i = 0; i < count; i++) {
        CarMenuEntry* e = &entries[i];
        Config ini;
        ini.Define(g_carInfoKeys, 0xb);
        char num[32]; // sized to the original frame
        char buf[256];
        _itoa(i + 1, num, 10);
        std::string dir("data/cars/car_");
        dir += num;
        std::string path(dir);
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);

        e->name = ini.GetString("Name");
        e->fullName = ini.GetString("FullName");
        _itoa(ini.GetInt("Year"), buf, 10);
        e->year = buf;
        _itoa(ini.GetInt("EngineCyl"), buf, 10);
        e->engine = buf;
        e->engine += GetText(0x6f);
        e->engine += " ";
        _itoa(ini.GetInt("EngineCC"), buf, 10);
        e->engine += buf;
        e->engine += GetText(0x70);
        _itoa(ini.GetInt("Power"), buf, 10);
        e->power = buf;
        e->power += " ";
        e->power += GetText(0x14);
        if (ini.GetInt("Transmission") == 0) {
            e->transmission = GetText(0x6d);
        } else {
            e->transmission = GetText(0x6e);
        }
        _itoa(ini.GetInt("Length"), buf, 10);
        e->length = buf;
        e->length += " mm";
        _itoa(ini.GetInt("Width"), buf, 10);
        e->width = buf;
        e->width += " mm";
        _itoa(ini.GetInt("Height"), buf, 10);
        e->height = buf;
        e->height += " mm";
        _itoa(ini.GetInt("Weight"), buf, 10);
        e->weight = buf;
        e->weight += " Kg";
        e->photo = new Sprite;
        Sprite* wire = e->photo;
        path = dir + "/InfoPhotoWire.tga";
        wire->texture = new Texture(path.c_str(), 0x841, 0);
        wire->texture->Upload(g_renderDevice);
        path = dir + "/InfoPhotoFull.tga";
        wire->texture2 = new Texture(path.c_str(), 0x841, 0);
        wire->texture2->Upload(g_renderDevice);
        Sprite::SetColor(wire->diffuse, 1.0f, 1.0f, 1.0f, 1.0f);
        Sprite::SetColor(wire->emissive, 1.0f, 1.0f, 1.0f, 1.0f);
        Sprite::SetColor(wire->ambient, 0.0f, 0.0f, 0.0f, 0.0f);
        wire->effect = 0x10;
        wire->flags = 2;
        wire->srcBlend = 5;
        wire->destBlend = 6;
        wire->materialSources = 0xf;
        Sprite::SetColor(wire->specular, 0.0f, 0.0f, 0.0f, 0.0f);
        e->book = new Sprite;
        path = dir + "/carbook.tga";
        e->book->texture = new Texture(path.c_str(), 0x841, 0);
        e->book->texture->Upload(g_renderDevice);
        SetItem(e->book);
    }
    carBookNo = new Sprite;
    carBookNo->texture = new Texture("data/menu/carbook_no.tga", 0x841, 0);
    carBookNo->texture->Upload(g_renderDevice);
    SetItem(carBookNo);
    carNo = new Sprite;
    carNo->texture = new Texture("data/menu/car_no.tga", 0x841, 0);
    carNo->texture->Upload(g_renderDevice);
    SetItem(carNo);
}

// FUNCTION: RALLYTROPHY 0x421a80
CarMenuEntry::CarMenuEntry()
{
}

// FUNCTION: RALLYTROPHY 0x421b80
CarMenuEntry::~CarMenuEntry()
{
}

// FUNCTION: RALLYTROPHY 0x421d00
// A plain `delete` of the sprites (Sprite destructor 0x4a86d0 out of line): a null photo skips the whole entry.
// book is freed inside the `if (e->photo)` block; each member is read through e->, not cached.
// History: analysis/history/car_select_menu.md
void CarSelectMenu::Release()
{
    if (m_state == 0)
        return;
    for (int i = 0; i < count; i++) {
        CarMenuEntry* e = &entries[i];
        if (e->photo != 0) {
            delete e->photo->texture;
            delete e->photo->texture2;
            delete e->photo;
            delete e->book->texture;
            delete e->book;
        }
    }
    delete[] entries;
    delete carBookNo->texture;
    delete carBookNo;
    carBookNo = 0;
    delete carNo->texture;
    delete carNo;
    carNo = 0;
    m_state = 0;
    m_game = 0;
    DeleteItemRects();
}

// The data is in the order of the original.
ConfigKey g_carMenuKeys[16] = {   // 0x4f60d0
    { "CarSelectionText_UpperLeft", CONFIG_VECTOR2 },
    { "CarSelectionText_LowerRight", CONFIG_VECTOR2 },
    { "TransmissionSelectionText_UpperLeft", CONFIG_VECTOR2 },
    { "TransmissionSelectionText_LowerRight", CONFIG_VECTOR2 },
    { "ContinueText_UpperLeft", CONFIG_VECTOR2 },
    { "ContinueText_LowerRight", CONFIG_VECTOR2 },
    { "BackText_UpperLeft", CONFIG_VECTOR2 },
    { "BackText_LowerRight", CONFIG_VECTOR2 },
    { "CarSelectionArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "CarSelectionArrow1_LowerRight", CONFIG_VECTOR2 },
    { "CarSelectionArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "CarSelectionArrow2_LowerRight", CONFIG_VECTOR2 },
    { "TransmissionSelectionArrow1_UpperLeft", CONFIG_VECTOR2 },
    { "TransmissionSelectionArrow1_LowerRight", CONFIG_VECTOR2 },
    { "TransmissionSelectionArrow2_UpperLeft", CONFIG_VECTOR2 },
    { "TransmissionSelectionArrow2_LowerRight", CONFIG_VECTOR2 },
};
extern int g_carOrder[];  // 0x4f6150

// FUNCTION: RALLYTROPHY 0x421e30
// Shift loop is a counted `for (k = 0; k < car; k++)` so sel stays in edx; the head reads the globals directly.
// Head is an else-if chain with mode != 3 first.
// History: analysis/history/car_select_menu.md
// Lists the cars the player may choose, then runs the screen. Cars that are not unlocked are listed as unavailable when their index is even
// and left out when it is odd. Returns Frame()'s result (the original's tail is `call 0x421fa0; pop esi; pop ebp; ret 0xc`).
int CarSelectMenu::Run(Game* game, int index, NetRace* race)
{
    player = index;
    net = race;
    Setup(game);
    int i = 0;
    DWORD sel = g_unlocks.cars;
    if (g_race.arcadeMode != 0 && g_race.networkGame == 0) sel = g_unlocks.arcadeCars;
    if (g_race.networkGame != 0) {
        sel &= g_unlocks.availableCars[g_options.availableCars];
    } else if (g_race.gameMode != MODE_TIME_TRIAL) {
        sel &= g_unlocks.carsByDifficulty[g_options.difficulty];
    } else if (!g_unlocks.expert) {
        sel &= g_unlocks.carsByDifficulty[DIFFICULTY_INTERMEDIATE];
    }
    carSel[1] = 0;
    if (0 < count) {
        int* p = g_carOrder;
        do {
            int car = *p;
            DWORD bit = 1;
            for (int k = 0; k < car; k++) bit *= 2;
            if ((sel & bit) != 0) {
                cars[carSel[1]].car = car;
                cars[carSel[1]].available = 1;
                carSel[1]++;
            } else if (car == 0 || car == 2 || car == 4 || car == 6 || car == 8 || car == 10 || car == 12 ||
                       car == 14 || car == 16 || car == 18 || car == 20) {
                cars[carSel[1]].car = car;
                cars[carSel[1]].available = 0;
                carSel[1]++;
            }
            i++;
            p++;
        } while (i < count);
    }
    if (carSel[0] >= carSel[1]) {
        carSel[0] = carSel[1] - 1;
    }
    return Frame();
}
int g_carOrder[22] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 13, 14, 15, 16, 17, 10, 11, 18, 19, 20, 21};  // 0x4f6150: car index per place in the menu

// ---- CarSelectMenu::RefreshUnits (0x423b90) and CarSelectMenu::Frame (0x421fa0) ----

// The constants of this file in the order the original has them in .rdata (0x4e144c..0x4e14ac).
static const float kTitleX = 54.0f;  // title position; the original has a second 54.0f pool entry for it (0x4e144c)
static const float kTitleY = 142.0f;  // 0x4e1450
static const float kFirstRowY = 262.0f;  // 0x4e1454
static const float kRowStep = 42.0f;  // 0x4e1458
static const float kTextX = 54.0f;  // 0x4e145c
static const float kTransmissionX = 250.0f;  // 0x4e1460
static const float kCounterX = 350.0f;  // 0x4e1464
static const float kCarNameX = 576.0f;  // 0x4e1468
static const float kCarNameY = 424.0f;  // 0x4e146c
static const float kInfoLeftX = 575.0f;  // 0x4e1470
static const float kInfoRightX = 798.0f;  // 0x4e1474
static const float kInfoY = 450.0f;  // 0x4e1478
static const float kInfoRowStep = 48.0f;  // 0x4e147c
static const float kInfoIndent = 25.0f;  // 0x4e1480
static const float kInfoLineStep = 15.0f;  // 0x4e1484
static const float kPhotoX = 552.0f;   // 0x004e1488
static const float kPhotoY = 146.0f;   // 0x004e148c
static const float kBookX = 541.0f;   // 0x004e1490
static const float kBookY = 413.0f;   // 0x004e1494
static const float kBackY = 610.0f;  // 0x4e1498
static const float kTransmissionWidth = 230.0f;  // 0x4e149c
static const float kCounterWidth = 130.0f;  // 0x4e14a0
static const float kPhotoFadeTime = 800.0f;   // 0x004e14a4
static const float kPhotoFadeDelay = 500.0f;   // 0x004e14a8
// FUNCTION: RALLYTROPHY 0x421fa0
// The loop of the screen: input, drawing, until a car is chosen (1) or the player goes back or quits (-1).
// Matches because: the `one` stores sit in both arms of the colour select (cross-jumped back into one tail, so VC6
// cannot hoist them out of the row loop), the colour stores come before the ia/ib float reads, and all loops
// share the counter i (its references lead those of delta, so y/sx/sa take the original's frame slots).
// History: analysis/history/car_select_menu.md
int CarSelectMenu::Frame()
{
    float x;
    int exitFlag = 0;
    int i;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int done = 0;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text2 = m_game->rankText;
    WrappedGlyphFont* text = m_game->smallText;
    RefreshUnits();
    photoFadeStart = timeGetTime();
    int first = 1;
    int avail0 = IsOddCar(cars[carSel[0]].car);
    int avail = cars[carSel[0]].available;
    RenderDevice* wait = 0;
    while (PumpMessages((int)wait) && !exitFlag && !done) {
        if (net) {
            net->ServiceNetwork();
        }
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            SetLeftPressed(0);
            SetRightPressed(0);
            for (i = 0; i < 4; i++) {
                if (m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                    m_selected = i;
                }
            }
        }
        if (!g_renderDevice->m_active) {
            wait = g_renderDevice;
            continue;
        }
        wait = 0;
        if (GetKeyPressed(VK_RETURN)) {
                        if (m_selected == 2) {
                if (avail) {
                    m_game->Play(1);
                    done = 1;
                    continue;
                }
                m_game->Play(3);
            }
            if (m_selected == 3) {
                exitFlag = 1;
                continue;
            }
        }
        if (GetKeyPressed(VK_ESCAPE)) {
            exitFlag = 1;
            continue;
        }
        int dir = 0;
        if (GetKeyPressed(VK_DOWN)) {
            dir = 1;
        }
        if (GetKeyPressed(VK_UP)) {
            dir--;
        }
        if (dir != 0) {
            m_selected += dir;
            int sel = m_selected;
            m_game->Play(0);
            if (sel < 0) {
                m_selected = 0;
            } else if (sel >= 4) {
                m_selected = 3;
            }
            int cx = (int)(m_items[m_selected]->GetTopLeft().x + (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f);
            int cy = (int)(m_items[m_selected]->GetTopLeft().y + (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f);
            Vec2 p((float)cx * sx, (float)cy * sy);
            g_mouseInput->SetPosition(&p);
        }
        int delta = 0;
        if (GetKeyPressed(VK_LEFT)) {
            delta = -1;
        }
        if (GetKeyPressed(VK_RIGHT)) {
            delta++;
        }
        if (GetLeftPressed()) {
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                delta++;
            }
            if (m_items[6]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            if (m_items[7]->Contains(*g_mouseInput->GetPosition())) {
                delta++;
            }
            if (m_selected == 2) {
                if (avail) {
                    m_game->Play(1);
                    done = 1;
                    continue;
                }
                m_game->Play(3);
            }
            if (m_selected == 3) {
                exitFlag = 1;
                continue;
            }
        }
        if (delta != 0) {
            switch (m_selected) {
            case 0: {
                int cnt = carSel[1];
                if (delta + carSel[0] < cnt && delta + carSel[0] >= 0) {
                    photoFadeStart = timeGetTime();
                }
                AdjustValue(&carSel[0], delta, 0, cnt - 1);
                avail0 = IsOddCar(cars[carSel[0]].car);
                avail = cars[carSel[0]].available;
                break;
            }
            case 1:
                if (avail) {
                    AdjustValue(&automaticGears, delta, 0, 1);
                } else {
                    m_game->Play(3);
                }
                break;
            }
        }
        for (i = 0; i < 4; i++) {
            if (m_selected != i && m_items[i]->Contains(*g_mouseInput->GetPosition())) {
                m_selected = i;
                m_game->Play(0);
            }
        }
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->EnableLights(0);
            m_game->Update();
            m_game->DrawVideo(0);
            text->SetScaleX(g_screenScale.x + g_screenScale.x);
            text->SetColorObj(Color(TextColors::title.value));
            text->SetScaleY(g_screenScale.y + g_screenScale.y);
            text->Print(g_renderDevice, kTitleX * g_screenScale.x, kTitleY * g_screenScale.y, GetText(0x65), 0, 1.0f, 1.0f);
            CarMenuEntry* entry = &entries[cars[carSel[0]].car];
            text->SetScale(g_screenScale.x, g_screenScale.y);
            DrawPhoto(entry, avail);
            DrawBook(entry, avail);
            float y = kFirstRowY * sy;
            for (i = 0; i < 4; i++) {
                x = kTextX * sx;
                bool selected = (m_selected == i);
                Color rc;
                Vec2 one;
                // The scale of the row, passed to its Print calls below, as in the sibling menus.
                if (selected) {
                    rc = Color(TextColors::selected.value);
                    one.x = 1.0f;
                    one.y = 1.0f;
                } else {
                    rc = Color(TextColors::item.value);
                    one.x = 1.0f;
                    one.y = 1.0f;
                }
                text->SetColorObj(rc);
                std::string s;
                switch (i) {
                case 0: {
                    text->Print(g_renderDevice, x, y, carSelectionText.c_str(), 0, one.x, one.y);
                    x = kCounterX * sx;
                    char buf[32];
                    _itoa(carSel[0] + 1, buf, 10);
                    s = buf;
                    s += "/";
                    int cnt = carSel[1];
                    _itoa(cnt, buf, 10);
                    s += buf;
                    DrawSelector(text, &s, x, y, kCounterWidth * sx, selected, carSel[0], 0, cnt - 1);
                    break;
                }
                case 1: {
                    if (!avail) {
                        text->SetColorObj(Color(TextColors::unavailable.value));
                    }
                    text->Print(g_renderDevice, x, y, transmissionText.c_str(), 0, one.x, one.y);
                    float xa = kTransmissionX * sx;
                    if (!avail) {
                        DrawSpinner(text, &gearboxTexts[automaticGears], xa, y, kTransmissionWidth * sx, 1, TextColors::unavailable, 0, 0, 0);
                    } else {
                        DrawSelector(text, &gearboxTexts[automaticGears], xa, y, kTransmissionWidth * sx, selected, automaticGears, 0, 1);
                    }
                    break;
                }
                case 2:
                    if (!avail) {
                        text->SetColorObj(Color(TextColors::unavailable.value));
                    }
                    y = kRowStep * sy + y;
                    text->Print(g_renderDevice, x, y, continueText.c_str(), 0, one.x, one.y);
                    if (!selected) text->SetColorObj(Color(TextColors::item.value)); else text->SetColorObj(Color(TextColors::selected.value));
                    break;
                case 3:
                    y = kBackY * sy;
                    x = kTextX * sx;
                    text->Print(g_renderDevice, x, y, backText.c_str(), 0, one.x, one.y);
                    break;
                }
                y = kRowStep * sy + y;
            }
            text->SetColorObj(g_opaqueBlack);
            text2->SetColorObj(g_opaqueBlack);
            float ia = text->scaleX;
            float ib = text->scaleY;
            text->SetScaleX(ia * 0.85f);
            text->SetScaleY(ib * 0.85f);
            if (avail) {
                text->Print(g_renderDevice, kCarNameX * sx, kCarNameY * sy, entry->fullName.c_str(), 0, 1.0f, 1.0f);
            }
            if (avail0) {
                text->SetColor(ColorArg(0xff740000));
                text->Print(g_renderDevice, 760.0f * sx - text->GetWidth(GetText(0x71), 0) * 0.5f, 633.0f * sy,
                            GetText(0x71), 0, 1.0f, 1.0f);
            }
            y = kInfoY * sy;
            text->SetScaleX(ia);
            text->SetScaleY(ib);
            float sa = ia * 1.25f;
            float sb = ib * 1.25f;
            for (i = 0; i < 4; i++) {
                std::string* v;
                std::string* u;
                x = kInfoLeftX * sx;
                text2->Print(g_renderDevice, x, y, infoLabels[i].c_str(), 0, 1.0f, 1.0f);
                x = kInfoRightX * sx;
                text2->Print(g_renderDevice, x, y, infoLabels[4 + i].c_str(), 0, 1.0f, 1.0f);
                switch (i) {
                case 0: v = &entry->year; u = &entry->length; break;
                case 1: v = &entry->engine; u = &entry->width; break;
                case 2: v = &entry->power; u = &entry->height; break;
                case 3: v = &entry->transmission; u = &entry->weight; break;
                }
                text2->SetScaleX(sa);
                text2->SetScaleY(sb);
                float y2 = kInfoLineStep * sy + y;
                x = (kInfoIndent + kInfoLeftX) * sx;
                text2->Print(g_renderDevice, x, y2, v->c_str(), 0, 1.0f, 1.0f);
                x = (kInfoIndent + kInfoRightX) * sx;
                text2->Print(g_renderDevice, x, y2, u->c_str(), 0, 1.0f, 1.0f);
                y = kInfoRowStep * sy + y;
                text2->SetScaleX(ia);
                text2->SetScaleY(ib);
            }
            if (g_options.playerCount > 1) {
                text->SetScale(g_screenScale.x * 0.75f, g_screenScale.y * 0.75f);
                text->SetColorObj(Color(0x99000000));
                text->Printf(g_renderDevice, g_screenScale.x * 58.0f, g_screenScale.y * 184.0f, "%s %i: %s", GetText(0x94),
                             player + 1, g_options.playerNames[player]);
                text->SetScale(g_screenScale.x, g_screenScale.y);
            }
            g_game->DrawMenuFrame(1, 2, 0, 0, 1, -1.0f);
            g_game->DrawMenuFrame(4, 1, 0, 1, 1, -1.0f);
            DrawCursor(*g_mouseInput->GetPosition());
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        SetLeftPressed(0);
        SetRightPressed(0);
    }
    int ret = 1;
    if (exitFlag || GetQuitRequested()) {
        ret = -1;
        m_game->Play(2);
    }
    return ret;
}

// ---- 0x422fc0 / 0x423670 / 0x4239c0 ----
#include <string.h>
#include <vector>
#include <windows.h>
#include <mmsystem.h>

#include "hit_rects.h"

// FUNCTION: RALLYTROPHY 0x422fc0
// Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Same shape as its twin TrackSelectMenu::BuildRects 0x4451c0: seven out-of-line push_back calls, the eighth expanded; three
// rect locals.
// History: analysis/history/car_select_menu.md
void CarSelectMenu::LoadLayout()
{
    Config config;
    UIRect* rect;
    UIRect* arrow1;
    UIRect* arrow2;
    config.Define(g_carMenuKeys, 0x10);
    std::string filename("data/menu/carmenu.ini");
    config.Load(filename.c_str(), true, false, 0);
    ADD_HIT_RECT(rect, m_items, "CarSelectionText");
    ADD_HIT_RECT(rect, m_items, "TransmissionSelectionText");
    ADD_HIT_RECT(rect, m_items, "ContinueText");
    ADD_HIT_RECT(rect, m_items, "BackText");
    ADD_HIT_RECT(arrow1, m_items, "CarSelectionArrow1");
    ADD_HIT_RECT(arrow2, m_items, "CarSelectionArrow2");
    ADD_HIT_RECT(rect, m_items, "TransmissionSelectionArrow1");
    ADD_HIT_RECT(rect, m_items, "TransmissionSelectionArrow2");
}

// A colour built from four float channels (each converted to a byte), with an empty destructor.
struct FColor {
    BYTE c[4];
    // The original converts through inline fld/fistp, not __ftol.
    void Set(int i, float v)
    {
        int n;
        __asm {
            fld v
            fistp n
        }
        c[i] = (BYTE)n;
    }
    FColor(float cb, float cg, float cr, float ca) { Set(0, cb); Set(1, cg); Set(2, cr); Set(3, ca); }
    FColor(float f) { Set(0, 255.0f); Set(1, 255.0f); Set(2, 255.0f); Set(3, f * 255.0f); }
    FColor() { Set(0, 255.0f); Set(1, 255.0f); Set(2, 255.0f); Set(3, 255.0f); }
    ~FColor() {}
};

// FUNCTION: RALLYTROPHY 0x423670
// Draws the car photo: the placeholder (carNo) when flag is 0, else the entry's photo, where the wire drawing
// fades to the full picture over 800 ms, starting 500 ms after the car was selected (photoFadeStart).
// Each branch has its own FColor and quad; the time call must be the real timeGetTime import (nothrow, no EH state).
// Widths/heights are pooled float literals shared with game; a literal is loaded second (`left + 417.0f`).
// History: analysis/history/car_select_menu.md
// Every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally: the compiler shares them itself
// (named copies made it need the word stores).
void CarSelectMenu::DrawPhoto(CarMenuEntry* e, int flag)
{
    Vec2 pos[4];
    Vec2 uv[4];
    if (flag) {
        float fade = ((float)timeGetTime() - ((float)photoFadeStart + kPhotoFadeDelay)) / kPhotoFadeTime;
        if (fade > 1.0f) {
            fade = 1.0f;
        } else if (fade < 0.0f) {
            fade = 0.0f;
        }
        FColor color(fade);
        g_renderDevice->SetMaterial(e->photo);
        pos[0].x = kPhotoX * g_screenScale.x;
        pos[0].y = kPhotoY * g_screenScale.y;
        pos[1].x = (kPhotoX + 417.0f) * g_screenScale.x;
        pos[1].y = kPhotoY * g_screenScale.y;
        pos[2].x = (kPhotoX + 417.0f) * g_screenScale.x;
        pos[2].y = (kPhotoY + 256.0f) * g_screenScale.y;
        pos[3].x = kPhotoX * g_screenScale.x;
        pos[3].y = (kPhotoY + 256.0f) * g_screenScale.y;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    } else {
        FColor color;
        g_renderDevice->SetMaterial(carNo);
        pos[0].x = kPhotoX * g_screenScale.x;
        pos[0].y = kPhotoY * g_screenScale.y;
        pos[1].x = (kPhotoX + 417.0f) * g_screenScale.x;
        pos[1].y = kPhotoY * g_screenScale.y;
        pos[2].x = (kPhotoX + 417.0f) * g_screenScale.x;
        pos[2].y = (kPhotoY + 256.0f) * g_screenScale.y;
        pos[3].x = kPhotoX * g_screenScale.x;
        pos[3].y = (kPhotoY + 256.0f) * g_screenScale.y;
        uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
        uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    }
}

// FUNCTION: RALLYTROPHY 0x4239c0
// Draws the page of the car book: of this car, or the one for a car that is not available when flag is 0.
// The widths/heights are float literals (pooled constants shared with game); a literal loads second, so
// `left + 417.0f`.
// History: analysis/history/car_select_menu.md
// Every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally: the compiler shares them itself
// (named copies made it need the word stores).
void CarSelectMenu::DrawBook(CarMenuEntry* e, int flag)
{
    Vec2 pos[4];
    Vec2 uv[4];
    FColor color;
    RenderDevice* dev = g_renderDevice;
    if (flag) dev->SetMaterial(e->book); else dev->SetMaterial(carBookNo);
    pos[0].x = kBookX * g_screenScale.x;
    pos[0].y = kBookY * g_screenScale.y;
    pos[1].x = (kBookX + 512.0f) * g_screenScale.x;
    pos[1].y = kBookY * g_screenScale.y;
    pos[2].x = (kBookX + 512.0f) * g_screenScale.x;
    pos[2].y = (kBookY + 256.0f) * g_screenScale.y;
    pos[3].x = kBookX * g_screenScale.x;
    pos[3].y = (kBookY + 256.0f) * g_screenScale.y;
    uv[3].x = 0.0f; uv[1].y = 0.0f; uv[0].y = 0.0f; uv[0].x = 0.0f;
    uv[1].x = 1.0f; uv[3].y = 1.0f; uv[2].y = 1.0f; uv[2].x = 1.0f;
    g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
}
// FUNCTION: RALLYTROPHY 0x423b90
// Rewrites the length, width, height and weight texts of every entry in the chosen units.
// History: analysis/history/car_select_menu.md
void CarSelectMenu::RefreshUnits()
{
    for (int i = 0; i < count; i++) {
        CarMenuEntry* e = &entries[i];
        char buf[32];
        char num[32];
        Config ini;
        ini.Define(g_carInfoKeys, 0xb);
        _itoa(i + 1, num, 10);
        std::string dir("data/cars/car_");
        dir += num;
        std::string path = dir;
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);
        int v = ini.GetInt("Length");
        if (g_options.imperialUnits)
            v *= 0.0393701f;
        _itoa(v, buf, 10);
        e->length = buf;
        if (g_options.imperialUnits) {
            e->length += " ";
            e->length += GetText(0x13);
        } else
            e->length += GetText(0x12);
        v = ini.GetInt("Width");
        if (g_options.imperialUnits)
            v *= 0.0393701f;
        _itoa(v, buf, 10);
        e->width = buf;
        if (g_options.imperialUnits) {
            e->width += " ";
            e->width += GetText(0x13);
        } else
            e->width += GetText(0x12);
        v = ini.GetInt("Height");
        if (g_options.imperialUnits)
            v *= 0.0393701f;
        _itoa(v, buf, 10);
        e->height = buf;
        if (g_options.imperialUnits) {
            e->height += " ";
            e->height += GetText(0x13);
        } else
            e->height += GetText(0x12);
        v = ini.GetInt("Weight");
        if (g_options.imperialUnits)
            v *= 2.2046225f;
        _itoa(v, buf, 10);
        e->weight = buf;
        if (g_options.imperialUnits) {
            e->weight += " ";
            e->weight += GetText(0x11);
        } else
            e->weight += GetText(0x10);
    }
}

// FUNCTION: RALLYTROPHY 0x4242a0
// 1 for a car with an odd index (menu text 0x71 is then shown), else 0.
// The switch index/jump tables after the function are emitted by the compiler (the original has them too).
// History: analysis/history/car_select_menu.md
int CarSelectMenu::IsOddCar(int car)
{
    int available = 0;
    switch (car) {
    case 1: case 3: case 5: case 7: case 9: case 11:
    case 13: case 15: case 17: case 19: case 21:
        available = 1;
        break;
    }
    return available;
}

// FUNCTION: RALLYTROPHY 0x4242f0
// SYMBOL: ??A?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@QAEAAPAVUIRect@@I@Z
// std::vector<UIRect*>::operator[], which this file emits.

// Empty or one-line members the linker folded with an identical function of another class.
// CarSelectMenu::Draw is defined in the class (0x4414c0 is the inline copy).
