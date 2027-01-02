// The sound system: a wrapper around the Miles Sound System.
// Sample::~Sample (0x49b5f0) is implicit and placed after the pair at 0x49b5c0.
#include "rallytrophy.h"
#include "language.h"
#include <math.h>
#include "miles_sound.h"
#include "x87_xform.h"
#include "debug_log.h"
#include "dot_product.h"

extern int g_audibleSourceCount;     // 0x569e70: number of sources in g_audibleSources
extern SoundSource* g_audibleSources[]; // 0x569e74: audible 3D sources sorted by priority

// Must be an array for the match.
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
// The order of these definitions without initializer must stay for the match.
SoundSource* g_audibleSources[1024];  // 0x569e74: audible 3D sources sorted by priority
int g_audibleSourceCount;  // 0x569e70

int ComparePriority(const void* a, const void* b); // 0x498360: qsort comparator, descending priority

// Inverts a rotation + translation matrix in place.
static inline void InvertRigid(SceneTransform& matrix)
{
    float x = -DotZYX((const Vec3&)matrix.right, (const Vec3&)matrix.position);
    float y = -DotZYX((const Vec3&)matrix.up, (const Vec3&)matrix.position);
    float z = -DotZYX((const Vec3&)matrix.forward, (const Vec3&)matrix.position);
    matrix.position.x = x;
    matrix.position.y = y;
    matrix.position.z = z;
    matrix.Transpose3x3();
}

// qsort comparator: orders 3D sources by descending priority.
// FUNCTION: RALLYTROPHY 0x498360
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
// History: analysis/history/sound_ctor.md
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
    m_listener.SetIdentity();
    m_position.Clear();
    m_velocity.Clear();
    Startup();
    InitializeCriticalSection(&m_lock);
    m_volume = 0x7f;
    m_volumeDirty = 1;
}

// Implicit members and STL instances of the constructor.

// FUNCTION: RALLYTROPHY 0x4985b0
// SYMBOL: ??1?$queue@USpeechItem@@V?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@@std@@QAE@XZ
// std::queue<SpeechItem>::~queue (constructor unwind), implicit

// FUNCTION: RALLYTROPHY 0x498650
// History: analysis/history/sound_dtor.md
SoundSystem::~SoundSystem()
{
    Shutdown();
    DeleteCriticalSection(&m_lock);
}

// Starts Miles and lists the 3D providers after a leading "No Sound" entry.
// FUNCTION: RALLYTROPHY 0x498860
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

// Opens the digital driver and the wanted 3D provider (falling back to the default one). Returns the provider used, or
// 0 if there is no sound output. For "No Sound" it only disables the output and returns `wanted`.
// FUNCTION: RALLYTROPHY 0x4989c0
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
            DEBUG_LOG("miles guessed wrong window");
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

// Allocates up to the requested number of 2D and 3D sample handles and keeps the counts actually obtained.
// FUNCTION: RALLYTROPHY 0x498b20
// History: analysis/history/sound.md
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
        DEBUG_LOG("%i 3d handles allocated", m_voices3DCount);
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

// The 1.00 build logs at six places in LoadSample. The compiled-out DEBUG_LOG calls must stay for the match.
// fakematch: the macro's spelling is a guess (`1 ? (void)0 : DebugLog` and `if (0) DebugLog` give other _Eos choices).

// Returns the loaded sample with this name (adding a reference), or loads it. Miles decompresses ADPCM and MP3.
// Throws on a missing file or an unknown format.
// `sample->name = name; sample->refs = 1;` must stay before `message` for the match.
// FUNCTION: RALLYTROPHY 0x498ec0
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

