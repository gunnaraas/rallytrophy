// Timer: millisecond times of the multimedia timer, and the processor cycle counter.
#include "rallytrophy.h"

// These four definitions must stay in this order for the match.
int Timer::s_refCount;  // 0x57bc80
UINT Timer::s_period;  // 0x57bc7c
BOOL Timer::s_hasPerfCounter;  // 0x57bc78
LARGE_INTEGER Timer::s_frequency;  // 0x57bc70

// FUNCTION: RALLYTROPHY 0x4b7520
Timer::Timer()
{
    if (s_refCount == 0) {
        TIMECAPS caps;
        UINT period = 1;
        if (timeGetDevCaps(&caps, sizeof(caps)) == TIMERR_NOERROR) {
            period = min(max(caps.wPeriodMin, 1), caps.wPeriodMax);
            timeBeginPeriod(period);
        }
        s_period = period;
        s_hasPerfCounter = QueryPerformanceFrequency(&s_frequency);
    }
    s_refCount++;
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4b75a0
Timer::~Timer()
{
    if (--s_refCount == 0) {
        timeEndPeriod(s_period);
    }
}

// FUNCTION: RALLYTROPHY 0x4b75c0
void Timer::Update()
{
    DWORD prev = m_time;
    m_time = timeGetTime() - m_start;
    m_delta = m_time - prev;
    m_deltaSec = m_delta * 0.001f;
}

// FUNCTION: RALLYTROPHY 0x4b7600
void Timer::Reset()
{
    m_time = 0;
    m_deltaSec = 0;
    m_delta = 0;
    m_start = timeGetTime();
}

// asm-kept: rdtsc has no VC6 C/C++ form (no __rdtsc intrinsic before VC7).
// FUNCTION: RALLYTROPHY 0x4b7620
__int64 Timer::GetCycles()
{
    __int64 cycles;
    __asm {
        xor eax, eax
        rdtsc
        mov dword ptr [cycles], eax
        mov dword ptr [cycles + 4], edx
        xor edx, edx
    }
    return cycles;
}
