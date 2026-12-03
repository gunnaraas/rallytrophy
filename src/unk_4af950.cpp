#define RT_FILE_CHUNK_HELPERS // File::Tell/Skip/AtEnd/Error (see rallytrophy.h)
#include "unk_4af950.h"

static __forceinline void CopyVec(Vector3& dest, const Vector3* src)
{
    const int* p = (const int*)src;
    int x = p[0];
    int y = p[1];
    int z = p[2];
    int* d = (int*)&dest;
    d[0] = x;
    d[1] = y;
    d[2] = z;
}

// FUNCTION: RALLYTROPHY 0x4afe20
ModelFile::~ModelFile()
{
}

// FUNCTION: RALLYTROPHY 0x4b0920
void ModelFile::ReadTrack(File* file)
{
    CopyVec(m_t58, FUN_004af4b0(file));
    CopyVec(m_t64, FUN_004af4b0(file));
    CopyVec(m_t70, FUN_004af4b0(file));
    int count = FUN_004af230(file);
    while (count-- > 0) {
        int start = file->Tell();
        ModelNamedValue* chunk = FUN_004af560(file);
        unsigned int end = chunk->value + start - file->Tell();
        if (chunk->name.compare("MODEL") == 0) {
            ReadBlock(file, (unsigned int*)end);
        } else {
            FUN_004af710(file, (ModelChunk*)chunk);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b0cd0
void ModelFile::ReadHierarchy(File* file)
{
    int count = FUN_004af230(file);
    while (count-- > 0) {
        ModelNamedValue* chunk = FUN_004af560(file);
        if (chunk->name.compare("LIGHT") == 0) {
            ReadLight(file);
        } else if (chunk->name.compare("MESH") == 0) {
            ReadMesh(file);
        } else if (chunk->name.compare("CAMERA") == 0) {
            ReadCamera(file);
        } else if (chunk->name.compare("CAMERA2") == 0) {
            ReadCamera2(file);
        } else {
            FUN_004af710(file, (ModelChunk*)chunk);
        }
    }
}
