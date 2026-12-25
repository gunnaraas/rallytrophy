// 2026-12-14 (iteration 173): Sample::~Sample 0x49b5f0 is an implicit COMDAT placed after the pair 0x49b5c0; not split.
// SoundSystem (0x4982c0-0x49b630): Miles Sound System wrapper.
// 2026-12-14: one TU with the former sound_ctor/_generated/_load_sample/_play/_play3d/_queue_speech/_release_sample/_update
// files: their functions interleave with this file's in the original's address order (0x498360..0x49b5f0, all of
// them). sound_dtor.cpp (0x4985b0, 0x49ada0, 0x49b000) stays apart: it needs the SOUND_DEVICELIST_TWIN layout of sound.h.
// 2026-12-14 (later): sound_dtor.cpp merged too (0x498650, 0x4985b0, 0x49ada0, 0x49b000); the twin layout is gone, sound.h's DeviceList
// (vector<DeviceInfo> with a derived destructor body) keeps ~vector's _Destroy out of line for every function.
#include "rallytrophy.h"
#include <math.h>
#include "sound_transform.h"
#include "raw_vec3.h"
// SoundSystem::SoundSystem (0x4983a0): Miles Sound System wrapper constructor.
// SoundSystem::LoadSample (0x498ec0): Miles Sound System wrapper.
#include "debug_log.h"

// 2026-12-25 (iteration 350): private to this file; were in include/sound.h. Previous lines: commit 136fa465.
extern int g_audibleSourceCount;     // number of sources in DAT_00569e74 [0x569e70]
extern SoundSource* g_audibleSources[]; // audible 3D sources sorted by priority [0x569e74]

// 2026-12-24 (iteration 345): an array: it lies in front of the table, while the literals of this file follow it.
static char s_noSound[] = "No Sound";  // 0x50031c
char* g_speechFiles[68] = {   // 0x500328
    "data/speech/left1_eng.wav",
    "data/speech/left2_eng.wav",
    "data/speech/left3_eng.wav",
    "data/speech/left4_eng.wav",
    "data/speech/left5_eng.wav",
    "data/speech/lefthairpin_eng.wav",
    "data/speech/leftturn_eng.wav",
    "data/speech/rightone_eng.wav",
    "data/speech/righttwo_eng.wav",
    "data/speech/rightthree_eng.wav",
    "data/speech/rightfour_eng.wav",
    "data/speech/rightfive_eng.wav",
    "data/speech/righthairpin_eng.wav",
    "data/speech/rightturn_eng.wav",
    "data/speech/tightens_eng.wav",
    "data/speech/opens_eng.wav",
    "data/speech/straight_eng.wav",
    "data/speech/careful_eng.wav",
    "data/speech/carefulbridge_eng.wav",
    "data/speech/carefultunnel_eng.wav",
    "data/speech/jump_eng.wav",
    "data/speech/jumpmaybe_eng.wav",
    "data/speech/caution_eng.wav",
    "data/speech/cautionrocks_eng.wav",
    "data/speech/cautionditch_eng.wav",
    "data/speech/cautionlogs_eng.wav",
    "data/speech/cautionpost_eng.wav",
    "data/speech/dontcut_eng.wav",
    "data/speech/dontcutrocks_eng.wav",
    "data/speech/dontcutditch_eng.wav",
    "data/speech/dontcutlogs_eng.wav",
    "data/speech/dontcutpost_eng.wav",
    "data/speech/321go_eng.wav",
    "data/speech/finish_eng.wav",
    "data/speech/didthe_eng.wav",
    "data/speech/howdid_eng.wav",
    "data/speech/ohno_eng.wav",
    "data/speech/better_eng.wav",
    "data/speech/not_eng.wav",
    "data/speech/notbad_eng.wav",
    "data/speech/couldhave_eng.wav",
    "data/speech/yournot_eng.wav",
    "data/speech/notoobad2_eng.wav",
    "data/speech/nice_eng.wav",
    "data/speech/pretty_eng.wav",
    "data/speech/waytoofast_eng.wav",
    "data/speech/wow_eng.wav",
    "data/speech/ouch2_eng.wav",
    "data/speech/arethose_eng.wav",
    "data/speech/dontruin_eng.wav",
    "data/speech/letschange_eng.wav",
    "data/speech/letsstick_eng.wav",
    "data/speech/please_eng.wav",
    "data/speech/stop_eng.wav",
    "data/speech/takeiteasy_eng.wav",
    "data/speech/ahmy_eng.wav",
    "data/speech/ouch_eng.wav",
    "data/speech/ok_eng.wav",
    "data/speech/nexttime_eng.wav",
    "data/speech/gogo2_eng.wav",
    "data/speech/thisisnot_eng.wav",
    "data/speech/letsgo2_eng.wav",
    "data/speech/slam_eng.wav",
    "data/speech/okthistime_eng.wav",
    "data/speech/watchout_eng.wav",
    "data/speech/watchoutanimal2_eng.wav",
    "data/speech/sweet_eng.wav",
    "data/speech/windscreen_eng.wav",
};
float g_priorityBias[16] = {   // 0x500438
    0.0f, 0.001f, 0.002f, 0.003f, 0.004f, 0.005f, 0.006f, 0.007f,
    0.008f, 0.009f, 0.01f, 0.011f, 0.012f, 0.013f, 0.014f, 0.015f,
};
int g_speakerTypes[4] = {   // 0x500478: Miles speaker type per Settings::speakers
    0, // AIL_3D_2_SPEAKER
    1, // AIL_3D_HEADPHONE
    2, // AIL_3D_SURROUND
    3, // AIL_3D_4_SPEAKER
};
// 2026-12-24 (iteration 345): the definitions without initialiser in the original's order: with a precompiled header the compiler lays them out
// from the last to the first. Previous lines: commit e4b59d99.
SoundSource* g_audibleSources[1024];  // 0x569e74: audible 3D sources sorted by priority
int g_audibleSourceCount;  // 0x569e70
// SoundSystem::~SoundSystem (0x498650): Miles Sound System wrapper destructor.
// SoundSystem::ReleaseSample (0x499340): Miles Sound System wrapper.
// SoundSystem::Play (0x4995d0): Miles Sound System wrapper.
// SoundSystem::Play3D (0x499770): Miles Sound System wrapper.
// SoundSystem::Update (0x499f80): Miles Sound System wrapper.
// SoundSystem::QueueSpeech (0x49a680): Miles Sound System wrapper.
// Compiler-generated helper entries identified in the Sound module.

