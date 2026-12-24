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

struct QStage {
    char pad[0x14];
    unsigned id;       // +0x14: sort key
};

// The textures of a draw item (up to three stages); the same word SetTexture takes.
struct QMaterial {
    QStage* stage[3];
};

// One queued draw item (opaque/transparent lists a/b/c of DrawQueueX).
struct QItem {
    union {
        int key;       // 0x0: passed to SetTexture
        QMaterial* material;
    };
    char pad[0xc];
    float depth;       // 0x10
    QTexture* tex;     // 0x14
    QMatrixOwner* matrix; // 0x18 (null = identity)
    char pad1c[0x14];
    unsigned state0;   // 0x30
    unsigned state1;   // 0x34
};

// 2026-12-24 (iteration 336): CStr moved to include/cstr.h. Previous lines: commit f36ec135.
#include "cstr.h"

#endif
