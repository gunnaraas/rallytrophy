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
#include "race.h"
#include "net_session.h"
#include "rallytrophy.h"
#include "menu_screen.h"
#include "service_menu.h"
#include "race_options_menu.h"
#include "network_options_menu.h"
#include "menu_manager.h"
#include "lobby_screen.h"
#include "player_name_menu.h"
#include "slot_menu.h"
#include "replay_menu.h"
#include "track_select_menu.h"
#include "car.h"
#include "game.h"
#include "bink_video.h"
#include "fpu_control.h"

// 2026-12-25 (iteration 354): private to this file; were in include/rallytrophy.h. Previous lines: commit 136fa465.
struct AdapterEntry { // 0x14 bytes; array at DAT_0056b968
    RenderDevice* adapter; // 0x0
    DisplayMode* mode;       // 0x4: selected mode
    int modeIndex;           // 0x8
    int refresh;             // 0xc: Settings::refresh
    int antialias;           // 0x10: Settings::antialias
};

// Game settings, saved as a 0x98-byte file (see FUN_004a4440 / FUN_004a45c0).
struct Settings {
    DWORD magic;       // 0x00: SETTINGS_MAGIC
    GUID adapter;      // 0x04: selected adapter
    char device[80];   // 0x14: selected sound device name
    int speakers;      // 0x64: 0 = 2 speakers, 1 = headphones, 2 = surround, 3 = 4 speakers
    int width;         // 0x68
    int height;        // 0x6c
    int bpp;           // 0x70
    int refresh;       // 0x74: refresh rate (Hz, 0 = default)
    int antialias;     // 0x78: anti-aliasing samples (0 = none)
    char tripleBuffered; // 0x7c: window creation flag (cleared if the mode fails)
    // 2026-12-24 (iteration 342): was unk7d; the control 0x3fa is not in the setup dialog (neither 1.00 nor 1.01), so OK always stores 0.
    char removedCheckBox; // 0x7d
    // 2026-12-24 (iteration 342): both callers of SaveSettingsFile pass 1; nothing in this program reads it.
    char unk7e;        // 0x7e: set by FUN_004a45c0
    int language;      // 0x80: index into the language list
    int textureQuality; // 0x84: 0 = 16 bits, 1 = 32 bits, 2 = compressed (render state 6)
    int textureFilter;  // 0x88: 0 nearest, 1 linear, 2 anisotropic (render state 7)
    int mipFilter;      // 0x8c: 0 none, 1 nearest, 2 linear (render state 8)
    int sampleRate;     // 0x90: index into DAT_005015b0 (11/22/44 kHz)
    int voices;         // 0x94: index into DAT_00501590 (8..64 voices)
};

// 2026-12-25 (iteration 351): private to this file; were in include/rallytrophy.h. Previous lines: commit 136fa465.
struct Progress {
    DWORD magic;              // 0x000
    GameOptions options;      // 0x004
    ForceOptions force;       // 0x108
    DetailOptions detail;     // 0x118
    SoundVolumes volumes;     // 0x138
    unsigned char key[20];    // 0x150: product key blob
    UnlockState unlocks;      // 0x164
    AssistOptions assists;    // 0x1bc
};

// 2026-12-25 (iteration 350): private to this file; were in include/rallytrophy.h. Previous lines: commit 136fa465.
extern int g_setupOnly;  /* "setup" on the command line: only show the setup dialog */ // 0x56b998
extern HICON g_appIcon; // 0x56b98c
extern Array<AdapterEntry> g_adapterEntries; /* display adapters (setup dialog) */ // 0x56b968
extern HANDLE g_setupImage1, g_setupImage0; /* setup dialog images */ // 0x56b960, 0x56b964
int SelectSavedDevice(void);
BOOL CALLBACK SetupDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
extern int g_selectedAdapter;           /* selected adapter */ // 0x56b984
extern int g_selectedSoundDevice;           /* selected sound device */ // 0x56b988
extern int g_setupAdvancedOptions;           /* setup dialog: advanced options enabled */ // 0x56b0f8
void FillDisplayModeCombo(HWND dialog);
void FillRefreshAndAntialiasCombos(HWND dialog);
void ShutdownSubsystems(void);
void PlayBugbearLogo(void);
void RunGameFlow(const char* commandLine);
void PlayJoWooDLogo(void);
void PlayIntroVideo(void);
extern void* g_shaderFiles[0x40];   /* file data loaded by LoadShaderFile */ // 0x56b0fc
extern Settings g_settings; // 0x56b8c8
extern int g_settingsMissing; // 0x56b990
void LoadSettingsFile(const char* name);
extern Progress g_progress; // 0x56b700
extern int g_progressInvalid; // 0x56b994
void LoadProgressFile(const char* name);
void LoadShaderFile(const char* name, int slot);
void SaveSettingsFile(const char* name, int flag);
void AutoDetectDetail(void);
int RunSetup(HINSTANCE instance);  /* setup dialog: 1 OK, -1 no 3D device */
bool OpenWindowAndCreateSubsystems(HINSTANCE instance); /* opens the display mode and creates subsystems */
extern char g_typedProductKey[];            /* product key typed into the key dialog */ // 0x56b1fc
int ValidateProductKey(const char* key);     /* validates a product key */
int PromptProductKey(HINSTANCE instance);
void StoreProductKey(int keyAccepted);
BOOL CALLBACK ProductKeyDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

