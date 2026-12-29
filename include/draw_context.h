// DrawContext (0x194 bytes, vtable 0x4e29ec): per-frame scene draw lists. See analysis/range-4b7a40.md.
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
    void CullViews(class RenderDevice* device, class Camera* view); // 0x4b7c80 (ret 8; never reads the view)
    void DrawViews(class RenderDevice* device, class Camera* view); // 0x4b8160
    void FlushDrawLast(class RenderDevice* device, class Camera* view); // 0x4b82f0 (never reads the view)
    void StampVisible();                                // 0x4b8340
    void ClearViews() { roots.Clear(); }
    Array<SceneNode*> roots;                        // 0x124
    Array<SceneNode*> bakedNodes;                   // 0x138: type-1 nodes with flag 4 (baked: already in world coordinates)
    Array<SceneNode*> otherNodes;                   // 0x14c: every other visible node
    Array<SceneNode*> lights;                       // 0x160: type-2 nodes
    // Destructible members (EH states 5-7 in the constructor): the original destroys those at 0x174, 0x178 and 0x188.
    Color fogColor;                                     // 0x174
    // A Vec3 and a plain int: the race loop copies the three floats from Stage::scene.fog as one Vec3.
    Vec3 fog;                                           // 0x178: start, end, density
    int fogMode;                                        // 0x184: Stage::scene.fogMode when g_detail.fog, else 0
    Vec3 ambient;                                       // 0x188: Stage::scene.ambientColor
};
extern DrawContext* g_drawContext;  // 0x581de4
#endif
