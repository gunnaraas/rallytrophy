// T_56b0b0::Play (0x4995d0): Miles Sound System wrapper.
#include "rallytrophy.h"

// FUNCTION: RALLYTROPHY 0x4995d0
// Exact: with SoundSource::flags and playing volatile (include/sound.h) the flag clear is a load/and/store and the
// playing store stays before the active store and the handle load, as in the original.
// History: analysis/history/sound_play.md
// original: T_56b0b0::Play
// Plays a 2D source on its voice, or on a free voice other than the speech
// voice 0 (preferring one that already holds the source's sample).
void T_56b0b0::Play(SoundSource* source)
{
    if (m_paused || m_disabled) {
        return;
    }
    Sample* sample = source->sample;
    int index = source->voice;
    if (index == -1) {
        for (unsigned i = 1; i < m_voices.size(); i++) {
            Voice* voices = m_voices.begin();
            if (voices[i].sample == sample && !voices[i].active) {
                index = i;
                break;
            }
            if (index == -1 && !voices[i].active) {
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
    if (voice->sample != sample) {
        voice->sample = sample;
        AIL_set_sample_file(voice->handle, sample->data, 0);
    }
    int rate = source->rate;
    int loops = 1;
    if (!rate) {
        rate = sample->rate;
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
    source->flags &= ~SOUND_CHANGED_2D;
    source->playing = 1;
    voice->active = 1;
    AIL_start_sample(m_voices[index].handle);
}
