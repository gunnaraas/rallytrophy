#define RT_FILE_TYPED_LAYOUT // File::Tell/Skip/AtEnd/Error/GetName (see rallytrophy.h; 2026-12-25, iteration 350: was RT_FILE_CHUNK_HELPERS)
// Formerly src/unk_4af230.cpp.
// 2026-12-14 (iteration 175): the model-file reader TU 0x4af230..0x4b2360: unk_4af950, unk_4b13c0 and unk_4b1af0 merged in (this file keeps the lowest-address name). Evidence: the non-COMDAT reader helpers 0x4af230..0x4af890 are called only from inside this range (byte scan of .text, iteration 174), one pair segment. Types unified first: ModelFile (unk_4af950.h, was ModelFile x2 + BmfReader + ModelLoader), DynamicMesh (dynamic_mesh.h), ModelOut -> SceneEntry; one Name()/CopyVec(); the dead Ins0/V11 helpers dropped. All functions identical to before except none changed bytes.
#include "model_file_records.h"
#include "model_upload.h"
#include <string.h>
// 2026-12-14 (TU merge): unk_4af960.cpp merged in (this file keeps the lowest-address name). Evidence: unk_4af960 holds 0x4af950, 0x4afec0, 0x4b0180, 0x4b0a30, 0x4b0e90 and this file's 0x4afe20, 0x4b0920, 0x4b0cd0 sit between them (interleave); 0x50233c is read from both halves (a constant, not mutable). RT_FILE_CHUNK_HELPERS is defined once at the very top (the old unk_4af960 half compiles identically with it). All 8 functions exact, no byte changes.
#include "model_file.h"
#include "mesh_model.h"
#include "stage_cell.h"
#include <math.h>
// BMF model chunk readers (0x4b13c0-0x4b1af0).
#include "light.h"
#include "view_object.h"
#include "car_particles.h"
#include "race.h"
// BMF model chunk readers: batch (0x2c / 0x24 byte vertices), vertex array and polylist.
#include <string>
#include <stdexcept>
#include "triangle_projection_includes.h"
#include "car_body_integration.h"

int g_modelLoadFlags;  // 0x57b95c
inline const std::string& Name(File* f) { return f->GetName(); }
// 2026-12-25 (iteration 350): BmfFileName was the File and its name (File::GetName). Previous lines: commit 136fa465.
// 2026-12-24 (iteration 340): this file uses std::string, std::vector, Vec3 and SceneTransform throughout; the stand-ins BStr, InsStr,
// BmfDirString, BatchStr, PStr, ModelRecordString, BmfString, BmfPath and BlkVec, and the discarded Bal(1) calls: commit 14e29c31.
// 2026-12-25 (iteration 350): MatView was the Sprite and its name. Previous lines: commit 136fa465.
static __forceinline void Zero3(Vec3& v) { v.x = v.y = v.z = 0; }

// 2026-12-15 (iteration 227): NegSrc retired (unused; the real Vec3::operator-() 0x4203b0 is in include/unk_481390.h).
#if 0
struct NegSrc { float* Negate(float* out) const; }; // 0x4203b0 Vec3::operator-
#endif

// Layout view of File: stream pointer then name.

// 2026-12-15 (iteration 242): BmfVertex, TriBuf and TmpN retired: the batch readers allocate EffectVertex (include/unk_47c460.h,
// the same 0x2c-byte vertex with the empty ctor/dtor the EH vector constructor gets), read each vertex record into a typed record
// temp (EffectVertex / Batch2Vertex below, the EH state the original has for it) and the triangle record into a plain
// `unsigned short tri[4]` (no EH state, as in the original's unwind map). Old text:
#if 0
struct BmfVertex { // 0x2c bytes, empty ctor/dtor (eh vector ctor 0x4c11f4)
    BmfVertex() {}
    ~BmfVertex() {}
    char b[0x2c];
};

struct TriBuf { TriBuf() {} ~TriBuf() {} unsigned short s[4]; };
template<int N> struct TmpN { TmpN() {} ~TmpN() {} unsigned int r[N]; };
#endif
// FUNCTION: RALLYTROPHY 0x4af230
int __cdecl ReadModelInt(File* file)
{
    file->Read(&file, 4);
    return (int)file;
}

// FUNCTION: RALLYTROPHY 0x4af250
char __cdecl ReadModelByte(File* file)
{
    file->Read(&file, 1);
    return (char)(int)file;
}

