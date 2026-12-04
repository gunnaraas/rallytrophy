#ifndef RT_FILE_ARCHIVE_H
#define RT_FILE_ARCHIVE_H

#include <string>
#include <vector>

// One index record of a .bzf archive (0x35 bytes, unaligned as stored on disk).
#pragma pack(push, 1)
struct ArchiveEntry {
    unsigned char compressed; // +0x00: nonzero when the payload is a zlib stream
    unsigned int offset;      // +0x01: payload offset inside the archive
    unsigned int size;        // +0x05: unpacked size
    unsigned int storedSize;  // +0x09: size in the archive
    char name[0x28];          // +0x0d: leaf file name (NUL padded)
};
#pragma pack(pop)

// Patch 1.01 archive cache; see docs/analysis/file-archive-cache.md.
// Header bytes +0x10..+0x1b are read directly from the archive.
class FileArchiveCache {
public:
    FileArchiveCache();               // original: FUN_004a4b10
    ~FileArchiveCache();              // original: FUN_004a4bd0

    std::string m_name;               // +0x00
    unsigned char m_header[8];        // +0x10: untouched by constructor
    unsigned int m_entryCount;        // +0x18
    ArchiveEntry* m_entries;          // +0x1c: m_entryCount records
};

// Every archive index read so far (the global vector at 0x56bba8).
extern std::vector<FileArchiveCache*> g_archiveCaches;

#endif