// Element access of the listener matrix (row, column); the vector has its own operator[] (2026-12-25, iteration 355).
static inline float& At(SceneTransform& m, int r, int c) { return m.m[r * 4 + c]; }

// Rows 1-3 of the identity.
static inline void SetIdentityRows(SceneTransform& m)
{
    m.m[4] = m.m[6] = m.m[7] = 0.0f;
    m.m[8] = m.m[9] = m.m[11] = 0.0f;
    m.m[12] = m.m[13] = m.m[14] = 0.0f;
    m.m[5] = m.m[10] = m.m[15] = 1.0f;
}

int ComparePriority(const void* a, const void* b); // 0x498360 (sound.cpp), qsort comparator, descending priority

// 2026-12-25 (iteration 350): the points in listener space of Update are RawVec3 (Point3 was a second declaration of it). Previous lines: commit 136fa465.
// LEAD (2026-12-25, iteration 350): Vector3, as in Play3D and Update3D: no EH frame either, but its destructor is one more inline site per loop: the last NegatedDot
// of InvertRigid is a call then (4 bytes short); with two sites less in the loops the function is 92 bytes too long.

// 2026-12-25 (iteration 355): they are Vec3 now: with NegatedDot __forceinline their destructors cost it nothing. Previous lines: commit 97095b5e.

// Negated dot product of a rotation row and the translation row (one translation term of the rigid inverse).
static __forceinline float NegatedDot(const float* row, const float* translation)
{
    return -(translation[2] * row[2] + translation[1] * row[1] + translation[0] * row[0]);
}

// Inverts a rotation + translation matrix in place (inlined in Update). Each dot product is summed from the
// z term down (the original's x87 order; one-expression sums are reordered by VC6 whatever their spelling).
// 2026-12-22 (iteration 306): the dot products go through NegatedDot and both translation writes (here and Update's
// m_position copy) through a row pointer: 60 -> 6 differing. Previous lines: commit b939dcff.
// 2026-12-22 (iteration 307): the inverse's translation is written through matrix.m[3][i] and the dot product names the translation
// first: 6 -> 0 differing. Traced: written through a float* row, m[3][2] shares its alias key (offset 8) with the read of
// row[2] of x's dot product, and that false edge keeps the store below `fmul [ebx+8]`. Previous lines: commit 75f23497.
static inline void InvertRigid(SceneTransform& matrix)
{
    float y = NegatedDot(&matrix.m[4], &matrix.m[12]);
    float z = NegatedDot(&matrix.m[8], &matrix.m[12]);
    float x = NegatedDot(matrix.m, &matrix.m[12]);
    matrix.m[12] = x;
    matrix.m[13] = y;
    matrix.m[14] = z;
    matrix.Transpose3x3();
}