// Drops one reference and frees the sample when none remain. Returns the sample if it is still referenced, otherwise 0.
// FUNCTION: RALLYTROPHY 0x499340
// History: analysis/history/sound_release_sample.md
Sample* SoundSystem::ReleaseSample(Sample* sample)
{
    if (!sample) {
        return 0;
    }
    sample->refs--;
    Sample* result = sample;
    if (sample->refs <= 0) {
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
        // fakematch: 2026-12-25: a second name for m_samples; without it 404 bytes instead of 402. A find-and-delete
        // member of List would match too, but only this function would use it.
        List<Sample*>& samples = m_samples;
        List<Sample*>::Node* node = samples.Find(sample);
        if (node) {
            samples.DeleteNode(node);
        }
        result = 0;
    }
    return result;
}

// Miles end-of-sample callback for 2D voices.
// FUNCTION: RALLYTROPHY 0x4994e0
static void __stdcall OnSampleEndCallback(HSAMPLE handle)
{
    if (g_soundSystem) {
        g_soundSystem->OnSampleEnd(handle);
    }
}

// Miles end-of-sample callback for 3D voices.
// FUNCTION: RALLYTROPHY 0x499500
static void __stdcall On3DSampleEndCallback(H3DSAMPLE handle)
{
    if (g_soundSystem) {
        g_soundSystem->On3DSampleEnd(handle);
    }
}

// Marks the voice of a finished 2D sample as free. Voice 0 plays queued speech: when it ends, the next item starts.
// FUNCTION: RALLYTROPHY 0x499520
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

// Plays a 2D source on its voice, or on a free voice other than the speech voice 0 (preferring one that already holds
// the source's sample).
// FUNCTION: RALLYTROPHY 0x4995d0
// History: analysis/history/sound_play.md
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

// Plays a 3D source on its voice or on a free 3D voice, positioned in listener space (m_view).
// FUNCTION: RALLYTROPHY 0x499770
// History: analysis/history/sound_play3d.md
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
    X87Xform(&position.x, &source->position.x, m_view.m);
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

// Pushes changed parameters of a playing 3D source to its voice.
// FUNCTION: RALLYTROPHY 0x499a10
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
                X87Xform(&unused.x, &source->position.x, m_view.m);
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
            X87Xform(&position.x, &source->position.x, m_view.m);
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

// Registers a source for updates; does nothing if it is registered already. Throws if an unregistered 3D source is in
// the list already.
// FUNCTION: RALLYTROPHY 0x499ce0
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
    DEBUG_LOG("release sound");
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
    DEBUG_LOG("release ok");
    source->voice = -1;
}

