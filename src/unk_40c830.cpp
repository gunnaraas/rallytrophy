// Stage scene mesh scans and the object grid (0x40eb80-0x4110c0).
#include <windows.h>
#include "unk_40c830.h"

#include "load_progress.h"
#include "scene_object.h"

extern float DAT_004e138c;

// FUNCTION: RALLYTROPHY 0x40eb80
// SYMBOL: ??1StageSceneOut@@QAE@XZ
// Out-of-line copy of the inline StageScene destructor (the unwind thunks of Stage's constructor and destructor call
// it); the ten empty-destructor members reproduce the original unwind state 9 for the member at 0x7c.
class StageSceneOut {
public:
    ~StageSceneOut();
    BYTE pad0[0x28 - 10];
    SceneDt dt0, dt1, dt2, dt3, dt4, dt5, dt6, dt7, dt8, dt9;
    BYTE pad28[0x7c - 0x28];
    SceneObj7c obj7c;
};
StageSceneOut::~StageSceneOut()
{
}


// FUNCTION: RALLYTROPHY 0x410380
// Loads the effects of every mesh holder (vecB, then the type-1 holders of vecA).
// 2026-12-04: was 223 vs 210 bytes (ours cached mesh->first in a strength-reduced pointer). The effect list is now a
// nested SceneVec member (fx), indexed through operator[], which keeps the per-iteration re-read of first; holding
// vecA[i] in a reference keeps the original's dead lea of the element address.
// (Using h for the meshes read too gives 209 bytes / 78 differing: the original re-indexes vecA[i] there.)
// 2026-12-06 (vector sweep): the mesh effect list is a real std::vector<int*> (fx.size()/fx[j], no SceneMesh::Size): exact.
// vecA/vecB as std::vector<SceneHolder*> are exact too, even without `h` (plain vecA[i]->type), but StageScene is a member
// of Stage (0x1a0) and the vector destructors break Stage::~Stage (MATCH -> 532 differing) and Stage::Stage (5252 -> 6076).
void StageScene::ScanEffects()
{
    unsigned int i, j;
    SceneMesh* mesh;
    for (i = 0; i < vecB.Size(); i++) {
        mesh = vecB[i]->meshes.At(0);
        if (mesh) {
            for (j = 0; j < mesh->fx.size(); j++)
                LoadEffect(mesh->fx[j]);
        }
    }
    for (i = 0; i < vecA.Size(); i++) {
        SceneHolder*& h = vecA[i];
        if (h->type == 1) {
            mesh = vecA[i]->meshes.At(0);
            if (mesh) {
                for (j = 0; j < mesh->fx.size(); j++)
                    LoadEffect(mesh->fx[j]);
            }
        }
    }
}

// FUNCTION: RALLYTROPHY 0x410f70
// Appends the handle of every owner (plus the stage's timed lists) to `out`.
// 2026-12-04: was 240 vs 258 bytes (ours hoisted the vector's `first` into a register). Indexing through a reference
// to the member (`first[i]`) keeps the original's per-iteration re-read of `first` and its extra stack temporary.
void StageScene::CollectHandles(SceneStage* s, GrowArray* out)
{
    s->lists.Collect(out);
    SceneHandleOwner**& first = vecH.first;
    for (unsigned int i = 0; i < vecH.Size(); i++) {
        int handle = first[i]->handle;
        if (handle != 0)
            out->Add(handle);
    }
}

// FUNCTION: RALLYTROPHY 0x411080
int StageScene::CellIndex(float* pos)
{
    int x, z;
    CellCoords(pos, &x, &z);
    return (int)(cells + (z * cols + x) * 0xb0);
}

static __forceinline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}


// FUNCTION: RALLYTROPHY 0x4110c0
void StageScene::CellCoords(float* pos, int* x, int* z)
{
    int cx = RoundF((pos[0] - originX) / cellW - DAT_004e138c);
    int cz = RoundF((pos[2] - originZ) / cellH - DAT_004e138c);
    if (cx < 0)
        cx = 0;
    else if (cx >= cols)
        cx = cols - 1;
    if (cz < 0)
        cz = 0;
    else if (cz >= rows)
        cz = rows - 1;
    *x = cx;
    *z = cz;
}

