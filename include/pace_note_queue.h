/* The queue of pace-note pictures (PaceNoteQueue 0x40b4e0-0x40b600, 0xa8 bytes) and NearbyLists, five lists (0x40b8d0-0x40c280). */
#ifndef PACE_NOTE_QUEUE_H
#define PACE_NOTE_QUEUE_H
#include <vector>
#include <string.h>
#include "vec2.h"
#include "color.h"                   // PaceNoteQueue::color

class PaceNoteQueue {
public:
    PaceNoteQueue();                   // 0x40b4e0
    // Written out: it stands behind the ctype guard of src/car.cpp, where VC6 puts explicit inline members.
    ~PaceNoteQueue() {}                // 0x4649f0
    void Clear();                      // 0x40b560
    void Push(int corner, int time);   // 0x40b580
    void Draw(int now);                // 0x40b600
    Color color[4];                    // 0x00: alpha is the top byte (Color::a)
    Vec2 quad[4][4];                   // 0x10: the four corners of each slot
    int time[4];                       // 0x90
    char used[4];                      // 0xa0
    int head;                          // 0xa4
};

// One entry of the lists below with its distance.
struct NearbyEntry {
    int entry;
    float distance;
};

class DrawContext;

// The things near a grid cell (Stage::FillCells).
class NearbyLists {
public:
    NearbyLists();                      // 0x40b8d0
    ~NearbyLists();                     // 0x40b930
    void Collect(DrawContext* out);    // 0x40b9b0
    void InsertObject(int ptr, float key); // 0x40bb40
    void InsertBlock(int ptr, float key); // 0x40bd30
    void AddColModel(int v);           // 0x40bf20
    void AddResetPoint(int v);         // 0x40c0d0
    void AddPaceNote(int v);           // 0x40c280
    std::vector<NearbyEntry> objects, blocks; // 0x00, 0x10
    std::vector<int> colModels, resetPoints, paceNotes; // 0x20, 0x30, 0x40
};
#endif
