// T_56b0b0::QueueSpeech (0x49a680): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// NONMATCHING: RALLYTROPHY 0x49a680
// Same logic and call sequence; the STL inlining differs: the original calls the out-of-line deque iterator ctor
// (0x49b540) in pop_front, inlines _Getmap and std::_Construct, which ours calls out of line.
// original: T_56b0b0::QueueSpeech
// Queues speech sample `index`. A lower priority than the queued speech is
// dropped; a higher one flushes the queue and stops the speech voice. *done
// is set once the sample starts (immediately when sound is disabled).
void T_56b0b0::QueueSpeech(int index, int priority, int* done)
{
    if (m_disabled) {
        if (done) {
            *done = 1;
        }
        return;
    }
    if (m_paused || m_voices.empty()) {
        return;
    }
    SpeechItem item;
    item.sample = m_speech[index];
    item.done = done;
    EnterCriticalSection(&m_lock);
    if (!m_speechQueue.empty() && priority < m_speechPriority) {
        LeaveCriticalSection(&m_lock);
        return;
    }
    if (priority > m_speechPriority) {
        while (!m_speechQueue.empty()) {
            m_speechQueue.pop_front();
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;
    }
    m_speechQueue.push_back(item);
    m_speechPriority = priority;
    PlayNextSpeech(0);
    LeaveCriticalSection(&m_lock);
}

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b380
// SYMBOL: ?_Buyback@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@IAEXXZ
// std::deque<SpeechItem>::_Buyback
typedef void Generated_49b380();

// FUNCTION: RALLYTROPHY 0x49b550
// SYMBOL: ??0const_iterator@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@PAUSpeechItem@@PAPAU3@@Z
// std::deque<SpeechItem>::const_iterator(ptr, map)
typedef void Generated_49b550();