// Runs one step per frame: takes over the listener's view, then plays, stops and updates the sources. When more 3D
// sources are audible than there are voices, they are sorted by priority and the rest is stopped.
// FUNCTION: RALLYTROPHY 0x499f80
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
    // The position must be copied with the row's operator= for the match.
    m_view.position = m_position;
    InvertRigid(m_view);
    m_audible.RemoveAll();
    List<SoundSource*>::Node* node;
    for (node = m_sources3D.Head(); node; node = node->Next()) {
        SoundSource* source = node->Data();
        if (source->request == 1 || source->playing || source->culled) {
            m_audible.AddTail(source);
        }
        if (source->request == 2) {
            Stop3D(source);
            source->request = 0;
        }
    }
    if (m_paused) {
        return;
    }
    if (m_audible.Count() <= m_voices3DCount) {
        for (node = m_audible.Head(); node; node = node->Next()) {
            SoundSource* source = node->Data();
            Vec3 position;
            X87Xform(&position.x, &source->position.x, m_view.m);
            float distanceSq = position.x * position.x + position.z * position.z + position.y * position.y;
            if (distanceSq > source->farDistance * source->farDistance) {
                if (!source->culled) {
                    Stop3D(source);
                }
                if (source->loop) {
                    source->culled = 1;
                }
                source->request = 0;
            } else {
                float oldMin = source->minDistance;
                source->minDistance = source->baseMinDistance;
                source->maxDistance = source->baseMaxDistance;
                if (distanceSq < source->nearDistance * source->nearDistance && source->volume != 127) {
                    source->minDistance = (float)sqrt(distanceSq) * source->volumeScale + 0.001f;
                }
                if (oldMin != source->minDistance) {
                    source->flags |= SOUND_CHANGED_DISTANCES;
                }
                if (source->request == 1 || source->culled) {
                    Play3D(source);
                    source->request = 0;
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
            X87Xform(&position.x, &source->position.x, m_view.m);
            float oldMin = source->minDistance;
            source->minDistance = source->baseMinDistance;
            source->maxDistance = source->baseMaxDistance;
            float distance = position.Length() + 0.001f;
            float nearDistance = source->nearDistance;
            if (distance > nearDistance) {
                if (source->farDistance < distance) {
                    gain = 0.0f;
                } else {
                    gain = nearDistance / distance;
                }
            } else if (source->volume != 127) {
                source->minDistance = distance * source->volumeScale + 0.001f;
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
            if (source->request == 1 || source->culled) {
                Play3D(source);
                source->request = 0;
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
    m_position = position;
}

// Opens a looping music stream.
// FUNCTION: RALLYTROPHY 0x49a4f0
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

// Loads speech sample `index`, patching the current language's three-letter code into the file name ("..._eng.wav") in
// place.
// FUNCTION: RALLYTROPHY 0x49a5e0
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

// Queues speech sample `index`. A lower priority than the queued speech is dropped; a higher one flushes the queue and
// stops the speech voice. Sets *started once the sample starts (immediately when sound is disabled).
// FUNCTION: RALLYTROPHY 0x49a680
// History: analysis/history/sound_queue_speech.md
void SoundSystem::QueueSpeech(int index, int priority, int* started)
{
    if (m_disabled) {
        if (started) {
            *started = 1;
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
        while (!m_speechQueue.empty()) {
            m_speechQueue.pop();
        }
        Voice* voice = &m_voices[0];
        AIL_stop_sample(voice->handle);
        voice->active = 0;
    }
    m_speechQueue.push(SpeechItem(sample, started));
    m_speechPriority = priority;
    PlayNextSpeech(0);
    LeaveCriticalSection(&m_lock);
}

// Stops the speech voice and empties the speech queue.
// FUNCTION: RALLYTROPHY 0x49aa00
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
        m_speechQueue.pop();
    }
    m_speechPriority = 0;
    LeaveCriticalSection(&m_lock);
}

// Starts the next queued speech sample on voice 0 unless it is still playing. lock = 0: the caller already holds the
// lock.
// FUNCTION: RALLYTROPHY 0x49ab20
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
            m_speechQueue.pop();
            if (item.started) {
                *item.started = 1;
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
// List<SoundSource*>::~List (inline RemoveAll, then frees the recycled nodes)

// FUNCTION: RALLYTROPHY 0x49ada0
// SYMBOL: ??_GNode@?$List@PAUSample@@@@QAEPAXI@Z
// List<Sample*>::Node scalar deleting destructor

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

// STL instances and implicit members; each marker names the COFF symbol.

// FUNCTION: RALLYTROPHY 0x49b540
// SYMBOL: ??0const_iterator@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@XZ
// std::deque<SpeechItem>::const_iterator(), which the SoundSystem constructor calls for m_speechQueue's first iterator.

// FUNCTION: RALLYTROPHY 0x49b550
// SYMBOL: ??0const_iterator@?$deque@USpeechItem@@V?$allocator@USpeechItem@@@std@@@std@@QAE@PAUSpeechItem@@PAPAU3@@Z
// std::deque<SpeechItem>::const_iterator(ptr, map)

// FUNCTION: RALLYTROPHY 0x49b570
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

// Implicit member.

// FUNCTION: RALLYTROPHY 0x49b5f0
// SYMBOL: ??1Sample@@QAE@XZ
// Sample::~Sample (implicit, destroys the name)
