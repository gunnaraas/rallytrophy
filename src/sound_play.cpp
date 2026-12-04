// T_56b0b0::Play (0x4995d0): Miles Sound System wrapper.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x4995d0
// Same shape as the original, but our loop hoists m_voices._First from the size() test (ebp) where the
// original reloads it, so the register assignment and the 0x14 offset induction variable differ.
// original: T_56b0b0::Play
// Plays a 2D source on its voice, or on a free voice other than the speech
// voice 0 (preferring one that already holds the source's sample).
void T_56b0b0::Play(SoundSource* source)
{
    if (m_paused || m_disabled) {
        return;
    }
    int index = source->voice;
    if (index == -1) {
        for (unsigned i = 1; i < m_voices.size(); i++) {
            if (m_voices[i].sample == source->sample && !m_voices[i].active) {
                index = i;
                break;
            }
            if (index == -1 && !m_voices[i].active) {
                index = i;
            }
        }
        if (index == -1) {
            return;
        }
    }
    Voice* voice = &m_voices[index];
    if (voice->owner && voice->owner != source) {
        voice->owner->voice = -1;
    }
    source->voice = index;
    voice->owner = source;
    if (voice->sample != source->sample) {
        voice->sample = source->sample;
        AIL_set_sample_file(voice->handle, source->sample->data, 0);
    }
    int rate = source->rate;
    int loops = 1;
    if (!rate) {
        rate = source->sample->rate;
    }
    if (source->loop) {
        loops = 0;
    }
    AIL_set_sample_playback_rate(voice->handle, rate);
    AIL_set_sample_volume(voice->handle, source->volume);
    AIL_set_sample_pan(voice->handle, source->pan);
    HSAMPLE handle = voice->handle;
    AIL_set_sample_loop_count(handle, loops);
    AIL_set_sample_loop_block(handle, source->loopStart, source->loopEnd);
    source->flags.changed = 0;
    source->playing = 1;
    voice->active = 1;
    AIL_start_sample(voice->handle);
}
