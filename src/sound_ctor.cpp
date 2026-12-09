// T_56b0b0::T_56b0b0 (0x4983a0): Miles Sound System wrapper constructor.
#include "rallytrophy.h"

// Element access of the listener matrix (row, column) and of a vector (0 = x, 1 = y, 2 = z).
static inline float& At(Matrix& m, int r, int c) { return m.m[r][c]; }
static inline float& At(Vector3& v, int i) { return (&v.x)[i]; }

// Rows 1-3 of the identity.
static inline void SetIdentityRows(Matrix& m)
{
    m.m[1][0] = m.m[1][2] = m.m[1][3] = 0.0f;
    m.m[2][0] = m.m[2][1] = m.m[2][3] = 0.0f;
    m.m[3][0] = m.m[3][1] = m.m[3][2] = 0.0f;
    m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
}

// FUNCTION: RALLYTROPHY 0x4983a0
// Why it matches: the accessor stores fence `mov ecx,esi` after position.x, and the accessor/helper expansions spend
// the inline budget that makes VC6 call the deque's const_iterator() (0x49b540) out of line, as the original does.
// History: analysis/history/sound_ctor.md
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
    // fakematch: row 0 and the position go through the At() accessors, rows 1-3 through a plain-store helper. A store
    // to an inline accessor's result is a point `mov ecx,esi` (Startup's this) is not hoisted above, and the
    // accessors plus the helper spend the inline budget that keeps one deque iterator ctor out of line.
    At(m_listener, 0, 1) = At(m_listener, 0, 2) = At(m_listener, 0, 3) = 0.0f;
    At(m_listener, 0, 0) = 1.0f;
    At(m_position, 0) = At(m_position, 1) = At(m_position, 2) = 0.0f;
    SetIdentityRows(m_listener);
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    Startup();
    InitializeCriticalSection(&m_lock);
    m_volume = 0x7f;
    m_volumeDirty = 1;
}
