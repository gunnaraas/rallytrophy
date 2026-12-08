// BMF model chunk readers (0x4b13c0-0x4b1af0).
#include "unk_4b13c0.h"
#include "unk_4ba440.h"
#include "view_object.h"
#include "unk_481390.h"
#include <string.h>

struct V3 { float x, y, z; };
struct NegSrc { float* Negate(float* out) const; }; // 0x4203b0 Vec3::operator-

// FUNCTION: RALLYTROPHY 0x4b13c0
// The entry's first 0x30 bytes are a SceneBounds (same fields ModelFile::ReadMesh fills); the third vector is stored
// through its typed ScenePoint members (a plain field-wise copy that VC6 forwards).
// History: analysis/history/unk_4b13c0.md
SceneEntry* ModelLoader::ReadMesh(File* file, unsigned int size)
{
    SceneEntry* e = new SceneEntry;
    int start = FUN_004a5fc0(file);
    Vector3 center, min;
    ScenePoint max;
    int flags = FUN_004af230(file);
    center = *FUN_004af4b0(file);
    float radius = FUN_004af490(file);
    min = *FUN_004af4b0(file);
    max = *(ScenePoint*)FUN_004af4b0(file);
    SceneBounds* bounds = (SceneBounds*)e; // EntryBase: the entry starts with its bounds
    bounds->c = *(ScenePoint*)&center;
    bounds->d = bounds->e = radius;
    bounds->a = *(ScenePoint*)&min;
    bounds->b = max;
    if (flags & 1)
        bounds->flags |= 1;
    if (flags & 2)
        bounds->flags |= 2;
    while ((unsigned)(FUN_004a5fc0(file) - start) < size) {
        ModelNamedValue* n = FUN_004af560(file);
        if (n->name.compare("VERTEXLIST") == 0)
            ReadVertices(file, e);
        else if (n->name.compare("POLYLIST") == 0)
            ReadPolys(file, e);
        else if (n->name.compare("BATCH") == 0)
            ReadBatch(file, e);
        else if (n->name.compare("BATCH2") == 0)
            ReadBatchSmall(file, e);
        else
            FUN_004af710(file, (ModelChunk*)n);
    }
    return e;
}

// FUNCTION: RALLYTROPHY 0x4b1640
// sizeof(ShadowObject) is 0x178 (its empty-destructor members sit at 0x128/0x138/0x148 as in the unwind table).
// Plain memcpy into o->local; the translation clear goes through a ScenePoint& (not the copy through a
// SceneTransform&).
// History: analysis/history/unk_4b13c0.md
void ModelLoader::ReadLight(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    int type = FUN_004af230(file);
    ShadowObject* o;
    if (type == 0)
        o = new ShadowObject;
    else if (type == 1)
        o = new ShadowObjectB;
    else
        o = new ShadowCaster;
    Vector3 v = *FUN_004af4b0(file);
    float vx = v.x, vy = v.y, vz = v.z;
    float a = FUN_004af490(file);
    FUN_004af230(file);
    FUN_004af490(file);
    FUN_004af490(file);
    int flag = FUN_004af230(file);
    FUN_004af490(file);
    float b = FUN_004af490(file);
    float c = FUN_004af490(file);
    float d = FUN_004af490(file);
    o->q128.a = vx;
    o->q128.b = vy;
    o->q128.d = 0;
    o->q128.c = vz;
    o->f174 = a;
    o->f170 = d;
    o->f16c = c;
    if (flag)
        o->f158 = b;
    else
        o->f158 = 10000.0f;
    ((ModelRecordString*)&o->name)->Assign(*(std::string*)rec, 0, std::string::npos);
    o->position = *(ScenePoint*)&rec->first;
    memcpy(&o->local, &rec->transform, sizeof(SceneTransform));
    // The translation row is cleared through a reference: under /Oa VC6 does not see it overlap the copy and
    // issues the clear first, as the 1.01 code does, so the copied translation survives (1.00 cleared it after).
    ScenePoint& translation = *(ScenePoint*)&o->local.m[12];
    translation.x = translation.y = translation.z = 0;
    o->boundsA.c = *(ScenePoint*)&rec->first;
    o->position.x = rec->first.x;
    o->position.y = rec->first.y;
    o->position.z = rec->first.z;
    o->boundsA.a = *(ScenePoint*)&rec->fourth;
    o->boundsA.b = *(ScenePoint*)&rec->fifth;
    o->boundsA.d = rec->scalar;
    o->boundsA.flags &= ~3;
    Attach(o, rec->value);
}

// FUNCTION: RALLYTROPHY 0x4b18b0
// ReadLight form: translation cleared through a ScenePoint& after a plain memcpy; second position copy is field-wise,
// the first an operator= copy.
// History: analysis/history/unk_4b13c0.md
void ModelLoader::ReadView(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    ViewObject* view = new ViewObject;
    view->nearPlane = FUN_004af490(file);
    view->farPlane = FUN_004af490(file);
    float fov = FUN_004af490(file);
    view->fov = fov;
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    memcpy(&view->local, &rec->transform, sizeof(view->local));
    // As in ReadLight: the translation clear goes through a reference so VC6 issues it ahead of the copy.
    ScenePoint& translation = *(ScenePoint*)&view->local.m[12];
    translation.x = translation.y = translation.z = 0;
    view->position.x = rec->first.x;
    view->position.y = rec->first.y;
    view->position.z = rec->first.z;
    Attach(view, rec->value);
}

// FUNCTION: RALLYTROPHY 0x4b19b0
void ModelLoader::ReadView2(File* file)
{
    ModelPartRecord* rec = FUN_004af730(file);
    ViewObject* view = new ViewObject;
    view->nearPlane = FUN_004af490(file);
    view->farPlane = FUN_004af490(file);
    view->fov = FUN_004af490(file);
    view->flag = FUN_004af230(file) != 0;
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    *(ScenePoint*)&view->local.m[0] = *(ScenePoint*)rec->transform.m[0];
    *(ScenePoint*)&view->local.m[4] = *(ScenePoint*)rec->transform.m[2];
    *(ScenePoint*)&view->local.m[8] = (ScenePoint&)-*(Vec3*)rec->transform.m[1];
    view->local.m[12] = view->local.m[13] = view->local.m[14] = 0;
    view->position = *(ScenePoint*)&rec->first;
    Attach(view, rec->value);
}
