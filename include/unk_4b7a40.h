#ifndef UNK_4B7A40_H
#define UNK_4B7A40_H
// DrawContext (0x194 bytes, vtable 0x4e29ec): per-frame scene draw lists. See analysis/range-4b7a40.md.
#include <string>
#include <vector>
#include <string.h>
#include <stddef.h>
#include "scene_object.h"

// std::string (VC6 layout) whose _Grow stays out of line (0x402980).
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct DrawNameString {
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Assign(const char* s)
    {
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            memcpy(ptr, s, n);
            ptr[len = n] = 0;
        }
    }
    int alloc;
    char* ptr;
    unsigned int len;
    unsigned int reserve;
};

// Growable pointer array with a destructor (EH-unwound member); layout of Array<T> in rallytrophy.h.
template <class T>
class DrawArray {
public:
    DrawArray(int capacity, int grow)
    {
        m_count = 0;
        m_capacity = capacity;
        m_grow = grow;
        m_data = (T*)operator new(capacity * sizeof(T));
        m_end = m_data;
    }
    ~DrawArray() { operator delete(m_data); }
    void Add(const T& item)
    {
        if (m_count == m_capacity) {
            T* data = (T*)operator new((m_capacity + m_grow) * sizeof(T));
            memcpy(data, m_data, m_capacity * sizeof(T));
            m_capacity += m_grow;
            operator delete(m_data);
            m_data = data;
            m_end = m_data + m_count;
        }
        *m_end = item;
        m_count++;
        m_end++;
    }
    void Clear() { m_end = m_data; m_count = 0; } // inline; CullViews (0x4b7c80) needs this form
    T* m_data;      // 0x0
    T* m_end;       // 0x4
    int m_count;    // 0x8
    int m_capacity; // 0xc
    int m_grow;     // 0x10
};

// Renderer vtable as 0x4b8160 uses it (slot N at +4*N); unnamed slots are padding.
class DrawDevice {
public:
    virtual ~DrawDevice();
    virtual void Slot04();
    virtual void Slot08();
    virtual void Slot0c();
    virtual void Slot10();
    virtual void Slot14();
    virtual void Slot18();
    virtual void Slot1c();
    virtual void Slot20();
    virtual void Slot24();
    virtual void Slot28();
    virtual void Slot2c();
    virtual void Slot30();
    virtual void Slot34();
    virtual void Slot38();
    virtual void Slot3c();
    virtual void Slot40();
    virtual void Slot44();
    virtual void Slot48();
    virtual void Slot4c();
    virtual void Slot50();
    virtual void Slot54();
    virtual void Slot58();
    virtual void Slot5c();
    virtual void Slot60();
    virtual void Slot64();
    virtual void Slot68();
    virtual void Slot6c();
    virtual void Slot70();
    virtual void Slot74();
    virtual void Slot78();
    virtual void Slot7c();
    virtual void Slot80();
    virtual void Slot84(int state, int value);
    virtual int Slot88(int what);
    virtual void SetTexture(int tex);                   // 0x8c (draw queue: texture key)
    virtual void Slot90(int a, void* b, float c, float d, float e);
    virtual void Slot94();
    virtual void Slot98();
    virtual void Slot9c(void* a, int b);
    virtual void Slota0(void* a);
    virtual void Slota4();
    virtual void Slota8();
    virtual void Slotac();
    virtual void SetMatrix(int flag);                   // 0xb0 (null matrix)
    virtual void Slotb4();
    virtual void SetMatrix2(void* m, int flag);         // 0xb8 (matrix, flag)
    virtual void Slotbc();
    virtual void Slotc0();
    virtual void Slotc4();
    virtual void Slotc8();
    virtual void Slotcc();
    virtual void Slotd0();
    virtual void Slotd4();
    virtual void Slotd8();
    virtual void Slotdc();
    virtual void Slote0();
    virtual void Slote4();
    virtual void Slote8();
    virtual void Slotec();
    virtual void Slotf0();
    virtual void Slotf4();
    virtual void Slotf8();
    virtual void Slotfc();
    virtual void DrawItem(void* item);                  // 0x100
    virtual void DrawItem2(void* item, int flag);       // 0x104
    int pad[8];
    int frame;                                          // 0x24 (after the vptr: this+0x24)
};

