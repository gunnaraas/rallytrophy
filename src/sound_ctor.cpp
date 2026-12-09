// T_56b0b0::T_56b0b0 (0x4983a0): Miles Sound System wrapper constructor.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x4983a0
// Same instruction stream except the deque's first iterator: the original calls the out-of-line
// const_iterator() (0x49b540) while we inline it, so the zero register (ebx vs edx) and EH state 0xa differ.
// 2026-12-03 tried without gain: #pragma inline_depth 1-4 (502/521 bytes), earlier pop_front/const_iterator uses in the TU,
// auto_inline(off) dummy, extra inline load (no size-budget effect).
// 2026-12-06 (rung 10, Sonnet): 521/515 -> 515/515, 406 -> 27 differing. The out-of-line const_iterator() call is an
// inline-budget effect: 10 or more discarded inlinable calls anywhere in the ctor (position does not matter, 9 do not
// work) make VC6 inline one fewer deque iterator ctor, as the original does. Zeroing m_speech with a plain loop
// (rep stos with edi set up first) got 39 -> 27 with that steer, but 406 -> 409 without it, so memset stays. Left: rep stos should follow the EH state store (0xb) and `mov ecx,esi`
// for Startup() should come 5 stores later. Not exact, so the ten discarded `m_voices.size();` calls were NOT merged (AGENTS.md: no steering in inexact functions); without them 521/515.
// 2026-12-08 (rung 2, Sonnet): 8 more compiles, no gain (521/515, insdiff --norm 143): member-init lists (plain and with allocators), empty Vector3()/Matrix() ctors, inline Vector3::Zero()/Set chains (stores-only helpers spend no budget), SOUND_DEVICELIST_TWIN (515 bytes but drops the allocator byte store at [esi], so wrong). ehmap: original states 1-4 are Matrix/Matrix/Vector3/Vector3 dtors (shared 0x402c90), only states 0, 0xa, 0xb are stored. Original ebx zero register is forced by the iterator ctor call clobbering edx.
// original: T_56b0b0::T_56b0b0
T_56b0b0::T_56b0b0()
{
    m_provider = 0;
    m_driver = 0;
    m_paused = false;
    m_disabled = true;
    m_stream = 0;
    m_streamVolume = 100;
    memset(m_speech, 0, sizeof(m_speech));
    m_speechPriority = -1;
    m_listener.m[0][1] = m_listener.m[0][2] = m_listener.m[0][3] = 0.0f;
    m_listener.m[0][0] = 1.0f;
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_listener.m[1][0] = m_listener.m[1][2] = m_listener.m[1][3] = 0.0f;
    m_listener.m[2][0] = m_listener.m[2][1] = m_listener.m[2][3] = 0.0f;
    m_listener.m[3][0] = m_listener.m[3][1] = m_listener.m[3][2] = 0.0f;
    m_listener.m[1][1] = m_listener.m[2][2] = m_listener.m[3][3] = 1.0f;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    Startup();
    InitializeCriticalSection(&m_lock);
    m_volume = 0x7f;
    m_volumeDirty = 1;
}
