// TrackSelectMenu (0x441370-0x445e7f): the "Select Track" screen. Map: analysis/range-441370.md; class in
// include/unk_441370.h.
// Work groups: TS-A (statics, ctor, dtors, RallyInfo; prefix TA_) and six more.
#include <string>
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_441370.h"
// 2026-12-15 (iteration 241): the record table is read through the Game (was the GameView view): the Game class and its remaining prerequisite headers.
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group TS-A ----
// The file's one static: the black text colour used by DrawDescription (original: 0x441370-0x4413a0).
class TA_Black {
public:
    TA_Black(DWORD argb) { value = argb; }
    ~TA_Black() {}
    DWORD value;
};
TA_Black g_infoTextColor(0xff000000);  // 0x508c14


// ---- from group draft W2 ----
inline int TSB_FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}


// ---- from group draft W3 ----
extern char g_emptyString[];            // global empty text buffer [0x5070b0]

// ---- Group TS-C: Setup ----
// The temporary of `section + "text"` whose destructor the original calls out of line (_Tidy(true), 0x402700).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TC_Tmp {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    ~TC_Tmp() { Tidy(true); }
    void Tidy(bool built);                             // 0x402700
};
TC_Tmp TC_Plus(const std::string* a, const char* b);   // 0x409130 (cdecl, hidden result pointer)
// A VC6 std::string seen through its layout (allocator, pointer, length, reserve). Setup's string operations are
// expanded to different depths (the inline budget runs out part way through the function), so each site is pinned:
// out-of-line assign/append (0x404ba0/0x403ba0), expansions that call _Eos (0x402960) or set the terminator inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TC_Str {
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    void AppendNC(unsigned int n, char c);             // 0x408d10
    void AssignStr(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    void AssignT(const TC_Tmp& x) { AssignStr(*(const std::string*)&x, 0, std::string::npos); }
    static void Xlen();                                // 0x4bd00b
    void AssignA(const char* s) { AssignCall(s, strlen(s)); }
    void AppendA(const char* s) { AppendCall(s, strlen(s)); }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignC(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            len = n;
            ptr[n] = 0;
        }
    }
    void AppendD(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
};
#define TC_S(x) (*(TC_Str*)&(x))

// A std::string constructed from a literal with the out-of-line _Tidy (0x402700) and assign(const char*, n)
// (0x404ba0); its destructor is expanded inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TC_Local {
    TC_Local(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        AssignCall(s, strlen(s));
    }
    ~TC_Local()
    {
        if (ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built);                             // 0x402700
    void AssignCall(const char* s, unsigned int n);    // 0x404ba0
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
#define TC_STR(x) ((std::string*)&(x))

#define TC_ASSIGN_PLUS(dst, a, b) \
    { \
        TC_S(dst).AssignT(TC_Plus((const std::string*)&(a), (b))); \
    }



// ---- from group draft W4 ----
extern ConfigKey g_rallyInfoKeys[];       // info.ini keys (66 entries, table 0x4f92c8) [0x4f9d68]
extern char g_emptyString[];            // empty text buffer [0x5070b0]
void TD_FloatToText(char* out, float value); // 0x401000: "123.4"

// The records table inside the game object (Game+0x5c30).
// 2026-12-15 (iteration 241): was `inline RecordTable* TD_Records(MenuGame* game) { return &((GameView*)game)->records; } // GameView (unk_481390.h) names the record table`
// (interim view cast: MenuGame is a view of the Game; Game::records).
// 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone (was `&((Game*)game)->records`).
inline RecordTable* TD_Records(MenuGame* game) { return &game->records; }
const float TD_MsPerHour = 1.0f / 3600000.0f; // 0x4e18c4 (speed = km / (ms * this))

// The record entry fields LoadRallyData reads beyond RecordEntry (same object, 0x60 bytes).
struct TD_Record {
    char name[0x1e];
    BYTE unk1e;
    char car;                          // 0x1f
    BYTE unk20[0x54 - 0x20];
    int time;                          // 0x54
    int arcadeTime;                    // 0x58
    float topSpeed;                    // 0x5c
};

// A VC6 std::string seen through its layout. LoadRallyData's string operations are expanded to different depths (the
// inline budget runs out part way through the function), so each site is pinned: out-of-line assign/append
// (0x404ba0/0x403ba0) or the expansions that end in _Eos (0x402960).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TD_Str {
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    static void Xlen();                                // 0x4bd00b
    void AssignA(const char* s) { AssignCall(s, strlen(s)); }
    void AppendA(const char* s) { AppendCall(s, strlen(s)); }
    void AssignB(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
    void AssignC(const char* s)
    {
        // fakematch: the destination pointer is initialised before the length is taken. VC6 makes the later-defined
        // of two registers the base of `[a+b]` (analysis/NOTES.md, "Base/index order"), and the original's terminator
        // store is `[n+dst]`, so its pointer variable has a definition older than n (a dead `= 0` emits no code).
        char* dst = 0;
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            dst = ptr;
            std::char_traits<char>::copy(dst, s, n);
            dst[len = n] = 0;
        }
    }
    void AppendD(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                Eos(total);
            }
        }
    }
};
// The "Stage<n>" section name: constructor with the out-of-line _Tidy (0x402700) and assign (0x404ba0), destructor
// (_Tidy(true)) expanded inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TD_Loc {
    TD_Loc(const char* s) : alloc(std::allocator<char>())
    {
        Tidy(false);
        ((TD_Str*)this)->AssignA(s);
    }
    __forceinline ~TD_Loc()
    {
        if (ptr == 0)
            ;
        else if (Ref(ptr) == 0 || Ref(ptr) == 255)
            ::operator delete(ptr - 1);
        else
            --Ref(ptr);
        ptr = 0, len = 0, res = 0;
    }
    unsigned char& Ref(const char* u) { return ((unsigned char*)u)[-1]; }
    void Tidy(bool built);             // 0x402700
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
};
#define TD_S(x) (*(TD_Str*)&(x))


// ---- from group draft W5 ----
struct TSE_WarpPoint {
    TSE_WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~TSE_WarpPoint() {}
    float x, y;
};

void TSE_Xlen();                        // 0x4bd00b: throws length_error

// A view of std::string whose assign(const char*) is expanded by hand (see C_Str in unk_445e80.cpp): _Grow stays an
// out-of-line call (0x402980) and the terminator is written inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TSE_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    bool Grow(unsigned int n, bool trim); // 0x402980
    void AssignInline(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
    void Append(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            TSE_Xlen();
        }
        unsigned int total;
        if (n > 0 && Grow(total = len + n, false)) {
            std::char_traits<char>::copy(ptr + len, s, n);
            ptr[len = total] = 0;
        }
    }
};

