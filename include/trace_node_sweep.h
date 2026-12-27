// Swept-sphere trace of a scene node against its model triangles (0x4bb3a0).
#pragma once
#include <string>
#include <vector>
#include "scene_object.h"
#include "light.h"

// TraceRay passes its type-1 nodes as ModelObjects.
#include "model_object.h"
#include "model_triangle_cache.h"
float __cdecl TraceNodeSweep(ModelObject* n);   // original: FUN_004bb3a0