// 2026-12-20 (iteration 283): the frustum at 0x57bc88 is a ViewFrustum (include/view_frustum.h), defined in src/unk_4b7a40.cpp with
// its compiler-generated initialiser; DrawFrustum was its view (Construct = the implicit constructor 0x4653f0). Old lines (6fad110):
#if 0
// The view-frustum helper (global 0x57bc88) and the transparent-pass queue (global 0x57bda0).
class DrawFrustum {
public:
    void Construct();                                   // 0x4653f0
    void Init(DrawDevice* device);                      // 0x4ba620
    int TestSphere(SceneBounds* bounds, SceneTransform* world); // 0x4ba830
    int TestBoundsA(SceneBounds* bounds);               // 0x4ba9d0
    int TestBoundsB(SceneBounds* bounds);               // 0x4bab80
    int TestSized(SceneBounds* bounds, SceneTransform* world, float size); // 0x4bad30
};
#endif
// The transparent-pass queue (global 0x57bda0).
// 2026-12-14 (iteration 175): the one definition (was DrawQueueX in unk_4bc680.h, defined as the 0x57bda0 global in
// view_static_init.cpp; here only Flush/Begin were visible). The vectors a/b/c are the opaque, transparent and overlay lists.
class DrawQueue {
public:
    DrawQueue();                                        // 0x4bc970
    void Flush(DrawDevice* device, int flag);           // 0x4bcb50
    void Begin(DrawDevice* device);                     // 0x4bce80
    int one;                                            // 0x0
    int unk4[2];
    int count;                                          // 0xc
    int zero;                                           // 0x10
    char body[0x6014 - 0x14];
    std::vector<void*> a;                               // 0x6014
    std::vector<void*> b;                               // 0x6024
    std::vector<void*> c;                               // 0x6034
};
// Global vector at 0x581db4: its size() and erase() are out of line (0x414460, 0x484380) in the inlined resize(0).
class DrawVec : public std::vector<void*> {
public:
    void Resize0()
    {
        if (Size() < 0u) {
        } else if (0u < Size()) {
            Erase(begin(), end());
        }
    }
    unsigned int Size() const;                          // 0x414460
    iterator Erase(iterator first, iterator last);      // 0x484380
};
class DrawFill {
public:
    void Fill(int n, int* value);                       // 0x4b83a0
};
extern DrawVec DAT_00581db4;
extern DrawFill DAT_00581dc4;
extern DrawFill DAT_00581dd4;
#if 0 // 2026-12-20 (iteration 283): file-scope in src/unk_4b7a40.cpp (s_cullFrustum). Old line (6fad110):
extern DrawFrustum DAT_0057bc88;
#endif
extern DrawQueue g_drawQueue;  // 0x57bda0
class DrawContext;
extern DrawContext* g_drawContext;  // 0x581de4
extern int g_drawStamp;  // 0x502470
extern int g_savedRenderStateB;  // 0x57bdb0

// A float with an empty destructor (gives the constructor one unwind state).
// 2026-12-15 (iteration 219): retired by the corrected layout below (DrawWord / DrawParams); no user left.
#if 0
struct DrawScalar {
    ~DrawScalar() {}
    float value;
};
#endif

struct DrawWord {
    ~DrawWord() {}
    int value;
};
struct DrawParams {
    ~DrawParams() {}
    float a;       // 0x0
    float b;       // 0x4
    float c;       // 0x8
    int mode;      // 0xc
};

class DrawContext : public SceneNode {
public:
    DrawContext();                                      // 0x4b7a40
    virtual ~DrawContext();                             // 0x4b7bd0 (scalar deleting), body 0x4b7bf0
    virtual void Slot1(void* view);                     // 0x4b8310
#if 0 // 2026-12-20 (iteration 283): the device is the RenderDevice (the callers pass DAT_0056b0ac; it only reaches ViewFrustum::Init). Old line (6fad110):
    void CullViews(DrawDevice* device, int unused);     // 0x4b7c80 (ret 8; the callers pass a second pointer it never reads)
#endif
    void CullViews(class RenderDevice* device, int unused); // 0x4b7c80 (ret 8; the callers pass a second pointer it never reads)
    void DrawViews(DrawDevice* device, void* view);                 // 0x4b8160
    void BeginQueue(DrawDevice* device, int unused);    // 0x4b82f0
    void StampVisible();                                // 0x4b8340
    DrawArray<SceneNode*> roots;                        // 0x124
    DrawArray<SceneNode*> solids;                       // 0x138: flagged-4 (translucent-bounds) nodes
    DrawArray<SceneNode*> normals;                      // 0x14c
    DrawArray<SceneNode*> specials;                     // 0x160: type-2 nodes
    // Three destructible members (EH states 5-7 in the constructor; 0x184 is plain); their roles are unknown.
    // 2026-12-15 (iteration 219): 0x184 is not plain, see below.
    // 2026-12-15 (iteration 219): the original destroys members at 0x174, 0x178 and 0x188 (ehcheck.py), not at 0x174 / 0x180 / 0x188.
    // Slot90 receives &0x174 and the floats at 0x178 / 0x17c / 0x180 plus the dword at 0x184 (a mode flag): a 4-byte member and a
    // 16-byte member. Previous layout: ScenePoint unk174 (0x174), DrawScalar unk180 (0x180), int unk184 (0x184).
    DrawWord unk174;                                    // 0x174
    DrawParams unk178;                                  // 0x178: three floats and the mode dword
    ScenePoint unk188;                                  // 0x188
};
#endif
