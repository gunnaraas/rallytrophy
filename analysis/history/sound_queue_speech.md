# Attempt history: src/sound_queue_speech.cpp

Moved verbatim from the source comments of functions that are now exact.

## 0x49a680 `void T_56b0b0::QueueSpeech(int index, int priority, int* done)`

Same logic and call sequence; the STL inlining differs: the original calls the out-of-line deque iterator ctor
(0x49b540) in pop_front, inlines _Getmap and std::_Construct, which ours calls out of line.
2026-12-04 (loop rung 3): item.done assigned right before push_back: 680 -> 613 differing. A file-local layout twin
of the deque for pop_front (inline PopFront/Freefront, DequeIterator() 0x49b540 out of line) reached the original
size, 887 bytes / 553 differing, but was used through a cast of m_speechQueue: not kept (type pun, not exact).
Left: const_iterator(ptr, map) inlined (original calls 0x49b550), iterator copies through memory, ebx/edi roles.
inline_depth 1-255 and auto_inline(off) around <deque> did not change the inlining.
2026-12-06 (rung 10, Sonnet): the 28 missing bytes are two out-of-line deque iterator calls (iterator() 0x49b540 at
pop_front's size==0 arm, const_iterator(ptr,map) 0x49b550 in its node-advance arm); ours inlines both. The 1.00 build
has no dropped debug logs here (v100log empty). Inline-budget probe as in the ctor, with discarded std::vector calls
(m_voices.size()/empty(), also deque back(); deque size/front/begin/end and m_speech[] do not count): 3 discards
anywhere make the FIRST site out of line like the original (859 -> 879), 4 gives 872, 5+ collapses to ~560, and
placing them just before push_back gives 882-901; the second site (0x49b550) never moves, so no variant is exact
and none was kept. Natural rewrites (size()>0, front(), begin() for empty()/[0]) change nothing.
2026-12-09 (rung 2, iter 103): a one-use file-local `static inline void L0(std::deque<SpeechItem>& q){ q.pop_front(); }`
with the loop written `for (; !m_speechQueue.empty(); L0(m_speechQueue)) {}` (or a bool-returning L0 that ends in
q.empty(), used in the while form) reaches 887 bytes, 68 differing, insdiff --norm 114 -> 6 lines: both out-of-line
iterator ctors and the inlined _Getmap/_Construct now match. Plain while+helper gives 881/494, plain for gives 881/494:
the helper only moves the inline budget, so it is steering and NOT merged (variant: scratchpad qs_best.cpp). Left: cmp
vs push ebx/ebp order at `priority > m_speechPriority`, and push 0/mov ecx,esi hoisted above the final two stores.
~45 more compiles on those two hunks (local copies of priority/done/zero, cmp forms, split ifs, store order, Push/Setp
helpers, return) changed neither; the pop_front loop in src is the plain `for` form (881 bytes, 494 differing, insdiff
114 -> 79 lines): it needs the L0 helper above to reach 887.
2026-12-09 (iteration 113, rung 7, ~10 compiles): volatile m_speechPriority (494 -> 488) plus the L0 helper (now PopFront) gave
887/47 (frame only: item.sample in its own slot); `Sample* sample = m_speech[index];` with the SpeechItem built just
before push_back is EXACT. Plain while/for/size() flush loops and a whole-flush ClearQueue helper stay at 855-875.

## 0x49a680 `void SoundSystem::QueueSpeech(int, int, int*)`: retired fakematch tag

Moved from the source on 2026-12-25 (iteration 358).

```
// fakematch: a one-use wrapper; its inline expansion spends VC6's inline budget so the deque iterator ctors 0x49b540
// and 0x49b550 stay out of line as in the original (every plain flush loop inlines them: 855-875 bytes).
static inline void PopFront(std::deque<SpeechItem>& q) { q.pop_front(); }

// PopFront fakematch above keeps the two deque iterator ctors out of line.
        for (; !m_speechQueue.empty(); PopFront(m_speechQueue)) {
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;

2026-12-25 (iteration 358): gone. The loop in a member (ClearSpeechQueue) with Voice::Stop() is exact, in StopSpeech as well. The member alone is not
(188 lines off), Voice::Stop alone neither (221); the member with a constructor SpeechItem(sample, done) is exact too, all three together are not.
```
