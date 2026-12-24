// Game controller input and static init glue (0x4952e0-0x4982bf): DirectInput 8.
// 2026-12-18 (iteration 268): name lead: T_56b0b4 is the game-controller manager (ControllerInput, beside MouseInput): DirectInput 8
// action-mapped devices per player, force-feedback effects, buffered device data into the car controls, data/settings/input.ini,
// the "input:" log prefix. The class is declared in include/unk_495640.h / rallytrophy.h, so the rename waits for the header
// (sites listed in analysis/NOTES.md, iteration 268).
#include "unk_495640.h"
#include "rallytrophy.h"
#include "texture.h"
#include "dinput8.h"
#include "config_type.h"
#include <math.h>
#include <iostream.h>



std::vector<Vector3> g_unusedVector; // element type unknown: has an empty destructor; Vector3 reproduces the code [0x569e48]
AxisCalibration g_axisRanges[3];  // 0x569e30
AxisCalibration g_rotationAxisRanges[3];  // 0x569e18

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

InputAction g_inputActions[37] = {   // 0x4ffb68
    { 1, 0x01008a01 },
    { 2, 0x01039202 },
    { 3, 0x01041203 },
    { 8, 0x01004c04 },
    { 9, 0x01000c02 },
    { 10, 0x01000c01 },
    { 11, 0x01014a04 },
    { 13, 0x010004fd },
    { 12, 0x01001c03 },
    { 15, 0x01004408 },
    { 14, 0x010044fc },
    { 16, 0x01004407 },
    { 6, 0x810004cb },
    { 7, 0x810004cd },
    { 4, 0x810004c8 },
    { 5, 0x810004d0 },
    { 8, 0x81000439 },
    { 9, 0x8100042c },
    { 10, 0x8100041e },
    { 12, 0x8100042e },
    { 14, 0x81000401 },
    { 15, 0x8100041d },
    { 13, 0x81000413 },
    { 16, 0x81000432 },
    { 17, 0x81000431 },
    { 18, 0x81000422 },
    { 19, 0x81000402 },
    { 20, 0x81000403 },
    { 21, 0x81000404 },
    { 22, 0x81000405 },
    { 23, 0x81000406 },
    { 24, 0x81000407 },
    { 25, 0x81000408 },
    { 26, 0x81000409 },
    { 27, 0x8100040a },
    { 28, 0x8100040b },
    { 29, 0x8100040f },
};
ConfigKey g_inputKeys[14] = {   // 0x500130
    { "BufferSize", CONFIG_INT },
    { "ForceDigitalSteering", CONFIG_INT },
    { "AxisMinValue", CONFIG_INT },
    { "AxisMaxValue", CONFIG_INT },
    { "OverrideRanges", CONFIG_INT },
    { "AnalogXAxisRange", CONFIG_VECTOR2 },
    { "AnalogYAxisRange", CONFIG_VECTOR2 },
    { "AnalogZAxisRange", CONFIG_VECTOR2 },
    { "AnalogRXAxisRange", CONFIG_VECTOR2 },
    { "AnalogRYAxisRange", CONFIG_VECTOR2 },
    { "AnalogRZAxisRange", CONFIG_VECTOR2 },
    { "SteeringExponent", CONFIG_FLOAT },
    { "ThrottleExponent", CONFIG_FLOAT },
    { "BrakeExponent", CONFIG_FLOAT },
};
int g_inputBufferSize = 8;   // 0x5001a0
int g_axisMinValue = -1000;   // 0x5001a4
int g_axisMaxValue = 1000;   // 0x5001a8
DeviceInstance g_candidateInstances[32];  // 0x565510: instance data of the candidates
IDirectInputDevice8A* g_candidateDevices[32];  // 0x569d90: their devices
int g_deviceMapped;  // 0x569e10: a device was mapped for this player
bool g_inputIniLoaded;  // 0x569e58
bool g_configureUiInGame;  // 0x569e59: configure UI drawn by the game (windowed)
bool g_forceDigitalSteering;  // 0x569e5a: input.ini
bool g_overrideRanges;  // 0x569e5b: input.ini
IDirectInput8A* g_directInput;  // 0x569e5c
int g_candidateCount;  // 0x569e60: unmapped candidates seen by MapDevice
int g_deviceCount;  // 0x569e64: devices collected by CollectDevice
int g_enumeratedPlayer;  // 0x569e68: player being enumerated
char g_playerNameSuffix[4];  // 0x569e6c: appended after each player name, always empty
extern const GUID IID_IDirectInput8A;   // IID_IDirectInput8A [0x4e2920]
extern GUID g_applicationGuid;   // the game's action-map GUID [0x5012d0]
void TraceAxisGuid(const GUID* type);

