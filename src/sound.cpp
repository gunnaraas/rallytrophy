// Sound system T_56b0b0 (0x4982c0-0x49b630): Miles Sound System wrapper.
#include "rallytrophy.h"
#include <math.h>
#include "sound_transform.h"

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
DeviceInfo* T_56b0b0::FUN_004989c0(int rate, int bits, int channels, int voices, int voices3D, DeviceInfo* wanted, int speakers)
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
// Volatile field clears preserve their order before each voice-count test.
// Allocates up to the requested number of 2D and 3D sample handles and keeps
// the counts actually obtained.
void T_56b0b0::AllocateVoices()
{
    int i;
    if (m_driver) {
        Voice voice;
        *(volatile int*)&voice.owner = 0;
        *(volatile int*)&voice.sample = 0;
        *(volatile int*)&voice.unk4 = 0;
        *(volatile int*)&voice.active = 0;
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
        *(volatile int*)&voice.owner = 0;
        *(volatile int*)&voice.sample = 0;
        *(volatile int*)&voice.unk4 = 0;
        *(volatile int*)&voice.active = 0;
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

// FUNCTION: RALLYTROPHY 0x499720
void T_56b0b0::Stop(SoundSource* source)
{
    if (!source || m_disabled) {
        return;
    }
    if (source->voice != -1) {
        if (m_voices[source->voice].active) {
            m_voices[source->voice].active = 0;
            AIL_stop_sample(m_voices[source->voice].handle);
        }
    }
    source->playing = 0;
}

// FUNCTION: RALLYTROPHY 0x4999c0
void T_56b0b0::Stop3D(SoundSource* source)
{
    if (m_disabled) {
        return;
    }
    if (source->voice != -1) {
        if (m_voices3D[source->voice].active) {
            m_voices3D[source->voice].active = 0;
            AIL_stop_3D_sample((H3DSAMPLE)m_voices3D[source->voice].handle);
        }
    }
    source->playing = 0;
    source->culled = 0;
}

// FUNCTION: RALLYTROPHY 0x499a10
// The original clears the three flag groups with separate load/and/store steps; VC6 merges them into one
// mask unless the flags are written through a volatile reference (2026-12-03: exact that way).
// original: FUN_00499a10
// Pushes changed parameters of a playing 3D source to its voice.
void T_56b0b0::Update3D(SoundSource* source)
{
    if (m_disabled) {
        return;
    }
    if (source->voice != -1) {
        Voice* voice = &m_voices3D[source->voice];
        if (voice->active) {
            SoundFlags flags = source->flags;
            if (flags.changedFile) {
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
                *(volatile int*)&source->playing = 1; // fakematch: keeps the store before the reload of this
            }
            if (m_volumeDirty) {
                AIL_set_3D_sample_volume((H3DSAMPLE)voice->handle, m_volume);
            }
            if (flags.changed & 2) {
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
            if (flags.changed3D & 1) {
                AIL_set_3D_sample_distances(handle, source->maxDistance, source->minDistance);
            }
            if (flags.changed3D & 4) {
                AIL_set_3D_velocity_vector((H3DSAMPLE)voice->handle, source->velocity.x * 0.001f,
                                           source->velocity.y * 0.001f, source->velocity.z * 0.001f);
            }
            AIL_update_3D_position((H3DSAMPLE)voice->handle, 0.0f);
        }
    }
    volatile SoundFlags& clear = source->flags; // fakematch: the original clears each group with its own load/and/store
    clear.changedFile = 0;
    clear.changed = 0;
    clear.changed3D = 0;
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
        const char* language = FUN_00405360(FUN_00405390());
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

// FUNCTION: RALLYTROPHY 0x49aa00
// original: FUN_0049aa00
// Keep these state writes sequenced like the shipped code.
// Stops the speech voice and empties the speech queue.
void T_56b0b0::StopSpeech()
{
    if (m_disabled) {
        return;
    }
    EnterCriticalSection(&m_lock);
    Voice* voice = &m_voices[0];
    AIL_stop_sample(voice->handle);
    *(volatile int*)&voice->active = 0;
    while (m_speechQueue.size()) {
        m_speechQueue.pop_front();
    }
    *(volatile int*)&m_speechPriority = 0;
    LeaveCriticalSection(&m_lock);
}

// FUNCTION: RALLYTROPHY 0x49ab20
// original: FUN_0049ab20
// Volatile `unk4` reset preserves the original start-sample push ordering.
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
            *(volatile int*)&voice->unk4 = 0;
            AIL_start_sample(handle);
        }
    }
    if (lock) {
        LeaveCriticalSection(&m_lock);
    }
}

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

// FUNCTION: RALLYTROPHY 0x49ad00
// SYMBOL: ?size@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@QBEIXZ
// std::vector<Voice>::size
typedef void Generated_49ad00();

// FUNCTION: RALLYTROPHY 0x49adc0
// SYMBOL: ?insert@?$vector@UDeviceInfo@@V?$allocator@UDeviceInfo@@@std@@@std@@QAEXPAUDeviceInfo@@IABU3@@Z
// std::vector<DeviceInfo>::insert(it, n, x)
typedef void Generated_49adc0();

// FUNCTION: RALLYTROPHY 0x49b090
// SYMBOL: ?insert@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@QAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::insert(it, n, x)
typedef void Generated_49b090();

// FUNCTION: RALLYTROPHY 0x49b4d0
// SYMBOL: ?_Ucopy@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEPAUVoice@@PBU3@0PAU3@@Z
// std::vector<Voice>::_Ucopy
typedef void Generated_49b4d0();

// FUNCTION: RALLYTROPHY 0x49b510
// SYMBOL: ?_Ufill@?$vector@UVoice@@V?$allocator@UVoice@@@std@@@std@@IAEXPAUVoice@@IABU3@@Z
// std::vector<Voice>::_Ufill
typedef void Generated_49b510();

// FUNCTION: RALLYTROPHY 0x49b5a0
// SYMBOL: ?_Construct@std@@YAXPAUVoice@@ABU2@@Z
// std::_Construct<Voice>
typedef void Generated_49b5a0();

