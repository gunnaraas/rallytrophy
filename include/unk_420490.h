/* Module 1 of range 0x420490-0x4243af (analysis/range-420490.md): body helpers, StageScreen screen, STL stubs. */
#ifndef UNK_420490_H
#define UNK_420490_H
#include <string>
#include "scene_object.h"

// Reciprocal-scale holder at +0x134 of the body (0x420490).
struct ScaleBody {
    BYTE unk0[0x134];
    DWORD scale[3];                    // 0x134
    float inv[3];                      // 0x140
    void SetScale(DWORD x, DWORD y, DWORD z); // 0x420490
};

// Inline vector helpers local to this module (0x4204f0 expands them in place).
struct F3 {
    float x, y, z;
    F3() {}
    F3(float a, float b, float c) { x = a; y = b; z = c; }
    F3 Sub(const F3& o) const { F3 r; r.x = x - o.x; r.y = y - o.y; r.z = z - o.z; return r; }
    F3 Cross(const F3& o) const { F3 r; r.x = y * o.z - z * o.y; r.y = z * o.x - x * o.z; r.z = x * o.y - y * o.x; return r; }
};

// 2026-12-19 (iteration 275): BodyAxis is the CarBody (include/unk_41b9e0.h): axis = CarBody::angVel (0x1d8), pos =
// CarBody::centre (0x224); 0x4204f0 is CarBody::PointVel (src/unk_420490.cpp). Old text:
#if 0
// Body fields read by 0x4204f0 (same object as BodyObject of unk_481390.h).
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

// std::string layouts: StrT keeps its constructor out of line (_Tidy, 0x402700); InlStr builds in place. Both expand
// the destructor inline (reference-count byte in front of the buffer).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class StrT {
public:
    StrT(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~StrT()
    {
        if (ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, res + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, res = 0;
    }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built);             // 0x402700
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

class InlStr {
public:
    InlStr(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; }
    ~InlStr()
    {
        if (ptr == 0) {
        } else if (StrT::Refcnt(ptr) == 0 || StrT::Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, res + 2);
        } else {
            --StrT::Refcnt(ptr);
        }
        ptr = 0, len = 0, res = 0;
    }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

// 2026-12-17 (iteration 262): OutStr and FullStr are no longer used (StageEntry's strings are std::string); retiring them flips
// the reactor FUN_004a2440 (src/winmain.cpp, 0 -> 1973 differing: the symbol count before it), so they stay declared.
// Inline constructor, out-of-line destructor (_Tidy(true), 0x402700).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class OutStr {
public:
    OutStr(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; }
    ~OutStr() { Tidy(true); }
    void Tidy(bool built);             // 0x402700
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
// Out-of-line constructor and destructor (the plain std::string layout).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class FullStr {
public:
    FullStr(const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); }
    ~FullStr() { Tidy(true); }
    void Tidy(bool built);             // 0x402700
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};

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

// One stage entry (0xa8 bytes; ctor 0x421a80, dtor 0x421b80), elements of StageScreen::entries.
class StageEntry {
public:
    StageEntry();                      // 0x421a80
    ~StageEntry();                     // 0x421b80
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
    std::string s0, s1, s2, s3, s4, s5; // 0x00..0x50
    std::string a;                     // 0x60
    std::string b;                     // 0x70
    std::string c;                     // 0x80
    std::string d;                     // 0x90
    // 2026-12-20 (iteration 278): the two photos are Sprites (InfoPhotoWire / InfoPhotoFull and carbook.tga, built in LoadCars and
    // selected with RenderDevice::vf35 in DrawPhoto / DrawBook). Old lines:
#if 0
    Holder2* h0;                       // 0xa0
    Holder1* h1;                       // 0xa4
#endif
    Sprite* h0;                        // 0xa0: InfoPhotoWire.tga (texture2 InfoPhotoFull.tga)
    Sprite* h1;                        // 0xa4: carbook.tga
};

