#define RT_FILE_TYPED_LAYOUT
#include "rallytrophy.h"
#undef RT_FILE_TYPED_LAYOUT
#include "file_archive.h"
#include "rt_fstream.h"
#include <sys/stat.h>
#include <string.h>

extern unsigned int g_archiveXorTable[256];     // XOR key table [0x501d10]
extern "C" int inflateInit_(FileZStream* state, const char* version, int stateSize);

char g_archiveSignature[] = "(c) 2001 by JoWooD Productions Software AG"; // 0x501ce4: first bytes of each packed file
// XOR key of the archive's directory and of the files in it.
unsigned int g_archiveXorTable[256] = {   // 0x501d10
    139, 194, 105, 128, 70, 66, 24, 37, 128, 93, 170, 2, 109, 73, 17, 148,
    168, 1, 231, 88, 203, 141, 166, 48, 62, 131, 27, 9, 76, 206, 24, 187,
    124, 174, 106, 48, 30, 0, 10, 201, 36, 192, 152, 253, 51, 204, 4, 68,
    250, 234, 143, 51, 195, 13, 242, 232, 71, 212, 220, 168, 199, 84, 162, 199,
    88, 23, 50, 200, 127, 100, 74, 198, 253, 193, 231, 19, 236, 183, 255, 30,
    11, 213, 114, 154, 87, 248, 63, 220, 219, 201, 243, 133, 200, 134, 104, 98,
    200, 6, 171, 144, 144, 247, 62, 228, 180, 107, 128, 137, 192, 147, 105, 235,
    132, 201, 122, 212, 175, 212, 244, 213, 160, 104, 73, 232, 120, 237, 208, 83,
    116, 129, 188, 208, 122, 64, 79, 234, 241, 195, 75, 170, 214, 230, 170, 115,
    12, 207, 142, 43, 244, 44, 123, 155, 62, 187, 196, 25, 255, 16, 67, 100,
    3, 147, 77, 207, 100, 200, 229, 162, 91, 211, 48, 189, 87, 59, 42, 126,
    76, 238, 150, 229, 78, 133, 59, 246, 94, 202, 77, 95, 132, 119, 42, 91,
    30, 65, 71, 214, 119, 21, 105, 210, 155, 162, 24, 9, 106, 23, 80, 212,
    236, 46, 123, 75, 228, 105, 156, 174, 168, 155, 205, 4, 47, 171, 235, 1,
    108, 149, 144, 45, 218, 177, 65, 67, 89, 56, 233, 215, 56, 4, 134, 60,
    147, 151, 35, 165, 223, 95, 6, 138, 195, 57, 42, 78, 41, 51, 240, 30,
};
// Buffered access to files on disk and in archives (<directory>.bzf), with a cache of the archives' directories.

extern "C" int inflate(FileZStream* state, int flush);
extern "C" int inflateEnd(FileZStream* state);

// FUNCTION: RALLYTROPHY 0x4a4b10
FileArchiveCache::FileArchiveCache()
{
    m_name = "";
    m_entryCount = 0;
    m_entries = 0;
}

// FUNCTION: RALLYTROPHY 0x4a4bd0
FileArchiveCache::~FileArchiveCache()
{
    delete[] m_entries;
}
unsigned int g_archiveSignatureLength = strlen(g_archiveSignature) + 1; // 0x56bbb8: with the terminator
// The compiler generates the initializer, the registration at exit and the destructor of the global.
static std::vector<FileArchiveCache*> g_archiveCaches;
// These statics must stay defined without initializers, in this order, for the match.
static char g_openPath[0x104];   // 0x56baa4: scratch path of File::OpenArchiveEntry
static char g_lookupPath[0x104]; // 0x56b9a0: scratch path of ArchiveHasEntry

// FUNCTION: RALLYTROPHY 0x4a4c20
// SYMBOL: _$E35

// FUNCTION: RALLYTROPHY 0x4a4c30
// SYMBOL: _$E34

// FUNCTION: RALLYTROPHY 0x4a4c60
// SYMBOL: _$E37
void Generated_4a4c60();

