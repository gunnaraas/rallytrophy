// Module 1 of 0x420490-0x4243af: body helpers, StageScreen screen helpers, STL stubs. Types: include/car_select_menu.h.
// Formerly src/unk_420490.cpp.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "text_colors.h"
#include "menu_screen.h"
#include "car_select_menu.h"
#include "profile_names.h"
// 2026-12-16 (iteration 248): MenuGame is Game: the game object's members are read through include/unk_4303e0.h (and its prerequisites).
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
// 2026-12-15 (iteration 199): ProfileNamesView moved to include/profile_names.h (it was duplicated in unk_420490.cpp and unk_43d770.cpp).
#include "stage_cell.h"

#include "color.h"
#include "config_type.h"
#include "car_body.h"
#include "game_options.h"

// FUNCTION: RALLYTROPHY 0x420490
// 2026-12-24 (iteration 341): CarBody::SetScale with a Vec3 (was the view ScaleBody with three dwords). Previous lines: commit a8c87605.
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
// CrossAsm must take the result pointer first (inline params get slots in declaration order); returns ScenePoint
// by value.
// History: analysis/history/car_select_menu.md
// 2026-12-19 (iteration 275): CarBody::PointVel, the velocity of a world point: angVel x (point - centre) (BodyAxis retired;
// previous lines `ScenePoint BodyAxis::PointVel(const ScenePoint& point)`, `rel -= pos;`, `float* o = &axis.x;`: commit 495f1c4).
// 2026-12-25 (iteration 350): the velocity is (point - centre) x angVel, as CrossAsm(r, rel, angVel) computes it.
// Callers: the contact code of CarBody (RespBody::Respond 0x41ef60), the wheels (0x46c2c0), the particles (0x47c460).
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
// 2026-12-24 (iteration 340): the copy constructor itself (was Pair::Assign with linker aliases, which VC6's linker ignores).
// 2026-12-24 (iteration 343): it is Vec2's own inline copy constructor (include/vec2.h), called where the inline budget is used up; the stand-in Pair, which made a second
// copy of it (tools/link.py --list folds), is gone. Previous lines: commit 34835ac4.

// 2026-12-24 (iteration 343): the next two are the helpers of std::vector<UIRect*>::insert, which this file expands; were the hand-written Fun_00424320 / Fun_00424350.
// Previous lines: commit 34835ac4.
// FUNCTION: RALLYTROPHY 0x424320
// SYMBOL: ?_Ucopy@?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@IAEPAPAVUIRect@@PBQAV3@0PAPAV3@@Z

// FUNCTION: RALLYTROPHY 0x424350
// SYMBOL: ?_Ufill@?$vector@PAVUIRect@@V?$allocator@PAVUIRect@@@std@@@std@@IAEXPAPAVUIRect@@IABQAV3@@Z

// 2026-12-24: the _$E block is the initialiser of this global colour (wrapper 0x4205a0, ctor thunk 0x4205b0, atexit
// registration 0x4205c0, empty destructor 0x4205d0); the hand-written Fun_004205b0 / Fun_004205c0 are gone.
// Previous lines: commit 0d22901a.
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

// 2026-12-24 (iteration 340): Layout uses std::string and the input and font accessors (the stand-in StagePathText: commit 14e29c31).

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

