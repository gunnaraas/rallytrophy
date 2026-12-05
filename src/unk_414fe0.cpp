// Stage helpers 0x414fe0-0x416220.
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include "unk_414fe0.h"

inline int FloatToInt(float f)
{
    int i;
    __asm {
        fld f
        fistp i
    }
    return i;
}

#define AT(T, off) (*(T*)((BYTE*)this + (off)))

// VC6 basic_string::_Refcnt, _Grow (n, no trim) and _Freeze, with max_size/_Copy/_Eos/_Tidy left out of line.
static __forceinline unsigned char& Refcnt(const char* p) { return ((unsigned char*)p)[-1]; }

static __forceinline bool Grow(PlaceStr* s, unsigned int n)
{
    if (s->MaxSize() < n)
        PlaceStr::Xlen();
    if (s->ptr != 0 && Refcnt(s->ptr) != 0 && Refcnt(s->ptr) != 255) {
        if (n == 0) {
            --Refcnt(s->ptr), s->Tidy(0);
            return false;
        }
        s->Copy(n);
        return true;
    }
    if (n == 0) {
        if (s->ptr != 0)
            s->Eos(0);
        return false;
    }
    if (s->res < n)
        s->Copy(n);
    return true;
}

static __forceinline void Freeze(PlaceStr* s)
{
    if (s->ptr != 0 && Refcnt(s->ptr) != 0 && Refcnt(s->ptr) != 255)
        Grow(s, s->len);
    if (s->ptr != 0)
        Refcnt(s->ptr) = 255;
}

__forceinline const char* PlaceStr::Chars6()
{
    if (len < 6 || ptr == 0)
        return "";
    Freeze(this);
    return ptr + 6;
}

// FUNCTION: RALLYTROPHY 0x414fe0
// Was: NONMATCHING: built 204 vs original 205 bytes: in the inlined Chars6 the original keeps the buffer pointer in eax and the character in cl
// (cmp cl,0xff = 3 bytes); we get ecx/al. Tried ~15 forms (p vs ptr locals, c scope/type, branch order).
// 2026-12-03: also tried unsigned c, p/q pointer locals, c in first test, split c reads, swapped Copy/Tidy branches, register c: no change.
// 2026-12-03 (rung 2): ~45 more variants (RC refcount macro/unsigned char, Shared() helper, c scope/init/int, ptr locals, MaxSize forms, branch order): all 204 bytes; only n!=0-first else-if reaches 205 but changes layout (worse).
// 2026-12-03: real std::string (name[6], at(6), c_str, begin) inlines _Tidy/_Copy: 148-165 bytes, no use. Faithful VC6 _Grow(n,trim)/_Freeze inline members: 204 again (identical code).
// 2026-12-05 (rung 10): exact. Twins (0x4af270 real std::string, 0x402650, 0x4130ff) show the eax/cl shape; Chars6 written as
// VC6 operator[] (len < 6 || ptr == 0), _Freeze and _Grow(len) with an unsigned char& Refcnt helper instead of a cached char.
// Stores the placement's position (f[5..7]) into the checkpoint slot numbered by the 7th character of its 7-character
// name ('0'-based digit; slot 0 for other names).
void StageSounds::FUN_00414fe0(PlaceObj* o)
{
    int n = 0;
    if (o->name.len == 7)
        n = *o->name.Chars6() - '0';
    Vector3* slot = &slots[n];
    slot->x = o->f[5];
    slot->y = o->f[6];
    slot->z = o->f[7];
}

// point * rotation rows (stride 16) + trans into result, a hand-written x87 block in the original
inline void PlaceTransform(const float* point, const float* matrix, float* result, const float* trans)
{
    __asm mov ecx, point
    __asm mov edx, matrix
    __asm mov eax, result
    __asm mov ebx, trans
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+16]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+20]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+24]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+32]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+36]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+40]
    __asm fxch st(2)
    __asm faddp st(5), st
    __asm faddp st(3), st
    __asm faddp st(1), st
    __asm fxch st(2)
    __asm fadd dword ptr [ebx]
    __asm fxch st(1)
    __asm fadd dword ptr [ebx+4]
    __asm fxch st(2)
    __asm fadd dword ptr [ebx+8]
    __asm fxch st(1)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+8]
    __asm fstp dword ptr [eax+4]
}