// FUNCTION: RALLYTROPHY 0x4af270
std::string* __cdecl ReadModelString(File* file)
{
    static std::string result;
    result = "";
    char c = ReadModelByte(file);
    while (c && !file->AtEnd()) {
        result += c;
        c = ReadModelByte(file);
    }
    return &result;
}

// FUNCTION: RALLYTROPHY 0x4af490
// 2026-12-24 (iteration 341): read into a float (was the pointer parameter reused as the buffer). Previous lines: commit a8c87605.
float __cdecl ReadModelFloat(File* file)
{
    float value;
    file->Read(&value, 4);
    return value;
}

// FUNCTION: RALLYTROPHY 0x4af4b0
Vec3* __cdecl ReadModelVector(File* file)
{
    static Vec3 result;
    file->Read(&result, 12);
    return &result;
}

// 2026-12-25 (iteration 355): the SceneTransform itself has its empty constructor inline here; the original calls one (0x490ad0) for this static.
struct ModelReadMatrix : SceneTransform { ModelReadMatrix(); }; // empty ctor 0x490ad0

// FUNCTION: RALLYTROPHY 0x4af500
SceneTransform* __cdecl ReadModelMatrix(File* file)
{
    static ModelReadMatrix result;
    file->Read(&result, 64);
    return &result;
}

// The linker folded this copy with the other empty constructors at 0x490ad0 (2026-12-24, iteration 346). Defined behind its only use, which calls it.
// 2026-12-24 (iteration 348): inline, defined behind the use, so the call stays: in the original the body is one of the inline ones (0x490ad0).
inline ModelReadMatrix::ModelReadMatrix()
{
}

// FUNCTION: RALLYTROPHY 0x4af560
ModelNamedValue* __cdecl ReadModelNamedValue(File* file)
{
    static ModelNamedValue result;
    file->Read(&result.value, 4);
    result.name = *ReadModelString(file);
    return &result;
}

// FUNCTION: RALLYTROPHY 0x4af710
// 2026-12-24 (iteration 341): the name is tested with length() (was a raw offset). Previous lines: commit a8c87605.
void __cdecl SkipModelChunkRest(File* file, ModelChunk* chunk)
{
    file->Skip(chunk->end - chunk->name.length() - 5);
}

// FUNCTION: RALLYTROPHY 0x4af730
ModelPartRecord* __cdecl ReadModelPart(File* file)
{
    static ModelPartRecord result;
    result.name = *ReadModelString(file);
    result.parent = ReadModelInt(file);
    result.transform = *ReadModelMatrix(file);
    result.position = *ReadModelVector(file);
    result.meshOffset = *ReadModelVector(file);
    result.flags = ReadModelInt(file);
    result.center = *ReadModelVector(file);
    result.radius = ReadModelFloat(file);
    result.min = *ReadModelVector(file);
    result.max = *ReadModelVector(file);
    return &result;
}

// FUNCTION: RALLYTROPHY 0x4af870
ModelPartRecord::ModelPartRecord()
{
}

// FUNCTION: RALLYTROPHY 0x4af890
unsigned int __cdecl ModelPartFlagsFromName(const std::string& name)
{
    unsigned int result = 0;
    if (name.size() > 0) {
        if (name[0] == '_') return 0x20;
        if (name.size() >= 3) {
            int a = name[0] - '0';
            int b = name[1] - '0';
            int c = name[2] - '0';
            if (a >= 0 && a < 10 && b >= 0 && b < 10 && c >= 0 && c < 10) {
                unsigned int n = c + (b + a * 10) * 10;
                if (n & 1) result = 0x20;
                if (n & 2) result |= 0x10;
                if (n & 4) result |= 0x40;
                if (n & 8) result |= 0x80;
            }
        }
    }
    return result;
}

