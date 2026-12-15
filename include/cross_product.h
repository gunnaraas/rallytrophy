// The one CrossProduct declaration (iteration 207, Car plan step 3e): 0x4203e0, a x b, cdecl with a hidden
// return pointer (defined in src/unk_41b9e0.cpp). It was declared in unk_46c2c0.h, unk_459230.h (as a pointer
// returning view over EnvVec) and twice locally in unk_41b9e0.cpp.
#ifndef CROSS_PRODUCT_H
#define CROSS_PRODUCT_H

class Vec3;
Vec3 CrossProduct(const Vec3& a, const Vec3& b); // 0x4203e0 cross product a x b

#endif
