// T_56b0b0::~T_56b0b0 (0x498650): Miles Sound System wrapper destructor.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x498650
// Identical instruction stream; only the callee-saved register assignment differs (this is ebx and the zero
// constant edi in our build, the reverse in the original).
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