// FUNCTION: RALLYTROPHY 0x4af950
// The a,b,c zero stores each go through the inline Zero3 helper, which pins their source position.
// History: analysis/history/unk_4af960.md
// 2026-12-16 (iteration 246): `mats` is CarList<Sprite*>* (was List<Sprite*>*; ModelFile::materials, include/car_list.h).
// 2026-12-17 (iteration 262): measured `std::string directory(dir)` with `directory.append(1, '/')` (no BmfDirString, no Str() cast):
// 1219 B / 587 differing (orig 1227): the real constructor expands differently from the original's _Tidy + assign(s, n) calls. Kept.
ModelFile::ModelFile(const char* filename, const char* dir, TextureCacheState* cache, List<Sprite*>* mats, int flags)
{
    g_modelLoadFlags = flags;
    Zero3(trackMin);
    Zero3(trackMax);
    Zero3(trackCellSize);
    enabled = true;
    path = dir;
    textures = cache;
    materials = mats;
    File file(filename, 0x81);
    std::string directory(dir);
    if (!directory.empty() && directory[directory.size()-1] != '/')
        directory += '/';
    ModelNamedValue tag(*ReadModelNamedValue(&file));
    if (tag.name != "MAIN") {
        throw file_error(Name(&file), std::string("BMF main chunk loading failed"));
    }

    while ((unsigned int)file.Tell() < tag.value) {
        ModelNamedValue* chunk = ReadModelNamedValue(&file);
        if (chunk->name == "MATERIALLIST")
            ReadMaterialList(&file);
        else if (chunk->name == "HIERARCHY")
            ReadHierarchy(&file);
        else if (chunk->name == "TRACK")
            ReadTrack(&file);
        else
            SkipModelChunkRest(&file, (ModelChunk*)chunk);
    }
}

// FUNCTION: RALLYTROPHY 0x4afe20
ModelFile::~ModelFile()
{
}

// FUNCTION: RALLYTROPHY 0x4afec0
void ModelFile::ReadMaterialList(File* file)
{
    int count = ReadModelInt(file);
    std::vector<void*>& refs = materialRefs;
    refs.reserve(count);
    while (count-- > 0) {
        ModelNamedValue* chunk = ReadModelNamedValue(file);
        if (chunk->name != "MATERIAL") {
            std::string message("BMF Material list chunk read failed");
            throw file_error(Name(file), message);
        }
        void* material = ReadMaterial(file);
        refs.push_back(material);
    }
}

// FUNCTION: RALLYTROPHY 0x4b0180
// 2026-12-24 (iteration 341): Sprite::power is a float; the diffuse alpha is read into a float. Previous lines: commit a8c87605.
// 2026-12-24 (iteration 340): exact with std::string throughout: the constructor of the list's node is the inline site after the inserts that
// two discarded Bal(1) calls stood for.
// History: analysis/history/unk_4af960.md
Sprite* ModelFile::ReadMaterial(File* file)
{
    int a = ReadModelInt(file);
    int b = ReadModelInt(file);
    int c = ReadModelInt(file);
    int d = ReadModelInt(file);
    int e = ReadModelInt(file);
    Vec3 c0, c1, c2, c3;
    static std::string name;
    static std::string texture;
    static std::string texture2;
    static std::string texture3;
    float power;
    int f, g;
    float h;
    int i, j;
    file->Read(&c0, 12);
    file->Read(&c1, 12);
    file->Read(&c2, 12);
    file->Read(&c3, 12);
    file->Read(&power, 4);
    file->Read(&f, 4);
    file->Read(&g, 4);
    file->Read(&h, 4);
    file->Read(&i, 4);
    file->Read(&j, 4);
    name = *ReadModelString(file);
    texture = *ReadModelString(file);
    texture2 = *ReadModelString(file);
    texture3 = *ReadModelString(file);
    // 2026-12-16 (iteration 246): the material list is CarList<Sprite*> (include/car_list.h); the four node types below were List<Sprite*>::Node.
    for (List<Sprite*>::Node* scan = materials->m_head; scan; scan = scan->next)
    {
        Sprite* sp = scan->data;
        if (name == sp->name)
            return sp;
    }
    Sprite* result = new Sprite;
    result->unk10 = a;
    result->unk14 = b;
    result->srcBlend = c;
    result->destBlend = d;
    result->unk0c = e;
    Sprite::SetColor(result->ambient, c0.x, c0.y, c0.z, 0);
    Sprite::SetColor(result->diffuse, c1.x, c1.y, c1.z, h);
    Sprite::SetColor(result->emissive, c2.x, c2.y, c2.z, 0);
    Sprite::SetColor(result->specular, c3.x, c3.y, c3.z, 0);
    result->power = power * 100.0f;
    if (d != 1) {
        result->alphaOp = 2;
        result->alphaArg1 = 3;
    }
    // 2026-12-24 (iteration 340): plain read, the volatile cast had no effect. Previous line: commit 2e8ec187.
    result->surfaceId = f;
    result->effectKind = g;
    if (result->power < 0.99f) result->power = 0;  // unk80 is the power * 100 float (header declared int)
    result->flags = i;
    result->unkb4 = j;
    result->name = name.c_str();
    if (textures) {
        if (texture != "") {
            texture.insert(0, path);
            result->texture = textures->Load(texture.c_str(), 0x40);
        }
        if (texture2 != "") {
            texture2.insert(0, path);
            // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `result->unk04 = (int)textures->Load(texture2.c_str(), 0x40);`: commit d3332be).
            result->texture2 = textures->Load(texture2.c_str(), 0x40);
        }
        if ((g_modelLoadFlags & 1) && texture3 != "") {
            texture3.insert(0, path);
            result->texture3 = textures->LoadSpecial(texture3.c_str(), 0x40);
        }
    }
    List<Sprite*>::Node* node = materials->m_free;
    if (!node) {
        node = new List<Sprite*>::Node;
    } else {
        materials->m_free = node->next;
        --materials->m_freeCount;
    }
    List<Sprite*>::Node* tail = materials->m_tail;
    node->data = result;
    node->prev = tail;
    node->next = 0;
    if (tail) tail->next = node;
    else materials->m_head = node;
    materials->m_tail = node;
    ++materials->m_count;
    return result;
}

