// 2026-12-14 (iteration 173): this file is now the TU of 0x4b2530/0x4b26f0 only (segment 0x4af221..0x4b2820, pair 0x4b2800; 0x4b26f0 is a std::string::insert COMDAT
// instance). The geometry code 0x4b5920..0x4b6800 (pair 0x4b69c0) is unk_4b5920.cpp and the message pump 0x4b69f0 (pair 0x4b6a90) unk_4b69f0.cpp.
#include "unk_4b2530.h"
#include <math.h>
#include <string.h>
#include "unk_468c40.h"
#include "unk_41c390.h"
#include "unk_40c280.h"

void __cdecl StageConstruct(int* p, const int& v); // 0x403140

struct ObjVec : StageIntVec { unsigned int SizeCall(); }; // 0x414460 out of line

static __forceinline void ObjInsert(ObjVec* v, int* P, unsigned int M, const int& X)
{
    if ((unsigned int)(v->end - v->last) < M) {
        unsigned int n = v->Size() + (M < v->Size() ? v->Size() : M);
        int* s = v->allocator.allocate(n, (void*)0);
        int* q = s;
        for (int* f = v->first; f != P; ++f, ++q)
            StageConstruct(q, *f);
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

// FUNCTION: RALLYTROPHY 0x4b2530
void ModelFile::Attach(void* obj, int parent)
{
    // 2026-12-15 (iteration 237): SceneNode::AttachTo 0x4b2b30 (was `((ModelPart*)obj)->SetParent(objects[parent-1])`, the retired ModelPart method)
    if (parent) ((SceneNode*)obj)->AttachTo((SceneNode*)objects[parent-1]);
    else {
        MeshVec* roots=(MeshVec*)&parts;
        roots->Ins(roots->end(),1,(EntryMesh* const&)obj);
    }
    ObjVec* objs=(ObjVec*)&objects;
    ObjInsert(objs,objs->last,1,(int&)obj);
}

// FUNCTION: RALLYTROPHY 0x4b26f0
// SYMBOL: ?insert@?$basic_string@DU?$char_traits@D@std@@V?$allocator@D@2@@std@@QAEAAV12@IABV12@II@Z
typedef void Generated_4b26f0();
typedef std::string& (std::string::*StringInsertSub)(unsigned int, const std::string&, unsigned int, unsigned int);
StringInsertSub g_stringInsertSub_4b26f0 = &std::string::insert; // the address-of forces the out-of-line instance
