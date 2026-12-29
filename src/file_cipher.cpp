// Cipher (0x4010f0, 0x401180): the Block TEA cipher over `count` 32-bit words with a key of four words, 6 + 52 / count rounds.
// Decrypt starts from the last sum of Encrypt (0xb54cda56 is 6 * 0x9e3779b9) and counts down to 0.
#include <string>
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "rec_pool.h"
#include "car_state.h"

#include "file_cipher.h"

// FUNCTION: RALLYTROPHY 0x4010f0
void Cipher::Encrypt(DWORD* data, DWORD* key, DWORD count)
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
void Cipher::Decrypt(DWORD* data, DWORD* key, DWORD count)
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