// FUNCTION: RALLYTROPHY 0x4b0920
void ModelFile::ReadTrack(File* file)
{
    trackMin = *ReadModelVector(file);
    trackMax = *ReadModelVector(file);
    trackCellSize = *ReadModelVector(file);
    int count = ReadModelInt(file);
    while (count-- > 0) {
        int start = file->Tell();
        ModelNamedValue* chunk = ReadModelNamedValue(file);
        unsigned int end = chunk->GetValue() + start - file->Tell();
        if (chunk->name.compare("MODEL") == 0) {
            ReadBlock(file, (unsigned int*)end);
        } else {
            SkipModelChunkRest(file, (ModelChunk*)chunk);
        }
    }
}

// FUNCTION: RALLYTROPHY 0x4b0a30
// m_v38.push_back is an inlined vector::insert(end(), 1, x) with out-of-line Size() (BlkInsert, see StageInsert).
void ModelFile::ReadBlock(File* file, unsigned int* size)
{
    MeshModel* entry = ReadMeshChunk(file, (unsigned int)size);
    ModelObject* object = new ModelObject;
    object->name = "block";
    object->meshes.Insert(entry, 0.0f);
    object->ownBounds = *(SceneBounds*)entry;
    delete entry;
    std::vector<ModelObject*>& list = blocks;
    list.insert(list.end(), 1, object);
}

// FUNCTION: RALLYTROPHY 0x4b0cd0
void ModelFile::ReadHierarchy(File* file)
{
    int count = ReadModelInt(file);
    while (count-- > 0) {
        ModelNamedValue* chunk = ReadModelNamedValue(file);
        if (chunk->name.compare("LIGHT") == 0) {
            ReadLight(file);
        } else if (chunk->name.compare("MESH") == 0) {
            ReadMesh(file);
        } else if (chunk->name.compare("CAMERA") == 0) {
            ReadCamera(file);
        } else if (chunk->name.compare("CAMERA2") == 0) {
            ReadCamera2(file);
        } else {
            SkipModelChunkRest(file, (ModelChunk*)chunk);
        }
    }
}


