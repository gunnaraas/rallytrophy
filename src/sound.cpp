// 2026-12-14 (iteration 173): Sample::~Sample 0x49b5f0 is an implicit COMDAT placed after the pair 0x49b5c0; not split.
// Sound system T_56b0b0 (0x4982c0-0x49b630): Miles Sound System wrapper.
// 2026-12-14: one TU with the former sound_ctor/_generated/_load_sample/_play/_play3d/_queue_speech/_release_sample/_update
// files: their functions interleave with this file's in the original's address order (0x498360..0x49b5f0, all of
// them). sound_dtor.cpp (0x4985b0, 0x49ada0, 0x49b000) stays apart: it needs the SOUND_DEVICELIST_TWIN layout of sound.h.
// 2026-12-14 (later): sound_dtor.cpp merged too (0x498650, 0x4985b0, 0x49ada0, 0x49b000); the twin layout is gone, sound.h's DeviceList
// (vector<DeviceInfo> with a derived destructor body) keeps ~vector's _Destroy out of line for every function.
#include "rallytrophy.h"
#include <math.h>
#include "sound_transform.h"
// T_56b0b0::T_56b0b0 (0x4983a0): Miles Sound System wrapper constructor.
// T_56b0b0::LoadSample (0x498ec0): Miles Sound System wrapper.
#include "debug_log.h"
// T_56b0b0::~T_56b0b0 (0x498650): Miles Sound System wrapper destructor.
// T_56b0b0::ReleaseSample (0x499340): Miles Sound System wrapper.
// T_56b0b0::Play (0x4995d0): Miles Sound System wrapper.
// T_56b0b0::Play3D (0x499770): Miles Sound System wrapper.
// T_56b0b0::Update (0x499f80): Miles Sound System wrapper.
// T_56b0b0::QueueSpeech (0x49a680): Miles Sound System wrapper.
// Compiler-generated helper entries identified in the Sound module.

// Element access of the listener matrix (row, column) and of a vector (0 = x, 1 = y, 2 = z).
static inline float& At(Matrix& m, int r, int c) { return m.m[r][c]; }
static inline float& At(Vector3& v, int i) { return (&v.x)[i]; }

// Rows 1-3 of the identity.
static inline void SetIdentityRows(Matrix& m)
{
    m.m[1][0] = m.m[1][2] = m.m[1][3] = 0.0f;
    m.m[2][0] = m.m[2][1] = m.m[2][3] = 0.0f;
    m.m[3][0] = m.m[3][1] = m.m[3][2] = 0.0f;
    m.m[1][1] = m.m[2][2] = m.m[3][3] = 1.0f;
}

int ComparePriority(const void* a, const void* b); // 0x498360 (sound.cpp), qsort comparator, descending priority

// A point in listener space (no destructor, unlike Vector3, so Update needs no EH frame).
struct Point3 {
    float x, y, z;
};

// Transposes the 3x3 rotation part (defined after Update, not inlined).
// (A function rather than a Matrix member: adding members to Matrix changes
// the setup dialog's codegen in winmain.cpp.)
void __fastcall Transpose3x3(Matrix& matrix);

// Negated dot product of a rotation row and the translation row (one translation term of the rigid inverse).
static inline float NegatedDot(const float* row, const float* translation)
{
    return -(row[2] * translation[2] + row[1] * translation[1] + row[0] * translation[0]);
}

// Inverts a rotation + translation matrix in place (inlined in Update). Each dot product is summed from the
// z term down (the original's x87 order; one-expression sums are reordered by VC6 whatever their spelling).
// 2026-12-22 (iteration 306): the dot products go through NegatedDot and both translation writes (here and Update's
// m_position copy) through a row pointer: 60 -> 6 differing. Previous lines: commit b939dcff.
static inline void InvertRigid(Matrix& matrix)
{
    float y = NegatedDot(matrix.m[1], matrix.m[3]);
    float z = NegatedDot(matrix.m[2], matrix.m[3]);
    float x = NegatedDot(matrix.m[0], matrix.m[3]);
    float* translation = matrix.m[3];
    translation[0] = x;
    translation[1] = y;
    translation[2] = z;
    Transpose3x3(matrix);
}

// ObjectList::AddTail expanded in place, as Update's original does. Update has no EH frame, and the real
// `new Node` (Node has a dtor, so it needs EH states) is refused for inlining here: a raw operator new plus
// the ctor stores behind the null check gives the same bytes without EH.
static __forceinline void AddTailInline(ObjectList<SoundSource*>& list, SoundSource* item)
{
    ObjectList<SoundSource*>::Node* node;
    if (!list.m_free) {
        node = (ObjectList<SoundSource*>::Node*)operator new(sizeof(*node));
        node = node ? (node->next = node->prev = 0, node->data = 0, node) : 0;
    } else {
        node = list.m_free;
        ObjectList<SoundSource*>::Node* next = node->next;
        list.m_free = next;
        list.m_freeCount -= 1;
    }
    node->data = item;
    node->prev = list.m_tail;
    node->next = 0;
    if (list.m_tail) {
        list.m_tail->next = node;
    } else {
        list.m_head = node;
    }
    list.m_tail = node;
    list.m_count++;
}

// fakematch: a one-use wrapper; its inline expansion spends VC6's inline budget so the deque iterator ctors 0x49b540
// and 0x49b550 stay out of line as in the original (every plain flush loop inlines them: 855-875 bytes).
static inline void PopFront(std::deque<SpeechItem>& q) { q.pop_front(); }

template class List<SoundSource*>;

