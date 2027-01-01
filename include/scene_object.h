#ifndef SCENE_OBJECT_H
#define SCENE_OBJECT_H

#include <string>
#include "vec3.h"

// The vector part of one row of the 4x4 matrix. Not a Vec3: VC6 accepts Vec3 rows beside m[], but Vec3's own
// operator= then turns every matrix copy into a copy member by member, where the original copies 64 bytes as a block (measured: 21 functions
// differ, among them SceneNode::CopyFrom 0x4b2a10 and CarBody::UpdateInertia 0x41bed0).
// Empty constructor and destructor, as Vec3 has; the copy stays implicit, so a matrix copy is still one block copy. They leave no
// instructions, but VC6 numbers their temporaries, and ReflectionUpdater::Update 0x4b9d30 needs those numbers for the order of its sums.
struct MatrixRow {
#ifndef __clang__ // standard C++ has no such class inside an anonymous struct; VC6 allows it (tools/ci.py checks the sources with clang)
    __forceinline MatrixRow() {}
    __forceinline ~MatrixRow() {}
#endif
    MatrixRow& operator=(const Vec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    __forceinline void Clear() { x = y = z = 0.0f; }
    __forceinline void Scale(float k) { x *= k; y *= k; z *= k; }
    __forceinline void Normalize()
    {
        float len = (float)sqrt(x * x + y * y + z * z);
        float k = 1.0f / len;
        Scale(k);
    }
    float x, y, z;
};

struct SceneTransform {
    // __forceinline, because with the rows' constructors VC6 calls this one in Car::Car, CityLight and CarSparks::Render.
    __forceinline SceneTransform() {}
    __forceinline ~SceneTransform() {}
    void Multiply(const SceneTransform* other); // 0x4b55e0: this = this * other
    void Mul(const SceneTransform& o); // 0x4b5490: this = this * o
    __forceinline void SetIdentity()
    {
        m[1] = m[2] = m[3] = 0.0f;
        m[4] = m[6] = m[7] = 0.0f;
        m[8] = m[9] = m[11] = 0.0f;
        m[12] = m[13] = m[14] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    void FromAxisAngle(const Vec3& axis, float angle); // 0x4b5760
    void FromEuler(float rx, float ry, float rz);      // 0x4b5670
    void Multiply(const SceneTransform* a, const SceneTransform* b); // 0x4b5540: this = a * b
    void SetInverseOf(const SceneTransform& src); // 0x472c90: transposes the 3x3 part, copies the rest
    void Transpose3x3(); // 0x49b570 (src/sound.cpp): transposes the rotation part in place
    __forceinline void Identity()
    {
        m[0] = m[5] = m[10] = m[15] = 1;
        m[1] = m[2] = m[3] = 0;
        m[4] = m[6] = m[7] = 0;
        m[8] = m[9] = m[11] = 0;
        m[12] = m[13] = m[14] = 0;
    }
    __forceinline const Vec3& translation() const { return *(const Vec3*)&m[12]; } // row 3
    // Row i (0 right, 1 up, 2 forward, 3 translation) as a vector: the 4x4 matrix is four rows of
    // Vec3 + float.
    __forceinline Vec3& Row(int i) { return *(Vec3*)&m[i * 4]; }
    __forceinline const Vec3& Row(int i) const { return *(const Vec3*)&m[i * 4]; }
    // 2026-12-23 (iteration 331): m[] and the rows by name. fakematch: only the spelling is a residue choice (NOTES iteration 199): `MatrixRow row[4]`
    // flips LoadConfig 0x411600, rows that include the fourth float flip Car::Car and SnowFall; this one keeps every function.
    union {
        float m[16];
        struct {
            MatrixRow right;
            float w0;
            MatrixRow up;
            float w1;
            MatrixRow forward;
            float w2;
            MatrixRow position;
            float w3;
        };
    };
};

struct SceneBounds {
    SceneBounds() { flags = 0; }
    ~SceneBounds() {}
    SceneBounds& operator=(const SceneBounds& other)
    {
        min = other.min;
        max = other.max;
        center = other.center;
        radius = other.radius;
        originRadius = other.originRadius;
        flags = other.flags;
        return *this;
    }
    void SetSphere(const Vec3& point, float r)
    {
        center = point;
        radius = r;
        flags |= 3;
    }
    // Grows the box by a point it did not start from: a coordinate above the maximum is not compared with the minimum.
    void Extend(const Vec3& point)
    {
        if (point.x > max.x) {
            max.x = point.x;
        } else if (point.x < min.x) {
            min.x = point.x;
        }
        if (point.y > max.y) {
            max.y = point.y;
        } else if (point.y < min.y) {
            min.y = point.y;
        }
        if (point.z > max.z) {
            max.z = point.z;
        } else if (point.z < min.z) {
            min.z = point.z;
        }
    }
    // CarLight's culling sphere (0x46e8e0): both radii r around the origin, bit 1 cleared. An inline member keeps the
    // flags byte and z stores ahead of the vptr store; the ctor sets bit 0 with a plain `ownBounds.flags |= 1`
    // (exact; an Enable() member is not needed).
    void SetOriginSphere(float r)
    {
        flags &= ~2;
        center = Vec3(0, 0, 0);
        radius = r;
        originRadius = r;
    }
    Vec3 min, max, center;
    float radius, originRadius;
    unsigned char flags;
};

// A mesh vertex (0x2c bytes). ReflectionVertex (include/reflection_updater.h) is a view of it.
struct SceneVertex {
    SceneVertex() {}
    ~SceneVertex() {}
    Vec3 position;                // 0x00
    Vec3 normal;                  // 0x0c
    union {
        unsigned long color;            // 0x18: ARGB
        struct { unsigned char blue, green, red, alpha; };
    };
    float u, v;                         // 0x1c: texture coordinates (read by SampleAlphaBit 0x4bba10)
    float u2, v2;                       // 0x24: of the second texture
};

struct SceneSphere {
    void AppendVertices(SceneVertex* vertices, int count, int build); // 0x4b4530: adds the positions to the shared point list; build: then Build()
    void ResetPoints();                // 0x4b47e0: empties the shared point list
    void Build();                      // 0x4b4820
    void BuildFromPoints(int count);   // 0x4b4870
    void SetPoint(const Vec3* point); // 0x4b4c40
    void SetPair(const Vec3* a, const Vec3* b); // 0x4b4c60
    void SetTriple(const Vec3* a, const Vec3* b, const Vec3* c); // 0x4b4cd0: the circle through three points
    void SetQuad(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d); // 0x4b4e80: the sphere through four points
    int Contains(const Vec3* point) const; // 0x4b50c0
    // 0x414370: every caller of Stage::CollectNearSphere / CollectInSphere passes the SceneSphere it also stores as the
    // query's TriCollector::sphere (Car 0x4581f0, ViewManager 0x456b10, StageSign::Step 0x40a850), and 0x414370 reads it
    // as centre (+0 / +4 / +8) and radius (+0xc).
    int Contains(const Vec3& p, float extra) const; // 0x414370: |centre - p| <= radius + extra
    Vec3 center;
    float radius;
};

// Local layout of the common scene-object base. See docs/analysis/scene-object.md.
class SceneNode {
public:
    SceneNode();
    virtual ~SceneNode();
    virtual void UpdateWorldTransforms(class Camera* view);  // 0x4
    virtual void UpdateBoundsFromMesh();   // slot 2: empty here
    virtual void UpdateBounds();  // 0xc
    virtual void AppendToSphere(struct SceneSphere* sphere);  // 0x10
    // Slot 5 is the render hook (CarLight::Render overrides it).
    virtual void Render(class RenderDevice* device, class Camera* camera);
    virtual void Draw(class RenderDevice* device, class Camera* camera, class DrawQueue* queue); // vtable +0x18
    virtual void SetBaked(int baked);      // slot 7: flag 4, the node is already in world space
    virtual int CheckTriangles();          // slot 8: returns 1 here

    SceneNode& CopyFrom(const SceneNode& source);
    void Assign(const SceneNode* source);
    void AttachTo(SceneNode* parent);
    void Detach();
    int IsCurrent();
    unsigned int LightMask();         // 0x4b3050: one bit per light of the draw context that reaches the node

    int type;                         // 0x04
    int lightMask;                    // 0x08
    unsigned char flags;              // 0x0c
    unsigned char pad0d[3];
    int stamp;                        // 0x10
    Vec3 position;              // 0x14
    SceneTransform local;             // 0x20
    SceneTransform world;             // 0x60
    SceneBounds ownBounds;             // 0xa0
    SceneBounds treeBounds;            // 0xd0
    SceneNode* next;                   // 0x100
    SceneNode* previous;               // 0x104
    SceneNode* firstChild;             // 0x108
    SceneNode* parent;                 // 0x10c
    SceneNode* lastChild;              // 0x110
    std::string name;                  // 0x114
};

// SceneSphere::SetTriple 0x4b4cd0 computes a triangle's circumcircle (the Welzl helper SphereBoundary3 0x4b4bd0 calls it
// on the sphere it grows with SetPoint / SetPair / SetQuad); center_radius is centre + radius. TriangleRecord::circle
// is a SceneSphere.

#endif
