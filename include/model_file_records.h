#ifndef MODEL_FILE_RECORDS_H
#define MODEL_FILE_RECORDS_H
// Formerly include/unk_4af230.h.
#include "rallytrophy.h"
#include "scene_object.h"
#include <string>
struct ModelChunk {
    std::string name;
    unsigned int end;
};
struct ModelNamedValue {
    unsigned int GetValue() const { return value; }
    std::string name;
    unsigned int value;
};
// 2026-12-24 (iteration 340): the record holds a std::string, Vec3s and a SceneTransform: their constructors are the inline sites that
// make its own constructor call _Tidy (the stand-in ModelRecordString: commit 14e29c31).
struct ModelPartRecord {
    ModelPartRecord();
    std::string name;
    int parent;
    SceneTransform transform;
    Vec3 position, meshOffset;
    int flags;
    Vec3 center;
    float radius;
    Vec3 min, max;
};
int __cdecl ReadModelInt(File* file);
char __cdecl ReadModelByte(File* file);
std::string* __cdecl ReadModelString(File* file);
float __cdecl ReadModelFloat(File* file);
Vec3* __cdecl ReadModelVector(File* file);
SceneTransform* __cdecl ReadModelMatrix(File* file);
ModelNamedValue* __cdecl ReadModelNamedValue(File* file);
void __cdecl SkipModelChunkRest(File* file, ModelChunk* chunk);
ModelPartRecord* __cdecl ReadModelPart(File* file);
unsigned int __cdecl ModelPartFlagsFromName(const std::string& name);
#endif
