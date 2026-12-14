#include "rallytrophy.h"

// Returns whether the saved device, adapter and display mode (including refresh
// rate and anti-aliasing) are still available, selecting them if so.
// NONMATCHING: RALLYTROPHY 0x4a2270
// Now 461/461 bytes, 1 differing (a jle target): see the 2026-12-09 iteration 118 line below. Older note:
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
// 2026-12-09 (rung 2, Sonnet, ~75 compiles, insdiff --norm stays 9 +/- lines, 451/461, 265 differing): the original's early return-0
// epilogue is inline after `jne` and the adapter-count `jle` jumps back to it; the loop-miss epilogue is a fall-through clone (same layout as
// a miss path that returns different bytes: miss `return 1` or no return gives the original layout, so the miss and early return blocks are
// distinct in the original but both fold to xor eax,eax). Tried: goto fail with the label inside the early if, while/else/break-out loop forms,
// constant-folding spellings of 0 on the early and the miss return ((int)false, i-i, found&0, found, !found ...), dead stores before either
// return, forceinline Fail() helpers on either/both returns; all merge again (or change the miss return value: found^1, j<0 give 4 lines but wrong size).
// 2026-12-09 (iteration 118, rung 3b, ~50 compiles): 461/461, 265 -> 1 differing byte (insdiff 9 -> 1 line). The adapter loop as
// `for (;;) { if (j >= count) return 0; ... j++; }` (test at the top, third return site) keeps the early inline epilogue and the miss clone
// apart, giving the original size; only the rel8 of the count<=0 jle differs (original jumps back to the early epilogue, ours to the miss clone).
// Same 1 byte with break+return 0 after, do/while(true), goto, bool/braced returns, !(j<count); folding the count test into the early
// check, an explicit count<=0 exit, do/while or if-guarded do/while, `count <= j`, j declared first all give other sizes or diffs.
// 2026-12-09 (iteration 120, rung 3b, ~42 compiles): still 461/461, 1 differing byte (the count<=0 jle goes to the miss clone, original to the early epilogue).
// Tried on top of the iteration-118 shape: combined `!found || j >= count` inside the loop (451), `!found || count <= 0` early (455, or 494 with do/while),
// while/for-with-return-after (451), `int j` before or after the early check (j first moves xor ebp: 16 bytes), goto fail with one shared label at the end
// (K/Q: 461, same 1 byte; with the label also used by the loop test: 451), `return found`/`return false` spellings (same 1 byte or 468), result-variable
// break + `return found != 0` after the loop (same 1 byte), `{ return 0; }` braces, for(int j=0;;j++), count <= j (3 bytes). No fakematch kept.
// original: FUN_004a2270
// 2026-12-09 (merge check): `return (0);` (redundant parentheses, the iteration-95 lever) on the early return, the miss return or both: no change (451/265, 9 lines).
// 2026-12-13 (iteration 129, rung 3b, ~90 compiles): still 461/461, 1 differing byte (insdiff 1 line, --norm 0). The guard jle copies the loop-top
// test's target, so it can only reach the early epilogue if the loop exit and the !found return are one block, and every such form (goto fail at the
// early return or into the loop top, label before the loop, while(found && j<count), for(;found;), nested/else forms) moves that block after the loop
// with no clone (451). Also no change: compiled/catch/naked predecessor and placing it in winmain.cpp after 0x4a1fe0 on the current shape, explicit guard
// (count<=0 gets its own epilogue, 475; `!found || count<=0` 455), do/while with a non-branch first statement (first iteration peeled, 494), search loop
// with break then the match block after the loop (same 1 byte), forceinline adapter-scan helper (same 1 byte / 451), miss spellings j&0, j*0, !found,
// found (same 1 byte), j<0 (466), found-1 (469). Variant generator: scratch/gen.py.
// 2026-12-13 (iteration 142, rung 3b, ~80 compiles): still 461/461, 1 differing byte (insdiff --norm 0). The original guard jle jumps BACK to the early epilogue
// while the loop-bottom exit falls into a clone; new tries all 451 or unchanged: `if (found) for(;;)` / break+return 0, `!found ||` in the loop top, if/else around the scan,
// goto fail with the label inside a `!found` block (goto from the loop top, goto after a for-loop, return 0 after), and permute.py (12 rounds, no gain).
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
    if (!found) return 0;
    int j = 0;
    for (;;) {
        if (j >= DAT_0056b968.m_count) return 0;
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
        j++;
    }
}
