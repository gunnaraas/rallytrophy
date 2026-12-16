// Credits screen helpers (0x425d80-0x426690): global state and credit-text parser.
#include <string>
#include <vector>
#include <math.h>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_425d80.h"
#include "unk_450ee0.h"
#include "unk_4acd60.h"
// 2026-12-15 (iteration 241): game is read as the Game (was the GameView view): the Game class and its remaining prerequisite headers.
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
#include "unk_4303e0.h"

// 0x5089b0: vector of credit lines (allocator byte, start, finish, end of storage)
struct CreditVector : std::vector<CreditLine*> {
    iterator Erase(iterator first, iterator last); // 0x484380
    void Resize(unsigned int n, CreditLine* const& x = (CreditLine*)0)
    {
        if (size() < n) {
            insert(end(), n - size(), x);
        } else if (n < size()) {
            iterator f = begin() + n;
            Erase(f, end());
            _Last = f;
        }
    }
    void Reset() { Resize(0); }
};
static std::vector<CreditLine*> DAT_005089b0;
#define CREDIT_RESET() ((CreditVector&)DAT_005089b0).Reset()
extern float DAT_00508940;
extern CreditLine* DAT_00508944[25];
extern int DAT_005089a8;
static int DAT_005089c0;
static int DAT_005089c4;
static char DAT_005089c8[16];
static char DAT_005089d8[256];
extern char __fastcall FileReadByte(void* file);
extern int __fastcall FUN_004a5f70(File* file);
extern void __fastcall FUN_004c1290(int);

// FUNCTION: RALLYTROPHY 0x425d90
// SYMBOL: _$E18
typedef void Generated_425d90();

// FUNCTION: RALLYTROPHY 0x425db0
// SYMBOL: _$E20
typedef void Generated_425db0();

// Credit text colours (compiler-generated $E initialiser and atexit registration).
Color DAT_00508930[4] = { Color(0xffffffff), Color(0xff00c0ff), Color(0xffff0000), Color(0xfffbb44f) };

// FUNCTION: RALLYTROPHY 0x425df0
// SYMBOL: _$E23
typedef void Generated_425df0();

// FUNCTION: RALLYTROPHY 0x425e20
// SYMBOL: _$E25
typedef void Generated_425e20();

// original: FUN_004263f0 (flush the parsed line into the credit-line vector)
// FUNCTION: RALLYTROPHY 0x4263f0
void __stdcall AddCreditLine()
{
    CreditLine* line = new CreditLine;
    line->color = 0;
    line->pad = 0;
    line->text = 0;
    if (DAT_005089c4 > 0) {
        line->text = new char[DAT_005089c4 + 1];
        memcpy(line->text, DAT_005089d8, DAT_005089c4);
        line->text[DAT_005089c4] = 0;
    }
    for (int i = 0; i < DAT_005089c0; i++) {
        switch (DAT_005089c8[i]) {
        case '0': line->color = 0; break;
        case '1': line->color = 1; break;
        case '2': line->color = 2; break;
        case '3': line->color = 3;
        }
    }
    DAT_005089c4 = 0;
    DAT_005089c0 = 0;
    DAT_005089b0.push_back(line);
}

// original: FUN_004262b0 (parse data\language\credits.txt)
// FUNCTION: RALLYTROPHY 0x4262b0
// Reads the credits file byte by byte: '\n' flushes the line, '\\' makes the next byte a colour digit
// (collected in DAT_005089c8), '\r' is skipped, anything else is line text.
void __fastcall LoadCredits(int)
{
    DAT_005089b0.resize(0);
    memset(DAT_00508944, 0, sizeof(DAT_00508944));
    DAT_00508940 = 0;
    DAT_005089a8 = 0;
    File file;
    file.Open("data/language/credits.txt", 0x81);
    DAT_005089d8[0] = 0;
    DAT_005089c4 = 0;
    DAT_005089c0 = 0;
    int escaped = 0;
    while (!FUN_004a5f70(&file)) {
        char c = FileReadByte(&file);
        if (c == '\r')
            continue;
        if (c == '\n') {
            AddCreditLine();
            escaped = 0;
        } else if (escaped == 0) {
            if (c == '\\') {
                escaped = 1;
                continue;
            }
            DAT_005089d8[DAT_005089c4++] = c;
        } else {
            DAT_005089c8[DAT_005089c0++] = c;
            escaped = 0;
        }
    }
    file.Close();
}