// FUNCTION: RALLYTROPHY 0x4b0e90
// Second position copy is field-wise (not Cp/operator=); translation clear via a ScenePoint& after a plain memcpy.
// 2026-12-24 (iteration 340): exact with std::string: the scale and the normalisation through Vec3::Length and operator*=, the chunk size through
// ModelNamedValue::GetValue (the length arithmetic on m[], the message stand-in BStr and five Bal(1) calls: commit 14e29c31).
// History: analysis/history/unk_4af960.md
void ModelFile::ReadMesh(File* file)
{
    ModelPartRecord* record = ReadModelPart(file);
    ReadModelInt(file);
    ModelObject* object = new ModelObject;
    ((std::string&)object->name) = record->name;
    object->flags |= (unsigned char)ModelPartFlagsFromName(record->name);
    object->position = record->position;
    memcpy(&object->local, &record->transform, sizeof(object->local));
    // As in ModelLoader::ReadLight: the translation clear through a reference is issued ahead of the copy.
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&object->local.m[12];
#endif
    Vec3& translation = object->local.Row(3);
    translation.x = translation.y = translation.z = 0;
    object->position.x = record->position.x;
    object->position.y = record->position.y;
    object->position.z = record->position.z;
    object->ownBounds.min = record->min;
    object->ownBounds.max = record->max;
    object->ownBounds.center = record->center;
    object->ownBounds.radius = record->radius;
    if (record->flags & 1) object->ownBounds.flags |= 1;
    if (record->flags & 2) object->ownBounds.flags |= 2;
    Vec3 scale;
    scale.x = object->local.Row(0).Length();
    scale.y = object->local.Row(1).Length();
    scale.z = object->local.Row(2).Length();
    float k = 1.0f / object->local.Row(0).Length();
    object->local.Row(0) *= k;
    k = 1.0f / object->local.Row(1).Length();
    object->local.Row(1) *= k;
    k = 1.0f / object->local.Row(2).Length();
    object->local.Row(2) *= k;
    Attach(object, record->parent);
    int start = file->Tell();
    // 2026-12-17 (iteration 262): tag as a real ModelNamedValue copy tested through tag.name (was BmfTag through a cast): bytes
    // unchanged. Measured, not kept: the message as a real `std::string message(...)` 1282 B / 395 differing (orig 1328): _Tidy()
    // expands inline and assign(s, n) is called, the original calls _Tidy and expands assign (BStr's shape). Old lines:
#if 0
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MODEL") {
        std::string message("BMF mesh chunk read failed");
        throw file_error(Name(file), message);
    }
#endif
    ModelNamedValue tag(*ReadModelNamedValue(file));
    if (tag.name != "MODEL") {
        std::string message("BMF mesh chunk read failed");
        throw file_error(Name(file), message);
    }
    tag.value += start - file->Tell();
    MeshModel* entry = ReadMeshChunk(file, tag.GetValue());
    entry->Translate(record->meshOffset);
    entry->Scale(scale);
    if (!(object->ownBounds.flags & 3)) entry->ComputeBoundsAndSphere();
    object->meshes.Insert(entry, 0.0f);
    delete entry;

}



// FUNCTION: RALLYTROPHY 0x4b13c0
// 2026-12-25 (iteration 355): all three are Vec3 (centre and min were sound.h's Vector3). min is copied field by field: with a third operator= the inline budget
// no longer expands the name comparisons of the loop as in the original (579 of 626 bytes); chosen by the bytes. Previous lines: commit 97095b5e.
// The entry's first 0x30 bytes are a SceneBounds (same fields ModelFile::ReadMesh fills); the third vector is stored
// through its typed ScenePoint members (a plain field-wise copy that VC6 forwards).
// History: analysis/history/unk_4b13c0.md
MeshModel* ModelFile::ReadMeshChunk(File* file, unsigned int size)
{
    MeshModel* e = new MeshModel;
    int start = file->Tell();
    Vec3 center, min, max;
    int flags = ReadModelInt(file);
    center = *ReadModelVector(file);
    float radius = ReadModelFloat(file);
    min = *ReadModelVector(file);
    max = *ReadModelVector(file);
    e->bounds.center = center;
    e->bounds.radius = e->bounds.originRadius = radius;
    e->bounds.min.x = min.x;
    e->bounds.min.y = min.y;
    e->bounds.min.z = min.z;
    e->bounds.max = max;
    if (flags & 1)
        e->bounds.flags |= 1;
    if (flags & 2)
        e->bounds.flags |= 2;
    while ((unsigned)(file->Tell() - start) < size) {
        ModelNamedValue* n = ReadModelNamedValue(file);
        if (n->name.compare("VERTEXLIST") == 0)
            ReadVertices(file, e);
        else if (n->name.compare("POLYLIST") == 0)
            ReadPolylist(file, e);
        else if (n->name.compare("BATCH") == 0)
            ReadBatch(file, e);
        else if (n->name.compare("BATCH2") == 0)
            ReadBatchSmall(file, e);
        else
            SkipModelChunkRest(file, (ModelChunk*)n);
    }
    return e;
}

// Clears a matrix row (the translation) through its address.
static inline void ClearRow(Vec3& row)
{
    row.x = row.y = row.z = 0;
}

