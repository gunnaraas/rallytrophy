// T_56b0b0::Play3D (0x499770): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// NONMATCHING: RALLYTROPHY 0x499770
// Register allocation only: the original (ebp frame from the inline x87 transform) keeps this in [ebp-4], the
// source in esi and i/offset in ebx/edi and spills the voice index into the argument slot; ours keeps this in ebx.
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
        for (unsigned i = 0; i < m_voices3D.size(); i++) {
            if (m_voices3D[i].sample == source->sample && !m_voices3D[i].active) {
                index = i;
                break;
            }
            if (index == -1 && !m_voices3D[i].active) {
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
        AIL_set_3D_sample_file((H3DSAMPLE)voice->handle, source->sample->data);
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
    source->flags.changed = 0;
    source->flags.changed3D = 0;
    source->flags.changedFile = 0;
    source->playing = 1;
    source->culled = 0;
    voice->active = 1;
    AIL_start_3D_sample((H3DSAMPLE)voice->handle);
}