inline void PlaceCross(const float* ca, const float* cb, float* cresult)
{
    __asm mov ecx, ca
    __asm mov edx, cb
    __asm mov eax, cresult
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx+8]
    __asm fmul dword ptr [edx+4]
    __asm fld dword ptr [ecx]
    __asm fmul dword ptr [edx+8]
    __asm fld dword ptr [ecx+4]
    __asm fmul dword ptr [edx]
    __asm fxch st(2)
    __asm fsubp st(5), st
    __asm fsubp st(3), st
    __asm fsubp st(1), st
    __asm fxch st(2)
    __asm fstp dword ptr [eax]
    __asm fstp dword ptr [eax+4]
    __asm fstp dword ptr [eax+8]
}

struct PlaceVec {
    float x, y, z;
    void operator-=(const PlaceVec& v)
    {
        x -= v.x;
        y -= v.y;
        z -= v.z;
    }
    void operator*=(float k)
    {
        x = k * x;
        y = k * y;
        z = k * z;
    }
    float Length() const
    {
        float c = z, b = y, a = x;
        return (float)sqrt(a * a + b * b + c * c);
    }
};

// One 0x48-byte placed record: a segment from start to end, its frame and radius.
struct PlaceRec {
    PlaceVec start;                    // 0x00
    PlaceVec end;                      // 0x0c
    PlaceVec pos;                      // 0x18
    PlaceVec side;                     // 0x24
    PlaceVec dir;                      // 0x30
    float length;                      // 0x3c
    float radius, radius2;             // 0x40, 0x44
};

__forceinline const char* CS(PlaceStr* s) { return s->ptr ? s->ptr : ""; }

// FUNCTION: RALLYTROPHY 0x4150b0
// 2026-11-18: MATCH. pd declared after the scale (store lands one gap early), then `double inv = 1.0f / len; rec->dir *= (float)inv;` moves it one gap later = original.
// 2026-11-17 (Claude): dst before ext.x (all 120 orders of the five setup statements tried) and pd declared before the scale: 1 insn left - the pd slot store is hoisted into the dir -= start block (orig: after fmul [eax+4]). pd via a ScaleRet helper, SetP helper, decl/assign splits, inv local: no better.
// Tried 2026-10-31: CS() forceinline helper (reloads the name pointer), no pos local, ext.z before ext.y, n+1 temp: 72 -> 31 insns.
// Tried 2026-10-31 re-pass: ~30 variants (ext init order, brace init, pos/dir copy forms, Length as named double/temps, n+1 forms, inline-order); only pos copy via PlaceVec* p/q helped, 31 -> 29. Remaining: inlined-asm arg slot order, dir copy via mov ecx,eax, ext.y/z kept on FPU across Length.
// 2026-11-15 r17: dir copy via PlaceVec* d/s with x,y,z stores (not struct assign) 29 -> 24 insns; Length/ext-init/up-init/n+1 variants no gain.
// 2026-11-17: size now exact (697), 24 -> 5 hunks: ext.y/z as doubles + (y*y+z*z) grouping reproduces the FPU-resident Length; PlaceCross/PlaceTransform
// args via pointer locals. Round 2: pointer locals declared in order m,t,e,d for each PlaceTransform, pd/pu after up init: 5 -> 2 hunks.
// Left: first call stores [ebp-0x24]=ecx before [ebp-0x8]=edi (orig after); scale fstp/arg-slot scheduling. Scale forms/ext.x moves no gain.
void StageSounds::FUN_004150b0(PlaceObj* o)
{
    if (strlen(CS(&o->name)) < 8)
        return;
    const char* t = CS(&o->name);
    int n = t[6] * 10 + t[7] - 0x210;
    PlaceRec* rec = (PlaceRec*)&placed[n * 0x12];
        PlaceVec ext;
    ext.z = 0.0f;
    ext.y = 0.0f;
    float* dst = &rec->start.x;
    ext.x = o->f[40];
    float* pt1 = &o->f[5];
    float* pm1 = &o->f[8];
    float* pe1 = &ext.x;
    PlaceTransform(pe1, pm1, dst, pt1);
    rec->start.y = o->f[6];
    ext.x = o->f[43];
    float* pm = &o->f[8];
    float* pt = &o->f[5];
    float* pe = &ext.x;
    float* pd2 = &rec->end.x;
    PlaceTransform(pe, pm, pd2, pt);
    rec->end.y = o->f[6];
    { PlaceVec* p=(PlaceVec*)&o->f[5]; PlaceVec* q=&rec->pos; q->x=p->x; q->y=p->y; q->z=p->z; }
    { PlaceVec* d=&rec->dir; PlaceVec* s=&rec->end; d->x=s->x; d->y=s->y; d->z=s->z; }
    rec->dir -= rec->start;
    float len = rec->dir.Length();
    rec->length = len;
    double inv = 1.0f / len;
    rec->dir *= (float)inv;
    PlaceVec up;
    float* pd = &rec->dir.x;
    float* pu = &up.x;
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    PlaceCross(pd, pu, &rec->side.x);
    double bb = ext.y, c = ext.z;
    float rad = (float)sqrt(ext.x * ext.x + (bb * bb + c * c)) * 1.1f;
    rec->radius = rad;
    rec->radius2 = rad * rad;
    int m = n + 1;
    if (m > AT(int, 0x130c))
        AT(int, 0x130c) = m;
}