// Tables of the setup dialog and the quality levels, in the original's order (0x501590..0x501634).
// 2026-12-24 (iteration 345): an array: the literal "None" of the setup dialog is a second copy (0x501820).
static char s_none[] = "None";  // 0x501588
int g_voiceCounts[8] = {8, 16, 24, 32, 40, 48, 56, 64};  // 0x501590
int g_sampleRates[3] = {11025, 22050, 44100};            // 0x5015b0
int g_viewDistanceByLevel[5] = {0, 20, 30, 30, 40};      // 0x5015bc
int g_trackDetailByLevel[5] = {0, 1, 2, 3, 3};           // 0x5015d0
int g_reflectionByLevel[5] = {0, 0, 1, 1, 1};            // 0x5015e4
int g_effectDetailByLevel[5] = {0, 0, 1, 2, 2};          // 0x5015f8
int g_playerDetailByLevel[5] = {1, 2, 3, 4, 4};          // 0x50160c
int g_opponentDetailByLevel[5] = {0, 0, 0, 0, 1};        // 0x501620
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
// 2026-12-24 (iteration 345): the original has these seven behind std::_Ios_init of <iostream>, so they have an initialiser. Previous lines: commit e4b59d99.
RenderPluginLoader* g_renderPluginLoader = 0;  // 0x56b980
int g_selectedAdapter = 0;  // 0x56b984
int g_selectedSoundDevice = 0;  // 0x56b988
HICON g_appIcon = 0;  // 0x56b98c
int g_settingsMissing = 0;  // 0x56b990
int g_progressInvalid = 0;  // 0x56b994
int g_setupOnly = 0;  // 0x56b998
// <iostream> declares the static ios_base::Init (0x56b97d) and _Winit (0x56b97c) objects; in this module it is
// included after the particle pool.
#include <iostream>

// The display adapter list: preallocates 64 entries.
// 2026-12-24 (iteration 341): this defines g_adapterEntries itself; AdapterArray g_displayAdapters was a second storage for it, which nothing else read. Previous lines: commit 14e29c31.
Array<AdapterEntry> g_adapterEntries(64, 64);  // 0x56b968
HANDLE g_setupImage0;  // 0x56b964
HANDLE g_setupImage1;  // 0x56b960
Settings g_settings;  // 0x56b8c8
Progress g_progress;  // 0x56b700
char g_installPath[0x400];  // 0x56b300
char g_typedProductKey[MAX_PATH];  // 0x56b1fc
void* g_shaderFiles[0x40];  // 0x56b0fc
int g_setupAdvancedOptions;  // 0x56b0f8

// FUNCTION: RALLYTROPHY 0x4a19f0
// SYMBOL: _$E18

// FUNCTION: RALLYTROPHY 0x4a1a00
// SYMBOL: _$E20

// FUNCTION: RALLYTROPHY 0x4a1a30
// SYMBOL: _$E24

// FUNCTION: RALLYTROPHY 0x4a1a40
// SYMBOL: _$E26

// FUNCTION: RALLYTROPHY 0x4a1a70
// SYMBOL: _$E29

// FUNCTION: RALLYTROPHY 0x4a1ab0
// SYMBOL: _$E31


// FUNCTION: RALLYTROPHY 0x4a1ad0
// Stores the directory containing RallyTrophy.exe in the registry as "HDPath".
void StoreInstallPath(void)
{
    int i;

    g_installPath[0] = 0;
    GetModuleFileNameA(0, g_installPath, sizeof(g_installPath));

    for (i = strlen(g_installPath) - 1; i > 0; i--) {
        if (g_installPath[i] == '/' || g_installPath[i] == '\\') {
            break;
        }
    }
    if (i > 0) {
        g_installPath[i] = 0;
    }

    SetRegistryString(g_registryKey, "HDPath", g_installPath);
}

