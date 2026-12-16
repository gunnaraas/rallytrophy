#ifndef UNK_416240_H
#define UNK_416240_H
#include <vector>
// Stage helpers 0x416240-0x416ef0 (zone lookup, 0x48-element vector insert, save block).
struct S10Rec {                      // 0x48-byte element (copy helper 0x416d40, dtor 0x402c90)
    int d[18];
    S10Rec();
    ~S10Rec();
};
struct S10Zone {                     // surface zone (see SurfaceZone, unk_4666a0.h)
    char pad[0x14];
    float pos[3];                    // 0x14: centre
};
// 2026-12-15 (iteration 221): S10CellSub / S10Cell / S10Sound / S10Stage retired: the object is the Stage (StCell, StSample, Stage::SoundForRoll / FindZone / Save in include/stage.h); old lines:
#if 0
struct S10CellSub {
    char pad[0x40];
    std::vector<S10Zone*> zones;     // 0x40 (first at cell+0x50, last at cell+0x54)
};
struct S10Cell {
    char pad[0xc];
    S10CellSub sub;                  // 0xc
};
struct S10Sound {                    // one surface sound slot (SurfaceSound, unk_4666a0.h)
    char data[0x2c];
};
class S10Stage {
public:
    char pad0[0x13f0];
    int saveHead;                    // 0x13f0: saved first (4 bytes)
    int saveHead2;                   // 0x13f4
    int saveBlock[0x80];             // 0x13f8: saved second (0x200 bytes)
    char pad1[0x2108 - 0x15f8];
    S10Sound sounds[0x10];           // 0x2108: surface sounds, 0x2c bytes each
    char pad2[0x24cc - 0x23c8];
    int soundPointCount;             // 0x24cc (zones exist when nonzero)
    S10Sound* SoundForRoll(int i);       // 0x416240
    S10Zone* FindZone(float* p);     // 0x416980: nearest zone to p in its cell (XZ distance < 1000)
    S10Cell* Cell(float* p);         // 0x411080
    void Save(class File* f);        // 0x416e70
};
#endif
struct S10Vec {
    int pad0;
    S10Rec* first;                   // 4
    S10Rec* last;                    // 8
    S10Rec* end;                     // 0xc
    unsigned Size() const { return first == 0 ? 0 : last - first; }
    void Insert(S10Rec* pos, unsigned n, const S10Rec* val); // 0x416a40
};
#endif