// The StageScreen screen (Game+0x59e4, 0x24c bytes, vtable 0x4e14ac = {dtor 0x420730, Setup, Release, Slot3}).
class StageScreen : public MenuScreen {
public:
    StageScreen();                      // 0x4205e0
    virtual ~StageScreen();             // 0x420730 (deleting form 0x420710)
    virtual void Setup(MenuGame* game);
    virtual void Release();
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
    virtual void Slot3(int unused);
#endif
    virtual void Draw(int unused);
#if 0 // 2026-12-16 (iteration 246): Start ends in a tail call to Layout (`call 0x421fa0; pop esi; pop ebp; ret 0xc`), so it returns Layout()'s result;
      // Game::FUN_00433bc0 / RunNetworkGame pass the game, the player index and the network race (0 in the single-player front end)
    void Start(DWORD game, int a, int b); // 0x421e30: build the car list, then lay it out
#endif
    int Start(MenuGame* game, int index, NetRace* race); // 0x421e30: build the car list, then lay it out; -1 on back (Layout's result)
    int Layout();                      // 0x421fa0: 1 once a car is chosen, -1 on back/quit
    int Fun_004242a0(int car);          // 0x4242a0 (reads only its stack argument)
    void RefreshUnits();               // 0x423b90: rewrite the four car-info strings of every entry in the chosen units
    void LoadCars();                   // 0x420db0: read the per-car info.ini files and load the photo sprites
    void Free();                       // 0x421d00: release the stage entries and the item rectangles
    void LoadLayout();                 // 0x422fc0: hit rectangles from data/menu/carmenu.ini
    void DrawPhoto(StageEntry* e, int flag); // 0x423670
    void DrawBook(StageEntry* e, int flag);  // 0x4239c0

    StrT title;                        // 0x20
    BYTE unk30[0x14];
    std::string names[8];              // 0x44: eh vector ctor 0x4c11f4
    InlStr strA;                       // 0xc4
    InlStr strB;                       // 0xd4
    InlStr strC;                       // 0xe4
    std::string pair[2];               // 0xf4
    InlStr strD;                       // 0x114
    int carSel[2];                     // 0x124: selected index, number of listed cars
    struct { int car; int flag; } list[32]; // 0x12c: car id and availability flag

    int pairIndex;                     // 0x22c: index into pair[] (two-valued option of the chosen car)
    // 2026-12-20 (iteration 278): Sprites (see StageEntry::h0). Old lines:
#if 0
    Holder1* carBookNo;                // 0x230: carbook_no.tga item
    Holder1* carNo;                    // 0x234: car_no.tga item
#endif
    Sprite* carBookNo;                 // 0x230: carbook_no.tga item
    Sprite* carNo;                     // 0x234: car_no.tga item
    // 2026-12-16 (iteration 246): was `int unk238;` (Start's player index; Layout prints "%s %i: %s" with it)
    int player;                        // 0x238: the player choosing a car (Start)
    int count;                         // 0x23c
    StageEntry* entries;               // 0x240
    int unk244;
    // 2026-12-16 (iteration 246): was `int unk248;` (Layout cast it to NetRace* for ServiceNetwork)
    NetRace* net;                      // 0x248: the network race (Start), serviced every frame by Layout
    // 2026-12-16 (iteration 246): the chosen car and its two-valued option, read by Game after Start (were GameScreen59E4::SelectedClass / SelectedValue)
    // fakematch: 2026-12-16 (iteration 246 merge): inline accessors kept because Game::StartRace (exact) goes 2456 -> 2444 B with direct member access; no out-of-line copy exists in the binary.
    int SelectedCar() { return list[carSel[0]].car; }
    int SelectedPair() { return pairIndex; }
};


// Ini reader used by StageScreen::LoadCars (ctor 0x405580, dtor 0x4055a0).
struct IniFile {
    BYTE unk0[0x14];
    IniFile();                         // 0x405580
    ~IniFile();                        // 0x4055a0
    void Open(const char* tbl, int n); // 0x4076c0
    const char* GetStr(const char* key); // 0x408170
    int Find(const char* key);         // 0x407d50 (value text lands in the shared number buffer, see ReadValue)
    bool Load(const char* path, bool a, bool b, int c); // 0x406ce0
};
// UI sprite item (0xa0 bytes, ctor 0x4a8580): texture handles at +0/+4, fixed colour/flag words.
// 2026-12-20 (iteration 278): a view of the Sprite (0xd4 bytes: tex[0] / tex[1] = texture / texture2, f[i] the word at 8 + 4 * i), kept
// for StageScreen::LoadCars 0x420db0 only (see the note there: typed through the Sprite it is 1 byte off).
struct UiItem {
    DWORD tex[2];
    DWORD f[0x26];
    BYTE pad[0x34];
    UiItem();                          // 0x4a8580
};
#endif