// std::string with its copy constructor (0x408a80) and destructor (0x430720) out of line: the by-value RallyInfo copy
// expands only the first two string copies inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TSE_Str16 {
    TSE_Str16(const TSE_Str16& other);   // 0x408a80
    ~TSE_Str16();                       // 0x430720
    BYTE data[16];
};

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct TSE_StrCp {
    TSE_StrCp(const TSE_StrCp& o)
    {
        alloc[0] = o.alloc[0];
        Tidy(false);
        Assign(o, 0, std::string::npos);
    }
    ~TSE_StrCp();
    void Tidy(bool b);                                       // 0x402700
    void Assign(const TSE_StrCp& o, unsigned int p, unsigned int n); // 0x4024f0
    BYTE alloc[4];
    char* ptr;
    unsigned int len, res;
};
// RallyInfo (include/unk_441370.h) with the seven string arrays as TSE_Str16: same layout, used for the by-value call.
struct TSE_RallyInfo {
    TSE_StrCp name;
    TSE_StrCp description;
    int numStages, numNovice, numIntermediate, numExpert, numArcade, firstArcade;
    float length[12];
    TSE_Str16 stageName[12];
    TSE_Str16 lengthText[12];
    TSE_Str16 timeText[12];
    TSE_Str16 surfaceText[12];
    TSE_Str16 recordTime[12];
    TSE_Str16 recordSpeed[12];
    TSE_Str16 recordTopSpeed[12];
    int carClass[3];
    Sprite* photo;
    Sprite* stageInfo[12];
};
typedef char TSE_SizeCheck[sizeof(TSE_RallyInfo) == 0x5e8 ? 1 : -1];
class TSE_View : public TrackSelectMenu {
public:
    void DrawRallyV(TSE_RallyInfo info); // 0x445870
};

// Layout values of the 1024x768 design space. The original keeps them in .rdata as data objects (0x4e184c..0x4e18a4),
// so they stay loads (`fld [const]; fmul [scale]`) instead of folding into the multiply.
static const float TSE_LISTY = 262.0f;  // 0x4e184c: first row
static const float TSE_STEP = 42.0f;    // 0x4e1850: row pitch
static const float TSE_LISTX = 54.0f;   // 0x4e1854: row label x
static const float TSE_COUNTX = 350.0f; // 0x4e1858: "n/m" counter x
static const float TSE_TITLEX = 54.0f;  // 0x4e185c
static const float TSE_TITLEY = 142.0f; // 0x4e1860
static const float TSE_NAMEX = 576.0f;  // 0x4e1864
static const float TSE_NAMEY = 424.0f;  // 0x4e1868
static const float TSE_BACKY = 610.0f;  // 0x4e18a0
static const float TSE_COUNTW = 130.0f; // 0x4e18a4

// The slide animation length in milliseconds; a data object in the original (the division is not folded).
static const float TSE_SLIDE_MS = 400.0f;

// 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous text of TSE_WARP's SetPosition line: commit 495f1c4).
#define TSE_WARP(items, sel, sx, sy)                                                                                  \
    do {                                                                                                             \
        float cx = (items)[sel]->GetTopLeft().x +                                                                    \
                   ((items)[sel]->GetBottomRight().x - (items)[sel]->GetTopLeft().x) * 0.5f;                          \
        float cy = (items)[sel]->GetTopLeft().y +                                                                    \
                   ((items)[sel]->GetBottomRight().y - (items)[sel]->GetTopLeft().y) * 0.5f;                          \
        g_mouseInput->SetPosition((Vec2*)&TSE_WarpPoint(cx * (sx), cy * (sy)));                                      \
    } while (0)


// ---- from group draft W6 ----
// 2026-12-15 (iteration 222): kept: DrawDetails passes a Color (no copy constructor, so no temporary EH state);
// TextRenderer::SetColor (include/unk_481390.h) takes ColorArg, whose copy constructor adds that state (DIFF 1184/1176).
// Needs a TextRenderer::SetColor(Color) overload in the header.
// 2026-12-15 (iteration 235): TF_Text retired: DrawDetails calls WrappedGlyphFont::SetColor(DWORD) (include/glyph_font.h). Old text:
#if 0
class TF_Text {
public:
    void SetColor(Color color);        // 0x4243b0
};
#endif

// Float to int with the x87 default rounding (the same inline assembler as FloatToInt in unk_479170.h).
inline int TF_FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}


// Layout constants of the details table (file-scope const objects in the original: VC6 neither folds sums of them
// nor hoists them out of the loop; .rdata 0x4e186c..0x4e1888).
static const float TF_X1 = 575.0f;     // 0x4e186c
static const float TF_X2 = 755.0f;     // 0x4e1870
static const float TF_Y0 = 460.0f;     // 0x4e1874
static const float TF_ROW = 48.0f;     // 0x4e1880
static const float TF_INDENT = 25.0f;  // 0x4e1884
static const float TF_LINE = 15.0f;    // 0x4e1888


// ---- from group draft W7 ----
#if 0
// 2026-12-15 (iteration 222): the text renderer's own fields and methods come from TextRenderer (include/unk_481390.h);
// TSG_Font below only adds the wrapping fields.
struct TSG_Font_Old {
    BYTE unk0[0x1c];
    float scaleX;                      // 0x1c
    float scaleY;                      // 0x20
    BYTE unk24[8];
    int lineHeight;                    // 0x2c
    BYTE unk30[0x120 - 0x30];
    DWORD color;                       // 0x120
    BYTE unk124[0x130 - 0x124];
    BYTE wrap;                         // 0x130
    BYTE unk131[3];
    float wrapY;                       // 0x134
    float wrapW;                       // 0x138
    void SetColor(DWORD c);           // 0x4243b0
    void Print(RenderDevice* device, float x, float y, const char* text, int flags, float sx, float sy); // 0x4a97a0
};
#endif
// 2026-12-15 (iteration 235): TSG_Font retired: wrap / wrapY / wrapW are WrappedGlyphFont::wrapping / wrapWidth / wrapLineHeight
// (0x134 is the width PrintWrapped 0x4aa690 reads), and its SetColor(DWORD) is the font's DWORD overload. Old text:
#if 0
struct TSG_Font : TextRenderer {
    // Still a phantom: the original takes the colour as a plain dword (no ColorArg copy constructor, DrawDescription
    // 218/210 bytes with TextRenderer::SetColor(ColorArg)). Needs TextRenderer::SetColor(DWORD) in the header.
    void SetColor(DWORD c);           // 0x4243b0
    BYTE unk124[0x130 - 0x124];
    BYTE wrap;                         // 0x130
    BYTE unk131[3];
    float wrapY;                       // 0x134
    float wrapW;                       // 0x138
};
#endif

