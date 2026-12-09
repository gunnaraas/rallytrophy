// T_56b0b0::ReleaseSample (0x499340): Miles Sound System wrapper.
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x499340
// Matches with two fakematch pieces (below): the refs temp decremented through the argument before `result`
// exists (one more source reference ranks it into edi, as in the original), and m_samples.m_head cached in a
// local with Remove expanded in place (the original compares the node with that local head in ebp).
// History: analysis/history/sound_release_sample.md
// Drops one reference; frees the sample when none remain. Returns the sample
// if it is still referenced, otherwise 0.
// original: T_56b0b0::ReleaseSample
Sample* T_56b0b0::ReleaseSample(Sample* sample)
{
    if (!sample) {
        return 0;
    }
    // fakematch: refs temp read through the argument before `result` exists (VC6 ranks it into edi); the local head
    // and the expanded Remove below keep the head test in ebp.
    int refs = --sample->refs;
    Sample* result = sample;
    if (refs <= 0) {
        if (result->milesMemory) {
            AIL_mem_free_lock(result->data);
        } else {
            operator delete(result->data);
        }
        for (unsigned i = 0; i < m_voices.size(); i++) {
            if (m_voices[i].sample == sample) {
                m_voices[i].sample = 0;
            }
        }
        for (unsigned j = 0; j < m_voices3D.size(); j++) {
            if (m_voices3D[j].sample == sample) {
                m_voices3D[j].sample = 0;
            }
        }
        // fakematch: head cached in a local, Remove expanded in place (compare with the local head).
        ObjectList<Sample*>::Node* head = m_samples.m_head;
        ObjectList<Sample*>::Node* node = m_samples.Find(sample);
        if (node) {
            delete node->data;
            if (node == head) {
                m_samples.m_head = node->next;
            } else {
                node->prev->next = node->next;
            }
            if (node == m_samples.m_tail) {
                m_samples.m_tail = node->prev;
            } else {
                node->next->prev = node->prev;
            }
            node->next = m_samples.m_free;
            node->prev = 0;
            m_samples.m_free = node;
            m_samples.m_freeCount++;
            m_samples.m_count--;
        }
        result = 0;
    }
    return result;
}

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b5f0
// SYMBOL: ??1Sample@@QAE@XZ
// Sample::~Sample (implicit, destroys the name)
typedef void Generated_49b5f0();
