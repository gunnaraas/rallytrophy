#ifndef UNK_4AF230_H
#define UNK_4AF230_H
#include "rallytrophy.h"
#include <string>
struct ModelChunk {
    std::string name;
    unsigned int end;
};
struct ModelNamedValue {
    std::string name;
    unsigned int value;
};
struct ModelRecordString {
    ModelRecordString(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    ~ModelRecordString() { ((std::string*)this)->~basic_string(); }
    void Tidy(bool built); // 0x402700
    void Assign(const std::string&, unsigned int, unsigned int); // 0x4024f0
    std::allocator<char> alloc;
    char* ptr;
    unsigned int size, capacity;
};
struct ModelPartRecord {
    ModelPartRecord();
    ModelRecordString name;
    int value;
    Matrix transform;
    Vector3 first, second;
    int flags;
    Vector3 third;
    float scalar;
    Vector3 fourth, fifth;
};
int __cdecl ReadModelInt(File* file);
char __cdecl ReadModelByte(File* file);
std::string* __cdecl ReadModelString(File* file);
float __cdecl ReadModelFloat(File* file);
Vector3* __cdecl ReadModelVector(File* file);
Matrix* __cdecl ReadModelMatrix(File* file);
ModelNamedValue* __cdecl ReadModelNamedValue(File* file);
void __cdecl SkipModelChunkRest(File* file, ModelChunk* chunk);
ModelPartRecord* __cdecl ReadModelPart(File* file);
unsigned int __cdecl ModelPartFlagsFromName(const std::string& name);
#endif
