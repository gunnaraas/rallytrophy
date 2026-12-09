// T_56b0b0::Play3D (0x499770): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// NONMATCHING: RALLYTROPHY 0x499770
// Register allocation only: the original (ebp frame from the inline x87 transform) keeps this in [ebp-4], the
// source in esi and i/offset in ebx/edi and spills the voice index into the argument slot; ours keeps this in ebx.
// 2026-12-04: ~40 compiles. `bool free` local (as in Play) is worse here (563 -> 572, sete); a local volatile SoundFlags& for the three flag clears (not kept, not exact) gives 583 bytes/409
// differing; the same via volatile bitfields in sound.h also gives 583/409 but breaks Update3D (712 bytes, 462 differing),
// and a volatile member breaks sound.cpp/unk_49b630.cpp compiles; `point` declared before `matrix` helps (439 -> ~436). Ref/ptr/size-local/int-i loop shapes and flag orders were worse.
// 2026-12-05 (rung 10, ~110 compiles): 563 -> 566 bytes, 436 -> 89 differing. Loop exact with Play's form (sample cached
// before the loop, `Voice* voices = m_voices3D.begin();` re-read per iteration) and matrix declared before point again
// (store order matrix, point, result as in Update3D). Left: (1) every eax/ecx/edx temp from the rate fallback on is
// rotated one register: the original reloads source->sample there into eax (the register of the earlier compare's
// load, as Update3D does), ours into ecx; 72 binding/rate/owner/store-order variants, Voice&, a sample local, ternary
// rate, declaration moves all keep ecx (only storing voice->sample AFTER the file call gives eax: 586 bytes/41 with the
// volatile clears, not the original order); (2) the three flag clears need separate RMWs (volatile SoundFlags& gives
// them: 587/83, the extra byte is `and ecx` vs the short `and eax` from (1)); (3) the final handle load is hoisted
// above the culled store (same open problem as Play).
// 2026-12-08 (iteration 77, ~6 compiles): the 20 missing bytes are the two extra flag RMWs (orig: three load/and/store on [esi+0x5c], ours one merged and). Interleaving playing/culled stores between the clears, per-field __forceinline helpers (SoundSource*) all still merge (566/89); a selector helper Clr(SoundFlags&, which) gives 585/84 but is steering with odd codegen (mov ebx,eax; and ebx), not kept.
// 2026-12-09 (iteration 99, rung 2, ~55 compiles): insdiff --norm 60 -> 16 lines, 89 -> 80 differing, still 566 bytes. Lever: call AIL_set_3D_sample_file BEFORE storing voice->sample (plain, behaviour-neutral; fixes the eax/ecx rotation of the rate fallback). Left: the store of voice->sample is after the call (orig before, with the sample reloaded later) and the three flag clears still merge into one RMW (the 20 bytes). Tried, no help: plain/forceinline helpers on SoundSource*/SoundSource&/SoundFlags& (SoundFlags& gives 585 bytes but 20 lines), SoundFlags member clears, union-of-bitfield-structs flags, int-typed bitfields, ptr-cast &= masks, braces/comma/if-wrapped/aliased pointers, sample/handle/data locals, rate/loops reorderings. volatile SoundFlags& with the new order: 586 bytes/41 differing/8 lines (steering, not kept).
// 2026-12-09 (iteration 111, rung 7, ~12 compiles): flags type. Update3D and unk_49b630 reach the same unmerged RMWs only through volatile (the Miles EOS callback may write flags from another thread, so the real member is likely volatile; shared header, off limits). By-value ClearX(SoundFlags) helpers x3 give 576 bytes/81 (two clears still merge), per-clear by-value local copies 566/80 (same), volatile SoundFlags& 586/41/8 lines (steering). With volatile, the voice->sample store BEFORE the set_file call (original order; plain, sample local, swapped compare, Sample*& alias, handle/data locals) gives 587/83: sample lands in ecx not eax. Left unchanged.
// 2026-12-09 (iteration 112, ~45 compiles): include/sound.h now declares flags `volatile unsigned` (SOUND_CHANGED_*
// bits) and playing volatile: the three clears are separate RMWs (566 -> 586 = size, 80 -> 35 differing). Then the
// original order, voice->sample stored BEFORE AIL_set_3D_sample_file with the handle as m_voices3D[index].handle (the
// indexed form Play uses for its start call; voice->handle there keeps sample in ecx), gives 12 differing / 4 insdiff
// lines. Left: the final handle load+push is scheduled above the culled/active stores (original after them). Tried, no
// gain: the 6 playing/culled/active store orders (13-37), Voice& alias / Voice* copy for the start, indexed start handle
// (604-605 bytes: this is dead after the transform), StartVoice3D helper (inline 613, forceinline 12), volatile culled
// (6 differing, the active store then sinks below the load; not kept: no evidence that culled is shared).
// Plays a 3D source on its voice or on a free 3D voice, positioned in
// listener space (m_view) by an inline x87 transform.
// original: T_56b0b0::Play3D
// 2026-12-05 (asm->inline-helper sweep): TRANSFORM_POINT as X87Xform with direct arguments: same 89 bytes / 62 insdiff lines, not kept.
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
