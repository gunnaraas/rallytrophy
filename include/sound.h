// The sound system: a wrapper around the Miles Sound System (mss32.dll) for 2D samples, 3D samples, a music stream and
// a queue of speech samples. rallytrophy.h includes this file.
#ifndef SOUND_H
#define SOUND_H

#include <queue>
#include "scene_object.h"

// Opaque handle types of the Miles Sound System. miles_sound.h has its functions.
typedef unsigned long HPROVIDER;
typedef struct _DIG_DRIVER* HDIGDRIVER;
typedef struct _SAMPLE* HSAMPLE;
typedef void* H3DSAMPLE;
typedef struct _STREAM* HSTREAM;


extern "C" int SoundStaticInitializer();   // 0x4a4ae0: registers the AIL_shutdown exit handler
struct SoundSource;
// A 3D sound provider offered by Miles (8 bytes; m_devices[0] is "No Sound").
struct DeviceInfo {
    char* name;         // 0x0
    HPROVIDER provider; // 0x4
};

// A loaded sample, shared by reference count (0x2c bytes).
struct Sample {
    int rate;         // 0x0
    int length;       // 0x4
    int bits;         // 0x8
    int channels;     // 0xc
    void* data;       // 0x10
    int refs;         // 0x14
    bool milesMemory; // 0x18: data was allocated by Miles (decompressed)
    std::string name; // 0x1c
};

struct SoundSource;

// Changed-parameter bits of SoundSource::flags: the setters raise them, and the Play and Update functions of the sound
// system push the changed parameters to the voice and clear the bits by group. SoundSystem::Update3D (0x499a10) tests
// 0x100, 0x8, 0x20 and 0x80 on a copy of the word.
enum {
    SOUND_CHANGED_VOLUME = 0x4,
    SOUND_CHANGED_RATE = 0x8,
    SOUND_CHANGED_2D = 0x1c,       // bits 2-4: 2D parameters
    SOUND_CHANGED_DISTANCES = 0x20,
    SOUND_CHANGED_POSITION = 0x40,
    SOUND_CHANGED_VELOCITY = 0x80,
    SOUND_CHANGED_3D = 0xe0,       // bits 5-7: 3D parameters
    SOUND_CHANGED_SAMPLE = 0x100,
};

// One Miles sample handle (0x14 bytes).
struct Voice {
    HSAMPLE handle;      // 0x0 (H3DSAMPLE for 3D voices)
    // 0x4, 0x8: also written on the Miles thread (OnSampleEnd clears `active`).
    // `unk4` and `active` must stay volatile for the match. `unk4` is only cleared, never read.
    volatile int unk4;   // 0x4
    volatile int active; // 0x8
    SoundSource* owner;  // 0xc
    Sample* sample;      // 0x10: sample last bound to the handle
};

// A playable sound instance (0x70 bytes or more).
struct SoundSource {
    SoundSource();  // 0x49b630 (SEH wrapper around Reset)
    ~SoundSource(); // 0x49b6e0
    void Reset();   // 0x49b670
    void Play();    // 0x49b730
    void Stop();    // 0x49b760
    void SetSample(Sample* s);               // 0x49b790
    void SetVolume(int v);                   // 0x49b7b0
    void SetRate(int r);                     // 0x49b820
    void SetRange(float nearDist, float farDist); // 0x49b840
    void SetPosition(const Vec3* p);      // 0x49b880
    float GetPriority() const { return priority; }
    void Set3D(bool on) { is3D = on; }
    void SetLoop(bool on) { loop = on; }
    // fakematch: 2026-12-25: an accessor with one user, ~Stage (0x40ebc0); with the member itself that function is 4
    // bytes off.
    Sample* GetSample() const { return sample; }
    Sample* sample;   // 0x0
    int voice;        // 0x4: index into the voice list, or -1
    bool registered;  // 0x8: in the sound system's 2D or 3D source list
    bool is3D;        // 0x9
    bool loop;        // 0xa
    int loopStart;    // 0xc
    int loopEnd;      // 0x10
    int volume;       // 0x14: 0..127
    int rate;         // 0x18: 0 = the sample's rate
    int pan;          // 0x1c: 0..127, 64 = center
    float volumeScale; // 0x20: volume / 127; below full volume the min distance inside nearDistance is the listener distance * volumeScale
    float minDistance; // 0x24: current Miles min distance
    float maxDistance; // 0x28: current Miles max distance
    float baseMinDistance; // 0x2c
    float baseMaxDistance; // 0x30
    float nearDistance; // 0x34
    float farDistance;  // 0x38: inaudible beyond this
    Vec3 position;   // 0x3c
    Vec3 velocity;   // 0x48
    int fadeLevel;      // 0x54
    unsigned priorityClass; // 0x58: low 4 bits index the priority bias table
    // 0x5c: SOUND_CHANGED_* bits. Must stay a volatile word, not a bitfield, for the match.
    volatile unsigned flags;
    // 0x60: cleared by the Miles end-of-sample callbacks (Miles thread). Must stay volatile for the match.
    volatile int playing;
    int culled;       // 0x64: 1 = a looping source stopped for its distance or priority; it is played again when it fits
    int request;      // 0x68: 1 = start requested, 2 = stop requested, 0 = none; carried out by Update
    float priority;   // 0x6c: gain (1 near, nearDistance / distance, 0 beyond farDistance) + bias of the class
};

