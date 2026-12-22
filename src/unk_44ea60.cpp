// SlotMenu (0x44ea60-0x450edf): the eight-slot list screen. Map: analysis/range-44ea60.md; classes in
// include/unk_44ea60.h.
// Work groups: A (lifecycle, Setup, Run, BuildRects: prefix A_), B (RefreshSlots, DrawCaret, Draw), C (Frame: prefix C_),
// D (DrawField: prefix SMD_).
#include <string>
#include <stddef.h>
#include "nullstr.h"
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "hud_prims.h"
#include "unk_4303e0.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <vector>

// ---- Group A ----
// A 2D point whose copy constructor is out of line (0x424300).
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
struct A_Point {
    A_Point() {}
    A_Point(const A_Point& other);     // 0x424300
    ~A_Point() {}
    float x, y;
};
#endif
// The HUD rectangle as BuildRects calls it: constructor 0x4390a0 out of line.
#if 0   // 2026-12-15 (iteration 227): Pair / A_Rect of include/hud_pair.h
class A_Rect {
public:
    A_Rect(A_Point topLeft, HudPoint bottomRight);   // 0x4390a0
    float f[5];
};
#endif

// Layout constants of the 1024x768 design space (kept as named constants: the original does not fold them).
static const float A_LEFT = 54.0f;       // title and back text x
static const float A_TOP = 262.0f;       // first row
static const float A_TITLEY = 142.0f;    // Slot3 header text y
static const float DF_RIGHT = 908.0f;    // right-aligned record text x
static const float A_PITCH = 42.0f;      // row pitch
static const float A_BACKY = 610.0f;     // back text y
static const float A_TITLEX = 54.0f;     // Slot3 header text x (its own constant at 0x4e19dc)
static const float A_COLX = 485.0f;      // slot column x
static const float A_ROWY = 260.0f;      // slot rows y
// A_MARGIN (20.0f) is the pooled literal 0x4e1654 in the original: written as the literal (iteration 188).
// A_TITLEW (420.0f) is the pooled literal 0x4e16a0 in the original: written as the literal (iteration 188).
// A_BACKW (200.0f) is the pooled literal 0x4e1648 in the original: written as the literal (iteration 187).
// A_SLOTW (430.0f) is the pooled literal 0x4e169c in the original: written as the literal (iteration 188).
// A_BACKMARGIN (10.0f) is the pooled literal 0x4e1330 in the original: written as the literal (iteration 188).

// FUNCTION: RALLYTROPHY 0x44ea60
SlotMenu::SlotMenu()
{
    m_selected = 0;
    m_state = 0;
}

// FUNCTION: RALLYTROPHY 0x44ead0
// SYMBOL: ??_GSlotMenu@@UAEPAXI@Z
typedef void Generated_44ead0();

// FUNCTION: RALLYTROPHY 0x44eaf0
SlotMenu::~SlotMenu()
{
    Release();
}

// FUNCTION: RALLYTROPHY 0x44eb60
// Evidence: ev_94392a4f4c7f0f32c6614794aa714c68ec62939dfe64d102fd817b4a11bb08d1.
// Store the game pointer before float setup and reuse y for target stack slots.
void SlotMenu::Setup(MenuGame* game)
{
    if (m_state) {
        return;
    }
    m_game = game;
    m_state = 1;
    float x = A_LEFT * DAT_0056aea8;
    float y = A_TOP * DAT_0056aeac;
    labels[0].text = GetText(0x170);
    labels[0].x = x;
    labels[0].y = y;
    y = A_BACKY * DAT_0056aeac;
    labels[1].text = GetText(0x18);
    labels[1].x = x;
    labels[1].y = y;
    float sx = A_COLX * DAT_0056aea8;
    float sy = DAT_0056aeac * 260.0f; // literal preserves target global/constant operand order
    float step = A_PITCH * DAT_0056aeac;
    for (int i = 2; i < 10; i++) {
        labels[i].x = sx;
        labels[i].y = sy;
        sy += step;
    }
    BuildRects();
}

// FUNCTION: RALLYTROPHY 0x44ed70
int SlotMenu::Run(MenuGame* game)
{
    Setup(game);
    return Frame();
}

