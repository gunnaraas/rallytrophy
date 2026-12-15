// Early helpers (0x401000-0x4018d0): float formatter, file cipher, replay recorder pool.
// 2026-12-14 (iteration 173): own TU split off unk_401000.cpp: Cipher 0x4010f0/0x401180 (pair 0x401260).
#include <string>
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_401000.h"
#include "unk_4654f0.h"

extern float DAT_004e1330;
extern float DAT_004e1334;
extern float DAT_004e1338;
extern float DAT_004e133c;

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}

class Cipher_ {
public:
    void Encrypt(DWORD* data, DWORD* key, DWORD count);   // 0x4010f0
    void Decrypt(DWORD* data, DWORD* key, DWORD count);   // 0x401180
};

// FUNCTION: RALLYTROPHY 0x4010f0
void Cipher_::Encrypt(DWORD* data, DWORD* key, DWORD count)
{
    if (count != 0) {
        DWORD z = data[count - 1];
        DWORD sum = 0;
        DWORD rounds = 0x34 / count + 6;
        while (rounds-- > 0) {
            sum += 0x9e3779b9;
            DWORD q = sum >> 2 & 3;
            for (DWORD e = 0; e < count; e++) {
                data[e] += ((z >> 5 ^ z << 4) + z) ^ (key[(e & 3) ^ q] + sum);
                z = data[e];
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x401180
void Cipher_::Decrypt(DWORD* data, DWORD* key, DWORD count)
{
    if (count != 0) {
        for (DWORD sum = (int)(0x34 / count) * -0x61c88647 + 0xb54cda56; sum != 0; sum += 0x61c88647) {
            DWORD e = sum >> 2 & 3;
            DWORD n;
            for (n = count - 1; n > 0; n--) {
                DWORD y = data[n - 1];
                data[n] -= ((y >> 5 ^ y << 4) + y) ^ (key[(n & 3) ^ e] + sum);
            }
            DWORD y = data[count - 1];
            data[0] -= ((y >> 5 ^ y << 4) + y) ^ (key[(n & 3) ^ e] + sum);
        }
    }
}
