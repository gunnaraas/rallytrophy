#ifndef UNK_416240_H
#define UNK_416240_H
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
struct S10CellSub {
    unsigned Size() const { return first == 0 ? 0 : last - first; }
    char pad[0x44];
    S10Zone** first;                 // 0x44 (cell+0x50)
    S10Zone** last;                       // 0x48 (cell+0x54)
};
struct S10Cell {
    char pad[0xc];
    S10CellSub sub;                  // 0xc
};
class S10Stage {
public:
    char pad0[0x24cc];
    int soundPointCount;             // 0x24cc (zones exist when nonzero)
    void* SoundForRoll(int i);       // 0x416240
    S10Zone* FindZone(float* p);     // 0x416980: nearest zone to p in its cell (XZ distance < 1000)
    S10Cell* Cell(float* p);         // 0x411080
    void Save(class File* f);        // 0x416e70
};
struct S10Vec {
    int pad0;
    S10Rec* first;                   // 4
    S10Rec* last;                    // 8
    S10Rec* end;                     // 0xc
    unsigned Size() const { return first == 0 ? 0 : last - first; }
    void Insert(S10Rec* pos, unsigned n, const S10Rec* val); // 0x416a40
};
#endif
