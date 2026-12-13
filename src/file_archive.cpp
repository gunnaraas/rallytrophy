// Archive-index cache supporting File's archive-backed lookup.
#define RT_FILE_TYPED_LAYOUT
#include "rallytrophy.h"
#undef RT_FILE_TYPED_LAYOUT
#include "file_archive.h"
#include "rt_fstream.h"
#include <sys/stat.h>
#include <string.h>

extern char DAT_005070b0[];                // empty name of a fresh cache
extern unsigned int DAT_004e2ce4;          // filebuf::openprot
extern unsigned int DAT_00501d10[256];     // XOR key table
extern const char DAT_00502134[];          // zlib version string
extern "C" int inflateInit_(FileZStream* state, const char* version, int stateSize);

static char g_lookupPath[0x104]; // 0x56b9a0: scratch path of FUN_004a5920
static char g_openPath[0x200];   // 0x56baa4: scratch path of File::OpenArchiveEntry

// Compiler-generated initialiser, atexit registration and destructor thunk of the global.
static std::vector<FileArchiveCache*> g_archiveCaches;

// FUNCTION: RALLYTROPHY 0x4a4c60
// SYMBOL: _$E34
void Generated_4a4c60();

// FUNCTION: RALLYTROPHY 0x4a4c80
// SYMBOL: _$E36
void Generated_4a4c80();

// FUNCTION: RALLYTROPHY 0x4a4c90
// SYMBOL: _$E35
// Generated vector destructor thunk; the vector must stay file-static (external linkage adds a dead stack slot).
// History: analysis/history/file_archive.md
void Generated_4a4c90();

// FUNCTION: RALLYTROPHY 0x4a4cb0
// original: FUN_004a4cb0
void FUN_004a4cb0(void)
{
    for (unsigned int i = 0; i < g_archiveCaches.size(); i++) {
        FileArchiveCache* cache = g_archiveCaches[i];
        if (cache) {
            delete cache;
        }
    }
    g_archiveCaches.resize(0);
}

// FUNCTION: RALLYTROPHY 0x4a4b10
// original: FUN_004a4b10
FileArchiveCache::FileArchiveCache()
{
    m_name = DAT_005070b0;
    m_entryCount = 0;
    m_entries = 0;
}

// FUNCTION: RALLYTROPHY 0x4a4bd0
// original: FUN_004a4bd0
FileArchiveCache::~FileArchiveCache()
{
    delete[] m_entries;
}

// FUNCTION: RALLYTROPHY 0x4a5920
// original: FUN_004a5920
// Does the archive next to this path (dir.bzf) hold an entry for the leaf name?
int FUN_004a5920(const char* name)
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
                fstream* stream = new fstream(g_lookupPath, 0x81, DAT_004e2ce4);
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
                        bytes[i] ^= (unsigned char)DAT_00501d10[i & 0xff];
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

// NONMATCHING: RALLYTROPHY 0x4a5430
// original: FUN_004a5430
// Body is instruction-for-instruction the same except register save placement: the original pushes ebx in
// the prologue (one shared 4-pop epilogue); ours saves it after the early exits and pops it before the leaf dtor.
// 2026-12-04: ~30 variants, none better. Single exit (`if (mode & 1) {..}`) fixes the prologue/je but VC6 then clones the
// slash<=0 epilogue and still defers push ebx (+13 bytes); leaf/index/slash hoisted to function scope, `>= 1` loop,
// early `return` for slash<=0, `(mode & 1) == 0`: no change or worse. Early-return form kept (fewest differing insns).
// Looks the file up in the dir.bzf archive beside it; on success the stream is positioned at the payload.
// 2026-12-06 (rung 10, 1268 -> 1262 bytes, 928 -> 156 differing): single exit `if (mode & 1) {..}` plus `return result != 0;`.
// The bare `return result` made VC6 clone the loop-exit epilogue (`mov eax,edx`, 15 bytes extra); a non-bare return
// block (also `*(volatile int*)&result`, not kept) stops the clone and the shared epilogue returns. Remaining diff is only
// push ebx (original pushes it in the prologue; ours sinks it to the slash>0 region and pops before the leaf dtor) and the
// setne form of the return. Tried without effect: goto done, do{}while(0) (1254 bytes but 897 differing), for/cond/dowhile
// slash loops, volatile result, address-taken result, array/struct result, else-arm stores, dead locals, ctor/assign leaf.
// 2026-12-06 merge review: NOT adopted. `return result != 0;` is a steer (the original returns result itself, mov eax,[result]; ours then emits setne); without it the single-exit form builds 1281 bytes, 926 differing, no gain. Lead: what keeps the 4-pop epilogue shared and ebx pushed at entry in the original.
// 2026-12-09 (rung 2, ~110 compiles incl. 6 permute rounds; insdiff --norm stays 19): matched sibling FUN_004a5920 sinks push ebx to the slash>0 block too, so the original's entry-level push ebx needs something live/shared outside that block; register keyword, hoisted index/leaf, length-used-later, bool result, two-return and goto forms, loop rewrites: none move it (best 10 lines only with the `!= 0` steer).
// 2026-12-09 (iteration 118, rung 3b, ~60 compiles + 15 permute rounds): the whole remaining gap is the ebx save. Single-exit + `!= 0` (156 differing, insdiff 10 lines) pushes ebx lazily at the slash>0 block (it is only an inline-assign length temp/index there); the original saves it at entry, i.e. ebx is a function-wide register. Deleting the leaf assign makes VC6 take ebx as the global zero and push it at entry (so the push moves with ebx's first role, not with scope). No effect on the push: function-scope index/cache/stream/i/c/length/total/bytes, local `compressed` (bool/char/int), parameter/this/path/mode copies, index compare forms, __forceinline FindCache/FindEntry helpers, do-while/goto/while single exits (do-while builds 1254 bytes but 22 insdiff lines), per-statement deletion sweep (42 statements: only the leaf assign flips it). Lead: find what makes ebx a global-allocated variable here without changing code (a named variable live across the whole function, not a temp).
int File::OpenArchiveEntry(const char* name, int mode, int probe)
{
    int result = 0;
    if (!(mode & 1)) {
        return result;
    }
    {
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
                    fstream* stream = new fstream(g_openPath, 0x81, DAT_004e2ce4);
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
                            bytes[i] ^= (unsigned char)DAT_00501d10[i & 0xff];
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
                m_stream = new fstream(g_openPath, 0x81, DAT_004e2ce4);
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
                if (probe) {
                    if (entry) {
                        result = 1;
                    }
                } else if (entry) {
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
                        inflateInit_(&m_zstream, DAT_00502134, sizeof(FileZStream));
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
