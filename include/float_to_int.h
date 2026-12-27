// The FloatToInt helper shared by all users.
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
