# Attempt history: src/model_cache.cpp (formerly src/unk_4ae4b0.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4ae4b0 `void ModelCacheUpload::UploadVertices(int count, unsigned char flags, std::vector<Mesh*>* meshList)`

Matched 2026-11-16: `for (; n; n--)` in both vertex loops gives mov ebx,ecx; it spends inline budget, so the first Bal group is 5 (not 6) to keep the first logic_error copy inline.

## 0x4ae4b0 UploadVertices: the string stand-in AStr (retired in iteration 262, tag with it)

Moved from the source on 2026-12-25 (iteration 358).

```
// 2026-12-17 (iteration 262): AStr retired: UploadVertices' first message is a real std::string (see there). Old text:
#if 0
// First error string: ctor with out-of-line _Tidy and assign(const char*, n).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct AStr {
    std::allocator<char> alloc; char* ptr; unsigned int len; unsigned int res;
    void Tidy(bool b);
    void Assign(const char* s, unsigned int n);
    AStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); Assign(s, strlen(s)); }
    ~AStr() { Tidy(true); }
};
#pragma comment(linker, "/alternatename:?Tidy@AStr@@QAEX_N@Z=?_Tidy@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@AAEX_N@Z")
#pragma comment(linker, "/alternatename:?Assign@AStr@@QAEXPBDI@Z=?assign@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@PBDI@Z")
#endif
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
        std::vector<ModelUploadBuffer*>& buffers = indices; // 2026-12-15 (iteration 239): ModelCacheState::indices (was &b2c)
        buffers.push_back
```

## Notes moved from the source (2027-01-01)

### ModelCacheState::~ModelCacheState

No ctype initialiser guard here: the original has all of this file in one object.

### ModelCacheState::UploadVertices, 0x4ae4b0

`for (; n; n--)` in both vertex loops spends inline budget, so the first Bal group is 5 (not 6) to keep the
first logic_error copy inline.

### ModelCacheState::UploadVertices, 0x4ae4b0

The first message is a real std::string temporary; its constructor spends inline budget.

## 2027-01-01: ModelCacheState::AddObject 0x4ae0e0, evidence for the tag on the local `meshes`

The original takes the address of the list once (`lea ebp,[eax+124h]` in front of the loop) and uses it for Count() and At(). None of 336 forms that
name `object->meshes` at the two places does that (124 bytes and more, loop and body in all usual spellings); with a local for the list, as a pointer or a
reference, the usual spellings of the loops are exact. So the local is in the source.

## 2027-01-02 (AddObject 0x4ae0e0, nothing replaced)

An inline accessor for object->meshes, by reference or by pointer, gives the same 124 bytes as the member itself; only the local pointer gives 120.
## 0x4ae4b0 `ModelCacheState::UploadVertices`: compared with the 1.00 build

2027-01-02: 1.00 (0x4a95f0) has no "create vb" log line. Without that line five Bal calls are 141 lines off 1.00, one to four 42, none 62. So the number of sites is not the same in the two builds.