// 2026-12-15 (iteration 225): CarTex retired: its ctor / Bind (0x4a8030 / 0x4a8350) are Texture::Texture / Texture::Upload (texture.h).
#if 0
struct CarTex {
    BYTE pad[0x68];
    CarTex(const char* name, int flags, int zero); // 0x4a8030
    void Bind(int dev);                            // 0x4a8350
};
#endif
// 2026-12-24 (iteration 346): SetQuad4 and the UiItem view (LoadCars was 1 byte off with the Sprite until every item was written through its member:
// e->h1, carBookNo and carNo without locals, the wire photo through one pointer after its textures) were Sprite::SetColor and the Sprite. Previous lines: commit 0a468f49.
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
// 2026-12-24 (iteration 345): nothing reads this copy.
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
// 2026-12-24 (iteration 348): plain for loops, `entries[i]` and no second path.c_str() (a fakematch line): exact. Previous lines: commit 136fa465.
// History: analysis/history/car_select_menu.md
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
        char num[32]; // 32 again once e is stack-resident (the 2026-11-11 +4 padding compensated for e in a register)
        char buf[256];
        _itoa(i + 1, num, 10);
        std::string dir("data/cars/car_");
        dir += num;
        std::string path(dir);
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);

        // 2026-12-17 (iteration 262): StageEntry's strings are real std::string members (include/unk_420490.h), so the fields are
        // assigned directly; was the S(f) cast view `*(std::string*)&e->f` of the StrT / OutStr / FullStr stand-ins. Bytes
        // unchanged (all 22 functions of the file, StageEntry's constructor and destructor included). Old lines:
#if 0
#define S(f) (*(std::string*)&e->f)
        S(s0) = ini.GetStr("Name");
        S(s1) = ini.GetStr("FullName");
        _itoa(ini.Find("Year"), buf, 10);
        S(s2) = buf;
        _itoa(ini.Find("EngineCyl"), buf, 10);
        S(s3) = buf;
        S(s3) += GetText(0x6f);
        S(s3) += " ";
        _itoa(ini.Find("EngineCC"), buf, 10);
        S(s3) += buf;
        S(s3) += GetText(0x70);
        _itoa(ini.Find("Power"), buf, 10);
        S(s4) = buf;
        S(s4) += " ";
        S(s4) += GetText(0x14);
        if (ini.Find("Transmission") == 0) {
            S(s5) = GetText(0x6d);
        } else {
            S(s5) = GetText(0x6e);
        }
        _itoa(ini.Find("Length"), buf, 10);
        S(a) = buf;
        S(a) += " mm";
        _itoa(ini.Find("Width"), buf, 10);
        S(b) = buf;
        S(b) += " mm";
        _itoa(ini.Find("Height"), buf, 10);
        S(c) = buf;
        S(c) += " mm";
        _itoa(ini.Find("Weight"), buf, 10);
        S(d) = buf;
        S(d) += " Kg";
#undef S
#endif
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
// A plain `delete holder` (holder destructor 0x4a86d0 out of line): a null h0 skips the whole entry.
// h1 is freed inside the `if (e->h0)` block; each holder member is read through e->, not cached.
// History: analysis/history/car_select_menu.md
void CarSelectMenu::Release()
{
    if (m_state == 0)
        return;
    for (int i = 0; i < count; i++) {
        CarMenuEntry* e = &entries[i];
        if (e->photo != 0) {
            // 2026-12-20 (iteration 278): the textures of the Sprites (previous lines `delete e->h0->a;` / `delete e->h0->b;` /
            // `delete e->h1->a;`: commit d3332be).
            delete e->photo->texture;
            delete e->photo->texture2;
            delete e->photo;
            delete e->book->texture;
            delete e->book;
        }
    }
    delete[] entries;
    // 2026-12-20 (iteration 278): Sprite::texture (previous line `delete carBookNo->a;`: commit d3332be).
    delete carBookNo->texture;
    delete carBookNo;
    carBookNo = 0;
    // 2026-12-20 (iteration 278): Sprite::texture (previous line `delete carNo->a;`: commit d3332be).
    delete carNo->texture;
    delete carNo;
    carNo = 0;
    m_state = 0;
    m_game = 0;
    DeleteItemRects();
}

// 2026-12-16 (iteration 248): DAT_005014e0 (int[]) comes from include/unk_43a390.h now; was declared DWORD[] on the line below.
// 2026-12-24 (iteration 345): the data in the order of the original. Previous place: commit 2ab26e6c.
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
// 2026-12-16 (iteration 246): returns Layout()'s result (the original's tail is `call 0x421fa0; pop esi; pop ebp; ret 0xc`); was
// `void StageScreen::Start(DWORD mask, int a, int b)` with `unk238 = a; unk248 = b; Setup((MenuGame*)mask);` and a plain `Layout();` at the end.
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




