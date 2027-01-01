// ColHolder: owns the collision model of a model object.
#include <string>
#include "col_model.h"
#include "car_body.h"

#include "model_triangle_cache.h"  // MeshNode

// ColHolder must derive from ColPtr, whose inline constructor clears the flag, for the match.
// FUNCTION: RALLYTROPHY 0x41b7f0
// SYMBOL: ??0ColHolder@@QAE@PAUColOwner@@H@Z
// SYMBOL: ??0ColHolder@@QAE@PAVModelObject@@H@Z
// History: analysis/history/col_holder.md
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
