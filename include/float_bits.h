// The bit pattern of a float, for integer compares (the original tests the sign and the size of a float so).
#ifndef FLOAT_BITS_H
#define FLOAT_BITS_H

inline int FloatBits(const float& f) { return *(const int*)&f; }

// The same with the float passed by value: VC6 stores the parameter and reads a register copy, so the two forms are not interchangeable.
inline int FloatValueBits(float f) { return *(int*)&f; }

// A float compared as an integer (the original orders non-negative floats by their bit patterns).
inline bool FloatBelow(const float& a, const float& b)
{
    return *(const int*)&a < *(const int*)&b;
}

#endif
