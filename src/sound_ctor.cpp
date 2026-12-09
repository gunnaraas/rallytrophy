// T_56b0b0::T_56b0b0 (0x4983a0): Miles Sound System wrapper constructor.
#include "rallytrophy.h"

// Element access of the listener matrix (row, column).
static inline float& At(Matrix& m, int r, int c) { return m.m[r][c]; }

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
// 2026-12-09 (rung 3, Sonnet): 521/515, 406 differing, insdiff --norm 143 -> 515/515, 100 differing, 10 lines, no steering:
// the matrix is written through Matrix::operator()(row, col) (new inline accessor in sound.h). Each accessor call is a
// real inline expansion that folds to a store, so it spends the inline budget the ten discarded size() calls faked and
// VC6 now calls the out-of-line const_iterator() like the original (store-only helpers and empty ctors did not count).
// Left: the original sets up lea edi/mov ecx/xor eax early and stores EH state 0xb right before rep stos, and its
// `mov ecx,esi` for Startup() comes ~13 stores earlier. ~800 compiles: memset/loop forms, memset and priority at every
// position (with adjacent swaps), reorder.py, random store shuffles (one reached 84 bytes only by an unnatural order),
// init list for the six scalar stores (moves them before the deque: 320). Behaviour identical (same stores).
// Merge review 2026-12-09: the accessor is merged as a file-local `At(m, r, c)` (same 515/100/10): adding Matrix::operator() to include/sound.h breaks three exact functions in other files (LoadConfig 0x411600, SnowFall::SnowFall 0x474c50, FUN_004a2440: the same trio a ConfigVector copy ctor broke in iteration 103).
// 2026-12-09 (iteration 113, rung 7, ~15 compiles): volatile m_speechPriority (include/sound.h) puts its -1 store right
// after rep stos (100 -> 50 differing); zeroing m_speech with a plain loop is then better than memset (50 -> 38, insdiff
// 10 -> 2 lines). Left: `mov ecx,esi` for Startup() lands before the velocity stores, not before matrix row 1. It goes
// right before the first matrix row written WITHOUT At(): rows 1-3 + diagonal plain (the original's spot) drops the
// inline budget below ~8 At() calls (521 bytes); rows 3 + diagonal plain give 20 differing (mixed spellings, not kept).
// original: T_56b0b0::T_56b0b0
T_56b0b0::T_56b0b0()
{
    m_provider = 0;
    m_driver = 0;
    m_paused = false;
    m_disabled = true;
    m_stream = 0;
    m_streamVolume = 100;
    for (int i = 0; i < 0x44; i++) {
        m_speech[i] = 0;
    }
    m_speechPriority = -1;
    At(m_listener, 0, 1) = At(m_listener, 0, 2) = At(m_listener, 0, 3) = 0.0f;
    At(m_listener, 0, 0) = 1.0f;
    m_position.x = m_position.y = m_position.z = 0.0f;
    At(m_listener, 1, 0) = At(m_listener, 1, 2) = At(m_listener, 1, 3) = 0.0f;
    At(m_listener, 2, 0) = At(m_listener, 2, 1) = At(m_listener, 2, 3) = 0.0f;
    At(m_listener, 3, 0) = At(m_listener, 3, 1) = At(m_listener, 3, 2) = 0.0f;
    At(m_listener, 1, 1) = At(m_listener, 2, 2) = At(m_listener, 3, 3) = 1.0f;
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    Startup();
    InitializeCriticalSection(&m_lock);
    m_volume = 0x7f;
    m_volumeDirty = 1;
}
