// Stage loader containers and small helpers (0x40c280-0x40c7e0).
#include <string>
#include "rallytrophy.h"
#include "unk_40c280.h"
#include "load_progress.h"

void __cdecl StageConstruct(int* p, const int& v); // 0x403140 (std::_Construct, out of line in the original)

// VC6 std::vector<int>::insert(iterator P, size_type M, const int& X) with the unreachable arms folded away.
static __forceinline void StageInsert(StageIntVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        unsigned int n = v->Size() + (M < v->Size() ? v->Size() : M);
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = s;
        for (int* f = v->first; f != P; ++f, ++q)
            StageConstruct(q, *f);
        v->Ufill(q, M, &X);
        v->Ucopy(P, v->last, q + M);
        v->Destroy(v->first, v->last);
        StageFree(v->first);
        v->end = s + n;
        v->last = s + v->Size() + M;
        v->first = s;
    } else if ((unsigned int)(v->last - P) < M) {
        v->Ucopy(P, v->last, P + M);
        v->Ufill(v->last, M - (v->last - P), &X);
        for (int* p = P; p != v->last; ++p)
            *p = X;
        v->last += M;
    } else {
        v->Ucopy(v->last - M, v->last, v->last);
        int* d = v->last;
        for (int* f = v->last - M; P != f; )
            *--d = *--f;
        for (int* p = P; p != P + M; ++p)
            *p = X;
        v->last += M;
    }
}

// FUNCTION: RALLYTROPHY 0x40c280
void StageVecs5::InsertBack5(int x)
{
    StageIntVec* v = &v4;
    StageInsert(v, v->last, 1, x);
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

// FUNCTION: RALLYTROPHY 0x40c520
StageLoader::StageLoader()
{
}

// FUNCTION: RALLYTROPHY 0x40c5e0
StageLoader::~StageLoader()
{
}

// FUNCTION: RALLYTROPHY 0x40c6f0
SampleHolder::SampleHolder() : sample(0)
{
}

// FUNCTION: RALLYTROPHY 0x40c700
// The header's empty-destructor members reproduce the original SEH state 4; the true owner class is still unknown.
SampleHolder::~SampleHolder()
{
    if (sample != 0)
        DAT_0056b0b0->ReleaseSample((Sample*)sample);
}

// Compiler-generated $E initialisers and atexit registrations of these globals.
LoadSpan DAT_00508490(0.0f, 0.05f);
LoadSpan DAT_00508488(0.05f, 0.05f);

// FUNCTION: RALLYTROPHY 0x40c790
// SYMBOL: _$E18
void Anchor40c790();

// FUNCTION: RALLYTROPHY 0x40c7b0
// SYMBOL: _$E20
void Anchor40c7b0();

// FUNCTION: RALLYTROPHY 0x40c7e0
// SYMBOL: _$E23
void Anchor40c7e0();

// FUNCTION: RALLYTROPHY 0x40c800
// SYMBOL: _$E25
void Anchor40c800();
