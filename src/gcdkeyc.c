// GameSpy gcdkeyc.c: the CD-key client's answer to a challenge, compiled as C.
// Third-party SDK code recorded for byte matching; see analysis/range-47c460.md.
// 2026-12-24 (iteration 345): the validation part (0x47f090..0x47fb9f) is src/gcdkeys.c: the strings of this function lie in front of that part's data.
#include "gamespy.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

// FUNCTION: RALLYTROPHY 0x47ef80
void gcd_compute_response(const char* cdKey, const char* challenge, char* response)
{
    char tmp[0x200];
    char randstr[12];
    unsigned int random;

    if (strlen(cdKey) * 2 + strlen(challenge) + 8 >= sizeof(tmp)) {
        strcpy(response, "a");
        return;
    }
    srand(time(0) ^ 0x33333333);
    random = (rand() << 16) | rand();
    sprintf(randstr, "%.8x", random);
    sprintf(tmp, "%s%d%s", cdKey, random % 0xffff, challenge);
    MD5Digest((const unsigned char*)cdKey, strlen(cdKey), response);
    strcpy(response + 0x20, randstr);
    MD5Digest((const unsigned char*)tmp, strlen(tmp), response + 0x28);
}
