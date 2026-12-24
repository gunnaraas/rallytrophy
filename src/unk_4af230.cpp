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

extern int g_modelLoadFlags;  // 0x57b95c
struct BmfFileName { void* stream; std::string name; };
static __forceinline const std::string& Name(File* f) { return ((BmfFileName*)f)->name; }
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 262): BStr's data, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h; same members and
// _Tidy body); bytes unchanged. Old text:
#if 0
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
    // 2026-12-17 (iteration 261): destructor in <xstring>'s shape, _Tidy(true) expanded (TidyIn), as BmfDirString / SndPath: the
    // out-of-line ??1BStr (ReadMesh's unwind funclet target) is now byte-identical to the original's 0x430720 (was `push 1; call
    // _Tidy`); every function in the file unchanged. Old line:
#if 0
    ~BStr() { Tidy(true); }
#endif
    ~BStr() { TidyIn(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void TidyIn(bool built)
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
};
#endif
struct BStr : XStringRep {
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    void Eos(unsigned int n);
    BStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); Eos(n); }
    }
    ~BStr() { TidyIn(true); }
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
// 2026-12-17 (iteration 262): BmfDirString's data (size / capacity were len / res), Refcnt and TidyIn are the shared XStringRep
// (include/xstring_rep.h); bytes unchanged. Old text:
#if 0
struct BmfDirString {
    BmfDirString(const char* s, const std::allocator<char>& a = std::allocator<char>()) : alloc(a)
    {
        Tidy(false);
        AssignText(s, strlen(s));
    }
    // 2026-12-17 (iteration 261): the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` with _Tidy's body inline
    // (TidyIn; same shape as SndPath in src/unk_416240.cpp), not the real destructor called through a cast. Old line:
#if 0
    ~BmfDirString() { ((std::string*)this)->~basic_string(); }
#endif
    ~BmfDirString() { TidyIn(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }   // xstring's _Refcnt
    void TidyIn(bool built)                                              // xstring's _Tidy, expanded
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, capacity + 2);
        else
            --Refcnt(ptr);
        ptr = 0, size = 0, capacity = 0;
    }
    void Tidy(bool built);                       // 0x402700
    void AssignText(const char*, unsigned int);  // 0x404ba0
    void Append(unsigned int, char);             // 0x408d10
    std::string& Str() { return *(std::string*)this; }
    std::allocator<char> alloc;
    char* ptr;
    unsigned int size, capacity;
};
#endif
struct BmfDirString : XStringRep {
    BmfDirString(const char* s, const std::allocator<char>& a = std::allocator<char>()) : XStringRep(a)
    {
        Tidy(false);
        AssignText(s, strlen(s));
    }
    ~BmfDirString() { TidyIn(true); }                // <xstring>'s `~basic_string() {_Tidy(true); }`
    void Tidy(bool built);                       // 0x402700
    void AssignText(const char*, unsigned int);  // 0x404ba0
    void Append(unsigned int, char);             // 0x408d10
    std::string& Str() { return *(std::string*)this; }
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
// 2026-12-17 (iteration 262): BatchStr's data, Refcnt and TidyIn are the shared XStringRep (include/xstring_rep.h); bytes
// unchanged. Old text:
#if 0
struct BatchStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    BatchStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    // 2026-12-17 (iteration 261): destructor in <xstring>'s shape, _Tidy(true) expanded (TidyIn): ??1BatchStr (ReadBatchSmall's
    // funclet target) is now byte-identical to 0x430720; bytes unchanged. ReadBatch no longer uses BatchStr (real std::string,
    // see 0x4b1af0); ReadBatchSmall keeps it (with std::string its file / ntris registers swap: 964 B / 599). Old line:
#if 0
    ~BatchStr() { Tidy(true); }
#endif
    ~BatchStr() { TidyIn(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void TidyIn(bool built)
    {
        if (!built || ptr == 0)
            ;
        else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255)
            alloc.deallocate(ptr - 1, res + 2);
        else
            --Refcnt(ptr);
        ptr = 0, len = 0, res = 0;
    }
};
#endif
struct BatchStr : XStringRep {
    void Tidy(bool b);
    bool Grow(unsigned int n, bool trim);
    BatchStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) { memcpy(ptr, s, n); len = n; ptr[n] = 0; }
    }
    ~BatchStr() { TidyIn(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@BatchStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Grow@BatchStr@@QAE_NI_N@Z=?_Grow@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAE_NI_N@Z")

// 2026-12-17 (iteration 262): PStr retired: ReadPolylist's message is a real std::string (same bytes). Old text:
#if 0
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct PStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void AssignCall(const char* s, unsigned int n);
    PStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { ptr = 0; len = 0; res = 0; AssignCall(s, strlen(s)); }
    ~PStr() { if (ptr != 0) { if (((unsigned char*)ptr)[-1] != 0 && ((unsigned char*)ptr)[-1] != 255) --((unsigned char*)ptr)[-1]; else alloc.deallocate(ptr - 1, res + 2); } }
};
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

struct ModelReadMatrix : Matrix { ModelReadMatrix() {} }; // empty out-of-line ctor 0x490ad0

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
// 2026-12-17 (iteration 262): measured `std::string directory(dir)` with `directory.append(1, '/')` (no BmfDirString, no Str() cast):
// 1219 B / 587 differing (orig 1227): the real constructor expands differently from the original's _Tidy + assign(s, n) calls. Kept.
ModelFile::ModelFile(const char* filename, const char* dir, TextureCacheState* cache, CarList<Sprite*>* mats, int flags)
{
    g_modelLoadFlags = flags;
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
    // 2026-12-17 (iteration 262): the tag is a real ModelNamedValue copy (implicit copy constructor: std::string's, then value)
    // tested through tag.name; was the BmfTag stand-in compared through a cast to std::string. Bytes unchanged. Old lines:
#if 0
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MAIN") {
        std::string message("BMF main chunk loading failed");
        throw file_error(Name(&file), message);
    }
#endif
    ModelNamedValue tag(*chunk);
    if (tag.name != "MAIN") {
        std::string message("BMF main chunk loading failed");
        throw file_error(Name(&file), message);
    }

    while ((unsigned int)Tell(&file) < tag.value) {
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
    result->srcBlend = c;
    result->destBlend = d;
    result->unk0c = e;
    Set3(&result->ambient[0], c0.x, c0.y, c0.z);
    result->ambient[3] = 0;
    Set4(&result->diffuse[0], c1.x, c1.y, c1.z, *(float*)&h);
    Set3(&result->emissive[0], c2.x, c2.y, c2.z);
    result->emissive[3] = 0;
    Set3(&result->specular[0], c3.x, c3.y, c3.z);
    result->specular[3] = 0;
    *(float*)&result->power = power * 100.0f;
    if (d != 1) {
        result->alphaOp = 2;
        result->alphaArg1 = 3;
    }
    // 2026-12-24 (iteration 340): plain read, the volatile cast had no effect. Previous line: commit 2e8ec187.
    result->unkb8 = f;
    result->unkbc = g;
    if (*(float*)&result->power < 0.99f) result->power = 0;  // unk80 is the power * 100 float (header declares int)
    result->flags = i;
    result->unkb4 = j;
    result->name = name.c_str();
    if (textures) {
        if (texture != "") {
            texture.Prefix(0, path.Str(), 0, std::string::npos);
            result->texture = textures->Load(texture.c_str(), 0x40);
        }
        if (texture2 != "") {
            texture2.Prefix(0, path.Str(), 0, std::string::npos);
            // 2026-12-20 (iteration 278): Sprite::texture2 (previous line `result->unk04 = (int)textures->Load(texture2.c_str(), 0x40);`: commit d3332be).
            result->texture2 = textures->Load(texture2.c_str(), 0x40);
        }
        if ((g_modelLoadFlags & 1) && texture3 != "") {
            ((InsStr*)&texture3)->InsReal(path.Str());
            result->texture3 = (int)textures->LoadSpecial(texture3.c_str(), 0x40);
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
        operator delete(v->first);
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
    MeshModel* entry = ReadMeshChunk(file, (unsigned int)size);
    size = (unsigned int*)new ModelObject;
    ((ModelObject*)size)->name = "block";
    ((ModelObject*)size)->meshes.Insert(entry, 0.0f);
    unsigned int* dest = (unsigned int*)&((ModelObject*)size)->boundsA;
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
    ModelObject* object = new ModelObject;
    ((ModelRecordString*)&object->name)->Assign(*(std::string*)record, 0, std::string::npos);
    object->flags |= (unsigned char)ModelPartFlagsFromName(*(std::string*)record);
    object->position = *(ScenePoint*)&record->first;
    memcpy(&object->local, &record->transform, sizeof(object->local));
    // As in ModelLoader::ReadLight: the translation clear through a reference is issued ahead of the copy.
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&object->local.m[12];
#endif
    ScenePoint& translation = object->local.Row(3);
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
    ScenePoint scale;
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
    int start = Tell(file);
    ModelNamedValue* chunk = ReadModelNamedValue(file);
    // 2026-12-17 (iteration 262): tag as a real ModelNamedValue copy tested through tag.name (was BmfTag through a cast): bytes
    // unchanged. Measured, not kept: the message as a real `std::string message(...)` 1282 B / 395 differing (orig 1328): _Tidy()
    // expands inline and assign(s, n) is called, the original calls _Tidy and expands assign (BStr's shape). Old lines:
#if 0
    BmfTag tag(*chunk);
    if ((*(std::string*)&tag) != "MODEL") {
        BStr message("BMF mesh chunk read failed");
        throw file_error(Name(file), *(std::string*)&message);
    }
#endif
    ModelNamedValue tag(*chunk);
    if (tag.name != "MODEL") {
        BStr message("BMF mesh chunk read failed");
        throw file_error(Name(file), *(std::string*)&message);
    }
    tag.value += start - Tell(file);
    MeshModel* entry = ReadMeshChunk(file, tag.value);
    entry->Translate(&record->second.x);
    entry->Scale(&scale.x);
    if (!(object->boundsA.flags & 3)) entry->ComputeBoundsAndSphere();
    object->meshes.Insert(entry, 0.0f);
    delete entry;
    Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
}



// FUNCTION: RALLYTROPHY 0x4b13c0
// The entry's first 0x30 bytes are a SceneBounds (same fields ModelFile::ReadMesh fills); the third vector is stored
// through its typed ScenePoint members (a plain field-wise copy that VC6 forwards).
// History: analysis/history/unk_4b13c0.md
MeshModel* ModelFile::ReadMeshChunk(File* file, unsigned int size)
{
    MeshModel* e = new MeshModel;
    int start = Tell(file);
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
    while ((unsigned)(Tell(file) - start) < size) {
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
    o->color.x = vx;
    o->color.y = vy;
    o->color134 = 0;
    o->color.z = vz;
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
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&o->local.m[12];
#endif
    ScenePoint& translation = o->local.Row(3);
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
    view->name.Assign(*(std::string*)&rec->name, 0, std::string::npos);
    view->position = *(ScenePoint*)&rec->first;
    memcpy(&view->local, &rec->transform, sizeof(view->local));
    // As in ReadLight: the translation clear goes through a reference so VC6 issues it ahead of the copy.
#if 0 // 2026-12-20 (iteration 282): the translation row through SceneTransform::Row (bytes identical). Old line (f3876b9):
    ScenePoint& translation = *(ScenePoint*)&view->local.m[12];
#endif
    ScenePoint& translation = view->local.Row(3);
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
#if 0 // 2026-12-20 (iteration 282): the camera's rows through SceneTransform::Row (bytes identical; the record's rows stay casts:
// ModelPartRecord::transform is the 2-D Matrix of include/sound.h, which has no row accessor). Old lines (f3876b9):
    *(ScenePoint*)&view->local.m[0] = *(ScenePoint*)rec->transform.m[0];
    *(ScenePoint*)&view->local.m[4] = *(ScenePoint*)rec->transform.m[2];
    *(ScenePoint*)&view->local.m[8] = (ScenePoint&)-*(Vec3*)rec->transform.m[1];
#endif
    view->local.Row(0) = *(ScenePoint*)rec->transform.m[0];
    view->local.Row(1) = *(ScenePoint*)rec->transform.m[2];
    view->local.Row(2) = -*(Vec3*)rec->transform.m[1];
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
    unsigned short* p;
    i = 0; if (ntris > 0) for (p = idx; i < ntris; i++) {
        file->Read(tri, 8);
        *p++ = tri[0]; *p++ = tri[1]; *p++ = tri[2];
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
    out->chunks.push_back((MeshChunk*&)mesh); // the chunk view of the DynamicMesh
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
    out->chunks.push_back((MeshChunk*&)mesh); // the chunk view of the DynamicMesh
}

// FUNCTION: RALLYTROPHY 0x4b2290
void ModelFile::ReadVertices(File* file, MeshModel* out)
{
    int n = ReadModelInt(file);
    ScenePoint* a = new ScenePoint[n];
    out->extra = a;
    out->extraCount = n;
    file->Read(a, n * 12);
}

// FUNCTION: RALLYTROPHY 0x4b2330
void ModelFile::ReadPolylist(File* file, MeshModel* out)
{
    int n = ReadModelInt(file);
    out->polyCount = n;
    int bytes = n << 4;
    unsigned int* p = (unsigned int*)operator new(bytes);
    out->polys = p;
    file->Read(p, bytes);
    int i = 0; unsigned int* q;
    if (i < n) for (q = p;;) {
        unsigned int k = *q;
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
        *q = (unsigned int)materialRefs[k];
        i++; q += 4; if (i >= n) break;
    }
}

