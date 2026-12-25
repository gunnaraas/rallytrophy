/* Car damage helpers (0x459890-0x45ad0f). Map: analysis/range-459890.md section 1.
 * Include after race.h and rallytrophy.h. The Car members of this module read their fields through
 * CarDamageView, a raw view of the Car (offsets from CarObject in car.h). */
// Formerly include/unk_459890.h.
#ifndef CAR_DAMAGE_H
#define CAR_DAMAGE_H

struct DmgVec3 {
    // Inline component-wise assignment (AddContact 0x459890: a plain struct copy gives lea-based block moves, as in 1.00).
    void operator=(const Vec3& o) { x = o.x; y = o.y; z = o.z; }
    float x, y, z;
};
// One contact record at Car+0x1c914 (0x28 bytes).
struct DmgContact {
    float strength;                    // 0x00
    DmgVec3 a;                         // 0x04
    DmgVec3 b;                         // 0x10
    BYTE unk1c[0x28 - 0x1c];           // 0x1c: written by the contact flush 0x459910
};

// 2026-12-15 (iteration 217): CarBody is a ModelObject and Car::RebuildLights reads Car members (Car::body, LightRec, glow; SceneNode::AttachTo): the body,
// mesh, sprite and light views below are unused. Old text:
#if 0
// A mesh handle of a scene object's mesh list (0x4a6800 returns the mesh at an index).
class DmgMesh {
public:
    void Repair();                     // 0x4b9530
    int Find(void* name);              // 0x4b9790
};
class DmgMeshList {
public:
    DmgMesh* At(int index);            // 0x4a6800
};
struct DmgBody {
    BYTE unk0[0x124];
    DmgMeshList meshes;                // 0x124
};
// A light or glow sprite attached to the body.
class DmgSprite {
public:
    void SetParent(void* parent);      // 0x4b2b30
    BYTE unk0[0x14];
    BYTE name[1];                      // 0x14
};
#endif
// One lamp record (Car+0x1bcf0, stride 0x10).
// 2026-12-24 (iteration 343): DmgLamp is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.
// 2026-12-15 (iteration 213): the Car's LightRec (unk_45e480.h) has the types: `float* mesh` at +0x08 (this view: int; MeshModel::Find 0x4b9790
// returns float*), `Texture** target` at +0x0c, `Texture* off` at +0x10, `Texture* on` at +0x18; `marker` (+0x1bd30) is the "windows"
// MaterialSprite (state = Sprite::unk38). RepairBody uses the members; the sprite calls (SetParent/Show = SceneNode::AttachTo/Detach) keep this view.
// 2026-12-15 (iteration 215): CarLight is a SceneNode now, but RebuildLights only calls SetParent (AttachTo 0x4b2b30) and passes Car::body, a
// CarBody (ModelBase, not a SceneNode): AttachTo(SceneNode*) would need a cast, so DmgLight / DmgSprite stay.
// 2026-12-15 (iteration 217): CarBody : ModelObject (a SceneNode): RebuildLights calls SceneNode::AttachTo(body) on the Car's LightRec lights and
// glow objects; DmgLight / DmgSprite are retired (old text in `#if 0`).
#if 0 // 2026-12-15 (iteration 217): Car::LightRec
// One light record (Car+0x1bd40..., stride 0x1c).
struct DmgLight {
    DmgSprite* sprite;                 // 0x00
    BYTE dead;                         // 0x04
    int mesh;                          // 0x08
    int* target;                       // 0x0c
    int value;                         // 0x10
    BYTE unk14[0x1c - 0x14];
};
#endif
// 2026-12-24 (iteration 343): DmgWheel is retired (nothing uses it; it was a partial copy of the Wheel). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): DmgSpring is retired (nothing uses it; it was a partial copy of the car's suspension record). Previous lines: commit 8124cf5a.
// 2026-12-24 (iteration 343): DmgMarker is retired (nothing uses it; it was a partial copy of the marker material (Sprite)). Previous lines: commit 8124cf5a.

// 2026-12-24 (iteration 343): CarDamageView is retired (nothing uses it; it was a partial copy of the Car). Previous lines: commit 8124cf5a.

#endif