// FUNCTION: RALLYTROPHY 0x416000
SoundHolder416000::SoundHolder416000()
{
}

extern int DAT_0050143c;

// FUNCTION: RALLYTROPHY 0x416010
void StageSounds::FUN_00416010()
{
    int* p;
    int n;
    int c;
    if (AT(int*, 0x15f8) != 0)
        DAT_0056b0b0->Play((SoundSource*)AT(int*, 0x15f8));
    c = AT(int, 0x24d0);
    if (0 < c) {
        p = AT(int*, 0x24d4);
        n = c;
        do {
            ((SoundSource*)p)->Play();
            p = p + 0x1c;
            n = n - 1;
        } while (n != 0);
    }
}

// FUNCTION: RALLYTROPHY 0x416050
void StageSounds::FUN_00416050()
{
    if (AT(int, 0x15f8) != 0)
        DAT_0056b0b0->Stop((SoundSource*)AT(int, 0x15f8));
    int n1 = AT(int, 0x1600);
    if (0 < n1) {
        int p = AT(int, 0x15fc);
        int i = n1;
        do {
            DAT_0056b0b0->Stop((SoundSource*)p);
            p += 0x88;
            i--;
        } while (i != 0);
    }
    int n2 = AT(int, 0x24d0);
    if (0 < n2) {
        int q = AT(int, 0x24d4);
        int j = n2;
        do {
            ((SoundSource*)q)->Stop();
            q += 0x70;
            j--;
        } while (j != 0);
    }
}

// FUNCTION: RALLYTROPHY 0x4160c0
void StageSounds::FUN_004160c0(int dt)
{
    int i = 0;
    int off = 0;
    if (0 < AT(int, 0x1600)) {
        do {
            AmbientSound* a = (AmbientSound*)(AT(BYTE*, 0x15fc) + off);
            a->timer = a->timer - dt;
            if (a->timer < 0) {
                int t = FloatToInt((((float)(rand() & 0x7fff) * 3.0518509e-05f) * (a->maxTime - a->minTime) + a->minTime) * 1000.0f);
                a->timer += t;
                a->SetVolume(DAT_0050143c * FloatToInt(((float)(rand() & 0x7fff) * 3.0518509e-05f) * (a->maxVol - a->minVol) + a->minVol) / 100);
                DAT_0056b0b0->Play(a);
            }
            i++;
            off += 0x88;
        } while (i < AT(int, 0x1600));
    }
}

// FUNCTION: RALLYTROPHY 0x4161c0
BYTE* StageSounds::FUN_004161c0(int i)
{
    BYTE* r = 0;
    if (i >= 0 && i < 0x10) r = (BYTE*)this + i * 0x2c + 0x1608;
    return r;
}

// FUNCTION: RALLYTROPHY 0x4161e0
BYTE* StageSounds::FUN_004161e0(int i)
{
    BYTE* r = 0;
    if (i >= 0 && i < 0x10) r = (BYTE*)this + i * 0x2c + 0x18c8;
    return r;
}

// FUNCTION: RALLYTROPHY 0x416200
BYTE* StageSounds::FUN_00416200(int i)
{
    BYTE* r = 0;
    if (i >= 0 && i < 0x10) r = (BYTE*)this + i * 0x2c + 0x1b88;
    return r;
}

// FUNCTION: RALLYTROPHY 0x416220
BYTE* StageSounds::FUN_00416220(int i)
{
    BYTE* r = 0;
    if (i >= 0 && i < 0x10) r = (BYTE*)this + i * 0x2c + 0x1e48;
    return r;
}
