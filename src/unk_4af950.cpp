#define RT_FILE_CHUNK_HELPERS // File::Tell/Skip/AtEnd/Error (see rallytrophy.h)
// 2026-12-14 (TU merge): unk_4af960.cpp merged in (this file keeps the lowest-address name). Evidence: unk_4af960 holds 0x4af950, 0x4afec0, 0x4b0180, 0x4b0a30, 0x4b0e90 and this file's 0x4afe20, 0x4b0920, 0x4b0cd0 sit between them (interleave); 0x50233c is read from both halves (a constant, not mutable). RT_FILE_CHUNK_HELPERS is defined once at the very top (the old unk_4af960 half compiles identically with it). All 8 functions exact, no byte changes.
#include "unk_4af960.h"
#include "unk_4b8b10.h"
#include "unk_40c280.h"
#include <math.h>
#include <string.h>
#include "unk_4af950.h"

extern int DAT_0057b95c;
struct BmfFileName { void* stream; std::string name; };
static __forceinline const std::string& Name(File* f) { return ((BmfFileName*)f)->name; }
#define WORD(p,n) (((unsigned int*)(p))[n])
#define FLOAT(p,n) (((float*)(p))[n])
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
static __forceinline void Ins0(BStr* d, const std::string& x)
{
    unsigned int m = std::string::npos;
    unsigned int n = x.size();
    if (n < m) m = n;
    if (std::string::npos - d->len <= m) std::_Xlen();
    if (0 < m) {
        unsigned int k = d->len + m;
        if (d->Grow(k, false)) {
            memmove(d->ptr + m, d->ptr, d->len);
            memcpy(d->ptr, x.c_str(), m);
            d->Eos(k);
        }
    }
}
struct MatStr : std::string { void AssignStd(const char* s) { assign(s); } };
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
// FUNCTION: RALLYTROPHY 0x4af950
// The a,b,c zero stores each go through the inline Zero3 helper, which pins their source position.
// History: analysis/history/unk_4af960.md
BmfReader::BmfReader(const char* filename, const char* dir, BmfTextures* cache, List<Sprite*>* mats, int flags)
{
    DAT_0057b95c = flags;
    Zero3(a);
    Zero3(b);
    Zero3(c);
    enabled = true;
    path.AssignText(dir, strlen(dir));
    textures = cache;
    materials = mats;
    File file(filename, 0x81);
    BmfDirString directory(dir);
    if (!directory.Str().empty() && directory.Str()[directory.Str().size()-1] != '/')
        directory.Append(1, '/');
    ModelNamedValue* chunk = FUN_004af560(&file);
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MAIN") {
        std::string message("BMF main chunk loading failed");
        throw file_error(Name(&file), message);
    }

    while ((unsigned int)FUN_004a5fc0(&file) < tag.value) {
        chunk = FUN_004af560(&file);
        if (chunk->name == "MATERIALLIST")
            ((ModelFile*)this)->ReadMaterialList(&file);
        else if (chunk->name == "HIERARCHY")
            ((ModelFile*)this)->ReadHierarchy(&file);
        else if (chunk->name == "TRACK")
            ((ModelFile*)this)->ReadTrack(&file);
        else
            FUN_004af710(&file, (ModelChunk*)chunk);
    }
}

// FUNCTION: RALLYTROPHY 0x4afe20
ModelFile::~ModelFile()
{
}

// FUNCTION: RALLYTROPHY 0x4afec0
void ModelFile::ReadMaterialList(File* file)
{
    int count = FUN_004af230(file);
    BmfPointerVector& refs = *(BmfPointerVector*)&m_v18;
    refs.reserve(count);
    while (count-- > 0) {
        ModelNamedValue* chunk = FUN_004af560(file);
        if (chunk->name != "MATERIAL") {
            std::string message("BMF Material list chunk read failed");
            throw file_error(Name(file), message);
        }
        void* material = ((BmfMaterialMethods*)this)->ReadMaterial(file);
        refs.Insert(refs.end(), 1, material);
    }
}

