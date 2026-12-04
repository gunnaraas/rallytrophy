#include "rallytrophy.h"

// Returns whether the saved device, adapter and display mode (including refresh
// rate and anti-aliasing) are still available, selecting them if so.
// NONMATCHING: RALLYTROPHY 0x4a2270
// 452/461 bytes: the original keeps separate epilogues for "!found" (shared with an empty adapter list) and for
// "no adapter matched"; ours merges them into one. Also eax/ecx for the sound pointer and mov ebp,edx order.
// Tried: nested if(found), else-branch, guard (!found || count <= 0), guarded do/while, return found.
// original: FUN_004a2270
int FUN_004a2270(void)
{
    bool found = false;
    std::vector<DeviceInfo>::iterator it = DAT_0056b0b0->m_devices.begin();
    for (unsigned int i = 0; i < DAT_0056b0b0->m_devices.size(); i++, it++) {
        if (!strcmp(it->name, DAT_0056b8c8.device)) {
            found = true;
            DAT_0056b988 = i;
        }
    }
    if (!found) {
        return 0;
    }
    for (int j = 0; j < DAT_0056b968.m_count; j++) {
        if (!memcmp(DAT_0056b968[j].adapter->GetGuid(), &DAT_0056b8c8.adapter, sizeof(GUID))) {
            int width = DAT_0056b8c8.width;
            int height = DAT_0056b8c8.height;
            int bpp = DAT_0056b8c8.bpp;
            int refresh = DAT_0056b8c8.refresh;
            int antialias = DAT_0056b8c8.antialias;
            DAT_0056b984 = j;
            found = false;
            std::vector<DisplayMode*>* modes = DAT_0056b968[j].adapter->GetModes();
            for (unsigned int k = 0; k < modes->size(); k++) {
                DisplayMode* mode = (*modes)[k];
                if (mode->width == width && mode->height == height && mode->bpp == bpp) {
                    for (int r = 0; r < mode->refreshCount; r++) {
                        if (mode->refresh[r] == refresh && (!antialias || (mode->antialias & (1 << antialias)))) {
                            found = true;
                            break;
                        }
                    }
                }
            }
            return found != 0;
        }
    }
    return 0;
}
