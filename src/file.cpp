// Buffered disk/archive file access.
#define RT_FILE_TYPED_LAYOUT
#include "rallytrophy.h"
#undef RT_FILE_TYPED_LAYOUT
#include "rt_fstream.h"
#include <sys/stat.h>

extern unsigned int DAT_004e2ce4; // filebuf::openprot
extern unsigned int DAT_0056bbb8; // length of the archive signature
extern unsigned int DAT_00501d10[256]; // XOR key table
extern char DAT_00501ce4[];            // archive signature
extern "C" int inflate(FileZStream* state, int flush);
extern "C" int inflateEnd(FileZStream* state);

// FUNCTION: RALLYTROPHY 0x4a4d40
// SYMBOL: ??0File@@QAE@XZ
File::File()
{
    Reset();
}

// FUNCTION: RALLYTROPHY 0x4a4e00
// SYMBOL: ??0File@@QAE@PBDH@Z
File::File(const char* name, int mode)
{
    Reset();
    Open(name, mode);
}

// FUNCTION: RALLYTROPHY 0x4a4d90
// SYMBOL: ??1File@@QAE@XZ
File::~File()
{
    Close();
}

// FUNCTION: RALLYTROPHY 0x4a4f50
// original: FUN_004a4f50
// Opens a file through the archive index when it is packed, otherwise from disk.
bool File::Open(const char* name, int mode)
{
    m_name = name;
    if (mode & 0x100) {
        m_textMode = true;
    }
    m_encrypted = false;
    if (!OpenArchiveEntry(name, mode, 0)) {
        m_stream = new fstream(name, mode, DAT_004e2ce4);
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
    Read(signature, DAT_0056bbb8);
    if (memcmp(signature, DAT_00501ce4, DAT_0056bbb8) != 0) {
        throw file_error(name, "Invalid file");
    }
    return true;
}

// FUNCTION: RALLYTROPHY 0x4a5e00
// original: FUN_004a5e00
// Copies up to size bytes out of the decoded window, refilling it when it runs dry.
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

// FUNCTION: RALLYTROPHY 0x4a63b0
// original: FUN_004a63b0
void File::CheckRead()
{
    if (m_stream == 0 || m_stream->fail()) {
        throw file_error(m_name.c_str(), "Read error");
    }
}

// FUNCTION: RALLYTROPHY 0x4a61d0
// original: FUN_004a61d0
void File::CheckWrite()
{
    if (m_stream == 0 || m_stream->fail()) {
        throw file_error(m_name.c_str(), "Write error");
    }
}

// FUNCTION: RALLYTROPHY 0x4a6090
// 2026-12-04: matched by indexing the window/packed buffers (buf[i], pk[i] with start + i) instead of walking a
// pointer, byte temp before the xor, and m_position += count last. Earlier note: XOR loops were scheduled differently.
// original: FUN_004a6090
// Refills the 8 KiB window, either straight from the stream or through zlib.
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
                buf[i] = c ^ (unsigned char)DAT_00501d10[(start + i) & 0xff];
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
                pk[i] = c ^ (unsigned char)DAT_00501d10[(start + i) & 0xff];
            }
        }
    }
    inflate(&m_zstream, 1);
    int produced = 0x2000 - m_zstream.avail_out;
    m_cursor = 0;
    m_windowSize = produced;
    m_position += produced;
}

// FUNCTION: RALLYTROPHY 0x4a5d00
// original: FUN_004a5d00
// Was: Same instructions and size (241); only ebx/ebp are swapped (original keeps npos in ebp, the name in ebx).
// 2026-12-03: ~25 helper/caller variants (count uses, n/ptr temps, compare forms, explicit npos, reorder) all stay at 17 differing bytes; also ptr[n] store is [esi+edx] vs original [edx+esi].
// 2026-12-04 (rung 7): ~35 more (FileNameString* local/this+4 views, count as local/param, file-local Er helper with p0/len-local/!=0 tails, stream local, m_size first) all 17 bytes or worse.
// 2026-12-04 (rung 10): exact with the real std::string member, m_name.resize(0) (expands to erase(0) with _Tidy/_Grow/_Eos out of line), instead of the EraseFileName hand twin.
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

// FUNCTION: RALLYTROPHY 0x4a5fc0
// Absolute logical position (-1 for a closed file); encrypted files subtract the signature length.
int File::Tell()
{
    if (m_stream == 0) {
        return -1;
    }
    int pos = m_cursor - m_windowSize + m_position;
    if (m_encrypted) {
        pos -= DAT_0056bbb8;
    }
    return pos;
}

// FUNCTION: RALLYTROPHY 0x4a5ff0
// Return the cached size, populating it from the stored filename on first use.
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

// FUNCTION: RALLYTROPHY 0x4a5e90
// original: FUN_004a5e90
int File::Write(const void* data, int size)
{
    m_stream->write((const char*)data, size);
    CheckWrite();
    return size;
}

// FUNCTION: RALLYTROPHY 0x4a5ec0
char __fastcall FUN_004a5ec0(void* file)
{
    char value;
    ((File*)file)->Read(&value, 1);
    return value;
}

// FUNCTION: RALLYTROPHY 0x4a5ee0
// original: FUN_004a5ee0
// Reads one line, skipping leading CR/LF bytes; no terminator is written when size runs out first.
int File::ReadLine(char* buffer, int size)
{
    char* out = buffer;
    bool started = false;
    for (unsigned int i = 0; i < (unsigned int)size; i++) {
        char c = FUN_004a5ec0(this);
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

// FUNCTION: RALLYTROPHY 0x4a5f40
// Skips count bytes by reading them; false only for a negative count.
bool File::Skip(int count)
{
    if (count < 0) {
        return false;
    }
    for (; count > 0; count--) {
        FUN_004a5ec0(this);
    }
    return true;
}

// FUNCTION: RALLYTROPHY 0x4a5f70
// True once the logical position (minus the archive signature when encrypted) reaches the size.
int File::AtEnd()
{
    if (m_stream == 0) {
        return 0;
    }
    int pos = m_position + (m_cursor - m_windowSize);
    if (m_encrypted) {
        pos -= DAT_0056bbb8;
    }
    return (unsigned int)pos >= (unsigned int)m_size;
}

// FUNCTION: RALLYTROPHY 0x4a5fa0
// Stream failure bits (fail|bad); 0 when no stream is open.
int File::Error()
{
    if (m_stream == 0) {
        return 0;
    }
    return m_stream->fail();
}

// FUNCTION: RALLYTROPHY 0x4a6050
// Check the filesystem first, then the game's archive-backed file index.
bool File::Exists(const char* name)
{
    bool found = false;
    struct _stat info;
    if (_stat(name, &info) == 0) {
        found = true;
    } else if (FUN_004a5920(name)) {
        found = true;
    }
    return found;
}
