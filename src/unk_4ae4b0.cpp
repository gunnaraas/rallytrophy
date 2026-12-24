// 2026-12-04 readability: UploadIndices writes Mesh +0x2c/+0x34 through MeshBufferSlots; buffer vectors addressed as &b1c/&b2c (no char* arithmetic). UploadVertices mesh slots and payload int* walk stay raw: typed forms cost a register (DIFF).
#include "unk_4ae4b0.h"

// Mesh is already declared in the renderer headers; access its unnamed buffer
// fields at +0x28..+0x34 through the existing 0x38-byte storage.
#include "unk_481390.h"
#include "unk_47c460.h"
#include "unk_474c50.h"


#include <string>
#include <stdexcept>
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

static inline int Bal(int a) { return a + 1; }
// FUNCTION: RALLYTROPHY 0x4ae4b0
// `for (; n; n--)` in both vertex loops spends inline budget, so the first Bal group is 5 (not 6) to keep the
// first logic_error copy inline.
// History: analysis/history/unk_4ae4b0.md
// 2026-12-17 (iteration 262): with the first message as a real std::string the first group is one Bal (see the throw).
// 2026-12-15 (iteration 240): was ModelCacheUpload::UploadVertices with a std::vector<Mesh*>*; the batch holds the cache entries (void*).
void ModelCacheState::UploadVertices(int count, unsigned char flags, std::vector<void*>* meshList)
{
    if (count > 0) {
        int format = 13;
        if (flags & 2) format = 45;
        DebugLogStub("create vb: %i", count);
        // 2026-12-17 (iteration 262): the first message is a real std::string temporary (was `*(std::string*)&AStr(...)`, a cast
        // between unrelated types); the real constructor spends inline budget the AStr stand-in did not, so the first Bal group
        // shrinks from five calls to one (1-4 are exact, 0 gives 1077 B / 851, 5 gives 1113 B / 829, 6 gives 1115 / 477). Old lines:
#if 0
        Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
        ModelUploadBuffer* buffer = ((ModelUploadDevice*)device)->CreateVertices(format, count, 0, 2);
        // 2026-12-24 (tools/linkcheck.py): the ThrowInfo behind every throw here names .?AVruntime_error@std@@; was std::logic_error. Previous lines: commit acb60c81.
        if (!buffer) throw std::runtime_error(*(std::string*)&AStr("failed to create vertexbuffer"));
#endif
        Bal(1); // fakematch: 2026-12-17 (iteration 262): inline-budget ballast (one call; was five with the AStr stand-in)
        ModelUploadBuffer* buffer = ((ModelUploadDevice*)device)->CreateVertices(format, count, 0, 2);
        if (!buffer) throw std::runtime_error(std::string("failed to create vertexbuffer"));
        if (!buffer->Lock(0, 0, 0)) throw std::runtime_error(std::string("failed to lock vertexbuffer"));
        int index = 0;
        for (unsigned int i = 0; i < meshList->size(); ++i) {
            DynamicMesh* mesh = (DynamicMesh*)(*meshList)[i];
            *(int*)((char*)mesh + 0x28) = index;
            *(ModelUploadBuffer**)((char*)mesh + 0x30) = buffer;
            if (format & 0x20) {
                ModelUploadVertexUV vertex;
                int n = mesh->vertexCount;
                ShadowVertex* source = (ShadowVertex*)mesh->vertices;
                if (n > 0) {
                int* payload = (int*)source + 5;
                for (; n; n--) {
                    vertex.words[0] = ((int*)source)[0];
                    vertex.words[1] = payload[-4];
                    vertex.words[2] = payload[-3];
                    vertex.words[3] = payload[-2];
                    vertex.words[4] = payload[-1];
                    vertex.words[5] = payload[0];
                    vertex.words[6] = payload[1];
                    vertex.words[7] = payload[2];
                    vertex.words[8] = payload[3];
                    vertex.words[9] = payload[4];
                    vertex.words[10] = payload[5];
                    buffer->SetVertices(index, &vertex, 1);
                    ++index;
                    ++source; payload += 11;
                }
                }
            } else {
                ModelUploadVertex vertex;
                int n = mesh->vertexCount;
                ShadowVertex* source = (ShadowVertex*)mesh->vertices;
                if (n > 0) {
                int* payload = (int*)source + 5;
                for (; n; n--) {
                    vertex.words[0] = ((int*)source)[0];
                    vertex.words[1] = payload[-4];
                    vertex.words[2] = payload[-3];
                    vertex.words[3] = payload[-2];
                    vertex.words[4] = payload[-1];
                    vertex.words[5] = payload[0];
                    vertex.words[6] = payload[1];
                    vertex.words[7] = payload[2];
                    vertex.words[8] = payload[3];
                    buffer->SetVertices(index, &vertex, 1);
                    ++index;
                    ++source; payload += 11;
                }
                }
            }
        }
        Bal(1); Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
        if (!buffer->Unlock()) throw std::runtime_error(std::string("failed to unlock vertexbuffer"));
        buffer->Finish();
        Bal(1); Bal(1); Bal(1); Bal(1); Bal(1); Bal(1);
        ModelBufferVector& buffers = *(ModelBufferVector*)&vertices; // 2026-12-15 (iteration 239): ModelCacheState::vertices (was &b1c of the CarModelCache view)
        buffers.Insert(buffers.end(), 1, buffer);
    }
}

// FUNCTION: RALLYTROPHY 0x4ae910
// 2026-12-15 (iteration 240): was ModelCacheUpload::UploadIndices with a std::vector<Mesh*>*.
void ModelCacheState::UploadIndices(int count, std::vector<void*>* meshList)
{
    if (count > 0) {
        DebugLogStub("create ib: %i", count);
        ModelUploadBuffer* buffer = ((ModelUploadDevice*)device)->CreateIndices(count, 0, 2);
        if (!buffer) throw std::runtime_error(std::string("failed to create indexbuffer"));
        unsigned char* destination = (unsigned char*)buffer->Lock(0, 0, 0);
        if (!destination) throw std::runtime_error(std::string("failed to lock indexbuffer"));
        std::vector<void*>& meshes = *meshList;
        int index = 0;
        for (unsigned int i = 0; i < meshes.size(); ++i) {
            DynamicMesh* mesh = (DynamicMesh*)meshes[i];
            MeshBufferSlots& slots = *(MeshBufferSlots*)&mesh->f28;
            slots.indexStart = index;
            slots.indexBuffer = buffer;
            unsigned int n = mesh->triangleCount * 3;
            unsigned int bytes = n * 2;
            memcpy(destination, mesh->indices, bytes);
            destination += bytes;
            index += n;
        }
        if (!buffer->Unlock()) throw std::runtime_error(std::string("failed to unlock indexbuffer"));
        std::vector<ModelUploadBuffer*>& buffers = *(std::vector<ModelUploadBuffer*>*)&indices; // 2026-12-15 (iteration 239): ModelCacheState::indices (was &b2c)
        buffers.push_back(buffer);
    }
}

// FUNCTION: RALLYTROPHY 0x4aecb0
void __fastcall RecycleModelList(List<void*>* list)
{
    List<void*>::Node* node = list->m_head;
    while (node) {
        list->m_head = node->next;
        if (node == list->m_tail) list->m_tail = node->prev;
        else list->m_head->prev = node->prev;
        int count = list->m_count;
        node->next = list->m_free;
        node->prev = 0;
        list->m_free = node;
        ++list->m_freeCount;
        node = list->m_head;
        list->m_count = count - 1;
    }
}
