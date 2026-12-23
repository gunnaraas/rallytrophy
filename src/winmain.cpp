// 2026-12-14 (TU audit part 2): merged translation unit (0x4a1760..0x4a4af0, plus FUN_004a7d30 which stays here as before):
// (file kept as src/winmain.cpp) former winmain_preinit.cpp + winmain_helper.cpp + winmain.cpp + winmain_setup.cpp + winmain_cleanup.cpp + winmain_init.cpp.
// Evidence: the files interleave in address order (the static-initialiser stubs 0x4a1760..0x4a1810 and 0x4a19f0..0x4a1ab0 sit
// around FUN_004a1820/FUN_004a18d0, FUN_004a2270 inside winmain's 0x4a1fe0..0x4a2440, FUN_004a3a00 inside 0x4a3930..0x4a3b10), and
// the mutable globals DAT_0056b930/34/38 (written by winmain and setup), DAT_0056b944 and DAT_0056b970 (written, read by setup and
// cleanup/preinit) are referenced only from this range. Layout deviation (not address order): the preamble block (the extra
// includes, the static-initialiser globals, AdapterArray, SoundExitHandler) and the _$E anchors 0x4a1760..0x4a1ab0 sit
// right before FUN_004a3060 instead of at the top: FUN_004a2440 (the setup dialog, a symbol-table reactor, see NOTES.md
// "declared in rallytrophy.h") flips (3099 bytes, 1973 differing) when more symbols are declared before it (the extra includes of the old winmain_preinit.cpp). Measured
// with this order: 44/44 as before (FUN_004a2270 461 bytes / 1 differing before and after); reloccheck 0 definite. The
// globals stay `extern` in rallytrophy.h (removing declarations from it would flip the reactors).
// 2026-12-14 (TU split, iteration 172): this file is now only the TU 0x4a19f0..0x4a49b0 (pair 0x4a4a80); the TUs 0x4a1760..0x4a19b0 and 0x4a4ae0 went to
// winmain_preinit.cpp and winmain_init.cpp (see there): the interleave was the static-initialiser stubs of the first TU, not shared code.
#define _WIN32_DCOM // CoInitializeEx (before the first <windows.h>, as in rallytrophy.h)
#include "unk_481390.h"
#include "unk_4843e0.h"
#include "rallytrophy.h"
#include "unk_450ee0.h"
#include "unk_445e80.h"
#include "unk_43f9e0.h"
#include "unk_439170.h"
#include "unk_43c590.h"
#include "unk_43a390.h"
#include "unk_43d770.h"
#include "unk_44ea60.h"
#include "unk_44b930.h"
#include "unk_441370.h"
#include "unk_45e480.h"
#include "unk_4303e0.h"
// <iostream> declares the static ios_base::Init (0x56b97d) and _Winit (0x56b97c) objects; in this module it is
// included after the particle pool.
#include <iostream>

// The display adapter list (DAT_0056b968, declared as an Array<AdapterEntry> in rallytrophy.h): preallocates 64
// entries and frees the storage in an inline destructor. Defined under its own name here, because making the
// derived class visible in rallytrophy.h shifts the code generated for unrelated files (SnowFall::SnowFall).
class AdapterArray : public Array<AdapterEntry> {
public:
    AdapterArray() : Array<AdapterEntry>(64, 64) {}
    ~AdapterArray() { operator delete(m_data); }
};
AdapterArray g_displayAdapters;

// FUNCTION: RALLYTROPHY 0x4a19f0
// SYMBOL: _$E18
void Anchor4a19f0();

// FUNCTION: RALLYTROPHY 0x4a1a00
// SYMBOL: _$E20
void Anchor4a1a00();

// FUNCTION: RALLYTROPHY 0x4a1a30
// SYMBOL: _$E24
void Anchor4a1a30();

// FUNCTION: RALLYTROPHY 0x4a1a40
// SYMBOL: _$E26
void Anchor4a1a40();

// FUNCTION: RALLYTROPHY 0x4a1a70
// SYMBOL: _$E29
void Anchor4a1a70();

// FUNCTION: RALLYTROPHY 0x4a1ab0
// SYMBOL: _$E31
void Anchor4a1ab0();


// FUNCTION: RALLYTROPHY 0x4a1ad0
// Stores the directory containing RallyTrophy.exe in the registry as "HDPath".
void StoreInstallPath(void)
{
    int i;

    DAT_0056b300[0] = 0;
    GetModuleFileNameA(0, DAT_0056b300, sizeof(DAT_0056b300));

    for (i = strlen(DAT_0056b300) - 1; i > 0; i--) {
        if (DAT_0056b300[i] == '/' || DAT_0056b300[i] == '\\') {
            break;
        }
    }
    if (i > 0) {
        DAT_0056b300[i] = 0;
    }

    SetRegistryString(DAT_0056b0a8, DAT_00501634, DAT_0056b300);
}