// ---- Group C: Frame ----
// The renderer's two extra fields the screen loop uses.
class C_Device : public RenderDevice {
public:
    int busy;                          // 0x2c
    BYTE unk30[0x5c - 0x30];
    int pending;                       // 0x5c: typed characters waiting
};
// The game object's confirmation dialog (0x436250), and the profile object at +0x2dcc.
// 2026-12-15 (iteration 204): C_Game is gone: Game::FUN_00436250 (include/unk_4303e0.h); the old text follows.
// class C_Game : public MenuGame {
// public:
//     int FUN_00436250(MenuScreen* screen);
// };
class C_Profile : public Player {
public:
    void FUN_0044d260(int slot);
};
// std::string operations the original keeps out of line at some call sites and expands inline at others (VC6 spends
// a small inline budget per function). The view has the layout of std::string (allocator, _Ptr, _Len, _Res);
// Tidy 0x402700, Grow 0x402980, Eos 0x402960, Split 0x402bd0, assign(const char*, n) 0x404ba0, assign(x, pos, n)
// 0x4024f0, erase 0x408de0.
// The mouse-warp temporary: inline constructor and empty destructor (see FA2_Point in unk_44b930.cpp).
struct C_WarpPoint {
    C_WarpPoint(float px, float py)
    {
        x = px;
        y = py;
    }
    ~C_WarpPoint() {}
    float x, y;
};

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct C_Str {
    BYTE alloc[4];
    char* ptr;
    unsigned int len;
    unsigned int res;
    void Tidy(bool built);             // 0x402700
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    void Split();                      // 0x402bd0
    void AssignN(const char* s, unsigned int n); // 0x404ba0
    void Assign(const std::string& x, unsigned int pos, unsigned int n); // 0x4024f0
    void Erase(unsigned int pos, unsigned int n); // 0x408de0
    const char* CStr() const { return ptr ? ptr : NullStr::Get(); }
    static unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    // assign(x, 0, npos) expanded; the nested erase calls and _Eos stay calls
    void AssignInline(const C_Str* x)
    {
        unsigned int m = x->len;
        unsigned int n;
        unsigned int lim = std::string::npos;
        if (lim < m) {
            m = lim;
        }
        if (this == x) {
            Erase(m, std::string::npos);
            Erase(0, 0);
        } else if (0 < m && m == x->len && Refcnt(x->CStr()) < 254) {
            Tidy(true);
            ptr = (char*)x->CStr();
            len = x->len;
            res = x->res;
            ++Refcnt(ptr);
        } else if (Grow(n = m, true)) {
            std::char_traits<char>::copy(ptr, x->CStr(), n);
            Eos(n);
        }
    }
    // erase(0, npos) expanded: _Split as a call, _Eos expanded
    void EraseAll()
    {
        unsigned int m = std::string::npos;
        Split();
        if (len < m) {
            m = len;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr, ptr + m, len - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                EosInline(n);
            }
        }
    }
    // erase(pos) expanded: _Split as a call, _Eos expanded
    void EraseFromA(unsigned int pos)
    {
        unsigned int m = std::string::npos;
        if (len < pos) {
            std::_Xran();
        }
        Split();
        if (len - pos < m) {
            m = len - pos;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr + pos, ptr + pos + m, len - pos - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                EosInline(n);
            }
        }
    }
    // erase(pos) expanded: _Split expanded, _Eos as a call
    void EraseFromB(unsigned int pos)
    {
        unsigned int m = std::string::npos;
        if (len < pos) {
            std::_Xran();
        }
        if (ptr != 0 && Refcnt(ptr) != 0 && Refcnt(ptr) != 255) {
            const char* temp = ptr;
            Tidy(true);
            AssignN(temp, strlen(temp));
        }
        if (len - pos < m) {
            m = len - pos;
        }
        if (0 < m) {
            std::char_traits<char>::move(ptr + pos, ptr + pos + m, len - pos - m);
            unsigned int n = len - m;
            if (Grow(n, false)) {
                Eos(n);
            }
        }
    }
    // append(count, ch): _Grow and _Eos as calls
    void AppendFill(unsigned int count, char ch)
    {
        if (std::string::npos - len <= count) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < count && Grow(n = count + len, false)) {
            std::char_traits<char>::assign(ptr + len, count, ch);
            Eos(n);
        }
    }
    // resize(n) with the variants above
    void ResizeA(unsigned int n)
    {
        n <= len ? EraseFromA(n) : AppendFill(n - len, '\0');
    }
    void ResizeB(unsigned int n)
    {
        n <= len ? EraseFromB(n) : AppendFill(n - len, '\0');
    }
    // operator+=(char): _Grow as a call, _Eos expanded
    // 2026-12-15 (iteration 242): as the header's append(1, ch) (two levels; the count parameter gives the original's
    // len-before-ptr load of `ptr + len`).
    void AppendN(unsigned int count, char ch)
    {
        if (std::string::npos - len <= count) {
            std::_Xlen();
        }
        unsigned int n;
        if (0 < count && Grow(n = len + count, false)) {
            std::char_traits<char>::assign(ptr + len, count, ch);
            EosInline(n);
        }
    }
    // _Eos expanded (through char_traits::assign as the header: puts the movsx of ch before the len/ptr loads)
    void EosInline(unsigned int n)
    {
        std::char_traits<char>::assign(ptr[len = n], char(0));
    }
    void AppendChar(char ch)
    {
        AppendN(1, ch);
    }
};
#define C_STR(s) ((C_Str*)&(s))
#define C_ASSIGN(dst, src) C_STR(dst)->Assign(src, 0, std::string::npos)
#define C_ERASE(dst) C_STR(dst)->Erase(0, std::string::npos)
// File-local view of the Game object (DAT_0056b0c8) at the heap object pointer +0x2dcc (Game::save in unk_4303e0.h
// is an untyped GameSave there; this module sees it as the profile / slot store).
// The pointer at Game+0x2dcc (MenuGame::save, a SaveGame in the header) is the profile / slot store here.
typedef char AssertMenuGameSave[offsetof(MenuGame, save) == 0x2dcc ? 1 : -1];
static __forceinline C_Profile* ProfileOf(void* game) { return (C_Profile*)((MenuGame*)game)->save; }
#define C_PROFILE ProfileOf(m_game)

