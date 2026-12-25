// The one FloatToInt helper (iteration 207, Car plan step 3a): it used to be defined in car_tyre_smoke.h,
// model_triangle_cache.h and 18 identical file-local copies.
#ifndef FLOAT_TO_INT_H
#define FLOAT_TO_INT_H

// Float to int with the x87 default rounding (inline assembler, as in the original).
inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

#endif
