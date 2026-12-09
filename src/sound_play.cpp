// T_56b0b0::Play (0x4995d0): Miles Sound System wrapper.
#include "rallytrophy.h"

// NONMATCHING: RALLYTROPHY 0x4995d0
// Was: same shape as the original, but our loop hoists m_voices._First from the size() test (ebp) where the
// original reloads it, so the register assignment and the 0x14 offset induction variable differ.
// 2026-12-04: ~50 compiles; a `bool free = !m_voices[i].active;` local gives 344 -> 332 bytes (orig 331, 237 -> 197 differing).
// Still hoists _First into ebp (offset spilled) in every shape: size()/element via refs, pointers, begin()+i, at(),
// forceinline FindVoice helper, while/do-while/!=/swapped-operand loops, local size, running k.
// 2026-12-05 (rung 10, ~120 compiles): loop exact, 332 -> 331 bytes, 197 -> 34 differing. The voice array is re-read
// into a local each iteration (`Voice* voices = m_voices.begin();`) and the sample is cached before the loop: the
// address then stays [k+first+off] (no First+k temp), k wins a register and the size() _First is reloaded as in the
// original. Left: register rotation in the AIL call tail (original pushes rate, then loads the handle into eax;
// ours preloads it into ecx, as for any two-def register variable; rate/loops forms, block scope, helpers, casts, decl
// order and reuse of index all keep ecx) and the final handle load, which the original keeps after the flag/playing/
// active stores (a volatile SoundFlags& for the flag clear does that, 21 differing, not kept: not exact).
// 2026-12-08 (~60 compiles, no gain, stays 34 differing): tail rotation is one register off from the first AIL call: the
// original pushes rate then loads the handle into eax, ours loads the handle into ecx before the push (every later
// load is shifted by one). Tried: own temps for volume/pan, rate as ternary (329 bytes, 83), if/else, helper for rate,
// loops-first / rate-first orders, rate/loops typed unsigned/long/short, `== 0`/`!= 0`, block-scoped handle,
// m_voices[index].handle, handle reloaded before start, locals for sample/owner/data in the earlier branches,
// store-order swaps (active-first 32, not kept: wrong store order).
// 2026-12-08 (rung 2, ~75 compiles, no gain, stays 34): m_voices[index].handle in any subset of the rate/volume/pan/loop calls
// (34, unchanged), forceinline Set*/Start helpers taking (Voice*) or (Voice*, int k) (34), rate via inline RateOf()/ternary in
// the call (51-85). Only an int-indexed AIL_start_sample(m_voices[index].handle) changes the head: rate push/handle load then
// match the original (push eax; mov eax,[esi]) but source->sample moves to ebx (no reload, 329 bytes, 81 differing) and the
// final handle load still interleaves with the stores; no follow-up tweak (decl order, loops/rate forms, flag helpers) fixed both.
// 2026-12-08 (rung 7, ~65 compiles, no gain, stays 34): the head differs because the original pushes rate before loading the handle
// (handle temp lands in eax, the register rotation then matches), ours loads the handle first. Only m_voices[index].handle in
// AIL_start_sample reproduces that head (329 bytes, 81): it keeps index live, so source->sample is CSE'd into ebx and the rest
// shifts. Tried on top of it: block-scoped/early sample locals, voice->sample->rate, inline helper, `&m_voices[index]` forms
// (last/ref/begin()+i/unsigned/copy of index), indexed handle in the other calls (all 81-87); ternary in the call (51),
// ternary/!loop/else forms for loops (83-86), HSAMPLE& handle, declared-early handle, Voice& v, store order (32 best, wrong order).
// 2026-12-08 (rank rung, ~110 compiles, kept 34): an early `Sample* smp = source->sample;` declared BEFORE `int index` (loop, compare, set_file and
// rate all use it) + AIL_start_sample(m_voices[index].handle) reaches 331 bytes / 16 differing (head, loop, tail rotation all match; fakematch
// candidate, not kept: not exact). Left: the original stores playing(edi) then active(esi) then loads the handle; ours emits active, loads the
// handle, then stores playing. Store orders (all 6, 3 start forms), header/owner orders (24), indexed handle in other calls (32 subsets: 45 worse),
// copies of index (slot) at 5 positions, local handle/Voice&/Voice* for the start, decl of smp at 5 positions (others 81-111): no change from 16.
// original: T_56b0b0::Play
// Plays a 2D source on its voice, or on a free voice other than the speech
// voice 0 (preferring one that already holds the source's sample).
// 2026-12-08 (merge review, iteration 90): the agent's 16-byte form kept: `sample` named once at the top for all four uses and the start call through `m_voices[index].handle` (plain readable code, not a copy; 331/16). Hoisting `sample` alone gives 343/240. Left: original stores playing, then active, then loads/pushes the handle; ours stores active, loads the handle, then stores playing.
// 2026-12-09 (iteration 101, ~4 compiles): Play3D's lever (AIL set-file call BEFORE storing voice->sample) does not transfer: here the original stores voice->sample (sample in eax) before loading data, and the call-first order adds an extra reload (insdiff 8 -> 14 lines, hunk 1 mismatches). Swapping the playing/active stores is identical (16); start call before the playing store gives 15 bytes but a worse stream and a behaviour reorder, not kept.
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
    source->flags.changed = 0;
    source->playing = 1;
    voice->active = 1;
    AIL_start_sample(m_voices[index].handle);
}
