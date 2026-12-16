#define RT_FILE_CHUNK_HELPERS // File::Tell/Skip/AtEnd/Error (see rallytrophy.h)
// 2026-12-14 (iteration 175): the model-file reader TU 0x4af230..0x4b2360: unk_4af950, unk_4b13c0 and unk_4b1af0 merged in (this file keeps the lowest-address name). Evidence: the non-COMDAT reader helpers 0x4af230..0x4af890 are called only from inside this range (byte scan of .text, iteration 174), one pair segment. Types unified first: ModelFile (unk_4af950.h, was ModelFile x2 + BmfReader + ModelLoader), DynamicMesh (dynamic_mesh.h), ModelOut -> SceneEntry; one Name()/CopyVec(); the dead Ins0/V11 helpers dropped. All functions identical to before except none changed bytes.
#include "unk_4af230.h"
#include <string.h>
// 2026-12-14 (TU merge): unk_4af960.cpp merged in (this file keeps the lowest-address name). Evidence: unk_4af960 holds 0x4af950, 0x4afec0, 0x4b0180, 0x4b0a30, 0x4b0e90 and this file's 0x4afe20, 0x4b0920, 0x4b0cd0 sit between them (interleave); 0x50233c is read from both halves (a constant, not mutable). RT_FILE_CHUNK_HELPERS is defined once at the very top (the old unk_4af960 half compiles identically with it). All 8 functions exact, no byte changes.
#include "unk_4af950.h"
#include "unk_4b8b10.h"
#include "unk_40c280.h"
#include <math.h>
// BMF model chunk readers (0x4b13c0-0x4b1af0).
#include "unk_4ba440.h"
#include "view_object.h"
#include "unk_47c460.h"
#include "unk_481390.h"
// BMF model chunk readers: batch (0x2c / 0x24 byte vertices), vertex array and polylist.
#include <string>
#include <stdexcept>

extern int DAT_0057b95c;
struct BmfFileName { void* stream; std::string name; };
static __forceinline const std::string& Name(File* f) { return ((BmfFileName*)f)->name; }
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct BStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    BStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    ~BStr() { Tidy(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@BStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Eos@BStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Grow@BStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
static inline int Bal(int a) { return a; }
struct MatStr : std::string { void AssignStd(const char* s) { assign(s); } };
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct InsStr : std::string {
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    void InsReal(const std::string& x) { insert(0, x); }
};
#pragma comment(linker, "/alternatename:?Eos@InsStr@@QAEXI@Z=?_Eos@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEXI@Z")
#pragma comment(linker, "/alternatename:?Grow@InsStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")
struct MatView { char pad[0xa4]; std::string name; };
static __forceinline void Set3(float* d, float x, float y, float z) { d[0] = x; d[1] = y; d[2] = z; }
static __forceinline void Set4(float* d, float x, float y, float z, float w) { d[0] = x; d[1] = y; d[2] = z; d[3] = w; }

// std::string built from a C string in one class: _Tidy (0x402700) and assign(s, n) (0x404ba0) as calls, the
// object's cleanup state set after the assign returns.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct BmfDirString {
    BmfDirString(const char* s, const std::allocator<char>& a = std::allocator<char>()) : alloc(a)
    {
        Tidy(false);
        AssignText(s, strlen(s));
    }
    ~BmfDirString() { ((std::string*)this)->~basic_string(); }
    void Tidy(bool built);                       // 0x402700
    void AssignText(const char*, unsigned int);  // 0x404ba0
    void Append(unsigned int, char);             // 0x408d10
    std::string& Str() { return *(std::string*)this; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int size, capacity;
};
static __forceinline void Zero3(Vector3& v) { v.x = v.y = v.z = 0; }

static __forceinline void CopyVec(Vector3& dest, const Vector3* src)
{
    const int* p = (const int*)src;
    int x = p[0];
    int y = p[1];
    int z = p[2];
    int* d = (int*)&dest;
    d[0] = x;
    d[1] = y;
    d[2] = z;
}

struct V3 { float x, y, z; };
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
// 2026-12-14 (iteration 175): the batch readers' string temp. Same std::string-from-literal construction as BStr, but with
// _Eos expanded inline: measured, a single BStr (either form) breaks ReadBatchSmall (Eos out of line: 961 vs 963 bytes) or
// ReadMesh (Eos inline: 1330 vs 1328), so the two contexts keep their own expansion (the inline-depth budget differs).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct BatchStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    BatchStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    ~BatchStr() { Tidy(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@BatchStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@BatchStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")

// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct PStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void AssignCall(const char* s, unsigned int n);
    PStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; AssignCall(s, strlen(s)); }
    ~PStr() { if (ptr != 0) { if (((unsigned char*)ptr)[-1] != 0 && ((unsigned char*)ptr)[-1] != 255) --((unsigned char*)ptr)[-1]; else alloc.deallocate(ptr - 1, res + 2); } }
};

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
float __cdecl ReadModelFloat(File* file)
{
    file->Read(&file, 4);
    return *(float*)&file;
}

