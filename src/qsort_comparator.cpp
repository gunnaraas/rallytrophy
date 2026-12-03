// Orders the Player* array of the net grid by total stage time, then by name.
#include "unk_481390.h"
#include <string.h>

// FUNCTION: RALLYTROPHY 0x482850
int ComparePlayersTotal(const void* a, const void* b)
{
    Player* left = *(Player**)a;
    Player* right = *(Player**)b;
    int leftTotal = 0;
    int rightTotal = 0;
    for (int i = 0; i < left->unk1a50; i++) {
        leftTotal += left->unk1a28[i];
        rightTotal += right->unk1a28[i];
    }
    if (leftTotal > rightTotal) {
        return 1;
    }
    if (leftTotal < rightTotal) {
        return -1;
    }
    return strcmp(left->name, right->name);
}
