# Attempt history: src/sound_dtor.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x498650 `T_56b0b0::~T_56b0b0()`

History: the original calls _Destroy (0x403130) for all three vectors, ours inlined it away for m_devices
(502 vs 524). Tried without gain: ~DeviceInfo, padding, wrapper structs, inline pragmas, member reordering.
2026-12-03 matched: m_devices is a DeviceList twin (sound.h) whose destructor keeps Destroy() out of line.
original: T_56b0b0::~T_56b0b0
