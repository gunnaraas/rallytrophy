// x87 control-word helpers and FastMathTables (0x4a7d30..0x4a7dc0).
// Formerly src/unk_4a7d30.cpp.
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a7f00 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "bitmap_ops.h"
#include "x87_xform.h"

// Mantissa lookup tables for fast reciprocal and reciprocal-square-root approximations. Index = top 12
// mantissa bits (bit 11 selects the exponent parity for the square-root tables).
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
static unsigned int g_fpuControlSaved;
static unsigned short g_savedFpuControlWord;
unsigned int g_reciprocalSqrtTable[4096]; // 1 / sqrt(x): exponent delta | mantissa [0x573bc0]

static inline unsigned int FloatBits(float f) { return *(unsigned int*)&f; }

class FastMathTables {
public:
    FastMathTables();
};

// x87 control word of the last SaveFpuControlWord() call (set by 0x4a7d30).
unsigned int g_sqrtTable[4096]; // sqrt(x): mantissa only [0x56fbc0]
unsigned int g_reciprocalTable[4096]; // 1 / x: exponent delta | mantissa [0x56bbc0]

// Why it matches: the original builds the forced control word in one hand-written asm block (mov ax,control; and/or/and; mov forced,ax;
// fldcw forced) with C-style tests on the stack word, and returns it as a 16-bit value (mov ax,cx).
// History: analysis/history/winmain.md
// asm-kept: fstcw/fldcw have no VC6 C form (_controlfp is a CRT call); the original builds the new word in one hand-written block.
// FUNCTION: RALLYTROPHY 0x4a7d30
// SYMBOL: ?SaveFpuControlWord@@YGGXZ
// original: FUN_004a7d30
unsigned short __stdcall SaveFpuControlWord(void)
{
    unsigned short control;
    unsigned short forced;
    __asm fstcw control
    // Force 24-bit precision (bits 8-9 cleared, 0x3f exception masks set) and round-to-nearest (bits 10-11 cleared).
    // 2026-12-24 (iteration 348): "64-bit" is wrong: bits 8-9 = 00 is 24-bit precision (11 would be 64-bit). docs/behaviour/determinism.md.
    if ((control & 0x300) || (control & 0x3f) != 0x3f || (control & 0xc00)) {
        __asm {
            mov ax, control
            and ax, 0xfcff
            or ax, 0x3f
            and ax, 0xf3ff
            mov forced, ax
            fldcw forced
        }
    }
    if (!g_fpuControlSaved) {
        g_savedFpuControlWord = control;
        g_fpuControlSaved = 1;
    }
    return control;
}

// asm-kept: fldcw has no VC6 C/C++ form (_controlfp is a CRT call, not this instruction).
// FUNCTION: RALLYTROPHY 0x4a7d90
// original: FUN_004a7d90 (SetFpuControlWord)
void SetFpuControlWord(unsigned short control)
{
    __asm fldcw control
}

// asm-kept: fstcw/fldcw have no VC6 C/C++ form (_controlfp is a CRT call, not these instructions).
// FUNCTION: RALLYTROPHY 0x4a7da0
// original: FUN_004a7da0 (GetFpuControlWord)
unsigned short GetFpuControlWord()
{
    unsigned short control;
    __asm fstcw control
    if (g_fpuControlSaved)
        __asm fldcw g_savedFpuControlWord
    return control;
}

// FUNCTION: RALLYTROPHY 0x4a7dc0
FastMathTables::FastMathTables()
{
    double ln2 = log(2.0);
    for (int i = 0; i < 4096; i++) {
        unsigned int bits = FloatBits((float)pow(2.0, -(log(i * 0.000244140625f + 1.0f) / ln2)));
        g_reciprocalTable[i] = ((bits - 0x3f800000) & 0x7f800000) | (bits & 0x7fffff);
        float x = (i & 0x7ff) * 0.00048828125f + 1.0f;
        if (!(i & 0x800))
            x += x;
        double e = log(x) / ln2 * 0.5;
        g_sqrtTable[i] = FloatBits((float)pow(2.0, e)) & 0x7fffff;
        bits = FloatBits((float)pow(2.0, -e));
        g_reciprocalSqrtTable[i] = ((bits - 0x3f800000) & 0x7f800000) | (bits & 0x7fffff);
    }
}

FastMathTables g_fastMathTables; // 0x56bbbc: builds the three tables before main

// FUNCTION: RALLYTROPHY 0x4a7ee0
// SYMBOL: _$E19

// FUNCTION: RALLYTROPHY 0x4a7ef0
// SYMBOL: _$E18
