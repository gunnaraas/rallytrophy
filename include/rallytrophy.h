/* Shared declarations for the Rally Trophy decomp.
 * Unnamed functions and globals keep their Ghidra names (FUN_/DAT_<address>)
 * until we know what they are, so symbols line up with the original layout. */
#ifndef RALLYTROPHY_H
#define RALLYTROPHY_H

#define _WIN32_DCOM // CoInitializeEx
#include <windows.h>
#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#pragma warning(disable : 4786) // VC6: identifier truncated in debug info (STL)
#include <vector>
#include <stdexcept>
#include <string>

/* Globals */
extern char g_installPath[0x400]; /* game install directory */  // 0x56b300
extern HKEY g_registryKey;        /* HKLM\Software\Bugbear\Rally Trophy */  // 0x56b0a8

// Display modes offered by a renderer adapter (setup dialog).
struct DisplayMode {
    // 2026-12-24 (iteration 342): GetRefreshCount(), which nothing called, is gone (keeps the symbol count LoadConfig 0x411600 depends on). Previous line: commit 1c250117.
    int GetRefresh(int index) const { return refresh[index]; }
    DWORD GetAntialias() const { return antialias; }

    int unk0;
    long width;       // 0x4
    long height;      // 0x8
    long bpp;         // 0xc
    DWORD antialias;  // 0x10: bit n set = n-sample anti-aliasing supported
    int refreshCount; // 0x14
    int refresh[1];   // 0x18: refresh rates in Hz (0 = default)
};

// The numbers of RenderDevice::SetRenderState, Clear and SetDepthFunc.
// 2026-12-24 (iteration 341): read from the switch of bbdx8.dll (1.00) at 0x10009410; 2, 3, 4 and 10 do nothing there.
enum RenderState {
    RS_CULL_MODE = 1,          // CullMode
    RS_DEPTH_WRITE = 5,    // D3DRS_ZWRITEENABLE
    RS_TEXTURE_QUALITY = 6,
    RS_TEXTURE_FILTER = 7, // 0 point, 1 linear, 2 anisotropic
    RS_MIP_FILTER = 8,     // 0 none, 1 point, 2 linear
    RS_MIP_LEVELS = 9,     // stored, not read
    RS_NO_BLENDING = 11,   // materials are alpha tested instead of blended
    RS_FOG = 13,          // D3DRS_FOGENABLE
    RS_MIRRORED = 14      // stored for the game (the mirror's view is flipped)
};
enum CullMode { CULL_NONE, CULL_CLOCKWISE, CULL_COUNTERCLOCKWISE };
enum ClearFlags { CLEAR_COLOR = 1, CLEAR_DEPTH = 2 };   // RenderDevice::Clear
enum DepthFunc { DEPTH_LESS_EQUAL = 4, DEPTH_ALWAYS = 8 }; // the values of D3DCMPFUNC

