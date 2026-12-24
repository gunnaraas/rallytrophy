/* Sprite trail queue (0x40b560-0x40b600, 0xa8 bytes, W7_Queue in unk_45ad10.cpp) and a five-vector holder (0x40b8d0-0x40c0d0). */
#ifndef UNK_40B560_H
#define UNK_40B560_H
#include <vector>
#include <string.h>
#include "vec2.h"
#include "color.h"                   // 2026-12-19 (iteration 277): TrailQueue::color

class TrailQueue {
public:
    TrailQueue();                      // 0x40b4e0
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

struct TimedEntry {
    int ptr;
    float key;
};

// Plain int vector the 0x40b9b0 routine appends to (begin 0x124, end 0x128, size 0x12c, cap 0x130, grow 0x134).
struct GrowArray {
    BYTE pad[0x124];
    int* begin;
    int* end;
    int size;
    int cap;
    int grow;
    // The game's growable array append (see Array<T>::Add in rallytrophy.h).
    void Add(int item)
    {
        if (size == cap) {
            int* data = (int*)operator new((cap + grow) * sizeof(int));
            memcpy(data, begin, cap * sizeof(int));
            cap += grow;
            operator delete(begin);
            begin = data;
            end = begin + size;
        }
        *end = item;
        size++;
        end++;
    }
};

class TimedLists {
public:
    TimedLists();                      // 0x40b8d0
    ~TimedLists();                     // 0x40b930
    void Collect(GrowArray* out);      // 0x40b9b0
    void InsertA(int ptr, float key);  // 0x40bb40
    void InsertB(int ptr, float key);  // 0x40bd30
    void PushC(int v);                 // 0x40bf20
    void PushD(int v);                 // 0x40c0d0
    void PushE(int v);                 // 0x40c280
    std::vector<TimedEntry> a, b;      // 0x00, 0x10
    std::vector<int> c, d, e;          // 0x20, 0x30, 0x40
};
#endif
