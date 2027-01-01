// Vec3Slot::Spline.
// History: analysis/history/model_triangle_cache.md
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "bitmap_ops.h"

// Returns the Catmull-Rom spline value between p1 and p2. x, y and z hold t, t^2 and t^3 of the parameter.
// FUNCTION: RALLYTROPHY 0x4a7f30
float Vec3Slot::Spline(float p0, float p1, float p2, float p3)
{
    float a = p0 * -0.5f;
    return ((p1 * 1.5f + a) - p2 * 1.5f + p3 * 0.5f) * z
        + (p0 - p1 * 2.5f + p2 * 2 - p3 * 0.5f) * y
        + (p2 * 0.5f + a) * x + p1;
}