// Compiler-generated $E initialisers and atexit registrations of the loading-bar spans and of 11 unreferenced
// objects with an empty constructor and destructor.
LoadSpan DAT_00508480(0.1f, 0.1f);
LoadSpan DAT_00508478(0.2f, 0.3f);
LoadSpan DAT_00508470(0.5f, 0.3f);
LoadSpan DAT_00508468(0.8f, 0.1f);
LoadSpan DAT_00508460(0.9f, 0.1f);
ScenePoint g_unusedPoint0;
ScenePoint g_unusedPoint1;
ScenePoint g_unusedPoint2;
ScenePoint g_unusedPoint3;
ScenePoint g_unusedPoint4;
ScenePoint g_unusedPoint5;
ScenePoint g_unusedPoint6;
ScenePoint g_unusedPoint7;
ScenePoint g_unusedPoint8;
ScenePoint g_unusedPoint9;
ScenePoint g_unusedPoint10;

// FUNCTION: RALLYTROPHY 0x40c830
// SYMBOL: _$E2
void Anchor40c830();

// FUNCTION: RALLYTROPHY 0x40c850
// SYMBOL: _$E4
void Anchor40c850();

// FUNCTION: RALLYTROPHY 0x40c880
// SYMBOL: _$E7
void Anchor40c880();

// FUNCTION: RALLYTROPHY 0x40c8a0
// SYMBOL: _$E9
void Anchor40c8a0();

// FUNCTION: RALLYTROPHY 0x40c8d0
// SYMBOL: _$E12
void Anchor40c8d0();

// FUNCTION: RALLYTROPHY 0x40c8f0
// SYMBOL: _$E14
void Anchor40c8f0();

// FUNCTION: RALLYTROPHY 0x40c920
// SYMBOL: _$E17
void Anchor40c920();

// FUNCTION: RALLYTROPHY 0x40c940
// SYMBOL: _$E19
void Anchor40c940();

// FUNCTION: RALLYTROPHY 0x40c970
// SYMBOL: _$E22
void Anchor40c970();

// FUNCTION: RALLYTROPHY 0x40c990
// SYMBOL: _$E24
void Anchor40c990();

// FUNCTION: RALLYTROPHY 0x410470
// SYMBOL: _$E27
void Anchor410470();

// FUNCTION: RALLYTROPHY 0x410480
// SYMBOL: _$E29
void Anchor410480();

// FUNCTION: RALLYTROPHY 0x4104b0
// SYMBOL: _$E32
void Anchor4104b0();

// FUNCTION: RALLYTROPHY 0x4104c0
// SYMBOL: _$E34
void Anchor4104c0();

// FUNCTION: RALLYTROPHY 0x4104f0
// SYMBOL: _$E37
void Anchor4104f0();

// FUNCTION: RALLYTROPHY 0x410500
// SYMBOL: _$E39
void Anchor410500();

// FUNCTION: RALLYTROPHY 0x410530
// SYMBOL: _$E42
void Anchor410530();

// FUNCTION: RALLYTROPHY 0x410540
// SYMBOL: _$E44
void Anchor410540();

// FUNCTION: RALLYTROPHY 0x410570
// SYMBOL: _$E47
void Anchor410570();

// FUNCTION: RALLYTROPHY 0x410580
// SYMBOL: _$E49
void Anchor410580();

// FUNCTION: RALLYTROPHY 0x4105b0
// SYMBOL: _$E52
void Anchor4105b0();

// FUNCTION: RALLYTROPHY 0x4105c0
// SYMBOL: _$E54
void Anchor4105c0();

// FUNCTION: RALLYTROPHY 0x4105f0
// SYMBOL: _$E57
void Anchor4105f0();

// FUNCTION: RALLYTROPHY 0x410600
// SYMBOL: _$E59
void Anchor410600();

// FUNCTION: RALLYTROPHY 0x410630
// SYMBOL: _$E62
void Anchor410630();

// FUNCTION: RALLYTROPHY 0x410640
// SYMBOL: _$E64
void Anchor410640();

// FUNCTION: RALLYTROPHY 0x410670
// SYMBOL: _$E67
void Anchor410670();

// FUNCTION: RALLYTROPHY 0x410680
// SYMBOL: _$E69
void Anchor410680();

// FUNCTION: RALLYTROPHY 0x4106b0
// SYMBOL: _$E72
void Anchor4106b0();

// FUNCTION: RALLYTROPHY 0x4106c0
// SYMBOL: _$E74
void Anchor4106c0();

// FUNCTION: RALLYTROPHY 0x4106f0
// SYMBOL: _$E77
void Anchor4106f0();

// FUNCTION: RALLYTROPHY 0x410700
// SYMBOL: _$E79
void Anchor410700();