// FUNCTION: RALLYTROPHY 0x4af4b0
Vector3* __cdecl ReadModelVector(File* file)
{
    static Vector3 result;
    file->Read(&result, 12);
    return &result;
}

struct ModelReadMatrix : Matrix { ModelReadMatrix(); }; // empty out-of-line ctor 0x490ad0

// FUNCTION: RALLYTROPHY 0x4af500
Matrix* __cdecl ReadModelMatrix(File* file)
{
    static ModelReadMatrix result;
    file->Read(&result, 64);
    return &result;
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
void __cdecl SkipModelChunkRest(File* file, ModelChunk* chunk)
{
    file->Skip(chunk->end - *(int*)((char*)chunk + 8) - 5);
}

// FUNCTION: RALLYTROPHY 0x4af730
ModelPartRecord* __cdecl ReadModelPart(File* file)
{
    static ModelPartRecord result;
    std::string* name = ReadModelString(file);
    result.name.Assign(*name, 0, std::string::npos);
    result.value = ReadModelInt(file);
    result.transform = *ReadModelMatrix(file);
    CopyVec(result.first, ReadModelVector(file));
    CopyVec(result.second, ReadModelVector(file));
    result.flags = ReadModelInt(file);
    CopyVec(result.third, ReadModelVector(file));
    result.scalar = ReadModelFloat(file);
    CopyVec(result.fourth, ReadModelVector(file));
    CopyVec(result.fifth, ReadModelVector(file));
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
ModelFile::ModelFile(const char* filename, const char* dir, TextureCacheState* cache, CarList<Sprite*>* mats, int flags)
{
    DAT_0057b95c = flags;
    Zero3(trackA);
    Zero3(trackB);
    Zero3(trackC);
    enabled = true;
    path.AssignText(dir, strlen(dir));
    textures = cache;
    materials = mats;
    File file(filename, 0x81);
    BmfDirString directory(dir);
    if (!directory.Str().empty() && directory.Str()[directory.Str().size()-1] != '/')
        directory.Append(1, '/');
    ModelNamedValue* chunk = ReadModelNamedValue(&file);
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MAIN") {
        std::string message("BMF main chunk loading failed");
        throw file_error(Name(&file), message);
    }

    while ((unsigned int)FUN_004a5fc0(&file) < tag.value) {
        chunk = ReadModelNamedValue(&file);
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
    BmfPointerVector& refs = *(BmfPointerVector*)&materialRefs;
    refs.reserve(count);
    while (count-- > 0) {
        ModelNamedValue* chunk = ReadModelNamedValue(file);
        if (chunk->name != "MATERIAL") {
            std::string message("BMF Material list chunk read failed");
            throw file_error(Name(file), message);
        }
        void* material = ReadMaterial(file);
        refs.Insert(refs.end(), 1, material);
    }
}

// FUNCTION: RALLYTROPHY 0x4b0180
// Texture3 prefix insert is the real std::string::insert(0, s) on InsStr (Grow/Eos out of line, InsReal wrapper).
// Exactly two trailing Bal(1) calls (the inline budget is sensitive: 2 matches, 1/3+ do not).
// History: analysis/history/unk_4af960.md
Sprite* ModelFile::ReadMaterial(File* file)
{
    int a = ReadModelInt(file);
    int b = ReadModelInt(file);
    int c = ReadModelInt(file);
    int d = ReadModelInt(file);
    int e = ReadModelInt(file);
    Vector3 c0, c1, c2, c3;
    static std::string name;
    static BmfPath texture;
    static BmfPath texture2;
    static BmfPath texture3;
    float power;
    int f, g, h, i, j;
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
    const std::string* r;
    r = ReadModelString(file); ((ModelRecordString*)&name)->Assign(*r, 0, std::string::npos);
    r = ReadModelString(file); ((ModelRecordString*)&texture)->Assign(*r, 0, std::string::npos);
    r = ReadModelString(file); ((ModelRecordString*)&texture2)->Assign(*r, 0, std::string::npos);
    r = ReadModelString(file); ((ModelRecordString*)&texture3)->Assign(*r, 0, std::string::npos);
    // 2026-12-16 (iteration 246): the material list is CarList<Sprite*> (include/car_list.h); the four node types below were List<Sprite*>::Node.
    for (CarList<Sprite*>::Node* scan = materials->m_head; scan; scan = scan->next)
    {
        Sprite* sp = scan->data;
        if (name == ((MatView*)sp)->name)
            return sp;
    }
    Sprite* result = new Sprite;
    result->unk10 = a;
    result->unk14 = b;
    result->unk18 = c;
    result->unk1c = d;
    result->unk0c = e;
    Set3(&result->unk70[0], c0.x, c0.y, c0.z);
    result->unk70[3] = 0;
    Set4(&result->unk40[0], c1.x, c1.y, c1.z, *(float*)&h);
    Set3(&result->unk60[0], c2.x, c2.y, c2.z);
    result->unk60[3] = 0;
    Set3(&result->unk50[0], c3.x, c3.y, c3.z);
    result->unk50[3] = 0;
    *(float*)&result->unk80 = power * 100.0f;
    if (d != 1) {
        result->unk24 = 2;
        result->unk30 = 3;
    }
    result->unkb8 = *(volatile int*)&f;
    result->unkbc = g;
    if (*(float*)&result->unk80 < 0.99f) result->unk80 = 0;  // unk80 is the power * 100 float (header declares int)
    result->unk9c = i;
    result->unkb4 = j;
    result->name = name.c_str();
    if (textures) {
        if (texture != "") {
            texture.Prefix(0, path.Str(), 0, std::string::npos);
            result->texture = textures->Load(texture.c_str(), 0x40);
        }
        if (texture2 != "") {
            texture2.Prefix(0, path.Str(), 0, std::string::npos);
            result->unk04 = (int)textures->Load(texture2.c_str(), 0x40);
        }
        if ((DAT_0057b95c & 1) && texture3 != "") {
            ((InsStr*)&texture3)->InsReal(path.Str());
            result->unk08 = (int)textures->LoadSpecial(texture3.c_str(), 0x40);
        }
    }
    CarList<Sprite*>::Node* node = materials->m_free;
    if (!node) {
        node = new CarList<Sprite*>::Node;
        if (node) { node->prev = 0; node->next = 0; node->data = 0; }
        else node = 0;
    } else {
        materials->m_free = node->next;
        --materials->m_freeCount;
    }
    CarList<Sprite*>::Node* tail = materials->m_tail;
    node->data = result;
    node->prev = tail;
    node->next = 0;
    if (tail) tail->next = node;
    else materials->m_head = node;
    materials->m_tail = node;
    ++materials->m_count;
    Bal(1); Bal(1);
    return result;
}

// FUNCTION: RALLYTROPHY 0x4b0920
void ModelFile::ReadTrack(File* file)
{
    CopyVec(trackA, ReadModelVector(file));
    CopyVec(trackB, ReadModelVector(file));
    CopyVec(trackC, ReadModelVector(file));
    int count = ReadModelInt(file);
    while (count-- > 0) {
        int start = file->Tell();
        ModelNamedValue* chunk = ReadModelNamedValue(file);
        unsigned int end = chunk->value + start - file->Tell();
        if (chunk->name.compare("MODEL") == 0) {
            ReadBlock(file, (unsigned int*)end);
        } else {
            SkipModelChunkRest(file, (ModelChunk*)chunk);
        }
    }
}

struct BlkVec : StageIntVec { unsigned int SizeCall(); }; // 0x414460 out of line
void __cdecl StageConstruct(int* p, const int& v); // 0x403140
static __forceinline void BlkInsert(BlkVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        unsigned int m2 = (M < v->Size() ? v->Size() : M);
        unsigned int n = v->SizeCall() + m2;
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = v->Ucopy(v->first, P, s);
        v->Ufill(q, M, &X);
        v->Ucopy(P, v->last, q + M);
        v->Destroy(v->first, v->last);
        StageFree(v->first);
        v->end = s + n;
        v->last = s + v->SizeCall() + M;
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

// FUNCTION: RALLYTROPHY 0x4b0a30
// m_v38.push_back is an inlined vector::insert(end(), 1, x) with out-of-line Size() (BlkInsert, see StageInsert).
void ModelFile::ReadBlock(File* file, unsigned int* size)
{
    SceneEntry* entry = ReadMeshChunk(file, (unsigned int)size);
    size = (unsigned int*)new BmfObject;
    ((BmfObject*)size)->name = "block";
    ((BmfObject*)size)->meshes.Insert(entry, 0.0f);
    unsigned int* dest = (unsigned int*)&((BmfObject*)size)->boundsA;
    unsigned int* src = (unsigned int*)entry;
    unsigned int u = src[1];
    dest[0] = src[0];
    unsigned int v = src[2]; dest[1] = u;
    u = src[3]; dest[2] = v;
    v = src[4]; dest[3] = u;
    u = src[5]; dest[4] = v;
    v = src[6]; dest[5] = u;
    u = src[7]; dest[6] = v;
    v = src[8]; dest[7] = u;
    u = src[9]; dest[8] = v;
    v = src[10]; dest[9] = u;
    unsigned char flags = *(unsigned char*)&src[11];
    dest[10] = v;
    *(unsigned char*)&dest[11] = flags;
    delete entry;
    BlkVec* vec = (BlkVec*)&blocks;
    BlkInsert(vec, vec->last, 1, (int&)size);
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
// First position and bounds are ScenePoint copies; Bal(1) still needs >= 4.
// History: analysis/history/unk_4af960.md
void ModelFile::ReadMesh(File* file)
{
    ModelPartRecord* record = ReadModelPart(file);
    ReadModelInt(file);
    BmfObject* object = new BmfObject;
    ((ModelRecordString*)&object->name)->Assign(*(std::string*)record, 0, std::string::npos);
    object->flags |= (unsigned char)ModelPartFlagsFromName(*(std::string*)record);
    object->position = *(ScenePoint*)&record->first;
    memcpy(&object->local, &record->transform, sizeof(object->local));
    // As in ModelLoader::ReadLight: the translation clear through a reference is issued ahead of the copy.
    ScenePoint& translation = *(ScenePoint*)&object->local.m[12];
    translation.x = translation.y = translation.z = 0;
    object->position.x = record->first.x;
    object->position.y = record->first.y;
    object->position.z = record->first.z;
    object->boundsA.a = *(ScenePoint*)&record->fourth;
    object->boundsA.b = *(ScenePoint*)&record->fifth;
    object->boundsA.c = *(ScenePoint*)&record->third;
    object->boundsA.d = record->scalar;
    if (record->flags & 1) object->boundsA.flags |= 1;
    if (record->flags & 2) object->boundsA.flags |= 2;
    EntryVec3 scale;
    float* m = object->local.m;
    double ls = sqrt(m[2]*m[2] + m[1]*m[1] + m[0]*m[0]); scale.x = (float)ls;
    double ls1 = sqrt(object->local.m[6]*object->local.m[6] + object->local.m[5]*object->local.m[5] + object->local.m[4]*object->local.m[4]); scale.y = (float)ls1;
    double ls2 = sqrt(object->local.m[10]*object->local.m[10] + object->local.m[9]*object->local.m[9] + object->local.m[8]*object->local.m[8]); scale.z = (float)ls2;
    float k = 1.0f / (float)sqrt(m[2]*m[2] + m[1]*m[1] + m[0]*m[0]);
    m[0] = k*m[0]; m[1] = k*m[1]; m[2] = k*m[2];
    k = 1.0f / (float)sqrt(object->local.m[6]*object->local.m[6] + object->local.m[5]*object->local.m[5] + object->local.m[4]*object->local.m[4]);
    object->local.m[4] = k*object->local.m[4]; object->local.m[5] = k*object->local.m[5]; object->local.m[6] = k*object->local.m[6];
    k = 1.0f / (float)sqrt(object->local.m[10]*object->local.m[10] + object->local.m[9]*object->local.m[9] + object->local.m[8]*object->local.m[8]);
    object->local.m[8] = k*object->local.m[8]; object->local.m[9] = k*object->local.m[9]; object->local.m[10] = k*object->local.m[10];
    Attach(object, record->value);
    int start = FUN_004a5fc0(file);
    ModelNamedValue* chunk = ReadModelNamedValue(file);
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MODEL") {
        BStr message("BMF mesh chunk read failed");
        throw file_error(Name(file), *(std::string*)&message);
    }
    tag.value += start - FUN_004a5fc0(file);
    SceneEntry* entry = ReadMeshChunk(file, tag.value);
    ((MeshModel*)entry)->Translate(&record->second.x);
    ((MeshModel*)entry)->Scale(&scale.x);
    if (!(object->boundsA.flags & 3)) ((MeshModel*)entry)->ComputeBoundsAndSphere();
    object->meshes.Insert(entry, 0.0f);
    delete entry;
    Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
}



// FUNCTION: RALLYTROPHY 0x4b13c0
// The entry's first 0x30 bytes are a SceneBounds (same fields ModelFile::ReadMesh fills); the third vector is stored
// through its typed ScenePoint members (a plain field-wise copy that VC6 forwards).
// History: analysis/history/unk_4b13c0.md
SceneEntry* ModelFile::ReadMeshChunk(File* file, unsigned int size)
{
    SceneEntry* e = new SceneEntry;
    int start = FUN_004a5fc0(file);
    Vector3 center, min;
    ScenePoint max;
    int flags = ReadModelInt(file);
    center = *ReadModelVector(file);
    float radius = ReadModelFloat(file);
    min = *ReadModelVector(file);
    max = *(ScenePoint*)ReadModelVector(file);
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

// FUNCTION: RALLYTROPHY 0x4b1640
// sizeof(ShadowObject) is 0x178 (its empty-destructor members sit at 0x128/0x138/0x148 as in the unwind table).
// Plain memcpy into o->local; the translation clear goes through a ScenePoint& (not the copy through a
// SceneTransform&).
// History: analysis/history/unk_4b13c0.md
void ModelFile::ReadLight(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    int type = ReadModelInt(file);
    ShadowObject* o;
    if (type == 0)
        o = new ShadowObject;
    else if (type == 1)
        o = new ShadowObjectB;
    else
        o = new ShadowCaster;
    Vector3 v = *ReadModelVector(file);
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
void ModelFile::ReadCamera(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    Camera* view = new Camera;
    view->nearPlane = ReadModelFloat(file);
    view->farPlane = ReadModelFloat(file);
    float fov = ReadModelFloat(file);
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
void ModelFile::ReadCamera2(File* file)
{
    ModelPartRecord* rec = ReadModelPart(file);
    Camera* view = new Camera;
    view->nearPlane = ReadModelFloat(file);
    view->farPlane = ReadModelFloat(file);
    view->fov = ReadModelFloat(file);
    view->flag = ReadModelInt(file) != 0;
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    *(ScenePoint*)&view->local.m[0] = *(ScenePoint*)rec->transform.m[0];
    *(ScenePoint*)&view->local.m[4] = *(ScenePoint*)rec->transform.m[2];
    *(ScenePoint*)&view->local.m[8] = (ScenePoint&)-*(Vec3*)rec->transform.m[1];
    view->local.m[12] = view->local.m[13] = view->local.m[14] = 0;
    view->position = *(ScenePoint*)&rec->first;
    Attach(view, rec->value);
}


// The BATCH2 chunk's vertex record (0x24 bytes): an EffectVertex without the second texture pair. A class with an empty
// ctor/dtor (the original's unwind map has a state for the record temp).
struct Batch2Vertex {
    Batch2Vertex() {}
    ~Batch2Vertex() {}
    Vec3 position;
    Vec3 normal;
    DWORD color;
    float u, v;
};

// NONMATCHING: RALLYTROPHY 0x4b1af0 (inlined std::string/throw construction differs from original)
// Tried 2026-10-31 re-pass: if(i<n) for(q=...;;) guard loops bloat (+100 bytes) here, only the plain for(i=n,q=v+5;i>0;i--,q+=11) form works; ntris read through an address-taken pointer (ntris spilled like the original) 91->67; still differs: file/ntris-counter ebx/ebp swapped (file gets ebp), mov ecx,esi/lea d placement vs jle, r[7]/r[8] reload rotation, tri-loop store interleave; per-store block temps, p[0..2], p+=3 and PStr/BStr variants no effect.
// Tried 2026-11-01 twin-idiom re-pass: ReadBatchSmall's named temp for vertex word 6 + volatile first two tri stores, plain ntris (no address-taken pn) 67->34 (969 vs 970 bytes); still differs: file/ntris registers swapped (original file=ebx, ntris=ebp; ours reversed; cnt copies, f aliases, countdown loop, volatile file no effect), lea esi/mov ecx,esi before jle, third add esi,2 one slot early; permute -r 40 found nothing better.
// 2026-11-18: ReadBatchSmall's explicit guards (if (nverts > 0) on loop 1; i = 0; if (ntris > 0) for (p = idx; ...) on loop 2) 70 -> 62 and fixes the jle/mov ecx,esi and third add esi,2 scheduling hunks; file/ntris ebx/ebp swap remains (nt copy, ntris*3*2, declaration order, mid-ctor decls no effect).
// 2026-12-03: ntris*3*2 / (ntris*3)<<1, mid-decl order, nt copy, File* const alias, countdown loop 2 all unchanged (604 B) or worse; the 1 byte is just lea eax,[ebp+ebp*2+0] (ebp base forces disp8), so it is purely the file=ebx/ntris=ebp swap.
// 2026-12-04 (loop, ~45 compiles): unsigned/short ntris, end-pointer/countdown loops, const std::string& name, File& alias, extra FName use, mesh store order (575 differing, steering only, not kept), permute.py 162 rounds and reorder.py (0 reorderable blocks): the file/ntris ebx/ebp swap stays.
// 2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.
// 2026-12-06 (loop rung 2, ~14 compiles): ReadBatchSmall's `unsigned short a = t[0]; p++` form with all three stores volatile 604 -> 601 (only the file/ntris ebx/ebp swap remains; Small has file=ebp, ntris=ebx and matches, so the original Big has extra ntris weight). No effect: t[3], t outside loop, TmpN decl order, &tmp.r[0], ntris*3*2, unsigned ntris, i != 0, ntris > i, mesh store order, new order, File* f alias; V11 local 914.
// 2026-12-08 (steering cleanup): volatile stores/tests removed (plain p[0..2] stores, plain t[k] >= nverts): 969/970 bytes, 604 diff -> 953/970, 621 diff. The volatile form bought 16 bytes of size and 17 diff bytes; restore if the ebx/ebp swap is ever solved.
// 2026-12-08 (cleanup pass 2): index stores moved after the bounds test (plain, steering-free; idx is unreachable after the throw): 973/970 bytes, 575 diff (better than the volatile form's 604). With the stores before the test and `unsigned short a` hoist: 953, 621. (Merge review 2026-12-08: the test-before-store order (973/575) was NOT kept: the original stores the three indices before the bounds test; restored the store-first plain form.)
// 2026-12-06 (merge review): the agent's extra volatile third store + `unsigned short a` read (604 -> 601) was not merged: steering kept for a partial gain.
// 2026-12-13 (iteration 123, rung 3b, ~14 compiles): no change kept (still 953/970, 621 diff, 92 insdiff lines). Tried: for(i=0,p=idx;...) without the ntris guard, mesh ntris store hoisted before the loops (949, 595 diff but 117 insns), short ntris (967, 642), new unsigned short[ntris*3], one-line and late ntris declarations, idx allocated after tmp, DynamicMesh allocated after tmp (947, 671), Read(t,6): all unchanged or worse. Best partial: unsigned short loop counter j (962, 600 diff, same 92 insns) changes behaviour for ntris > 65535 so not kept. file=ebx/ntris=ebp swap remains.
// 2026-12-13 (iteration 143, rung 3b, ~12 compiles): `*p++ = t[k]` stores and unsigned compares `t[k] >= (unsigned)nverts` (natural): insdiff --norm 92 -> 65 lines, 954/970, 626 diff bytes (was 953, 621; bytes slightly worse but far fewer differing instructions; remaining hunks are the file=ebx/ntris=ebp swap and its consequences). No effect: t via pointer, short t, unsigned nverts (956, 68), reversed test order (67), `i < ntris` / `0 < n` guards, ntris*3*sizeof(short).
// 2026-12-13 merge review (iteration 143): the `(unsigned)nverts` compares were NOT kept: the original tests with jge (signed, int promotion of t[k]), the cast gives jae; kept only the `*p++ = t[k]` stores (agent-measured 69 insdiff --norm lines alone).
// 2026-12-14 (iteration 155, rung 3b, ~36 compiles): the triangle record read into a class temp (TriBuf, same shape as TmpN: ctor/dtor, `tri.s[k]` reads) instead of a plain `unsigned short t[4]` local: stores through p now kill the t loads like the original (word loads for the stores, separate dword&0xffff loads for the compares, no hoisted dword CSE), 954/970 -> 969/970, 626 -> 455 differing, insdiff --norm 71 -> 49 lines; only the file=ebx/ntris=ebp swap and its consequences remain. Plain local, pointer to local array, union/bitfield views, short t, inline compare helper, p via mesh member, `!=`/no-guard loop tests: no gain. A pointer into the vertex scratch (t = (unsigned short*)r) gives 963/970 and 44 lines but shrinks the frame by 8 bytes.
// 2026-12-14 merge review: kept TriBuf: the original's unwind map has a second destructible local (state 3, parent = the record temp's state 2), so a class temp here is evidence-backed, not steering. 954 -> 969 bytes, 626 -> 455.
// 2026-12-15 (iteration 220, ehcheck --nonmatching): the original has 13 states, ours 14: its states 2 / 3 are the TmpN and the first BatchStr temp (ReadBatchSmall 0x4b1ec0, exact, has the same map), so TriBuf's dtor adds a state the original does not have (state 3's funclet jumps to the string dtor 0x430720, not an empty dtor). Tried a TriBuf without ~TriBuf (EH structure then equals the original's) : 969 of 970 bytes, 455 -> 601 differing: bytes worse, not kept (1 compile). Lead: the original's loads-after-stores behaviour needs another carrier than a destructible temp.
// 2026-12-15 (iteration 242, ~65 compiles): typed and 969/455 -> 970/86 (original size): EffectVertex array, the vertex record read into an
// EffectVertex temp (the original's EH state 2), v[i].field copies, and the triangle record as a plain function-scope `unsigned short
// tri[4]` (TriBuf gone: ehcheck --nonmatching same structure, 13 states; function scope keeps the loads after the stores, a block-scope
// array CSEs them: 954). The typed form fixes the file=ebx / ntris=ebp registers. Left: the scratch rotation after the colour store
// (original u -> eax, ours ecx; all later hunks follow from it). A named colour (`DWORD c`, a SetColor(v, argb) inline, a function-scope
// c, int c) fixes the rotation but flips file/ntris back (969/601, the swap only). With c, no gain from: separate tri/vertex counters,
// countdown / pointer / reference vertex loops, a distinct 0x2c record class, a layered std::string ctor (Assign/Eos inlines), a
// struct tri record, `p = idx` without the guard (603). Indexed tri stores (idx[i * 3 + k]) keep file=ebx with c but strength-reduce
// to one pointer (447). Not the tie mechanism: 0..60 file-scope and 1..13 block-scope typedefs, renaming file/ntris/i, the record size,
// TmpN size, Read sizes, Small-before-Big order: no register change. Without c no gain from: Opaque()/SetColor helpers taking
// rec.color, `0xff000000 |`, casts, an `alpha` variable, a UV pair copy, a vertex reference/pointer, a LoadVertex(d, s) helper.
// 2026-12-16 (iteration 247, ~30 compiles, no change kept; baseline insdiff --norm 80 lines, named colour 42 = the file/ntris ebx/ebp swap only):
// the original's allocation after the colour store is eax, ecx, edx, eax (u, v, u2, v2); ours is ecx, edx, eax, ecx (the or temp advances the
// rotation, a named local does not). No effect without a named colour: `color = rec.color; color |= 0xff000000;` (84, worse), comma expressions
// joining the colour and u stores, a block around the u store, `const DWORD& col = rec.color`, `DWORD& dst = v[i].color`, a `const EffectVertex& r = rec`
// view for every record read. With a named colour (all give the swap only, 42): `const DWORD c`, `c = rec.color; c |= ...`, `v[i].color = c = ...`,
// declaration order of rec / tri / i / p (4 orders, p hoisted), a `const int ntr = ntris` copy, `ntris > i`, Read(&rec, 0x2c); `c = rec.color;
// v[i].color = c | 0xff000000` and `(c = rec.color) | ...` drop the named effect (80). Untried: the colour field as a 4-byte struct (needs a header type).
// 2026-12-16 (iteration 248, ~12 single-file probes, no change kept): the colour as a 4-byte type. Evidence for its type: the other EffectVertex
// users write it whole (`v->color = color.value` from a Color, 0xffffffff) and its alpha byte alone (`((BYTE*)&v[0].color)[3]` in unk_47b4c0.cpp,
// `((BYTE*)&s->v[k].color)[3]` in unk_4741a0.cpp), so a `union { DWORD value; struct { BYTE b, g, r, a; }; }` fits. Measured with that union in
// EffectVertex (and Batch2Vertex): `v[i].color.value = rec.color.value | 0xff000000` 970 / 86 (unchanged), a union-typed named local
// (`VertexColor c; c.value = ...; v[i].color = c;`) 969 / 601 (= the DWORD named colour: rotation fixed, file / counter ebx / ebp swapped),
// union in EffectVertex only (Small's record DWORD) with the named colour 969 / 601, `v[i].color = rec.color; v[i].color.a = 0xff` 969 / 498,
// struct copy + `|= 0xff000000` 978 / 504; `register` on file or on c: 601. ReadBatchSmall stayed exact in every probe. So the colour's type
// does not move the allocation: the original Big and Small listings are identical except ebx <-> ebp (file / the loop counter, the throw
// path's string length too), so the tie that decides it is outside the colour statement.
void ModelFile::ReadBatch(File* file, SceneEntry* out)
{
    int mat = ReadModelInt(file);
    int nverts = ReadModelInt(file);
    int ntris = ReadModelInt(file);
    DynamicMesh* mesh = new DynamicMesh;
    EffectVertex* v = new EffectVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    EffectVertex rec;
    unsigned short tri[4];
    int i;
    for (i = 0; i < nverts; i++) {
        file->Read(&rec, sizeof(rec));
        v[i].position = rec.position;
        v[i].normal = rec.normal;
        v[i].color = rec.color | 0xff000000;
        v[i].u = rec.u;
        v[i].v = rec.v;
        v[i].u2 = rec.u;
        v[i].v2 = rec.v;
    }
    unsigned short* p;
    i = 0; if (ntris > 0) for (p = idx; i < ntris; i++) {
        file->Read(tri, 8);
        *p++ = tri[0]; *p++ = tri[1]; *p++ = tri[2];
        if (tri[0] >= nverts || tri[1] >= nverts || tri[2] >= nverts)
            throw file_error(Name(file), *(std::string*)&BatchStr("BMF batch chunk failed due to illegal vertex index"));
    }
    mesh->triangleCount = ntris;
    mesh->vertexCount = nverts;
    mesh->indices = idx;
    mesh->vertices = v;
    mesh->material = (Sprite*)materialRefs[mat];
    out->meshes.push_back(mesh);
}

// FUNCTION: RALLYTROPHY 0x4b1ec0
// Record temp sized to the record (TmpN<9>), vertex cursor based at word 5, explicit `if (n > 0)` guards on both
// loops. The three index stores are volatile with p++ after the first two; the first index is read into an unsigned
// short before the third p++. The volatile casts only steer scheduling; the original source form is unknown.
// History: analysis/history/unk_4b1af0.md
// 2026-12-15 (iteration 242): typed: EffectVertex array, Batch2Vertex record temp, v[i] field copies, plain function-scope
// `unsigned short tri[4]` with plain `*p++` stores and compares (the volatile casts, the `a` copy, TmpN<9> and the word-5 cursor
// are gone; the lines above describe the old form). Only the named colour is steering (tagged below).
void ModelFile::ReadBatchSmall(File* file, SceneEntry* out)
{
    int mat = ReadModelInt(file);
    int nverts = ReadModelInt(file);
    int ntris = ReadModelInt(file);
    DynamicMesh* mesh = new DynamicMesh;
    EffectVertex* v = new EffectVertex[nverts];
    unsigned short* idx = (unsigned short*)operator new(ntris * 6);
    Batch2Vertex rec;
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
    unsigned short* p;
    i = 0; if (ntris > 0) for (p = idx; i < ntris; i++) {
        file->Read(tri, 6);
        *p++ = tri[0]; *p++ = tri[1]; *p++ = tri[2];
        if (tri[0] >= nverts || tri[1] >= nverts || tri[2] >= nverts)
            throw file_error(Name(file), *(std::string*)&BatchStr("BMF batch chunk failed due to illegal vertex index"));
    }
    mesh->triangleCount = ntris;
    mesh->vertexCount = nverts;
    mesh->indices = idx;
    mesh->vertices = v;
    mesh->material = (Sprite*)materialRefs[mat];
    out->meshes.push_back(mesh);
}

// FUNCTION: RALLYTROPHY 0x4b2290
void ModelFile::ReadVertices(File* file, SceneEntry* out)
{
    int n = ReadModelInt(file);
    EntryVec3* a = new EntryVec3[n];
    out->verts = a;
    out->count40 = n;
    file->Read(a, n * 12);
}

// FUNCTION: RALLYTROPHY 0x4b2330
void ModelFile::ReadPolylist(File* file, SceneEntry* out)
{
    int n = ReadModelInt(file);
    out->count44 = n;
    int bytes = n << 4;
    unsigned int* p = (unsigned int*)operator new(bytes);
    out->polys = p;
    file->Read(p, bytes);
    int i = 0; unsigned int* q;
    if (i < n) for (q = p;;) {
        unsigned int k = *q;
        if (k >= materialRefs.size()) {
            PStr msg("BMF polylist chunk failed: illegal material index");
            throw file_error(Name(file), *(std::string*)&msg);
        }
        *q = (unsigned int)materialRefs[k];
        i++; q += 4; if (i >= n) break;
    }
}