// ---- StageScreen::RefreshUnits (0x423b90) and StageScreen::Layout (0x421fa0) ----

// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.
// 2026-12-24 (iteration 342): declarations nothing used removed here. Previous lines: commit 5498de5a.

// One-line std::string helpers used by RefreshUnits for every unit string.
// fakematch: 2026-12-25 (iteration 363, untagged until now): both helpers are ours and serve RefreshUnits only; without SetText 1 byte differs, without AddText it is 1801 bytes long instead of 1800.
static inline void SetText(std::string& s, const char* text) { s = text; }
static inline void AddText(std::string& s, const char* text) { s += text; }

// 2026-12-24 (iteration 345): the constants of this file in the order the original has them in .rdata (0x4e144c..0x4e14ac). Previous lines: commit e4b59d99.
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
// Matches because: the `one` stores sit in both arms of the colour select (cross-jumped back into one tail, so VC6
// cannot hoist them out of the row loop), the colour stores come before the ia/ib float reads, and both row loops
// share the r4 counter (its counts lead the delta slot, so y/sx/sa take the original's frame slots).
// History: analysis/history/car_select_menu.md
int CarSelectMenu::Frame()
{
    float x;
    int exitFlag = 0;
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
        if (net) {   // 2026-12-16 (iteration 246): was `if (unk248) { ((NetRace*)unk248)->ServiceNetwork(); }`
            net->ServiceNetwork();
        }
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            SetLeftPressed(0);
            SetRightPressed(0);
            for (int i = 0; i < 4; i++) {
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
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
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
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
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[4]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[5]->Contains(*g_mouseInput->GetPosition())) {
                delta++;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[6]->Contains(*g_mouseInput->GetPosition())) {
                delta--;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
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
        for (int i = 0; i < 4; i++) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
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
            // fakematch: one counter shared by both row loops (the second loop reuses r4 only for its frame slot)
            // 2026-12-25 (iteration 357): `for (int r4 = 0; ...)` here, used on by the second loop as VC6 allows, is exact too, and likely the original's; tools/ci.py (clang) rejects it.
            int r4;
            for (r4 = 0; r4 < 4; r4++) {
                x = kTextX * sx;
                bool selected = (m_selected == r4);
                Color rc;
                Vec2 one;
                // 2026-12-25 (iteration 357): the scale of the row, passed to its Print calls below, as in the sibling menus. Previous lines: analysis/history/car_select_menu.md.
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
                switch (r4) {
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
            // 2026-12-17 (iteration 262): entry->s1 is a real std::string: c_str() (the same `ptr ? ptr : _Nullstr()` code). Old lines:
#if 0
            if (avail) {
                text->Print(DAT_0056b0ac, K576 * sx, K424 * sy, entry->s1.ptr ? entry->s1.ptr : NullStr::Get(), 0, 1.0f, 1.0f);
            }
#endif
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
            for (r4 = 0; r4 < 4; r4++) {
                // 2026-12-17 (iteration 262): the entry strings are real std::string members (the `(OutStr*)&entry->c` cast and the
                // `ptr ? ptr : NullStr::Get()` reads below became c_str()); bytes unchanged. Old lines:
#if 0
                StrT* v;
                OutStr* u;
#endif
                std::string* v;
                std::string* u;
                x = kInfoLeftX * sx;
                text2->Print(g_renderDevice, x, y, infoLabels[r4].c_str(), 0, 1.0f, 1.0f);
                x = kInfoRightX * sx;
                text2->Print(g_renderDevice, x, y, infoLabels[4 + r4].c_str(), 0, 1.0f, 1.0f);
                switch (r4) {
                case 0: v = &entry->year; u = &entry->length; break;
                case 1: v = &entry->engine; u = &entry->width; break;
#if 0 // 2026-12-17 (iteration 262): old line
                case 2: v = &entry->s4; u = (OutStr*)&entry->c; break;
#endif
                case 2: v = &entry->power; u = &entry->height; break;
                case 3: v = &entry->transmission; u = &entry->weight; break;
                }
                text2->SetScaleX(sa);
                text2->SetScaleY(sb);
                float y2 = kInfoLineStep * sy + y;
                x = (kInfoIndent + kInfoLeftX) * sx;
#if 0 // 2026-12-17 (iteration 262): old lines
                text2->Print(DAT_0056b0ac, x, y2, v->ptr ? v->ptr : NullStr::Get(), 0, 1.0f, 1.0f);
                x = (K25 + K798) * sx;
                text2->Print(DAT_0056b0ac, x, y2, u->ptr ? u->ptr : NullStr::Get(), 0, 1.0f, 1.0f);
#endif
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
                             player + 1, g_options.playerNames[player]); // 2026-12-16 (iteration 246): was unk238 (twice)
                text->SetScale(g_screenScale.x, g_screenScale.y);
            }
            g_game->DrawMenuFrame(1, 2, 0, 0, 1, -1.0f);
            g_game->DrawMenuFrame(4, 1, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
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

#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct C_Point {
    C_Point(const C_Point& other);     // 0x424300
    ~C_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class C_Rect {
public:
    C_Rect(C_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif
// 2026-12-25 (iteration 357): the tag lines of the retired std::string stand-ins are in analysis/history/car_select_menu.md.
// 2026-12-24 (iteration 336): C_String is retired: the real std::string (include/hit_rects.h). Previous lines: commit f36ec135.
// 2026-12-24 (iteration 336): StageInsert / LLVec (unused) are retired. Previous lines: commit f36ec135.

#include "hit_rects.h"

// The vector view that matched the twin TrackSelectMenu::BuildRects 0x4451c0 (tools/twins.py): seven out-of-line
// push_back calls, the eighth expanded.
// 2026-12-24 (iteration 336): C_RectVector is retired: the real std::vector (include/hit_rects.h). Previous lines: commit f36ec135.
// FUNCTION: RALLYTROPHY 0x422fc0
// original: FUN_00422fc0. Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Loads the 8 hit-test rectangles from data/menu/carmenu.ini.
// Same shape as its twin TrackSelectMenu::BuildRects 0x4451c0: PushBack for sites 1-7, PushBackExpanded for the
// 8th, three rect locals.
// History: analysis/history/car_select_menu.md
// 2026-12-24 (iteration 336): real std::string, std::vector push_back and UIRect (include/hit_rects.h). Previous lines: commit f36ec135.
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
// original: FUN_00423670 (thiscall, ret 8). Draws the car photo: the placeholder (+0x234) when flag is 0, else the
// Entry's wire photo (+0xa0) fades in over 800 ms starting 500 ms after the selection time stamp (+0x244).
// Each branch has its own FColor and quad; the time call must be the real timeGetTime import (nothrow, no EH state).
// Widths/heights are pooled float literals shared with game; a literal is loaded second (`left + 417.0f`).
// History: analysis/history/car_select_menu.md
// 2026-12-25 (iteration 357): every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally. The compiler shares them itself; our named copies were what
// made it need the word stores. Previous lines: analysis/history/car_select_menu.md.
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
        // 2026-12-20 (iteration 278): h0 is a Sprite (previous line `DAT_0056b0ac->vf35((Sprite*)e->h0);`: commit d3332be).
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
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    } else {
        FColor color;
        // 2026-12-20 (iteration 278): carNo is a Sprite (previous line `DAT_0056b0ac->vf35((Sprite*)carNo);`: commit d3332be).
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
        // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
        g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
    }
}


// FUNCTION: RALLYTROPHY 0x4239c0
// The widths/heights are float literals (pooled constants shared with game); a literal loads second, so
// `left + 417.0f`.
// History: analysis/history/car_select_menu.md
// 2026-12-25 (iteration 357): every corner has its own products, as in TrackSelectMenu::DrawTrackBook and DrawRally. The compiler shares them itself; our named copies were what
// made it need the word stores. Previous lines: analysis/history/car_select_menu.md.
void CarSelectMenu::DrawBook(CarMenuEntry* e, int flag)
{
    Vec2 pos[4];
    Vec2 uv[4];
    FColor color;
    // 2026-12-20 (iteration 278): the RenderDevice (RaceDeviceSlots retired) (previous line `RaceDeviceSlots* dev = (RaceDeviceSlots*)DAT_0056b0ac;`: commit d3332be).
    RenderDevice* dev = g_renderDevice;
    // 2026-12-20 (iteration 278): RenderDevice::vf35 takes the Sprite (previous line `if (flag) dev->SetTexture(e->h1); else dev->SetTexture(carBookNo);`: commit d3332be).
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
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad(pos, uv, *(Color*)&color, 1.0f, 1.0f);
}
// FUNCTION: RALLYTROPHY 0x423b90
// All four units are plain real std::string code (no hand twins). Assign/append go through the two one-line helpers above.
// 2026-12-24 (iteration 348): the ballast call Bal(1) after the loop (a fakematch) is gone: the one inline call the function needs there is the GetCount of the
// loop's end condition. Previous lines: commit 136fa465.
// History: analysis/history/car_select_menu.md
void CarSelectMenu::RefreshUnits()
{
    int i = 0;
    if (GetCount() <= 0) return;
    CarMenuEntry* list = entries;
    do {
        CarMenuEntry* e = &list[i];
        char buf[32];
        char num[32];
        int v;
        Config ini;
        ini.Define(g_carInfoKeys, 0xb);
        _itoa(i + 1, num, 10);                         // car number i + 1
        std::string dir("data/cars/car_");
        dir += num;
        std::string path(dir);
        path += "/info.ini";
        ini.Load(path.c_str(), true, false, 0);
        // 2026-12-17 (iteration 262): e->field is a real std::string (include/unk_420490.h); was the S(f) cast view. Old lines:
#if 0
#define S(f) (*(std::string*)&e->f)
#define UNIT(field, key, metric, imperial, K)                  \
        { v = ini.Find(key);                                  \
        if (DAT_00501300[0] != 0) v = (int)((float)v * K);    \
        _itoa(v, buf, 10);                             \
        SetText(S(field), buf);                               \
        if (DAT_00501300[0] != 0) { AddText(S(field), " "); AddText(S(field), GetText(imperial)); } \
        else AddText(S(field), GetText(metric)); }
        UNIT(a, "Length", 0x12, 0x13, 0.0393701f)
        UNIT(b, "Width", 0x12, 0x13, 0.0393701f)
        UNIT(c, "Height", 0x12, 0x13, 0.0393701f)
        UNIT(d, "Weight", 0x10, 0x11, 2.2046225f)
#undef UNIT
#undef S
#endif
#define UNIT(field, key, metric, imperial, K)                  \
        { v = ini.GetInt(key);                                  \
        if (g_options.imperialUnits != 0) v = (int)((float)v * K);    \
        _itoa(v, buf, 10);                             \
        SetText(e->field, buf);                               \
        if (g_options.imperialUnits != 0) { AddText(e->field, " "); AddText(e->field, GetText(imperial)); } \
        else AddText(e->field, GetText(metric)); }
        UNIT(length, "Length", 0x12, 0x13, 0.0393701f)
        UNIT(width, "Width", 0x12, 0x13, 0.0393701f)
        UNIT(height, "Height", 0x12, 0x13, 0.0393701f)
        UNIT(weight, "Weight", 0x10, 0x11, 2.2046225f)
#undef UNIT
    } while (++i < GetCount());
}

// FUNCTION: RALLYTROPHY 0x4242a0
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
// 2026-12-25 (iteration 356): std::vector<UIRect*>::operator[], which this file emits; the stand-in PtrArray::At is gone. Previous lines: commit 6ddca828.

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
// 2026-12-24 (iteration 343): StageScreen::Draw is defined in the class (0x4414c0 is the inline copy, tools/link.py --list folds).
