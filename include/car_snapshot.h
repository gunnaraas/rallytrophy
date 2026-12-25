/* CarSnapshot (0x46bb90-0x46c28f): the 0x8c-byte car state saved/restored by Car::SaveSnapshot /
 * Car::RestoreSnapshot (3 slots at Car+0x1c75c). Map: analysis/range-46a8a0.md section 3.
 * Include after rallytrophy.h and race.h.
 */
// Formerly include/unk_46bb90.h.
#ifndef CAR_SNAPSHOT_H
#define CAR_SNAPSHOT_H
#include "mesh_list.h"

// 2026-12-15 (iteration 217): SaveSnapshot / RestoreSnapshot read the Car's LightRec lights and glow objects (SceneNode::Detach / AttachTo(body), CarBody is
// a ModelObject): SnapEffect and SnapLight are unused. Old text:
#if 0
// The effect helpers the snapshot calls on the light sprites (original: 0x4b2b90 / 0x4b2b30).
class SnapEffect {
public:
    void Show();                       // 0x4b2b90
    void SetParent(void* parent);      // 0x4b2b30
};

#endif
// 2026-12-15 (iteration 237): SnapMesh is MeshModel (include/unk_4b8b10.h: Save 0x4b99c0, Load 0x4b9a60) reached as the MeshNode that
// MeshList::At 0x4a6800 returns, and SnapMeshList is MeshList (include/mesh_list.h). Old text:
#if 0
// A mesh container's mesh (0x4a6800 returns the one at an index; Save/Restore move its deformation data).
class SnapMesh {
public:
    void Save(void** buffer, int* size);          // 0x4b99c0
    void Restore(void* buffer, int size);         // 0x4b9a60
};
class SnapMeshList {
public:
    SnapMesh* At(int index);           // 0x4a6800
};
#endif
struct CarSnapshot {
    CarSnapshot();                     // 0x46bb90
    ~CarSnapshot();                    // 0x46bbb0
    void Clear();                      // 0x46bbc0
    BYTE setup[5];                     // 0x00: the five CarSetup values (default 2)
    BYTE unk5[3];
    float damage[3];                   // 0x08: Car+0x1c74c..
    float wheelDamage[4];              // 0x14: Car+0x1c73c..
    float steerDamage[4];              // 0x24: Wheel::steer
    float brakeDamage[4];              // 0x34: Wheel::brakeDamage
    float gearboxDamage;               // 0x44: Car+0x1c758
    BYTE unk48[0x64 - 0x48];
    BYTE windowBroken[4];              // 0x64: CarWindow::broken of the front, back, left and right window
    BYTE trunkLoose;                   // 0x68
    BYTE hoodLoose;                    // 0x69
    BYTE frontLeftBroken[3];           // 0x6a
    BYTE frontRightBroken[3];          // 0x6d
    BYTE brakeBroken[2];               // 0x70
    BYTE reverseBroken[2];             // 0x72
    // 2026-12-24 (iteration 342): was size; the numbers count floats, not bytes.
    int floatCount[3];                 // 0x74: number of floats in each of the three deformation buffers
#if 0 // 2026-12-15 (iteration 237): the buffers are MeshModel::Save's float arrays (the deformation weights; size[] counts floats)
    BYTE* buffer[3];                   // 0x80
#endif
    float* buffer[3];                  // 0x80
    float BrakeDamage(int i) const { return brakeDamage[i]; }
    float SteerDamage(int i) const { return steerDamage[i]; }
    // 2026-12-24 (iteration 346): GetGearboxDamage (an accessor nothing called) removed. Previous line: commit 0a468f49.
};

// 2026-12-24 (iteration 341): CarSnapView, SnapObject, SnapWheel, SnapLamp and SnapMarker were views of the Car, its ModelObjects, Wheels, CarLamps and
// the "windows" sprite: SaveSnapshot / RestoreSnapshot use the Car's own members. Previous lines: commit 14e29c31.

#endif
