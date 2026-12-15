// Replay/ghost record list and mesh-set helpers (0x4018f0-0x4021b0).
#ifndef UNK_4018F0_H
#define UNK_4018F0_H
#include <windows.h>

// 2026-12-15 (iteration 227): RecFile is File (rallytrophy.h; ctor 0x4a4d40, dtor 0x4a4d90, Open 0x4a4f50, Close 0x4a5d00, Write 0x4a5e90,
// Read 0x4a5e00).
#include "rallytrophy.h"
#include "model_object.h"
#if 0
// Buffered file object (ctor 0x4a4d40, dtor 0x4a4d90); size from the 0x4078-byte frame of 0x401920.
class RecFile {
public:
    RecFile();                         // 0x4a4d40
    ~RecFile();                        // 0x4a4d90
    bool Open(const char* name, int mode); // 0x4a4f50
    void Close();                      // 0x4a5d00
    void Write(const void* p, int n);  // 0x4a5e90
    void Read(void* p, int n);         // 0x4a5e00
    BYTE b[0x4078];
};
#endif

struct RecNode { BYTE b[0x5c]; RecNode* next; };

// Replay record list (embedded in the Car; the existing ReplayRecorder in unk_4654f0.h has the same methods).
class RecList {
public:
    void Stop();                       // 0x4013b0
    void Reset();                      // 0x401880
    RecNode* Alloc();                  // 0x4018d0
    void Append(RecNode* n);           // 0x4018f0
    BOOL Save(const char* name);       // 0x401920
#if 0
    BOOL WriteTo(RecFile* f);          // 0x4019e0
#endif
    BOOL WriteTo(File* f);             // 0x4019e0
    BOOL Load(const char* name);       // 0x401a40
#if 0
    BOOL ReadFrom(RecFile* f);         // 0x401b00
#endif
    BOOL ReadFrom(File* f);            // 0x401b00
    BYTE unk0[0x10];
    RecNode* head;                     // 0x10
    RecNode* tail;                     // 0x14
    BYTE unk18[8];
    int count;                         // 0x20
    int extra;                         // 0x24
    BYTE unk28[4];
};

// Interpolated mesh set (0x20 bytes): ctor 0x401c10, dtor 0x401c30, loader 0x401cf0, SetAngle 0x4021b0.
// 2026-12-15 (iteration 228): was named MeshVec, which unk_4b83a0.h (include/unk_4af950.h) uses for a std::vector<EntryMesh*>; renamed. Old lines:
#if 0
struct MeshVec { float f[3]; ~MeshVec() {} };      // empty dtor 0x402c90
struct MeshElem { float* dst; MeshVec* a; MeshVec* b; }; // dst: 6 floats (position, normal) written by the spline
#endif
struct MeshPoint { float f[3]; ~MeshPoint() {} };  // empty dtor 0x402c90
struct MeshElem { float* dst; MeshPoint* a; MeshPoint* b; }; // dst: 6 floats (position, normal) written by the spline
class MeshSet {
public:
    MeshSet();                         // 0x401c10
    ~MeshSet();                        // 0x401c30 (out-of-line, non-virtual)
    void Interp(float t);              // 0x4021b0
    void Load(class ModelFile* file);  // 0x401cf0: the frameNN parts of a loaded model (include/unk_4af950.h)
    int loop;                          // 0x00
    int frames;                        // 0x04
    int count;                         // 0x08
    // 2026-12-15 (iteration 228): owner is the animation's model-part object (MeshSetLoader::Load copies the first frame part; PropStage::Load sets its id and
    // flags its materials; Interp writes its position at +0x14); was `struct Owner { virtual ~Owner(); }* owner;`.
#if 0
    struct Owner { virtual ~Owner(); }* owner; // 0x0c
#endif
    ModelObject* owner;                // 0x0c
    MeshElem* elems;                   // 0x10
#if 0
    MeshVec tint;                      // 0x14
#endif
    MeshPoint tint;                      // 0x14
};
#endif
