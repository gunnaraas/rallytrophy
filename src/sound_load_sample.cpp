// T_56b0b0::LoadSample (0x498ec0): Miles Sound System wrapper.
#include "rallytrophy.h"
#include "sound_transform.h"

// The 1.00 build calls its debug logger at six places in LoadSample ("load sample: %s", "-- Found %i", "load pcm wav: %s",
// "load mp3: %s", "load adpcm wav: %s", "load unknown audio: %s"); 1.01 emits nothing for them, but the dead statements
// still count in VC6's inline budget (they decide which basic_string::_Eos calls are expanded).
// fakematch: the macro's spelling is a guess (`1 ? (void)0 : DebugLog` and `if (0) DebugLog` give other _Eos choices).
void DebugLog(const char* format, ...);
#define SOUND_LOG if (1) {} else DebugLog

// FUNCTION: RALLYTROPHY 0x498ec0
// Was: Size exact (1152), 118 bytes differ. Remaining: the original keeps `name`'s address in edx (lea edx,[ebp+0x1c], then
// [ebp+0x20]) where we use edi, and stores `refs = 1` as an immediate just before File::Exists; we sink it after the
// call (CSE with the EH state store through edi). Today: ObjectList::AddTail `Node* next = node->next; m_free = next;
// m_freeCount -= 1;` gives the original's tail (was +4 bytes); `refs = 1` moved before name.assign gives the exact size.
// Tried without gain: refs before milesMemory/new, name = name / assign(name), message ctor forms, bool refs.
// Also tried (no gain): `std::string& n = sample->name` / `std::string* n = &sample->name` with refs before assign (112 bytes but assign no longer inlined: worse structure), refs after assign/Exists (size -3), `found` local, hoisted `message`, strlen into local, `name =` operator.
// 2026-12-04 (rung 3, ~60 cycles, no gain): message ctor forms (a-h), refs after assign puts the store right but VC6 then CSEs refs=1 with the File EH state 1 through edi (mov edi,1; 1149 bytes); refs=3-2/true/refs=0 then ++ / comma with Exists / info,decompressed hoisted / msg hoisted / unsigned size / Exists via bool all no better; refs++ after assign (needs uninit read, behaviour change) is 86 bytes: the lever is stopping that CSE, unresolved.
// 2026-12-05 (rung 10): exact. Evidence: the EH state store for `message` sits after its first assign (so a const char*
// constructor), refs = 1 after the name copy, and the 1.00 witness's six log calls. With the compiled-out log statements
// restored, the plain `sample->name = name; sample->refs = 1; std::string message("..."); message += name;` matches.
// VC6's inlining of _Eos depends on the amount of non-inline code that follows a site (dummy statements move it).
// original: T_56b0b0::LoadSample
// Returns the loaded sample with this name (adding a reference), or loads it.
// ADPCM and MPEG layer 3 files are decompressed by Miles into Miles memory.
Sample* T_56b0b0::LoadSample(const char* name)
{
    SOUND_LOG("load sample: %s", name);
    for (ObjectList<Sample*>::Node* node = m_samples.m_head; node; node = node->next) {
        Sample* sample = node->data;
        if (_stricmp(sample->name.c_str(), name) == 0) {
            sample->refs++;
            SOUND_LOG("-- Found %i", sample->refs);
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
        SOUND_LOG("load pcm wav: %s", name);
        break;
    case 13:
        SOUND_LOG("load mp3: %s", name);
        AIL_decompress_ASI(data, size, name, &decompressed, 0, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    case 2:
        SOUND_LOG("load adpcm wav: %s", name);
        AIL_WAV_info(data, &info);
        AIL_decompress_ADPCM(&info, &decompressed, 0);
        operator delete(data);
        data = decompressed;
        sample->milesMemory = true;
        break;
    default:
        SOUND_LOG("load unknown audio: %s", name);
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
