# Attempt history: src/unk_491fb0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x492e40 `int RaceSession::RunAttract(RaceMode* mode)`

Was: NONMATCHING; 2034 vs 2050 bytes; same instruction stream and calls, ~290 bytes differ in register choice and in the
stack slot of `done` (the original reuses the dead `mode` argument slot); `pad`/`block` mimic the frame.
Tried 2026-10-30 night: volatile zero stores of rect.v[1..3] (62->46 insns; original keeps 4 immediate stores + reload of v0); itoa arg locals, unk2c cache, 8 more rect variants worse; still differs in register picks (eax/ecx/edx), rect copy and EH-state store placement.
Tried 2026-10-31 re-pass: `Car* car = player->car; m_car = car;` fixes the Slot10 vtable-load placement (46->43); volatile zero stores of all four rect.v (->38); 14 more variants (volatile m_car/localPlayer/active/unk2c/unk28, rect store orders, pointer-based volatile stores) no better; still differs: original rect stores are 4 immediates (ours use ebx zero), EH-state byte store placement after rect copy, `text = title` inline copy register order (eax/edx), _itoa arg eax/ecx pick.
Loop 4 (38 insns, 2036 vs 2050 unchanged): no-volatile rect forms (ctor 1s + zero stores, int z, pointer stores) all 59 insns and xor-reg zeros; text.assign forms, delete-m_unk0c local copies, u=unk2c local, reorder.py: no gain.
Rung 10 2026-12-05: exact (264 -> 0 differing bytes). The "rect" is the renderer's Clear(colour) slot 0x58 argument:
four floats (ShadowColor in unk_46fdf0.h), so the zero stores are float immediates the int copy reloads; no volatile.
Then named locals `stageNumber = mode->unk2c` and `font = DAT_0056b0c8->text` (register picks) and
std::char_traits<char>::copy in CameraName::Assign (xstring's _Tr::copy: the destination goes through a parameter).
Variant of Run for the alternative Game entry (0x434300): loads the stage, plays the first local player.
