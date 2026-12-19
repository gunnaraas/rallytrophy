// Game controller input and static init glue (0x4952e0-0x4982bf): DirectInput 8.
// 2026-12-18 (iteration 268): name lead: T_56b0b4 is the game-controller manager (ControllerInput, beside MouseInput): DirectInput 8
// action-mapped devices per player, force-feedback effects, buffered device data into the car controls, data/settings/input.ini,
// the "input:" log prefix. The class is declared in include/unk_495640.h / rallytrophy.h, so the rename waits for the header
// (sites listed in analysis/NOTES.md, iteration 268).
#include "unk_495640.h"
#include "rallytrophy.h"
#include "dinput8.h"
#include <math.h>
#include <iostream.h>

extern char DAT_005070b0[];


std::vector<Vector3> DAT_00569e48; // element type unknown: has an empty destructor; Vector3 reproduces the code
AxisCalibration DAT_00569e30[3];
AxisCalibration DAT_00569e18[3];

// Compiler-generated $E initialisers (construct, then atexit the destructor) of the three globals above.

// FUNCTION: RALLYTROPHY 0x4952e0
// SYMBOL: _$E29
void Anchor4952e0();

// FUNCTION: RALLYTROPHY 0x4952f0
// SYMBOL: _$E26
void Anchor4952f0();

// FUNCTION: RALLYTROPHY 0x495310
// SYMBOL: _$E28
void Anchor495310();

// FUNCTION: RALLYTROPHY 0x495320
// SYMBOL: _$E27
void Anchor495320();

// FUNCTION: RALLYTROPHY 0x495350
// SYMBOL: _$E34
void Anchor495350();

// FUNCTION: RALLYTROPHY 0x495360
// SYMBOL: _$E31
void Anchor495360();

// FUNCTION: RALLYTROPHY 0x495380
// SYMBOL: _$E33
void Anchor495380();

// FUNCTION: RALLYTROPHY 0x495390
// SYMBOL: _$E32
void Anchor495390();

// FUNCTION: RALLYTROPHY 0x4953b0
// SYMBOL: _$E39
void Anchor4953b0();

// FUNCTION: RALLYTROPHY 0x4953c0
// SYMBOL: _$E36
void Anchor4953c0();

// FUNCTION: RALLYTROPHY 0x4953e0
// SYMBOL: _$E38
void Anchor4953e0();

// FUNCTION: RALLYTROPHY 0x4953f0
// SYMBOL: _$E37
void Anchor4953f0();

extern ConfigKey DAT_00500130[]; // input.ini keys
extern int DAT_00569e64;          // devices collected by CollectDevice
extern int DAT_00569e60;          // unmapped candidates seen by MapDevice
extern IDirectInputDevice8A* DAT_00569d90[]; // their devices
extern DeviceInstance DAT_00565510[];        // and their instance data
extern int DAT_00569e68;          // player being enumerated
extern int DAT_00569e10;          // a device was mapped for this player
extern char DAT_00569e6c[];       // appended after each player name (empty)
extern const GUID DAT_004e2920;   // IID_IDirectInput8A
extern const GUID DAT_005012d0;   // the game's action-map GUID

// FUNCTION: RALLYTROPHY 0x495640
// Empty in the release build (a debug trace of an axis GUID).
void TraceAxisGuid(const GUID* type)
{
}

// Calibration for one axis: DIPROP_RANGE unless OverrideRanges is set,
// otherwise the matching input.ini axis range. Evidence:
// ev_825188dc1a8a079e74990b56fb8aad7b0c8a9d2859529c45eb9182ca2c534d25.
extern float DAT_004e1348;
static const char kGetAxisRangeError[] = "input: get objectinfo failed";
// FUNCTION: RALLYTROPHY 0x495410
// One if-chain over all six axis GUIDs setting an analog index i or a rotation index j (both -1 if none).
// An inline AxisIndex helper (-1 if none) fixes the layout; i is for X/Y/Z, j for RX/RY/RZ.
// History: analysis/history/unk_495640.md
bool GetAxisRange(IDirectInputDevice8A* device, DWORD object, float* min, float* scale, bool inverted)
{
    bool ok = false;
    if (!DAT_00569e5b) {
        PropertyRange range;
        range.min = 0;
        range.max = 0;
        range.size = sizeof(PropertyRange);
        range.headerSize = sizeof(PropertyRange) - 8;
        range.object = object;
        range.how = 1;
        if (device->GetProperty(MAKEDIPROP(4), &range) >= 0) {
            if (inverted) {
                *min = (float)range.max;
                *scale = (float)(range.min - range.max);
            } else {
                *min = (float)range.min;
                *scale = (float)(range.max - range.min);
            }
            if (fabsf(*scale) < DAT_004e1348) {
                *scale = 1.0f;
            } else {
                *scale = DAT_004e1348 / *scale;
            }
            ok = true;
        }
    }
    if (!ok) {
        ObjectInstance info;
        info.size = sizeof(ObjectInstance);
        if (device->GetObjectInfo(&info, object, 1) >= 0) {
            TraceAxisGuid(&info.type);
            int i = -1;
            int j = -1;
            if (!memcmp(&info.type, &DAT_004e2910, sizeof(GUID))) {
                i = 0;
            } else if (!memcmp(&info.type, &DAT_004e2900, sizeof(GUID))) {
                i = 1;
            } else if (!memcmp(&info.type, &DAT_004e28f0, sizeof(GUID))) {
                i = 2;
            } else if (!memcmp(&info.type, &DAT_004e28e0, sizeof(GUID))) {
                j = 0;
            } else if (!memcmp(&info.type, &DAT_004e28d0, sizeof(GUID))) {
                j = 1;
            } else if (!memcmp(&info.type, &DAT_004e28c0, sizeof(GUID))) {
                j = 2;
            }
            if (i >= 0) {
                *min = DAT_00569e30[i].min;
                *scale = DAT_00569e30[i].scale;
            } else if (j >= 0) {
                *min = DAT_00569e18[j].min;
                *scale = DAT_00569e18[j].scale;
            } else {
                return false;
            }
        } else {
            DebugLogStub(kGetAxisRangeError);
        }
    }
    return ok;
}

// FUNCTION: RALLYTROPHY 0x495650
// 2026-12-18 (iteration 269): T_56b0b4 is ControllerInput, the DirectInput 8 game-controller manager (NOTES iteration 268 near-miss section); every member definition and the two context casts renamed (previous text: commit 403cd46).
ControllerInput::ControllerInput(HWND window, int players)
{
    LoadSettings();
    Init(0, players);
    SetupActionNames();
}