// FUNCTION: RALLYTROPHY 0x4b1640
// sizeof(ShadowObject) is 0x178 (its empty-destructor members sit at 0x128/0x138/0x148 as in the unwind table).
// Plain memcpy into o->local; the translation clear goes through a ScenePoint& (not the copy through a
// SceneTransform&).
// History: analysis/history/unk_4b13c0.md
void ModelFile::ReadLight(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    int type = ReadModelInt(file);
    Light* o;
    if (type == 0)
        o = new Light;
    else if (type == 1)
        o = new DirectionalLight;
    else
        o = new SpotLight;
    Vec3 v = *ReadModelVector(file);
    float vx = v.x, vy = v.y, vz = v.z;
    float a = ReadModelFloat(file);
    ReadModelInt(file);
    ReadModelFloat(file);
    ReadModelFloat(file);
    int flag = ReadModelInt(file);
    ReadModelFloat(file);
    float b = ReadModelFloat(file);
    float c = ReadModelFloat(file);
    float d = ReadModelFloat(file);
    o->color.x = vx;
    o->color.y = vy;
    o->colorAlpha = 0;
    o->color.z = vz;
    o->intensity = a;
    o->phi = d;
    o->theta = c;
    if (flag)
        o->range = b;
    else
        o->range = 10000.0f;
    o->name = rec->name;
    o->position = rec->position;
    memcpy(&o->local, &rec->transform, sizeof(SceneTransform));
    // The translation row is cleared through a reference: under /Oa VC6 does not see it overlap the copy and
    // issues the clear first, as the 1.01 code does, so the copied translation survives (1.00 cleared it after).
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&o->local.m[12];
#endif
    Vec3& translation = o->local.Row(3);
    translation.x = translation.y = translation.z = 0;
    o->ownBounds.center = rec->position;
    o->position.x = rec->position.x;
    o->position.y = rec->position.y;
    o->position.z = rec->position.z;
    o->ownBounds.min = rec->min;
    o->ownBounds.max = rec->max;
    o->ownBounds.radius = rec->radius;
    o->ownBounds.flags &= ~3;
    Attach(o, rec->parent);
}

// FUNCTION: RALLYTROPHY 0x4b18b0
// ReadLight form: translation cleared through a ScenePoint& after a plain memcpy; second position copy is field-wise,
// the first an operator= copy.
// History: analysis/history/unk_4b13c0.md
// 2026-12-24 (iteration 343): resolved: SceneNode::name is a real std::string (include/scene_object.h) and the assignment is plain.
// 2026-12-17 (iteration 262): `view->name.Assign(*(std::string*)&rec->name, ...)` here and in ReadCamera2 stays: typing
// ModelPartRecord::name as std::string (include/unk_4af230.h) makes ReadModelPart 487 B / 211 (orig 303: the real assign expands
// inline) and ModelPartRecord::ModelPartRecord 22 B / 19 (_Tidy inline; the original calls it); no other source of the view.
void ModelFile::ReadCamera(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    Camera* view = new Camera;
    view->nearPlane = ReadModelFloat(file);
    view->farPlane = ReadModelFloat(file);
    float fov = ReadModelFloat(file);
    view->fov = fov;
    view->name = rec->name;
    view->position = rec->position;
    memcpy(&view->local, &rec->transform, sizeof(view->local));
    // As in ReadLight: the translation clear goes through a reference so VC6 issues it ahead of the copy.
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&view->local.m[12];
#endif
    ClearRow(view->local.Row(3)); // the site keeps the string assignment below its budget share (2026-12-24, iteration 343)
    view->position.x = rec->position.x;
    view->position.y = rec->position.y;
    view->position.z = rec->position.z;
    Attach(view, rec->parent);
}

// FUNCTION: RALLYTROPHY 0x4b19b0
void ModelFile::ReadCamera2(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    Camera* view = new Camera;
    view->nearPlane = ReadModelFloat(file);
    view->farPlane = ReadModelFloat(file);
    view->fov = ReadModelFloat(file);
    view->flag = ReadModelInt(file) != 0;
    view->name = rec->name;
    view->position = rec->position;
#if 0 // 2026-12-20 (iteration 282): the camera's rows through SceneTransform::Row (bytes identical; the record's rows stay casts:
// ModelPartRecord::transform is the 2-D Matrix of include/sound.h, which has no row accessor). Old lines (f3876b9):
    *(ScenePoint*)&view->local.m[0] = rec->transform.Row(0);
    *(ScenePoint*)&view->local.m[4] = rec->transform.Row(2);
    *(ScenePoint*)&view->local.m[8] = (ScenePoint&)-rec->transform.Row(1);
#endif
    view->local.Row(0) = rec->transform.Row(0);
    view->local.Row(1) = rec->transform.Row(2);
    view->local.Row(2) = -rec->transform.Row(1);
    view->local.m[12] = view->local.m[13] = view->local.m[14] = 0;
    view->position = rec->position;
    Attach(view, rec->parent);
}


