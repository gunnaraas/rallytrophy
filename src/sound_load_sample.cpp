// T_56b0b0::LoadSample (0x498ec0): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "debug_log.h"
#include "sound_transform.h"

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