// Calibration for one axis: DIPROP_RANGE unless OverrideRanges is set,
// otherwise the matching input.ini axis range. Evidence:
// ev_825188dc1a8a079e74990b56fb8aad7b0c8a9d2859529c45eb9182ca2c534d25.
static const char kGetAxisRangeError[] = "input: get objectinfo failed";
// FUNCTION: RALLYTROPHY 0x495410
// One if-chain over all six axis GUIDs setting an analog index i or a rotation index j (both -1 if none).
// An inline AxisIndex helper (-1 if none) fixes the layout; i is for X/Y/Z, j for RX/RY/RZ.
// History: analysis/history/unk_495640.md
bool GetAxisRange(IDirectInputDevice8A* device, DWORD object, float* min, float* scale, bool inverted)
{
    bool ok = false;
    if (!g_overrideRanges) {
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
            if (fabsf(*scale) < 1.0f) {
                *scale = 1.0f;
            } else {
                *scale = 1.0f / *scale;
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
            if (!memcmp(&info.type, &GUID_XAxis, sizeof(GUID))) {
                i = 0;
            } else if (!memcmp(&info.type, &GUID_YAxis, sizeof(GUID))) {
                i = 1;
            } else if (!memcmp(&info.type, &GUID_ZAxis, sizeof(GUID))) {
                i = 2;
            } else if (!memcmp(&info.type, &GUID_RxAxis, sizeof(GUID))) {
                j = 0;
            } else if (!memcmp(&info.type, &GUID_RyAxis, sizeof(GUID))) {
                j = 1;
            } else if (!memcmp(&info.type, &GUID_RzAxis, sizeof(GUID))) {
                j = 2;
            }
            if (i >= 0) {
                *min = g_axisRanges[i].min;
                *scale = g_axisRanges[i].scale;
            } else if (j >= 0) {
                *min = g_rotationAxisRanges[j].min;
                *scale = g_rotationAxisRanges[j].scale;
            } else {
                return false;
            }
        } else {
            DebugLogStub(kGetAxisRangeError);
        }
    }
    return ok;
}