// FUNCTION: RALLYTROPHY 0x4b0180
// Texture3 prefix insert is the real std::string::insert(0, s) on InsStr (Grow/Eos out of line, InsReal wrapper).
// Exactly two trailing Bal(1) calls (the inline budget is sensitive: 2 matches, 1/3+ do not).
// History: analysis/history/unk_4af960.md
Sprite* BmfReader::ReadMaterial(File* file)
{
    int a = FUN_004af230(file);
    int b = FUN_004af230(file);
    int c = FUN_004af230(file);
    int d = FUN_004af230(file);
    int e = FUN_004af230(file);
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
    r = FUN_004af270(file); ((ModelRecordString*)&name)->Assign(*r, 0, std::string::npos);
    r = FUN_004af270(file); ((ModelRecordString*)&texture)->Assign(*r, 0, std::string::npos);
    r = FUN_004af270(file); ((ModelRecordString*)&texture2)->Assign(*r, 0, std::string::npos);
    r = FUN_004af270(file); ((ModelRecordString*)&texture3)->Assign(*r, 0, std::string::npos);
    for (List<Sprite*>::Node* scan = materials->m_head; scan; scan = scan->next)
    {
        Sprite* sp = scan->data;
        if (name == ((MatView*)sp)->name)
            return sp;
    }
    Sprite* result = new Sprite;
    WORD(result,4) = a;
    WORD(result,5) = b;
    WORD(result,6) = c;
    WORD(result,7) = d;
    WORD(result,3) = e;
    Set3(&FLOAT(result,0x1c), c0.x, c0.y, c0.z);
    WORD(result,0x1f) = 0;
    Set4(&FLOAT(result,0x10), c1.x, c1.y, c1.z, *(float*)&h);
    Set3(&FLOAT(result,0x18), c2.x, c2.y, c2.z);
    WORD(result,0x1b) = 0;
    Set3(&FLOAT(result,0x14), c3.x, c3.y, c3.z);
    WORD(result,0x17) = 0;
    FLOAT(result,0x20) = power * 100.0f;
    if (d != 1) {
        WORD(result,9) = 2;
        WORD(result,12) = 3;
    }
    WORD(result,0x2e) = *(volatile int*)&f;
    WORD(result,0x2f) = g;
    if (FLOAT(result,0x20) < 0.99f) WORD(result,0x20) = 0;
    WORD(result,0x27) = i;
    WORD(result,0x2d) = j;
    *(std::string*)((char*)result + 0xa4) = name.c_str();
    if (textures) {
        if (texture != "") {
            texture.Prefix(0, path.Str(), 0, std::string::npos);
            WORD(result,0) = (unsigned int)textures->Load(texture.c_str(), 0x40);
        }
        if (texture2 != "") {
            texture2.Prefix(0, path.Str(), 0, std::string::npos);
            WORD(result,1) = (unsigned int)textures->Load(texture2.c_str(), 0x40);
        }
        if ((DAT_0057b95c & 1) && texture3 != "") {
            ((InsStr*)&texture3)->InsReal(path.Str());
            WORD(result,2) = (unsigned int)textures->LoadSpecial(texture3.c_str(), 0x40);
        }
    }
    List<Sprite*>::Node* node = materials->m_free;
    if (!node) {
        node = new List<Sprite*>::Node;
        if (node) { node->prev = 0; node->next = 0; node->data = 0; }
        else node = 0;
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
    Bal(1); Bal(1);
    return result;
}

// FUNCTION: RALLYTROPHY 0x4b0920
void ModelFile::ReadTrack(File* file)
{
    CopyVec(m_t58, FUN_004af4b0(file));
    CopyVec(m_t64, FUN_004af4b0(file));
    CopyVec(m_t70, FUN_004af4b0(file));
    int count = FUN_004af230(file);
    while (count-- > 0) {
        int start = file->Tell();
        ModelNamedValue* chunk = FUN_004af560(file);
        unsigned int end = chunk->value + start - file->Tell();
        if (chunk->name.compare("MODEL") == 0) {
            ReadBlock(file, (unsigned int*)end);
        } else {
            FUN_004af710(file, (ModelChunk*)chunk);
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
    SceneEntry* entry = ((ModelLoader*)this)->ReadMesh(file, (unsigned int)size);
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
    BlkVec* vec = (BlkVec*)&m_v38;
    BlkInsert(vec, vec->last, 1, (int&)size);
}

// FUNCTION: RALLYTROPHY 0x4b0cd0
void ModelFile::ReadHierarchy(File* file)
{
    int count = FUN_004af230(file);
    while (count-- > 0) {
        ModelNamedValue* chunk = FUN_004af560(file);
        if (chunk->name.compare("LIGHT") == 0) {
            ReadLight(file);
        } else if (chunk->name.compare("MESH") == 0) {
            ReadMesh(file);
        } else if (chunk->name.compare("CAMERA") == 0) {
            ReadCamera(file);
        } else if (chunk->name.compare("CAMERA2") == 0) {
            ReadCamera2(file);
        } else {
            FUN_004af710(file, (ModelChunk*)chunk);
        }
    }
}


// FUNCTION: RALLYTROPHY 0x4b0e90
// Second position copy is field-wise (not Cp/operator=); translation clear via a ScenePoint& after a plain memcpy.
// First position and bounds are ScenePoint copies; Bal(1) still needs >= 4.
// History: analysis/history/unk_4af960.md
void ModelFile::ReadMesh(File* file)
{
    ModelPartRecord* record = FUN_004af730(file);
    FUN_004af230(file);
    BmfObject* object = new BmfObject;
    ((ModelRecordString*)&object->name)->Assign(*(std::string*)record, 0, std::string::npos);
    object->flags |= (unsigned char)FUN_004af890(*(std::string*)record);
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
    ((ModelLoader*)this)->Attach(object, record->value);
    int start = FUN_004a5fc0(file);
    ModelNamedValue* chunk = FUN_004af560(file);
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MODEL") {
        BStr message("BMF mesh chunk read failed");
        throw file_error(Name(file), *(std::string*)&message);
    }
    tag.value += start - FUN_004a5fc0(file);
    SceneEntry* entry = ((ModelLoader*)this)->ReadMesh(file, tag.value);
    ((MeshModel*)entry)->Translate(&record->second.x);
    ((MeshModel*)entry)->Scale(&scale.x);
    if (!(object->boundsA.flags & 3)) ((MeshModel*)entry)->ComputeBoundsAndSphere();
    object->meshes.Insert(entry, 0.0f);
    delete entry;
    Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
}

