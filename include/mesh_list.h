// MeshList in its own header, because CarBody embeds one at +0x124 before MeshNode and MeshModel are defined.
#ifndef MESH_LIST_H
#define MESH_LIST_H
struct MeshModel;
struct MeshNode;

// Singly linked list of MeshNodes, sorted by ascending radius.
class MeshList {
public:
    MeshList();                                      // 0x40c6f0 (shared with other one-pointer constructors)
    ~MeshList();                                     // 0x4a66b0
    MeshList* Copy(const MeshList* source);          // 0x4a65c0
    void Insert(const MeshModel* mesh, float radius); // 0x4a66e0
    MeshNode* FindByRadius(float radius);            // 0x4a6790
    MeshNode* FindByRadiusSquared(float radiusSquared); // 0x4a67d0
    MeshNode* At(int index);                         // 0x4a6800
    int Count();                                     // 0x4a6840
    MeshNode* head;
};
#endif