// NONMATCHING: RALLYTROPHY 0x44ed90
// 3386 vs 3386 bytes (2026-11-13 pass: 155 -> 135 insns differ); frame layout, EH states, call sequence and the hand-expanded std::string sites match. Left: the
// Esc/Enter cancel paths are not tail-merged (the mouse warps now use the C_WarpPoint argument temporary, which
// fixed their store order).
// Tried 2026-10-30 night: local C_Str* + volatile editing store at the Esc cancel site 161->155; tail-merge with the Enter-reject site only happens with the same form at both (then survivor/stub layout is reversed vs original, 163).
// Tried 2026-11-01: goto cancel label (Esc block as target from Enter-reject and vice versa; with/without lt+volatile; if/else forms): Esc block then matches but VC6 still duplicates the Enter-reject inline and any goto moves sx/sy/saved/c stack slots (sx 0x34->0x24, saved +8), 314->396 diff lines; sx/sy/string decl reorders did not undo the shift.
// Tried 2026-11-13: shared C_Profile* pr for the two Enter-save calls (size 3391->3386, -17 insns), AssignInline min() as lim<m (-3); no gain: ptr-form/goto-with-lt (frame +8, regalloc shift), if/else swaps, bad/ok flag forms, AppendChar store forms, n=len-1 forms. Remaining: Esc/reject head+tail split (orig has a real join: head 'lea;mov editing;lea' then shared tail), reject blocks laid out after success (je stub).
// Tried 2026-12-06 (rung 10, Sonnet): C_PROFILE as a forceinline ProfileOf(m_game) helper evaluates the object before the arguments like the original (drops the shared `pr`, which had only offset the size); backspace length read through the typed labels[m_selected].text.length() (original reads len via the label base, then adds 0x20: dec/js). Instruction-diff lines 108 -> 73 but size 3386 -> 3394 (cancel blocks). No gain: `!= done/wait` (test, folded), `== 0` with swapped if/else (same code), AppendChar ptr+len spellings (orig loads len first), plain/lt/volatile Esc x reject forms: any `lt` local in the two reject sites merges Esc fully into reject 1 (3362 bytes); orig merges only the push/call tail (Esc head uses ecx as temp, reject heads eax).
// Tried 2026-12-08 (rung 3): a flag (`int ok = 1; if (kind > 0 && F(this) == 0) ok = 0; if (ok) {save} else {reject}`) lays the reject blocks out AFTER the save (je stub, the original's order; any if/else/goto/&&/|| spelling gives reject-first), which lets reject 1 jump into the Esc tail like the original; reject forms `editing = 0; C_Str* lt = ...; lt->Assign(...)` (this first, store first) and the same for Esc, no volatile; `C_Str* le = ...; le->Erase(0, npos)` for the empty-slot erase. 3394 -> 3384 bytes, differing bytes 1950 -> 237 (insdiff lines 71 -> 21). Left: `cmp eax,ebx` vs `test eax,eax` after FUN_00436250 (== done / == wait change nothing), register swap (edx/ecx) in the editing=1 saved assign, byte-store operand order [eax+esi] in AppendChar/ResizeA, one x87-free AppendChar load order.
// Tried 2026-12-08 (rung 1, j1): `int ok = 0; if (kind > 0) ok = F(this); else ok = 1;` at the first Enter site gives `cmp eax,ebx` (a `== 0` test inside the flag condition, a zero local, done/wait/dir all fold to `test`; `== first` compares to a stack slot); `const std::string& src = labels[m_selected].text; C_STR(saved)->Assign(src, 0, npos)` fixes the edx/ecx swap and the [eax+esi] store orders (237 -> 223). Left: AppendChar `ptr + len` (orig: mov eax,len; mov edx,ptr; add edx,eax; ours folds the ptr load into the add, -2 bytes); ptr+(int)len, len+ptr, &ptr[len], local copies, End()/Size() helpers, n-len count (+36 bytes), ptr+(n-1) all no gain.
// Tried 2026-12-08 (rung 2, u1): ~20 more AppendChar forms for the last hunk (direct ptr[len]=ch, assign(ptr[len],ch), memset, ptr[len++], hand loops, Eos(n) tail, local len/ptr copies, p+=l); all either keep 13 insdiff lines/3384 or move to 3379-3382 with 16-53 lines; no gain, 3384 vs 3386 and 223 differing bytes unchanged.
// Tried 2026-12-09 (rung 7, types): the last hunk (orig: movsx ch; mov eax,len; mov edx,ptr; add edx,eax; built loads ptr before the movsx and folds len into the add) is untouched by C_Str.len as int, a const char& parameter, n = len + 1 / separate n init, len+ptr, &*(ptr+len), &ptr[len], ptr+len*1u, ptr+(len&~0u), len/ptr locals (all fold back, 5 insdiff lines, 3384 bytes, 223 differing), *(ptr+len)=ch (8); the orig's asm shows the count-1 fill expanded to a byte store, so no n-len count is involved; no type hypothesis moves it.
// Tried 2026-12-09 (rung 9, 1.00 witness at 0x449290, ratio 0.69, RefreshSlots inlined there): the AppendChar hunk is the same shape in 1.00 (movsx edx,ch; mov ecx,len; mov eax,ptr; add eax,ecx; mov [eax],dl; mov dh,dl), so the source did not change and len is loaded before ptr in both builds; only regs differ. New forms (len copy e, (unsigned)ptr+len, ptr+(n-1), n-len count, ptr copy d) all keep 5 insdiff lines or worse (11/29/23); no gain.
// 2026-12-13 (iteration 141, rung 3b, ~45 compiles): AppendChar load order again: forceinline Size()/Ptr()/At()/Fill() helpers in every argument order (arg eval order moves nothing), `Myptr()` with null test (+11), fill_n/hand fill loops, n-len count loops, `ptr[len+0u]`, len/ptr locals, store-before-len=n orders: all 5 insdiff lines/3384 bytes or worse (direct byte store forms 8 lines/3382). No gain; unchanged.
// 2026-12-15 (iteration 242, ~85 compiles): 3384 -> 3386 B (original size), 223 -> 1 differing byte. Lever: AppendChar as the
// header's two levels, operator+=(c) -> append(1, c) (C_Str::AppendN with a count parameter, `0 < count &&` kept: without it
// 3384 B; a literal 1 in the memset also 3384 B) and _Eos as an inline helper through char_traits::assign (EosInline; the plain
// `ptr[len = n] = 0` leaves the movsx after the len load, 9 B). Left: the _Eos store `mov [edi+ecx],0` (n base, ptr index) is
// built `[ecx+edi]`; the literal-1 forms (3384 B) and the Erase sites give n base, every count-parameter form gives ptr base.
// No change from: char() / 0 / *(n + ptr) / (len = n)[ptr] / `len = n; ptr[n]` / p local (9 B) Eos forms, EosInline before
// AppendN, C_Str& returns, size_t types, const char& ch, (unsigned)1 / a local `one`, AppendN(1, c) called directly, nested
// ifs / `if (0 < count) { unsigned n = len + count; ... }` / n declared first, `len + 1` / `count + len` / `len + ptr`,
// __forceinline on any of the three, a C_Str* local at the site, `C_Str* lt` at the second reject site; real
// `text += c` inlines _Grow (3448 B). Not a symbol-count tie: 0-8, 12..60 typedefs before Frame and 1-8 unused locals: no flip.
// 2026-12-15 (iteration 243, ~25 compiles): the stand-in is already VC6's own <xstring> shape (operator+=(_E) -> append(1, _C) ->
// _Eos(_N) = `_Tr::assign(_Ptr[_Len = _N], _E(0))`, _Ptr/_Len/_Res unsigned, _Grow's default `_Trim = false`). The real header does
// not give the n base either: `labels[m_selected].text += c` with 8 trailing inline calls (probe only) calls _Grow like the original
// and still stores `[ecx+edi]` (3390 B, 94 differing from the probe calls). Standalone probes: the operand order of both `ptr + len`
// (fill) and `ptr + n` (_Eos) flips per FUNCTION, not per site (a std::string local plus two `c_str()` calls before the loop flips
// both to len/n base, a local with only a destructor or a char buffer does not); in Frame the fill keeps ptr base and only _Eos is
// n base in the original. No change from: plain `ptr[len = n] = 0` in EosInline (9 B), ResizeB as the header's resize(n) ->
// resize(n, char()) with EraseFromB(pos, m = npos), 1-16 nested inline calls in an unused local at the top of Frame.
// 2026-12-18 (iteration 268, ~5 compiles, levers of iterations 264-267): still 1 byte (the _Eos store `[ecx+edi]`, original
// `[edi+ecx]`). Lever (b) (a CSE temp ranks unlike a named local): n unnamed, `Grow(len + count, false)` ... `EosInline(len + count)`,
// reloads len after the fill store (3390 B / 201) and the store is still ptr base (`inc eax; mov [esi+8],eax; mov [ecx+eax],0`);
// `const unsigned int&` parameters on EosInline(n) and on AppendN(count), the _Eos body written directly in AppendN, `this->EosInline(n)`,
// a parameter copy `unsigned int n = count;` inside EosInline: identical. Levers (a) / (c) / (d) have no candidate (no
// slot hunk; n block-scoped was tried 2026-12-15; no second quantity). Exe scan: Frame's three _Eos stores (0x44f745, 0x44f7f3,
// 0x44f9b5) are all n base in the original (ours: the two Erase sites are, this one is not); the other expanded append(1, c) in the
// exe (0x48c4b0) is ptr base, with ptr loaded before len.
// 2026-12-22 (iteration 300, ~250 compiles, c2.dll read and traced): the store order is a sort on symbol-number hashes: the ptr
// address temp is number 1787 (mod 4 = 3) and must be 0, 1 or 2 mod 4, so the original has a different count of expressions that
// survive to the shared-expression pass before it (NOTES "Iteration 300"; tools/c2trace). EraseAll / EraseFromA now use EosInline.
// original: FUN_0044ed90
int SlotMenu::Frame()
{
    HudPoint mouse;
    int done = 0;
    std::string saved;
    std::string unused;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    float sx = DAT_0056b0ac->GetWidth() * 0.0009765625f;
    float sy = DAT_0056b0ac->GetHeight() * 0.0013020834f;
    clock = timeGetTime();
    editing = 0;
    DAT_0056b0bc->ClearKeys();
    int first = 1;
    m_selected = 0;
    RefreshSlots();
    ((C_Device*)DAT_0056b0ac)->busy = 1;
    DAT_0056b0ac->vf09();
    int wait = 0;
    while (PumpMessages(wait) && !done) {
        int hit;
        m_game->Update();
        mouse = *(HudPoint*)&DAT_0057ba00;
        if (first) {
            first = 0;
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            hit = HitTest(mouse, 0, 9);
            if (hit != -1) {
                m_selected = hit;
            }
        }
        if (!DAT_0056b0ac->m_active) {
            wait = (int)DAT_0056b0ac;
            continue;
        }
        wait = 0;
        int dir = 0;
        if (DAT_0057ba28[VK_ESCAPE]) {
            if (m_selected <= 1) {
                done = 1;
                continue;
            }
            if (editing == 0) {
                m_selected = 0;
                dir = 1;
            } else {
                editing = 0;
                C_Str* lt = C_STR(labels[m_selected].text);
                lt->Assign(saved, 0, std::string::npos);
            }
        } else if (DAT_0057ba28[VK_RETURN]) {
            if (m_selected == 1) {
                done = 1;
                continue;
            }
            if (m_selected == 0) {
                m_game->Play(1);
                m_selected = 2;
                float cx = m_items[2]->GetTopLeft().x +
                           (m_items[2]->GetBottomRight().x - m_items[2]->GetTopLeft().x) * 0.5f;
                float cy = m_items[2]->GetTopLeft().y +
                           (m_items[2]->GetBottomRight().y - m_items[2]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                DAT_0056b0c0->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
            } else if (m_selected >= 2 && m_selected <= 9) {
                if (editing) {
                    if (labels[m_selected].text.length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->FUN_00436250(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].text.c_str());
                            C_PROFILE->SetName(records[m_selected - 2].name);
                            C_PROFILE->FUN_0044d260(m_selected - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            C_Str* lt = C_STR(labels[m_selected].text);
                            lt->Assign(saved, 0, std::string::npos);
                        }
                    }
                } else {
                    editing = 1;
                    const std::string& src = labels[m_selected].text;
                    C_STR(saved)->Assign(src, 0, std::string::npos);
                    if (records[m_selected - 2].kind == 0) {
                        C_Str* le = C_STR(labels[m_selected].text);
                        le->Erase(0, std::string::npos);
                    }
                }
            }
        }
        if (DAT_0057ba28[VK_DOWN]) {
            dir++;
        } else if (DAT_0057ba28[VK_UP]) {
            dir--;
        }
        hit = HitTest(mouse, 0, 9);
        if (hit != -1 && dir == 0 && editing == 0) {
            if (m_selected != hit) {
                m_game->Play(0);
            }
            m_selected = hit;
        }
        if (editing == 0) {
            m_selected += dir;
        }
        if (m_selected < 0) {
            m_selected = 0;
        } else if (dir == 1 && m_selected == 2) {
            m_selected = dir;
        } else if (dir == -1 && m_selected == 1) {
            m_selected = 2;
        } else if (m_selected > 9) {
            m_selected = 9;
        }
        if (dir != 0 && editing == 0) {
            m_game->Play(0);
            float cx = m_items[m_selected]->GetTopLeft().x +
                       (m_items[m_selected]->GetBottomRight().x - m_items[m_selected]->GetTopLeft().x) * 0.5f;
            float cy = m_items[m_selected]->GetTopLeft().y +
                       (m_items[m_selected]->GetBottomRight().y - m_items[m_selected]->GetTopLeft().y) * 0.5f;
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            DAT_0056b0c0->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
        }
        if (DAT_0057ba20) {
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[1]->Contains(*DAT_0056b0c0->GetPosition())) {
                done = 1;
                continue;
            }
            // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
            if (m_items[0]->Contains(*DAT_0056b0c0->GetPosition())) {
                m_game->Play(1);
                m_selected = 2;
                float cx = m_items[2]->GetTopLeft().x +
                           (m_items[2]->GetBottomRight().x - m_items[2]->GetTopLeft().x) * 0.5f;
                float cy = m_items[2]->GetTopLeft().y +
                           (m_items[2]->GetBottomRight().y - m_items[2]->GetTopLeft().y) * 0.5f;
                // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
                DAT_0056b0c0->SetPosition((Vec2*)&C_WarpPoint(cx * sx, cy * sy));
            }
            hit = HitTest(mouse, 2, 9);
            if (hit != -1) {
                if (editing) {
                    if (labels[m_selected].text.length() > 0) {
                        int ok = 0;
                        if (records[m_selected - 2].kind > 0) {
                            ok = m_game->FUN_00436250(this);
                        } else {
                            ok = 1;
                        }
                        if (ok) {
                            strcpy(records[m_selected - 2].name, labels[m_selected].text.c_str());
                            C_PROFILE->FUN_0044d260(hit - 2);
                            RefreshSlots();
                            editing = 0;
                        } else {
                            editing = 0;
                            C_ASSIGN(labels[m_selected].text, saved);
                        }
                    }
                } else {
                    editing = 1;
                    C_Str* lab = C_STR(labels[m_selected].text);
                    C_STR(saved)->AssignInline(lab);
                    if (records[m_selected - 2].kind == 0) {
                        lab->EraseAll();
                    }
                }
            }
        }
        if (editing && ((C_Device*)DAT_0056b0ac)->pending > 0) {
            char c = DAT_0056b0ac->ReadChar();
            if (c == 8) {
                int n = (int)labels[m_selected].text.length() - 1;
                if (n >= 0) {
                    C_STR(labels[m_selected].text)->ResizeA(n);
                }
            }
            for (unsigned i = 0; i < strlen("ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                                            "0123456789!%&/()=-+* ");
                 i++) {
                if ("ABCDEFGHIJKLMNOPQRSTUVWXYZ\305\304\326abcdefghijklmnopqrstuvwxyz\345\344\366\334\374"
                    "0123456789!%&/()=-+* "[i] == c) {
                    if (labels[m_selected].text.length() == 0x16) {
                        C_STR(labels[m_selected].text)->ResizeB(0x15);
                    }
                    C_STR(labels[m_selected].text)->AppendChar(c);
                }
            }
        }
#if 0 // 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1). Old line:
        Slot3(0);
#endif
        Draw(0);
        DAT_0056b0bc->ClearKeys();
        DAT_0057ba20 = 0;
        DAT_0057ba24 = 0;
    }
    ((C_Device*)DAT_0056b0ac)->busy = 0;
    int r = m_selected;
    if (done || DAT_0057b9f4) {
        r = -1;
        m_game->Play(2);
    }
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
    DAT_0056b0bc->ClearKeys();
    return r;
}

