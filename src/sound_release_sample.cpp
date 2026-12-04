// T_56b0b0::ReleaseSample (0x499340): Miles Sound System wrapper.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x499340
// Original keeps the sample in ebp for the first voice loop (offset spilled) and caches m_samples.m_head in
// ebp for Remove's head test; ours keeps neither in a register (385 vs 402 bytes, same logic).
// 2026-12-04 loop rung 3, ~40 compiles, no gain (best stays 385 bytes): local copy of sample for the first
// part (copy-propagated), forceinline helpers for the 2D loop/ref drop (same 385 or 378), loop forms (pointer,
// reference, int, while, reversed compare) x find forms (385-388), address-taken sample, head cached in a local
// with Remove expanded (383, tail closer but 368 differing). Original seems to hold a separate register copy of
// sample (ebp) only until the first voice loop and read the argument slot afterwards.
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