// FUNCTION: RALLYTROPHY 0x495640
// Empty in the release build (a debug trace of an axis GUID).
void TraceAxisGuid(const GUID* type)
{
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
    if (!g_inputIniLoaded) {
        Config config;
        config.Define(g_inputKeys, 14);
        config.Load("data/settings/input.ini", true, false, 0);
        g_inputBufferSize = config.GetInt("BufferSize");
        if (g_inputBufferSize > 32) {
            g_inputBufferSize = 32;
        }
        g_forceDigitalSteering = config.GetInt("ForceDigitalSteering") != 0;
        g_overrideRanges = config.GetInt("OverrideRanges") != 0;
        g_axisMinValue = config.GetInt("AxisMinValue");
        g_axisMaxValue = config.GetInt("AxisMaxValue");
        ConfigVector2 range;
        range = config.GetVector2("AnalogXAxisRange");
        g_axisRanges[0].min = range.values[0];
        g_axisRanges[0].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogYAxisRange");
        g_axisRanges[1].min = range.values[0];
        g_axisRanges[1].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogZAxisRange");
        g_axisRanges[2].min = range.values[0];
        g_axisRanges[2].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRXAxisRange");
        g_rotationAxisRanges[0].min = range.values[0];
        g_rotationAxisRanges[0].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRYAxisRange");
        g_rotationAxisRanges[1].min = range.values[0];
        g_rotationAxisRanges[1].scale = range.values[1] - range.values[0];
        range = config.GetVector2("AnalogRZAxisRange");
        g_rotationAxisRanges[2].min = range.values[0];
        g_rotationAxisRanges[2].scale = range.values[1] - range.values[0];
        for (int i = 0; i < 3; i++) {
            if (fabsf(g_axisRanges[i].scale) <= 1.0f) {
                g_axisRanges[i].scale = 1.0f;
            }
            g_axisRanges[i].scale = 1.0f / g_axisRanges[i].scale;
            if (fabsf(g_rotationAxisRanges[i].scale) <= 1.0f) {
                g_rotationAxisRanges[i].scale = 1.0f;
            }
            g_rotationAxisRanges[i].scale = 1.0f / g_rotationAxisRanges[i].scale;
        }
        g_inputExponents.steering = config.GetFloat("SteeringExponent");
        g_inputExponents.throttle = config.GetFloat("ThrottleExponent");
        g_inputExponents.brake = config.GetFloat("BrakeExponent");
        g_inputIniLoaded = true;
    }
}

