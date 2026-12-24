// MeshList (0x4a65c0..0x4a6840, ~MeshNode 0x4a66a0).
// 2026-12-14 (iteration 173): split from model_triangle_cache.cpp: one TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40;
// this TU ends with the pair at 0x4a6860 (tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md
#define LOADING_SCREEN_FULL_LAYOUT
#define SPRITE_EH_LAYOUT
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "model_triangle_cache.h"
#include "loading_screen.h"
#include "unk_4acd60.h"
#include "x87_xform.h"

typedef char SpriteSizeCheck[sizeof(Sprite) == 0xd4 ? 1 : -1];
typedef char TextureSizeCheck[sizeof(Texture) == 0x68 ? 1 : -1];


// FUNCTION: RALLYTROPHY 0x4a66a0
// SYMBOL: ??1MeshNode@@QAE@XZ
// Compiler-generated MeshNode destructor (jumps to ~MeshModel); Copy's delete[] passes it to the vector dtor helper.
typedef void Generated_4a66a0();
// Defined before MeshList::Copy on purpose (2026-12-14, iteration 173): the first function of a TU compiles with a cloned
// epilogue (236 bytes instead of 217); the original TU began with a function the linker dropped (unreferenced COMDAT).
// Any function placed first restores the exact Copy; address order is irrelevant to match.py.

// FUNCTION: RALLYTROPHY 0x4a6840
int MeshList::Count()
{
    MeshNode* node = head;
    if (!node)
        return 0;
    int count = 1;
    for (node = node->next; node; node = node->next)
        count++;
    return count;
}

// FUNCTION: RALLYTROPHY 0x4a65c0
MeshList* MeshList::Copy(const MeshList* source)
{
    MeshNode* old = head;
    while (old) {
        MeshNode* next = old->next;
        delete[] old; // original bug: array delete of nodes that were allocated with plain new
        old = next;
    }
    MeshNode* tail = 0;
    const MeshNode* from = source->head;
    head = 0;
    while (from) {
        MeshNode* node = new MeshNode;
        node->radius = from->radius;
        node->radiusSquared = from->radiusSquared;
        node->MeshModel::operator=(*from);
        node->next = 0;
        if (tail)
            tail->next = node;
        else
            head = node;
        tail = node;
        from = from->next;
    }
    return this;
}

// FUNCTION: RALLYTROPHY 0x4a66b0
MeshList::~MeshList()
{
    MeshNode* node = head;
    while (node) {
        MeshNode* next = node->next;
        delete node;
        node = next;
    }
}

// FUNCTION: RALLYTROPHY 0x4a6790
MeshNode* MeshList::FindByRadius(float radius)
{
    MeshNode* found = head;
    if (!found)
        return found;
    int bits = *(int*)&radius;
    bits = (bits & 0x80000000) ? 0 : bits; // negative radii (sign bit set) search as zero
    while (found->next && *(int*)&found->next->radius < bits)
        found = found->next;
    return found;
}

// FUNCTION: RALLYTROPHY 0x4a6800
MeshNode* MeshList::At(int index)
{
    MeshNode* node = head;
    if (!node)
        return 0;
    int i = 0;
    while (node->next && i < index) {
        node = node->next;
        i++;
    }
    return i == index ? node : 0;
}

// FUNCTION: RALLYTROPHY 0x4a66e0
void MeshList::Insert(const MeshModel* mesh, float radius)
{
    MeshNode* node = new MeshNode;
    node->radiusSquared = radius * radius;
    node->radius = radius;
    node->MeshModel::operator=(*mesh);
    node->next = 0;
    MeshNode* previous = 0;
    MeshNode* following = head;
    while (following && following->radius < radius) {
        previous = following;
        following = following->next;
    }
    if (!previous)
        head = node;
    else
        previous->next = node;
    node->next = following;
}

// FUNCTION: RALLYTROPHY 0x4a67d0
// Defined after ModelObject::Draw on purpose: see the 0x4a73d0 note (nothrow deduction removes Draw's EH frame).
MeshNode* MeshList::FindByRadiusSquared(float radiusSquared)
{
    MeshNode* found = head;
    if (!found)
        return found;
    int bits = *(int*)&radiusSquared;
    while (found->next && *(int*)&found->next->radiusSquared < bits)
        found = found->next;
    return found;
}

// Empty or one-line members the linker folded with an identical function of another class (2026-12-24, iteration 340).
MeshList::MeshList() : head(0) {}
