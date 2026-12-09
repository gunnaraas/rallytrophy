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

// FUNCTION: RALLYTROPHY 0x41a890
// Why it matches (2026-12-09): after the SetTriple call every access goes through tris[i] (not t), so t dies and VC6 reuses esi for the n pointer; the SetTriple args read tris[i].v[k]; p1 is declared before p0 (load order); e2 is declared before p1 and the Sub temporaries sit in a {} block (e1 destructor state ends before the normalisation); this puts e2/e1 in the original frame slots.
// History: analysis/history/unk_41a890.md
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
        ((SceneSphere*)t)->SetTriple(&VP(tris[i].v[0]), &VP(tris[i].v[1]), &VP(tris[i].v[2]));
        V3D e2;
        ScenePoint& p1 = VP(t->v[1]);
        ScenePoint& p0 = VP(t->v[0]);
        ScenePoint& p2 = VP(t->v[2]);
        float* n = &tris[i].n.x;
        {
            float* d2 = ((V3D*)&p2)->Sub(&e2.x, &p0.x);
            ScenePoint e1;
            float* d1 = ((V3D*)&p1)->Sub(&e1.x, &p0.x);
            X87Cross(n, d1, d2);
        }
        ColVec& m = tris[i].n;
        m *= DAT_004e1348 / (float)sqrt(m.z * m.z + m.y * m.y + m.x * m.x);
        tris[i].d = PlaneD(VP(tris[i].v[0]), tris[i].n);
        *(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c;
    }
    ClearInts();
}