// FUNCTION: RALLYTROPHY 0x4959a0
ControllerInput::~ControllerInput()
{
    delete[] m_players;
    ReleaseDevices(1);
    if (g_directInput) {
        g_directInput->Release();
    }
    g_directInput = 0;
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
    names = "";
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
        names += g_playerNameSuffix;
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
    int result = DirectInput8Create(GetModuleHandleA(0), 0x800, IID_IDirectInput8A, (void**)&g_directInput, 0);
    if (result < 0) {
        return result;
    }
    memset(&m_actionFormat, 0, sizeof(m_actionFormat));
    m_actionFormat.actionMap = g_applicationGuid;
    m_actionFormat.size = sizeof(ActionFormat);
    m_actionFormat.actionSize = sizeof(InputAction);
    m_actionFormat.dataSize = 0x94;
    m_actionFormat.actionCount = 37;
    m_actionFormat.genre = 0x1000000;
    m_actionFormat.actions = g_inputActions;
    m_actionFormat.axisMin = g_axisMinValue;
    m_actionFormat.axisMax = g_axisMaxValue;
    m_actionFormat.bufferSize = g_inputBufferSize;
    *(DWORD*)m_actionFormat.actionMapName = *(const DWORD*)GetText(0x3e);
    g_deviceMapped = 0;
    for (i = 0; i < m_playerCount; i++) {
        g_enumeratedPlayer = i;
        m_retry = 0;
        result = g_directInput->EnumDevicesBySemantics(m_cursor, &m_actionFormat, MapDevice, this, 0x1010);
        if (result < 0) {
            return result;
        }
        if (m_retry == 1) {
            ReleaseDevices(0);
            result = g_directInput->EnumDevicesBySemantics(m_cursor, &m_actionFormat, MapDevice, this, 0x1000);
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
    g_inputActions[0].name = GetText(0xa3);
    g_inputActions[1].name = GetText(0xa4);
    g_inputActions[2].name = GetText(0xa5);
    g_inputActions[3].name = GetText(0xa6);
    g_inputActions[4].name = GetText(0xa7);
    g_inputActions[5].name = GetText(0xa8);
    g_inputActions[6].name = GetText(0xa9);
    g_inputActions[7].name = GetText(0xad);
    g_inputActions[8].name = GetText(0xac);
    g_inputActions[9].name = GetText(0xaf);
    g_inputActions[10].name = GetText(0xae);
    g_inputActions[11].name = GetText(0xb0);
    g_inputActions[12].name = GetText(0xaa);
    g_inputActions[13].name = GetText(0xab);
    g_inputActions[14].name = GetText(0xa4);
    g_inputActions[15].name = GetText(0xa5);
    g_inputActions[16].name = GetText(0xa6);
    g_inputActions[17].name = GetText(0xa7);
    g_inputActions[18].name = GetText(0xa8);
    g_inputActions[19].name = GetText(0xac);
    g_inputActions[20].name = GetText(0xae);
    g_inputActions[20].flags = 0x10;
    g_inputActions[21].name = GetText(0xaf);
    g_inputActions[22].name = GetText(0xad);
    g_inputActions[23].name = GetText(0xb0);
    g_inputActions[24].name = GetText(0x168);
    g_inputActions[25].name = GetText(0x169);
    for (int i = 26; i < 37; i++) {
        g_inputActions[i].name = " ";
        g_inputActions[i].flags = 0x10;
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
        if (device->SetCooperativeLevel(g_gameWindow, level) < 0) {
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
        self->AddDevice(instance, device, g_enumeratedPlayer);
        g_deviceMapped = 1;
    } else if (flags & 0x21) {
        g_candidateDevices[g_candidateCount] = device;
        g_candidateInstances[g_candidateCount++] = *instance;
        device->AddRef();
    }
    if (remaining == 0) {
        int i;
        if (g_deviceMapped != 1) {
            for (i = 0; i < g_candidateCount; i++) {
                if (g_candidateDevices[i]) {
                    DWORD level;
                    DWORD type = g_candidateInstances[i].devType;
                    if ((char)type == 0x13 || (char)type == 0x12) {
                        level = 6;
                    } else {
                        level = 5;
                    }
                    if (g_candidateDevices[i]->SetCooperativeLevel(g_gameWindow, level) >= 0) {
                        if (!self->m_retry) {
                            g_candidateDevices[i]->BuildActionMap(format, self->m_cursor, 0);
                        } else {
                            g_candidateDevices[i]->BuildActionMap(format, self->m_cursor, 4);
                        }
                        if (g_candidateDevices[i]->SetActionMap(format, self->m_cursor, 0) >= 0) {
                            self->AddDevice(&g_candidateInstances[i], g_candidateDevices[i], g_enumeratedPlayer);
                            break;
                        }
                    }
                }
            }
            g_deviceMapped = 1;
            for (i = 0; i < g_candidateCount; i++) {
                if (g_candidateDevices[i]) {
                    g_candidateDevices[i]->Release();
                }
            }
            g_candidateCount = 0;
            return TRUE;
        }
        for (i = 0; i < g_candidateCount; i++) {
            if (g_candidateDevices[i]) {
                g_candidateDevices[i]->Release();
            }
        }
    }
    return TRUE;
}

// FUNCTION: RALLYTROPHY 0x496690
// EnumDevicesBySemantics callback: appends each device to the array passed as
// context (keeping a reference) and resets the count after the last one.
BOOL __stdcall CollectDevice(const DeviceInstance* instance, IDirectInputDevice8A* device, DWORD flags,
                             DWORD remaining, void* context)
{
    ((IDirectInputDevice8A**)context)[g_deviceCount++] = device;
    device->AddRef();
    if (remaining == 0) {
        g_deviceCount = 0;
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
    g_directInput->EnumDevicesBySemantics(0, &m_actionFormat, CollectDevice, devices, 0);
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
            if (devices[i]->SetCooperativeLevel(g_gameWindow, level) < 0) {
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
static BOOL __stdcall AddEffectType(const EffectInfo* info, void* context);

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
            if (property.data == 1 && g_forceOptions.enabled) {
                property.data = 0;
                device->SetProperty(MAKEDIPROP(9), &property);
            }
            device->Acquire();
            device->EnumEffects(AddEffectType, &entry, 0);
        }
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
        if (memcmp(&info->guid, &GUID_Friction, sizeof(GUID)) == 0) {
            *types |= 4;
            return TRUE;
        }
        if (memcmp(&info->guid, &GUID_Spring, sizeof(GUID)) == 0) {
            *types |= 8;
            return TRUE;
        }
        break;
    case 3:
        if (memcmp(&info->guid, &GUID_Triangle, sizeof(GUID)) == 0) {
            *types |= 2;
        }
        if (memcmp(&info->guid, &GUID_Sine, sizeof(GUID)) == 0) {
            *types |= 0x20;
        }
        if (memcmp(&info->guid, &GUID_Square, sizeof(GUID)) == 0) {
            *types |= 0x40;
        }
        if (memcmp(&info->guid, &GUID_SawtoothUp, sizeof(GUID)) == 0) {
            *types |= 0x80;
        }
        if (memcmp(&info->guid, &GUID_SawtoothDown, sizeof(GUID)) == 0) {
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

// Reads the buffered input of `player`'s devices into the car controls. Returns 1 if a device had to be
// reacquired. Action ids (InputAction::appData) 1-18 select the control to update.
// FUNCTION: RALLYTROPHY 0x496b30
// 2026-12-22 (iteration 302): exact. The steering / pedal rescale reads the literal 1.0f, not an extern (`DAT_004e1348`, the pooled
// 1.0f at 0x4e1348). The constant's kind changes the register webs of the loop, and c2 emits the reloads of a loop edge in ascending
// web number (0x10724689), which was the leftover this / player*20 reload order. See NOTES, iteration 302.
// History: analysis/history/unk_495640.md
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
        DWORD count = g_inputBufferSize;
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
                        *min = g_axisRanges[0].min;
                        *scale = g_axisRanges[0].scale;
                    }
                    input->calibrated |= 4;
                }
                float x = (float)value;
                x = (x - input->ranges[2].min) * input->ranges[2].scale;
                x = x + x - 1.0f;
                if (g_forceDigitalSteering) {
                    DigitalSteering(x, controls);
                } else {
                    float steering = powf(fabsf(x), g_inputExponents.steering);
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
                        *min = g_axisRanges[2].min;
                        *scale = g_axisRanges[2].scale;
                    }
                    input->calibrated |= 1;
                }
                controls->SetThrottle(powf(fabsf((value - input->ranges[0].min) * input->ranges[0].scale), g_inputExponents.throttle));
                continue;
            }
            case 3: {
                if (!(input->calibrated & 2)) {
                    float* scale = &input->ranges[1].scale;
                    float* min = &input->ranges[1].min;
                    if (!GetAxisRange(device, od->offset, min, scale, true)) {
                        *min = g_axisRanges[1].min;
                        *scale = g_axisRanges[1].scale;
                    }
                    input->calibrated |= 2;
                }
                controls->SetBrake(powf(fabsf((value - input->ranges[1].min) * input->ranges[1].scale), g_inputExponents.brake));
                break;
            }
            case 11: {
                if (!(input->calibrated & 8)) {
                    float* scale = &input->ranges[3].scale;
                    float* min = &input->ranges[3].min;
                    if (!GetAxisRange(device, od->offset, min, scale, true)) {
                        *min = g_axisRanges[1].min;
                        *scale = g_axisRanges[1].scale;
                    }
                    input->calibrated |= 8;
                }
                float x = (float)value;
                x = (x - input->ranges[3].min) * input->ranges[3].scale;
                x = x + x - 1.0f;
                if (*(unsigned*)&x & 0x80000000) {
                    controls->SetThrottle(0.0f);
                    controls->SetBrake(powf(fabsf(x), g_inputExponents.brake));
                } else {
                    controls->SetBrake(0.0f);
                    controls->SetThrottle(powf(fabsf(x), g_inputExponents.throttle));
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
                    controls->RequestPause();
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
                    controls->ToggleNameTags();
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
    if (g_forceOptions.enabled) {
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
        if (device->CreateEffect(GUID_ConstantForce, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_Triangle, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_Friction, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_Spring, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_Sine, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_Square, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_SawtoothUp, &params, &effect, 0) < 0) {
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
        if (device->CreateEffect(GUID_SawtoothDown, &params, &effect, 0) < 0) {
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


// 2026-12-24 (iteration 341): RenderDeviceSlots, ImageLoader and ConfigImage were the RenderDevice, its VidDevice and the Texture. Previous lines: commit 14e29c31.

// FUNCTION: RALLYTROPHY 0x497d80
// Shows DirectInput's device configuration UI, then rebuilds the device
// and effect lists. The game draws a "config" image behind it when
// DAT_00569e59 is set; otherwise rendering is paused meanwhile.
void ControllerInput::ConfigureDevices()
{
    Texture* image = 0;
    void* target = 0;
    if (g_configureUiInGame) {
        Texture* bitmap = new Texture("config");
        VidDevice* textures = g_renderDevice->textures;
        image = textures->MakeSurface(bitmap, -3, 640, 480, 7);
        if (image) {
            target = textures->GetSurface(image);
        }
    } else {
        g_renderDevice->SetPaused(1);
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
    if (g_configureUiInGame) {
        g_directInput->ConfigureDevices(ConfigureCallback, &params, 1, this);
    } else {
        g_directInput->ConfigureDevices(0, &params, 1, 0);
    }
    if (image) {
        delete image;
    }
    EnumerateDevices();
    CreateEffects();
    if (!g_configureUiInGame) {
        g_renderDevice->SetPaused(0);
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
        g_renderDevice->DrawImage(m_configImage);
        g_renderDevice->Present();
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

// FUNCTION: RALLYTROPHY 0x497f80
// SYMBOL: ??1?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QAE@XZ
// std::vector<InputDevice>::~vector (called from the unwind funclets of ControllerInput's ctor / dtor)
typedef void Generated_497f80();

// FUNCTION: RALLYTROPHY 0x497fb0
// SYMBOL: ?size@?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QBEIXZ
// std::vector<InputDevice>::size (from Init's resize(0))
typedef void Generated_497fb0();

// FUNCTION: RALLYTROPHY 0x4982c0
// SYMBOL: ?erase@?$vector@UInputDevice@@V?$allocator@UInputDevice@@@std@@@std@@QAEPAUInputDevice@@PAU3@0@Z
// std::vector<InputDevice>::erase(first, last) (from Init's resize(0))
typedef void Generated_4982c0();

// The names and values of the DirectX 8 SDK (see the end of unk_4843e0.cpp).
const GUID GUID_Friction = {0x13541c2a, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2840
const GUID GUID_Spring = {0x13541c27, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2850
const GUID GUID_SawtoothDown = {0x13541c26, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2860
const GUID GUID_SawtoothUp = {0x13541c25, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2870
const GUID GUID_Triangle = {0x13541c24, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2880
const GUID GUID_Sine = {0x13541c23, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e2890
const GUID GUID_Square = {0x13541c22, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e28a0
const GUID GUID_ConstantForce = {0x13541c20, 0x8e33, 0x11d0, {0x9a, 0xd0, 0x00, 0xa0, 0xc9, 0xa0, 0x6e, 0x35}};  // 0x4e28b0
const GUID GUID_RzAxis = {0xa36d02e3, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e28c0
const GUID GUID_RyAxis = {0xa36d02f5, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e28d0
const GUID GUID_RxAxis = {0xa36d02f4, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e28e0
const GUID GUID_ZAxis = {0xa36d02e2, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e28f0
const GUID GUID_YAxis = {0xa36d02e1, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e2900
const GUID GUID_XAxis = {0xa36d02e0, 0xc9f3, 0x11cf, {0xbf, 0xc7, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};  // 0x4e2910
const GUID IID_IDirectInput8A = {0xbf798030, 0x483a, 0x4da2, {0xaa, 0x99, 0x5d, 0x64, 0xed, 0x36, 0x97, 0x00}};  // 0x4e2920
