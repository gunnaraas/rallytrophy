// 0x41b7f0..0x41b9e0, the TU between the ctype<wchar_t>::id pairs 0x41b7c0 and 0x41b9f0: ColHolder, up to ColHolder::Update 0x41b9e0; the CarBody code
// 0x41ba30.. is the next TU.
#include <string>
#include "col_model.h"
#include "car_body.h"

#include "mesh_model.h"            // MeshModel (the bounds the ColHolder copies)
#include "model_triangle_cache.h"  // MeshNode

// FUNCTION: RALLYTROPHY 0x41b7f0
// ColHolder derives from ColPtr, whose inline constructor clears the flag: the flag store then precedes the
// EH state-0 store (base constructed) as in the original. A ColPtr member with flag(0) in the init list cannot.
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@H@Z
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@H@Z
ColHolder::ColHolder(ModelObject* o, int x)
{
    MeshNode* s = o->meshes.At(0);
    model = new ColModel(s, x);
    box = s->bounds;
}

// FUNCTION: RALLYTROPHY 0x41b8c0
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@HH@Z
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@HH@Z
ColHolder::ColHolder(ModelObject* o, int a, int b)
{
    MeshNode* s = o->meshes.At(0);
    model = new ColModel(s, a, b);
    box = s->bounds;
}

// FUNCTION: RALLYTROPHY 0x41b990
ColHolder::~ColHolder()
{
    delete model;
}


// FUNCTION: RALLYTROPHY 0x41b9e0
void ColHolder::Update()
{
    if (model != 0) {
        model->FreeVerts();
    }
}