// FUNCTION: RALLYTROPHY 0x498360
// qsort comparator: orders 3D sources by descending priority.
int ComparePriority(const void* a, const void* b)
{
    SoundSource* first = *(SoundSource**)a;
    SoundSource* second = *(SoundSource**)b;
    int result = 0;
    if (first->GetPriority() > second->GetPriority()) {
        result = -1;
    } else if (first->GetPriority() < second->GetPriority()) {
        result = 1;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4983a0
// Why it matches: the accessor stores fence `mov ecx,esi` after position.x, and the accessor/helper expansions spend
// the inline budget that makes VC6 call the deque's const_iterator() (0x49b540) out of line, as the original does.
// History: analysis/history/sound_ctor.md
// original: T_56b0b0::T_56b0b0
T_56b0b0::T_56b0b0()
{
    m_provider = 0;
    m_driver = 0;
    m_paused = false;
    m_disabled = true;
    m_stream = 0;
    m_streamVolume = 100;
    for (int i = 0; i < 0x44; i++) {
        m_speech[i] = 0;
    }
    m_speechPriority = -1;
    // fakematch: row 0 and the position go through the At() accessors, rows 1-3 through a plain-store helper. A store
    // to an inline accessor's result is a point `mov ecx,esi` (Startup's this) is not hoisted above, and the
    // accessors plus the helper spend the inline budget that keeps one deque iterator ctor out of line.
    At(m_listener, 0, 1) = At(m_listener, 0, 2) = At(m_listener, 0, 3) = 0.0f;
    At(m_listener, 0, 0) = 1.0f;
    At(m_position, 0) = At(m_position, 1) = At(m_position, 2) = 0.0f;
    SetIdentityRows(m_listener);
    m_velocity.x = m_velocity.y = m_velocity.z = 0.0f;
    Startup();
    InitializeCriticalSection(&m_lock);
    m_volume = 0x7f;
    m_volumeDirty = 1;
}

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x4985b0
// SYMBOL: ??1?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@XZ
// std::deque<SpeechItem>::~deque (constructor unwind)
typedef void Generated_4985b0();

// FUNCTION: RALLYTROPHY 0x498650
// original: T_56b0b0::~T_56b0b0
// m_devices is a DeviceList twin (sound.h) whose destructor keeps Destroy() out of line.
// History: analysis/history/sound_dtor.md
T_56b0b0::~T_56b0b0()
{
    Shutdown();
    DeleteCriticalSection(&m_lock);
}


// FUNCTION: RALLYTROPHY 0x498860
// Starts Miles and lists the 3D providers after a leading "No Sound" entry.
void T_56b0b0::Startup()
{
    AIL_set_redist_directory("SndDrivers");
    FUN_004a4ae0();
    AIL_startup();
    m_devices.resize(0);
    m_default = 0;
    HPROENUM next = 0;
    DeviceInfo info;
    info.provider = 0;
    info.name = "No Sound";
    m_devices.push_back(info);
    int i = 1;
    while (AIL_enumerate_3D_providers(&next, &info.provider, &info.name)) {
        m_devices.push_back(info);
        if (strstr(info.name, "Miles Fast 2D")) {
            m_default = i;
        }
        i++;
    }
}

// FUNCTION: RALLYTROPHY 0x498950
void T_56b0b0::Shutdown()
{
    CloseStream();
    ReleaseVoices();
    while (m_samples.m_head) {
        ReleaseSample(m_samples.m_head->data);
    }
    if (m_provider) {
        AIL_close_3D_provider(m_provider);
        m_provider = 0;
    }
    if (m_driver) {
        AIL_close_digital_driver(m_driver);
        m_driver = 0;
    }
    AIL_shutdown();
}

// FUNCTION: RALLYTROPHY 0x4989c0
// Opens the digital driver and the wanted 3D provider (falling back to the
// default one). Returns the provider used, or 0 if there is no sound output.
DeviceInfo* T_56b0b0::OpenOutput(int rate, int bits, int channels, int voices, int voices3D, DeviceInfo* wanted, int speakers)
{
    m_rate = rate;
    m_bits = bits;
    m_channels = channels;
    m_voicesCount = voices;
    m_voices3DCount = voices3D;
    m_speakers = speakers;
    if (wanted && strcmp(wanted->name, "No Sound") == 0) {
        m_disabled = true;
        return wanted;
    }
    m_disabled = false;
    m_driver = AIL_open_digital_driver(rate, bits, channels, 0);
    if (m_driver) {
        BinkSetSoundSystem(BinkOpenMiles, (unsigned long)m_driver);
        if (AIL_HWND() != DAT_0056b0cc) {
            AIL_set_DirectSound_HWND(m_driver, DAT_0056b0cc);
        }
        if (wanted) {
            HPROVIDER provider = wanted->provider;
            if (AIL_open_3D_provider(provider) == 0) {
                m_provider = provider;
            }
        }
        if (!m_provider) {
            if (!m_devices.empty()) {
                wanted = &m_devices[m_default];
            }
            HPROVIDER provider = wanted->provider;
            if (AIL_open_3D_provider(provider) == 0) {
                m_provider = provider;
            } else {
                wanted = 0;
            }
        }
        if (m_provider) {
            AIL_set_3D_speaker_type(m_provider, DAT_00500478[speakers]);
            AllocateVoices();
            return wanted;
        }
    }
    m_disabled = true;
    return 0;
}

static void __stdcall OnSampleEndCallback(HSAMPLE handle);
static void __stdcall On3DSampleEndCallback(H3DSAMPLE handle);

// FUNCTION: RALLYTROPHY 0x498b20
// original: FUN_00498b20
// The template's volatile unk4/active (include/sound.h) keep the clears in this order.
// Allocates up to the requested number of 2D and 3D sample handles and keeps
// the counts actually obtained.
void T_56b0b0::AllocateVoices()
{
    int i;
    if (m_driver) {
        Voice voice;
        voice.owner = 0;
        voice.sample = 0;
        voice.unk4 = 0;
        voice.active = 0;
        for (i = 0; i < m_voicesCount; i++) {
            HSAMPLE handle = AIL_allocate_sample_handle(m_driver);
            if (!handle) {
                break;
            }
            voice.handle = handle;
            m_voices.push_back(voice);
            AIL_init_sample(handle);
            AIL_register_EOS_callback(handle, OnSampleEndCallback);
        }
        m_voicesCount = i;
    }
    if (m_provider) {
        Voice voice;
        voice.owner = 0;
        voice.sample = 0;
        voice.unk4 = 0;
        voice.active = 0;
        for (i = 0; i < m_voices3DCount; i++) {
            H3DSAMPLE handle = AIL_allocate_3D_sample_handle(m_provider);
            if (!handle) {
                break;
            }
            voice.handle = (HSAMPLE)handle;
            m_voices3D.push_back(voice);
            AIL_register_3D_EOS_callback(handle, On3DSampleEndCallback);
        }
        m_voices3DCount = i;
    }
}

// FUNCTION: RALLYTROPHY 0x498e10
void T_56b0b0::ReleaseVoices()
{
    unsigned i;
    for (i = 0; i < m_voices.size(); i++) {
        AIL_stop_sample(m_voices[i].handle);
        AIL_release_sample_handle(m_voices[i].handle);
    }
    for (i = 0; i < m_voices3D.size(); i++) {
        AIL_stop_3D_sample((H3DSAMPLE)m_voices3D[i].handle);
        AIL_release_3D_sample_handle((H3DSAMPLE)m_voices3D[i].handle);
    }
}

// The 1.00 build calls its debug logger at six places in LoadSample ("load sample: %s", "-- Found %i", "load pcm wav: %s",
// "load mp3: %s", "load adpcm wav: %s", "load unknown audio: %s"); 1.01 emits nothing for them, but the dead statements
// still count in VC6's inline budget (they decide which basic_string::_Eos calls are expanded).
// fakematch: the macro's spelling is a guess (`1 ? (void)0 : DebugLog` and `if (0) DebugLog` give other _Eos choices).

// FUNCTION: RALLYTROPHY 0x498ec0
// original: T_56b0b0::LoadSample
// Returns the loaded sample with this name (adding a reference), or loads it; ADPCM/MP3 are decompressed by Miles.
// Needs the compiled-out log statements restored, and `sample->name = name; sample->refs = 1;` before `message`;
// VC6's _Eos inlining depends on the non-inline code following a site.
// History: analysis/history/sound_load_sample.md
Sample* T_56b0b0::LoadSample(const char* name)
{
    DEBUG_LOG("load sample: %s", name);
    for (ObjectList<Sample*>::Node* node = m_samples.m_head; node; node = node->next) {
        Sample* sample = node->data;
        if (_stricmp(sample->name.c_str(), name) == 0) {
            sample->refs++;
            DEBUG_LOG("-- Found %i", sample->refs);
            return sample;
        }
    }
    Sample* sample = new Sample;
    sample->milesMemory = false;
    sample->name = name;
    sample->refs = 1;
    if (!File::Exists(name)) {
        std::string message("sample file not found: ");
        message += name;
        throw std::runtime_error(message);
    }
    File file(name, 0x81);
    int size = file.GetSize();
    void* data = operator new(size);
    file.Read(data, size);
    file.Close();
    AILSOUNDINFO info;
    void* decompressed;
    switch (AIL_file_type(data, size)) {
    case 1:
        DEBUG_LOG("load pcm wav: %s", name);
        break;
    case 13:
        DEBUG_LOG("load mp3: %s", name);
        AIL_decompress_ASI(data, size, name, &decompressed, 0, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    case 2:
        DEBUG_LOG("load adpcm wav: %s", name);
        AIL_WAV_info(data, &info);
        AIL_decompress_ADPCM(&info, &decompressed, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    default:
        DEBUG_LOG("load unknown audio: %s", name);
        throw std::runtime_error("unknown audio format");
    }
    AIL_WAV_info(data, &info);
    sample->rate = info.rate;
    sample->length = info.data_len;
    sample->bits = info.bits;
    sample->channels = info.channels;
    sample->data = data;
    m_samples.AddTail(sample);
    return sample;
}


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

// FUNCTION: RALLYTROPHY 0x4994e0
// Miles end-of-sample callback for 2D voices.
static void __stdcall OnSampleEndCallback(HSAMPLE handle)
{
    if (DAT_0056b0b0) {
        DAT_0056b0b0->OnSampleEnd(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x499500
// Miles end-of-sample callback for 3D voices.
static void __stdcall On3DSampleEndCallback(H3DSAMPLE handle)
{
    if (DAT_0056b0b0) {
        DAT_0056b0b0->On3DSampleEnd(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x499520
// Voice 0 plays queued speech: when it ends, the next item starts.
void T_56b0b0::OnSampleEnd(HSAMPLE handle)
{
    int i = 0;
    for (std::vector<Voice>::iterator voice = m_voices.begin(); voice != m_voices.end(); voice++, i++) {
        if (voice->handle == handle) {
            voice->active = 0;
            if (voice->owner) {
                voice->owner->playing = 0;
            }
            break;
        }
    }
    if (i == 0) {
        PlayNextSpeech(1);
    }
}

// FUNCTION: RALLYTROPHY 0x499570
void T_56b0b0::On3DSampleEnd(H3DSAMPLE handle)
{
    for (std::vector<Voice>::iterator voice = m_voices3D.begin(); voice != m_voices3D.end(); voice++) {
        if (voice->handle == (HSAMPLE)handle) {
            voice->active = 0;
            if (voice->owner) {
                voice->owner->playing = 0;
            }
            break;
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4995b0
void T_56b0b0::SetVolume(int volume)
{
    m_volume = volume;
    m_volumeDirty = 1;
}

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


// FUNCTION: RALLYTROPHY 0x499720
void T_56b0b0::Stop(SoundSource* source)
{
    if (!source || m_disabled) {
        return;
    }
    if (source->voice != -1) {
        Voice* voice = &m_voices[source->voice];
        if (voice->active) {
            voice->active = 0;
            AIL_stop_sample(voice->handle);
        }
    }
    source->playing = 0;
}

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


// FUNCTION: RALLYTROPHY 0x4999c0
void T_56b0b0::Stop3D(SoundSource* source)
{
    if (m_disabled) {
        return;
    }
    if (source->voice != -1) {
        Voice* voice = &m_voices3D[source->voice];
        if (voice->active) {
            voice->active = 0;
            AIL_stop_3D_sample((H3DSAMPLE)voice->handle);
        }
    }
    source->playing = 0;
    source->culled = 0;
}

// FUNCTION: RALLYTROPHY 0x499a10
// original: FUN_00499a10
// Pushes changed parameters of a playing 3D source to its voice.
// History: analysis/history/sound.md
void T_56b0b0::Update3D(SoundSource* source)
{
    if (m_disabled) {
        return;
    }
    if (source->voice != -1) {
        Voice* voice = &m_voices3D[source->voice];
        if (voice->active) {
            unsigned flags = source->flags;
            if (flags & SOUND_CHANGED_SAMPLE) {
                AIL_set_3D_sample_file((H3DSAMPLE)voice->handle, source->sample->data);
                int rate = source->rate;
                int loops = 1;
                if (!rate) {
                    rate = source->sample->rate;
                }
                if (source->loop) {
                    loops = 0;
                }
                // The transformed position is computed but not used here.
                Vector3 unused;
                const Matrix* matrix = &m_view;
                const Vector3* point = &source->position;
                Vector3* result = &unused;
                TRANSFORM_POINT();
                AIL_set_3D_sample_playback_rate((H3DSAMPLE)voice->handle, rate);
                H3DSAMPLE handle = (H3DSAMPLE)voice->handle;
                AIL_set_3D_sample_volume(handle, m_volume);
                AIL_set_3D_sample_loop_count(handle, loops);
                AIL_set_3D_sample_loop_block(handle, source->loopStart, source->loopEnd);
                AIL_set_3D_sample_distances((H3DSAMPLE)voice->handle, source->maxDistance, source->minDistance);
                AIL_set_3D_velocity_vector((H3DSAMPLE)voice->handle, source->velocity.x * 0.001f,
                                           source->velocity.y * 0.001f, source->velocity.z * 0.001f);
                AIL_start_3D_sample((H3DSAMPLE)voice->handle);
                source->playing = 1;
            }
            if (m_volumeDirty) {
                AIL_set_3D_sample_volume((H3DSAMPLE)voice->handle, m_volume);
            }
            if (flags & SOUND_CHANGED_RATE) {
                int rate = source->rate;
                if (!rate) {
                    rate = voice->sample->rate;
                }
                AIL_set_3D_sample_playback_rate((H3DSAMPLE)voice->handle, rate);
            }
            Vector3 position;
            const Matrix* matrix = &m_view;
            const Vector3* point = &source->position;
            Vector3* result = &position;
            TRANSFORM_POINT();
            H3DSAMPLE handle = (H3DSAMPLE)voice->handle;
            AIL_set_3D_position(handle, position.x, position.y, position.z);
            if (flags & SOUND_CHANGED_DISTANCES) {
                AIL_set_3D_sample_distances(handle, source->maxDistance, source->minDistance);
            }
            if (flags & SOUND_CHANGED_VELOCITY) {
                AIL_set_3D_velocity_vector((H3DSAMPLE)voice->handle, source->velocity.x * 0.001f,
                                           source->velocity.y * 0.001f, source->velocity.z * 0.001f);
            }
            AIL_update_3D_position((H3DSAMPLE)voice->handle, 0.0f);
        }
    }
    source->flags &= ~SOUND_CHANGED_SAMPLE;
    source->flags &= ~SOUND_CHANGED_2D;
    source->flags &= ~SOUND_CHANGED_3D;
}

// FUNCTION: RALLYTROPHY 0x499ce0
// Registers a source for updates; a 3D source may only be added once.
void T_56b0b0::AddSource(SoundSource* source)
{
    if (source->registered) {
        return;
    }
    source->registered = true;
    if (source->is3D) {
        if (m_sources3D.Find(source)) {
            throw std::runtime_error("sound exists");
        }
        m_sources3D.AddTail(source);
    } else {
        m_sources.AddTail(source);
    }
}

// FUNCTION: RALLYTROPHY 0x499ec0
void T_56b0b0::RemoveSource(SoundSource* source)
{
    if (!source) {
        return;
    }
    if (source->registered) {
        source->registered = false;
        if (source->is3D) {
            Stop3D(source);
            ObjectList<SoundSource*>::Node* node = m_sources3D.Find(source);
            if (node) {
                m_sources3D.RemoveNode(node);
            }
        } else {
            Stop(source);
            ObjectList<SoundSource*>::Node* node = m_sources.Find(source);
            if (node) {
                m_sources.RemoveNode(node);
            }
        }
    }
    if (source->voice != -1) {
        if (source->is3D) {
            m_voices3D[source->voice].owner = 0;
            m_voices3D[source->voice].sample = 0;
        } else {
            m_voices[source->voice].owner = 0;
            m_voices[source->voice].sample = 0;
        }
    }
    source->voice = -1;
}

// NONMATCHING: RALLYTROPHY 0x499f80
// Same control flow and call order (voice-limited branch first, sorted branch second) but the x87 sums of the
// inlined InvertRigid evaluate in a different term order and registers/stack slots drift (1240 vs 1298 bytes).
// 2026-12-06 rung 10 (Sonnet): 1240 -> 1294 bytes, 970 -> 737 differing. The missing bytes were the inline ObjectList::AddTail
// (original expands it with the Node ctor and null check; ours called AddTail out of line): AddTailInline above.
// The cull test in the near loop is `distanceSq > far*far` with the cull branch first, and the gain chain is
// `if (distance > near) { far < distance ? 0 : near/distance } else if (volume != 127)`: both layouts now follow the original.
// Left: the original keeps the sorted-array pointer in ebx while ours hoists the 0x20 of `flags.changed3D |= 1` into ebx
// (the original does mov/or/mov with no hoist; |=, = x|1, struct copy, word copy, pointer all give the same hoist),
// and the x87 order of the two TRANSFORM_POINT/InvertRigid blocks (original keeps x/y/z on the FPU stack for the sqrt).
// 2026-12-08 (iteration 91, ~45 compiles, no gain, stays 1294/737): Update has no m_voices/sample idioms; named locals for baseMin/baseMax/farDistance/priority bias (insdiff 182 -> 150-165 but 1295 bytes and 741+ differing, not kept), z*z+y*y+x*x sum order and a Length(Point3) helper (same/188), C++ transform in the sorted branch (1244 bytes), sorted pointer as index k / global count / local array / moved store (1278-1294; index form drops the ebx hoist but loses 16 bytes), MarkChanged3D helper and SoundFlags copy for the |= 1 (no change), InvertRigid term orders (xyz/yxz same, others 875), view reference locals. The original keeps x/y/z on the FPU stack across the sqrt (fld st(1); fmul st,st(2); fstp st(2)) and stores the distance with fstp+fld; no plain form reproduced that. Follow-up (~50 compiles total): the 150-line form is `float baseMin = source->baseMinDistance;` (declared before or after oldMin) in the sorted branch, 1295 bytes / 744 differing; baseMin is read once (a single-use copy, so steering, not kept); farDistance (2 uses) alone stays 188 lines.
// 2026-12-09 (iteration 106, rung 3, ~90 compiles): 1294/737/93 lines -> 1288/335/87. Levers: the by-value MarkedChanged3D helper
// (mov/or/mov like the original, and no ebx constant hoist, which also freed the frame slot: sub esp 0x2c -> 0x28 now) and the sorted
// array written as `DAT_00569e74[k++] = source` (ebx walks it as in the original). Left: first-block fld hoist before the m_position
// copies, the original's `fld st(1)` squares with y/z kept on the FPU stack across the sqrt, ecx/eax/edx numbering. No gain: sum term
// orders (all 6, x2 parenthesisations), float locals for position/m_position, `127 !=`, helpers for the volume test, matrix/position
// declared outside the loops (+worse), by-reference Mark helpers, bitfield copies. `(volume ^ 127)` removes the hoist too (562/49 lines): steering, not kept.
// original: T_56b0b0::Update
// Per-frame update: master volume, speech queue, listener view matrix, then
// 3D source culling. With more audible sources than 3D voices, sources are
// ranked by distance-based priority and only the best ones get voices.
// 2026-12-05 (asm->inline-helper sweep): both TRANSFORM_POINT sites as X87Xform with direct arguments: 970 -> 974 bytes, insdiff 315 -> 321. Not kept.
// Merge review 2026-12-09: merged the index form only (1278 bytes, 523 differing, insdiff 93 -> 85). NOT merged: the by-value MarkedChanged3D(flags) setter helper (1288, 335 differing, 87 lines; a contrived setter = steering). Lead: the original's separate load/or/store of the changed3D bit, which stops VC6 hoisting 0x20/0x7f into ebx and gives the original's frame (sub esp,0x28).
// 2026-12-09 (iteration 112): include/sound.h declares flags `volatile unsigned` (SOUND_CHANGED_* bits) and playing
// volatile; `source->flags |= SOUND_CHANGED_DISTANCES` is now the original's load/or/store, no 0x20 hoist into ebx:
// 1278 -> 1289 bytes (orig 1298), 523 -> 310 differing, insdiff --norm 85 -> 25 lines. Left: the x87 operand orders of
// the inverse view transform and the distance sum (fld st(1) form), and the baseMin/baseMax copy store order.
// 2026-12-09 (iteration 114, rung 10, Opus, ~105 compiles): 1289 -> 1298 bytes (= size), 310 -> 60 differing, insdiff --norm
// 25 -> 8 lines (raw 107 -> 14). The 9 bytes were the sorted branch's length: the original holds y and z on the x87 stack as
// doubles (NOTES "Normalise tails", ContactList form: fld y; fld z; fld x; fmul x; fld st(1)...; fsqrt; fstp st(2); fstp st(0)),
// so `double y, z` copies; the cast `(float)sqrt(..) + 0.001f` keeps the DWORD constant (`y + 0.001f` loads a QWORD) and
// nearDistance read after the distance gives the original's fstp/fld of distance (before it: fst). InvertRigid: one-expression
// sums are canonicalised by VC6 (all 12 orders/operand spellings of y compile alike); summed from the z term down with +=
// gives the original's column order 2,1,0. Near branch: x,z,y term order in distanceSq (y,z,x emitted), min copy before max
// (VC6 emits max first like the original), position stores in x,y,z order (emitted z,y,x as in the original).
// Left (14 raw lines): fld m[1][2] hoisted above the `this` reload and position copies (original: after the z and y stores),
// and x's first two terms load m[3][c] first in the original (fld m32; fmul m02), ours the row element; the 12 x operand /
// += / x+t spellings, all 6 y/z/x computation orders x 2 store orders, a float* view, Dot3(row, row) helpers (1301 bytes),
// direct m_view code, early row-0 reads and `Matrix&`/`Vector3&` locals do not move either.
// 2026-12-13 (iteration 140, rung 3b, ~110 compiles): stays 1298/60/8 lines. Best steered variant (60 -> 2 differing bytes, insdiff --norm 0 lines; only the first y term's fld/fmul operand order m[3][2]/m[1][2] is swapped): InvertRigid with one-use temps for the translation, `float t2y = m[3][2]` before y (used only in y's first term) and `float t2x = m[3][2], t1x, t0x` before x (x terms as m[0][c] * t_c). Temps in x alone: 52/6 lines; in z or all three or shared at the top: worse (1290 bytes). Unused initialised locals have no effect. Operand swaps, double/const/ref/pointer temps, a temp on the row element m[1][2] (35 bytes, hoist returns), all 6 compute x 6 store orders: no gain. Saved as scratch/v102.cpp in the workspace. Lead: the temps only matter by turning the first fld into a late load; the remaining swap needs the y first term loaded row-first while scheduled late.
// 2026-12-13 (iteration 141, rung 3b, ~115 compiles): stays 1298/60/8 lines. The lead's t2y temp only fixes placement: the original's fld m[1][2] sits exactly where a load that depends on the m[3][2] position store lands (after the z and y stores, before the x store), while ours hoists any m[1][2] load (plain, temp of any type/order, y = m12; y *= m32) to just after the rep movs; a temp operand is always loaded first. Barriers give row-first + late but over-constrain: an inline-result store fence `Translation(m_view)[1] = ...` or a volatile store on y/z (z,y,x source order: 9-12 bytes; the m_position.x load is then held below the fence; saved as scratch/v_fence9.cpp) and an inline-result read `Row(matrix, 1)[2]`/`At()` (fld after all three stores, 22-24 bytes; with t2y 14). Pointer spellings (`float* translation = m_view.m[3]`, `const float* row1`, `float (*m)[4]`) make VC6 drop real dependencies (fld above the stores or the rep movs: miscompile). No change: position store orders (always emitted z,y,x), SetTranslation/position inside InvertRigid (values forwarded, 1285-1289), Matrix& / Matrix* / ViewOf() / (m_view = m_listener) provenance, InvertRigid as a member of a derived struct, float* flat indexing, struct copy of the translation (lea form, 1293), temp reuse (lever t: 2 / 4 bytes), double/float temp pairs (16 combos, 35). Lead: something makes only the m[1][2] load depend on the z (or y) store but not the x store or the m_position loads.
// 2026-12-14 (iteration 157, rung 3b, ~38 compiles): stays 1298/60/8 lines. Rebuilt the 2-byte steered variant (one-use temps t2y/t2x/t1x/t0x in InvertRigid; scratch/v102.cpp in the workspace) and tried to move its last swap (first y term loads m[3][2] before m[1][2]): operand order t2y*m12, const/double/pointer/reference temps (double 52, pointer/ref 44), a row pointer r1[2], second temp for m12 (35, hoist returns), y *= t2y, no-op arithmetic: all 2 bytes or worse. Volatile store barriers on the position stores (any one of x/y/z last or in the middle, 8 combos, with or without px/py/pz locals): 17-37 bytes, they regroup the m_position loads and shift ecx/eax/edx; m12 passed as a parameter loaded from m_listener (35). Not kept.
// 2026-12-17 (iteration 256, math-level sweep): sqrtf at both sites 60 -> 65 differing; site 890 alone no change, 918 alone 65; not kept.
// 2026-12-22 (iteration 306, ~110 variants): 60 -> 6 differing, 1298 B. The hoisted m[1][2] load was an alias question: rows read
// through const float* (NegatedDot) and the position copy written through a row pointer give the original's place (either one
// alone: 1027 / 64). Left: one `fmul [ebx+8]` scheduled above the m[3][2] store. 4 differing (x's third product with swapped
// operands) with the translation stored as matrix.m[3][i] beside the row pointer for m_position: two spellings of one operation,
// not kept. 4 also with a one-site SetRow(float*, const Vector3&) for the position copy. Discarded reads in InvertRigid: no change.
void T_56b0b0::Update()
{
    if (m_disabled) {
        return;
    }
    if (m_volumeDirty) {
        AIL_set_digital_master_volume(m_driver, m_volume);
    }
    PlayNextSpeech(1);
    m_view = m_listener;
    float* viewTranslation = m_view.m[3];
    viewTranslation[0] = m_position.x;
    viewTranslation[1] = m_position.y;
    viewTranslation[2] = m_position.z;
    InvertRigid(m_view);
    while (m_audible.m_head) {
        m_audible.RemoveNode(m_audible.m_head);
    }
    ObjectList<SoundSource*>::Node* node;
    for (node = m_sources3D.m_head; node; node = node->next) {
        SoundSource* source = node->data;
        if (source->state == 1 || source->playing || source->culled) {
            AddTailInline(m_audible, source);
        }
        if (source->state == 2) {
            Stop3D(source);
            source->state = 0;
        }
    }
    if (m_paused) {
        return;
    }
    if (m_audible.m_count <= m_voices3DCount) {
        for (node = m_audible.m_head; node; node = node->next) {
            SoundSource* source = node->data;
            Point3 position;
            const Matrix* matrix = &m_view;
            const Vector3* point = &source->position;
            Point3* result = &position;
            TRANSFORM_POINT();
            float distanceSq = position.x * position.x + position.z * position.z + position.y * position.y;
            if (distanceSq > source->farDistance * source->farDistance) {
                if (!source->culled) {
                    Stop3D(source);
                }
                if (source->loop) {
                    source->culled = 1;
                }
                source->state = 0;
            } else {
                float oldMin = source->minDistance;
                source->minDistance = source->baseMinDistance;
                source->maxDistance = source->baseMaxDistance;
                if (distanceSq < source->nearDistance * source->nearDistance && source->volume != 127) {
                    source->minDistance = (float)sqrt(distanceSq) * source->rolloff + 0.001f;
                }
                if (oldMin != source->minDistance) {
                    source->flags |= SOUND_CHANGED_DISTANCES;
                }
                if (source->state == 1 || source->culled) {
                    Play3D(source);
                    source->state = 0;
                } else {
                    Update3D(source);
                }
            }
        }
    } else {
        DAT_00569e70 = m_audible.m_count;
        int k = 0;
        for (node = m_audible.m_head; node; node = node->next) {
            SoundSource* source = node->data;
            float gain = 1.0f;
            Point3 position;
            const Matrix* matrix = &m_view;
            const Vector3* point = &source->position;
            Point3* result = &position;
            TRANSFORM_POINT();
            float oldMin = source->minDistance;
            source->minDistance = source->baseMinDistance;
            source->maxDistance = source->baseMaxDistance;
            double y = position.y, z = position.z;
            float distance = (float)sqrt(position.x * position.x + z * z + y * y) + 0.001f;
            float nearDistance = source->nearDistance;
            if (distance > nearDistance) {
                if (source->farDistance < distance) {
                    gain = 0.0f;
                } else {
                    gain = nearDistance / distance;
                }
            } else if (source->volume != 127) {
                source->minDistance = distance * source->rolloff + 0.001f;
            }
            if (source->minDistance != oldMin) {
                source->flags |= SOUND_CHANGED_DISTANCES;
            }
            DAT_00569e74[k++] = source;
            source->priority = gain + DAT_00500438[source->priorityClass & 0xf];
        }
        qsort(DAT_00569e74, DAT_00569e70, sizeof(SoundSource*), ComparePriority);
        int i;
        for (i = m_voices3DCount; i < DAT_00569e70; i++) {
            SoundSource* source = DAT_00569e74[i];
            Stop3D(source);
            if (source->loop) {
                source->culled = 1;
            }
        }
        for (i = 0; i < m_voices3DCount; i++) {
            SoundSource* source = DAT_00569e74[i];
            if (source->state == 1 || source->culled) {
                Play3D(source);
                source->state = 0;
            } else {
                Update3D(source);
            }
        }
    }
    m_volumeDirty = 0;
}

// FUNCTION: RALLYTROPHY 0x49a4a0
void T_56b0b0::SetListener(const Matrix& matrix)
{
    m_listener = matrix;
}

// FUNCTION: RALLYTROPHY 0x49a4c0
void T_56b0b0::SetListenerPosition(const Vector3& position)
{
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
}

// FUNCTION: RALLYTROPHY 0x49a4f0
// Opens a looping music stream.
void T_56b0b0::OpenStream(const char* name)
{
    if (m_disabled) {
        return;
    }
    if (m_stream) {
        CloseStream();
    }
    m_stream = AIL_open_stream(m_driver, name, 0x200000);
    if (m_stream) {
        AIL_set_stream_volume(m_stream, m_streamVolume);
        AIL_set_stream_loop_count(m_stream, 0);
    }
}

// FUNCTION: RALLYTROPHY 0x49a550
void T_56b0b0::CloseStream()
{
    if (!m_disabled && m_stream) {
        AIL_close_stream(m_stream);
        m_stream = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x49a580
void T_56b0b0::StartStream()
{
    if (!m_disabled && m_stream) {
        AIL_start_stream(m_stream);
    }
}

// FUNCTION: RALLYTROPHY 0x49a5a0
void T_56b0b0::SetStreamVolume(int volume)
{
    if (!m_disabled && volume != m_streamVolume) {
        m_streamVolume = volume;
        if (m_stream) {
            AIL_set_stream_volume(m_stream, volume);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x49a5e0
// Loads speech sample `index`, patching the current language's three-letter
// code into the file name ("..._eng.wav") in place.
void T_56b0b0::LoadSpeech(int index)
{
    if (!m_disabled) {
        char* name = DAT_00500328[index];
        int length = strlen(name);
        const char* language = GetLanguageInitials(GetLanguage());
        name[length - 7] = language[0];
        name[length - 6] = language[1];
        name[length - 5] = language[2];
        m_speech[index] = LoadSample(name);
    }
}

// FUNCTION: RALLYTROPHY 0x49a650
void T_56b0b0::ReleaseSpeech(int index)
{
    if (!m_disabled) {
        m_speech[index] = ReleaseSample(m_speech[index]);
    }
}

// FUNCTION: RALLYTROPHY 0x49a680
// Exact: m_speechPriority is volatile (include/sound.h), so its final store stays after push_back; the queued sample
// is a scalar local (the original keeps it in the dead `index` argument slot, no SpeechItem until push_back); the
// PopFront fakematch above keeps the two deque iterator ctors out of line.
// History: analysis/history/sound_queue_speech.md
// original: T_56b0b0::QueueSpeech
// Queues speech sample `index`. A lower priority than the queued speech is
// dropped; a higher one flushes the queue and stops the speech voice. *done
// is set once the sample starts (immediately when sound is disabled).
void T_56b0b0::QueueSpeech(int index, int priority, int* done)
{
    if (m_disabled) {
        if (done) {
            *done = 1;
        }
        return;
    }
    if (m_paused || m_voices.empty()) {
        return;
    }
    Sample* sample = m_speech[index];
    EnterCriticalSection(&m_lock);
    if (!m_speechQueue.empty() && priority < m_speechPriority) {
        LeaveCriticalSection(&m_lock);
        return;
    }
    if (priority > m_speechPriority) {
        for (; !m_speechQueue.empty(); PopFront(m_speechQueue)) {
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;
    }
    SpeechItem item;
    item.sample = sample;
    item.done = done;
    m_speechQueue.push_back(item);
    m_speechPriority = priority;
    PlayNextSpeech(0);
    LeaveCriticalSection(&m_lock);
}

// FUNCTION: RALLYTROPHY 0x49aa00
// original: FUN_0049aa00
// Stops the speech voice and empties the speech queue.
void T_56b0b0::StopSpeech()
{
    if (m_disabled) {
        return;
    }
    EnterCriticalSection(&m_lock);
    Voice* voice = &m_voices[0];
    AIL_stop_sample(voice->handle);
    voice->active = 0;
    while (m_speechQueue.size()) {
        m_speechQueue.pop_front();
    }
    m_speechPriority = 0;
    LeaveCriticalSection(&m_lock);
}

// FUNCTION: RALLYTROPHY 0x49ab20
// original: FUN_0049ab20
// Starts the next queued speech sample on voice 0 unless it is still playing.
void T_56b0b0::PlayNextSpeech(int lock)
{
    if (m_disabled || m_speechQueue.empty() || m_voices.empty()) {
        return;
    }
    if (lock) {
        EnterCriticalSection(&m_lock);
    }
    if (!m_speechQueue.empty()) {
        HSAMPLE statusHandle = m_voices[0].handle;
        Voice* voice = &m_voices[0];
        if (AIL_sample_status(statusHandle) != 4) {
            SpeechItem item = m_speechQueue.front();
            m_speechQueue.pop_front();
            if (item.done) {
                *item.done = 1;
            }
            if (voice->sample != item.sample) {
                AIL_set_sample_file(voice->handle, item.sample->data, 0);
            }
            HSAMPLE handle = voice->handle;
            AIL_set_sample_volume(handle, DAT_00501440 * 127 / 100);
            voice->sample = item.sample;
            voice->active = 1;
            voice->unk4 = 0;
            AIL_start_sample(handle);
        }
    }
    if (lock) {
        LeaveCriticalSection(&m_lock);
    }
}

// FUNCTION: RALLYTROPHY 0x49ad00
// SYMBOL: ?size@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@QBEIXZ
// std::vector<Voice>::size
typedef void Generated_49ad00();

// FUNCTION: RALLYTROPHY 0x49ad30
// SYMBOL: ??1?$List@PAUSoundSource@@@@QAE@XZ
// original: FUN_0049ad30
// List<SoundSource*>::~List (inline RemoveAll, then frees the recycled nodes)
typedef void Generated_49ad30();

// FUNCTION: RALLYTROPHY 0x49ada0
// SYMBOL: ??_GNode@?$ObjectList@PAUSample@@@@QAEPAXI@Z
// ObjectList<Sample*>::Node scalar deleting destructor
typedef void Generated_49ada0();


// FUNCTION: RALLYTROPHY 0x49adc0
// SYMBOL: ?insert@?$vector@UDeviceInfo@@V?$allocator@UDeviceInfo@@@std@@@std@@QAEXPAUDeviceInfo@@IABU3@@Z
// std::vector<DeviceInfo>::insert(it, n, x)
typedef void Generated_49adc0();

// FUNCTION: RALLYTROPHY 0x49b000
// SYMBOL: ?pop_front@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAEXXZ
// std::deque<SpeechItem>::pop_front
typedef void Generated_49b000();


// FUNCTION: RALLYTROPHY 0x49b090
// SYMBOL: ?insert@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@QAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::insert(it, n, x)
typedef void Generated_49b090();

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b380
// SYMBOL: ?_Buyback@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@IAEXXZ
// std::deque<SpeechItem>::_Buyback
typedef void Generated_49b380();

// FUNCTION: RALLYTROPHY 0x49b4d0
// SYMBOL: ?_Ucopy@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEPAUVoice@@PBU3@0PAU3@@Z
// std::vector<Voice>::_Ucopy
typedef void Generated_49b4d0();

// FUNCTION: RALLYTROPHY 0x49b510
// SYMBOL: ?_Ufill@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::_Ufill
typedef void Generated_49b510();

// Compiler-generated functions VC6 emits for this module (STL template
// instances and implicit members). They match as compiled; each marker names
// the exact COFF symbol, and the typedef under it only gives match.py a
// definition line to anchor on.

// Layout of the VC6 std::deque iterator (0x10 bytes); m_speechQueue starts with one.
struct DequeIterator {
    DequeIterator();
    SpeechItem* first;  // 0x0
    SpeechItem* last;   // 0x4
    SpeechItem* next;   // 0x8
    SpeechItem** map;   // 0xc
};

// FUNCTION: RALLYTROPHY 0x49b540
// original: FUN_0049b540
// Default constructor of the deque iterator (VC6 std::deque<SpeechItem>::const_iterator) that the
// T_56b0b0 constructor calls for m_speechQueue's first iterator.
DequeIterator::DequeIterator()
{
    first = 0;
    last = 0;
    next = 0;
    map = 0;
}

// FUNCTION: RALLYTROPHY 0x49b550
// SYMBOL: ??0const_iterator@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@PAUSpeechItem@@PAPAU3@@Z
// std::deque<SpeechItem>::const_iterator(ptr, map)
typedef void Generated_49b550();


// FUNCTION: RALLYTROPHY 0x49b570
// original: FUN_0049b570
void __fastcall Transpose3x3(Matrix& matrix)
{
    float t = matrix.m[0][1];
    matrix.m[0][1] = matrix.m[1][0];
    matrix.m[1][0] = t;
    t = matrix.m[0][2];
    matrix.m[0][2] = matrix.m[2][0];
    matrix.m[2][0] = t;
    t = matrix.m[1][2];
    matrix.m[1][2] = matrix.m[2][1];
    matrix.m[2][1] = t;
}


// FUNCTION: RALLYTROPHY 0x49b5a0
// SYMBOL: ?_Construct@std@@YAXPAUVoice@@ABU2@@Z
// std::_Construct<Voice>
typedef void Generated_49b5a0();



// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b5f0
// SYMBOL: ??1Sample@@QAE@XZ
// Sample::~Sample (implicit, destroys the name)
typedef void Generated_49b5f0();


