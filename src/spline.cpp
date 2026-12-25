// SplineCoefficients::Eval (0x4a7f30).
// Formerly src/unk_4a7f30.cpp.
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a7fa0 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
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

// Catmull-Rom spline value between p1 and p2 for the stored powers t, t^2, t^3 of the parameter.
// 2026-12-24 (iteration 340): the class is Vec3Slot (include/unk_481390.h), as every caller has it (was SplineCoefficients here). Previous lines: commit a8c87605.

// FUNCTION: RALLYTROPHY 0x4a7f30
float Vec3Slot::Spline(float p0, float p1, float p2, float p3)
{
    float a = p0 * -0.5f;
    return ((p1 * 1.5f + a) - p2 * 1.5f + p3 * 0.5f) * z
        + (p0 - p1 * 2.5f + p2 * 2 - p3 * 0.5f) * y
        + (p2 * 0.5f + a) * x + p1;
}