// original: FUN_0044fad0 (thiscall; creates the ten hit rectangles)
// 2026-12-14 (iteration 187, reloccheck): right edges are width + left (the original's fld/fadd operand order); the back
// rect uses the pooled literal 200.0 (0x4e1648), so A_BACKW is unused.
// FUNCTION: RALLYTROPHY 0x44fad0
void SlotMenu::BuildRects()
{
    float top;
    UIRect* rect;
    Pair a;
    HudPoint b;
    top = A_TOP - 20.0f;
    b.x = 420.0f + A_LEFT;
    a.x = A_LEFT;
    a.y = top;
    b.y = A_PITCH + top;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    b.x = A_LEFT + 200.0f;
    a.x = A_LEFT;
    a.y = A_BACKY - 10.0f;
    b.y = A_BACKY + A_PITCH;
    rect = (UIRect*)new A_Rect(a, b);
    m_items.push_back(rect);
    for (int i = 0; i < 8; i++) {
        b.x = 430.0f + A_COLX;
        a.x = A_COLX;
        a.y = i * A_PITCH + top;
        b.y = (i + 1) * A_PITCH + top;
        rect = (UIRect*)new A_Rect(a, b);
        m_items.push_back(rect);
    }
}

// A VC6 std::string seen through its layout (allocator at +0, pointer, length, reserve). DrawField's string
// operations are expanded to different depths (the inline budget runs out part way through the function), so
// each site is pinned: out-of-line assign/append (0x404ba0/0x403ba0), expansions that call _Eos (0x402960) or set
// the terminator inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SMD_Str {
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
    void AssignCall(const char* s, unsigned int n);   // 0x404ba0
    void AppendCall(const char* s, unsigned int n);   // 0x403ba0
    bool Grow(unsigned int n, bool trim);              // 0x402980
    void Eos(unsigned int n);                         // 0x402960
    static void Xlen();                                      // 0x4bd00b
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
    void AppendC(const char* s)
    {
        unsigned int n = strlen(s);
        if (std::string::npos - len <= n) {
            Xlen();
        }
        if (n > 0) {
            unsigned int total = len + n;
            if (Grow(total, false)) {
                std::char_traits<char>::copy(ptr + len, s, n);
                len = total;
                ptr[total] = 0;
            }
        }
    }
};
#define SMD_L (*(SMD_Str*)&left)
#define SMD_R (*(SMD_Str*)&right)