// FUNCTION: RALLYTROPHY 0x4a1b40
int WINAPI WinMain(HINSTANCE instance, HINSTANCE prevInstance, LPSTR commandLine, int showCommand)
{
    srand(timeGetTime());
    RegCreateKeyExA(HKEY_LOCAL_MACHINE, "Software\\Bugbear\\Rally Trophy", 0, NULL, 0, KEY_ALL_ACCESS, NULL, &g_registryKey, NULL);
    StoreInstallPath();
    if (commandLine && (!stricmp(commandLine, "setup") || !stricmp(commandLine, "-setup"))) {
        g_setupOnly = 1;
    }
    CoInitializeEx(NULL, 0);
    g_commandLine = new CommandLine(commandLine);
    for (int i = 0; i < g_commandLine->GetCount(); i++) {
        if (!stricmp(g_commandLine->GetArg(i), "/s")) {
            g_race.sessionScores = 1;
        } else if (!stricmp(g_commandLine->GetArg(i), "/r")) {
            g_race.relayRace = 1;
        }
    }
    g_appIcon = LoadIconA(instance, MAKEINTRESOURCE(0x66));
    SaveFpuControlWord();

    try {
        try {
            remove("data/highscores/sessionscores.hs");
            LoadLanguageList();
            LoadSettingsFile("data/device.cfg");
            LoadProgressFile("data/options.cfg");
            if (!g_setupOnly && !(g_productKeyBlob[0] & 1) && !PromptProductKey(instance)) {
                return -1;
            }
            int result = RunSetup(instance);
            if (g_setupOnly) {
                if (result == 1) {
                    SaveSettingsFile("data/device.cfg", 1);
                }
            } else if (result == -1) {
                MessageBoxA(NULL, "No suitable 3d-devices found", "ERROR", MB_ICONHAND);
            } else if (result == 1 && g_renderPluginLoader->SelectDevice(g_adapterEntries[g_selectedAdapter].adapter) && OpenWindowAndCreateSubsystems(instance)) {
                if (g_progressInvalid) {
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
    if (g_commandLine) {
        delete g_commandLine;
    }
    return 0;
}

// FUNCTION: RALLYTROPHY 0x4a1fe0
// Loads the renderer plugin, lists its adapters (preselecting the saved display
// mode) and runs the setup dialog unless the saved settings can be used as is.
// Returns 1 to start the game, -1 if no plugin could be loaded.
int RunSetup(HINSTANCE instance)
{
    g_renderPluginLoader = new RenderPluginLoader();
    g_soundSystem = new SoundSystem();
    if (!g_renderPluginLoader->LoadPlugin("device/bbdx8.dll")) {
        return -1;
    }
    AdapterNode* node = g_renderPluginLoader->GetDevices()->m_head;
    int width = g_settings.width;
    int height = g_settings.height;
    int bpp = g_settings.bpp;
    while (node) {
        AdapterEntry entry;
        entry.antialias = g_settings.antialias;
        entry.adapter = node->data;
        entry.modeIndex = 0;
        entry.mode = 0;
        entry.refresh = g_settings.refresh;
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
        g_adapterEntries.Add(entry);
        node = node->next;
    }

    int result = 1;
    if (g_settingsMissing || g_setupOnly || !SelectSavedDevice()) {
        g_setupImage0 = LoadImageA(instance, MAKEINTRESOURCE(0x6a), 0, 0, 0, 0);
        g_setupImage1 = LoadImageA(instance, MAKEINTRESOURCE(0x6b), 0, 0, 0, 0);
        result = DialogBoxParamA(instance, MAKEINTRESOURCE(0x65), NULL, SetupDlgProc, 0) != IDCANCEL;
        DeleteObject(g_setupImage0);
        DeleteObject(g_setupImage1);
    }
    return result;
}

// Returns whether the saved device, adapter and display mode (including refresh
// rate and anti-aliasing) are still available, selecting them if so.
// FUNCTION: RALLYTROPHY 0x4a2270
// 2026-12-23 (iteration 334): EXACT, no steering. Three scans one after the other, each with its own flag, as in the setup dialog FUN_004a2440 below: the adapter
// scan stores DAT_0056b984, sets its flag and leaves the loop; the mode scan reads DAT_0056b984 back. All older forms had the mode scan inside the adapter loop or
// indexed it with the loop's j, and the guard jump then never went to the early return. The device scan is the dialog's (`devices[i]`, no iterator, no `snd`).
// Found by trying the sibling's structure (not computed). Previous lines: commit 64e2ee8e.
// History: analysis/history/winmain.md
int SelectSavedDevice(void)
{
    bool deviceFound = false;
    std::vector<DeviceInfo>& devices = g_soundSystem->m_devices;
    for (unsigned int i = 0; i < devices.size(); i++) {
        if (!strcmp(devices[i].name, g_settings.device)) {
            deviceFound = true;
            g_selectedSoundDevice = i;
        }
    }
    if (!deviceFound) {
        return 0;
    }

    bool adapterFound = false;
    for (int j = 0; j < g_adapterEntries.m_count; j++) {
        if (!memcmp(g_adapterEntries[j].adapter->GetGuid(), &g_settings.adapter, sizeof(GUID))) {
            g_selectedAdapter = j;
            adapterFound = true;
            break;
        }
    }
    if (!adapterFound) {
        return 0;
    }

    int width = g_settings.width;
    int height = g_settings.height;
    int bpp = g_settings.bpp;
    int refresh = g_settings.refresh;
    int antialias = g_settings.antialias;
    bool modeFound = false;
    std::vector<DisplayMode*>* modes = g_adapterEntries[g_selectedAdapter].adapter->GetModes();
    for (unsigned int k = 0; k < modes->size(); k++) {
        DisplayMode* mode = (*modes)[k];
        if (mode->width == width && mode->height == height && mode->bpp == bpp) {
            for (int r = 0; r < mode->refreshCount; r++) {
                if (mode->refresh[r] == refresh && (!antialias || (mode->antialias & (1 << antialias)))) {
                    modeFound = true;
                    break;
                }
            }
        }
    }
    if (!modeFound) {
        return 0;
    }
    return 1;
}


// 2026-12-24 (iteration 339): the controls of the setup dialog, named after what SetupDlgProc does with them (they were numbers; the names
// are ours). 0x3eb and 0x3fa are check boxes of unknown meaning, 0x3fe to 0x40b the labels of the advanced options.
enum SetupControl {
    IDC_ADAPTER            = 0x3e8, // display adapter list
    IDC_DISPLAY_MODE       = 0x3e9, // width x height x depth list
    IDC_TRIPLE_BUFFERING   = 0x3eb, // check box (2026-12-24, iteration 341: this one and IDC_PRODUCT_KEY; were numbers)
    IDC_TEXTURE_QUALITY    = 0x3ed,
    IDC_TEXTURE_FILTER     = 0x3ee,
    IDC_MIP_FILTER         = 0x3ef,
    IDC_SOUND_DEVICE       = 0x3f2,
    IDC_LANGUAGE           = 0x3f3,
    IDC_REFRESH_RATE       = 0x3f4,
    IDC_ANTIALIASING       = 0x3f5,
    IDC_SPEAKERS           = 0x3f6,
    IDC_PRODUCT_KEY        = 0x3f9, // edit field of the product key dialog
    IDC_JOWOOD_LOGO        = 0x3fb, // opens the web page of the publisher
    IDC_BUGBEAR_LOGO       = 0x3fc, // opens the web page of the developer
    IDC_ADVANCED           = 0x3fd, // switches the advanced options on and off
    IDC_SAMPLE_RATE        = 0x404,
    IDC_VOICES             = 0x406, // number of sound voices
    IDC_LANGUAGE_LABEL     = 0x40d,
};

// FUNCTION: RALLYTROPHY 0x4a2440
// Keep declaration order, but initialize found after binding devices: VC6
// assigns stack slots by declaration and schedules stores by assignment.
// Setup dialog: adapter, display mode, sound device and quality options.
BOOL CALLBACK SetupDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        int item;
        g_setupAdvancedOptions = 0;
        SendDlgItemMessageA(dialog, IDC_ADAPTER, CB_RESETCONTENT, 0, 0);

        bool found;
        std::vector<DeviceInfo>& devices = g_soundSystem->m_devices;
        found = false;
        unsigned int i;
        for (i = 0; i < devices.size(); i++) {
            item = SendDlgItemMessageA(dialog, IDC_SOUND_DEVICE, CB_ADDSTRING, 0, (LPARAM)devices[i].name);
            SendDlgItemMessageA(dialog, IDC_SOUND_DEVICE, CB_SETITEMDATA, item, i);
            if (!strcmp(devices[i].name, g_settings.device)) {
                found = true;
                g_selectedSoundDevice = i;
            }
        }
        if (!found) {
            g_selectedSoundDevice = g_soundSystem->m_default;
        }

        for (i = 0; (int)i < g_adapterEntries.m_count; i++) {
            item = SendDlgItemMessageA(dialog, IDC_ADAPTER, CB_ADDSTRING, 0, (LPARAM)g_adapterEntries[i].adapter->GetName());
            SendDlgItemMessageA(dialog, IDC_ADAPTER, CB_SETITEMDATA, item, i);
            if (!memcmp(g_adapterEntries[i].adapter->GetGuid(), &g_settings.adapter, sizeof(GUID))) {
                g_selectedAdapter = i;
            }
        }
        SendDlgItemMessageA(dialog, IDC_ADAPTER, CB_SETCURSEL, g_selectedAdapter, 0);
        SendDlgItemMessageA(dialog, IDC_SOUND_DEVICE, CB_SETCURSEL, g_selectedSoundDevice, 0);
        SendDlgItemMessageA(dialog, IDC_TRIPLE_BUFFERING, BM_SETCHECK, g_settings.tripleBuffered != 0, 0);
        SendDlgItemMessageA(dialog, 0x3fa, BM_SETCHECK, g_settings.removedCheckBox != 0, 0);

        item = SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_ADDSTRING, 0, (LPARAM)"2 Speakers");
        SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_ADDSTRING, 0, (LPARAM)"Headphones");
        SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_ADDSTRING, 0, (LPARAM)"Surround");
        SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_ADDSTRING, 0, (LPARAM)"4 Speakers");
        SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_SETITEMDATA, item, 3);
        SendDlgItemMessageA(dialog, IDC_SPEAKERS, CB_SETCURSEL, g_settings.speakers, 0);
        item = SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_ADDSTRING, 0, (LPARAM)"11 khz");
        SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_ADDSTRING, 0, (LPARAM)"22 khz");
        SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_ADDSTRING, 0, (LPARAM)"44 khz");
        SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, IDC_SAMPLE_RATE, CB_SETCURSEL, g_settings.sampleRate, 0);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"8");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"16");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"24");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"32");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 3);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"40");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 4);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"48");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 5);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"56");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 6);
        item = SendDlgItemMessageA(dialog, IDC_VOICES, CB_ADDSTRING, 0, (LPARAM)"64");
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETITEMDATA, item, 7);
        SendDlgItemMessageA(dialog, IDC_VOICES, CB_SETCURSEL, g_settings.voices, 0);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_ADDSTRING, 0, (LPARAM)"High (32 Bits)");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_ADDSTRING, 0, (LPARAM)"Medium (16 Bits)");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_ADDSTRING, 0, (LPARAM)"Low (Compressed)");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_SETITEMDATA, item, 2);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_ADDSTRING, 0, (LPARAM)"Nearest");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_ADDSTRING, 0, (LPARAM)"Linear");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_ADDSTRING, 0, (LPARAM)"Anisotropic");
        SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, IDC_TEXTURE_FILTER, CB_SETCURSEL, g_settings.textureFilter, 0);
        item = SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_ADDSTRING, 0, (LPARAM)"None");
        SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_SETITEMDATA, item, 0);
        item = SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_ADDSTRING, 0, (LPARAM)"Nearest");
        SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_SETITEMDATA, item, 1);
        item = SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_ADDSTRING, 0, (LPARAM)"Linear");
        SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_SETITEMDATA, item, 2);
        SendDlgItemMessageA(dialog, IDC_MIP_FILTER, CB_SETCURSEL, g_settings.mipFilter, 0);

        for (int k = 0; k < GetLanguageCount(); k++) {
            item = SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_ADDSTRING, 0, (LPARAM)GetLanguageName(k));
            SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_SETITEMDATA, item, k);
        }
        if (g_settings.language >= GetLanguageCount()) {
            g_settings.language = 0;
        }
        SendDlgItemMessageA(dialog, IDC_LANGUAGE, CB_SELECTSTRING, (WPARAM)-1, (LPARAM)GetLanguageName(g_settings.language));
        if (GetLanguageCount() < 2) {
            EnableWindow(GetDlgItem(dialog, IDC_LANGUAGE), FALSE);
            EnableWindow(GetDlgItem(dialog, IDC_LANGUAGE_LABEL), FALSE);
        }

        int quality;
        switch (g_settings.textureQuality) {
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
        SendDlgItemMessageA(dialog, IDC_TEXTURE_QUALITY, CB_SETCURSEL, quality, 0);

        SendMessageA(dialog, WM_SETICON, ICON_BIG, (LPARAM)g_appIcon);
        SendMessageA(dialog, WM_SETICON, ICON_SMALL, (LPARAM)g_appIcon);
        SendDlgItemMessageA(dialog, IDC_JOWOOD_LOGO, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)g_setupImage0);
        SendDlgItemMessageA(dialog, IDC_BUGBEAR_LOGO, BM_SETIMAGE, IMAGE_BITMAP, (LPARAM)g_setupImage1);
        FillDisplayModeCombo(dialog);
        return TRUE;
    } else if (message == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK) {
            g_settings.tripleBuffered = SendDlgItemMessageA(dialog, IDC_TRIPLE_BUFFERING, BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_settings.removedCheckBox = SendDlgItemMessageA(dialog, 0x3fa, BM_GETCHECK, 0, 0) == BST_CHECKED;
            g_settings.adapter = *g_adapterEntries[g_selectedAdapter].adapter->GetGuid();
            memset(g_settings.device, 0, sizeof(g_settings.device));
            strcpy(g_settings.device, g_soundSystem->m_devices[g_selectedSoundDevice].name);
            g_settings.width = g_adapterEntries[g_selectedAdapter].mode->width;
            g_settings.height = g_adapterEntries[g_selectedAdapter].mode->height;
            g_settings.bpp = g_adapterEntries[g_selectedAdapter].mode->bpp;
            EndDialog(dialog, 1);
            return TRUE;
        } else if (LOWORD(wParam) == IDCANCEL) {
            EndDialog(dialog, 2);
            return TRUE;
        } else if (LOWORD(wParam) == IDC_JOWOOD_LOGO) {
            ShellExecuteA(dialog, "open", "iexplore.exe", "http://www.jowood.com/", NULL, SW_SHOWNORMAL);
            return TRUE;
        } else if (LOWORD(wParam) == IDC_BUGBEAR_LOGO) {
            ShellExecuteA(dialog, "open", "iexplore.exe", "http://www.bugbear.fi/", NULL, SW_SHOWNORMAL);
            return TRUE;
        } else if (LOWORD(wParam) == IDC_ADVANCED) {
            g_setupAdvancedOptions = !g_setupAdvancedOptions;
            EnableWindow(GetDlgItem(dialog, IDC_TEXTURE_QUALITY), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_MIP_FILTER), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_TEXTURE_FILTER), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_REFRESH_RATE), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_ANTIALIASING), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x3fe), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x400), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x3ff), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x400), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x401), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x402), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x403), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x409), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_SAMPLE_RATE), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, 0x40b), g_setupAdvancedOptions);
            EnableWindow(GetDlgItem(dialog, IDC_VOICES), g_setupAdvancedOptions);
        } else if (HIWORD(wParam) == CBN_SELENDOK) {
            int selected = SendMessageA((HWND)lParam, CB_GETCURSEL, 0, 0);
            int data = SendMessageA((HWND)lParam, CB_GETITEMDATA, selected, 0);
            if (selected == CB_ERR) {
                return TRUE;
            }
            switch (LOWORD(wParam)) {
            case IDC_ADAPTER:
                if (data != g_selectedAdapter) {
                    g_selectedAdapter = data;
                    FillDisplayModeCombo(dialog);
                    return TRUE;
                }
                break;
            case IDC_SOUND_DEVICE:
                g_selectedSoundDevice = data;
                return TRUE;
            case IDC_SPEAKERS:
                g_settings.speakers = data;
                return TRUE;
            case IDC_DISPLAY_MODE: {
                std::vector<DisplayMode*>* modes = g_adapterEntries[g_selectedAdapter].adapter->GetModes();
                g_adapterEntries[g_selectedAdapter].modeIndex = data;
                g_adapterEntries[g_selectedAdapter].mode = (*modes)[data];
                FillRefreshAndAntialiasCombos(dialog);
                return TRUE;
            }
            case IDC_REFRESH_RATE:
                g_adapterEntries[g_selectedAdapter].refresh = data;
                g_settings.refresh = data;
                return TRUE;
            case IDC_ANTIALIASING:
                g_adapterEntries[g_selectedAdapter].antialias = data;
                g_settings.antialias = data;
                return TRUE;
            case IDC_TEXTURE_QUALITY:
                g_settings.textureQuality = data;
                return TRUE;
            case IDC_TEXTURE_FILTER:
                g_settings.textureFilter = data;
                return TRUE;
            case IDC_MIP_FILTER:
                g_settings.mipFilter = data;
                return TRUE;
            case IDC_LANGUAGE:
                g_settings.language = data;
                return TRUE;
            case IDC_SAMPLE_RATE:
                g_settings.sampleRate = data;
                return TRUE;
            case IDC_VOICES:
                g_settings.voices = data;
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
    SendDlgItemMessageA(dialog, IDC_DISPLAY_MODE, CB_RESETCONTENT, 0, 0);
    std::vector<DisplayMode*>* modes = g_adapterEntries[g_selectedAdapter].adapter->GetModes();
    unsigned int i = 0;
    DisplayMode** first = modes->begin();
    for (; i < modes->size(); i++) {
        DisplayMode* mode = first[i];
        char text[80];
        sprintf(text, "%ld x %ld x %ld", mode->width, mode->height, mode->bpp);
        int item = SendDlgItemMessageA(dialog, IDC_DISPLAY_MODE, CB_ADDSTRING, 0, (LPARAM)text);
        SendDlgItemMessageA(dialog, IDC_DISPLAY_MODE, CB_SETITEMDATA, item, i);
        if (mode == g_adapterEntries[g_selectedAdapter].mode) {
            SendDlgItemMessageA(dialog, IDC_DISPLAY_MODE, CB_SETCURSEL, item, 0);
        }
    }
    FillRefreshAndAntialiasCombos(dialog);
}

// FUNCTION: RALLYTROPHY 0x4a3170
// Fills the refresh rate (0x3f4) and anti-aliasing (0x3f5) combo boxes for the
// selected mode and stores the resulting choices.
void FillRefreshAndAntialiasCombos(HWND dialog)
{
    SendDlgItemMessageA(dialog, IDC_REFRESH_RATE, CB_RESETCONTENT, 0, 0);
    SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_RESETCONTENT, 0, 0);
    DisplayMode* mode = g_adapterEntries[g_selectedAdapter].mode;
    int refresh = g_adapterEntries[g_selectedAdapter].refresh;
    int antialias = g_adapterEntries[g_selectedAdapter].antialias;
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
        item = SendDlgItemMessageA(dialog, IDC_REFRESH_RATE, CB_ADDSTRING, 0, (LPARAM)text);
        SendDlgItemMessageA(dialog, IDC_REFRESH_RATE, CB_SETITEMDATA, item, mode->refresh[i]);
        if (!selected) {
            SendDlgItemMessageA(dialog, IDC_REFRESH_RATE, CB_SETCURSEL, item, 0);
            selected = 1;
        }
        if (refresh == mode->refresh[i]) {
            SendDlgItemMessageA(dialog, IDC_REFRESH_RATE, CB_SETCURSEL, item, 0);
            selectedRefresh = mode->refresh[i];
            selected = 1;
        }
    }
    item = SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_ADDSTRING, 0, (LPARAM)s_none);
    SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_SETITEMDATA, item, 0);
    SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_SETCURSEL, item, 0);
    for (int samples = 2; samples <= 16; samples++) {
        if (mode->GetAntialias() & (1 << samples)) {
            sprintf(text, "%i samples", samples);
            item = SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_ADDSTRING, 0, (LPARAM)text);
            SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_SETITEMDATA, item, samples);
            if (antialias == samples) {
                SendDlgItemMessageA(dialog, IDC_ANTIALIASING, CB_SETCURSEL, item, 0);
                selectedAntialias = samples;
            }
        }
    }
    g_adapterEntries[g_selectedAdapter].refresh = selectedRefresh;
    g_settings.refresh = selectedRefresh;
    g_adapterEntries[g_selectedAdapter].antialias = selectedAntialias;
    g_settings.antialias = selectedAntialias;
}

