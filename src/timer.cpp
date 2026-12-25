// Timer, string conversion and registry helpers (0x4b7390-0x4b777f).
// Formerly src/unk_4b7390.cpp.
#include "rallytrophy.h"

// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
int Timer::s_refCount;  // 0x57bc80
UINT Timer::s_period;  // 0x57bc7c
BOOL Timer::s_hasPerfCounter;  // 0x57bc78
LARGE_INTEGER Timer::s_frequency;  // 0x57bc70

// 2026-12-14: ClearKeys 0x4b7390 and FUN_004b73b0 moved to input.cpp (the key-state TU: the deque COMDATs 0x4b73c0..0x4b7490 and the
// hook 0x4b6f90 use the same state); the rest of this file (Timer, strings, registry from 0x4b7520) is another TU.

// 0x4b73c0-0x4b751f: std::deque instances emitted in input_deque.cpp.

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

// 2026-12-14 (TU boundary map): the string/registry helpers from 0x4b7670 on moved to unk_4b7670.cpp; the original has a ctype<wchar_t>::id
// initialiser pair at 0x4b7640/0x4b7660 between Timer::GetCycles 0x4b7620 and 0x4b7670, so they are two TUs.
