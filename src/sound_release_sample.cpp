// T_56b0b0::ReleaseSample (0x499340): Miles Sound System wrapper.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x499340
// Original keeps the sample in ebp for the first voice loop (offset spilled) and caches m_samples.m_head in
// ebp for Remove's head test; ours keeps neither in a register (385 vs 402 bytes, same logic).
// Drops one reference; frees the sample when none remain. Returns the sample
// if it is still referenced, otherwise 0.
// original: T_56b0b0::ReleaseSample
Sample* T_56b0b0::ReleaseSample(Sample* sample)
{
    if (!sample) {
        return 0;
    }
    if (--sample->refs > 0) {
        return sample;
    }
    if (sample->milesMemory) {
        AIL_mem_free_lock(sample->data);
    } else {
        operator delete(sample->data);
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
    ObjectList<Sample*>::Node* node = m_samples.Find(sample);
    if (node) {
        delete node->data;
        m_samples.Remove(node);
    }
    return 0;
}

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b5f0
// SYMBOL: ??1Sample@@QAE@XZ
// Sample::~Sample (implicit, destroys the name)
typedef void Generated_49b5f0();