// FUNCTION: RALLYTROPHY 0x4a3390
// Opens the game window in the selected display mode, configures the renderer,
// loads the shaders and creates the input, sound and game subsystems.
bool OpenWindowAndCreateSubsystems(HINSTANCE instance)
{
    g_renderDevice = g_adapterEntries[g_selectedAdapter].adapter;
    if (g_renderDevice->GetCaps()[1] & 8) {
        g_renderOptions.unk00 = 1;
    }
    HCURSOR cursor = LoadCursorA(NULL, IDC_ARROW);
    int flags = 0;
    if (g_settings.tripleBuffered) {
        flags = 1;
    }
    g_gameWindow = g_renderDevice->OpenWindow(instance, "Rally Trophy", g_appIcon, cursor,
        g_adapterEntries[g_selectedAdapter].mode, g_settings.refresh, g_settings.antialias, flags);
    if (!g_gameWindow) {
        g_renderDevice->Release();
        flags &= ~1;
        g_settings.tripleBuffered = 0;
        g_gameWindow = g_renderDevice->OpenWindow(instance, "Rally Trophy", g_appIcon, cursor,
            g_adapterEntries[g_selectedAdapter].mode, g_settings.refresh, g_settings.antialias, flags);
        if (!g_gameWindow) {
            g_renderDevice->Release();
            MessageBoxA(NULL, "Cannot open display mode", "Rally Trophy Error", MB_ICONINFORMATION);
            return false;
        }
    }

    DeviceInfo* wanted = &g_soundSystem->m_devices[g_selectedSoundDevice];
    DeviceInfo* device = g_soundSystem->OpenOutput(g_sampleRates[g_settings.sampleRate], 16, 2, 4,
        g_voiceCounts[g_settings.voices], wanted, g_settings.speakers);
    if (device != wanted) {
        memset(g_settings.device, 0, sizeof(g_settings.device));
        if (device) {
            strcpy(g_settings.device, device->name);
        }
    }

    g_renderDevice->SetRenderState(RS_TEXTURE_QUALITY, g_settings.textureQuality);
    g_renderDevice->SetRenderState(RS_TEXTURE_FILTER, g_settings.textureFilter);
    g_renderDevice->SetRenderState(RS_MIP_FILTER, g_settings.mipFilter);
    int value = g_settings.mipFilter ? 12 : 0;
    g_renderDevice->SetRenderState(RS_MIP_LEVELS, value);
    g_screenScale.x = g_renderDevice->GetWidth() / 1024.0f;
    g_screenScale.y = g_renderDevice->GetHeight() * (1.0f / 768.0f); // 2026-12-24 (iteration 345): the shared literal 0x4e1354. Previous lines: commit e4b59d99.
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    g_renderDevice->EnableLights(0);

    memset(g_shaderFiles, 0, sizeof(g_shaderFiles));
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

    if ((g_renderDevice->HasEffect(1) && g_renderDevice->HasEffect(3) && g_renderDevice->HasEffect(11)) ||
        (g_renderDevice->HasEffect(2) && g_renderDevice->HasEffect(4) && g_renderDevice->HasEffect(12))) {
        g_renderOptions.cubeReflections = 1;
    }
    if ((g_renderDevice->HasEffect(6) && g_renderDevice->HasEffect(8) && g_renderDevice->HasEffect(13)) ||
        (g_renderDevice->HasEffect(7) && g_renderDevice->HasEffect(9) && g_renderDevice->HasEffect(14))) {
        g_renderOptions.standardReflections = 1;
    }

    g_keyboardInput = new KeyboardInput();
// 2026-12-19 (iteration 275): T_56b0c0 is MouseInput (rallytrophy.h) (previous line `DAT_0056b0c0 = new T_56b0c0();`: commit 495f1c4).
    g_mouseInput = new MouseInput();
    SetKeyRepeatEnabled(1);
    LoadLanguageTexts(g_settings.language);
// 2026-12-18 (iteration 269): T_56b0b4 is ControllerInput, the DirectInput 8 game-controller manager (NOTES iteration 268 near-miss section); the new-expression renamed (previous text: commit 403cd46).
    g_controllerInput = new ControllerInput(g_gameWindow, 1);
    g_netSession = new NetSession();
    g_netSession->EmptyStub();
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
    g_shaderFiles[slot] = data;
    g_renderDevice->LoadFileData(name, data, file.GetSize(), slot);
}