// original: FUN_0044fd30
// FUNCTION: RALLYTROPHY 0x44fd30
// History: analysis/history/unk_44ea60.md
void SlotMenu::DrawField(int k)
{
    WrappedGlyphFont* text = m_game->rankText;
    std::string left;
    std::string right;
    Color color(DAT_00508c04);
    float x = DAT_0056aea8 * 485.0f;
    float y = DAT_0056aeac * 598.0f;
    char buf[0x20];
    char dateBuf[0x20];
    if (records[k].kind == 1) {
        SMD_L.AssignA(GetText(0x9a));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
        x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(records[k].text, 0);
        text->Print(DAT_0056b0ac, x, y, records[k].text, 0, 1.0f, 1.0f);
    } else if (records[k].kind == 0) {
        return;
    } else {
        SMD_L.AssignA(GetText(0x96));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
        itoa(records[k].kind, buf, 10);
        SMD_L.AssignA(buf);
        x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(left.c_str(), 0);
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = DAT_0056aeac * 18.0f + y;
    x = DAT_0056aea8 * 485.0f;
    SMD_L.AssignA(GetText(0x9f));
    SMD_L.AppendA(": ");
    text->color.value = color.value;
    text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
    SMD_L.AssignB(GetText(0xb4 + records[k].index));
    SMD_L.AppendA(" ");
    SMD_L.AppendA(GetText(0x1b));
    SMD_L.AppendA(" ");
    int v = records[k].value;
    if (DAT_00501458) {
        v -= *(int*)((BYTE*)m_game + records[k].index * 1512 + 0x3680);
    }
    itoa(v, buf, 10);
    SMD_L.AppendA(buf);
    x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(left.c_str(), 0);
    text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
    if (records[k].kind == 1) {
        y = DAT_0056aeac * 18.0f + y;
        x = DAT_0056aea8 * 485.0f;
        SMD_L.AssignB(GetText(0xa0));
        SMD_L.AppendA(": ");
        text->color.value = color.value;
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].count1 > 0) {
            itoa(records[k].count1, buf, 10);
            SMD_L.AssignB(buf);
        } else {
            SMD_L.AssignB("-");
        }
        x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(left.c_str(), 0);
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
        y = DAT_0056aeac * 18.0f + y;
        x = DAT_0056aea8 * 485.0f;
        SMD_L.AssignC(GetText(0xa1));
        SMD_L.AppendD(": ");
        text->color.value = color.value;
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
        if (records[k].count2 > 0) {
            itoa(records[k].count2, buf, 10);
            SMD_L.AssignC(buf);
        } else {
            SMD_L.AssignC("-");
        }
        x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(left.c_str(), 0);
        text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
    }
    y = DAT_0056aeac * 18.0f + y;
    x = DAT_0056aea8 * 485.0f;
    SMD_L.AssignC(GetText(0x171));
    SMD_L.AppendC(": ");
    text->color.value = color.value;
    text->Print(DAT_0056b0ac, x, y, left.c_str(), 0, 1.0f, 1.0f);
    GetDateFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    SMD_R.AssignC(dateBuf);
    GetTimeFormatA(0x400, 0, &records[k].when, NULL, dateBuf, 0x20);
    SMD_R.AppendC(" / ");
    SMD_R.AppendC(dateBuf);
    x = DF_RIGHT * DAT_0056aea8 - text->GetWidth(right.c_str(), 0);
    text->Print(DAT_0056b0ac, x, y, right.c_str(), 0, 1.0f, 1.0f);
}

