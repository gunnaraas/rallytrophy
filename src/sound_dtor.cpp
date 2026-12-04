// T_56b0b0::~T_56b0b0 (0x498650): Miles Sound System wrapper destructor.
#define SOUND_DEVICELIST_TWIN // m_devices with an out-of-line _Destroy, see sound.h
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x498650
// History: the original calls _Destroy (0x403130) for all three vectors, ours inlined it away for m_devices
// (502 vs 524). Tried without gain: ~DeviceInfo, padding, wrapper structs, inline pragmas, member reordering.
// 2026-12-03 matched: m_devices is a DeviceList twin (sound.h) whose destructor keeps Destroy() out of line.
// original: T_56b0b0::~T_56b0b0
T_56b0b0::~T_56b0b0()
{
    Shutdown();
    DeleteCriticalSection(&m_lock);
}

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x4985b0
// SYMBOL: ??1?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@XZ
// std::deque<SpeechItem>::~deque (constructor unwind)
typedef void Generated_4985b0();

// FUNCTION: RALLYTROPHY 0x49ada0
// SYMBOL: ??_GNode@?$ObjectList@PAUSample@@@@QAEPAXI@Z
// ObjectList<Sample*>::Node scalar deleting destructor
typedef void Generated_49ada0();

// FUNCTION: RALLYTROPHY 0x49b000
// SYMBOL: ?pop_front@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAEXXZ
// std::deque<SpeechItem>::pop_front
typedef void Generated_49b000();