// Shuts down the game's subsystems and frees loaded files.
// FUNCTION: RALLYTROPHY 0x4a3a00
// original: FUN_004a3a00
// The tested pointer stays in ecx as the destructor's `this`; operator delete gets a local copy taken inside the if.
// History: analysis/history/winmain_cleanup.md
void ShutdownSubsystems(void)
{
    for (int i = 0; i < 0x40; i++) {
        if (g_shaderFiles[i]) {
            operator delete(g_shaderFiles[i]);
        }
    }
    if (g_keyboardInput) {
        delete g_keyboardInput;
    }
    g_keyboardInput = 0;
    if (g_mouseInput) {
        delete g_mouseInput;
    }
    g_mouseInput = 0;
    if (g_controllerInput) {
        delete g_controllerInput;
    }
    g_controllerInput = 0;
    if (g_soundSystem) {
        delete g_soundSystem;
    }
    g_soundSystem = 0;
    if (g_renderDevice) {
        g_renderDevice->Release();
        g_renderDevice = 0;
    }
    if (g_renderPluginLoader) {
        // fakematch: destroyed through the global and freed through a copy taken inside the if; a plain
        // `delete DAT_0056b980` keeps the pointer in esi and copies it to ecx (3 bytes off).
        RenderPluginLoader* loader = g_renderPluginLoader;
        g_renderPluginLoader->~RenderPluginLoader();
        operator delete(loader);
        g_renderPluginLoader = 0;
    }
    if (g_netSession) {
        delete g_netSession;
    }
    g_netSession = 0;
    FreeLanguageTexts();
    FreeArchiveCaches();
    GetFpuControlWord();
}