// Rect/point/string helpers of the rallymenu.ini loader (same shapes as the soundmenu.ini loader in unk_450ee0.cpp).
#include "hud_pair.h"
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct TSG_Point {
    TSG_Point(const TSG_Point& other);     // 0x424300
    ~TSG_Point() {}
    float x, y;
};
#endif
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class TSG_Rect {
public:
    TSG_Rect(TSG_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
class TSG_String {
public:
    TSG_String(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            Eos(n);
        }
    }
    ~TSG_String() { Free(true); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, reserve + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, len = 0, reserve = 0;
    }
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    const char* c_str() const { return ptr ? ptr : NullStr::Get(); }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};
#pragma comment(linker, "/alternatename:?Tidy@TSG_String@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@TSG_String@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
#pragma comment(linker, "/alternatename:?Eos@TSG_String@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:??0TSG_Point@@QAE@ABU0@@Z=?Assign@Pair@@QAEPAU1@PBU1@@Z")
#pragma comment(linker, "/alternatename:??0TSG_Rect@@QAE@UTSG_Point@@VHudPoint@@@Z=??0A_Rect@@QAE@VHudPoint@@0@Z")
// VC6 vector layout with each call/inline boundary pinned to the target loader.
struct TSG_RectVector {
    std::allocator<UIRect*> alloc;
    UIRect** first;
    UIRect** last;
    UIRect** end;
#if 0
    // 2026-12-15 (iteration 222): retired: the rect adds go through the real std::vector<UIRect*>::push_back (0x4bc680).
    void Insert(UIRect** pos, unsigned int n, UIRect* const& value); // 0x4bc680
    void InsertOne(UIRect** pos, UIRect* const& value) { Insert(pos, 1, value); }
    void PushBack(UIRect* const& value) { InsertOne(last, value); }
#endif
    unsigned int Size() const { return first == 0 ? 0 : last - first; }
    unsigned int SizeCall() const; // 0x414460
    UIRect** Ucopy(UIRect* const* f, UIRect* const* l, UIRect** d); // 0x424320
    void Ufill(UIRect** d, unsigned int n, UIRect* const& value); // 0x424350
    void Destroy(UIRect** f, UIRect** l); // 0x403130
    static void Construct(UIRect** p, UIRect* const& value); // 0x403140
    UIRect** CopyInline(UIRect* const* from, UIRect* const* finish, UIRect** out)
    {
        for (; from != finish; ++out, ++from)
            Construct(out, *from);
        return out;
    }
    void FillInline(UIRect** out, unsigned int count, UIRect* const& value)
    {
        for (; 0 < count; --count, ++out)
            Construct(out, value);
    }
    void PushBackExpanded(UIRect* const& value)
    {
        UIRect** pos = last;
        if ((unsigned int)(end - last) < 1) {
            unsigned int count = Size() + (1 < Size() ? Size() : 1);
            UIRect** storage = alloc.allocate(count, (void*)0);
            UIRect** out = CopyInline(first, pos, storage);
            FillInline(out, 1, value);
            Ucopy(pos, last, out + 1);
            Destroy(first, last);
            alloc.deallocate(first, end - first);
            end = storage + count;
            last = storage + SizeCall() + 1;
            first = storage;
        } else if ((unsigned int)(last - pos) < 1) {
            Ucopy(pos, last, pos + 1);
            Ufill(last, 1 - (last - pos), value);
            for (UIRect** from = pos; from != last; ++from)
                *from = value;
            last += 1;
        } else {
            Ucopy(last - 1, last, last);
            UIRect** to = last;
            UIRect** from = last - 1;
            while (pos != from)
                *--to = *--from;
            for (from = pos; from != pos + 1; ++from)
                *from = value;
            last += 1;
        }
    }
};
#if 0
#pragma comment(linker, "/alternatename:?Insert@TSG_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?insert@?$vector@PAXV?$allocator@PAX@std@@@std@@QAEXPAPAXIABQAX@Z")
#endif
#pragma comment(linker, "/alternatename:?SizeCall@TSG_RectVector@@QBEIXZ=?size@?$vector@PAXV?$allocator@PAX@std@@@std@@QBEIXZ")
#pragma comment(linker, "/alternatename:?Ucopy@TSG_RectVector@@QAEPAPAVUIRect@@PBQAV2@0PAPAV2@@Z=?_Ucopy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEPAPAXPBQAX0PAPAX@Z")
#pragma comment(linker, "/alternatename:?Ufill@TSG_RectVector@@QAEXPAPAVUIRect@@IABQAV2@@Z=?_Ufill@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAXIABQAX@Z")
#pragma comment(linker, "/alternatename:?Destroy@TSG_RectVector@@QAEXPAPAVUIRect@@0@Z=?_Destroy@?$vector@PAXV?$allocator@PAX@std@@@std@@IAEXPAPAX0@Z")
#pragma comment(linker, "/alternatename:?Construct@TSG_RectVector@@SAXPAPAVUIRect@@ABQAV2@@Z=?_Construct@std@@YAXPAPAXABQAX@Z")
typedef char TSG_RectVectorLayoutCheck[sizeof(TSG_RectVector) == sizeof(std::vector<UIRect*>) ? 1 : -1];
#define TSG_ADD(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        m_items.push_back(rect); \
    } while (0)
#define TSG_ADD_LAST(ul, lr) \
    do { \
        rect = (UIRect*)new A_Rect(*(const Pair*)&config.GetVector2(ul), *(const HudPoint*)&config.GetVector2(lr)); \
        ((TSG_RectVector*)&m_items)->PushBackExpanded(rect); \
    } while (0)
extern ConfigKey g_rallyMenuKeys[];       // rallymenu.ini key table (16 keys) [0x4f94d8]

// Layout values of the 1024x768 design space (0x4e1878, 0x4e187c, 0x4e188c). VC6 moves a literal to the right operand of
// a commutative multiply; the original multiplies literal * scale, so they are plain (non-const) globals here.
static float TSG_DESC_Y = 450.0f;
static float TSG_DESC_X = 575.0f;
static float TSG_DESC_W = 365.0f;

// FUNCTION: RALLYTROPHY 0x441370
// SYMBOL: _$E21
typedef void Generated_441370();

// FUNCTION: RALLYTROPHY 0x441380
// SYMBOL: _$E18
typedef void Generated_441380();

// FUNCTION: RALLYTROPHY 0x441390
// SYMBOL: _$E20
typedef void Generated_441390();

// FUNCTION: RALLYTROPHY 0x4413a0
// SYMBOL: _$E19
typedef void Generated_4413a0();

// FUNCTION: RALLYTROPHY 0x4413b0
TrackSelectMenu::TrackSelectMenu()
{
    curRally = 0;
    curStage = 0;
    lastStage = 0;
    lastStageArcade = 0;
    mode = 0;
    trackBook = 0;
    m_selected = 0;
    rallyCount = 3;
}