// FUNCTION: RALLYTROPHY 0x4a1b40
int WINAPI WinMain(HINSTANCE instance, HINSTANCE prevInstance, LPSTR commandLine, int showCommand)
{
    srand(timeGetTime());
    RegCreateKeyExA(HKEY_LOCAL_MACHINE, "Software\\Bugbear\\Rally Trophy", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &DAT_0056b0a8, NULL);
    StoreInstallPath();
    if (commandLine && (!_stricmp(commandLine, "setup") || !_stricmp(commandLine, "-setup"))) {
        DAT_0056b998 = 1;
    }
    CoInitializeEx(NULL, 0);
    DAT_0056b0c4 = new CommandLine(commandLine);
    for (int i = 0; i < DAT_0056b0c4->GetCount(); i++) {
        if (!_stricmp(DAT_0056b0c4->GetArg(i), "/s")) {
            DAT_00501471 = 1;
        } else if (!_stricmp(DAT_0056b0c4->GetArg(i), "/r")) {
            DAT_00501472 = 1;
        }
    }
    DAT_0056b98c = LoadIconA(instance, MAKEINTRESOURCE(0x66));
    SaveFpuControlWord();

    try {
        try {
            remove("data/highscores/sessionscores.hs");
            LoadLanguageList();
            LoadSettingsFile("data/device.cfg");
            LoadProgressFile("data/options.cfg");
            if (!DAT_0056b998 && !(DAT_0056b0d8[0] & 1) && !PromptProductKey(instance)) {
                return -1;
            }
            int result = FUN_004a1fe0(instance);
            if (DAT_0056b998) {
                if (result == 1) {
                    SaveSettingsFile("data/device.cfg", 1);
                }
            } else if (result == -1) {
                MessageBoxA(NULL, "No suitable 3d-devices found", "ERROR", MB_ICONHAND);
            } else if (result == 1 && DAT_0056b980->SelectDevice(DAT_0056b968[DAT_0056b984].adapter) && OpenWindowAndCreateSubsystems(instance)) {
                if (DAT_0056b994) {
                    AutoDetectDetail();
                }
                SaveSettingsFile("data/device.cfg", 1);
                RunGameFlow(commandLine);
            }
        } catch (char* e) {
            DebugLogStub("other exception %s", e);
            ShutdownSubsystems();
            throw;
        } catch (int e) {
            DebugLogStub("integer exception %i", e);
            ShutdownSubsystems();
            throw;
        } catch (assertion_error& e) {
            DebugLogStub("assertion failure");
            DebugLogStub(e.what());
            ShutdownSubsystems();
            throw;
        } catch (file_error& e) {
            DebugLogStub("file error");
            DebugLogStub(e.what());
            ShutdownSubsystems();
            throw;
        } catch (std::logic_error& e) {
            DebugLogStub("logic error");
            DebugLogStub(e.what());
            ShutdownSubsystems();
            throw;
        } catch (std::runtime_error& e) {
            DebugLogStub("runtime error: %s", e.what());
            ShutdownSubsystems();
            throw;
        } catch (exception& e) {
            DebugLogStub("exception: %s", e.what());
            ShutdownSubsystems();
            throw;
        } catch (...) {
            DebugLogStub("exception catched");
            ShutdownSubsystems();
            throw;
        }
    } catch (file_error& e) {
        DebugLogStub("file error");
        DebugLogStub(e.what());
        MessageBoxA(NULL, e.what(), "ERROR", MB_ICONHAND);
    } catch (std::runtime_error& e) {
        DebugLogStub("runtime error");
        DebugLogStub(e.what());
        MessageBoxA(NULL, e.what(), "ERROR", MB_ICONHAND);
    } catch (std::logic_error& e) {
        DebugLogStub("logic error");
        DebugLogStub(e.what());
        MessageBoxA(NULL, e.what(), "ERROR", MB_ICONHAND);
    } catch (exception& e) {
        DebugLogStub("unknown exception");
        DebugLogStub(e.what());
        MessageBoxA(NULL, e.what(), "ERROR", MB_ICONHAND);
    }
    ShutdownSubsystems();
    CoUninitialize();
    if (DAT_0056b0c4) {
        delete DAT_0056b0c4;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x4a1fe0
// Loads the renderer plugin, lists its adapters (preselecting the saved display
// mode) and runs the setup dialog unless the saved settings can be used as is.
// Returns 1 to start the game, -1 if no plugin could be loaded.
int FUN_004a1fe0(HINSTANCE instance)
{
    DAT_0056b980 = new RenderPluginLoader();
    DAT_0056b0b0 = new T_56b0b0();
    if (!DAT_0056b980->LoadPlugin("device/bbdx8.dll")) {
        return -1;
    }
    AdapterNode* node = DAT_0056b980->FUN_00403c90()->m_head;
    int width = DAT_0056b8c8.width;
    int height = DAT_0056b8c8.height;
    int bpp = DAT_0056b8c8.bpp;
    while (node) {
        AdapterEntry entry;
        entry.antialias = DAT_0056b8c8.antialias;
        entry.adapter = node->data;
        entry.modeIndex = 0;
        entry.mode = 0;
        entry.refresh = DAT_0056b8c8.refresh;
        std::vector<DisplayMode*>* modes = entry.adapter->GetModes();
        for (unsigned int i = 0; i < modes->size(); i++) {
            DisplayMode* mode = (*modes)[i];
            if (mode->width == width && mode->height == height && mode->bpp == bpp) {
                entry.modeIndex = i;
                entry.mode = (*modes)[i];
                break;
            }
        }
        if (!entry.mode && !modes->empty()) {
            entry.mode = (*modes)[0];
        }
        DAT_0056b968.Add(entry);
        node = node->next;
    }

    int result = 1;
    if (DAT_0056b990 || DAT_0056b998 || !FUN_004a2270()) {
        DAT_0056b964 = LoadImageA(instance, MAKEINTRESOURCE(0x6a), 0, 0, 0, 0);
        DAT_0056b960 = LoadImageA(instance, MAKEINTRESOURCE(0x6b), 0, 0, 0, 0);
        result = DialogBoxParamA(instance, MAKEINTRESOURCE(0x65), NULL, FUN_004a2440, 0) != IDCANCEL;
        DeleteObject(DAT_0056b964);
        DeleteObject(DAT_0056b960);
    }
    return result;
}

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
// 2026-12-16 (iteration 249, ~45 compiles): still 461/461, 1 byte. Corpus (matched functions): the original's layout (inline early epilogue E, the
// rotated loop guard jumping BACK into E, the loop bottom falling into a clone of E) is what VC6 emits for HashMap::Find 0x402e40 (src/unk_402c90.cpp:
// shared `hits--; return 0` tail after an outer loop, inner loop in an `if ... break`) and T_56b0b4::SetForceGain 0x497a90 (if/else, loop in the else arm,
// join after the then arm). Probe (changes behaviour, not kept): `if (!found) { DAT_0056b984 = 0; } else { for (j...) {... return found != 0;} } return 0;`
// gives exactly the original layout plus the 10-byte store (471: guard jle back into the join epilogue after the then code, bottom clone). So the original
// looks like an if/else whose then arm holds something that survives to block layout but emits no bytes. Then arms VC6 drops before layout (all 451):
// `{}`, `;`, `(void)0`, `found = false`, `i = 0`, `it = begin()`, `DAT_0056b988 = DAT_0056b988`; `return 0` there merges with the join (451). Result variable:
// `if (!found) result = 0; else { result = 0; for {match: result = found != 0; break;} } return result;` 468 (E inline from the then-arm `xor`, bottom
// clone, but the else zero is hoisted into eax so the guard goes to the final join); `int result = 0` before the if 460, at the top 451 (constant-propagated);
// loop-top `{ result = 0; break; }` = the current 1-byte layout; break then `if (j < count)` 459; goto into the then arm, goto past an after-loop
// `result = 0`, `for(;;){... break;}` / `while (found) {... break;}` wrappers, `return found && <forceinline helper>()`, `if (found) { found = false; for ... }
// return found != 0;` (441, one exit), objbase `*GetGuid() == DAT_0056b8c8.adapter` (same 1 byte plus `mov edi,0` after the call): no gain.
// 2026-12-17 (iteration 251, 2 compiles, no change): read HashMap::Find 0x402e40 and T_56b0b4::SetForceGain 0x497a90. Find's layout comes
// from an outer loop whose natural exit IS the shared tail E (fall-through), an `if (match) { inner loop; break; }` whose inner guard jumps back
// into E and whose inner bottom falls into a clone; here E is the fall-through of the `found` test, so the source needs a construct whose
// fall-through exit (not a then arm) is the return-0 block. `if (!found) return found;` and the miss as `return found = false;` (same 1 byte).
// 2026-12-22 (iteration 304, traced; ~22 variants, no gain): how c2 gets the two layouts. Ours: the two `return 0` blocks match for 7 bytes, below the 21 a merge of two
// jumps needs, so each stays and gets its own copy of the 8-byte epilogue; the guard goes to the second. Original: one return-0 block with three predecessors.
// c2 orders such a block after the loop; it comes back up only if the `!found` arm still holds an instruction when 0x1073663c runs (the arm's jump is then
// replaced by moving the block, and the loop's exit jump by a copy). In the original that instruction emits no bytes; an empty arm folds to one `je` (451 bytes).
// The one remover read after that point is 0x10736b27 (a register load whose value is already there). No natural source for such a load found.
// 2026-12-23 (iteration 332, traced; 27 single variants and one grid of 232 forms: early test x loop form x end of the match block; no gain): the jump cleanup 0x10735067 gives the
// original's layout in one more way: the miss block is a whole block (a jump or return stands right before it) that does not fall into the exit. Then 0x1073d211 merges it into the early
// return at any length, the guard jumps to the early return and the loop bottom gets the copy. In our forms it follows the loop's `jl` (1 byte), or is the last block
// before the exit, where 0x1073d701 merges the early return into it (451 bytes). The other way (iteration 304) needs an instruction without code in the `!found` arm: a constructor-only
// local, a dead local with a destructor and __assume leave none there; `while (found) { ...; found = false; }` is rotated and its exit still follows the loop.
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


// FUNCTION: RALLYTROPHY 0x4a2440
// Keep declaration order, but initialize found after binding devices: VC6
// assigns stack slots by declaration and schedules stores by assignment.
// Setup dialog: adapter, display mode, sound device and quality options.
BOOL CALLBACK FUN_004a2440(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        int item;
        DAT_0056b0f8 = 0;
        SendDlgItemMessageA(dialog, 1000, CB_RESETCONTENT, 0, 0);

        bool found;
        std::vector<DeviceInfo>& devices = DAT_0056b0b0->m_devices;
        found = false;
        unsigned int i;
        for (i = 0; i < devices.size(); i++) {
            item = SendDlgItemMessageA(dialog, 0x3f2, CB_ADDSTRING, 0, (LPARAM)devices[i].name);
            SendDlgItemMessageA(dialog, 0x3f2, CB_SETITEMDATA, item, i);
            if (!strcmp(devices[i].name, DAT_0056b8c8.device)) {
                found = true;
                DAT_0056b988 = i;
            }
        }
        if (!found) {
            DAT_0056b988 = DAT_0056b0b0->m_default;
        }

        for (i = 0; (int)i < DAT_0056b968.m_count; i++) {
            item = SendDlgItemMessageA(dialog, 1000, CB_ADDSTRING, 0, (LPARAM)DAT_0056b968[i].adapter->GetName());
            SendDlgItemMessageA(dialog, 1000, CB_SETITEMDATA, item, i);
            if (!memcmp(DAT_0056b968[i].adapter->GetGuid(), &DAT_0056b8c8.adapter, sizeof(GUID))) {
                DAT_0056b984 = i;
            }
        }
        SendDlgItemMessageA(dialog, 1000, CB_SETCURSEL, DAT_0056b984, 0);
        SendDlgItemMessageA(dialog, 0x3f2, CB_SETCURSEL, DAT_0056b988, 0);
        SendDlgItemMessageA(dialog, 0x3eb, BM_SETCHECK, DAT_0056b8c8.unk7c != 0, 0);
        SendDlgItemMessageA(dialog, 0x3fa, BM_SETCHECK, DAT_0056b8c8.unk7d != 0, 0);

        item = SendDlgItemMessageA(dialog, 0x3f6, CB_ADDSTRING, 0, (LPARAM)"2 Speakers");
        SendDlgItemMessageA(dialog, 0x3f6, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x3f6, CB_ADDSTRING, 0, (LPARAM)"Headphones");
        SendDlgItemMessageA(dialog, 0x3f6, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x3f6, CB_ADDSTRING, 0, (LPARAM)"Surround");
        SendDlgItemMessageA(dialog, 0x3f6, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, 0x3f6, CB_ADDSTRING, 0, (LPARAM)"4 Speakers");
        SendDlgItemMessageA(dialog, 0x3f6, CB_SETITEMDATA, item, 3);
        SendDlgItemMessageA(dialog, 0x3f6, CB_SETCURSEL, DAT_0056b8c8.speakers, 0);
        item = SendDlgItemMessageA(dialog, 0x404, CB_ADDSTRING, 0, (LPARAM)"11 khz");
        SendDlgItemMessageA(dialog, 0x404, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x404, CB_ADDSTRING, 0, (LPARAM)"22 khz");
        SendDlgItemMessageA(dialog, 0x404, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x404, CB_ADDSTRING, 0, (LPARAM)"44 khz");
        SendDlgItemMessageA(dialog, 0x404, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, 0x404, CB_SETCURSEL, DAT_0056b8c8.sampleRate, 0);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"8");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"16");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"24");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"32");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 3);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"40");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 4);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"48");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 5);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"56");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 6);
        item = SendDlgItemMessageA(dialog, 0x406, CB_ADDSTRING, 0, (LPARAM)"64");
        SendDlgItemMessageA(dialog, 0x406, CB_SETITEMDATA, item, 7);
        SendDlgItemMessageA(dialog, 0x406, CB_SETCURSEL, DAT_0056b8c8.voices, 0);
        item = SendDlgItemMessageA(dialog, 0x3ed, CB_ADDSTRING, 0, (LPARAM)"High (32 Bits)");
        SendDlgItemMessageA(dialog, 0x3ed, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x3ed, CB_ADDSTRING, 0, (LPARAM)"Medium (16 Bits)");
        SendDlgItemMessageA(dialog, 0x3ed, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x3ed, CB_ADDSTRING, 0, (LPARAM)"Low (Compressed)");
        SendDlgItemMessageA(dialog, 0x3ed, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, 0x3ee, CB_ADDSTRING, 0, (LPARAM)"Nearest");
        SendDlgItemMessageA(dialog, 0x3ee, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x3ee, CB_ADDSTRING, 0, (LPARAM)"Linear");
        SendDlgItemMessageA(dialog, 0x3ee, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x3ee, CB_ADDSTRING, 0, (LPARAM)"Anisotropic");
        SendDlgItemMessageA(dialog, 0x3ee, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, 0x3ee, CB_SETCURSEL, DAT_0056b8c8.textureFilter, 0);
        item = SendDlgItemMessageA(dialog, 0x3ef, CB_ADDSTRING, 0, (LPARAM)"None");
        SendDlgItemMessageA(dialog, 0x3ef, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, 0x3ef, CB_ADDSTRING, 0, (LPARAM)"Nearest");
        SendDlgItemMessageA(dialog, 0x3ef, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, 0x3ef, CB_ADDSTRING, 0, (LPARAM)"Linear");
        SendDlgItemMessageA(dialog, 0x3ef, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, 0x3ef, CB_SETCURSEL, DAT_0056b8c8.mipFilter, 0);

        for (int k = 0; k < GetLanguageCount(); k++) {
            item = SendDlgItemMessageA(dialog, 0x3f3, CB_ADDSTRING, 0, (LPARAM)GetLanguageName(k));
            SendDlgItemMessageA(dialog, 0x3f3, CB_SETITEMDATA, item, k);
        }
        if (DAT_0056b8c8.language >= GetLanguageCount()) {
            DAT_0056b8c8.language = 0;
        }
        SendDlgItemMessageA(dialog, 0x3f3, CB_SELECTSTRING, (WPARAM)-1, (LPARAM)GetLanguageName(DAT_0056b8c8.language));
        if (GetLanguageCount() < 2) {
            EnableWindow(GetDlgItem(dialog, 0x3f3), FALSE);
            EnableWindow(GetDlgItem(dialog, 0x40d), FALSE);
        }

        int quality;
        switch (DAT_0056b8c8.textureQuality) {
        case 0:
            quality = 1;
            break;
        case 1:
            quality = 0;
            break;
        default:
            quality = 2;
            break;
        }
        SendDlgItemMessageA(dialog, 0x3ed, CB_SETCURSEL, quality, 0);

        SendMessageA(dialog, WM_SETICON, ICON_BIG, (LPARAM)DAT_0056b98c);
        SendMessageA(dialog, WM_SETICON, ICON_SMALL, (LPARAM)DAT_0056b98c);
        SendDlgItemMessageA(dialog, 0x3fb, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)DAT_0056b964);
        SendDlgItemMessageA(dialog, 0x3fc, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)DAT_0056b960);
        FillDisplayModeCombo(dialog);
        return TRUE;
    } else if (message == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK) {
            DAT_0056b8c8.unk7c = SendDlgItemMessageA(dialog, 0x3eb, BM_GETCHECK, 0, 0) == BST_CHECKED;
            DAT_0056b8c8.unk7d = SendDlgItemMessageA(dialog, 0x3fa, BM_GETCHECK, 0, 0) == BST_CHECKED;
            DAT_0056b8c8.adapter = *DAT_0056b968[DAT_0056b984].adapter->GetGuid();
            memset(DAT_0056b8c8.device, 0, sizeof(DAT_0056b8c8.device));
            strcpy(DAT_0056b8c8.device, DAT_0056b0b0->m_devices[DAT_0056b988].name);
            DAT_0056b8c8.width = DAT_0056b968[DAT_0056b984].mode->width;
            DAT_0056b8c8.height = DAT_0056b968[DAT_0056b984].mode->height;
            DAT_0056b8c8.bpp = DAT_0056b968[DAT_0056b984].mode->bpp;
            EndDialog(dialog, 1);
            return TRUE;
        } else if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(dialog, 2);
            return TRUE;
        } else if (LOWORD(wParam) == 0x3fb) {
            ShellExecuteA(dialog, "open", "iexplore.exe", "http://www.jowood.com/", NULL, SW_SHOWNORMAL);
            return TRUE;
        } else if (LOWORD(wParam) == 0x3fc) {
            ShellExecuteA(dialog, "open", "iexplore.exe", "http://www.bugbear.fi/", NULL, SW_SHOWNORMAL);
            return TRUE;
        } else if (LOWORD(wParam) == 0x3fd) {
            DAT_0056b0f8 = !DAT_0056b0f8;
            EnableWindow(GetDlgItem(dialog, 0x3ed), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3ef), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3ee), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3f4), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3f5), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3fe), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x400), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x3ff), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x400), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x401), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x402), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x403), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x409), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x404), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x40b), DAT_0056b0f8);
            EnableWindow(GetDlgItem(dialog, 0x406), DAT_0056b0f8);
        } else if (HIWORD(wParam) == CBN_SELENDOK) {
            int selected = SendMessageA((HWND)lParam, CB_GETCURSEL, 0, 0);
            int data = SendMessageA((HWND)lParam, CB_GETITEMDATA, selected, 0);
            if (selected == CB_ERR) {
                return TRUE;
            }
            switch (LOWORD(wParam)) {
            case 1000:
                if (data != DAT_0056b984) {
                    DAT_0056b984 = data;
                    FillDisplayModeCombo(dialog);
                    return TRUE;
                }
                break;
            case 0x3f2:
                DAT_0056b988 = data;
                return TRUE;
            case 0x3f6:
                DAT_0056b8c8.speakers = data;
                return TRUE;
            case 0x3e9: {
                std::vector<DisplayMode*>* modes = DAT_0056b968[DAT_0056b984].adapter->GetModes();
                DAT_0056b968[DAT_0056b984].modeIndex = data;
                DAT_0056b968[DAT_0056b984].mode = (*modes)[data];
                FillRefreshAndAntialiasCombos(dialog);
                return TRUE;
            }
            case 0x3f4:
                DAT_0056b968[DAT_0056b984].refresh = data;
                DAT_0056b8c8.refresh = data;
                return TRUE;
            case 0x3f5:
                DAT_0056b968[DAT_0056b984].antialias = data;
                DAT_0056b8c8.antialias = data;
                return TRUE;
            case 0x3ed:
                DAT_0056b8c8.textureQuality = data;
                return TRUE;
            case 0x3ee:
                DAT_0056b8c8.textureFilter = data;
                return TRUE;
            case 0x3ef:
                DAT_0056b8c8.mipFilter = data;
                return TRUE;
            case 0x3f3:
                DAT_0056b8c8.language = data;
                return TRUE;
            case 0x404:
                DAT_0056b8c8.sampleRate = data;
                return TRUE;
            case 0x406:
                DAT_0056b8c8.voices = data;
                break;
            }
            return TRUE;
        }
    }
    return FALSE;
}


