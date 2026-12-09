// T_56b0b0::QueueSpeech (0x49a680): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// NONMATCHING: RALLYTROPHY 0x49a680
// Same logic and call sequence; the STL inlining differs: the original calls the out-of-line deque iterator ctor
// (0x49b540) in pop_front, inlines _Getmap and std::_Construct, which ours calls out of line.
// 2026-12-04 (loop rung 3): item.done assigned right before push_back: 680 -> 613 differing. A file-local layout twin
// of the deque for pop_front (inline PopFront/Freefront, DequeIterator() 0x49b540 out of line) reached the original
// size, 887 bytes / 553 differing, but was used through a cast of m_speechQueue: not kept (type pun, not exact).
// Left: const_iterator(ptr, map) inlined (original calls 0x49b550), iterator copies through memory, ebx/edi roles.
// inline_depth 1-255 and auto_inline(off) around <deque> did not change the inlining.
// 2026-12-06 (rung 10, Sonnet): the 28 missing bytes are two out-of-line deque iterator calls (iterator() 0x49b540 at
// pop_front's size==0 arm, const_iterator(ptr,map) 0x49b550 in its node-advance arm); ours inlines both. The 1.00 build
// has no dropped debug logs here (v100log empty). Inline-budget probe as in the ctor, with discarded std::vector calls
// (m_voices.size()/empty(), also deque back(); deque size/front/begin/end and m_speech[] do not count): 3 discards
// anywhere make the FIRST site out of line like the original (859 -> 879), 4 gives 872, 5+ collapses to ~560, and
// placing them just before push_back gives 882-901; the second site (0x49b550) never moves, so no variant is exact
// and none was kept. Natural rewrites (size()>0, front(), begin() for empty()/[0]) change nothing.
// 2026-12-09 (rung 2, iter 103): a one-use file-local `static inline void L0(std::deque<SpeechItem>& q){ q.pop_front(); }`
// with the loop written `for (; !m_speechQueue.empty(); L0(m_speechQueue)) {}` (or a bool-returning L0 that ends in
// q.empty(), used in the while form) reaches 887 bytes, 68 differing, insdiff --norm 114 -> 6 lines: both out-of-line
// iterator ctors and the inlined _Getmap/_Construct now match. Plain while+helper gives 881/494, plain for gives 881/494:
// the helper only moves the inline budget, so it is steering and NOT merged (variant: scratchpad qs_best.cpp). Left: cmp
// vs push ebx/ebp order at `priority > m_speechPriority`, and push 0/mov ecx,esi hoisted above the final two stores.
// ~45 more compiles on those two hunks (local copies of priority/done/zero, cmp forms, split ifs, store order, Push/Setp
// helpers, return) changed neither; the pop_front loop in src is the plain `for` form (881 bytes, 494 differing, insdiff
// 114 -> 79 lines): it needs the L0 helper above to reach 887.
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
    EnterCriticalSection(&m_lock);
    if (!m_speechQueue.empty() && priority < m_speechPriority) {
        LeaveCriticalSection(&m_lock);
        return;
    }
    if (priority > m_speechPriority) {
        for (; !m_speechQueue.empty(); m_speechQueue.pop_front()) {
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;
    }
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
