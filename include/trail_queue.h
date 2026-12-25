/* Sprite trail queue (0x40b560-0x40b600, 0xa8 bytes, W7_Queue in car_physics.cpp) and a five-vector holder (0x40b8d0-0x40c0d0). */
// Formerly include/unk_40b560.h.
#ifndef TRAIL_QUEUE_H
#define TRAIL_QUEUE_H
#include <vector>
#include <string.h>
#include "vec2.h"
#include "color.h"                   // 2026-12-19 (iteration 277): TrailQueue::color

class TrailQueue {
public:
    TrailQueue();                      // 0x40b4e0
    // 2026-12-24 (iteration 344): written out: it stands behind the ctype guard of src/unk_45e480.cpp, where VC6 puts explicit inline members.
    ~TrailQueue() {}                   // 0x4649f0
    void Clear();                      // 0x40b560
    void Push(int corner, int time);   // 0x40b580
    void Draw(int now);                // 0x40b600
#if 0 // 2026-12-19 (iteration 277): the colours are Color (the queue is Car::queue, CarEventQueue of include/unk_45e480.h: its four 4-byte
      // elements at 0x00 have the empty ctor / dtor (QueueId), and Draw passes them by value to the device's textured quad 0x108). Old line:
    DWORD color[4];                    // 0x00: alpha is the top byte
#endif
    Color color[4];                    // 0x00: alpha is the top byte (Color::a)
    // 2026-12-24 (iteration 336): Vec2 (the constructor builds 16 eight-byte elements). Previous lines: commit f36ec135.
    Vec2 quad[4][4];                   // 0x10: the four corners of each slot
    int time[4];                       // 0x90
    char used[4];                      // 0xa0
    int head;                          // 0xa4
};

// 2026-12-24 (iteration 348): was TimedEntry (an entry of these lists with its distance). Previous lines: commit 136fa465.
struct NearbyEntry {
    int entry;
    float distance;
};

// 2026-12-24 (iteration 341): GrowArray was the DrawContext (its `roots`, an Array<SceneNode*> at +0x124). Previous lines: commit 14e29c31.
class DrawContext;

// 2026-12-24 (iteration 348): was TimedLists (the things near a grid cell (Stage::FillCells); nothing in it is a time). Previous lines: commit 136fa465.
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