// ObjectList::AddTail expanded in place, as Update's original does. Update has no EH frame, and the real
// `new Node` (Node has a dtor, so it needs EH states) is refused for inlining here: a raw operator new plus
// the ctor stores behind the null check gives the same bytes without EH.
static __forceinline void AddTailInline(List<SoundSource*>& list, SoundSource* item)
{
    List<SoundSource*>::Node* node;
    if (!list.m_free) {
        node = (List<SoundSource*>::Node*)operator new(sizeof(*node));
        node = node ? (node->next = node->prev = 0, node->data = 0, node) : 0;
    } else {
        node = list.m_free;
        List<SoundSource*>::Node* next = node->next;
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
SoundSystem::SoundSystem()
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
    // LEAD (2026-12-25, iteration 355): m_listener.SetIdentity() with both vectors = Vec3(0, 0, 0) is 4 of 515 bytes off: only the order of the
    // six vector stores (the original writes z, y, x, as x = y = z = 0 does; written so, two inline sites are missing: 521 bytes).
    At(m_listener, 0, 1) = At(m_listener, 0, 2) = At(m_listener, 0, 3) = 0.0f;
    At(m_listener, 0, 0) = 1.0f;
    m_position[0] = m_position[1] = m_position[2] = 0.0f;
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

// FUNCTION: RALLYTROPHY 0x498650
// original: T_56b0b0::~T_56b0b0
// m_devices is a DeviceList twin (sound.h) whose destructor keeps Destroy() out of line.
// History: analysis/history/sound_dtor.md
SoundSystem::~SoundSystem()
{
    Shutdown();
    DeleteCriticalSection(&m_lock);
}


// FUNCTION: RALLYTROPHY 0x498860
// Starts Miles and lists the 3D providers after a leading "No Sound" entry.
void SoundSystem::Startup()
{
    AIL_set_redist_directory("SndDrivers");
    SoundStaticInitializer();
    AIL_startup();
    m_devices.resize(0);
    m_default = 0;
    HPROENUM next = 0;
    DeviceInfo info;
    info.provider = 0;
    info.name = s_noSound;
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
void SoundSystem::Shutdown()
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
DeviceInfo* SoundSystem::OpenOutput(int rate, int bits, int channels, int voices, int voices3D, DeviceInfo* wanted, int speakers)
{
    m_rate = rate;
    m_bits = bits;
    m_channels = channels;
    m_voicesCount = voices;
    m_voices3DCount = voices3D;
    m_speakers = speakers;
    if (wanted && strcmp(wanted->name, s_noSound) == 0) {
        m_disabled = true;
        return wanted;
    }
    m_disabled = false;
    m_driver = AIL_open_digital_driver(rate, bits, channels, 0);
    if (m_driver) {
        BinkSetSoundSystem(BinkOpenMiles, (unsigned long)m_driver);
        if (AIL_HWND() != g_gameWindow) {
            AIL_set_DirectSound_HWND(m_driver, g_gameWindow);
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
            AIL_set_3D_speaker_type(m_provider, g_speakerTypes[speakers]);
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
void SoundSystem::AllocateVoices()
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
void SoundSystem::ReleaseVoices()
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
Sample* SoundSystem::LoadSample(const char* name)
{
    DEBUG_LOG("load sample: %s", name);
    for (List<Sample*>::Node* node = m_samples.m_head; node; node = node->next) {
        Sample* sample = node->data;
        if (stricmp(sample->name.c_str(), name) == 0) {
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
Sample* SoundSystem::ReleaseSample(Sample* sample)
{
    if (!sample) {
        return 0;
    }
    // fakematch (resolved 2026-12-24, iteration 340: an ordinary named count): refs temp read through the argument before `result` exists (VC6 ranks it into edi); the local head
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
        // fakematch (resolved 2026-12-24, iteration 340): ObjectList::Remove itself; the list by reference keeps its head in a register, as in
        // the original. Previous lines: commit 2e8ec187.
        List<Sample*>& samples = m_samples;
        List<Sample*>::Node* node = samples.Find(sample);
        if (node) {
            delete node->data;
            samples.Remove(node);
        }
        result = 0;
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4994e0
// Miles end-of-sample callback for 2D voices.
static void __stdcall OnSampleEndCallback(HSAMPLE handle)
{
    if (g_soundSystem) {
        g_soundSystem->OnSampleEnd(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x499500
// Miles end-of-sample callback for 3D voices.
static void __stdcall On3DSampleEndCallback(H3DSAMPLE handle)
{
    if (g_soundSystem) {
        g_soundSystem->On3DSampleEnd(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x499520
// Voice 0 plays queued speech: when it ends, the next item starts.
void SoundSystem::OnSampleEnd(HSAMPLE handle)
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
void SoundSystem::On3DSampleEnd(H3DSAMPLE handle)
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
void SoundSystem::SetVolume(int volume)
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
void SoundSystem::Play(SoundSource* source)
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
void SoundSystem::Stop(SoundSource* source)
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
void SoundSystem::Play3D(SoundSource* source)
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
    Vec3 position;
    const SceneTransform* matrix = &m_view;
    const Vec3* point = &source->position;
    Vec3* result = &position;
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
void SoundSystem::Stop3D(SoundSource* source)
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
void SoundSystem::Update3D(SoundSource* source)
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
                Vec3 unused;
                const SceneTransform* matrix = &m_view;
                const Vec3* point = &source->position;
                Vec3* result = &unused;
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
            Vec3 position;
            const SceneTransform* matrix = &m_view;
            const Vec3* point = &source->position;
            Vec3* result = &position;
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
void SoundSystem::AddSource(SoundSource* source)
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
void SoundSystem::RemoveSource(SoundSource* source)
{
    if (!source) {
        return;
    }
    if (source->registered) {
        source->registered = false;
        if (source->is3D) {
            Stop3D(source);
            m_sources3D.RemoveItem(source);
        } else {
            Stop(source);
            m_sources.RemoveItem(source);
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

// FUNCTION: RALLYTROPHY 0x499f80
// 2026-12-22 (iteration 307): exact. The two changes are described above InvertRigid.
// Previous lines: commit 75f23497.
// History: analysis/history/sound.md
void SoundSystem::Update()
{
    if (m_disabled) {
        return;
    }
    if (m_volumeDirty) {
        AIL_set_digital_master_volume(m_driver, m_volume);
    }
    PlayNextSpeech(1);
    m_view = m_listener;
    // fakematch (resolved 2026-12-24, iteration 338): the copy is an inline helper, whose stores have those edges. Previous lines: commit 4b5812f9.
    // Was: 2026-12-22 (iteration 307) the row pointer (InvertRigid writes matrix.m[3][i] directly) gives the store of [2] the alias
    // edge that keeps the inlined read of m[1][2] below it, as in the original; m_view.m[3][i] here: 128 differing lines.
    m_view.position = m_position;
    // 2026-12-25 (iteration 355): the copy is the row's operator=. Previous lines: commit 97095b5e.
    InvertRigid(m_view);
    // fakematch: 2026-12-24 (iteration 343): Remove stays a call here because its budget share is 151 (it needs 152): twelve accessor sites
    // (Head, Next, Data, Count) follow (one more or less and it is expanded, or NegatedDot is not) and the two unbraced statements below take 2 nodes each. Was a RemoveNode view: commit 8124cf5a.
    m_audible.RemoveAll();
    List<SoundSource*>::Node* node;
    for (node = m_sources3D.Head(); node; node = node->Next()) {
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
    if (m_audible.Count() <= m_voices3DCount) {
        for (node = m_audible.Head(); node; node = node->Next()) {
            SoundSource* source = node->Data();
            Vec3 position;
            const SceneTransform* matrix = &m_view;
            const Vec3* point = &source->position;
            Vec3* result = &position;
            TRANSFORM_POINT();
            float distanceSq = position.x * position.x + position.z * position.z + position.y * position.y;
            if (distanceSq > source->farDistance * source->farDistance) {
                if (!source->culled)
                    Stop3D(source);
                if (source->loop)
                    source->culled = 1;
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
        g_audibleSourceCount = m_audible.Count();
        int k = 0;
        for (node = m_audible.Head(); node; node = node->Next()) {
            SoundSource* source = node->Data();
            float gain = 1.0f;
            Vec3 position;
            const SceneTransform* matrix = &m_view;
            const Vec3* point = &source->position;
            Vec3* result = &position;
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
            g_audibleSources[k++] = source;
            source->priority = gain + g_priorityBias[source->priorityClass & 0xf];
        }
        qsort(g_audibleSources, g_audibleSourceCount, sizeof(SoundSource*), ComparePriority);
        int i;
        for (i = m_voices3DCount; i < g_audibleSourceCount; i++) {
            SoundSource* source = g_audibleSources[i];
            Stop3D(source);
            if (source->loop) {
                source->culled = 1;
            }
        }
        for (i = 0; i < m_voices3DCount; i++) {
            SoundSource* source = g_audibleSources[i];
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
void SoundSystem::SetListener(const SceneTransform& matrix)
{
    m_listener = matrix;
}

// FUNCTION: RALLYTROPHY 0x49a4c0
void SoundSystem::SetListenerPosition(const Vec3& position)
{
    m_position.x = position.x;
    m_position.y = position.y;
    m_position.z = position.z;
}

// FUNCTION: RALLYTROPHY 0x49a4f0
// Opens a looping music stream.
void SoundSystem::OpenStream(const char* name)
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
void SoundSystem::CloseStream()
{
    if (!m_disabled && m_stream) {
        AIL_close_stream(m_stream);
        m_stream = 0;
    }
}

// FUNCTION: RALLYTROPHY 0x49a580
void SoundSystem::StartStream()
{
    if (!m_disabled && m_stream) {
        AIL_start_stream(m_stream);
    }
}

// FUNCTION: RALLYTROPHY 0x49a5a0
void SoundSystem::SetStreamVolume(int volume)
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
void SoundSystem::LoadSpeech(int index)
{
    if (!m_disabled) {
        char* name = g_speechFiles[index];
        int length = strlen(name);
        const char* language = GetLanguageInitials(GetLanguage());
        name[length - 7] = language[0];
        name[length - 6] = language[1];
        name[length - 5] = language[2];
        m_speech[index] = LoadSample(name);
    }
}

// FUNCTION: RALLYTROPHY 0x49a650
void SoundSystem::ReleaseSpeech(int index)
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
void SoundSystem::QueueSpeech(int index, int priority, int* done)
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
void SoundSystem::StopSpeech()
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
void SoundSystem::PlayNextSpeech(int lock)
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
            AIL_set_sample_volume(handle, g_volumes.speech * 127 / 100);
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

// FUNCTION: RALLYTROPHY 0x49ad30
// SYMBOL: ??1?$List@PAUSoundSource@@@@QAE@XZ
// original: FUN_0049ad30
// List<SoundSource*>::~List (inline RemoveAll, then frees the recycled nodes)

// FUNCTION: RALLYTROPHY 0x49ada0
// SYMBOL: ??_GNode@?$List@PAUSample@@@@QAEPAXI@Z
// ObjectList<Sample*>::Node scalar deleting destructor


// FUNCTION: RALLYTROPHY 0x49adc0
// SYMBOL: ?insert@?$vector@UDeviceInfo@@V?$allocator@UDeviceInfo@@@std@@@std@@QAEXPAUDeviceInfo@@IABU3@@Z
// std::vector<DeviceInfo>::insert(it, n, x)

// FUNCTION: RALLYTROPHY 0x49b000
// SYMBOL: ?pop_front@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAEXXZ
// std::deque<SpeechItem>::pop_front


// FUNCTION: RALLYTROPHY 0x49b090
// SYMBOL: ?insert@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@QAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::insert(it, n, x)

// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b380
// SYMBOL: ?_Buyback@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@IAEXXZ
// std::deque<SpeechItem>::_Buyback

// FUNCTION: RALLYTROPHY 0x49b4d0
// SYMBOL: ?_Ucopy@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEPAUVoice@@PBU3@0PAU3@@Z
// std::vector<Voice>::_Ucopy

// FUNCTION: RALLYTROPHY 0x49b510
// SYMBOL: ?_Ufill@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::_Ufill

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
// SoundSystem constructor calls for m_speechQueue's first iterator.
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


// FUNCTION: RALLYTROPHY 0x49b570
// original: FUN_0049b570
// 2026-12-24 (iteration 348): was the free __fastcall Transpose3x3(Matrix&). Previous form: commit 2a3bc3cb.
void SceneTransform::Transpose3x3()
{
    float t = m[1];
    m[1] = m[4];
    m[4] = t;
    t = m[2];
    m[2] = m[8];
    m[8] = t;
    t = m[6];
    m[6] = m[9];
    m[9] = t;
}


// FUNCTION: RALLYTROPHY 0x49b5a0
// SYMBOL: ?_Construct@std@@YAXPAUVoice@@ABU2@@Z
// std::_Construct<Voice>



// Compiler-generated functions emitted by this function (STL / implicit members).

// FUNCTION: RALLYTROPHY 0x49b5f0
// SYMBOL: ??1Sample@@QAE@XZ
// Sample::~Sample (implicit, destroys the name)
