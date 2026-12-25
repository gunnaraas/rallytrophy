// 2026-12-14 (TU split, iteration 172): 0x41b7f0..0x41b9e0, the TU between the ctype<wchar_t>::id pairs 0x41b7c0 and 0x41b9f0: ColHolder / ColPtr
// (formerly the tail of unk_419f00.cpp) and BodyAttachRef::Update 0x41b9e0 (formerly the first function of unk_41b9e0.cpp, whose CarBody code
// 0x41ba30.. is the next TU).
// Formerly src/unk_41b7f0.cpp.
#include <string>
#include "col_model.h"
#include "car_body.h"

#include "mesh_model.h"            // 2026-12-19 (iteration 274): MeshModel (the bounds the ColHolder copies)
#include "model_triangle_cache.h"  // MeshNode
#if 0 // 2026-12-19 (iteration 274): the source is the mesh node's SceneBounds (MeshModel::bounds). Old line:
struct ColSrc { int f[11]; char flag; };
#endif

// FUNCTION: RALLYTROPHY 0x41b7f0
// ColHolder derives from ColPtr, whose inline constructor clears the flag: the flag store then precedes the
// EH state-0 store (base constructed) as in the original. A ColPtr member with flag(0) in the init list cannot.
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@H@Z
// 2026-12-15 (iteration 218): ColOwner is ModelObject; the symbol is now
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@H@Z
// 2026-12-19 (iteration 274): the box is the mesh's SceneBounds (previous body lines `ColSrc* s = (ColSrc*)o->meshes.At(0);`,
// `p = new ColModel(s, x);` and the eleven `box.f[i] = s->f[i];` copies with `box.flag = s->flag;`: commit 893319e).
ColHolder::ColHolder(ModelObject* o, int x)
{
    MeshNode* s = o->meshes.At(0);
    model = new ColModel(s, x);
    box = s->bounds;
}

// FUNCTION: RALLYTROPHY 0x41b8c0
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@HH@Z
// 2026-12-15 (iteration 218): ColOwner is ModelObject; the symbol is now
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@HH@Z
// 2026-12-19 (iteration 274): the box is the mesh's SceneBounds (previous body lines `ColSrc* s = (ColSrc*)o->meshes.At(0);`,
// `p = new ColModel(s, a, b);` and the eleven `box.f[i] = s->f[i];` copies with `box.flag = s->flag;`: commit 893319e).
ColHolder::ColHolder(ModelObject* o, int a, int b)
{
    MeshNode* s = o->meshes.At(0);
    model = new ColModel(s, a, b);
    box = s->bounds;
}

// FUNCTION: RALLYTROPHY 0x41b990
// 2026-12-15 (iteration 219): was ColPtr::~ColPtr() (ColPtr, a base of ColHolder, is merged into it; see include/unk_419f00.h).
ColHolder::~ColHolder()
{
    delete model;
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
    if (model != 0) {
        model->FreeVerts();
    }
}

