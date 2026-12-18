#ifndef UNK_4AF230_H
#define UNK_4AF230_H
#include "rallytrophy.h"
#include <string>
#include "xstring_rep.h"         // 2026-12-17 (iteration 261): ModelRecordString's shared std::string part
struct ModelChunk {
    std::string name;
    unsigned int end;
};
struct ModelNamedValue {
    std::string name;
    unsigned int value;
};
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members (were ptr, size, capacity) and the destructor's TidyIn are the
// shared XStringRep (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead
// of the real destructor called through a cast. Old lines:
#if 0
struct ModelRecordString {
    ModelRecordString(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    ~ModelRecordString() { ((std::string*)this)->~basic_string(); }
#endif
struct ModelRecordString : XStringRep {
    ModelRecordString(const std::allocator<char>& a = std::allocator<char>()) : XStringRep(a) { Tidy(false); }
    ~ModelRecordString() { TidyIn(true); }
    void Tidy(bool built); // 0x402700
    void Assign(const std::string&, unsigned int, unsigned int); // 0x4024f0
#if 0 // 2026-12-17 (iteration 261): XStringRep's. Old lines:
    std::allocator<char> alloc;
    char* ptr;
    unsigned int size, capacity;
#endif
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
