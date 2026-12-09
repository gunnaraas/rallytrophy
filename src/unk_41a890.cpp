// Collision model built from an axis-aligned box (0x41a890).
#include <string>
#include "unk_41a890.h"
#include <math.h>
#include "x87_cross.h"
#include "unk_414330.h"

extern float DAT_004e1348, DAT_004e138c;
struct P3 { float x, y, z; P3() {} ~P3() {} P3 operator-(const P3& o) const; }; // operator- is 0x414330
// Triangle layout inside ColModel::tris: vertex pointers at 0x28, edge-int pointers at 0x34.
struct CT { char p0[0x28]; TVert* v[3]; int* e[3]; };
// Local element types with user ctor+dtor so new[] goes through the EH vector-ctor helper (0x4c11f4).
struct LV { int pad; float x, y, z; LV() {} ~LV() {} };
struct LT { char pad[0x40]; LT() {} ~LT() {} };
struct LL { float x, y, z; LL() {} ~LL() {} };
#define VP(v) (*(ScenePoint*)&(v)->x)
#define T(k) (((CT*)tris)[k])
struct V3D { float x, y, z; float* Sub(float* out, const float* o) const; }; // 0x414330

static __forceinline float PlaneD(const ScenePoint& a, const ColVec& n) { return a.z * n.z + a.y * n.y + a.x * n.x; }

