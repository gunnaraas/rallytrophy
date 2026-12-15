#ifndef UNK_4BC680_H
#define UNK_4BC680_H
// End of game code (0x4bc680-0x4bcf70): shared vector<void*> instantiations, a tiny char* holder and the
// transparent/opaque draw queue (global 0x57bda0; its vectors sit at 0x581db4/0x581dc4/0x581dd4).
#include <vector>
#include "unk_4b7a40.h"
// 2026-12-14 (iteration 175): QDevice is DrawDevice and DrawQueueX is DrawQueue (unk_4b7a40.h).

class QTexture {
public:
    virtual void S0();
    virtual void Upload();                         // 0x4
    int frame;                                     // +4
};

// Owner of a draw item's transform: the 4x4 matrix handed to the renderer sits at +0x60.
struct QMatrixOwner {
    char pad[0x60];
    float world[16];   // +0x60
};

// One queued draw item (opaque/transparent lists a/b/c of DrawQueueX).
struct QItem {
    int key;           // 0x0
    char pad[0x10];
    QTexture* tex;     // 0x14
    QMatrixOwner* matrix; // 0x18 (null = identity)
};

class CStr {
public:
    ~CStr();                       // 0x4bc8b0
    void Set(const char* s);       // 0x4bc8c0
    const char* Get();             // 0x4bc930
    char* p;
};

#endif
