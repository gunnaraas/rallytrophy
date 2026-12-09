// T_56b0b0::QueueSpeech (0x49a680): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// fakematch: a one-use wrapper; its inline expansion spends VC6's inline budget so the deque iterator ctors 0x49b540
// and 0x49b550 stay out of line as in the original (every plain flush loop inlines them: 855-875 bytes).
static inline void PopFront(std::deque<SpeechItem>& q) { q.pop_front(); }

// FUNCTION: RALLYTROPHY 0x49a680
// Exact: m_speechPriority is volatile (include/sound.h), so its final store stays after push_back; the queued sample
// is a scalar local (the original keeps it in the dead `index` argument slot, no SpeechItem until push_back); the
// PopFront fakematch above keeps the two deque iterator ctors out of line.
// History: analysis/history/sound_queue_speech.md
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
    Sample* sample = m_speech[index];
    EnterCriticalSection(&m_lock);
    if (!m_speechQueue.empty() && priority < m_speechPriority) {
        LeaveCriticalSection(&m_lock);
        return;
    }
    if (priority > m_speechPriority) {
        for (; !m_speechQueue.empty(); PopFront(m_speechQueue)) {
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;
    }
    SpeechItem item;
    item.sample = sample;
    item.done = done;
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