// FUNCTION: RALLYTROPHY 0x450920
void SlotMenu::RefreshSlots()
{
    for (int i = 0; i < 8; i++) {
        m_game->save->GetSlotInfo(i, &records[i]); // 2026-12-15 (iteration 239): SaveGame::GetSlotInfo (was through the SlotStore view)
        if (records[i].kind) {
            labels[i + 2].text = records[i].name;
        } else {
            labels[i + 2].text = GetText(0x27);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x450a70
// original: FUN_00450a70 (thiscall that never reads this; the by-value Color parameter gives EH state 0)
void SlotMenu::DrawCaret(RenderDevice* device, float x, float y, Color color)
{
    void* material = DAT_0056b0c8->GetMenuItems();
    HudPoint uv[4];
    HudPoint pos[4];
    uv[0].x = uv[3].x = 0.25f;
    uv[0].y = uv[1].y = 0.296875f;
    uv[1].x = uv[2].x = 0.2890625f;
    uv[2].y = uv[3].y = 0.375f;
    pos[0].x = x;
    pos[0].y = y;
    pos[2].x = pos[1].x = DAT_0056aea8 * 12.0f + x;
    pos[1].y = y;
    pos[3].y = pos[2].y = DAT_0056aeac * 24.0f + y;
    pos[3].x = x;
    device->vf35((Sprite*)material);
    // 2026-12-19 (iteration 277): the RenderDevice (previous line `((RaceDeviceSlots*)device)->DrawQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);`: commit f85f30c).
    device->DrawTexturedQuad((Vec2*)pos, (Vec2*)uv, color, 1.0f, 1.0f);
}

// 2026-12-14 (iteration 187, reloccheck): the title x is its own 54.0 constant (A_TITLEX, 0x4e19dc), not A_LEFT.
// FUNCTION: RALLYTROPHY 0x450be0
// original: FUN_00450be0 (vtable slot 3, Draw)
// The caret's skip is `goto next` (label at body end), not `continue`: keeps i in ebp; caret uses the `ly` local.
// Title position goes through named constants (A_LEFT, A_TITLEY): the original loads the constant before the scale.
// History: analysis/history/unk_44ea60.md
// 2026-12-19 (iteration 273): MenuScreen slot 3 is Draw(int noPresent): it draws the screen and presents unless the argument is 1 (Game::ConfirmExit draws the screen under its box with 1) (previous line `void SlotMenu::Slot3(int skipPresent)`: commit bf7c959).
void SlotMenu::Draw(int skipPresent)
{
    MenuGame* game = m_game;
    WrappedGlyphFont* text = game->smallText;
    game->UpdateVideo();
    if (DAT_0056b0ac->BeginScene()) {
        DAT_0056b0ac->vf38(0);
        game->DrawVideo(0);
        text->SetColorObj(Color(DAT_00508bfc));
        text->scaleX = DAT_0056aea8 * 2.0f;
        text->scaleY = DAT_0056aeac * 2.0f;
        text->Print(DAT_0056b0ac, A_TITLEX * DAT_0056aea8, A_TITLEY * DAT_0056aeac, GetText(0x16f), 0, 1.0f, 1.0f);
        text->SetScale(DAT_0056aea8, DAT_0056aeac);
        game->DrawLineBox(480.0f, 240.0f);
        game->DrawLineLoadSave(480.0f, 590.0f);
        for (int i = 0; i < 10; i++) {
            int sel = m_selected;
            int selected = (i == sel);
            Color col;
            col.value = selected ? DAT_00508c0c : DAT_00508c04;
            float ly = labels[i].y;
            float lx = labels[i].x;
            text->color.value = col.value;
            text->Print(DAT_0056b0ac, lx, ly, labels[i].text.c_str(), 0, 1.0f, 1.0f);
            if (i == sel && editing) {
                int elapsed = timeGetTime() - clock;
                if (elapsed >= 80 && !caretOn) {
                    clock = timeGetTime();
                    caretOn = 1;
                } else if (elapsed >= 120) {
                    if (!caretOn) {
                        goto next;
                    }
                    clock = timeGetTime();
                    caretOn = 0;
                }
                if (caretOn) {
                    lx = text->GetWidth(labels[i].text.c_str(), 0) + lx;
                    col.value = 0xffffff;
                    DrawCaret(DAT_0056b0ac, lx, ly, col);
                }
            }
        next:;
        }
        if (m_selected > 1) {
            DrawField(m_selected - 2);
        }
        // 2026-12-15 (iteration 241): was `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);` (DAT_0056b0c8 is the Game; the view cast is gone).
        DAT_0056b0c8->DrawMenuFrame(1, 1, 1, 1, 1, -1.0f);
        // 2026-12-19 (iteration 275): DAT_0056b0c0 is the MouseInput (previous line: commit 495f1c4).
        DrawCursor(*DAT_0056b0c0->GetPosition());
        DAT_0056b0ac->EndScene();
        if (skipPresent != 1) {
            DAT_0056b0ac->Present();
        }
    }
}

// Module end: guard-bit initialiser of the STL header statics and its atexit registration.

// FUNCTION: RALLYTROPHY 0x450eb0
// SYMBOL: _$E23
typedef void Generated_450eb0();

// FUNCTION: RALLYTROPHY 0x450ed0
// SYMBOL: _$E22
typedef void Generated_450ed0();
