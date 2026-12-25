// DrawContext (0x194 bytes, vtable 0x4e29ec): per-frame scene draw lists. See analysis/range-4b7a40.md.
// 2026-12-24 (iteration 341): the one definition: the class of include/unk_4b7a40.h (with its comments; its DrawArray is the Array of rallytrophy.h), of which include/unk_481390.h
// (class DrawContext, SessionDrawContextView in three files) and include/unk_464ab0.h (MirrorContext) held views. Previous lines: commit 14e29c31.
#ifndef DRAW_CONTEXT_H
#define DRAW_CONTEXT_H
#include "rallytrophy.h"
#include "scene_object.h"
#include "color.h"


class DrawContext : public SceneNode {
public:
    DrawContext();                                      // 0x4b7a40
    virtual ~DrawContext();                             // 0x4b7bd0 (scalar deleting), body 0x4b7bf0
    virtual void UpdateWorldTransforms(class Camera* view);     // 0x4b8310 [0x4]
#if 0 // 2026-12-20 (iteration 283): the device is the RenderDevice (the callers pass DAT_0056b0ac; it only reaches ViewFrustum::Init). Old line (6fad110):
    void CullViews(DrawDevice* device, int unused);     // 0x4b7c80 (ret 8; the callers pass a second pointer it never reads)
#endif
    void CullViews(class RenderDevice* device, class Camera* view); // 0x4b7c80 (ret 8; never reads the view)
    void DrawViews(class RenderDevice* device, class Camera* view); // 0x4b8160
    void FlushDrawLast(class RenderDevice* device, class Camera* view); // 0x4b82f0 (never reads the view)
    void StampVisible();                                // 0x4b8340
    void ClearViews() { roots.Clear(); }
    Array<SceneNode*> roots;                        // 0x124
    Array<SceneNode*> solids;                       // 0x138: flagged-4 (translucent-bounds) nodes
    Array<SceneNode*> normals;                      // 0x14c
    Array<SceneNode*> lights;                       // 0x160: type-2 nodes
    // Three destructible members (EH states 5-7 in the constructor; 0x184 is plain); their roles are unknown.
    // 2026-12-15 (iteration 219): 0x184 is not plain, see below.
    // 2026-12-15 (iteration 219): the original destroys members at 0x174, 0x178 and 0x188 (ehcheck.py), not at 0x174 / 0x180 / 0x188.
    // Slot90 receives &0x174 and the floats at 0x178 / 0x17c / 0x180 plus the dword at 0x184 (a mode flag): a 4-byte member and a
    // 16-byte member. Previous layout: ScenePoint unk174 (0x174), DrawScalar unk180 (0x180), int unk184 (0x184).
    Color fogColor;                                     // 0x174
    // 2026-12-24 (iteration 341): a Vec3 and a plain int (were one 16-byte member, DrawParams): the same unwind states, and the race loop
    // copies the three floats from Stage::scene.fog as one Vec3.
    Vec3 fog;                                           // 0x178: start, end, density
    int fogMode;                                        // 0x184: Stage::scene.fogMode when g_fogEnabled
    Vec3 ambient;                                       // 0x188: Stage::scene.ambientColor
};
extern DrawContext* g_drawContext;  // 0x581de4
#endif