// FUNCTION: RALLYTROPHY 0x4414c0
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void TrackSelectMenu::Slot3(int unused)`: commit bf7c959).
void TrackSelectMenu::Draw(int unused)
{
}

// FUNCTION: RALLYTROPHY 0x4414d0
// SYMBOL: ??_GTrackSelectMenu@@UAEPAXI@Z
typedef void Generated_4414d0();

// FUNCTION: RALLYTROPHY 0x4414f0
// SYMBOL: ??0RallyInfo@@QAE@XZ
// Implicit constructor of RallyInfo (two strings, seven std::string[12] arrays).
typedef void Generated_4414f0();

// FUNCTION: RALLYTROPHY 0x441620
// SYMBOL: ??1RallyInfo@@QAE@XZ
// Implicit destructor of RallyInfo.
typedef void Generated_441620();

// ---- module end (TS-A): the STL header statics' guard initialiser and atexit registration ----

// FUNCTION: RALLYTROPHY 0x441760
TrackSelectMenu::~TrackSelectMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x4418d0
// Matches with one `type`/`amount` pair reused for both surfaces: VC6 packs frame slots per variable, and separate
// type2/amount2 locals put type in the $T-temp slot and amount next to the time digit (original: the reverse).
// Original: vtable slot 1, ret 4.
// History: analysis/history/unk_441370.md
void TrackSelectMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    TC_S(title).AssignA(GetText(0x101));
    selection = -1;
    textScaleX = sx * 32.0f;
    textScaleY = sy * 16.0f;
    TC_S(continueText).AssignA(GetText(0x17));
    TC_S(backText).AssignA(GetText(0x18));
    TC_S(countryText).AssignA(GetText(0x19));
    TC_S(specialStageText).AssignA(GetText(0x1a));
    TC_S(labels[0]).AssignA(GetText(0xf9));
    TC_S(labels[1]).AssignA(GetText(0xfa));
    TC_S(labels[2]).AssignA(GetText(0xfb));
    TC_S(labels[3]).AssignA(GetText(0xfe));
    TC_S(labels[4]).AssignA(GetText(0xff));
    TC_S(labels[5]).AssignA(g_emptyString);
    for (int r = 0; r < rallyCount; r++) {
        Config config;
        config.Define(g_trackInfoKeys, 0x42);
        char number[32];
        char amountText[32];
        _itoa(r + 1, number, 10);
        TC_Local path("data/tracks/track");
        TC_S(path).AppendA(number);
        std::string full(*TC_STR(path));
        TC_S(full).AppendA("/data/info.ini");
        config.Load(full.c_str(), true, false, 0);
        RallyInfo* info = &rally[r];
        TC_S(info->name).AssignA(GetText(0xb5 + r));
        TC_S(info->description).AssignB(GetText(0xba + r));
        info->numStages = config.GetInt("NumberOfStages");
        info->numNovice = config.GetInt("NumberOfNoviceStages");
        info->numIntermediate = config.GetInt("NumberOfIntermediateStages");
        info->numExpert = config.GetInt("NumberOfExpertStages");
        info->numArcade = config.GetInt("NumberOfArcadeStages");
        info->firstArcade = config.GetInt("FirstArcadeStage") - 1;
        for (int k = 0; k < info->numStages; k++) {
            TC_S(info->stageName[k]).AssignB(GetText(r * 10 + k + 0xbf));
            TC_Local section("Stage");
            _itoa(k + 1, number, 10);
            TC_S(section).AppendA(number);
            std::string key;
            TC_S(info->lengthText[k]).AssignB(g_emptyString);
            TC_ASSIGN_PLUS(key, section, "Length")
            info->length[k] = config.GetFloat(key.c_str());
            if (r == 0 && k == 5) {
                info->length[5] = 4.8f;
            }
            TC_ASSIGN_PLUS(key, section, "Time")
            int t = config.GetInt(key.c_str());
            _itoa(t / 100, number, 10);
            TC_S(info->timeText[k]).AssignB(number);
            TC_S(info->timeText[k]).AppendNC(1, '.');
            int d = t / 10 % 10;
            int cs = t & 1;
            TC_S(info->timeText[k]).AppendNC(1, (char)('0' + d));
            TC_S(info->timeText[k]).AppendNC(1, (char)('0' + cs));
            TC_ASSIGN_PLUS(key, section, "Surface1Type")
            int type = config.GetInt(key.c_str());
            TC_ASSIGN_PLUS(key, section, "Surface1Amount")
            int amount = config.GetInt(key.c_str());
            TC_S(info->surfaceText[k]).AssignB(g_emptyString);
            if (amount > 0) {
                _itoa(amount, amountText, 10);
                TC_S(info->surfaceText[k]).AssignB(amountText);
                TC_S(info->surfaceText[k]).AppendA("% ");
                TC_S(info->surfaceText[k]).AppendA(GetText(type + 0xf1));
                TC_S(info->surfaceText[k]).AppendA("\n");
            }
            TC_ASSIGN_PLUS(key, section, "Surface2Type")
            type = config.GetInt(key.c_str());
            TC_ASSIGN_PLUS(key, section, "Surface2Amount")
            amount = config.GetInt(key.c_str());
            if (amount > 0) {
                _itoa(amount, amountText, 10);
                TC_S(info->surfaceText[k]).AppendD(amountText);
                TC_S(info->surfaceText[k]).AppendD("% ");
                TC_S(info->surfaceText[k]).AppendD(GetText(type + 0xf1));
            }
            TC_S(info->recordSpeed[k]).AssignC(g_emptyString);
            info->stageInfo[k] = 0;
            if (!g_networkGame) {
                info->stageInfo[k] = new Sprite;
                TC_ASSIGN_PLUS(full, path, "/textures/StageInfo")
                _itoa(k + 1, number, 10);
                TC_S(full).AppendD(number);
                TC_S(full).AppendD(".tga");
                Sprite* sp = info->stageInfo[k];
                sp->texture = new Texture(full.c_str(), 0x841, 0);
                sp->texture->Upload(g_renderDevice);
                sp->unk28 = 3;
                sp->unk30 = 3;
                sp->unk40[0] = 1.0f;
                sp->unk40[1] = 1.0f;
                sp->unk40[2] = 1.0f;
                sp->unk40[3] = 1.0f;
                sp->unk60[0] = 1.0f;
                sp->unk60[1] = 1.0f;
                sp->unk60[2] = 1.0f;
                sp->unk60[3] = 1.0f;
                sp->unk70[0] = 0;
                sp->unk70[1] = 0;
                sp->unk70[2] = 0;
                sp->unk70[3] = 0;
                sp->unk9c = 0xe;
                sp->unk18 = 5;
                sp->unk1c = 6;
                sp->unk20 = 2;
                sp->unk24 = 4;
                sp->unk34 = 1;
                sp->unk98 = 0xf;
                sp->unk50[0] = 0;
                sp->unk50[1] = 0;
                sp->unk50[2] = 0;
                sp->unk50[3] = 0;
            }
        }
        info->photo = 0;
        if (!g_networkGame) {
            info->photo = new Sprite;
            TC_S(full).AssignStr(*TC_STR(path) + "/textures/InfoPhotoWire.tga", 0, std::string::npos);
            Sprite* sp = info->photo;
            sp->texture = new Texture(full.c_str(), 0x841, 0);
            sp->texture->Upload(g_renderDevice);
            TC_S(full).AssignStr(*TC_STR(path) + "/textures/InfoPhotoFull.tga", 0, std::string::npos);
            // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `*(Texture**)&sp->unk04 = new Texture(full.c_str(), 0x841, 0);`: commit d3332be).
            sp->texture2 = new Texture(full.c_str(), 0x841, 0);
            // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `(*(Texture**)&sp->unk04)->Upload(DAT_0056b0ac);`: commit d3332be).
            sp->texture2->Upload(g_renderDevice);
            sp->unk40[0] = 1.0f;
            sp->unk40[1] = 1.0f;
            sp->unk40[2] = 1.0f;
            sp->unk40[3] = 1.0f;
            sp->unk60[0] = 1.0f;
            sp->unk60[1] = 1.0f;
            sp->unk60[2] = 1.0f;
            sp->unk60[3] = 1.0f;
            sp->unk70[0] = 0;
            sp->unk70[1] = 0;
            sp->unk70[2] = 0;
            sp->unk70[3] = 0;
            sp->unk38 = 0x10;
            sp->unk9c = 0x3e;
            sp->unk18 = 5;
            sp->unk1c = 6;
            sp->unk98 = 0xf;
            sp->unk50[0] = 0;
            sp->unk50[1] = 0;
            sp->unk50[2] = 0;
            sp->unk50[3] = 0;
        }
    }
    if (!g_networkGame) {
        trackBook = new Sprite;
        Sprite* sp = trackBook;
        sp->texture = new Texture("data/menu/TrackBook.tga", 0x841, 0);
        sp->texture->Upload(g_renderDevice);
        sp->unk60[0] = 1.0f;
        sp->unk60[1] = 1.0f;
        sp->unk60[2] = 1.0f;
        sp->unk60[3] = 1.0f;
        sp->unk9c = 0xe;
        sp->unk98 = 0xf;
        sp->unk40[0] = 1.0f;
        sp->unk40[1] = 1.0f;
        sp->unk40[2] = 1.0f;
        sp->unk40[3] = 1.0f;
        sp->unk18 = 5;
        sp->unk1c = 6;
        sp->unk24 = 2;
    }
    m_state = 1;
    m_game = game;
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x442b20
// `char* dst = 0;` declared ahead of `n`, then `dst = ptr` after Grow, gives the original's [n+ptr] base/index order
// (TD_Str::AssignC). `float speed = info->length[k]; speed /= time * TD_MsPerHour;` Per rally: re-reads
// data/tracks/track<n>/data/info.ini and fills the per-stage texts (length, record time, speeds, car class).
// History: analysis/history/unk_441370.md
void TrackSelectMenu::LoadRallyData()
{
    for (int r = 0; r < rallyCount; r++) {
        Config config;
        config.Define(g_trackInfoKeys, 0x42);
        char text[32]; // itoa digits, then the formatted time / speed
        _itoa(r + 1, text, 10);
        TC_Local path("data/tracks/track");
        TC_S(path).AppendA(text);
        std::string full(*TC_STR(path));
        TC_S(full).AppendA("/data/info.ini");
        config.Load(full.c_str(), true, false, 0);
        RallyInfo* info = &rally[r];
        for (int k = 0; k < info->numStages; k++) {
            TD_Loc section("Stage");
            _itoa(k + 1, text, 10);
            TD_S(section).AppendA(text);
            std::string key;
            TC_ASSIGN_PLUS(key, section, "Length")
            float km = config.GetFloat(key.c_str());
            if (r == 0 && k == 5) {
                km = 4.8f;
            }
            if (g_playerProfile[0]) {
                km *= 0.6213712f;
            }
            double d = km;
            int whole = TSB_FloatToInt((float)floor(d));
            double fr = d - floor(d);
            int tenth = TSB_FloatToInt((float)(fr * 10.0));
            if (tenth == 10) {
                tenth = 9;
            }
            char digits[4] = "0.0";
            digits[0] = "0123456789"[whole];
            digits[2] = "0123456789"[tenth];
            TD_Str& lengthText = TD_S(info->lengthText[k]);
            lengthText.AssignB(digits);
            if (g_playerProfile[0]) {
                lengthText.AppendA(" ");
                lengthText.AppendA(GetText(0xf));
            } else {
                lengthText.AppendA(GetText(0xe));
            }
            TD_Record* record = (TD_Record*)TD_Records(m_game)->GetRecordSkip3(r, k, 0, 0);
            int time = g_arcadeMode ? record->arcadeTime : record->time;
            FormatTime(time, text);
            TD_Str& recordTime = TD_S(info->recordTime[k]);
            recordTime.AssignB(text);
            float speed = info->length[k];
            speed /= time * TD_MsPerHour;
            float topSpeed = record->topSpeed;
            int unitText;
            if (g_playerProfile[0]) {
                unitText = 0xd;
                speed *= 0.6213712f;
                topSpeed *= 0.6213712f;
            } else {
                unitText = 0xc;
            }
            TD_FloatToText(text, speed);
            recordTime.AppendD(" (");
            recordTime.AppendD(text);
            recordTime.AppendD(" ");
            recordTime.AppendD(GetText(unitText));
            recordTime.AppendD(")");
            if (topSpeed > 1.0f) {
                TD_FloatToText(text, topSpeed);
                TD_S(info->recordSpeed[k]).AssignB(text);
                TD_S(info->recordSpeed[k]).AppendD(" ");
                TD_S(info->recordSpeed[k]).AppendD(GetText(unitText));
            } else {
                TD_S(info->recordSpeed[k]).AssignC(g_emptyString);
            }
            TD_S(info->recordTopSpeed[k]).AssignC(record->name);
            info->carClass[k] = record->car;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x443480
// original: FUN_00443480 (vtable slot 2)
void TrackSelectMenu::Release()
{
    if (m_state) {
        int r;
        for (r = 0; r < rallyCount; r++) {
            if (rally[r].photo) {
                delete rally[r].photo->texture;
                // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `delete *(Texture**)&rally[r].photo->unk04;`: commit d3332be).
                delete rally[r].photo->texture2;
            }
            delete rally[r].photo;
            int k;
            for (k = 0; k < rally[r].numStages; k++) {
                if (rally[r].stageInfo[k]) {
                    delete rally[r].stageInfo[k]->texture;
                }
                delete rally[r].stageInfo[k];
            }
        }
        if (trackBook) {
            delete trackBook->texture;
        }
        delete trackBook;
        trackBook = 0;
        m_state = 0;
        m_game = 0;
        DeleteItemRects();
    }
}

// FUNCTION: RALLYTROPHY 0x443580
// original: FUN_00443580 (never reads this)
int TrackSelectMenu::GetRallyCount()
{
    if (g_networkGame) {
        return 5;
    }
    int unlocked;
    if (g_arcadeMode) {
        if (g_gameMode == 0) {
            switch (g_difficulty) {
            case 0:
                return 3;
            case 1:
                return 4;
            default:
                return 5;
            }
        }
        unlocked = g_unlockState[1];
        if (g_gameMode == 2) {
            return unlocked;
        }
        switch (g_difficulty) {
        case 0:
            if (unlocked > 3) {
                return 3;
            }
            break;
        case 1:
            if (unlocked > 4) {
                return 4;
            }
            break;
        }
        return unlocked;
    }
    if (g_gameMode == 0) {
        return (g_difficulty != 0) + 4;
    }
    unlocked = g_unlockState[0];
    if (g_gameMode == 3) {
        return unlocked;
    }
    if (g_difficulty == 0 && unlocked > 4) {
        return 4;
    }
    return unlocked;
}

// FUNCTION: RALLYTROPHY 0x443620
// original: FUN_00443620 (rally1 is the 1-based rally number)
int TrackSelectMenu::GetStageCount(int rally1)
{
    int count;
    if (g_networkGame) {
        return rally[rally1 - 1].numExpert;
    }
    switch (g_difficulty) {
    case 1:
        count = rally[rally1 - 1].numIntermediate;
        break;
    case 2:
        count = rally[rally1 - 1].numExpert;
        break;
    default:
        count = rally[rally1 - 1].numNovice;
        break;
    }
    int unlocked = g_unlockState[rally1 + 1];
    if (g_gameMode == 2) {
        if (unlocked < count) {
            return unlocked;
        }
    } else if (g_gameMode == 3) {
        return unlocked;
    }
    return count;
}

// FUNCTION: RALLYTROPHY 0x4436b0
// original: FUN_004436b0
int TrackSelectMenu::GetArcadeStageCount(int rally1)
{
    if (g_networkGame) {
        return rally[rally1 - 1].numArcade;
    }
    if (g_gameMode >= 2) {
        return g_unlockState[rally1 + 6];
    }
    return rally[rally1 - 1].numArcade;
}

// FUNCTION: RALLYTROPHY 0x443700
// original: FUN_00443700
int TrackSelectMenu::Open(MenuGame* game, int mode)
{
    Setup(game);
    this->mode = mode;
    int available = GetRallyCount();
    availableRallies = available;
    if (curRally >= available) {
        curRally = 0;
    }
    if (mode) {
        curStage = rally[curRally].firstArcade + lastStageArcade;
        return Run();
    }
    curStage = lastStage;
    return Run();
}

// The track-book quad origin (a memory constant in the original: the sums below are not folded).
static const float TSB_BookX = 541.0f;
static const float TSB_BookY = 413.0f;

// A colour built from four float channels (0..255), as the track-book quad passes it.
class TSB_Color {
public:
    TSB_Color()
    {
        b = (BYTE)TSB_FloatToInt(255.0f);
        g = (BYTE)TSB_FloatToInt(255.0f);
        r = (BYTE)TSB_FloatToInt(255.0f);
        a = (BYTE)TSB_FloatToInt(255.0f);
    }
    ~TSB_Color() {}
    union {
        DWORD value;
        struct {
            BYTE b, g, r, a;
        };
    };
};

// Inlining depth 2: depth 1 kept the by-value RallyInfo name/description copies out of line (nested copy ctor = depth 2).
#pragma inline_depth(2)
// FUNCTION: RALLYTROPHY 0x443790
// Run: the 4 rows go through the jump table at 0x444c30; the rally goes to DrawRally by value.
// The name-print block reads scaleX/scaleY through a float* pair (fakematch).
// Inline budget: TSE_Str (hand-expanded assign/append) and TSE_RallyInfo (out-of-line string-array copies);
// DrawSelector's `selected` is int.
// History: analysis/history/unk_441370.md
int TrackSelectMenu::Run()
{
    int done = 0;
    g_renderDevice->SetRenderState(5, 0);
    g_renderDevice->vf42(8);
    float sy;
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    sy = g_renderDevice->GetHeight() * 0.0013020834f;
    int picked = 0;
    g_keyboardInput->ClearKeys();
    WrappedGlyphFont* text = m_game->smallText;
    animStartTick = timeGetTime();
    slideDir = 0;
    int lo = mode ? rally[curRally].firstArcade : 0;
    int hi;
    if (mode) {
        hi = GetArcadeStageCount(curRally + 1) + rally[curRally].firstArcade - 1;
    } else {
        hi = GetStageCount(curRally + 1) - 1;
    }
    if (curStage < lo) {
        curStage = lo;
    } else if (curStage > hi) {
        curStage = hi;
    }
    LoadRallyData();
    int first = 1;
    int wait = 0;
    while (PumpMessages(wait) && !done && !picked) {
        m_game->Update();
        if (first) {
            first = 0;
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*g_mouseInput->GetPosition()) && g_gameMode >= 2) {
                if ((m_selected == 0 || m_selected == 2) && slideDir != 1) {
                    slideTick = (int)((float)timeGetTime() - (float)(timeGetTime() - slideTick) / TSE_SLIDE_MS);
                    slideDir = 1;
                }
                m_selected = 1;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[2]->Contains(*g_mouseInput->GetPosition()) && m_selected != 2) {
                m_selected = 2;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[3]->Contains(*g_mouseInput->GetPosition()) && m_selected != 3) {
                m_selected = 3;
            }
        }
        if (g_keyPressed[VK_ESCAPE]) {
            done = 1;
        }
        if (!g_renderDevice->m_active) {
            wait = (int)g_renderDevice;
            continue;
        }
        wait = 0;
        if (g_keyPressed[VK_RETURN]) {
            if (m_selected == 2) {
                m_game->Play(1);
                picked = 1;
                continue;
            } else if (m_selected == 3) {
                done = 1;
                continue;
            }
        }
        int vert = 0;
        if (g_keyPressed[VK_DOWN]) {
            vert = 1;
        }
        if (g_keyPressed[VK_UP]) {
            vert--;
        }
        if (vert != 0) {
            m_game->Play(0);
            m_selected += vert;
            if (m_selected < 0) {
                m_selected = 0;
                vert = 0;
            } else if (m_selected >= 4) {
                m_selected = 3;
                vert = 0;
            }
            if (m_selected == 1 && g_gameMode < 2) {
                m_selected = vert + 1;
            }
            TSE_WARP(m_items, m_selected, sx, sy);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[0]->Contains(*g_mouseInput->GetPosition())) {
            int sel = m_selected;
            if (sel == 1 || (vert < 0 && sel == 0) || sel == 2) {
                if (g_gameMode >= 2) {
                    slideTick = (int)((float)timeGetTime() - (float)(timeGetTime() - slideTick) / TSE_SLIDE_MS);
                    slideDir = -1;
                }
            }
            if (sel != 0) {
                m_game->Play(0);
            }
            m_selected = 0;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[1]->Contains(*g_mouseInput->GetPosition()) && g_gameMode >= 2) {
            int sel = m_selected;
            if (sel == 0 || sel == 2 || (vert > 0 && sel == 1) || (vert < 0 && sel == 1)) {
                if (slideDir != 1) {
                    slideTick = (int)((float)timeGetTime() - (float)(timeGetTime() - slideTick) / TSE_SLIDE_MS);
                    slideDir = 1;
                }
            }
            if (sel != 1) {
                m_game->Play(0);
            }
            m_selected = 1;
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[2]->Contains(*g_mouseInput->GetPosition()) && m_selected != 2) {
            m_selected = 2;
            m_game->Play(0);
        }
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        if (m_items[3]->Contains(*g_mouseInput->GetPosition()) && m_selected != 3) {
            m_selected = 3;
            m_game->Play(0);
        }
        int horiz = 0;
        if (g_keyPressed[VK_LEFT]) {
            horiz = -1;
        }
        if (g_keyPressed[VK_RIGHT]) {
            horiz++;
        }
        if (g_leftButtonPressed) {
            HudPoint mouse = *(HudPoint*)&g_mouseX;
            if (m_items[4]->Contains(mouse)) {
                horiz--;
            }
            if (m_items[6]->Contains(mouse)) {
                horiz--;
            }
            if (m_items[5]->Contains(mouse)) {
                horiz++;
            }
            if (m_items[7]->Contains(mouse)) {
                horiz++;
            }
            if (m_selected == 2) {
                m_game->Play(1);
                picked = 1;
                continue;
            } else if (m_selected == 3) {
                done = 1;
                continue;
            }
        }
        if (horiz != 0) {
            switch (m_selected) {
            case 0: {
                if (curRally + horiz < availableRallies && curRally + horiz >= 0) {
                    animStartTick = timeGetTime();
                }
                AdjustValue(&curRally, horiz, 0, availableRallies - 1);
                int off = curStage - lo;
                if (mode) {
                    lo = rally[curRally].firstArcade;
                } else {
                    lo = 0;
                }
                if (mode) {
                    hi = GetArcadeStageCount(curRally + 1) + rally[curRally].firstArcade - 1;
                } else {
                    hi = GetStageCount(curRally + 1) - 1;
                }
                curStage = lo + off;
                if (curStage > hi) {
                    curStage = hi;
                } else if (curStage < lo) {
                    curStage = lo;
                }
                break;
            }
            case 1:
                AdjustValue(&curStage, horiz, lo, hi);
                break;
            }
        }
        if (g_renderDevice->BeginScene()) {
            g_renderDevice->vf38(0);
            m_game->DrawVideo(0);
            text->SetColorObj(Color(g_menuTitleColor));
            text->scaleX = g_screenScaleX * 2.0f;
            text->scaleY = g_screenScaleY * 2.0f;
            text->Print(g_renderDevice, TSE_TITLEX * g_screenScaleX, TSE_TITLEY * g_screenScaleY, GetText(0x101), 0, 1.0f,
                        1.0f);
            text->SetScale(g_screenScaleX, g_screenScaleY);
            DrawTrackBook();
            ((TSE_View*)this)->DrawRallyV(*(TSE_RallyInfo*)&rally[curRally]);
            double yd = TSE_LISTY * sy;
            float y = (float)yd;
            for (int i = 0; i < 4; i++) {
                if (g_gameMode < 2 && i == 1) {
                    y = TSE_STEP * sy + y;
                    continue;
                }
                float x = TSE_LISTX * sx;
                bool selected = (m_selected == i);
                Color col;
                HudPoint one;
                if (selected) { col.value = g_menuSelectedColor; one.x = 1.0f; one.y = 1.0f; }
                else { col.value = g_menuItemColor; one.x = 1.0f; one.y = 1.0f; }
                text->color.value = col.value;
                std::string buf;
                char number[32];
                switch (i) {
                case 0:
                    text->Print(g_renderDevice, x, y, countryText.c_str(), 0, 1.0f, 1.0f);
                    x = TSE_COUNTX * sx;
                    itoa(curRally + 1, number, 10);
                    ((TSE_Str*)&buf)->AssignInline(number);
                    ((TSE_Str*)&buf)->Append("/");
                    itoa(availableRallies, number, 10);
                    ((TSE_Str*)&buf)->Append(number);
                    DrawSelector(text, &buf, x, y, TSE_COUNTW * sx, selected, curRally, 0, availableRallies - 1);
                    break;
                case 1:
                    text->Print(g_renderDevice, x, y, specialStageText.c_str(), 0, 1.0f, 1.0f);
                    x = TSE_COUNTX * sx;
                    itoa(curStage - lo + 1, number, 10);
                    ((TSE_Str*)&buf)->AssignInline(number);
                    ((TSE_Str*)&buf)->Append("/");
                    itoa(hi - lo + 1, number, 10);
                    ((TSE_Str*)&buf)->Append(number);
                    DrawSelector(text, &buf, x, y, TSE_COUNTW * sx, selected, curStage, lo, hi);
                    break;
                case 2:
                    y = TSE_STEP * sy + y;
                    text->Print(g_renderDevice, x, y, continueText.c_str(), 0, 1.0f, 1.0f);
                    break;
                case 3:
                    y = TSE_BACKY * sy;
                    x = TSE_LISTX * sx;
                    text->Print(g_renderDevice, x, y, backText.c_str(), 0, 1.0f, 1.0f);
                    break;
                }
                y = TSE_STEP * sy + y;
            }
            text->color.value = g_infoTextColor.value;
            // fakematch: scaleX/scaleY are adjacent floats; reading and writing them through a pointer pair gives the
            // original's scaleY-then-scaleX load order and slot layout (member reads in either order do not).
            float* scale = &text->scaleX;
            float oldX = scale[0];
            float oldY = scale[1];
            scale[0] = oldX * 0.85f;
            scale[1] = 0.85f * oldY;
            text->Print(g_renderDevice, TSE_NAMEX * sx, TSE_NAMEY * sy, rally[curRally].name.c_str(), 0, 1.0f, 1.0f);
            text->scaleX = oldX;
            text->scaleY = oldY;
            if (m_selected != 0 && g_gameMode >= 2) {
                DrawDetails();
            } else {
                DrawDescription();
            }
            // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, 2, 0, 0, 1, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
            g_game->DrawMenuFrame(1, 2, 0, 0, 1, -1.0f);
            // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(4, 1, 0, 1, 1, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
            g_game->DrawMenuFrame(4, 1, 0, 1, 1, -1.0f);
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DrawCursor(*g_mouseInput->GetPosition());
            g_renderDevice->EndScene();
            g_renderDevice->Present();
        }
        g_keyboardInput->ClearKeys();
        g_leftButtonPressed = 0;
        g_rightButtonPressed = 0;
    }
    int r = m_selected;
    if (mode) {
        lastStageArcade = curStage - lo;
    } else {
        lastStage = curStage - lo;
    }
    if (done || g_quitRequested) {
        r = -1;
        m_game->Play(2);
    }
    return r;
}
#pragma inline_depth()

// FUNCTION: RALLYTROPHY 0x444c40
// original: FUN_00444c40
void TrackSelectMenu::DrawDetails()
{
    float dy;
    float yt;
    float s;
    int i;
    float y;
    std::string* p1;
    std::string* p2;
    RallyInfo* r;
    float sy;
    float sx;
    float y2;
    float x;
    sx = g_renderDevice->GetWidth() * (1.0f / 1024.0f);
    sy = g_renderDevice->GetHeight() * (1.0f / 768.0f);
    WrappedGlyphFont* text = m_game->rankText;
    text->SetColor(g_infoTextColor.value);
    y = TF_Y0 * sy;
    for (i = 0, r = &rally[curRally]; i < 4; i++) {
        x = TF_X1 * sx;
        text->Print(g_renderDevice, x, y, labels[i].c_str(), 0, 1.0f, 1.0f);
        x = TF_X2 * sx;
        text->Print(g_renderDevice, x, y, labels[i + 4].c_str(), 0, 1.0f, 1.0f);
        p1 = 0;
        p2 = 0;
        switch (i) {
        case 0: {
            p1 = 0;
            y2 = TF_LINE * sy + y;
            x = (TF_INDENT + TF_X2) * sx;
            p2 = &r->stageName[curStage];
            text->Print(g_renderDevice, x, y2, r->recordTime[curStage].c_str(), 0, 1.0f, 1.0f);
            std::string& ts = r->recordTopSpeed[curStage];
            dy = 15.0f * sy;
            y2 = y2 + dy;
            text->scaleX = 1.0f;
            s = 160.0f / text->GetWidth(ts.c_str(), 0);
            if (s > 1.0f)
                s = 1.0f;
            text->SetScaleX(g_screenScaleX * s);
            x = (TF_INDENT + TF_X2) * sx;
            text->Print(g_renderDevice, x, y2, ts.c_str(), 0, 1.0f, 1.0f);
            text->SetScaleX(g_screenScaleX);
            y2 = dy + y2;
            const char* ct = GetText(0x138 + r->carClass[curStage]);
            text->Print(g_renderDevice, (TF_INDENT + TF_X2) * sx, y2, ct, 0, 1.0f, 1.0f);
            if (r->recordSpeed[curStage].size() > 0) {
                y2 = 30.0f * sy + y2;
                x = TF_X2 * sx;
                text->Print(g_renderDevice, x, y2, GetText(0x100), 0, 1.0f, 1.0f);
                y2 = dy + y2;
                x = (TF_INDENT + TF_X2) * sx;
                text->Print(g_renderDevice, x, y2, r->recordSpeed[curStage].c_str(), 0, 1.0f, 1.0f);
            }
            break;
        }
        case 1:
            p2 = &r->lengthText[curStage];
            p1 = 0;
            break;
        case 2:
            p1 = &r->timeText[curStage];
            p2 = 0;
            break;
        case 3:
            p2 = &r->surfaceText[curStage];
            p1 = 0;
            break;
        }
        yt = TF_LINE * sy + y;
        if (p1) {
            x = (TF_INDENT + TF_X1) * sx;
            text->Print(g_renderDevice, x, yt, p1->c_str(), 0, 1.0f, 1.0f);
        }
        if (p2) {
            x = (TF_INDENT + TF_X1) * sx;
            text->Print(g_renderDevice, x, yt, p2->c_str(), 0, 1.0f, 1.0f);
        }
        y = TF_ROW * sy + y;
    }
}

// Constants of the rally photo block (file-scope const objects: .rdata 0x4e1890..0x4e18b0).
static const float TF_PHOTOX = 552.0f; // 0x4e1890
static const float TF_PHOTOY = 146.0f; // 0x4e1894
static const float TF_FADE = 600.0f;   // 0x4e18a8: fade-in duration of the photo (ms)
static const float TF_FADEWAIT = 400.0f; // 0x4e18ac: delay before the fade-in starts (ms)
// TF_SLIDE (400.0f, 0x4e18b0, stage picture slide duration in ms) is TSE_SLIDE_MS: one static serves both (iteration 188).

// A colour built from float channels (1.0 = 255); the original's inline constructor.
class TF_Color {
public:
    TF_Color(float r, float g, float b, float a)
    {
        this->b = TF_FloatToInt(b * 255.0f);
        this->g = TF_FloatToInt(g * 255.0f);
        this->r = TF_FloatToInt(r * 255.0f);
        this->a = TF_FloatToInt(a * 255.0f);
    }
    ~TF_Color() {}
    union {
        DWORD value;
        struct {
            BYTE b, g, r, a;
        };
    };
};

// FUNCTION: RALLYTROPHY 0x4450e0
void TrackSelectMenu::DrawDescription()
{
    float sx = g_renderDevice->GetWidth() * 0.0009765625f;
    float sy = g_renderDevice->GetHeight() * 0.0013020834f;
    WrappedGlyphFont* font = m_game->rankText;
    font->SetColor(g_infoTextColor.value);
    float y = TSG_DESC_Y * sy;
    float x = TSG_DESC_X * sx;
    font->wrapping = 1;
    font->wrapLineHeight = font->lineHeight * sy;
    font->wrapWidth = TSG_DESC_W * sx;
    const char* s = rally[curRally].description.c_str();
    font->Print(g_renderDevice, x, y, s, 0, 1.0f, 1.0f);
    font->wrapping = 0;
}

/* FUNCTION: RALLYTROPHY 0x4451c0 */
// Exact 1700-byte match with 89 relocations; TSG_RectVector fixes the seven-call/eighth-inline helper boundaries.
// Local comparison and target audit: docs/analysis/track-menu-layout.md.
// original: FUN_004451c0
void TrackSelectMenu::BuildRects()
{
    Config config;
    UIRect* rect;
    config.Define(g_rallyMenuKeys, 0x10);
    TSG_String path("data/menu/rallymenu.ini");
    config.Load(path.c_str(), true, false, 0);
    TSG_ADD("CountryText_UpperLeft", "CountryText_LowerRight");
    TSG_ADD("SpecialStageText_UpperLeft", "SpecialStageText_LowerRight");
    TSG_ADD("ContinueText_UpperLeft", "ContinueText_LowerRight");
    TSG_ADD("BackText_UpperLeft", "BackText_LowerRight");
    TSG_ADD("CountryArrow1_UpperLeft", "CountryArrow1_LowerRight");
    TSG_ADD("CountryArrow2_UpperLeft", "CountryArrow2_LowerRight");
    TSG_ADD("SpecialStageArrow1_UpperLeft", "SpecialStageArrow1_LowerRight");
    TSG_ADD_LAST("SpecialStageArrow2_UpperLeft", "SpecialStageArrow2_LowerRight");
}

// FUNCTION: RALLYTROPHY 0x445870
// original: FUN_00445870 (RallyInfo by value, destroyed by the callee: ret 0x5e8)
// History: analysis/history/unk_441370.md
void TrackSelectMenu::DrawRally(RallyInfo info)
{
    HudPoint pos[4];
    HudPoint uv[4];
    float a = ((float)timeGetTime() - ((float)animStartTick + TF_FADEWAIT)) / TF_FADE;
    if (a > 1.0f)
        a = 1.0f;
    else if (a < 0.0f)
        a = 0.0f;
    TF_Color color(1.0f, 1.0f, 1.0f, a);
    g_renderDevice->vf35(info.photo);
    pos[0].x = TF_PHOTOX * g_screenScaleX;
    uv[3].x = 0.0f;
    uv[1].y = 0.0f;
    uv[0].y = 0.0f;
    uv[0].x = 0.0f;
    uv[1].x = 1.0f;
    uv[3].y = 1.0f;
    uv[2].y = 1.0f;
    uv[2].x = 1.0f;
    pos[0].y = TF_PHOTOY * g_screenScaleY;
    pos[1].x = (TF_PHOTOX + 512.0f) * g_screenScaleX;
    pos[1].y = g_screenScaleY * TF_PHOTOY;
    pos[2].x = (TF_PHOTOX + 512.0f) * g_screenScaleX;
    pos[2].y = (TF_PHOTOY + 256.0f) * g_screenScaleY;
    pos[3].x = g_screenScaleX * TF_PHOTOX;
    pos[3].y = (TF_PHOTOY + 256.0f) * g_screenScaleY;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);
    g_renderDevice->vf35(info.stageInfo[curStage]);
    a = (float)(timeGetTime() - slideTick) / TSE_SLIDE_MS;
    if (a > 1.0f)
        a = 1.0f;
    else if (a < 0.0f)
        a = 0.0f;
    if (slideDir == -1)
        a = 1.0f - a;
    if (slideDir == 0)
        a = 0.0f;
    color = TF_Color(1.0f, 1.0f, 1.0f, a);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x445c90
// original: FUN_00445c90 (the track-book background quad)
// The separate right/bottom temporaries and GPR bit copies preserve the target's shared-coordinate stores; the UV
// assignments follow the target's store sequence.
// History: analysis/history/unk_441370.md
void TrackSelectMenu::DrawTrackBook()
{
    HudPoint pos[4];
    HudPoint uv[4];
    TSB_Color color;
    g_renderDevice->vf35(trackBook);
    pos[0].x = TSB_BookX * g_screenScaleX;
    uv[3].x = 0.0f;
    uv[1].y = 0.0f;
    pos[0].y = TSB_BookY * g_screenScaleY;
    uv[0].y = 0.0f;
    uv[0].x = 0.0f;
    uv[1].x = 1.0f;
    uv[3].y = 1.0f;
    uv[2].y = 1.0f;
    uv[2].x = 1.0f;
    float right = (TSB_BookX + 512.0f) * g_screenScaleX;
    pos[1].x = right;
    *(DWORD*)&pos[2].x = *(DWORD*)&right;
    pos[1].y = g_screenScaleY * TSB_BookY;
    float bottom = (TSB_BookY + 256.0f) * g_screenScaleY;
    pos[2].y = bottom;
    *(DWORD*)&pos[3].y = *(DWORD*)&bottom;
    pos[3].x = g_screenScaleX * TSB_BookX;
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)DAT_0056b0ac)->DrawQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);`: commit f85f30c).
    g_renderDevice->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, *(Color*)&color, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x445e50
// SYMBOL: _$E49
typedef void Generated_445e50();

// FUNCTION: RALLYTROPHY 0x445e70
// SYMBOL: _$E48
typedef void Generated_445e70();
