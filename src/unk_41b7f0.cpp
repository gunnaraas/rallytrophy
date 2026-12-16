// 2026-12-14 (TU split, iteration 172): 0x41b7f0..0x41b9e0, the TU between the ctype<wchar_t>::id pairs 0x41b7c0 and 0x41b9f0: ColHolder / ColPtr
// (formerly the tail of unk_419f00.cpp) and BodyAttachRef::Update 0x41b9e0 (formerly the first function of unk_41b9e0.cpp, whose CarBody code
// 0x41ba30.. is the next TU).
#include <string>
#include "unk_419f00.h"
#include "unk_41b9e0.h"

struct ColSrc { int f[11]; char flag; };

// FUNCTION: RALLYTROPHY 0x41b7f0
// ColHolder derives from ColPtr, whose inline constructor clears the flag: the flag store then precedes the
// EH state-0 store (base constructed) as in the original. A ColPtr member with flag(0) in the init list cannot.
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@H@Z
// 2026-12-15 (iteration 218): ColOwner is ModelObject; the symbol is now
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@H@Z
ColHolder::ColHolder(ModelObject* o, int x)
{
    ColSrc* s = (ColSrc*)o->meshes.At(0);
    p = new ColModel(s, x);
    box.f[0] = s->f[0]; box.f[1] = s->f[1]; box.f[2] = s->f[2]; box.f[3] = s->f[3];
    box.f[4] = s->f[4]; box.f[5] = s->f[5]; box.f[6] = s->f[6]; box.f[7] = s->f[7];
    box.f[8] = s->f[8]; box.f[9] = s->f[9]; box.f[10] = s->f[10];
    box.flag = s->flag;
}

// FUNCTION: RALLYTROPHY 0x41b8c0
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@HH@Z
// 2026-12-15 (iteration 218): ColOwner is ModelObject; the symbol is now
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@HH@Z
ColHolder::ColHolder(ModelObject* o, int a, int b)
{
    ColSrc* s = (ColSrc*)o->meshes.At(0);
    p = new ColModel(s, a, b);
    box.f[0] = s->f[0]; box.f[1] = s->f[1]; box.f[2] = s->f[2]; box.f[3] = s->f[3];
    box.f[4] = s->f[4]; box.f[5] = s->f[5]; box.f[6] = s->f[6]; box.f[7] = s->f[7];
    box.f[8] = s->f[8]; box.f[9] = s->f[9]; box.f[10] = s->f[10];
    box.flag = s->flag;
}

// FUNCTION: RALLYTROPHY 0x41b990
// 2026-12-15 (iteration 219): was ColPtr::~ColPtr() (ColPtr, a base of ColHolder, is merged into it; see include/unk_419f00.h).
ColHolder::~ColHolder()
{
    delete p;
}


// 2026-12-15 (iteration 239): BodyAttachRef was a view of ColHolder (its p is the ColModel, whose 0x41b530 is FreeVerts); old text:
#if 0
void BodyAttachRef::Update()   // (its FUNCTION marker line is the one above ColHolder::Update below)
{
    if (p != 0) {
        p->Update();
    }
}
#endif

// FUNCTION: RALLYTROPHY 0x41b9e0
void ColHolder::Update()
{
    if (p != 0) {
        p->FreeVerts();
    }
}