// FUNCTION: RALLYTROPHY 0x4a3060
// Fills the display mode combo box with the selected adapter's modes.
void FillDisplayModeCombo(HWND dialog)
{
    SendDlgItemMessageA(dialog, 0x3e9, CB_RESETCONTENT, 0, 0);
    std::vector<DisplayMode*>* modes = DAT_0056b968[DAT_0056b984].adapter->GetModes();
    unsigned int i = 0;
    DisplayMode** first = modes->begin();
    for (; i < modes->size(); i++) {
        DisplayMode* mode = first[i];
        char text[80];
        sprintf(text, "%ld x %ld x %ld", mode->width, mode->height, mode->bpp);
        int item = SendDlgItemMessageA(dialog, 0x3e9, CB_ADDSTRING, 0, (LPARAM)text);
        SendDlgItemMessageA(dialog, 0x3e9, CB_SETITEMDATA, item, i);
        if (mode == DAT_0056b968[DAT_0056b984].mode) {
            SendDlgItemMessageA(dialog, 0x3e9, CB_SETCURSEL, item, 0);
        }
    }
    FillRefreshAndAntialiasCombos(dialog);
}

// FUNCTION: RALLYTROPHY 0x4a3170
// Fills the refresh rate (0x3f4) and anti-aliasing (0x3f5) combo boxes for the
// selected mode and stores the resulting choices.
void FillRefreshAndAntialiasCombos(HWND dialog)
{
    SendDlgItemMessageA(dialog, 0x3f4, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessageA(dialog, 0x3f5, CB_RESETCONTENT, 0, 0);
    DisplayMode* mode = DAT_0056b968[DAT_0056b984].mode;
    int refresh = DAT_0056b968[DAT_0056b984].refresh;
    int antialias = DAT_0056b968[DAT_0056b984].antialias;
    int selectedRefresh = 0;
    int selectedAntialias = 0;
    int selected = 0;
    char text[80];
    int item;
    for (int i = 0; i < mode->refreshCount; i++) {
        if (mode->refresh[i] == 0) {
            sprintf(text, "default");
        } else {
            sprintf(text, "%i Hz", mode->refresh[i]);
        }
        item = SendDlgItemMessageA(dialog, 0x3f4, CB_ADDSTRING, 0, (LPARAM)text);
        SendDlgItemMessageA(dialog, 0x3f4, CB_SETITEMDATA, item, mode->refresh[i]);
        if (!selected) {
            SendDlgItemMessageA(dialog, 0x3f4, CB_SETCURSEL, item, 0);
            selected = 1;
        }
        if (refresh == mode->refresh[i]) {
            SendDlgItemMessageA(dialog, 0x3f4, CB_SETCURSEL, item, 0);
            selectedRefresh = mode->refresh[i];
            selected = 1;
        }
    }
    item = SendDlgItemMessageA(dialog, 0x3f5, CB_ADDSTRING, 0, (LPARAM)"None");
    SendDlgItemMessageA(dialog, 0x3f5, CB_SETITEMDATA, item, 0);
    SendDlgItemMessageA(dialog, 0x3f5, CB_SETCURSEL, item, 0);
    for (int samples = 2; samples <= 16; samples++) {
        if (mode->GetAntialias() & (1 << samples)) {
            sprintf(text, "%i samples", samples);
            item = SendDlgItemMessageA(dialog, 0x3f5, CB_ADDSTRING, 0, (LPARAM)text);
            SendDlgItemMessageA(dialog, 0x3f5, CB_SETITEMDATA, item, samples);
            if (antialias == samples) {
                SendDlgItemMessageA(dialog, 0x3f5, CB_SETCURSEL, item, 0);
                selectedAntialias = samples;
            }
        }
    }
    DAT_0056b968[DAT_0056b984].refresh = selectedRefresh;
    DAT_0056b8c8.refresh = selectedRefresh;
    DAT_0056b968[DAT_0056b984].antialias = selectedAntialias;
    DAT_0056b8c8.antialias = selectedAntialias;
}

// FUNCTION: RALLYTROPHY 0x4a3390
// Opens the game window in the selected display mode, configures the renderer,
// loads the shaders and creates the input, sound and game subsystems.
bool OpenWindowAndCreateSubsystems(HINSTANCE instance)
{
    DAT_0056b0ac = DAT_0056b968[DAT_0056b984].adapter;
    if (DAT_0056b0ac->GetCaps()[1] & 8) {
        DAT_005012e0 = 1;
    }
    HCURSOR cursor = LoadCursorA(NULL, IDC_ARROW);
    int flags = 0;
    if (DAT_0056b8c8.unk7c) {
        flags = 1;
    }
    DAT_0056b0cc = DAT_0056b0ac->OpenWindow(instance, "Rally Trophy", DAT_0056b98c, cursor,
        DAT_0056b968[DAT_0056b984].mode, DAT_0056b8c8.refresh, DAT_0056b8c8.antialias, flags);
    if (!DAT_0056b0cc) {
        DAT_0056b0ac->Release();
        flags &= ~1;
        DAT_0056b8c8.unk7c = 0;
        DAT_0056b0cc = DAT_0056b0ac->OpenWindow(instance, "Rally Trophy", DAT_0056b98c, cursor,
            DAT_0056b968[DAT_0056b984].mode, DAT_0056b8c8.refresh, DAT_0056b8c8.antialias, flags);
        if (!DAT_0056b0cc) {
            DAT_0056b0ac->Release();
            MessageBoxA(NULL, "Cannot open display mode", "Rally Trophy Error", MB_ICONINFORMATION);
            return false;
        }
    }

    DeviceInfo* wanted = &DAT_0056b0b0->m_devices[DAT_0056b988];
    DeviceInfo* device = DAT_0056b0b0->OpenOutput(DAT_005015b0[DAT_0056b8c8.sampleRate], 16, 2, 4,
        DAT_00501590[DAT_0056b8c8.voices], wanted, DAT_0056b8c8.speakers);
    if (device != wanted) {
        memset(DAT_0056b8c8.device, 0, sizeof(DAT_0056b8c8.device));
        if (device) {
            strcpy(DAT_0056b8c8.device, device->name);
        }
    }

    DAT_0056b0ac->SetRenderState(6, DAT_0056b8c8.textureQuality);
    DAT_0056b0ac->SetRenderState(7, DAT_0056b8c8.textureFilter);
    DAT_0056b0ac->SetRenderState(8, DAT_0056b8c8.mipFilter);
    int value = DAT_0056b8c8.mipFilter ? 12 : 0;
    DAT_0056b0ac->SetRenderState(9, value);
    DAT_0056aea8 = DAT_0056b0ac->GetWidth() / 1024.0f;
    DAT_0056aeac = DAT_0056b0ac->GetHeight() / 768.0f;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    DAT_0056b0ac->vf38(0);

    memset(DAT_0056b0fc, 0, sizeof(DAT_0056b0fc));
    LoadShaderFile("data/shaders/BodyAlphaCube.sha", 1);
    LoadShaderFile("data/shaders/BodyConstCube.sha", 2);
    LoadShaderFile("data/shaders/WindowAlphaCube.sha", 3);
    LoadShaderFile("data/shaders/WindowConstCube.sha", 4);
    LoadShaderFile("data/shaders/OpacityConstCube.sha", 5);
    LoadShaderFile("data/shaders/BodyAlphaStandard.sha", 6);
    LoadShaderFile("data/shaders/BodyConstStandard.sha", 7);
    LoadShaderFile("data/shaders/WindowAlphaStandard.sha", 8);
    LoadShaderFile("data/shaders/WindowConstStandard.sha", 9);
    LoadShaderFile("data/shaders/OpacityConstStandard.sha", 10);
    LoadShaderFile("data/shaders/WindowLodAlphaCube.sha", 11);
    LoadShaderFile("data/shaders/WindowLodConstCube.sha", 12);
    LoadShaderFile("data/shaders/WindowLodAlphaStandard.sha", 13);
    LoadShaderFile("data/shaders/WindowLodConstStandard.sha", 14);
    LoadShaderFile("data/shaders/WaterFall.sha", 15);
    LoadShaderFile("data/shaders/CarShader.sha", 16);
    LoadShaderFile("data/shaders/DamagedWindow.sha", 17);
    LoadShaderFile("data/shaders/Shadow.sha", 18);
    LoadShaderFile("data/shaders/dirt.sha", 19);
    LoadShaderFile("data/shaders/DirtAlphaCube.sha", 20);
    LoadShaderFile("data/shaders/DirtConstCube.sha", 22);
    LoadShaderFile("data/shaders/DirtAlphaStandard.sha", 21);
    LoadShaderFile("data/shaders/DirtConstStandard.sha", 23);
    LoadShaderFile("data/shaders/Lake.sha", 24);

    if ((DAT_0056b0ac->vf76(1) && DAT_0056b0ac->vf76(3) && DAT_0056b0ac->vf76(11)) ||
        (DAT_0056b0ac->vf76(2) && DAT_0056b0ac->vf76(4) && DAT_0056b0ac->vf76(12))) {
        DAT_005012e8 = 1;
    }
    if ((DAT_0056b0ac->vf76(6) && DAT_0056b0ac->vf76(8) && DAT_0056b0ac->vf76(13)) ||
        (DAT_0056b0ac->vf76(7) && DAT_0056b0ac->vf76(9) && DAT_0056b0ac->vf76(14))) {
        DAT_005012ec = 1;
    }

    DAT_0056b0bc = new T_56b0bc();
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (rallytrophy.h) (previous line `DAT_0056b0c0 = new T_56b0c0();`: commit 495f1c4).
    DAT_0056b0c0 = new MouseInput();
    SetKeyRepeatEnabled(1);
    LoadLanguageTexts(DAT_0056b8c8.language);
// 2026-12-18 (iteration 269): T_56b0b4 is ControllerInput, the DirectInput 8 game-controller manager (NOTES iteration 268 near-miss section); the new-expression renamed (previous text: commit 403cd46).
    DAT_0056b0b4 = new ControllerInput(DAT_0056b0cc, 1);
    DAT_0056b0b8 = new NetSession();
    DAT_0056b0b8->FUN_0048e660();
    return true;
}

// FUNCTION: RALLYTROPHY 0x4a3930
// Loads a whole file into memory and hands it to the renderer.
void LoadShaderFile(const char* name, int slot)
{
    File file;
    file.Open(name, 0x81);
    void* data = operator new(file.GetSize());
    file.Read(data, file.GetSize());
    DAT_0056b0fc[slot] = data;
    DAT_0056b0ac->LoadFileData(name, data, file.GetSize(), slot);
}

// Shuts down the game's subsystems and frees loaded files.
// FUNCTION: RALLYTROPHY 0x4a3a00
// original: FUN_004a3a00
// The tested pointer stays in ecx as the destructor's `this`; operator delete gets a local copy taken inside the if.
// History: analysis/history/winmain_cleanup.md
void ShutdownSubsystems(void)
{
    for (int i = 0; i < 0x40; i++) {
        if (DAT_0056b0fc[i]) {
            operator delete(DAT_0056b0fc[i]);
        }
    }
    if (DAT_0056b0bc) {
        delete DAT_0056b0bc;
    }
    DAT_0056b0bc = 0;
    if (DAT_0056b0c0) {
        delete DAT_0056b0c0;
    }
    DAT_0056b0c0 = 0;
    if (DAT_0056b0b4) {
        delete DAT_0056b0b4;
    }
    DAT_0056b0b4 = 0;
    if (DAT_0056b0b0) {
        delete DAT_0056b0b0;
    }
    DAT_0056b0b0 = 0;
    if (DAT_0056b0ac) {
        DAT_0056b0ac->Release();
        DAT_0056b0ac = 0;
    }
    if (DAT_0056b980) {
        // fakematch: destroyed through the global and freed through a copy taken inside the if; a plain
        // `delete DAT_0056b980` keeps the pointer in esi and copies it to ecx (3 bytes off).
        RenderPluginLoader* loader = DAT_0056b980;
        DAT_0056b980->~RenderPluginLoader();
        operator delete(loader);
        DAT_0056b980 = 0;
    }
    if (DAT_0056b0b8) {
        delete DAT_0056b0b8;
    }
    DAT_0056b0b8 = 0;
    FreeLanguageTexts();
    FreeArchiveCaches();
    GetFpuControlWord();
}


// FUNCTION: RALLYTROPHY 0x4a3b10
// Plays the Bugbear logo video until it ends or Escape/Enter/Space/a click skips it.
void PlayBugbearLogo(void)
{
    BinkVideo* video = new BinkVideo("data/video/bugbear.bik", DAT_0056b0ac, 1);
    int done = 0;
    int first = 1;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    while (PumpMessages(0) && !done) {
        if (first) {
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            first = 0;
        }
        if (DAT_0057ba20 || DAT_0057ba28[VK_ESCAPE] || DAT_0057ba28[VK_RETURN] || DAT_0057ba28[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            if (DAT_0056b0ac->m_active && DAT_0056b0ac->BeginScene()) {
                video->Render(DAT_0056b0ac);
                DAT_0056b0ac->EndScene();
                DAT_0056b0ac->Present();
            }
            break;
        default:
            LimitFrameRate(500);
            break;
        }
    }
    if (video) {
        delete video;
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a3ca0
// Top-level game flow: front-end videos, loading screen, the game, then saves options.
void RunGameFlow(const char* commandLine)
{
    Game* game = new Game();
    if (DAT_0056b0b8->IsLobbied()) {
        game->RunNetworkGame();
    } else {
        PlayJoWooDLogo();
        if (!DAT_0057b9f4) {
            PlayBugbearLogo();
            if (!DAT_0057b9f4) {
                PlayIntroVideo();
                if (!DAT_0057b9f4) {
                    LoadingScreen* loading = new LoadingScreen(DAT_0056b0ac, "data/menu/loading0.tga", 0, 1);
                    DAT_0056b0ac->SetRenderState(5, 0);
                    DAT_0056b0ac->vf42(8);
                    DAT_0056b0ac->BeginScene();
                    DAT_0056b0ac->vf38(0);
                    loading->Draw(DAT_0056b0ac, 0);
                    DAT_0056b0ac->EndScene();
                    DAT_0056b0ac->Present();
                    if (loading) {
                        delete loading;
                    }
                    if (!DAT_0057b9f4) {
                        game->Run();
                    }
                }
            }
        }
    }
    if (game) {
        delete game;
    }
    SaveProgressFile("data/options.cfg");
}

// FUNCTION: RALLYTROPHY 0x4a3e40
// Plays the JoWooD logo video (same loop as FUN_004a3b10, plus unused cycle counts).
void PlayJoWooDLogo(void)
{
    BinkVideo* video = new BinkVideo("data/video/jowood.bik", DAT_0056b0ac, 1);
    int done = 0;
    int first = 1;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    while (PumpMessages(0) && !done) {
        if (first) {
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            first = 0;
        }
        if (DAT_0057ba20 || DAT_0057ba28[VK_ESCAPE] || DAT_0057ba28[VK_RETURN] || DAT_0057ba28[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            Timer::GetCycles();
            if (DAT_0056b0ac->m_active && DAT_0056b0ac->BeginScene()) {
                video->Render(DAT_0056b0ac);
                DAT_0056b0ac->EndScene();
                DAT_0056b0ac->Present();
            }
            Timer::GetCycles();
            break;
        default:
            LimitFrameRate(500);
            break;
        }
    }
    if (video) {
        delete video;
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a3fe0
// Plays the intro video (same loop as FUN_004a3b10).
void PlayIntroVideo(void)
{
    BinkVideo* video = new BinkVideo("data/video/intro.bik", DAT_0056b0ac, 1);
    int done = 0;
    int first = 1;
    DAT_0056b0ac->SetRenderState(5, 0);
    DAT_0056b0ac->vf42(8);
    while (PumpMessages(0) && !done) {
        if (first) {
            DAT_0056b0bc->ClearKeys();
            DAT_0057ba20 = 0;
            DAT_0057ba24 = 0;
            first = 0;
        }
        if (DAT_0057ba20 || DAT_0057ba28[VK_ESCAPE] || DAT_0057ba28[VK_RETURN] || DAT_0057ba28[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            if (DAT_0056b0ac->m_active && DAT_0056b0ac->BeginScene()) {
                video->Render(DAT_0056b0ac);
                DAT_0056b0ac->EndScene();
                DAT_0056b0ac->Present();
            }
            break;
        default:
            LimitFrameRate(500);
            break;
        }
    }
    if (video) {
        delete video;
    }
    DAT_0056b0bc->ClearKeys();
    DAT_0057ba20 = 0;
    DAT_0057ba24 = 0;
}

// FUNCTION: RALLYTROPHY 0x4a4170
// Checks a "XXXX-XXXX-XXXX-XXXX" product key: hex digits from the first three
// groups, modulo 0xffff and xored with a magic value, must equal the last group.
int ValidateProductKey(const char* key)
{
    char buf[20] = "0x";
    __int64 value;
    int checksum;

    strncpy(buf + 2, key + 1, 3);
    strncpy(buf + 5, key + 5, 4);
    strncpy(buf + 9, key + 10, 3);
    buf[12] = 0;
    sscanf(buf, "%I64x", &value);

    strncpy(buf + 2, key + 15, 4);
    buf[6] = 0;
    sscanf(buf, "%x", &checksum);

    return (short)checksum == (short)((value % 0xffff) ^ (short)0x9249);
}

// FUNCTION: RALLYTROPHY 0x4a4250
// Shows the product key dialog until a valid key is entered or the user cancels.
int PromptProductKey(HINSTANCE instance)
{
    int accepted;
    for (;;) {
        if (DialogBoxParamA(instance, MAKEINTRESOURCE(0x69), NULL, ProductKeyDlgProc, 0) == IDCANCEL) {
            accepted = 0;
            break;
        }
        if (ValidateProductKey(DAT_0056b1fc)) {
            accepted = 1;
            break;
        }
        MessageBoxA(NULL, DAT_00501cd4, DAT_00501774, MB_ICONHAND | MB_SYSTEMMODAL);
    }
    StoreProductKey(accepted);
    return accepted;
}

// FUNCTION: RALLYTROPHY 0x4a42e0
// Stores the typed product key obfuscated in the registry blob; bit 0 of the
// first xor byte records whether the key was accepted.
void StoreProductKey(int keyAccepted)
{
    DAT_0056b0d8[0] = rand() & 0xfe;
    DAT_0056b0d8[5] = rand() & 0xfe;
    DAT_0056b0d8[10] = rand() & 0xfe;
    DAT_0056b0d8[15] = rand() & 0xfe;
    if (keyAccepted) {
        DAT_0056b0d8[0] |= 1;
    }
    for (int i = 0; i < 4; i++) {
        DAT_0056b0d8[1 + i] = (DAT_0056b1fc[i] - i * 7 - 0x6e) ^ DAT_0056b0d8[0];
        DAT_0056b0d8[6 + i] = (DAT_0056b1fc[5 + i] ^ DAT_0056b0d8[5]) - i * 13 + 0x5f;
        DAT_0056b0d8[11 + i] = (DAT_0056b1fc[10 + i] - i * 23 - 0x4c) ^ DAT_0056b0d8[10];
        DAT_0056b0d8[16 + i] = (DAT_0056b1fc[15 + i] ^ DAT_0056b0d8[15]) - i * 54 + 0x16;
    }
}

// FUNCTION: RALLYTROPHY 0x4a43b0
// Product key dialog: edit control 0x3f9 holds the key.
BOOL CALLBACK ProductKeyDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        SetDlgItemTextA(dialog, 0x3f9, DAT_0056b1fc);
        return TRUE;
    } else if (message == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK) {
            GetDlgItemTextA(dialog, 0x3f9, DAT_0056b1fc, MAX_PATH);
            EndDialog(dialog, 1);
            return TRUE;
        } else if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(dialog, 2);
            return TRUE;
        }
    }
    return FALSE;
}

// FUNCTION: RALLYTROPHY 0x4a4440
// Loads the settings file, falling back to defaults if it's missing or invalid.
void LoadSettingsFile(const char* name)
{
    File file;
    bool valid = false;
    if (FileExists(name)) {
        file.Open(name, 0x81);
        if (file.GetSize() == sizeof(Settings)) {
            file.Read(&DAT_0056b8c8, sizeof(Settings));
            if (DAT_0056b8c8.magic == SETTINGS_MAGIC) {
                valid = true;
            }
        }
    }
    if (!valid) {
        memset(&DAT_0056b8c8, 0, sizeof(Settings));
        DAT_0056b8c8.magic = SETTINGS_MAGIC;
        DAT_0056b8c8.width = 640;
        DAT_0056b8c8.height = 480;
        DAT_0056b8c8.bpp = 16;
        DAT_0056b8c8.unk7c = 1;
        DAT_0056b8c8.textureQuality = 0;
        DAT_0056b8c8.textureFilter = 1;
        DAT_0056b8c8.mipFilter = 1;
        DAT_0056b8c8.antialias = 0;
        DAT_0056b8c8.refresh = 0;
        DAT_0056b8c8.speakers = 0;
        DAT_0056b8c8.unk7d = 1;
        DAT_0056b8c8.unk7e = 0;
        DAT_0056b8c8.sampleRate = 1;
        DAT_0056b8c8.voices = 1;
        DAT_0056b990 = 1;
        int lang = PRIMARYLANGID(GetUserDefaultLangID());
        DAT_0056b8c8.language = 0;
        for (int i = 1; i < GetLanguageCount(); i++) {
            if (GetLanguageId(i) == lang) {
                DAT_0056b8c8.language = i;
                break;
            }
        }
    }
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a45c0
// Writes the 0x98-byte settings block to a file.
void SaveSettingsFile(const char* name, int flag)
{
    DAT_0056b8c8.unk7e = flag != 0;
    File file(name, 0x82);
    file.Write(&DAT_0056b8c8, sizeof(DAT_0056b8c8));
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a4660
// Loads the progress file (current or previous version) into the option
// blocks, then re-checks the stored product key.
void LoadProgressFile(const char* name)
{
    File file;
    bool valid = false;
    if (FileExists(name)) {
        file.Open(name, 0x81);
        if (file.GetSize() == sizeof(Progress)) {
            file.Read(&DAT_0056b700, sizeof(Progress));
            if (DAT_0056b700.magic == PROGRESS_MAGIC) {
                valid = true;
            }
        } else if (file.GetSize() == 0x1bc) {
            file.Read(&DAT_0056b700, 0x1bc);
            if (DAT_0056b700.magic == PROGRESS_MAGIC_OLD) {
                DAT_0056b700.unk1bc = 1;
                DAT_0056b700.unk1c0 = 1;
                valid = true;
            }
        }
    }
    if (!valid) {
        StoreProductKey(0);
        DAT_0056b994 = 1;
    } else {
        memcpy(DAT_00501300, DAT_0056b700.player, sizeof(DAT_00501300));
        DAT_00501408 = DAT_0056b700.unk108;
        DAT_0050140c = DAT_0056b700.unk10c;
        DAT_00501410 = DAT_0056b700.unk110;
        DAT_00501414 = DAT_0056b700.unk114;
        memcpy(DAT_00501418, DAT_0056b700.detail, sizeof(DAT_00501418));
        memcpy(DAT_00501438, DAT_0056b700.unk138, sizeof(DAT_00501438));
        memcpy(DAT_0056b0d8, DAT_0056b700.key, sizeof(DAT_0056b0d8));
        memcpy(DAT_00501498, DAT_0056b700.unk164, sizeof(DAT_00501498));
        DAT_00501478 = DAT_0056b700.unk1bc;
        DAT_0050147c = DAT_0056b700.unk1c0;
        DAT_00501480 = DAT_0056b700.unk1c4;
        DAT_00501498[18] = 0x55;
        DAT_00501498[19] = 0x15155;
        DAT_00501498[20] = 0x155555;
        DAT_00501498[21] = 0x3fffff;
        if (!ValidateProductKey(GetProductKey())) {
            StoreProductKey(0);
        }
    }
    DAT_0056b1fc[MAX_PATH - 1] = 0;
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a4870
// Saves the option blocks and product key blob to the progress file.
void SaveProgressFile(const char* name)
{
    DAT_0056b700.magic = PROGRESS_MAGIC;
    memcpy(DAT_0056b700.player, DAT_00501300, sizeof(DAT_00501300));
    DAT_0056b700.unk108 = DAT_00501408;
    DAT_0056b700.unk10c = DAT_0050140c;
    DAT_0056b700.unk110 = DAT_00501410;
    DAT_0056b700.unk114 = DAT_00501414;
    memcpy(DAT_0056b700.detail, DAT_00501418, sizeof(DAT_00501418));
    memcpy(DAT_0056b700.unk138, DAT_00501438, sizeof(DAT_00501438));
    memcpy(DAT_0056b700.key, DAT_0056b0d8, sizeof(DAT_0056b0d8));
    memcpy(DAT_0056b700.unk164, DAT_00501498, sizeof(DAT_00501498));
    DAT_0056b700.unk1bc = DAT_00501478;
    DAT_0056b700.unk1c0 = DAT_0050147c;
    DAT_0056b700.unk1c4 = DAT_00501480;
    File file(name, 0x82);
    file.Write(&DAT_0056b700, sizeof(Progress));
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a49b0
// Picks a detail level (0-4) from the renderer's capabilities and video memory.
void AutoDetectDetail(void)
{
    if (DAT_0056b0ac) {
        DWORD memory;
        DWORD caps = *DAT_0056b0ac->GetCaps();
        int a = 0;
        int b = 0;
        int level = 0;
        memory = DAT_0056b0ac->m_memory;
        if (caps & 2) a = 1;
        if (caps & 4) b = 1;
        if (a && b && memory > 128) {
            level = 4;
        } else if (a && b && memory > 64) {
            level = 3;
        } else if (a && b) {
            level = 2;
        } else if (memory > 48) {
            level = 2;
        } else if (memory > 40) {
            level = 1;
        }
        DAT_00501418[0] = DAT_005015bc[level];
        DAT_00501418[1] = DAT_005015d0[level];
        DAT_00501418[5] = DAT_005015e4[level];
        DAT_00501418[4] = DAT_005015f8[level];
        DAT_00501418[3] = DAT_0050160c[level];
        DAT_00501418[2] = DAT_00501620[level];
    }
}

// 2026-12-14: FUN_004a7d30 moved to model_triangle_cache.cpp (it writes the x87 control-word globals 0x577bc0/0x577bc4 that only that
// TU's 0x4a7da0 reads, and the address lies inside its 0x4a65c0..0x4a94c0 range).