// FUNCTION: RALLYTROPHY 0x4a4c80
// SYMBOL: _$E39
void Generated_4a4c80();

// Destructor of g_archiveCaches; the vector must stay file-static.
// FUNCTION: RALLYTROPHY 0x4a4c90
// SYMBOL: _$E38
// History: analysis/history/file_archive.md
void Generated_4a4c90();

// Drops all cached archive directories.
// FUNCTION: RALLYTROPHY 0x4a4cb0
void FreeArchiveCaches(void)
{
    for (unsigned int i = 0; i < g_archiveCaches.size(); i++) {
        FileArchiveCache* cache = g_archiveCaches[i];
        if (cache) {
            delete cache;
        }
    }
    g_archiveCaches.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4a4d40
// SYMBOL: ??0File@@QAE@XZ
File::File()
{
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4a4d90
// SYMBOL: ??1File@@QAE@XZ
File::~File()
{
    Close();
}

// FUNCTION: RALLYTROPHY 0x4a4e00
// SYMBOL: ??0File@@QAE@PBDH@Z
File::File(const char* name, int mode)
{
    Reset();
    Open(name, mode);
}

// FUNCTION: RALLYTROPHY 0x4a4e60
void File::Reset()
{
    m_size = -1;
    m_rawEnd = -1;
    m_rawOffset = 0;
    m_position = 0;
    m_stream = 0;
    m_name.resize(0);
    m_encrypted = false;
    m_compressed = false;
    m_textMode = false;
    m_unused68 = 0;
    m_unused6c = 0;
    m_cursor = 0;
    m_windowSize = 0;
}

// Opens a file from its archive when it is packed, otherwise from disk. mode: the ios bits (1 = read, 2 = write, 0x80 =
// binary) and 0x100 = text. Throws file_error when it cannot be opened or the archive entry lacks the signature. A
// missing loose file is created empty even for reading (docs/formats/bzf.md).
// FUNCTION: RALLYTROPHY 0x4a4f50
bool File::Open(const char* name, int mode)
{
    m_name = name;
    if (mode & 0x100) {
        m_textMode = true;
    }
    m_encrypted = false;
    if (!OpenArchiveEntry(name, mode, 0)) {
        m_stream = new fstream(name, mode, filebuf::openprot);
        if (m_stream == 0 || m_stream->fail()) {
            Close();
            throw file_error(name, "Cannot open file");
        }
        if (mode & 2) {
            m_size = 0;
            m_rawEnd = 0;
        } else {
            m_size = GetSize();
            m_rawEnd = GetSize();
        }
        return true;
    }
    m_encrypted = true;
    char signature[0x100];
    Read(signature, g_archiveSignatureLength);
    if (memcmp(signature, g_archiveSignature, g_archiveSignatureLength) != 0) {
        throw file_error(name, "Invalid file");
    }
    return true;
}

// Looks the file up in the dir.bzf archive beside it and returns 1 when it is there, with the stream positioned at the
// payload; 0 without the read bit in mode. The directory of the archive is read once and kept. With `probe` it only
// answers whether the archive has the file. The two exits, one at the end and one that closes the probe branch, must
// stay for the match.
// FUNCTION: RALLYTROPHY 0x4a5430
// History: analysis/history/file_archive.md
int File::OpenArchiveEntry(const char* name, int mode, int probe)
{
    int result = 0;
    if (mode & 1) {
        strcpy(g_openPath, name);
        int length = strlen(g_openPath);
        int slash = length - 1;
        while (slash > 0) {
            char c = g_openPath[slash];
            if (c == '/' || c == '\\') {
                break;
            }
            slash--;
        }
        if (slash > 0) {
            std::string leaf;
            leaf = &g_openPath[slash + 1];
            g_openPath[slash] = '.';
            g_openPath[slash + 1] = 'b';
            g_openPath[slash + 2] = 'z';
            g_openPath[slash + 3] = 'f';
            g_openPath[slash + 4] = 0;

            int index = -1;
            for (unsigned int i = 0; i < g_archiveCaches.size(); i++) {
                if (stricmp(g_archiveCaches[i]->m_name.c_str(), g_openPath) == 0) {
                    index = i;
                }
            }
            if (index == -1) {
                struct _stat info;
                if (_stat(g_openPath, &info) == 0) {
                    fstream* stream = new fstream(g_openPath, 0x81, filebuf::openprot);
                    m_stream = stream;
                    if (stream->fail()) {
                        stream->close();
                        delete stream;
                        m_stream = 0;
                    } else {
                        FileArchiveCache* cache = new FileArchiveCache;
                        cache->m_name = g_openPath;
                        stream->read((char*)cache->m_header, 0xc);
                        cache->m_entries = new ArchiveEntry[cache->m_entryCount];
                        stream->read((char*)cache->m_entries, cache->m_entryCount * sizeof(ArchiveEntry));
                        int total = cache->m_entryCount * sizeof(ArchiveEntry);
                        unsigned char* bytes = (unsigned char*)cache->m_entries;
                        for (int i = 0; i < total; i++) {
                            bytes[i] ^= (unsigned char)g_archiveXorTable[i & 0xff];
                        }
                        index = g_archiveCaches.size();
                        g_archiveCaches.insert(g_archiveCaches.end(), cache);
                        if (probe) {
                            stream->close();
                            delete stream;
                            m_stream = 0;
                        }
                    }
                }
            } else if (!probe) {
                m_stream = new fstream(g_openPath, 0x81, filebuf::openprot);
            }
            if (index != -1) {
                FileArchiveCache* cache = g_archiveCaches[index];
                ArchiveEntry* entry = 0;
                for (unsigned int i = 0; i < cache->m_entryCount; i++) {
                    if (stricmp(cache->m_entries[i].name, leaf.c_str()) == 0) {
                        entry = &cache->m_entries[i];
                        break;
                    }
                }
                // A probe returns here, the open goes on below (no `else`).
                if (probe) {
                    if (entry) {
                        result = 1;
                    }
                    return result;
                }
                if (entry) {
                    m_size = entry->size;
                    m_archiveOffset = entry->offset;
                    m_compressed = entry->compressed > 0;
                    m_rawEnd = entry->storedSize;
                    m_stream->seekg(entry->offset, ios::beg);
                    result = 1;
                    if (m_compressed) {
                        m_zstream.zalloc = 0;
                        m_zstream.zfree = 0;
                        m_zstream.opaque = 0;
                        m_zstream.avail_in = 0;
                        m_zstream.avail_out = 0;
                        m_zextra = 0;
                        inflateInit_(&m_zstream, "1.1.3", sizeof(FileZStream));
                    }
                } else {
                    m_stream->close();
                    delete m_stream;
                    m_stream = 0;
                }
            }
        }
    }
    return result;
}

// Does the archive next to this path (dir.bzf) hold an entry for the leaf name?
// FUNCTION: RALLYTROPHY 0x4a5920
int ArchiveHasEntry(const char* name)
{
    int found = 0;
    strcpy(g_lookupPath, name);
    int length = strlen(g_lookupPath);
    int slash = length - 1;
    while (slash > 0) {
        char c = g_lookupPath[slash];
        if (c == '/' || c == '\\') {
            break;
        }
        slash--;
    }
    if (slash > 0) {
        std::string leaf;
        leaf = &g_lookupPath[slash + 1];
        g_lookupPath[slash] = '.';
        g_lookupPath[slash + 1] = 'b';
        g_lookupPath[slash + 2] = 'z';
        g_lookupPath[slash + 3] = 'f';
        g_lookupPath[slash + 4] = 0;

        int index = -1;
        for (unsigned int i = 0; i < g_archiveCaches.size(); i++) {
            if (stricmp(g_archiveCaches[i]->m_name.c_str(), g_lookupPath) == 0) {
                index = i;
            }
        }
        if (index == -1) {
            struct _stat info;
            if (_stat(g_lookupPath, &info) == 0) {
                fstream* stream = new fstream(g_lookupPath, 0x81, filebuf::openprot);
                if (stream->fail()) {
                    stream->close();
                    delete stream;
                } else {
                    FileArchiveCache* cache = new FileArchiveCache;
                    cache->m_name = g_lookupPath;
                    stream->read((char*)cache->m_header, 0xc);
                    cache->m_entries = new ArchiveEntry[cache->m_entryCount];
                    stream->read((char*)cache->m_entries, cache->m_entryCount * sizeof(ArchiveEntry));
                    int total = cache->m_entryCount * sizeof(ArchiveEntry);
                    unsigned char* bytes = (unsigned char*)cache->m_entries;
                    for (int i = 0; i < total; i++) {
                        bytes[i] ^= (unsigned char)g_archiveXorTable[i & 0xff];
                    }
                    index = g_archiveCaches.size();
                    g_archiveCaches.insert(g_archiveCaches.end(), cache);
                    stream->close();
                    delete stream;
                }
            }
        }
        if (index != -1) {
            FileArchiveCache* cache = g_archiveCaches[index];
            ArchiveEntry* entry = 0;
            for (unsigned int i = 0; i < cache->m_entryCount; i++) {
                if (stricmp(cache->m_entries[i].name, leaf.c_str()) == 0) {
                    entry = &cache->m_entries[i];
                    break;
                }
            }
            if (entry) {
                found = 1;
            }
        }
    }
    return found;
}

// FUNCTION: RALLYTROPHY 0x4a5d00
// History: analysis/history/file.md
void File::Close()
{
    if (m_stream) {
        m_stream->close();
        delete m_stream;
        m_stream = 0;
    }
    if (m_compressed) {
        inflateEnd(&m_zstream);
    }
    m_name.resize(0);
    m_size = -1;
}

// Copies size bytes out of the decoded window, refilling it when it runs dry, and returns size. Past the end of the
// file it never returns.
// FUNCTION: RALLYTROPHY 0x4a5e00
int File::Read(void* data, int size)
{
    int remaining = size;
    unsigned char* out = (unsigned char*)data;
    while (remaining > 0) {
        int avail = m_windowSize - m_cursor;
        if (avail <= 0) {
            Refill();
            avail = m_windowSize - m_cursor;
        }
        if (avail > remaining) {
            avail = remaining;
        }
        if (avail > 0) {
            memcpy(out, m_window + m_cursor, avail);
            out += avail;
        }
        m_cursor += avail;
        remaining -= avail;
    }
    return size;
}

// Writes size bytes to the stream; throws file_error on failure.
// FUNCTION: RALLYTROPHY 0x4a5e90
int File::Write(const void* data, int size)
{
    m_stream->write((const char*)data, size);
    CheckWrite();
    return size;
}

// FUNCTION: RALLYTROPHY 0x4a5ec0
char File::ReadByte()
{
    char value;
    Read(&value, 1);
    return value;
}

// Reads one line, skipping leading CR/LF bytes; no terminator is written when size runs out first. Always returns 1.
// FUNCTION: RALLYTROPHY 0x4a5ee0
int File::ReadLine(char* buffer, int size)
{
    char* out = buffer;
    bool started = false;
    for (unsigned int i = 0; i < (unsigned int)size; i++) {
        char c = ReadByte();
        bool lineEnd = false;
        if (c == '\r' || c == '\n') {
            lineEnd = true;
        }
        if (started) {
            if (lineEnd) {
                *out = 0;
                return 1;
            }
        } else if (lineEnd) {
            continue;
        }
        *out = c;
        started = true;
        out++;
    }
    return 1;
}

// Skips count bytes by reading them; false only for a negative count.
// FUNCTION: RALLYTROPHY 0x4a5f40
bool File::Skip(int count)
{
    if (count < 0) {
        return false;
    }
    for (; count > 0; count--) {
        ReadByte();
    }
    return true;
}

// True once the logical position (minus the archive signature when encrypted) reaches the size.
// FUNCTION: RALLYTROPHY 0x4a5f70
int File::AtEnd()
{
    if (m_stream == 0) {
        return 0;
    }
    int pos = m_position + (m_cursor - m_windowSize);
    if (m_encrypted) {
        pos -= g_archiveSignatureLength;
    }
    return (unsigned int)pos >= (unsigned int)m_size;
}

// Stream failure bits (fail|bad); 0 when no stream is open.
// FUNCTION: RALLYTROPHY 0x4a5fa0
int File::Error()
{
    if (m_stream == 0) {
        return 0;
    }
    return m_stream->fail();
}

// Absolute logical position (-1 for a closed file); encrypted files subtract the signature length.
// FUNCTION: RALLYTROPHY 0x4a5fc0
int File::Tell()
{
    if (m_stream == 0) {
        return -1;
    }
    int pos = m_cursor - m_windowSize + m_position;
    if (m_encrypted) {
        pos -= g_archiveSignatureLength;
    }
    return pos;
}

// Return the cached size, populating it from the stored filename on first use.
// FUNCTION: RALLYTROPHY 0x4a5ff0
int File::GetSize()
{
    if (m_stream == 0) {
        return -1;
    }
    int& size = m_size;
    if (size == -1) {
        struct _stat info;
        const char* name = m_name.c_str();
        if (_stat(name, &info) == 0) {
            size = (int)info.st_size;
        } else {
            size = -1;
        }
    }
    return size;
}

// Check the filesystem first, then the game's archive-backed file index.
// FUNCTION: RALLYTROPHY 0x4a6050
bool File::Exists(const char* name)
{
    bool found = false;
    struct _stat info;
    if (_stat(name, &info) == 0) {
        found = true;
    } else if (ArchiveHasEntry(name)) {
        found = true;
    }
    return found;
}

// Refills the 8 KiB window, either straight from the stream or through zlib.
// FUNCTION: RALLYTROPHY 0x4a6090
// History: analysis/history/file.md
void File::Refill()
{
    if (!m_compressed) {
        int count = m_rawEnd - m_rawOffset;
        if (count > 0x2000) {
            count = 0x2000;
        }
        unsigned char* buf = m_window;
        m_stream->read((char*)buf, count);
        int start = m_rawOffset;
        m_cursor = 0;
        m_windowSize = count;
        m_rawOffset = start + count;
        m_position += count;
        CheckRead();
        if (m_encrypted) {
            for (int i = 0; i < m_windowSize; i++) {
                unsigned char c = buf[i];
                buf[i] = c ^ (unsigned char)g_archiveXorTable[(start + i) & 0xff];
            }
        }
        return;
    }
    m_zstream.next_out = m_window;
    m_zstream.avail_out = 0x2000;
    if (m_zstream.avail_in <= 0) {
        int count = m_rawEnd - m_rawOffset;
        if (count > 0x2000) {
            count = 0x2000;
        }
        m_stream->read((char*)m_packed, count);
        int start = m_rawOffset;
        m_zstream.next_in = m_packed;
        m_zstream.avail_in = count;
        m_rawOffset = start + count;
        if (m_encrypted) {
            unsigned char* pk = m_packed;
            for (int i = 0; i < count; i++) {
                unsigned char c = pk[i];
                pk[i] = c ^ (unsigned char)g_archiveXorTable[(start + i) & 0xff];
            }
        }
    }
    inflate(&m_zstream, 1);
    int produced = 0x2000 - m_zstream.avail_out;
    m_cursor = 0;
    m_windowSize = produced;
    m_position += produced;
}

// FUNCTION: RALLYTROPHY 0x4a61d0
void File::CheckWrite()
{
    if (m_stream == 0 || m_stream->fail()) {
        throw file_error(m_name.c_str(), "Write error");
    }
}

// FUNCTION: RALLYTROPHY 0x4a63b0
void File::CheckRead()
{
    if (m_stream == 0 || m_stream->fail()) {
        throw file_error(m_name.c_str(), "Read error");
    }
}