// The BATCH2 chunk's vertex record (0x24 bytes): an EffectVertex without the second texture pair. A class with an empty
// ctor/dtor (the original's unwind map has a state for the record temp).
// 2026-12-25 (iteration 355): Batch2Vertex was the ModelUploadVertex. Previous lines: commit 97095b5e.

// FUNCTION: RALLYTROPHY 0x4b1af0
// History: analysis/history/unk_4b1af0.md
// 2026-12-17 (iteration 261): exact. The throw's message is a real std::string temporary (was the BatchStr stand-in, which
// ReadBatchSmall keeps: with std::string there its file / ntris registers swap, 963 -> 964 B / 599), plus the same named colour
// as ReadBatchSmall (tagged below). Without the named colour the u/v copies take the scratch registers one step later (86 B);
// with the named colour and BatchStr, file and ntris swap ebx / ebp (601 B). The two together give the original's bytes.
void ModelFile::ReadBatch(File* file, MeshModel* out)
{
    int mat = ReadModelInt(file);
    int nverts = ReadModelInt(file);
    int ntris = ReadModelInt(file);
    MeshChunk* mesh = new MeshChunk;
    SceneVertex* v = new SceneVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    SceneVertex rec;
    unsigned short tri[4];
    int i;
    for (i = 0; i < nverts; i++) {
        file->Read(&rec, sizeof(rec));
        v[i].position = rec.position;
        v[i].normal = rec.normal;
        // fakematch: 2026-12-17 (iteration 261): the named colour keeps the or-result out of the scratch rotation (the u load gets
        // eax like the original's; without it 86 bytes differ), as in ReadBatchSmall; `v[i].color = rec.color | 0xff000000;` is the natural form.
        DWORD c = rec.color | 0xff000000;
        v[i].color = c;
#if 0 // 2026-12-17 (iteration 261): replaced line
        v[i].color = rec.color | 0xff000000;
#endif
        v[i].u = rec.u;
        v[i].v = rec.v;
        v[i].u2 = rec.u;
        v[i].v2 = rec.v;
    }
    int n = 0;
    for (i = 0; i < ntris; i++) {
        file->Read(tri, 8);
        idx[n++] = tri[0];
        idx[n++] = tri[1];
        idx[n++] = tri[2];
#if 0 // 2026-12-17 (iteration 261): replaced throw (BatchStr stand-in)
            throw file_error(Name(file), *(std::string*)&BatchStr("BMF batch chunk failed due to illegal vertex index"));
#endif
        if (tri[0] >= nverts || tri[1] >= nverts || tri[2] >= nverts)
            throw file_error(Name(file), std::string("BMF batch chunk failed due to illegal vertex index"));
    }
    mesh->triangleCount = ntris;
    mesh->vertexCount = nverts;
    mesh->indices = idx;
    mesh->vertices = v;
    mesh->material = (Sprite*)materialRefs[mat];
    out->chunks.push_back(mesh); // the chunk view of the DynamicMesh
}

