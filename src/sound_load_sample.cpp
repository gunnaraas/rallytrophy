// T_56b0b0::LoadSample (0x498ec0): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// NONMATCHING: RALLYTROPHY 0x498ec0
// Same size and call sequence; only the EH state store for `message` is scheduled earlier (so `refs = 1` is
// CSE'd with it through edi), the ObjectList::AddTail free-count update is ordered differently at the end,
// and a register (edx/edi) differs.
// original: T_56b0b0::LoadSample
// Returns the loaded sample with this name (adding a reference), or loads it.
// ADPCM and MPEG layer 3 files are decompressed by Miles into Miles memory.
Sample* T_56b0b0::LoadSample(const char* name)
{
    for (ObjectList<Sample*>::Node* node = m_samples.m_head; node; node = node->next) {
        Sample* sample = node->data;
        if (_stricmp(sample->name.c_str(), name) == 0) {
            sample->refs++;
            return sample;
        }
    }
    Sample* sample = new Sample;
    sample->milesMemory = false;
    sample->name.assign(name, strlen(name));
    sample->refs = 1;
    if (!File::Exists(name)) {
        std::string message;
        const char* prefix = "sample file not found ";
        message.assign(prefix, strlen(prefix));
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
        break;
    case 13:
        AIL_decompress_ASI(data, size, name, &decompressed, 0, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    case 2:
        AIL_WAV_info(data, &info);
        AIL_decompress_ADPCM(&info, &decompressed, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    default:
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
