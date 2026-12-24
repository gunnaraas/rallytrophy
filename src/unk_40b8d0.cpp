// 2026-12-14 (TU split, iteration 172): fourth TU of the split (0x40b8d0..0x40c4a0, pair 0x40c4c0): TimedLists and the std::vector instances it needs (0x40c280 vector<int>::insert, 0x40c430
// 2026-12-14 (TU split, iteration 172): _Ucopy/_Ufill/_Construct for the 8-byte TimedEntry), template COMDATs that sit with their user.
// Stage loader containers and small helpers (0x40c280-0x40c7e0).
#include <windows.h>
#include <string>
#include <vector>
#include "unk_481390.h"
#include "rallytrophy.h"
#include "hud_layout.h"
#include "unk_40b560.h"
#include "unk_40c280.h"

// 2026-12-24 (iteration 336): StageInsert was the std::vector<int>::push_back. Previous lines: commit f36ec135.


// FUNCTION: RALLYTROPHY 0x40b8d0
TimedLists::TimedLists()
{
}

// FUNCTION: RALLYTROPHY 0x40b930
TimedLists::~TimedLists()
{
}

// Entry payload: the handle at +4 is what Collect appends.
struct TimedItem {
    int unk0;
    int handle; // +0x4
};

static __forceinline void AddHandles(std::vector<TimedEntry>& v, GrowArray* out)
{
    for (std::vector<TimedEntry>::iterator it = v.begin(); it != v.end(); ++it)
        out->Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40b9b0
// History: second loop's slots drifted (9 bytes) with a pointer param; a reference local `o` for the second loop matches.
void TimedLists::Collect(GrowArray* out)
{
    AddHandles(b, out);
    GrowArray& o = *out;
    for (std::vector<TimedEntry>::iterator it = a.begin(); it != a.end(); ++it)
        o.Add(((TimedItem*)it->ptr)->handle);
}

// FUNCTION: RALLYTROPHY 0x40bb40
void TimedLists::InsertA(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = a.begin();
    while (it != a.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    a.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bd30
void TimedLists::InsertB(int ptr, float key)
{
    std::vector<TimedEntry>::iterator it = b.begin();
    while (it != b.end() && it->key <= key) ++it;
    TimedEntry e = { ptr, key };
    b.insert(it, e);
}

// FUNCTION: RALLYTROPHY 0x40bf20
void TimedLists::PushC(int v)
{
    c.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c0d0
void TimedLists::PushD(int v)
{
    d.push_back(v);
}


// FUNCTION: RALLYTROPHY 0x40c280
void TimedLists::PushE(int v)
{
    e.push_back(v);
}

// FUNCTION: RALLYTROPHY 0x40c430
StagePair* __stdcall StageUcopy(StagePair* f, StagePair* l, StagePair* d)
{
    for (; f != l; ++f, ++d)
        new (d) StagePair(*f);
    return d;
}

// FUNCTION: RALLYTROPHY 0x40c470
void __stdcall StageUfill(StagePair* d, unsigned int n, StagePair* x)
{
    for (; n > 0; --n, ++d)
        new (d) StagePair(*x);
}

// FUNCTION: RALLYTROPHY 0x40c4a0
void __cdecl StageConstructPair(StagePair* p, const StagePair& v)
{
    new (p) StagePair(v);
}

