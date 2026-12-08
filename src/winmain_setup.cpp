#include "rallytrophy.h"

// Returns whether the saved device, adapter and display mode (including refresh
// rate and anti-aliasing) are still available, selecting them if so.
// NONMATCHING: RALLYTROPHY 0x4a2270
// 452/461 bytes: the original keeps separate epilogues for "!found" (shared with an empty adapter list) and for
// "no adapter matched"; ours merges them into one. Also eax/ecx for the sound pointer and mov ebp,edx order.
// Tried: nested if(found), else-branch, guard (!found || count <= 0), guarded do/while, return found.
// 2026-12-06 (rung 10, Sonnet): 452/461, 330 -> 265 differing. `i` declared before the iterator (xor edi before mov ebp),
// DAT_0056b984 = j stored before `refresh` is read, and the device list read through a local `snd = DAT_0056b0b0`
// (gives eax for the size() `this`): only the cloned early-exit epilogue (10 bytes) is left. No lever found for it in ~35
// compiles: first/last return forms (FALSE, found, (int)found, found=false; return found), separate ok flag, int found,
// continue form, while form, duplicated trailing returns, extra guard exits, a compiled predecessor, and moving the
// function into winmain.cpp after 0x4a1fe0 all still merge the two return-0 epilogues.
// 2026-12-08 (rung 3, Sonnet, ~20 compiles): still 451/461; v100log has no logs. goto fail label, switch(found), ternary
// 2026-12-08 (merge review): moved into winmain.cpp between 0x4a1fe0 and 0x4a2440 (its original TU position): no change (451 bytes, 265 differing); reverted.
// found ? helper : 0, forceinline helpers for the device scan / mode scan, bool return type, extra count<=0 exit, j-based and
// count-based tail values: the early return-0 epilogue still merges with the adapter-miss one every time.
// original: FUN_004a2270
int FUN_004a2270(void)
{
    bool found = false;
    T_56b0b0* snd = DAT_0056b0b0;
    unsigned int i = 0;
    std::vector<DeviceInfo>::iterator it = snd->m_devices.begin();
    for (; i < snd->m_devices.size(); i++, it++) {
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
            DAT_0056b984 = j;
            int refresh = DAT_0056b8c8.refresh;
            int antialias = DAT_0056b8c8.antialias;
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