// FUNCTION: RALLYTROPHY 0x4b1ec0
// Record temp sized to the record (TmpN<9>), vertex cursor based at word 5, explicit `if (n > 0)` guards on both
// loops. The three index stores are volatile with p++ after the first two; the first index is read into an unsigned
// short before the third p++. The volatile casts only steer scheduling; the original source form is unknown.
// History: analysis/history/unk_4b1af0.md
// 2026-12-15 (iteration 242): typed: EffectVertex array, Batch2Vertex record temp, v[i] field copies, plain function-scope
// `unsigned short tri[4]` with plain `*p++` stores and compares (the volatile casts, the `a` copy, TmpN<9> and the word-5 cursor
// are gone; the lines above describe the old form). Only the named colour is steering (tagged below).
// 2026-12-17 (iteration 261): measured the real std::string message (ReadBatch's form): 964 / 963 B, 599 differing (file / ntris
// swap ebx / ebp), so the BatchStr stand-in stays here.
// 2026-12-17 (iteration 262): re-measured after ModelFile::ModelFile / ReadMesh took real ModelNamedValue tags: still 964 B / 599.
void ModelFile::ReadBatchSmall(File* file, MeshModel* out)
{
    int mat = ReadModelInt(file);
    int nverts = ReadModelInt(file);
    int ntris = ReadModelInt(file);
    MeshChunk* mesh = new MeshChunk;
    SceneVertex* v = new SceneVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    ModelUploadVertex rec;
    unsigned short tri[4];
    int i;
    for (i = 0; i < nverts; i++) {
        file->Read(&rec, sizeof(rec));
        v[i].position = rec.position;
        v[i].normal = rec.normal;
        // fakematch: 2026-12-15 (iteration 242): the named colour keeps the or-result out of the scratch rotation (the u load gets
        // eax like the original's; without it 86 bytes differ); the plain `v[i].color = rec.color | 0xff000000;` is the natural form.
        DWORD c = rec.color | 0xff000000;
        v[i].color = c;
        v[i].u = rec.u;
        v[i].v = rec.v;
        v[i].u2 = rec.u;
        v[i].v2 = rec.v;
    }
    int n = 0;
    for (i = 0; i < ntris; i++) {
        file->Read(tri, 6);
        idx[n++] = tri[0];
        idx[n++] = tri[1];
        idx[n++] = tri[2];
        if (tri[0] >= nverts || tri[1] >= nverts || tri[2] >= nverts)
            throw file_error(Name(file), std::string("BMF batch chunk failed due to illegal vertex index"));
    }
    mesh->triangleCount = ntris;
    mesh->vertexCount = nverts;
    mesh->indices = idx;
    mesh->vertices = v;
    mesh->material = (Sprite*)materialRefs[mat];
    out->chunks.push_back(mesh); // the chunk view of the DynamicMesh
}

// FUNCTION: RALLYTROPHY 0x4b2290
void ModelFile::ReadVertices(File* file, MeshModel* out)
{
    int n = ReadModelInt(file);
    Vec3* a = new Vec3[n];
    out->vertices = a;
    out->vertexCount = n;
    file->Read(a, n * 12);
}

// FUNCTION: RALLYTROPHY 0x4b2330
void ModelFile::ReadPolylist(File* file, MeshModel* out)
{
    int n = ReadModelInt(file);
    out->triangleCount = n;
    // 2026-12-25 (iteration 350): the records are ColSrcTri (include/mesh_model.h). The file holds the number of the material where the
    // record gets its pointer. Previous lines: commit 136fa465.
    ColSrcTri* p = new ColSrcTri[n];
    out->triangles = p;
    file->Read(p, n * sizeof(ColSrcTri));
    for (int i = 0; i < n; i++) {
        unsigned int k = (unsigned int)p[i].obj;
        // 2026-12-17 (iteration 262): the message is a real std::string (was the PStr stand-in passed through a cast): bytes
        // unchanged. Old lines:
#if 0
        if (k >= materialRefs.size()) {
            PStr msg("BMF polylist chunk failed: illegal material index");
            throw file_error(Name(file), *(std::string*)&msg);
        }
#endif
        if (k >= materialRefs.size()) {
            std::string msg("BMF polylist chunk failed: illegal material index");
            throw file_error(Name(file), msg);
        }
        p[i].obj = (Sprite*)materialRefs[k];
    }
}



// 2026-12-24 (units): from here on the former src/unk_4b2530.cpp, the same object of the original (no ctype guard between them).
// 2026-12-14 (iteration 173): this file is now the TU of 0x4b2530/0x4b26f0 only (segment 0x4af221..0x4b2820, pair 0x4b2800; 0x4b26f0 is a std::string::insert COMDAT
// instance). The geometry code 0x4b5920..0x4b6800 (pair 0x4b69c0) is unk_4b5920.cpp and the message pump 0x4b69f0 (pair 0x4b6a90) unk_4b69f0.cpp.

// 2026-12-24 (iteration 336): ObjVec / ObjInsert were the std::vector::push_back. Previous lines: commit f36ec135.

// FUNCTION: RALLYTROPHY 0x4b2530
void ModelFile::Attach(SceneNode* obj, int parent)
{
    // 2026-12-15 (iteration 237): SceneNode::AttachTo 0x4b2b30 (was `((ModelPart*)obj)->SetParent(objects[parent-1])`, the retired ModelPart method)
    if (parent) obj->AttachTo(objects[parent-1]);
    else parts.push_back((ModelObject*&)obj);
    objects.push_back(obj);
}

// FUNCTION: RALLYTROPHY 0x4b26f0
// SYMBOL: ?insert@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IABV12@II@Z
// Forces the instance into this object; nothing calls this function.
// 2026-12-24 (iteration 343): was a pointer to the member, whose initialiser the original does not have. Previous lines: commit 34835ac4.