// NONMATCHING: RALLYTROPHY 0x41a890
// reason: original uses an ebp frame (cause unknown; ours is esp-based) and reuses arg slots as temps; logic complete, tri loop/EH states approximated
// Tried 2026-10-31: locals V/W + chained float stores (429->226 insns), volatile pad24/ints/zero, z-pointer/ptr-increment copy loops, loop counters in dead mesh/b slots; still differs: original keeps 0 in edi (cmp eax,edi, immediate 1s) while ours puts 1 in a register, and the tri loop temps/regs swap.
// Tried 2026-11-01: 25 variants of the entry (zero as register var feeding root/b==/cnt, volatile or plain pad24, plain 1-store placement, bb=b first); all stay at 227-231 insns differ: original keeps 0 in edi (no stack zero slot, W null path needs no xor, 1s stay immediates) while ours CSEs 1 into edi and zero into ebx, which cascades through the whole function.
// Pass 2026-11-13: S414Vec3::Sub calls (as original) instead of P3 operator-, t->v[0]->z/y/x * t->nz/ny/nx plane dot, no zero local, plain ints store: 226 -> 213 insns differ, size +16 -> +1; entry still keeps 1 (not 0) in edi, tri loop temps/regs differ.
// Pass 2026-11-17 (91 insn diff kept): copy-loop member order x,y,z/F3 12-byte/ptr forms, SetTriple arg locals, dot via tb+off/t2/pp pointer: all >= 91. Loop ptr = 2nd accessed member (+0xc needs z 2nd, original loads ascending): unresolved; dot via tb+off swaps esi/edi (off count).
// Pass 2026-11-15 (r16): Sub via float*-returning V3D (as original), wverts member instead of W local (frees edi for zero: 208 -> 62 insns), x,z,y copy order, m=p[2];m+=p[5], b=0 inside the if: 213 -> 46 insns differ, size +1 -> -20; open: original's state-8 dtor object on the first Sub out buffer (any dtor local here explodes allocation), copy-loop pointer/order, SetTriple arg load order.
// Rung 10 2026-12-06: typed tri loop (ColTri* t = &tris[i], ScenePoint e1/e2 temporaries, ColVec scale, X87Cross, centers[i] copy) replaces the byte-offset loop: 337 -> 327 differing bytes, size 2278 -> 2305 (orig 2298); x,y,z copy order in the wverts loops is far worse (883); original has the tri loop offset in edi (xor edi,edi; [edi+ecx*1+N]) and no lea/mov address temps for e1/e2 before the loop.
// Rung 3 2026-12-08: wverts copy as a ScenePoint struct copy (x,y,z ascending, fixes both loop hunks), V3D::Sub returning float* fed to X87Cross (no e1/e2 address temps), POD e2 + ScenePoint e1 declared before the second Sub (EH state 8 placement), PlaneD helper for the plane dot, centers copy via t->c: 327 -> 239 differing bytes, size 2305 -> 2298 (exact size). The ebp frame comes from the X87Cross inline asm (already present). Open: t in esi/offset in edi (ours swapped), SetTriple arg load order (original loads v2,v1,v0 after lea), dot [eax+0xc] before add eax,4. Tried without gain: e1/e2 names/declaration order, p2,p1,p0 locals, tris[i] vs t-> mixes in the dot/scale, hoisted t, id store order.
ColModel::ColModel(void* mesh, int a, int b)
{
    float* p = (float*)mesh;
    root = 0;
    pad24 = 1;
    if (b == 0) {
        nVerts = 8;
        nTris = 12;
        nInts = 18;
        ColVert* V = (ColVert*)new LV[8]; verts = V;
        wverts = (ColVert*)new LV[8];
        ColTri* TT = (ColTri*)new LT[12]; tris = TT;
        centers = (ColLocal*)new LL[12];
        float* vf = (float*)V;
        vf[1] = vf[0xd] = vf[0x11] = vf[0x1d] = p[0];
        vf[5] = vf[9] = vf[0x15] = vf[0x19] = p[3];
        vf[2] = vf[6] = vf[0x12] = vf[0x16] = p[4];
        vf[10] = vf[0xe] = vf[0x1a] = vf[0x1e] = p[1];
        vf[3] = vf[7] = vf[0xb] = vf[0xf] = p[5];
        vf[0x13] = vf[0x17] = vf[0x1b] = vf[0x1f] = p[2];
        for (int i = 0; i < 8; i++) {
            VP(&wverts[i]) = VP(&V[i]);
        }
        int* ip = new int[18]; ints = ip;
        ColVert* wv = wverts;
    T(0).v[0] = (TVert*)(wv + 0);
    T(0).v[1] = (TVert*)(wv + 3);
    T(0).v[2] = (TVert*)(wv + 2);
    T(0).e[0] = ip + 0;
    T(0).e[1] = ip + 4;
    T(0).e[2] = ip + 12;
    T(1).v[0] = (TVert*)(wv + 0);
    T(1).v[1] = (TVert*)(wv + 2);
    T(1).v[2] = (TVert*)(wv + 1);
    T(1).e[0] = ip + 12;
    T(1).e[1] = ip + 1;
    T(1).e[2] = ip + 4;
    T(2).v[0] = (TVert*)(wv + 4);
    T(2).v[1] = (TVert*)(wv + 5);
    T(2).v[2] = (TVert*)(wv + 6);
    T(2).e[0] = ip + 6;
    T(2).e[1] = ip + 2;
    T(2).e[2] = ip + 13;
    T(3).v[0] = (TVert*)(wv + 4);
    T(3).v[1] = (TVert*)(wv + 6);
    T(3).v[2] = (TVert*)(wv + 7);
    T(3).e[0] = ip + 13;
    T(3).e[1] = ip + 7;
    T(3).e[2] = ip + 3;
    T(4).v[0] = (TVert*)(wv + 0);
    T(4).v[1] = (TVert*)(wv + 1);
    T(4).v[2] = (TVert*)(wv + 5);
    T(4).e[0] = ip + 4;
    T(4).e[1] = ip + 9;
    T(4).e[2] = ip + 14;
    T(5).v[0] = (TVert*)(wv + 0);
    T(5).v[1] = (TVert*)(wv + 5);
    T(5).v[2] = (TVert*)(wv + 4);
    T(5).e[0] = ip + 14;
    T(5).e[1] = ip + 6;
    T(5).e[2] = ip + 8;
    T(6).v[0] = (TVert*)(wv + 7);
    T(6).v[1] = (TVert*)(wv + 6);
    T(6).v[2] = (TVert*)(wv + 2);
    T(6).e[0] = ip + 7;
    T(6).e[1] = ip + 11;
    T(6).e[2] = ip + 15;
    T(7).v[0] = (TVert*)(wv + 7);
    T(7).v[1] = (TVert*)(wv + 2);
    T(7).v[2] = (TVert*)(wv + 3);
    T(7).e[0] = ip + 15;
    T(7).e[1] = ip + 5;
    T(7).e[2] = ip + 10;
    T(8).v[0] = (TVert*)(wv + 5);
    T(8).v[1] = (TVert*)(wv + 1);
    T(8).v[2] = (TVert*)(wv + 2);
    T(8).e[0] = ip + 9;
    T(8).e[1] = ip + 1;
    T(8).e[2] = ip + 16;
    T(9).v[0] = (TVert*)(wv + 5);
    T(9).v[1] = (TVert*)(wv + 2);
    T(9).v[2] = (TVert*)(wv + 6);
    T(9).e[0] = ip + 16;
    T(9).e[1] = ip + 11;
    T(9).e[2] = ip + 2;
    T(10).v[0] = (TVert*)(wv + 0);
    T(10).v[1] = (TVert*)(wv + 4);
    T(10).v[2] = (TVert*)(wv + 7);
    T(10).e[0] = ip + 8;
    T(10).e[1] = ip + 3;
    T(10).e[2] = ip + 17;
    T(11).v[0] = (TVert*)(wv + 0);
    T(11).v[1] = (TVert*)(wv + 7);
    T(11).v[2] = (TVert*)(wv + 3);
    T(11).e[0] = ip + 17;
    T(11).e[1] = ip + 10;
    T(11).e[2] = ip + 0;
    }
    else {
        nVerts = 6;
        nTris = 8;
        nInts = 12;
        ColVert* V = (ColVert*)new LV[6]; verts = V;
        wverts = (ColVert*)new LV[6];
        ColTri* TT = (ColTri*)new LT[8]; tris = TT;
        centers = (ColLocal*)new LL[8];
        float* vf = (float*)V;
        vf[1] = vf[9] = vf[0x11] = p[0];
        vf[5] = vf[0xd] = vf[0x15] = p[3];
        vf[2] = vf[6] = p[4];
        vf[10] = vf[0xe] = vf[0x12] = vf[0x16] = p[1];
        vf[0xb] = vf[0xf] = p[5];
        vf[0x13] = vf[0x17] = p[2];
        float m = p[2]; m += p[5]; m *= DAT_004e138c;
        vf[7] = m;
        vf[3] = m;
        for (int i = 0; i < 6; i++) {
            VP(&wverts[i]) = VP(&V[i]);
        }
        int* ip = new int[12]; ints = ip;
        ColVert* wv = wverts;
    T(0).v[0] = (TVert*)(wv + 0);
    T(0).v[1] = (TVert*)(wv + 1);
    T(0).v[2] = (TVert*)(wv + 5);
    T(0).e[0] = ip + 0;
    T(0).e[1] = ip + 1;
    T(0).e[2] = ip + 9;
    T(1).v[0] = (TVert*)(wv + 0);
    T(1).v[1] = (TVert*)(wv + 5);
    T(1).v[2] = (TVert*)(wv + 4);
    T(1).e[0] = ip + 9;
    T(1).e[1] = ip + 2;
    T(1).e[2] = ip + 3;
    T(2).v[0] = (TVert*)(wv + 1);
    T(2).v[1] = (TVert*)(wv + 0);
    T(2).v[2] = (TVert*)(wv + 2);
    T(2).e[0] = ip + 0;
    T(2).e[1] = ip + 4;
    T(2).e[2] = ip + 10;
    T(3).v[0] = (TVert*)(wv + 1);
    T(3).v[1] = (TVert*)(wv + 2);
    T(3).v[2] = (TVert*)(wv + 3);
    T(3).e[0] = ip + 10;
    T(3).e[1] = ip + 5;
    T(3).e[2] = ip + 6;
    T(4).v[0] = (TVert*)(wv + 3);
    T(4).v[1] = (TVert*)(wv + 2);
    T(4).v[2] = (TVert*)(wv + 4);
    T(4).e[0] = ip + 5;
    T(4).e[1] = ip + 7;
    T(4).e[2] = ip + 11;
    T(5).v[0] = (TVert*)(wv + 3);
    T(5).v[1] = (TVert*)(wv + 4);
    T(5).v[2] = (TVert*)(wv + 5);
    T(5).e[0] = ip + 11;
    T(5).e[1] = ip + 2;
    T(5).e[2] = ip + 8;
    T(6).v[0] = (TVert*)(wv + 1);
    T(6).v[1] = (TVert*)(wv + 3);
    T(6).v[2] = (TVert*)(wv + 5);
    T(6).e[0] = ip + 6;
    T(6).e[1] = ip + 8;
    T(6).e[2] = ip + 1;
    T(7).v[0] = (TVert*)(wv + 0);
    T(7).v[1] = (TVert*)(wv + 4);
    T(7).v[2] = (TVert*)(wv + 2);
    T(7).e[0] = ip + 3;
    T(7).e[1] = ip + 7;
    T(7).e[2] = ip + 4;
    }
    for (int i = 0; i < nTris; i++) {
        ColTri* t = &tris[i];
        t->id = 0;
        ((SceneSphere*)t)->SetTriple(&VP(t->v[0]), &VP(t->v[1]), &VP(t->v[2]));
        float* n = &t->n.x;
        ScenePoint& p0 = VP(t->v[0]);
        ScenePoint& p1 = VP(t->v[1]);
        ScenePoint& p2 = VP(t->v[2]);
        V3D e2;
        float* d2 = ((V3D*)&p2)->Sub(&e2.x, &p0.x);
        ScenePoint e1;
        float* d1 = ((V3D*)&p1)->Sub(&e1.x, &p0.x);
        X87Cross(n, d1, d2);
        ColVec& m = tris[i].n;
        m *= DAT_004e1348 / (float)sqrt(m.z * m.z + m.y * m.y + m.x * m.x);
        tris[i].d = PlaneD(VP(t->v[0]), t->n);
        *(ScenePoint*)&centers[i] = *(ScenePoint*)t->c;
    }
    ClearInts();
}
