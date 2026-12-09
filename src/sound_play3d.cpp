// T_56b0b0::Play3D (0x499770): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// FUNCTION: RALLYTROPHY 0x499770
// Exact: with Voice::active volatile (include/sound.h; the Miles EOS callbacks clear it) the final active store stays
// above the start call's handle load, as in the original. No source steering.
// History: analysis/history/sound_play3d.md
// Plays a 3D source on its voice or on a free 3D voice, positioned in
// listener space (m_view) by an inline x87 transform.
// original: T_56b0b0::Play3D
void T_56b0b0::Play3D(SoundSource* source)
{
    if (m_paused || m_disabled) {
        return;
    }
    int index = source->voice;
    if (index == -1) {
        Sample* sample = source->sample;
        for (unsigned i = 0; i < m_voices3D.size(); i++) {
            Voice* voices = m_voices3D.begin();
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
    Voice* voice = &m_voices3D[index];
    if (voice->owner && voice->owner != source) {
        voice->owner->voice = -1;
    }
    source->voice = index;
    voice->owner = source;
    if (voice->sample != source->sample) {
        voice->sample = source->sample;
        AIL_set_3D_sample_file((H3DSAMPLE)m_voices3D[index].handle, source->sample->data);
    }
    int rate = source->rate;
    int loops = 1;
    if (!rate) {
        rate = source->sample->rate;
    }
    if (source->loop) {
        loops = 0;
    }
    Vector3 position;
    const Matrix* matrix = &m_view;
    const Vector3* point = &source->position;
    Vector3* result = &position;
    TRANSFORM_POINT();
    AIL_set_3D_sample_playback_rate((H3DSAMPLE)voice->handle, rate);
    H3DSAMPLE handle = (H3DSAMPLE)voice->handle;
    AIL_set_3D_sample_volume(handle, 127);
    AIL_set_3D_sample_loop_count(handle, loops);
    AIL_set_3D_sample_loop_block(handle, source->loopStart, source->loopEnd);
    AIL_set_3D_sample_distances((H3DSAMPLE)voice->handle, source->maxDistance, source->minDistance);
    handle = (H3DSAMPLE)voice->handle;
    AIL_set_3D_position(handle, position.x, position.y, position.z);
    AIL_set_3D_velocity_vector(handle, source->velocity.x * 0.001f, source->velocity.y * 0.001f,
                               source->velocity.z * 0.001f);
    source->flags &= ~SOUND_CHANGED_2D;
    source->flags &= ~SOUND_CHANGED_3D;
    source->flags &= ~SOUND_CHANGED_SAMPLE;
    source->playing = 1;
    source->culled = 0;
    voice->active = 1;
    AIL_start_3D_sample((H3DSAMPLE)voice->handle);
}