// FUNCTION: RALLYTROPHY 0x4a3b10
// Plays the Bugbear logo video until it ends or Escape/Enter/Space/a click skips it.
void PlayBugbearLogo(void)
{
    BinkVideo* video = new BinkVideo("data/video/bugbear.bik", g_renderDevice, 1);
    int done = 0;
    int first = 1;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    while (PumpMessages(0) && !done) {
        if (first) {
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            first = 0;
        }
        if (g_leftButtonPressed || g_keyPressed[VK_ESCAPE] || g_keyPressed[VK_RETURN] || g_keyPressed[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            if (g_renderDevice->m_active && g_renderDevice->BeginScene()) {
                video->Render(g_renderDevice);
                g_renderDevice->EndScene();
                g_renderDevice->Present();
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
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
}

// FUNCTION: RALLYTROPHY 0x4a3ca0
// Top-level game flow: front-end videos, loading screen, the game, then saves options.
void RunGameFlow(const char* commandLine)
{
    Game* game = new Game();
    if (g_netSession->IsLobbied()) {
        game->RunNetworkGame();
    } else {
        PlayJoWooDLogo();
        if (!g_quitRequested) {
            PlayBugbearLogo();
            if (!g_quitRequested) {
                PlayIntroVideo();
                if (!g_quitRequested) {
                    LoadingScreen* loading = new LoadingScreen(g_renderDevice, "data/menu/loading0.tga", 0, 1);
                    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
                    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
                    g_renderDevice->BeginScene();
                    g_renderDevice->EnableLights(0);
                    loading->Draw(g_renderDevice, 0);
                    g_renderDevice->EndScene();
                    g_renderDevice->Present();
                    if (loading) {
                        delete loading;
                    }
                    if (!g_quitRequested) {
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
    BinkVideo* video = new BinkVideo("data/video/jowood.bik", g_renderDevice, 1);
    int done = 0;
    int first = 1;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    while (PumpMessages(0) && !done) {
        if (first) {
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            first = 0;
        }
        if (g_leftButtonPressed || g_keyPressed[VK_ESCAPE] || g_keyPressed[VK_RETURN] || g_keyPressed[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            Timer::GetCycles();
            if (g_renderDevice->m_active && g_renderDevice->BeginScene()) {
                video->Render(g_renderDevice);
                g_renderDevice->EndScene();
                g_renderDevice->Present();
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
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
}

// FUNCTION: RALLYTROPHY 0x4a3fe0
// Plays the intro video (same loop as FUN_004a3b10).
void PlayIntroVideo(void)
{
    BinkVideo* video = new BinkVideo("data/video/intro.bik", g_renderDevice, 1);
    int done = 0;
    int first = 1;
    g_renderDevice->SetRenderState(RS_DEPTH_WRITE, 0);
    g_renderDevice->SetDepthFunc(DEPTH_ALWAYS);
    while (PumpMessages(0) && !done) {
        if (first) {
            g_keyboardInput->ClearKeys();
            g_leftButtonPressed = 0;
            g_rightButtonPressed = 0;
            first = 0;
        }
        if (g_leftButtonPressed || g_keyPressed[VK_ESCAPE] || g_keyPressed[VK_RETURN] || g_keyPressed[VK_SPACE]) {
            done = 1;
        }
        switch (video->Update()) {
        case -1:
            done = 1;
            break;
        case 1:
            if (g_renderDevice->m_active && g_renderDevice->BeginScene()) {
                video->Render(g_renderDevice);
                g_renderDevice->EndScene();
                g_renderDevice->Present();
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
    g_keyboardInput->ClearKeys();
    g_leftButtonPressed = 0;
    g_rightButtonPressed = 0;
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
        if (ValidateProductKey(g_typedProductKey)) {
            accepted = 1;
            break;
        }
        MessageBoxA(NULL, "Invalid CD Key", "ERROR", MB_ICONHAND | MB_SYSTEMMODAL);
    }
    StoreProductKey(accepted);
    return accepted;
}

// FUNCTION: RALLYTROPHY 0x4a42e0
// Stores the typed product key obfuscated in the registry blob; bit 0 of the
// first xor byte records whether the key was accepted.
void StoreProductKey(int keyAccepted)
{
    g_productKeyBlob[0] = rand() & 0xfe;
    g_productKeyBlob[5] = rand() & 0xfe;
    g_productKeyBlob[10] = rand() & 0xfe;
    g_productKeyBlob[15] = rand() & 0xfe;
    if (keyAccepted) {
        g_productKeyBlob[0] |= 1;
    }
    for (int i = 0; i < 4; i++) {
        g_productKeyBlob[1 + i] = (g_typedProductKey[i] - i * 7 - 0x6e) ^ g_productKeyBlob[0];
        g_productKeyBlob[6 + i] = (g_typedProductKey[5 + i] ^ g_productKeyBlob[5]) - i * 13 + 0x5f;
        g_productKeyBlob[11 + i] = (g_typedProductKey[10 + i] - i * 23 - 0x4c) ^ g_productKeyBlob[10];
        g_productKeyBlob[16 + i] = (g_typedProductKey[15 + i] ^ g_productKeyBlob[15]) - i * 54 + 0x16;
    }
}

// FUNCTION: RALLYTROPHY 0x4a43b0
// Product key dialog: edit control 0x3f9 holds the key.
BOOL CALLBACK ProductKeyDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_INITDIALOG) {
        SetDlgItemTextA(dialog, IDC_PRODUCT_KEY, g_typedProductKey);
        return TRUE;
    } else if (message == WM_COMMAND) {
        if (LOWORD(wParam) == IDOK) {
            GetDlgItemTextA(dialog, IDC_PRODUCT_KEY, g_typedProductKey, MAX_PATH);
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
    if (File::Exists(name)) {
        file.Open(name, 0x81);
        if (file.GetSize() == sizeof(Settings)) {
            file.Read(&g_settings, sizeof(Settings));
            if (g_settings.magic == SETTINGS_MAGIC) {
                valid = true;
            }
        }
    }
    if (!valid) {
        memset(&g_settings, 0, sizeof(Settings));
        g_settings.magic = SETTINGS_MAGIC;
        g_settings.width = 640;
        g_settings.height = 480;
        g_settings.bpp = 16;
        g_settings.tripleBuffered = 1;
        g_settings.textureQuality = 0;
        g_settings.textureFilter = 1;
        g_settings.mipFilter = 1;
        g_settings.antialias = 0;
        g_settings.refresh = 0;
        g_settings.speakers = 0;
        g_settings.removedCheckBox = 1;
        g_settings.unk7e = 0;
        g_settings.sampleRate = 1;
        g_settings.voices = 1;
        g_settingsMissing = 1;
        int lang = PRIMARYLANGID(GetUserDefaultLangID());
        g_settings.language = 0;
        for (int i = 1; i < GetLanguageCount(); i++) {
            if (GetLanguageId(i) == lang) {
                g_settings.language = i;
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
    g_settings.unk7e = flag != 0;
    File file(name, 0x82);
    file.Write(&g_settings, sizeof(g_settings));
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a4660
// Loads the progress file (current or previous version) into the option
// blocks, then re-checks the stored product key.
void LoadProgressFile(const char* name)
{
    File file;
    bool valid = false;
    if (File::Exists(name)) {
        file.Open(name, 0x81);
        if (file.GetSize() == sizeof(Progress)) {
            file.Read(&g_progress, sizeof(Progress));
            if (g_progress.magic == PROGRESS_MAGIC) {
                valid = true;
            }
        } else if (file.GetSize() == 0x1bc) {
            file.Read(&g_progress, 0x1bc);
            if (g_progress.magic == PROGRESS_MAGIC_OLD) {
                g_progress.assists.paceNotesEnabled = 1;
                g_progress.assists.speechEnabled = 1;
                valid = true;
            }
        }
    }
    if (!valid) {
        StoreProductKey(0);
        g_progressInvalid = 1;
    } else {
        g_options = g_progress.options;
        g_forceOptions = g_progress.force;
        g_detail = g_progress.detail;
        g_volumes = g_progress.volumes;
        memcpy(g_productKeyBlob, g_progress.key, sizeof(g_productKeyBlob));
        g_unlocks = g_progress.unlocks;
        g_assists = g_progress.assists;
        g_unlocks.availableCars[0] = 0x55;
        g_unlocks.availableCars[1] = 0x15155;
        g_unlocks.availableCars[2] = 0x155555;
        g_unlocks.availableCars[3] = 0x3fffff;
        if (!ValidateProductKey(GetProductKey())) {
            StoreProductKey(0);
        }
    }
    g_typedProductKey[MAX_PATH - 1] = 0;
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a4870
// Saves the option blocks and product key blob to the progress file.
void SaveProgressFile(const char* name)
{
    g_progress.magic = PROGRESS_MAGIC;
    g_progress.options = g_options;
    g_progress.force = g_forceOptions;
    g_progress.detail = g_detail;
    g_progress.volumes = g_volumes;
    memcpy(g_progress.key, g_productKeyBlob, sizeof(g_productKeyBlob));
    g_progress.unlocks = g_unlocks;
    g_progress.assists = g_assists;
    File file(name, 0x82);
    file.Write(&g_progress, sizeof(Progress));
    file.Close();
}

// FUNCTION: RALLYTROPHY 0x4a49b0
// Picks a detail level (0-4) from the renderer's capabilities and video memory.
void AutoDetectDetail(void)
{
    if (g_renderDevice) {
        DWORD memory;
        DWORD caps = *g_renderDevice->GetCaps();
        int a = 0;
        int b = 0;
        int level = 0;
        memory = g_renderDevice->m_memory;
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
        g_detail.viewDistance = g_viewDistanceByLevel[level];
        g_detail.track = g_trackDetailByLevel[level];
        g_detail.reflections = g_reflectionByLevel[level];
        g_detail.effects = g_effectDetailByLevel[level];
        g_detail.player = g_playerDetailByLevel[level];
        g_detail.opponents = g_opponentDetailByLevel[level];
    }
}

// 2026-12-14: FUN_004a7d30 moved to model_triangle_cache.cpp (it writes the x87 control-word globals 0x577bc0/0x577bc4 that only that
// TU's 0x4a7da0 reads, and the address lies inside its 0x4a65c0..0x4a94c0 range).