struct SpeechItem { // queued speech sample (8 bytes)
    SpeechItem(Sample* s, int* d) : sample(s), started(d) {}
    Sample* sample; // 0x0
    int* started;   // 0x4: set to 1 when the sample starts
};

#include "list.h"

class SoundSystem { // 0x2ac bytes; sound system
public:
    SoundSystem();  // 0x4983a0
    ~SoundSystem(); // 0x498650

    void Startup();  // 0x498860
    void Shutdown(); // 0x498950
    // Opens sound output; returns the device actually used.
    DeviceInfo* OpenOutput(int rate, int bits, int channels, int voices, int voices3D, DeviceInfo* wanted, int speakers);
    void AllocateVoices(); // 0x498b20
    void ReleaseVoices();  // 0x498e10
    Sample* LoadSample(const char* name); // 0x498ec0
    Sample* ReleaseSample(Sample* sample); // 0x499340
    void OnSampleEnd(HSAMPLE handle);      // 0x499520
    void On3DSampleEnd(H3DSAMPLE handle);  // 0x499570
    void SetVolume(int volume);            // 0x4995b0
    void Play(SoundSource* source);        // 0x4995d0
    void Stop(SoundSource* source);        // 0x499720
    void Play3D(SoundSource* source);      // 0x499770
    void Stop3D(SoundSource* source);      // 0x4999c0
    void Update3D(SoundSource* source);    // 0x499a10
    void AddSource(SoundSource* source);   // 0x499ce0
    void RemoveSource(SoundSource* source); // 0x499ec0
    void Update();                         // 0x499f80
    void SetListener(const SceneTransform& matrix); // 0x49a4a0
    void SetListenerPosition(const Vec3& position); // 0x49a4c0
    void OpenStream(const char* name);     // 0x49a4f0
    void CloseStream();                    // 0x49a550
    void StartStream();                    // 0x49a580
    void SetStreamVolume(int volume);      // 0x49a5a0
    void LoadSpeech(int index);            // 0x49a5e0
    void ReleaseSpeech(int index);         // 0x49a650
    void QueueSpeech(int index, int priority, int* started); // 0x49a680
    void StopSpeech();                     // 0x49aa00
    void PlayNextSpeech(int lock);         // 0x49ab20

    std::vector<DeviceInfo> m_devices;   // 0x0
    int m_default;                       // 0x10: default device index ("Miles Fast 2D")
    HPROVIDER m_provider;                // 0x14: open 3D provider
    int m_voices3DCount;                 // 0x18
    SceneTransform m_listener;                   // 0x1c
    SceneTransform m_view;                       // 0x5c: inverse of m_listener with m_position as its position
    Vec3 m_position;                  // 0x9c
    Vec3 m_velocity;                  // 0xa8
    int m_speakers;                      // 0xb4: index into g_speakerTypes
    int m_rate;                          // 0xb8
    int m_bits;                          // 0xbc
    int m_channels;                      // 0xc0
    int m_voicesCount;                   // 0xc4
    HDIGDRIVER m_driver;                 // 0xc8
    bool m_paused;                       // 0xcc: never set to true
    bool m_disabled;                     // 0xcd: no sound output
    std::vector<Voice> m_voices;         // 0xd0: 2D voices; [0] plays speech
    std::vector<Voice> m_voices3D;       // 0xe0
    List<Sample*> m_samples;       // 0xf0
    List<SoundSource*> m_sources3D; // 0x104
    List<SoundSource*> m_sources;  // 0x118
    List<SoundSource*> m_audible;  // 0x12c: 3D sources considered this update
    HSTREAM m_stream;                    // 0x140
    int m_streamVolume;                  // 0x144
    Sample* m_speech[0x44];              // 0x148
    // 0x258: guarded by m_lock, which PlayNextSpeech takes on the Miles thread. Must stay volatile for the match.
    volatile int m_speechPriority;
    // A std::queue, not a std::deque: the places of its members in the executable show it.
    std::queue<SpeechItem> m_speechQueue; // 0x25c
    int m_volume;                        // 0x28c: 0..127
    int m_volumeDirty;                   // 0x290: 1 = m_volume must still go to the driver; Update clears it
    CRITICAL_SECTION m_lock;             // 0x294
};

#endif