// Renderer device implemented by the plugin DLL (Device/bbdx8.dll). Only the
// vtable slots and fields the game uses so far are named; slot N is at +4*N.
class RenderDevice {
public:
    virtual ~RenderDevice();
    virtual const char* GetName(); // 0x4
    virtual GUID* GetGuid();                       // 0x8
    virtual std::vector<DisplayMode*>* GetModes(); // 0xc
    virtual void vf04();
    virtual DWORD* GetCaps(); // 0x14: [0] bits 1/2 = detail features, [1] bit 3
    virtual void vf06();
    virtual void vf07();
    virtual char ReadChar(); // 0x20: next typed character
    virtual void FlushChars(); // 0x24: forget the typed characters
    virtual void vf10();
    virtual HWND OpenWindow(HINSTANCE instance, const char* title, HICON icon, HCURSOR cursor,
                            DisplayMode* mode, int refresh, int antialias, int flags); // 0x2c
    virtual void Release(); // 0x30: also undoes a failed CreateWindow
    virtual void Present(); // 0x34
    // 2026-12-19 (iteration 275): slots with their parameters as the device views of the mirror (include/unk_464ab0.h MirrorDevice),
    // the environment map (include/unk_459230.h), the shadow (include/unk_46fdf0.h) and the race loop (include/unk_481390.h
    // RaceDeviceSlots) call them: 0x38 / 0x3c here, Clear 0x58, SetOrtho 0xc8, DrawRect 0x10c below. fakematch: the set is the one
    // that keeps the six header reactors exact after this iteration's MouseInput / HudPoint / RenderDevice steps (measured; with 0x7c
    // SetRenderTarget(texture, face, a, b) as well LoadConfig 0x411600 is off by 3 bytes, so 0x7c stays vf31). Old lines in #if 0.
#if 0
    virtual void vf14();
    virtual void vf15();
#endif
    virtual void SetViewport(int x, int y, int w, int h);       // 0x38
    virtual void GetViewport(int* x, int* y, int* w, int* h);   // 0x3c
    virtual void vf16();
    virtual float GetAspect(); // 0x44: pixel aspect of the display mode
    // 2026-12-19 (iteration 275): slots 18 / 19 named from RaceSession::RaceLoop 0x493650's F12 screenshot (`call [eax+0x48]`, the
    // result wrapped in a new VidImage and saved as ScreenShots/rally_%i.tga, then `call [eax+0x4c]`), as the RaceDeviceSlots view
    // (include/unk_481390.h) declares them. Old lines:
#if 0
    virtual void vf18();
    virtual void vf19();
#endif
    virtual class VidImage* GrabFrame(); // 0x48: the back buffer as an image (0 if unavailable)
    virtual void ReleaseFrame();         // 0x4c
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0x50 is SetPaused(int) (src/unk_495640.cpp's RenderDeviceSlots view: InputConfig pauses / resumes the device). Old line:
    virtual void vf20();
#endif
    virtual void SetPaused(int paused); // 0x50
    virtual void vf21();
#if 0 // 2026-12-19 (iteration 275): see SetViewport above. Old line:
    virtual void vf22();
#endif
    virtual void SetClearColor(class ColorF color); // 0x58: clear the target (the colour by value: r, g, b, a floats)
    // 2026-12-17 (iteration 259): vf23 / vf24 / vf41 with their parameters, as the RaceDeviceSlots view calls them (Slot23(1.0f),
    // Slot24(2), Slot41(5, 0.04f, 0.49f): unk_491fb0.cpp, unk_464ab0.cpp). fakematch: this set (+5 symbols) is the one that keeps the
    // header reactors (LoadConfig 0x411600, FUN_004a2440, SnowFall) exact after SetProjection moved below; old lines in #if 0.
#if 0
    virtual void vf23();
    virtual void vf24();
#endif
    virtual void SetClearDepth(float value); // 0x5c
    virtual void Clear(int flags);  // 0x60: ClearFlags
    virtual void vf25();
    virtual void vf26();
    virtual int BeginScene(); // 0x6c
    virtual void EndScene(); // 0x70
    virtual void PushRenderTarget();  // 0x74
    virtual void PopRenderTarget();  // 0x78
#if 0 // 2026-12-19 (iteration 276): slot 31 (0x7c) is the render-target select: the shadow's `SetRenderTarget(spriteA.texture, 0, 0, 0)`
      // (include/unk_46fdf0.h, src/unk_46fdf0.cpp) and the environment map's `BeginFace(car->target, face, 1, 1)` (include/unk_459230.h,
      // src/unk_459230.cpp) call it through device views of DAT_0056b0ac with a texture and three ints. Old line:
    virtual void vf31();
#endif
    virtual void SetRenderTarget(class Texture* target, int face, int a, int b); // 0x7c
#if 0 // 2026-12-19 (iteration 275): RaceLoop pushes the mode (`push 3; call [eax+0x80]`, five sites). Old line:
    virtual void vf32();
#endif
    virtual void Flush(int mode); // 0x80
    virtual void SetRenderState(int state, int value); // 0x84
    virtual int GetRenderState(int state); // 0x88
    virtual void SetMaterial(class Sprite* material); // 0x8c: select the material
    // 2026-12-20 (iteration 278): slot 36 (0x90) with its parameters: DrawContext::DrawViews 0x4b8160 calls it on the device it is given
    // (DAT_0056b0ac) with the fog mode, &its DrawWord 0x174 and the three floats at 0x178 (DrawDevice::Slot90, include/unk_4b7a40.h).
    // fakematch: the parameter set declared this iteration (slots 0x90 / 0x9c / 0xf4 / 0xf8) is the one that keeps the header reactors
    // exact after RaceDeviceSlots (include/unk_481390.h) was retired (typedef probes; NOTES iteration 278). Old line:
#if 0
    virtual void vf36();
#endif
    virtual void SetFog(int mode, class Color* color, float a, float b, float c); // 0x90
    virtual void DisableLights();  // 0x94
    virtual void EnableLights(int value); // 0x98
    // 2026-12-20 (iteration 278): slot 39 (0x9c) with its parameters: DrawViews hands each type-2 node (the lights) with its index to
    // it (DrawDevice::Slot9c).
    // fakematch: the parameter set declared this iteration (slots 0x90 / 0x9c / 0xf4 / 0xf8) is the one that keeps the header reactors
    // exact after RaceDeviceSlots (include/unk_481390.h) was retired (typedef probes; NOTES iteration 278). Old line:
#if 0
    virtual void vf39();
#endif
    virtual void SetLight(class SceneNode* light, int index); // 0x9c
#if 0 // 2026-12-19 (iteration 276): DrawContext::DrawViews 0x4b8160 calls slot 40 (0xa0) on the device it is given (DAT_0056b0ac: RaceLoop,
      // the mirror, the environment map) with the address of its ScenePoint at 0x188 (DrawDevice::Slota0, include/unk_4b7a40.h).
      // fakematch: declared with its parameter for the header reactors (with SetRenderTarget 0x7c and the BodyElem record the six are
      // exact at +1 symbol only: typedef probes 0..8). Old line:
    virtual void vf40();
#endif
    virtual void SetAmbient(const class Vec3* value); // 0xa0
#if 0 // 2026-12-17 (iteration 259): see vf23 above
    virtual void vf41();
#endif
    virtual void SetAlphaTest(int mode, float a, float b); // 0xa4
    virtual void SetDepthFunc(int value); // 0xa8
    virtual void vf43();
    virtual void ResetWorldMatrix(int value); // 0xb0
    virtual void GetWorldMatrix();  // 0xb4
    virtual void SetWorldMatrix(const float* world, int flag); // 0xb8: set the world matrix
    virtual void GetCameraMatrix();  // 0xbc
    virtual void SetCameraMatrix(const float* matrix, int flag); // 0xc0
    virtual void GetProjectionMatrix();  // 0xc4
#if 0 // 2026-12-19 (iteration 275): see SetViewport above. Old line:
    virtual void vf50();
#endif
    virtual void SetOrtho(const float* m, float a, float b, float c, int flag); // 0xc8
    virtual void SetPerspective(float a, float b, float c, float d, int flag); // 0xcc
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0xd0 is SetupFrustum(ViewFrustum*) (include/unk_4ba440.h's FrustumDevice view). Old line:
    virtual void vf52();
#endif
    virtual void SetupFrustum(class ViewFrustum* frustum); // 0xd0
    // 2026-12-20 (iteration 283): ViewFrustum::Init (src/unk_4ba5f0.cpp) calls it and GetMatrixB on the RenderDevice (the FrustumDevice view is retired).
    virtual void vf53();
    virtual void GetWorldViewMatrix();  // 0xd8
    virtual void GetWorldViewProjectionMatrix();  // 0xdc
    virtual void GetInverseWorldMatrix();  // 0xe0
    virtual const float* GetViewMatrix(); // 0xe4: current view matrix (4x4, row vectors)
    virtual const float* GetMatrixB(); // 0xe8: second matrix (4x4, row vectors; the view matrix's counterpart)
    virtual void vf59();
    virtual void vf60();
    // 2026-12-20 (iteration 278): slots 61 / 62 (0xf4 / 0xf8) with their parameters: the sky's lens flare projects a world point to clip space and
    // then to the screen through the device (SkyDevice::Project / ToScreen, include/unk_4758b0.h, src/unk_4758b0.cpp).
    // fakematch: the parameter set declared this iteration (slots 0x90 / 0x9c / 0xf4 / 0xf8) is the one that keeps the header reactors
    // exact after RaceDeviceSlots (include/unk_481390.h) was retired (typedef probes; NOTES iteration 278). Old line:
#if 0
    virtual void vf61();
    virtual void vf62();
#endif
    virtual void ProjectPoint(class Vec4* out, const class Vec3& point); // 0xf4: world point to clip space (x, y, z, w)
    virtual void ClipToScreen(class Vec4* point); // 0xf8: clip space to screen, in place
    virtual void vf63();
    virtual void DrawBufferedMesh(class DynamicMesh* mesh); // 0x100: draw a mesh
    virtual void DrawMesh(class DynamicMesh* mesh, int flags); // 0x104: draw a dynamic mesh
    // 2026-12-19 (iteration 275): HudPoint is Vec2 (previous line
    // `virtual void vf66(class HudPoint* positions, class HudPoint* uvs, DWORD color, float sx, float sy); // 0x108: textured quad`: commit 495f1c4).
#if 0 // 2026-12-19 (iteration 277): named, and the colour is a Color by value: the race-mode / menu / HUD callers (the RaceDeviceSlots
      // view's DrawQuad) copy a Color object into the argument (`or edi,-1; mov [color],edi; push edi`, Game::DrawMainLine 0x4355a0: a
      // DWORD argument folds to `push -1`, 4 bytes off in ~20 functions); LoadScreen::Draw passes its Color `white`, TrailQueue::Draw its
      // Color entries (the queue's four 4-byte elements have the empty ctor / dtor: CarEventQueue::ids, include/unk_45e480.h). Old line:
    virtual void vf66(class Vec2* positions, class Vec2* uvs, DWORD color, float sx, float sy); // 0x108: textured quad
#endif
    virtual void DrawTexturedQuad(class Vec2* positions, class Vec2* uvs, class Color color, float sx, float sy); // 0x108: textured quad
#if 0 // 2026-12-19 (iteration 275): see SetViewport above. Old line:
    virtual void vf67();
#endif
    virtual void DrawRect(class Vec2* position, class Color color, float sx, float sy); // 0x10c: untextured quad
    virtual void DrawSpriteQuad(class SpriteQuad* quad); // 0x110: draw one textured rectangle
    virtual void DrawQuad(class EffectVertex* quad, void* texture, float depth); // 0x114: sprite from 4 vertices
#if 0 // 2026-12-20 (iteration 280): fakematch: the reactor settlement of the Particle-view retirement (NOTES iteration 280); real parameters: 0x118 is DrawImage(ConfigImage*) (src/unk_495640.cpp's RenderDeviceSlots view: the DirectInput configure image). Old line:
    virtual void vf70();
#endif
    virtual void DrawImage(class Texture* image); // 0x118
    virtual class ModelUploadBuffer* CreateVertexBuffer(int format, int count, int flags, int type); // 0x11c (0 on failure)
    virtual void DestroyVertexBuffer(ModelUploadBuffer* buffer); // 0x120
    virtual ModelUploadBuffer* CreateIndexBuffer(int count, int flags, int type); // 0x124 (0 on failure)
    virtual void DestroyIndexBuffer(ModelUploadBuffer* buffer); // 0x128
    virtual void LoadFileData(const char* name, void* data, int size, int slot); // 0x12c
    virtual char HasEffect(int feature);                               // 0x130

    int GetWidth() const { return m_width; }
    int GetHeight() const { return m_height; }

    int m_width;   // 0x4
    int m_height;  // 0x8
    DWORD m_memory; // 0xc: video memory (MB)
    // Typed view of the fields behind unk10 (defined by the model/texture module, include/texture.h).
    char unk10[0x10];
    class VidDevice* textures; // 0x20: texture/surface factory
    int frame;      // 0x24: compared with the mesh animators' stamp (each runs once per frame)
    char m_active;  // 0x28: rendering possible (window active)
    void SetTextInput(int on) { m_textInput = on; }
    int m_textInput; // 0x2c: typed characters are queued
    char unk30[0x5c - 0x30];
    int m_charCount; // 0x5c: queued characters
};

// Programs the projection (field of view, aspect 1, near, far) through vf51. The original stores the three float
// parameters to homes and pushes them from registers, which a direct vf51 call does not do (RainEffect::Update 0x473470,
// the mirror 0x464ab0..). 2026-12-17 (iteration 259): one inline here for the copies of src/unk_464ab0.cpp and src/unk_472c90.cpp.
inline void SetProjection(RenderDevice* device, float fov, float nearPlane, float farPlane)
{
    device->SetPerspective(fov, 1.0f, nearPlane, farPlane, 1);
}

#ifdef RT_FILE_TYPED_LAYOUT
class fstream;
// zlib's z_stream (0x38 bytes); the game links zlib statically.
struct FileZStream {
    unsigned char* next_in;   // 0x00
    unsigned int avail_in;    // 0x04
    unsigned long total_in;   // 0x08
    unsigned char* next_out;  // 0x0c
    unsigned int avail_out;   // 0x10
    unsigned long total_out;  // 0x14
    char* msg;                // 0x18
    void* state;              // 0x1c
    void* zalloc;             // 0x20
    void* zfree;              // 0x24
    void* opaque;             // 0x28
    int data_type;            // 0x2c
    unsigned long adler;      // 0x30
    unsigned long reserved;   // 0x34
};
#endif

// Buffered file (0x4078 bytes, mostly a 16 KB buffer), implemented around 0x4a4d40.
class File {
public:
    File();                             // 0x4a4d40
    File(const char* name, int mode);   // 0x4a4e00
    ~File();                            // 0x4a4d90
    bool Open(const char* name, int mode); // 0x4a4f50
    static bool Exists(const char* name); // 0x4a6050
    void Close();                       // 0x4a5d00
    int Read(void* data, int size);     // 0x4a5e00
    int Write(const void* data, int size); // 0x4a5e90
    int GetSize();                      // 0x4a5ff0
    int ReadLine(char* buffer, int size); // 0x4a5ee0
#if defined(RT_FILE_TYPED_LAYOUT) || defined(RT_FILE_CHUNK_HELPERS)
    // Declared only where used: more public declarations flip FUN_004a2440 (header-count effect, NOTES.md).
    int Tell();                         // 0x4a5fc0
    bool Skip(int count);               // 0x4a5f40
    int AtEnd();                        // 0x4a5f70
    int Error();                        // 0x4a5fa0
#endif

private:
    int OpenArchiveEntry(const char* name, int mode, int probe);
#ifdef RT_FILE_TYPED_LAYOUT
    // Private helpers are declared only for the File sources: one more declaration
    // here flips FUN_004a2440 and SnowFall::SnowFall (header-count effect, NOTES.md).
    void Reset();       // 0x4a4e60
    void Refill();      // 0x4a6090
    void CheckRead();   // 0x4a63b0
    void CheckWrite();  // 0x4a61d0
    fstream* m_stream;    // 0x0
    std::string m_name;   // 0x4, 16 bytes in the VC6 ABI
    bool m_encrypted;     // 0x14: payload bytes are XOR-masked with the key table
    bool m_compressed;    // 0x15: payload is a zlib stream
    bool m_textMode;      // 0x16: opened with mode bit 0x100
    int m_size;           // 0x18: logical size, -1 when unknown
    int m_position;       // 0x1c: logical bytes produced so far
    int m_rawOffset;      // 0x20: next raw byte to fetch
    int m_rawEnd;         // 0x24: end of the raw payload
    int m_archiveOffset;  // 0x28: payload offset inside the archive
    FileZStream m_zstream; // 0x2c
    int m_zextra;         // 0x64: cleared before inflateInit
    int m_unused68;       // 0x68: cleared by the reset helper
    int m_unused6c;       // 0x6c: cleared by the reset helper
    int m_cursor;         // 0x70: read position inside the window
    int m_windowSize;     // 0x74: valid bytes in the window
    unsigned char m_packed[0x2000];  // 0x78: raw input of the compressed path
    unsigned char m_window[0x2000];  // 0x2078: decoded bytes handed to Read
#else
    // Other translation units see the same-sized opaque storage. Giving VC6
    // the string member declaration there changes unrelated caller codegen.
    char m_data[0x4078];
#endif
};

// Archive-backed file lookup; nonzero means a matching asset exists.
int ArchiveHasEntry(const char* name);

typedef RenderDevice DisplayAdapter; // the adapter list holds the device objects themselves

struct AdapterEntry { // 0x14 bytes; array at DAT_0056b968
    DisplayAdapter* adapter; // 0x0
    DisplayMode* mode;       // 0x4: selected mode
    int modeIndex;           // 0x8
    int refresh;             // 0xc: Settings::refresh
    int antialias;           // 0x10: Settings::antialias
};

// Doubly linked list (not STL) with a free list of recycled nodes (0x14 bytes).
template <class T>
class List {
public:
    struct Node {
        ~Node() {}
        Node* next; // 0x0
        Node* prev; // 0x4
        T data;     // 0x8
    };

    List()
    {
        m_head = m_tail = m_free = 0;
        m_count = 0;
        m_freeCount = 0;
    }

    ~List()
    {
        RemoveAll();
        Node* node = m_free;
        while (node) {
            Node* next = node->next;
            delete node;
            node = next;
        }
        m_free = 0;
    }

    void AddTail(T item);         // out of line (0x4aecf0 for pointer types)
    void RemoveNode(Node* node);  // out of line (0x414490 for pointer types)

    // Unlinks the head node and recycles it on the free list.
    void RemoveHead()
    {
        Node* node = m_head;
        m_head = node->next;
        if (node == m_tail) {
            m_tail = node->prev;
        } else {
            m_head->prev = node->prev;
        }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }

    // Unlinks any node and recycles it on the free list.
    void Remove(Node* node)
    {
        if (node == m_head) {
            m_head = node->next;
        } else {
            node->prev->next = node->next;
        }
        if (node == m_tail) {
            m_tail = node->prev;
        } else {
            node->next->prev = node->prev;
        }
        node->next = m_free;
        node->prev = 0;
        m_free = node;
        m_freeCount++;
        m_count--;
    }

    void RemoveAll()
    {
        while (m_head) {
            RemoveHead();
        }
    }

    Node* m_head;    // 0x0
    Node* m_tail;    // 0x4
    Node* m_free;    // 0x8
    int m_count;     // 0xc
    int m_freeCount; // 0x10
};

typedef List<RenderDevice*>::Node AdapterNode;

// Growable array (not STL): contiguous storage reallocated in steps of m_grow.
template <class T>
class Array {
public:
    Array(int capacity, int grow)
    {
        m_count = 0;
        m_capacity = capacity;
        m_grow = grow;
        m_data = (T*)operator new(capacity * sizeof(T));
        m_end = m_data;
    }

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

    // 2026-12-24 (iteration 341): the destructor and the four accessors come from DrawArray (include/unk_4b7a40.h), the same template.
    ~Array() { operator delete(m_data); }
    void Clear() { m_end = m_data; m_count = 0; }
    T* Begin() { return m_data; }
    T* End() { return m_end; }
    int Count() { return m_count; }
    T& operator[](int index) { return m_data[index]; }

    T* m_data;      // 0x0
    T* m_end;       // 0x4
    int m_count;    // 0x8
    int m_capacity; // 0xc
    int m_grow;     // 0x10
};

// Subsystem objects owned by the WinMain module, named after their global
// until their purpose is known. All have non-virtual destructors.
#include "sound.h" // DeviceInfo, T_56b0b0 (sound system)

// Game controllers. src/unk_495640.cpp includes include/unk_495640.h first,
// which defines the full class (same 0x188-byte layout); other files see this
// opaque view, because the full declaration changes the setup dialog's code
// generation in winmain.cpp.
#ifndef UNK_495640_H
// 2026-12-18 (iteration 269): T_56b0b4 is ControllerInput, the DirectInput 8 game-controller manager (NOTES iteration 268 near-miss section); opaque view and extern renamed. Old line:
#if 0
class T_56b0b4 { // 0x188 bytes
#endif
class ControllerInput { // 0x188 bytes
public:
// 2026-12-18 (iteration 269): renamed to ControllerInput. Old lines:
#if 0
    T_56b0b4(HWND window, int unk); // 0x495650
    ~T_56b0b4();                    // 0x4959a0
#endif
    ControllerInput(HWND window, int unk); // 0x495650
    ~ControllerInput();                    // 0x4959a0

private:
    char m_data[0x188];
};
#endif
// Networking (DirectPlay 8): src/unk_4843e0.cpp sees the full class from
// include/unk_4843e0.h (same layout); other files see this opaque view.
// 2026-12-15 (iteration 244): the one definition is include/unk_4843e0.h (every user of NetSession includes it); this opaque
// copy made `rallytrophy.h` then `unk_4843e0.h` a C2011 redefinition (src/unk_416f30.cpp could not include unk_45e480.h). Old text:
#if 0
#ifndef UNK_4843E0_H
class NetSession { // 0x4a0 bytes
public:
    NetSession();           // 0x4843e0
    ~NetSession();          // 0x4844a0
    void FUN_0048e660();
    int IsLobbied();   // non-zero: skip the front end and go straight to FUN_00434300

private:
    char m_data[0x4a0];
};
#endif
#endif
class NetSession; // include/unk_4843e0.h
class T_56b0bc { // input
public:
    T_56b0bc();       // 0x4b6e10
    ~T_56b0bc();      // 0x4b6f60
    void ClearKeys(); // 0x4b7390
};
// 2026-12-19 (iteration 275): T_56b0c0 is the MouseInput (below): the class of DAT_0056b0c0 (WinMain's `new`), whose
// GetPosition 0x4243c0 / SetPosition 0x4b6d00 the menus call with `mov ecx, [0x56b0c0]`, and whose static cursor (0x57ba00)
// the mouse hook writes. The view MouseInput of include/unk_481390.h and the file-local ones (MouseView, MouseHud,
// src/input_mouse.cpp's) are retired onto it. Old text:
#if 0
class T_56b0c0 {
public:
    T_56b0c0();  // 0x4b6ac0
    ~T_56b0c0(); // 0x4b6bf0
};
#endif
class Vec2;
// The mouse input (DAT_0056b0c0): a thread mouse hook (shared by every instance, counted) that keeps the cursor position
// and the button edges.
class MouseInput {
public:
    MouseInput();                      // 0x4b6ac0: installs the hook for the first instance
    ~MouseInput();                     // 0x4b6bf0: removes it with the last
    Vec2* GetPosition();               // 0x4243c0: &cursor
    void SetPosition(Vec2* position);  // 0x4b6d00: moves the system cursor there
    // The original also declares `static Vec2 cursor;` (0x57ba00) here; it is declared in src/input_mouse.cpp's TU only (a
    // static data member declaration in this header renumbers every TU's `_$E` symbols; see the dated note there).
};
// A loaded renderer plugin DLL.
struct Plugin { // 8 bytes
    List<RenderDevice*>* devices; // 0x0: returned by the DLL's BeGetDevices()
    HMODULE module;               // 0x4
};

typedef List<RenderDevice*>* (*BeGetDevicesFunc)();

// 2026-12-15 (iteration 196): renamed from T_56b980: loads device/bbdx8.dll (BeGetDevices) and keeps the renderer devices of the loaded plugins.
class RenderPluginLoader { // renderer plugin loader (0x28 bytes), loads device/bbdx8.dll
public:
    RenderPluginLoader();                                // 0x4bbdf0
    ~RenderPluginLoader();                               // 0x4bbe20
    int LoadPlugin(const char* dll);         // loads a plugin; returns the device count
    int SelectDevice(DisplayAdapter* adapter); // selects the adapter
    List<RenderDevice*>* GetDevices();       // all devices
    void UnloadPlugins();                       // unloads the plugins

    List<RenderDevice*> m_devices; // 0x0
    List<Plugin*> m_plugins;       // 0x14
};

// Bink video player (0xac bytes).
class BinkVideo {
public:
    BinkVideo(const char* name, RenderDevice* device, int flags); // 0x4097a0
    ~BinkVideo();                                                 // 0x40a060
    void Render(RenderDevice* device);                            // 0x40a0f0
    int Update();                                                 // 0x40a4a0: -1 done, 1 new frame
    void EmptyStub();                                             // 0x48e660 (empty, folded): called after creation and per frame

private:
    char m_data[0xac];
};

// The game itself (0x139894 bytes). The full layout is include/unk_4303e0.h (its TU defines GAME_FULL_LAYOUT).
// 2026-12-15 (iteration 200): the opaque Game view that stood here under #ifndef GAME_FULL_LAYOUT is gone; the one
// definition is include/unk_4303e0.h (winmain.cpp includes it; GAME_FULL_LAYOUT no longer exists). Its member comments:
// Game() 0x4303e0; ~Game() 0x430760; Run() runs the game (menus and races); RunNetworkGame() alternative entry used
// when T_56b0b8::FUN_004853d0() is set.

// Full-screen image such as the loading screen (0x48 bytes). The typed layout is include/loading_screen.h
// (its TU defines LOADING_SCREEN_FULL_LAYOUT).
#ifndef LOADING_SCREEN_FULL_LAYOUT
class LoadingScreen {
public:
    LoadingScreen(RenderDevice* device, const char* image, int unk1, int unk2); // 0x4a8ae0
    ~LoadingScreen();                                    // 0x4a8bb0
    void SetBlend(int source, int dest);                 // 0x4a9280 (2026-12-16 (iteration 246): was OverlayImage::SetGrid of unk_481390.h)
    void Draw(RenderDevice* device, int unk);            // 0x4a92c0

private:
    char m_data[0x48];
};
#endif

extern char g_quitRequested; /* quit requested */  // 0x57b9f4

int PumpMessages(int wait); /* pumps window messages; 0 once the game should quit */

// Exceptions the game throws (RTTI exists only for these).
// Empty in release; identical bodies fold to 0x402c90. Inline with a body: every object gets its own copy at the
// end, so only header inline functions emitted after it (file_error's constructor) see it as non-throwing.
inline void DebugLogStub(const char* format, ...) {}

// original: FUN_00405aa0 (implicit copy constructor establishes the layout).
class file_error : public std::runtime_error {
public:
    file_error(const std::string& filename, const std::string& message)
        : std::runtime_error("File error: " + message + " " + filename),
          m_message(message), m_filename(filename)
    {
        DebugLogStub("file error: %s %s", filename.c_str(), message.c_str());
    }

    std::string m_message;  // 0x1c
    std::string m_filename; // 0x2c; total size 0x3c
};

class assertion_error : public exception {
public:
    assertion_error(const std::string& what);
    std::string m_message;
};

// Parsed command line (0x1008 bytes).
class CommandLine {
public:
    CommandLine(const char* commandLine); // 0x4bc210
    ~CommandLine();                       // 0x4bc240
    void Parse(const char* commandLine);  // 0x4bc250
    int GetCount() const { return m_count; }
    const char* GetArg(int index) const { return m_args[index]; }

    int m_count;           // 0x0
    char* m_args[0x400];   // 0x4
    char* m_buffer;        // 0x1004: copy of the command line, split in place
};

/* winmain.cpp */
extern CommandLine* g_commandLine;  // 0x56b0c4
extern int g_setupOnly;  /* "setup" on the command line: only show the setup dialog */  // 0x56b998
extern HICON g_appIcon;  // 0x56b98c
extern Array<AdapterEntry> g_adapterEntries; /* display adapters (setup dialog) */  // 0x56b968
extern HANDLE g_setupImage1, g_setupImage0; /* setup dialog images */  // 0x56b960, 0x56b964
int SelectSavedDevice(void);
BOOL CALLBACK SetupDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);
extern int g_selectedAdapter;           /* selected adapter */  // 0x56b984
extern int g_selectedSoundDevice;           /* selected sound device */  // 0x56b988
extern int g_setupAdvancedOptions;           /* setup dialog: advanced options enabled */  // 0x56b0f8
const char* GetLanguageName(int index);  /* language name */
// WinMain-owned subsystem objects (roles observed from their constructors and
// call sites in winmain.cpp and the subsystem headers): sound, DirectInput
// controllers, DirectPlay networking, keyboard hook, mouse hook, renderer DLL.
extern T_56b0b0* g_soundSystem;  // 0x56b0b0
// 2026-12-18 (iteration 269): renamed to ControllerInput (previous line `extern T_56b0b4* DAT_0056b0b4;`: commit 403cd46).
extern ControllerInput* g_controllerInput;  // 0x56b0b4
extern NetSession* g_netSession;  // 0x56b0b8
extern T_56b0bc* g_keyboardInput;  // 0x56b0bc
// 2026-12-19 (iteration 275): the mouse input (previous line `extern T_56b0c0* DAT_0056b0c0;`: commit 495f1c4).
extern MouseInput* g_mouseInput;  // 0x56b0c0
extern RenderPluginLoader* g_renderPluginLoader;  // 0x56b980
void FreeLanguageTexts(void);
void FillDisplayModeCombo(HWND dialog);
void FillRefreshAndAntialiasCombos(HWND dialog);
void ShutdownSubsystems(void);
void PlayBugbearLogo(void);
void RunGameFlow(const char* commandLine);
void PlayJoWooDLogo(void);
void PlayIntroVideo(void);
void FreeArchiveCaches(void);
unsigned short GetFpuControlWord(void);
extern RenderDevice* g_renderDevice; /* active renderer device */  // 0x56b0ac
extern void* g_shaderFiles[0x40];   /* file data loaded by LoadShaderFile */  // 0x56b0fc
// Game settings, saved as a 0x98-byte file (see FUN_004a4440 / FUN_004a45c0).
#define SETTINGS_MAGIC 0x20011015
struct Settings {
    DWORD magic;       // 0x00: SETTINGS_MAGIC
    GUID adapter;      // 0x04: selected adapter
    char device[80];   // 0x14: selected sound device name
    int speakers;      // 0x64: 0 = 2 speakers, 1 = headphones, 2 = surround, 3 = 4 speakers
    int width;         // 0x68
    int height;        // 0x6c
    int bpp;           // 0x70
    int refresh;       // 0x74: refresh rate (Hz, 0 = default)
    int antialias;     // 0x78: anti-aliasing samples (0 = none)
    char tripleBuffered; // 0x7c: window creation flag (cleared if the mode fails)
    char unk7d;        // 0x7d
    char unk7e;        // 0x7e: set by FUN_004a45c0
    int language;      // 0x80: index into the language list
    int textureQuality; // 0x84: 0 = 16 bits, 1 = 32 bits, 2 = compressed (render state 6)
    int textureFilter;  // 0x88: 0 nearest, 1 linear, 2 anisotropic (render state 7)
    int mipFilter;      // 0x8c: 0 none, 1 nearest, 2 linear (render state 8)
    int sampleRate;     // 0x90: index into DAT_005015b0 (11/22/44 kHz)
    int voices;         // 0x94: index into DAT_00501590 (8..64 voices)
};
extern Settings g_settings;  // 0x56b8c8
extern int g_settingsMissing;  // 0x56b990
bool FileExists(const char* name); /* file exists */
int GetLanguageCount(void);              /* language count */
int GetLanguageId(int index);         /* language id (PRIMARYLANGID) */
void LoadSettingsFile(const char* name);
extern LARGE_INTEGER g_performanceFrequency; /* performance counter frequency */  // 0x501530
extern int g_frameLimitDebt, g_frameLimitOvershoot, g_frameLimiterReady;  // 0x56b0ec, 0x56b0f4 [0x56b0f0]
extern int g_viewDistanceByLevel[5], g_trackDetailByLevel[5], g_reflectionByLevel[5], g_effectDetailByLevel[5], g_playerDetailByLevel[5], g_opponentDetailByLevel[5];  // 0x5015bc, 0x5015d0, 0x5015e4, 0x5015f8, 0x50160c, 0x501620
// Option blocks (initialised data in .data; the original has them as objects: values of 0 lie between the others, where
// VC6 puts a plain int without a value into .bss, and each block starts at a multiple of 8). The names are ours.
struct RenderOptions {
    int unk00;                 // 0x00: set by OpenWindowAndCreateSubsystems, never read
    int renderToTexture;       // 0x04: the device can render into textures
    int cubeReflections;       // 0x08
    int standardReflections;   // 0x0c
    int loadCarEnvMaps;        // 0x10
    int alphaBlendingOff;      // 0x14
    float drawDistance;        // 0x18
};
extern RenderOptions g_renderOptions;  // 0x5012e0
// Saved in the progress file: GameOptions, ForceOptions, DetailOptions, SoundVolumes, AssistOptions, UnlockState.
struct GameOptions {
    int imperialUnits;         // 0x00: miles instead of kilometres
    int ghostCarEnabled;       // 0x04
    int mirrorEnabled;         // 0x08
    int nameTagsEnabled;       // 0x0c
    int gaugesEnabled;         // 0x10
    int ghostMode;             // 0x14
    int damageEffects;         // 0x18
    int wildlifeEnabled;       // 0x1c
    int availableCars;         // 0x20: index into UnlockState::availableCarMasks
    int kickoutTime;           // 0x24
    int selectedCamera;        // 0x28: 0..5
    int difficulty;            // 0x2c: enum Difficulty
    int arcadeLapsOption;      // 0x30: index into g_arcadeLapCounts
    int playerCount;           // 0x34
    char playerNames[6][30];   // 0x38
    int playerNationalities[6];        // 0xec
};
extern GameOptions g_options;  // 0x501300
struct ForceOptions {
    int enabled;               // 0x00
    int level;                 // 0x04: percent
    int sensitivity;           // 0x08: percent
    int deadZone;              // 0x0c: percent
};
extern ForceOptions g_forceOptions;  // 0x501408
struct DetailOptions { // [0x00]-[0x14] set by AutoDetectDetail
    int viewDistance;          // 0x00: percent
    int track;                 // 0x04: 0..3
    int opponents;             // 0x08: 0..4
    int player;                // 0x0c: 0..4
    int effects;               // 0x10: 0 off, 2 high
    int reflections;           // 0x14: 0 off, 1 standard, 2 cube
    int alphaBlending;         // 0x18
    int fog;                   // 0x1c
};
extern DetailOptions g_detail;  // 0x501418
struct SoundVolumes { // percent
    int engine;                // 0x00
    int effects;               // 0x04
    int speech;                // 0x08
    int ingameMusic;           // 0x0c
    int menuMusic;             // 0x10
    int unk14;                 // 0x14: 1, only saved and loaded
};
extern SoundVolumes g_volumes;  // 0x501438
// The race that is set up or running.
struct RaceSetup {
    class NetRace* netRace;    // 0x00: the network race mode
    int networkGame;           // 0x04
    int arcadeMode;            // 0x08
    int damageEnabled;         // 0x0c
    int ftcRace;               // 0x10
    int gameMode;              // 0x14: enum GameMode
    int lapCount;              // 0x18
    int replaySpeed;           // 0x1c: 1 normal, 2 paused, 3 slow, 4 fast
    BYTE demoMode;             // 0x20: demo / attract mode
    char sessionScores;        // 0x21: "/s"
    char relayRace;            // 0x22: "/r"
    BYTE dataCorrupted;        // 0x23: a checksum was wrong
};
extern RaceSetup g_race;  // 0x501450
struct AssistOptions {
    int paceNotesEnabled;      // 0x00
    int speechEnabled;         // 0x04
    int qualifyRequired;       // 0x08
};
extern AssistOptions g_assists;  // 0x501478
struct UnlockState {
    int rallies;               // 0x00: rallies unlocked
    int arcadeRallies;         // 0x04
    int stages[5];             // 0x08: per rally
    int arcadeStages[5];       // 0x1c
    BYTE expert;               // 0x30
    BYTE arcadeExpert;         // 0x31
    DWORD cars;                // 0x34: a bit per car
    DWORD arcadeCars;          // 0x38
    DWORD carsByDifficulty[3]; // 0x3c: cars allowed per enum Difficulty
    int availableCars[4];      // 0x48: cars allowed per GameOptions::availableCars
};
extern UnlockState g_unlocks;  // 0x501498

// Progress/options file (0x1c8 bytes): a snapshot of the blocks above.
#define PROGRESS_MAGIC 0x20011217
#define PROGRESS_MAGIC_OLD 0x20010918 /* 0x1bc bytes: lacks unk1c0/unk1c4 */
struct Progress {
    DWORD magic;              // 0x000
    GameOptions options;      // 0x004
    ForceOptions force;       // 0x108
    DetailOptions detail;     // 0x118
    SoundVolumes volumes;     // 0x138
    unsigned char key[20];    // 0x150: product key blob
    UnlockState unlocks;      // 0x164
    AssistOptions assists;    // 0x1bc
};
extern Progress g_progress;  // 0x56b700
extern int g_progressInvalid;  // 0x56b994
void LoadProgressFile(const char* name);
void SaveProgressFile(const char* name);
void LimitFrameRate(int microseconds);
void LoadShaderFile(const char* name, int slot);
void SaveSettingsFile(const char* name, int flag);
void AutoDetectDetail(void);
int RunSetup(HINSTANCE instance);  /* setup dialog: 1 OK, -1 no 3D device */
bool OpenWindowAndCreateSubsystems(HINSTANCE instance); /* opens the display mode and creates subsystems */
extern HWND g_gameWindow;          /* game window */  // 0x56b0cc
extern float g_screenScaleX, g_screenScaleY; /* screen size relative to 1024x768 */  // 0x56aea8, 0x56aeac
extern int g_sampleRates[], g_voiceCounts[];  // 0x5015b0, 0x501590
void LoadLanguageTexts(int language);

// Key/value configuration file (e.g. data/language/language.ini), 20 bytes.
struct ConfigKey {
    const char* name;
    int type;
};

// Common 0x1c-byte header; typed storage starts at 0x1c.
// original: FUN_00409670 (constructor), FUN_004076c0 (allocation sizes).
class ConfigEntry {
public:
    ConfigEntry();
    virtual ~ConfigEntry() {}
    void SetType(int type) { m_type = type; }

    std::string m_name; // 0x4
    int m_type;         // 0x14: 1 = integer
    int m_assigned;     // 0x18: set after parsing a value
};

// Vector2/3/4 storage, confirmed by FUN_00405f50/00406390/004067e0.
struct ConfigVector2 { ~ConfigVector2() {} float values[2]; };
struct ConfigVector3 { ~ConfigVector3() {} float values[3]; };
// 2026-12-24 (iteration 341): the empty constructor: Stage::Stage 0x40c9b0 builds Stage::splashColor with the array constructor helper.
struct ConfigVector4 { ConfigVector4() {} ~ConfigVector4() {} float values[4]; };

template<class T, int Type> class ConfigValue : public ConfigEntry {
public:
    ConfigValue() { SetType(Type); }
    T m_value; // 0x1c; scalar/vector storage is not initialized by Define.
};

typedef ConfigValue<std::string, 0> ConfigStringEntry;
typedef ConfigValue<int, 1> ConfigIntEntry;
typedef ConfigValue<float, 2> ConfigFloatEntry;
typedef ConfigValue<ConfigVector2, 3> ConfigVector2Entry;
typedef ConfigValue<ConfigVector3, 4> ConfigVector3Entry;
typedef ConfigValue<ConfigVector4, 5> ConfigVector4Entry;

class Config {
public:
    Config();                                                // 0x405580
    ~Config();                                               // 0x4055a0
    void Define(const ConfigKey* keys, int count);           // 0x4076c0
    int Load(const char* filename, bool requireAll, bool verifyChecksum,
             unsigned int expectedChecksum);                // 0x406ce0
    void ParseString(ConfigStringEntry* entry);            // 0x405670
    void ParseInt(ConfigIntEntry* entry);                  // 0x405b70
    void ParseFloat(ConfigFloatEntry* entry);              // 0x405d60
    void ParseVector2(ConfigVector2Entry* entry);          // 0x405f50
    void ParseVector3(ConfigVector3Entry* entry);          // 0x406390
    void ParseVector4(ConfigVector4Entry* entry);          // 0x4067e0
    int Validate();                                        // 0x4079c0
    float GetFloat(const char* key);                        // 0x407f60
    int GetInt(const char* key);                             // 0x407d50
    const char* GetString(const char* key);                  // 0x408170
    const ConfigVector2& GetVector2(const char* key);        // 0x408390
    const ConfigVector3& GetVector3(const char* key);        // 0x4085e0
    const ConfigVector4& GetVector4(const char* key);        // 0x408820
    void Close();                                            // 0x405600
    ConfigEntry* Find(const char* key);                      // 0x407c90

    std::vector<ConfigEntry*> m_entries; // 0x0
    const char* m_filename;              // 0x10: borrowed by Load for errors
};

// Original config data-integrity policy and CRC table (Load, 0x406ce0).
extern unsigned short g_crcTable[256];  // 0x4f2c10

/* language.cpp: languages and the game's text table */
extern char* g_texts[0x1a3]; /* texts of the current language */  // 0x5074e0
extern int g_languageIds[20];      /* language ids (PRIMARYLANGID) */  // 0x507b70
extern std::string g_languageInitials[20]; /* language initials */  // 0x507bc0
extern std::string g_languageNames[20]; /* language names */  // 0x507d00
extern ConfigKey g_languageKeys[];     /* keys of language.ini */  // 0x4f2598
extern int g_textsLoaded;          /* texts loaded */  // 0x507e44
extern char g_textLine[0x400];  /* line buffer for loading texts */  // 0x5070e0
extern char g_statement[];       /* current statement */  // 0x507e84
extern int g_parsePos;          /* parse position */  // 0x508284
extern int g_parseBufferSize;          /* parse buffer size */  // 0x508288
extern char* g_parseBuffer;        /* parse buffer */  // 0x50828c
const char* GetLanguageInitials(int index);
const char* GetText(int index); /* text by index */
int GetLanguage(void);
int IsSeparator(char c);
void SkipComment(void);
int ReadStatement(void);
int ReadWord(char* word);
unsigned short __stdcall SaveFpuControlWord(void);
void LoadLanguageList(void);
extern char g_productKey[20];          /* decoded product key, "XXXX-XXXX-XXXX-XXXX" */  // 0x56ae78
extern unsigned char g_productKeyBlob[20]; /* stored product key blob (4 x {xor byte, 4 data bytes}) */  // 0x56b0d8
extern char g_typedProductKey[];            /* product key typed into the key dialog */  // 0x56b1fc
const char* GetProductKey(void);
int ValidateProductKey(const char* key);     /* validates a product key */
int PromptProductKey(HINSTANCE instance);
void StoreProductKey(int keyAccepted);
BOOL CALLBACK ProductKeyDlgProc(HWND dialog, UINT message, WPARAM wParam, LPARAM lParam);

/* unk_4b7390.cpp */
extern unsigned char g_keyPressed[0x100]; /* key states, indexed by virtual-key code */  // 0x57ba28
extern int g_leftButtonPressed, g_rightButtonPressed;  // 0x57ba20, 0x57ba24
extern int g_keyRepeatEnabled;  // 0x57bc58
void SetKeyRepeatEnabled(int value);

// Frame timer on top of timeGetTime. The first instance raises the multimedia
// timer resolution; the last one restores it.
class Timer {
public:
    Timer();
    ~Timer();
    void Update();
    void Reset();
    static __int64 GetCycles();

    DWORD m_time;     // 0x0: ms since Reset()
    DWORD m_start;    // 0x4: timeGetTime() at Reset()
    DWORD m_delta;    // 0x8: ms between the last two Update() calls
    float m_deltaSec; // 0xc: m_delta in seconds

    static LARGE_INTEGER s_frequency; // 0x57bc70
    static BOOL s_hasPerfCounter;     // 0x57bc78
    static UINT s_period;             // 0x57bc7c
    static int s_refCount;            // 0x57bc80
};

void AnsiToWide(WCHAR* dst, const char* src, int len);
void WideToAnsi(char* dst, const WCHAR* src, int len);
void CopyAnsiToWide(WCHAR* dst, const char* src, int len);
void CopyWideToAnsi(char* dst, const WCHAR* src, int len);
HRESULT SetRegistryString(HKEY key, const char* name, const char* value); /* registry string write */

#endif
