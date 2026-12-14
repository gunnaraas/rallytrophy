# Attempt history: src/sound_dtor.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x498650 `T_56b0b0::~T_56b0b0()`

History: the original calls _Destroy (0x403130) for all three vectors, ours inlined it away for m_devices
(502 vs 524). Tried without gain: ~DeviceInfo, padding, wrapper structs, inline pragmas, member reordering.
2026-12-03 matched: m_devices is a DeviceList twin (sound.h) whose destructor keeps Destroy() out of line.
original: T_56b0b0::~T_56b0b0
2026-12-14: SOUND_DEVICELIST_TWIN removed; the destructor moved into src/sound.cpp. m_devices is now sound.h's DeviceList (derived from std::vector<DeviceInfo>, destructor body calls an empty inline Destroy): the nested inline keeps the base _Destroy an out-of-line call, 524 bytes exact, same layout as the plain vector. (Explicit _Destroy specialization declaration and ~DeviceInfo do not work; an out-of-line Destroy hook adds an EH state, 547.)