// FUNCTION: RALLYTROPHY 0x4956d0
// Reads data/settings/input.ini once.
void ControllerInput::LoadSettings()
{
    if (!DAT_00569e58) {
        Config config;
        config.Define(DAT_00500130, 14);
        config.Load("data/settings/input.ini", true, false, 0);
        DAT_005001a0 = config.GetInt("BufferSize");
        if (DAT_005001a0 > 32) {
            DAT_005001a0 = 32;
        }
        DAT_00569e5a = config.GetInt("ForceDigitalSteering") != 0;
        DAT_00569e5b = config.GetInt("OverrideRanges") != 0;
        DAT_005001a4 = config.GetInt("AxisMinValue");
        DAT_005001a8 = config.GetInt("AxisMaxValue");
        ConfigVector2 range;
        range = config.GetVector2("AnalogXAxisRange");
        DAT_00569e30[0].min = range.values[0];
        DAT_00569e30[0].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogYAxisRange");
        DAT_00569e30[1].min = range.values[0];
        DAT_00569e30[1].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogZAxisRange");
        DAT_00569e30[2].min = range.values[0];
        DAT_00569e30[2].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRXAxisRange");
        DAT_00569e18[0].min = range.values[0];
        DAT_00569e18[0].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRYAxisRange");
        DAT_00569e18[1].min = range.values[0];
        DAT_00569e18[1].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRZAxisRange");
        DAT_00569e18[2].min = range.values[0];
        DAT_00569e18[2].scale = range.values[1] - range.values[0];
        for (int i = 0; i < 3; i++) {
            if (fabsf(DAT_00569e30[i].scale) <= 1.0f) {
                DAT_00569e30[i].scale = 1.0f;
            }
            DAT_00569e30[i].scale = 1.0f / DAT_00569e30[i].scale;
            if (fabsf(DAT_00569e18[i].scale) <= 1.0f) {
                DAT_00569e18[i].scale = 1.0f;
            }
            DAT_00569e18[i].scale = 1.0f / DAT_00569e18[i].scale;
        }
        DAT_00501488 = config.GetFloat("SteeringExponent");
        DAT_0050148c = config.GetFloat("ThrottleExponent");
        DAT_00501490 = config.GetFloat("BrakeExponent");
        DAT_00569e58 = true;
    }
}

// FUNCTION: RALLYTROPHY 0x4959a0
ControllerInput::~ControllerInput()
{
    delete[] m_players;
    ReleaseDevices(1);
    if (DAT_00569e5c) {
        DAT_00569e5c->Release();
    }
    DAT_00569e5c = 0;
    operator delete(m_names);
}

static BOOL __stdcall MapDevice(const DeviceInstance* instance, IDirectInputDevice8A* device, DWORD flags,
                                DWORD remaining, void* context);
static BOOL __stdcall ConfigureCallback(void* surface, void* context);

static inline int Bal(int a) { return a + 1; }

// FUNCTION: RALLYTROPHY 0x495a60
// Creates DirectInput, names the players ("<text 0x94> <n>"), fills the action format and maps each player's devices.
// Returns the HRESULT. `char number[32]` at function scope (after `names`) gives the frame 0x80 the original has.
// History: analysis/history/unk_495640.md
int ControllerInput::Init(int unused, int players)
{
    Bal(1);
    m_devices.resize(0);
    m_playerCount = players;
    if (players < 1) {
        m_playerCount = 1;
    } else if (players > 16) {
        m_playerCount = 16;
    }
    m_players = new PlayerDevices[m_playerCount];
    std::string names;
    names = DAT_005070b0;
    char number[32];
    int total = 0;
    int i;
    for (i = 0; i < m_playerCount;) {
        _itoa(++i, number, 10);
        const char* playerText = GetText(0x94);
        names += playerText;
        total += strlen(GetText(0x94));
        names += " ";
        names += number;
        names += DAT_00569e6c;
        total += 3;
    }
    std::string scratch;
    m_names = m_cursor = new char[total];
    memcpy(m_names, names.c_str(), total);
    for (i = 0; i < m_playerCount; i++) {
        scratch += m_cursor;
        m_players[i].name = m_cursor;
        m_cursor += strlen(m_cursor) + 1;
    }
    m_cursor = m_names;
    int result = DirectInput8Create(GetModuleHandleA(0), 0x800, DAT_004e2920, (void**)&DAT_00569e5c, 0);
    if (result < 0) {
        return result;
    }
    memset(&m_actionFormat, 0, sizeof(m_actionFormat));
    m_actionFormat.actionMap = DAT_005012d0;
    m_actionFormat.size = sizeof(ActionFormat);
    m_actionFormat.actionSize = sizeof(InputAction);
    m_actionFormat.dataSize = 0x94;
    m_actionFormat.actionCount = 37;
    m_actionFormat.genre = 0x1000000;
    m_actionFormat.actions = DAT_004ffb68;
    m_actionFormat.axisMin = DAT_005001a4;
    m_actionFormat.axisMax = DAT_005001a8;
    m_actionFormat.bufferSize = DAT_005001a0;
    *(DWORD*)m_actionFormat.actionMapName = *(const DWORD*)GetText(0x3e);
    DAT_00569e10 = 0;
    for (i = 0; i < m_playerCount; i++) {
        DAT_00569e68 = i;
        m_retry = 0;
        result = DAT_00569e5c->EnumDevicesBySemantics(m_cursor, &m_actionFormat, MapDevice, this, 0x1010);
        if (result < 0) {
            return result;
        }
        if (m_retry == 1) {
            ReleaseDevices(0);
            result = DAT_00569e5c->EnumDevicesBySemantics(m_cursor, &m_actionFormat, MapDevice, this, 0x1000);
            if (result < 0) {
                return result;
            }
        }
        m_cursor += strlen(m_cursor) + 1;
    }
    m_cursor = m_names;
    return 0;
}

// FUNCTION: RALLYTROPHY 0x496080
// Names the mapped actions from the text table; the unused tail entries get
// a blank name and flag 0x10.
void ControllerInput::SetupActionNames()
{
    DAT_004ffb68[0].name = GetText(0xa3);
    DAT_004ffb68[1].name = GetText(0xa4);
    DAT_004ffb68[2].name = GetText(0xa5);
    DAT_004ffb68[3].name = GetText(0xa6);
    DAT_004ffb68[4].name = GetText(0xa7);
    DAT_004ffb68[5].name = GetText(0xa8);
    DAT_004ffb68[6].name = GetText(0xa9);
    DAT_004ffb68[7].name = GetText(0xad);
    DAT_004ffb68[8].name = GetText(0xac);
    DAT_004ffb68[9].name = GetText(0xaf);
    DAT_004ffb68[10].name = GetText(0xae);
    DAT_004ffb68[11].name = GetText(0xb0);
    DAT_004ffb68[12].name = GetText(0xaa);
    DAT_004ffb68[13].name = GetText(0xab);
    DAT_004ffb68[14].name = GetText(0xa4);
    DAT_004ffb68[15].name = GetText(0xa5);
    DAT_004ffb68[16].name = GetText(0xa6);
    DAT_004ffb68[17].name = GetText(0xa7);
    DAT_004ffb68[18].name = GetText(0xa8);
    DAT_004ffb68[19].name = GetText(0xac);
    DAT_004ffb68[20].name = GetText(0xae);
    DAT_004ffb68[20].flags = 0x10;
    DAT_004ffb68[21].name = GetText(0xaf);
    DAT_004ffb68[22].name = GetText(0xad);
    DAT_004ffb68[23].name = GetText(0xb0);
    DAT_004ffb68[24].name = GetText(0x168);
    DAT_004ffb68[25].name = GetText(0x169);
    for (int i = 26; i < 37; i++) {
        DAT_004ffb68[i].name = " ";
        DAT_004ffb68[i].flags = 0x10;
    }
}