extern float DAT_004e1530, DAT_004e13d0, DAT_004e1348, DAT_004e1524, DAT_004e14c0;
extern double DAT_004e1528;

// 2026-12-15 (iteration 207): FloatToInt is the one in include/float_to_int.h; the old comment line follows.
// Float to int with the x87 default rounding (inline assembler, as in the original).
#include "float_to_int.h"
extern unsigned char DAT_0057ba35, DAT_0057ba43, DAT_0057ba48;
// The credits font is a WrappedGlyphFont (ctor 0x4a9520, dtor 0x4a95d0; include/unk_4acd60.h).

// original: FUN_00425e50 (credits screen main loop)
// FUNCTION: RALLYTROPHY 0x425e50
// Compute the ring index into a local first (`int idx = (slot + 1) % 25;`), then store via
// DAT_005089b0[DAT_005089a8++].
// The font string at 0x4f6940 is a guess (not read from rdata).
// History: analysis/history/unk_425d80.md
void __fastcall FUN_00425e50(MenuGame* game)
{
    LoadCredits((int)game);
    BinkVideo* video = new BinkVideo("data/video/credits.bik", DAT_0056b0ac, 0);
    ((NetSession*)video)->FUN_0048e660();
    WrappedGlyphFont* text = new WrappedGlyphFont(DAT_0056b0ac, "data/global/fonts/mpfont32ariel", DAT_0056aea8, DAT_0056aeac);
    int done = 0;
    int first = 1;
    DAT_0056b0bc->ClearKeys();
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
#if 0 // 2026-12-16 (iteration 248): MenuGame is Game: the interim view cast is gone
    ((Game*)game)->SwitchMusic(2, 0);   // 2026-12-15 (iteration 241): interim view cast: MenuGame (game) is a view of the Game; was `(GameView*)`
#endif
    game->SwitchMusic(2, 0);
    Timer timer;
    timer.Reset();
    while (PumpMessages(0) && !done) {
        if (first) {
            first = 0;
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            DAT_0056b0bc->ClearKeys();
        }
        game->Update();
        if (DAT_0057ba20 || DAT_0057ba43 || DAT_0057ba35 || DAT_0057ba48)
            done = 1;
        video->Update();
        timer.Update();
        float oldPos = DAT_00508940;
        DAT_00508940 = timer.m_deltaSec * 1.5f + DAT_00508940;
        int now = FloatToInt((float)floor(DAT_00508940));
        int slot = FloatToInt((float)floor(oldPos));
        int crossed = now - slot;
        while (crossed > 0) {
            int idx = (slot + 1) % 25;
            DAT_00508944[idx] = DAT_005089b0[DAT_005089a8++];
            if (DAT_005089b0.begin() == 0 || !((unsigned)DAT_005089a8 < (unsigned)DAT_005089b0.size()))
                DAT_005089a8 = 0;
            crossed--;
            slot++;
        }
        while (DAT_00508940 >= DAT_004e13d0)
            DAT_00508940 -= DAT_004e13d0;
        if (DAT_0056b0ac->BeginScene()) {
            video->Render(DAT_0056b0ac);
            float head = DAT_00508940; head += DAT_004e1348;
            double pos = head >= DAT_004e13d0 ? head - DAT_004e13d0 : head;
            int index = FloatToInt((float)floor(pos));
            double frac = (pos - floor(pos)) * DAT_004e1528;
            float x = DAT_0056aea8; x *= DAT_004e1524;
            float y = DAT_0056aeac * frac;
            for (int n = 25; n != 0; n--) {
                CreditLine* line = DAT_00508944[index % 25];
                if (line && line->text) {
                    const char* s = line->text;
                    unsigned c = DAT_00508930[line->color].value;
                    text->color.value = c;
                    text->Print(DAT_0056b0ac, x, y, s, 0, 1.0f, 1.0f);
                }
                index++;
                float step = DAT_0056aeac; step *= DAT_004e14c0;
                y = step + y;
            }
            DAT_0056b0ac->EndScene();
            DAT_0056b0ac->Present();
        }
    }
    if (video) {
        video->~BinkVideo();
        operator delete(video);
    }
    delete text;
    for (unsigned i = 0; i < DAT_005089b0.size(); i++) {
        operator delete(DAT_005089b0.begin()[i]->text);
        operator delete(DAT_005089b0.begin()[i]);
    }
    CREDIT_RESET();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
    DAT_0056b0bc->ClearKeys();
}