// FUNCTION: RALLYTROPHY 0x496240
// Records an enumerated device for `player`, keeping a reference and
// acquiring it.
void ControllerInput::AddDevice(const void* instance, IDirectInputDevice8A* device, int player)
{
    int index = m_devices.size();
    m_players[player].devices.push_back(index);
    InputDevice entry;
    entry.instance = instance;
    entry.device = device;
    device->AddRef();
    entry.device->Acquire();
    m_devices.push_back(entry);
}

// FUNCTION: RALLYTROPHY 0x496300
// Unacquires and releases every device (saving its action map if `unmap`),
// then empties the device and per-player lists.
void ControllerInput::ReleaseDevices(int unmap)
{
    ReleaseEffects();
    for (unsigned i = 0; i < m_devices.size(); i++) {
        InputDevice& entry = m_devices[i];
        IDirectInputDevice8A* device = entry.device;
        device->Unacquire();
        if (unmap) {
            device->SetActionMap(&m_actionFormat, 0, 1);
        }
        entry.device->Release();
        entry.device = 0;
    }
    for (int player = 0; player < m_playerCount; player++) {
        m_players[player].devices.resize(0);
    }
    m_devices.resize(0);
}

// FUNCTION: RALLYTROPHY 0x496460
// original: FUN_00496460
// EnumDevicesBySemantics callback for Init (context = the T_56b0b4). Devices
// already mapped to the user (flag 0x10) are set up at once; other usable
// ones are remembered, and if the user ends up with no device the first
// remembered one that accepts the action map is used instead.
static BOOL __stdcall MapDevice(const DeviceInstance* instance, IDirectInputDevice8A* device, DWORD flags,
                                DWORD remaining, void* context)
{
    ControllerInput* self = (ControllerInput*)context;
    ActionFormat* format = &self->m_actionFormat;
    if ((char)instance->devType == 0x19) {
        return TRUE;
    }
    if (flags & 0x10) {
        DWORD level;
        DWORD type = instance->devType;
        if ((char)type == 0x13 || (char)type == 0x12) {
            level = 6;
        } else {
            level = 5;
        }
        if (device->SetCooperativeLevel(DAT_0056b0cc, level) < 0) {
            return TRUE;
        }
        if (!self->m_retry) {
            device->BuildActionMap(format, self->m_cursor, 0);
        } else {
            device->BuildActionMap(format, self->m_cursor, 4);
        }
        if (device->SetActionMap(format, self->m_cursor, 0) < 0) {
            return TRUE;
        }
        self->AddDevice(instance, device, DAT_00569e68);
        DAT_00569e10 = 1;
    } else if (flags & 0x21) {
        DAT_00569d90[DAT_00569e60] = device;
        DAT_00565510[DAT_00569e60++] = *instance;
        device->AddRef();
    }
    if (remaining == 0) {
        int i;
        if (DAT_00569e10 != 1) {
            for (i = 0; i < DAT_00569e60; i++) {
                if (DAT_00569d90[i]) {
                    DWORD level;
                    DWORD type = DAT_00565510[i].devType;
                    if ((char)type == 0x13 || (char)type == 0x12) {
                        level = 6;
                    } else {
                        level = 5;
                    }
                    if (DAT_00569d90[i]->SetCooperativeLevel(DAT_0056b0cc, level) >= 0) {
                        if (!self->m_retry) {
                            DAT_00569d90[i]->BuildActionMap(format, self->m_cursor, 0);
                        } else {
                            DAT_00569d90[i]->BuildActionMap(format, self->m_cursor, 4);
                        }
                        if (DAT_00569d90[i]->SetActionMap(format, self->m_cursor, 0) >= 0) {
                            self->AddDevice(&DAT_00565510[i], DAT_00569d90[i], DAT_00569e68);
                            break;
                        }
                    }
                }
            }
            DAT_00569e10 = 1;
            for (i = 0; i < DAT_00569e60; i++) {
                if (DAT_00569d90[i]) {
                    DAT_00569d90[i]->Release();
                }
            }
            DAT_00569e60 = 0;
            return TRUE;
        }
        for (i = 0; i < DAT_00569e60; i++) {
            if (DAT_00569d90[i]) {
                DAT_00569d90[i]->Release();
            }
        }
    }
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x496690
// EnumDevicesBySemantics callback: appends each device to the array passed as
// context (keeping a reference) and resets the count after the last one.
static BOOL __stdcall CollectDevice(const DeviceInstance* instance, IDirectInputDevice8A* device, DWORD flags,
                                    DWORD remaining, void* context)
{
    ((IDirectInputDevice8A**)context)[DAT_00569e64++] = device;
    device->AddRef();
    if (remaining == 0) {
        DAT_00569e64 = 0;
    }
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x4966d0
// Rebuilds the device list: every device mapped to a DirectInput user name
// gets the action map and is assigned to the player with that name.
void ControllerInput::EnumerateDevices()
{
    ReleaseDevices(0);
    IDirectInputDevice8A* devices[32];
    memset(devices, 0, sizeof(devices));
    DAT_00569e5c->EnumDevicesBySemantics(0, &m_actionFormat, CollectDevice, devices, 0);
    PropertyString property;
    property.size = sizeof(PropertyString);
    property.headerSize = 0x10;
    property.object = 0;
    property.how = 0;
    int i;
    for (i = 0; devices[i]; i++) {
        char name[MAX_PATH];
        devices[i]->GetProperty(MAKEDIPROP(25), &property); // DIPROP_USERNAME
        WideCharToMultiByte(CP_ACP, 0, property.text, -1, name, MAX_PATH, 0, 0);
        if (strlen(name) != 0) {
            DeviceInstance instance;
            memset(&instance, 0, sizeof(instance));
            instance.size = sizeof(DeviceInstance);
            devices[i]->GetDeviceInfo(&instance);
            DWORD level;
            if ((char)instance.devType == 0x13 || (char)instance.devType == 0x12) {
                level = 6;
            } else {
                level = 5;
            }
            if (devices[i]->SetCooperativeLevel(DAT_0056b0cc, level) < 0) {
                cerr << "WARNING! Failed setting cooperativelevel" << endl;
            }
            devices[i]->BuildActionMap(&m_actionFormat, name, 0);
            devices[i]->SetActionMap(&m_actionFormat, name, 0);
            int player = 0;
            for (int j = 0; j < m_playerCount; j++) {
                if (strcmp(m_players[j].name, name) == 0) {
                    player = j;
                }
            }
            AddDevice(&instance, devices[i], player);
        }
    }
    for (i = 0; devices[i]; i++) {
        devices[i]->Release();
        devices[i] = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x496a20
// EnumEffects callback: records which effect types the device supports in
// the InputDevice passed as context (InputDevice::effectTypes).
static BOOL __stdcall AddEffectType(const EffectInfo* info, void* context)
{
    unsigned* types = (unsigned*)context;
    switch ((BYTE)info->type) {
    case 4:
        if (memcmp(&info->guid, &DAT_004e2840, sizeof(GUID)) == 0) {
            *types |= 4;
            return TRUE;
        }
        if (memcmp(&info->guid, &DAT_004e2850, sizeof(GUID)) == 0) {
            *types |= 8;
            return TRUE;
        }
        break;
    case 3:
        if (memcmp(&info->guid, &DAT_004e2880, sizeof(GUID)) == 0) {
            *types |= 2;
        }
        if (memcmp(&info->guid, &DAT_004e2890, sizeof(GUID)) == 0) {
            *types |= 0x20;
        }
        if (memcmp(&info->guid, &DAT_004e28a0, sizeof(GUID)) == 0) {
            *types |= 0x40;
        }
        if (memcmp(&info->guid, &DAT_004e2870, sizeof(GUID)) == 0) {
            *types |= 0x80;
        }
        if (memcmp(&info->guid, &DAT_004e2860, sizeof(GUID)) == 0) {
            *types |= 0x100;
            return TRUE;
        }
        break;
    case 1:
        *types |= 1;
        return TRUE;
    }
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x496910
// Finds force-feedback devices (turning autocentering off when force
// feedback is enabled) and collects the effect types each supports.
void ControllerInput::CreateEffects()
{
    ReleaseEffects();
    DeviceCaps caps;
    PropertyDword property;
    memset(&caps, 0, sizeof(caps));
    caps.size = sizeof(DeviceCaps);
    for (unsigned i = 0; i < m_devices.size(); i++) {
        IDirectInputDevice8A* device = m_devices[i].device;
        InputDevice& entry = m_devices[i];
        device->Unacquire();
        if (device->GetCapabilities(&caps) >= 0 && (caps.flags & 0x100)) {
            property.size = sizeof(PropertyDword);
            property.headerSize = 0x10;
            property.object = 0;
            property.how = 0;
            property.data = 0;
            device->GetProperty(MAKEDIPROP(9), &property); // DIPROP_AUTOCENTER
            if (property.data == 1 && DAT_00501408) {
                property.data = 0;
                device->SetProperty(MAKEDIPROP(9), &property);
            }
            device->Acquire();
            device->EnumEffects(AddEffectType, &entry, 0);
        }
    }
}

// Reads the buffered input of `player`'s devices into the car controls. Returns 1 if a device had to be
// reacquired. Action ids (InputAction::appData) 1-18 select the control to update.
// NONMATCHING: RALLYTROPHY 0x496b30
// Same control flow and case order as the original; still differs in register allocation (controls in ebx,
// i spilled), the tail merging of the pow/SetThrottle/SetBrake calls and 8 bytes of size.
// 2026-12-05 (math.h f-wrapper sweep): 577 -> 576 bytes (1120 vs 1128), 144 -> 138 insdiff lines: powf(stale, DAT_..) for all five `(float)pow` sites.
// 2026-12-06 (rung 10): 576 -> 180 differing bytes, size 1128 = original. Levers: guarded do-while (`j = 0; if (j < count) { od = data; do {..} while (++j, od++, j < count); }`)
// reproduces the loop entry/back-edge; `int pressed = od->data != 0;` declared BEFORE `int value = od->data;` (value lands in ecx, pressed built in eax);
// `float* scale` declared before `float* min` (original pushes the scale pointer first); case 11 uses powf(fabsf(stale), ..) without the extra store (+8 bytes).
// 2026-12-06 (rung 10, tail-merge): tried and reverted, no gain over 180. goto into case 11's arms (needs `float x;` split from its init; compiles, case 2/3 then fstp+reload instead of fst because a label empties the x87 stack: 3 fewer tail bytes wrong but 2 hunks of fst/fstp); arms/cases as `powf(stale = fabsf(..), C)` vs statement forms (36 combos, identical output); distinct locals per site; arm order swapped (then case 2 jumps forward but case 3 merges back: the FIRST arm is always the surviving anchor, the second arm always jumps back to the earlier case); cases/case 11 reordered in source (layout no longer matches, 356+ bytes); early-`break`/goto/split-if forms of case 11.
// Still differs: VC6 tail-merges the case 2 throttle pow/SetThrottle block into case 2 itself (case 11's else arm jumps back); the original keeps both pow tails in case 11 (cases 2, 3 jump forward).
// 2026-12-09 (rung 1): 180 -> 18 differing bytes (instruction stream identical). Lever: case 2 ends in `continue;` instead of `break;` (different jump target flips the tail-merge anchor so cases 2/3 both jump forward into case 11). Left: stale/value+x frame slots swapped (original stale=esp+0x10, value/x=esp+0x14); declaration moves of stale/x/value, scope moves, extra locals, refcount rewrites (about 70 compiles) did not move them.
// 2026-12-09 (slot pass, ~60 compiles): slots are {value,x1,x11} at esp+0x14 and {stale} at 0x10 in the original, swapped in ours. Declaration scope/position of stale, value, x (function, loop, device, switch level: 25 variants), folded x expressions, split/fused stale stores, int/long/float value, stale hoists in case 11: all byte-identical (18 bytes). Only a separate stale2 in case 11 flips the order (VC6 orders slot groups by total refs, stale group needs more refs than the value+x group) but costs an extra slot (20 bytes).
// 2026-12-09 (rung 3, ~60 compiles): no gain over 18. Per-case locals for the stale temp in cases 1/2/3 put them at esp+0x10 and the value/x group at 0x14 (the original's order, 20 bytes) but case 11's uninitialised reader then lands in reacquired's slot (0x20); `float a = stale0` form 12 bytes, still stale0 in the wrong slot (it needs the same rank as the three locals). Also no change: fewer stale refs (cases 2/3 powf(fabsf(..)) direct), pressed from value (+4 bytes), raw/x/y splits of x, steer local in case 1 (own slot), stale at loop/device scope with local copies in any subset of cases 1-3.
// 2026-12-09 (rung 6, 67 compiles): not a symbol-table reactor. 0..30 unused typedefs at file top, after the last include, and right before Poll (odd counts), plus 1-5 dummy functions before it, and Poll moved to the end of the file: all stay at 18 differing bytes. The file has no naked/asm function, so the naked-predecessor effect does not apply.
// 2026-12-13 (iteration 129, rung 3b, ~42 compiles): no gain over 18 (stale/value+x slots 0x14/0x10 swapped). stale as float[1]/struct (+4 frame, 48 bytes), volatile (+44 bytes), double, init 0, address-taken ptr, `float& stale` pun (23); self-assign/+=0/*1 ref inflaters (optimised out, 18); x at function scope, x+=x forms, long/LONG value, value-first (584), bool pressed (603), od->data direct (630), stale moved to for/device/after-data scope, reacquired order: all 18 or worse.
// 2026-12-13 (iteration 131, rung 3b, ~145 compiles): 18 -> 8 differing bytes (18 -> 2 insns), frame now exact. The original's case 11 arms read slot 0x10, which is case 11's own x (just stored and sign-tested), so they are powf(fabsf(x), ..), not an uninitialised read of the shared temp: with that, x11 and the case 11 fabs temps share 0x10 with case 1's steering value and value/x1 take 0x14 (no cross-iteration `stale` is left; cases 2/3 now pass fabsf(..) straight to powf, same bytes). Left: at both outer-loop back edges ours reloads edx=this before eax=player*20 (original: eax first). b0 (arms reading stale) had the right order; it flips with case 11's reads, not with stale's liveness (stale read after the loop, L1) or x11's count alone. No effect (all 8 bytes): stale/steering scope (fn/for/do/case), case 2/3 named vs direct, `x = fabsf(x)` or a named fabs local in the arms, x one name for cases 1/11 (12), local declaration order (info/count/data/j/od/i), Acquire `>= 0` form (identical), ++i, InputDevice&. Also measured: a never-assigned float read in the arms (the old 'bug' reading) is placed like an empty-range variable that joins the most recently created slot: with 2 refs it lands in reacquired's slot, 3 in count's, 4 in steering's (the original layout), 5 in value's; no code-neutral +2 exists (redundant `else if` tests, unreachable reads, copies are all dropped before counting).
// Merge review 2026-12-13: merged. This is a behaviour fix as well: case 11's two arms read case 11's own x (slot 0x10 holds
// it in the original; that code is byte-identical now), not an uninitialised `stale`, so the earlier "bug in the original" reading
// was ours. 18 -> 8 differing; the frame is exact; left: the this/player*20 reload order at both outer back edges.
// 2026-12-13 (iteration 132, rung 3b, ~300 compiles): no gain over 8. Confirmed x11 really is at 0x10 (the fstp/test [esp+0x14] sit after `push 0`). Byte-identical but no flip: this-> / self alias, int i, ++i / i += 1, swapped or negated loop test, pointer/begin()/(m_players + n)/[-1 + player] spellings of both m_players[player - 1] uses, begin()[k]/+k spellings of m_devices[..] (12 combos), entry orders of reacquired/i, `controls == 0`, the per-case scale/min pointer locals dropped (all 15 subsets), fabsf vs (float)fabs at all five sites (31 combos), x11 scope (fn/loop/device/do), DWORD/long/unsigned& puns and a one-use bits temp, 1-12 dead int locals before the loop or in case 11. Flips the order but changes code: one arm without x (x11 count 4 -> 3), an extra call in case 1 or 3, a loop-carried `stale` written in cases 1-3 and read by the arms (frame then swaps value/stale; with `stale = fabsf(stale)` in the arms the frame is right but the fabs/fst tails cross-jump and x11 moves to its own slot). Adding a `this` reference, a player*20 reference or another call in case 11 does not flip it, so it is not a this-vs-temp count tie.
// 2026-12-13 (iteration 138, rung 3b, ~55 compiles): no gain over 8 (reload order at both back edges unchanged). The two reloads restore the loop-head registers (eax=player, edx=this, ebp=i); no spelling reorders them. Byte-identical: one extra USED local anywhere (first-pointer alias, device alias, appData id, Controls* alias, offset/calibrated/count copies, int result, InputDevice&, this alias, player copy), loop forms (--i/++i, (int)i, helper-in-condition or index via __forceinline free functions with either argument order), `player;`/(void)player/this; no-ops at the top, reacquired declared late, i declared outside. Worse: cmp reversed (10), while/!= loops, hoisted PlayerDevices* or int base (code changes, 560-800), dropping device/value locals (600+).
// 2026-12-13 (iteration 139, rung 3b, ~32 compiles): no gain over 8. Scripted sweep of N = 1..16 INITIALISED unused `int padK = 0;` locals (lever s), at the function top and at the start of the outer loop body: every N stays 1128 bytes / 8 differing (back-edge reload order unchanged), so no period-8 reactor here.
// 2026-12-16 (iteration 249, ~14 compiles, no change kept, still 8 bytes): `int reacquired = 0;` above the null check, count/data declaration swap (both byte-identical); loop test spelled `size() > i` (10 bytes), `i != size()` (687), a for(;;) with the test as an inner `break` (8), an `index` local for the m_devices subscript (8), a `std::vector<int>& list` alias for both m_players[player - 1] uses (794, size 1124), `.at(i)` (1160), `(unsigned)` cast on size() (8), `player--` with m_players[player] (778). The reload order at the back edges (eax = hoisted player*20 temp first, then edx = this) did not move.
// 2026-12-17 (iteration 256, math-level sweep): fabsf back to (float)fabs at the five sites: no change.
// 2026-12-18 (iteration 268, ~6 compiles, levers of iterations 264-267): still 8 (back-edge reload order). `this->DigitalSteering`
// (a thiscall member: the original loads ecx from this's home before the call), `DAT_00569e5a != 0`, `SetThrottle(0)`, and
// `if (device->Acquire() >= 0) reacquired = 1; continue;`: all identical. Lever (a) does not fit: the frame is exact and `this`
// (0x2c) ranks above the player*20 temp (0x34) in both builds, yet the original reloads the temp first, so the back-edge order is
// not the slot rank order. (b) / (c) / (d) are already in place (case-11 x shares 0x10 with case 1's steering; per-case blocks).
int ControllerInput::Poll(Controls* controls, int player)
{
    if (!controls) {
        return 0;
    }
    int reacquired = 0;
    for (unsigned i = 0; i < m_players[player - 1].devices.size(); i++) {
        InputDevice* input = &m_devices[m_players[player - 1].devices[i]];
        IDirectInputDevice8A* device = input->device;
        if (device->Poll() < 0) {
            if (device->Acquire() < 0) {
                continue;
            }
            reacquired = 1;
            continue;
        }
        DeviceInstance info;
        info.size = sizeof(DeviceInstance);
        device->GetDeviceInfo(&info);
        DWORD count = DAT_005001a0;
        ObjectData data[32];
        if (device->GetDeviceData(sizeof(ObjectData), data, &count, 0) < 0) {
            continue;
        }
        unsigned j = 0;
        if (j < count) {
        ObjectData* od = data;
        do {
            int pressed = od->data != 0;
            int value = od->data;
            switch (od->appData) {
            case 1: {
                if (!(input->calibrated & 4)) {
                    float* scale = &input->ranges[2].scale;
                    float* min = &input->ranges[2].min;
                    if (!GetAxisRange(device, od->offset, min, scale, false)) {
                        *min = DAT_00569e30[0].min;
                        *scale = DAT_00569e30[0].scale;
                    }
                    input->calibrated |= 4;
                }
                float x = (float)value;
                x = (x - input->ranges[2].min) * input->ranges[2].scale;
                x = x + x - DAT_004e1348;
                if (DAT_00569e5a) {
                    DigitalSteering(x, controls);
                } else {
                    float steering = powf(fabsf(x), DAT_00501488);
                    if (*(unsigned*)&x & 0x80000000) {
                        steering = -steering;
                    }
                    controls->SetSteering(steering);
                }
                break;
            }
            case 2: {
                if (!(input->calibrated & 1)) {
                    float* scale = &input->ranges[0].scale;
                    float* min = &input->ranges[0].min;
                    if (!GetAxisRange(device, od->offset, min, scale, true)) {
                        *min = DAT_00569e30[2].min;
                        *scale = DAT_00569e30[2].scale;
                    }
                    input->calibrated |= 1;
                }
                controls->SetThrottle(powf(fabsf((value - input->ranges[0].min) * input->ranges[0].scale), DAT_0050148c));
                continue;
            }
            case 3: {
                if (!(input->calibrated & 2)) {
                    float* scale = &input->ranges[1].scale;
                    float* min = &input->ranges[1].min;
                    if (!GetAxisRange(device, od->offset, min, scale, true)) {
                        *min = DAT_00569e30[1].min;
                        *scale = DAT_00569e30[1].scale;
                    }
                    input->calibrated |= 2;
                }
                controls->SetBrake(powf(fabsf((value - input->ranges[1].min) * input->ranges[1].scale), DAT_00501490));
                break;
            }
            case 11: {
                if (!(input->calibrated & 8)) {
                    float* scale = &input->ranges[3].scale;
                    float* min = &input->ranges[3].min;
                    if (!GetAxisRange(device, od->offset, min, scale, true)) {
                        *min = DAT_00569e30[1].min;
                        *scale = DAT_00569e30[1].scale;
                    }
                    input->calibrated |= 8;
                }
                float x = (float)value;
                x = (x - input->ranges[3].min) * input->ranges[3].scale;
                x = x + x - DAT_004e1348;
                if (*(unsigned*)&x & 0x80000000) {
                    controls->SetThrottle(0.0f);
                    controls->SetBrake(powf(fabsf(x), DAT_00501490));
                } else {
                    controls->SetBrake(0.0f);
                    controls->SetThrottle(powf(fabsf(x), DAT_0050148c));
                }
                break;
            }
            case 6:
                controls->SetSteerLeft(pressed);
                break;
            case 7:
                controls->SetSteerRight(pressed);
                break;
            case 4:
                controls->SetThrottleDigital(pressed);
                break;
            case 5:
                controls->SetBrakeDigital(pressed);
                break;
            case 8:
                controls->SetHandbrake(pressed);
                break;
            case 15:
                controls->SetReverse(pressed);
                break;
            case 13:
                if (pressed) {
                    controls->RequestReset();
                }
                break;
            case 12:
                if (pressed) {
                    controls->RequestCameraChange();
                }
                break;
            case 14:
                if (pressed) {
                    controls->FUN_00458a50();
                }
                break;
            case 16:
                if (pressed) {
                    controls->ToggleMirror();
                }
                break;
            case 10:
                if (pressed) {
                    controls->StepFollowedPlayer(1);
                }
                break;
            case 9:
                if (pressed) {
                    controls->StepFollowedPlayer(-1);
                }
                break;
            case 17:
                if (pressed) {
                    controls->FUN_00458a90();
                }
                break;
            case 18:
                if (pressed) {
                    controls->ToggleGauges();
                }
                break;
            }
        } while (++j, od++, j < count);
        }
    }
    return reacquired;
}

// FUNCTION: RALLYTROPHY 0x496fc0
// Digital steering: left/right when past +-0.1.
void ControllerInput::DigitalSteering(float steering, Controls* controls)
{
    int left = 0;
    int right = 0;
    if (steering > 0.1f) {
        right = 1;
    } else if (steering < -0.1f) {
        left = 1;
    }
    controls->SetSteerRight(right);
    controls->SetSteerLeft(left);
}

// FUNCTION: RALLYTROPHY 0x497010
// Re-enumerates the devices and recreates force feedback when enabled.
void ControllerInput::Refresh()
{
    EnumerateDevices();
    if (DAT_00501408) {
        CreateEffects();
    }
    for (unsigned i = 0; i < m_devices.size(); i++) {
    }
}

// FUNCTION: RALLYTROPHY 0x497060
// Stops all effects, unacquires all devices and releases them.
void ControllerInput::Unacquire()
{
    unsigned i;
    for (i = 0; i < m_effects.size(); i++) {
        if (m_effects[i]) {
            m_effects[i]->Stop();
        }
    }
    for (i = 0; i < m_devices.size(); i++) {
        InputDevice& entry = m_devices[i];
        if (entry.device) {
            entry.device->Unacquire();
        }
    }
    ReleaseDevices(0);
}

// FUNCTION: RALLYTROPHY 0x4970f0
// Creates one force-feedback effect of `type` (a single bit) on this device,
// or returns 0 if the device doesn't support it or creation fails.
IDirectInputEffect* InputDevice::CreateEffect(int type, int start)
{
    if ((effectTypes & type) != type) {
        return 0;
    }
    DWORD axes = 0;
    LONG direction = 0;
    EffectParams params;
    params.size = sizeof(EffectParams);
    params.flags = 0x12;
    params.duration = INFINITE;
    params.samplePeriod = 0;
    params.gain = 10000;
    params.triggerButton = INFINITE;
    params.triggerRepeat = 0;
    params.axisCount = 1;
    params.axes = &axes;
    params.directions = &direction;
    params.envelope = 0;
    IDirectInputEffect* effect = 0;
    switch (type) {
    case 1: {
        LONG magnitude = 0;
        params.typeParamsSize = sizeof(magnitude);
        params.typeParams = &magnitude;
        if (device->CreateEffect(DAT_004e28b0, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 2: {
        PeriodicParams periodic;
        periodic.magnitude = 0;
        periodic.offset = 0;
        periodic.phase = 0;
        periodic.period = 0;
        params.typeParamsSize = sizeof(periodic);
        params.typeParams = &periodic;
        if (device->CreateEffect(DAT_004e2880, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 4: {
        ConditionParams condition;
        condition.negativeCoefficient = 0;
        condition.positiveCoefficient = 0;
        condition.deadBand = 0;
        condition.offset = 0;
        condition.negativeSaturation = 10000;
        condition.positiveSaturation = 10000;
        params.typeParamsSize = sizeof(condition);
        params.typeParams = &condition;
        if (device->CreateEffect(DAT_004e2840, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 8: {
        ConditionParams condition;
        condition.negativeCoefficient = 0;
        condition.positiveCoefficient = 0;
        condition.deadBand = 0;
        condition.offset = 0;
        condition.positiveSaturation = 10000;
        condition.negativeSaturation = 10000;
        params.typeParamsSize = sizeof(condition);
        params.typeParams = &condition;
        if (device->CreateEffect(DAT_004e2850, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 0x20: {
        PeriodicParams periodic;
        periodic.magnitude = 0;
        periodic.offset = 0;
        periodic.phase = 0;
        periodic.period = 0;
        params.typeParamsSize = sizeof(periodic);
        params.typeParams = &periodic;
        if (device->CreateEffect(DAT_004e2890, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 0x40: {
        PeriodicParams periodic;
        periodic.magnitude = 0;
        periodic.offset = 0;
        periodic.phase = 0;
        periodic.period = 0;
        params.typeParamsSize = sizeof(periodic);
        params.typeParams = &periodic;
        if (device->CreateEffect(DAT_004e28a0, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 0x80: {
        PeriodicParams periodic;
        periodic.magnitude = 0;
        periodic.offset = 0;
        periodic.phase = 0;
        periodic.period = 0;
        params.typeParamsSize = sizeof(periodic);
        params.typeParams = &periodic;
        if (device->CreateEffect(DAT_004e2870, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    case 0x100: {
        PeriodicParams periodic;
        periodic.magnitude = 0;
        periodic.offset = 0;
        periodic.phase = 0;
        periodic.period = 0;
        params.typeParamsSize = sizeof(periodic);
        params.typeParams = &periodic;
        if (device->CreateEffect(DAT_004e2860, &params, &effect, 0) < 0) {
            return 0;
        }
        break;
    }
    }
    return effect;
}

// FUNCTION: RALLYTROPHY 0x497420
void ControllerInput::ReleaseEffects()
{
    for (unsigned i = 0; i < m_effects.size(); i++) {
        if (m_effects[i]) {
            delete m_effects[i];
            m_effects[i] = 0;
        }
    }
    m_effects.resize(0);
}

// FUNCTION: RALLYTROPHY 0x497780
// Creates a force-feedback effect of `type` on one device or on all of them
// (0x400), starts it when `start` is 1 and keeps it in m_effects.
ForceEffect* ControllerInput::CreateEffect(unsigned device, int type, int start)
{
    ForceEffect* effect = new ForceEffect;
    effect->m_type = type;
    effect->m_effects.resize(0);
    if (device != 0x400) {
        if (device < m_devices.size()) {
            IDirectInputEffect* created = m_devices[device].CreateEffect(type, start);
            effect->m_effects.push_back(created);
        }
    } else {
        for (unsigned i = 0; i < m_devices.size(); i++) {
            IDirectInputEffect* created = m_devices[i].CreateEffect(type, start);
            if (created) {
                effect->m_effects.push_back(created);
            }
        }
    }
    if (start == 1) {
        for (unsigned i = 0; i < effect->m_effects.size(); i++) {
            effect->m_effects[i]->Start(INFINITE, 0);
        }
    }
    m_effects.push_back(effect);
    return effect;
}

// FUNCTION: RALLYTROPHY 0x497a50
void InputDevice::SetForceGain(int gain)
{
    PropertyDword property;
    property.object = 0;
    property.how = 0;
    property.data = gain;
    property.size = sizeof(PropertyDword);
    property.headerSize = 0x10;
    device->SetProperty(MAKEDIPROP(7), &property); // DIPROP_FFGAIN
}

// FUNCTION: RALLYTROPHY 0x497a90
void ControllerInput::SetForceGain(unsigned device, int gain)
{
    if (device != 0x400) {
        if (device < m_devices.size()) {
            m_devices[device].SetForceGain(gain);
        }
    } else {
        for (unsigned i = 0; i < m_devices.size(); i++) {
            m_devices[i].SetForceGain(gain);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x497b20
void ControllerInput::SetSaturation(int saturation)
{
    for (unsigned i = 0; i < m_devices.size(); i++) {
        PropertyDword property;
        property.size = sizeof(PropertyDword);
        property.headerSize = 0x10;
        property.object = 0;
        property.how = 0;
        property.data = saturation;
        m_devices[i].device->SetProperty(MAKEDIPROP(6), &property); // DIPROP_SATURATION
    }
}

// FUNCTION: RALLYTROPHY 0x497ba0
void ControllerInput::SetDeadZone(int deadZone)
{
    for (unsigned i = 0; i < m_devices.size(); i++) {
        PropertyDword property;
        property.size = sizeof(PropertyDword);
        property.headerSize = 0x10;
        property.object = 0;
        property.how = 0;
        property.data = deadZone;
        m_devices[i].device->SetProperty(MAKEDIPROP(5), &property); // DIPROP_DEADZONE
    }
}

// FUNCTION: RALLYTROPHY 0x497c20
ForceEffect::ForceEffect()
{
    m_effects.resize(0);
    m_type = 0;
}

// FUNCTION: RALLYTROPHY 0x497c60
ForceEffect::~ForceEffect()
{
    for (unsigned i = 0; i < m_effects.size(); i++) {
        m_effects[i]->Release();
    }
    m_effects.resize(0);
}

// FUNCTION: RALLYTROPHY 0x497d10
void ForceEffect::Stop()
{
    for (unsigned i = 0; i < m_effects.size(); i++) {
        m_effects[i]->Stop();
    }
}

// FUNCTION: RALLYTROPHY 0x497d40
void ForceEffect::Start()
{
    for (unsigned i = 0; i < m_effects.size(); i++) {
        m_effects[i]->Start(INFINITE, 0);
    }
}

// Updates the effect parameters on every device: a constant force (type 1), conditions (types 4, 8)
// or periodic effects (types 2, 0x20-0x100). Type 1 reads its magnitude from `a`; the condition types
// take coefficients, the periodic ones a magnitude and period.
// Old history:
// Was: NONMATCHING, 684 vs 700 bytes. Same switch and field values as the original (the condition cases leave the
// DIEFFECT beyond the type parameters uninitialised there too); the compiler orders the stores and the cached `a` differently (16 bytes shorter).
// 2026-12-06 (rung 10): exact. Case 1 copies `a` into a local magnitude (typeParams = &magnitude, not &a: the original
// stores it per iteration); effect memset before the periodic memset; the type-parameter stores are written in the
// order the original emits them (typeParams first, offset/deadBand/phase last) because VC6 keeps stores to a
// zeroed struct in source order relative to the argument loads.
// FUNCTION: RALLYTROPHY 0x4974c0
// History: analysis/history/unk_495640.md
void ForceEffect::SetParameters(int a, int b, int c)
{
    switch (m_type) {
    case 1: {
        for (unsigned i = 0; i < m_effects.size(); i++) {
            EffectParams effect;
            int magnitude;
            memset(&effect, 0, sizeof(effect));
            effect.typeParams = &magnitude;
            effect.typeParamsSize = sizeof(int);
            effect.flags = 0x12;
            effect.size = sizeof(EffectParams);
            magnitude = a;
            m_effects[i]->SetParameters(&effect, 0x100);
        }
        break;
    }
    case 4: {
        for (unsigned i = 0; i < m_effects.size(); i++) {
            ConditionParams condition;
            EffectParams effect;
            memset(&condition, 0, sizeof(condition));
            effect.typeParams = &condition;
            effect.typeParamsSize = sizeof(ConditionParams);
            effect.flags = 0x12;
            effect.size = sizeof(EffectParams);
            condition.positiveCoefficient = a;
            condition.negativeCoefficient = b;
            condition.positiveSaturation = 10000;
            condition.negativeSaturation = 10000;
            condition.offset = 0;
            condition.deadBand = 0;
            m_effects[i]->SetParameters(&effect, 0x100);
        }
        break;
    }
    case 8: {
        for (unsigned i = 0; i < m_effects.size(); i++) {
            ConditionParams condition;
            EffectParams effect;
            memset(&condition, 0, sizeof(condition));
            effect.typeParams = &condition;
            effect.typeParamsSize = sizeof(ConditionParams);
            effect.flags = 0x12;
            effect.size = sizeof(EffectParams);
            condition.positiveCoefficient = b;
            condition.negativeCoefficient = c;
            condition.positiveSaturation = 10000;
            condition.negativeSaturation = 10000;
            condition.offset = a;
            condition.deadBand = 0;
            m_effects[i]->SetParameters(&effect, 0x100);
        }
        break;
    }
    case 2:
    case 0x20:
    case 0x40:
    case 0x80:
    case 0x100: {
        for (unsigned i = 0; i < m_effects.size(); i++) {
            EffectParams effect;
            PeriodicParams periodic;
            memset(&effect, 0, sizeof(effect));
            memset(&periodic, 0, sizeof(periodic));
            effect.size = sizeof(EffectParams);
            effect.flags = 0x12;
            effect.typeParamsSize = sizeof(PeriodicParams);
            effect.typeParams = &periodic;
            periodic.magnitude = a;
            periodic.period = b;
            periodic.phase = 0;
            periodic.offset = 0;
            m_effects[i]->SetParameters(&effect, 0x100);
        }
        break;
    }
    }
}


// Render-device slots used by the configure UI (module-local view of the
// renderer plugin's interface; rallytrophy.h's RenderDevice declares these
// slots without parameters).
#define SLOTS(a, b) virtual void slot##a##_##b();
class ConfigImage {
public:
    virtual ~ConfigImage();
};
class Bitmap {
public:
    Bitmap(const char* name); // 0x4a7fd0
    char data[0x68];
};
class ImageLoader {
public:
    SLOTS(0, 0) SLOTS(0, 1) SLOTS(0, 2) SLOTS(0, 3) SLOTS(0, 4) SLOTS(0, 5) SLOTS(0, 6) SLOTS(0, 7)
    virtual ConfigImage* Load(Bitmap* bitmap, int format, int width, int height, int flags); // 0x20
    SLOTS(1, 9) SLOTS(1, 10) SLOTS(1, 11) SLOTS(1, 12) SLOTS(1, 13) SLOTS(1, 14) SLOTS(1, 15)
    virtual void* GetSurface(ConfigImage* image); // 0x40
};
class RenderDeviceSlots {
public:
    SLOTS(0, 0) SLOTS(0, 1) SLOTS(0, 2) SLOTS(0, 3) SLOTS(0, 4) SLOTS(0, 5) SLOTS(0, 6) SLOTS(0, 7)
    SLOTS(0, 8) SLOTS(0, 9) SLOTS(0, 10) SLOTS(0, 11) SLOTS(0, 12)
    virtual void Present(); // 0x34
    SLOTS(1, 14) SLOTS(1, 15) SLOTS(1, 16) SLOTS(1, 17) SLOTS(1, 18) SLOTS(1, 19)
    virtual void SetPaused(int paused); // 0x50
    SLOTS(2, 21) SLOTS(2, 22) SLOTS(2, 23) SLOTS(2, 24) SLOTS(2, 25) SLOTS(2, 26) SLOTS(2, 27) SLOTS(2, 28)
    SLOTS(2, 29) SLOTS(2, 30) SLOTS(2, 31) SLOTS(2, 32) SLOTS(2, 33) SLOTS(2, 34) SLOTS(2, 35) SLOTS(2, 36)
    SLOTS(2, 37) SLOTS(2, 38) SLOTS(2, 39) SLOTS(2, 40) SLOTS(2, 41) SLOTS(2, 42) SLOTS(2, 43) SLOTS(2, 44)
    SLOTS(2, 45) SLOTS(2, 46) SLOTS(2, 47) SLOTS(2, 48) SLOTS(2, 49) SLOTS(2, 50) SLOTS(2, 51) SLOTS(2, 52)
    SLOTS(2, 53) SLOTS(2, 54) SLOTS(2, 55) SLOTS(2, 56) SLOTS(2, 57) SLOTS(2, 58) SLOTS(2, 59) SLOTS(2, 60)
    SLOTS(2, 61) SLOTS(2, 62) SLOTS(2, 63) SLOTS(2, 64) SLOTS(2, 65) SLOTS(2, 66) SLOTS(2, 67) SLOTS(2, 68)
    SLOTS(2, 69)
    virtual void DrawImage(ConfigImage* image); // 0x118
    char unk04[0x20 - 0x04];
    ImageLoader* m_loader; // 0x20
};
#undef SLOTS
extern bool DAT_00569e59; // configure UI drawn by the game (windowed)

// FUNCTION: RALLYTROPHY 0x497d80
// Shows DirectInput's device configuration UI, then rebuilds the device
// and effect lists. The game draws a "config" image behind it when
// DAT_00569e59 is set; otherwise rendering is paused meanwhile.
void ControllerInput::ConfigureDevices()
{
    ConfigImage* image = 0;
    void* target = 0;
    if (DAT_00569e59) {
        Bitmap* bitmap = new Bitmap("config");
        ImageLoader* loader = ((RenderDeviceSlots*)DAT_0056b0ac)->m_loader;
        image = loader->Load(bitmap, -3, 640, 480, 7);
        if (image) {
            target = loader->GetSurface(image);
        }
    } else {
        ((RenderDeviceSlots*)DAT_0056b0ac)->SetPaused(1);
        PumpMessages(0);
    }
    m_configImage = image;
    ConfigureParams params;
    memset(&params, 0, sizeof(params));
    params.target = target;
    params.size = sizeof(ConfigureParams);
    params.userCount = m_playerCount;
    params.userNames = m_cursor;
    params.formatCount = 1;
    params.formats = &m_actionFormat;
    params.window = 0;
    for (unsigned i = 0; i < m_devices.size(); i++) {
        m_devices[i].device->Unacquire();
    }
    if (DAT_00569e59) {
        DAT_00569e5c->ConfigureDevices(ConfigureCallback, &params, 1, this);
    } else {
        DAT_00569e5c->ConfigureDevices(0, &params, 1, 0);
    }
    if (image) {
        delete image;
    }
    EnumerateDevices();
    CreateEffects();
    if (!DAT_00569e59) {
        ((RenderDeviceSlots*)DAT_0056b0ac)->SetPaused(0);
        PumpMessages(0);
    }
}

// FUNCTION: RALLYTROPHY 0x497f30
// ConfigureDevices callback: redraws the background image.
static BOOL __stdcall ConfigureCallback(void* surface, void* context)
{
    ((ControllerInput*)context)->DrawConfigImage();
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x497f50
void ControllerInput::DrawConfigImage()
{
    if (m_configImage) {
        ((RenderDeviceSlots*)DAT_0056b0ac)->DrawImage(m_configImage);
        ((RenderDeviceSlots*)DAT_0056b0ac)->Present();
    }
}

// Compiler-generated functions VC6 emits for this module (STL template
// instances). They match as compiled; each marker names the exact COFF
// symbol, and the typedef under it only gives match.py a definition line.

// FUNCTION: RALLYTROPHY 0x497fe0
// SYMBOL: ?insert@?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QAEXPAUInputDevice@@IABU3@@Z
// std::vector<InputDevice>::insert(it, n, x)
typedef void Generated_497fe0();

// FUNCTION: RALLYTROPHY 0x498300
// SYMBOL: ?copy@std@@YAPAHPAH00@Z
// std::copy<int*> (from vector<int>::resize in ReleaseDevices)
typedef void Generated_498300();

// FUNCTION: RALLYTROPHY 0x496fa0
// SYMBOL: ??6ostream@@QAEAAV0@P6AAAV0@AAV0@@Z@Z
// ostream::operator<<(manipulator) from iostream.h (EnumerateDevices' endl)
typedef void Generated_496fa0();

// FUNCTION: RALLYTROPHY 0x4970e0
// SYMBOL: ?flush@@YAAAVostream@@AAV1@@Z
// flush(ostream&) from iostream.h
typedef void Generated_4970e0();

// FUNCTION: RALLYTROPHY 0x497fb0
// SYMBOL: ?size@?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QBEIXZ
// std::vector<InputDevice>::size (from Init's resize(0))
typedef void Generated_497fb0();

// FUNCTION: RALLYTROPHY 0x4982c0
// SYMBOL: ?erase@?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QAEPAUInputDevice@@PAU3@0@Z
// std::vector<InputDevice>::erase(first, last) (from Init's resize(0))
typedef void Generated_4982c0();
