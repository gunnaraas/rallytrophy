#ifndef SCENE_OBJECT_H
#define SCENE_OBJECT_H

#include <string.h>
#include <string>
#include "vec3.h"

// Four floats: a row of SceneTransform or a projected point. It has no operator= for its own type, so a matrix is copied as
// one block. The empty constructor and destructor must stay for the match.
// History: analysis/history/headers.md
class Vec4 {
public:
// Standard C++ has no such class inside an anonymous struct; VC6 allows it (tools/ci.py checks the sources with clang)
#ifndef __clang__
    __forceinline Vec4() {}
    __forceinline ~Vec4() {}
#endif
    Vec4& operator=(const Vec3& v)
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
    float x, y, z, w;
};

struct SceneTransform {
    // Must stay __forceinline for the match.
    __forceinline SceneTransform() {}
    __forceinline ~SceneTransform() {}
    // Copies number by number, while an assignment copies the block; both are in the original. The assignment returns
    // nothing: with a reference as its result SceneNode::CopyFrom and CarRain::Render differ.
    SceneTransform(const SceneTransform& o)
    {
        m[0] = o.m[0];
        m[1] = o.m[1];
        m[2] = o.m[2];
        m[3] = o.m[3];
        m[4] = o.m[4];
        m[5] = o.m[5];
        m[6] = o.m[6];
        m[7] = o.m[7];
        m[8] = o.m[8];
        m[9] = o.m[9];
        m[10] = o.m[10];
        m[11] = o.m[11];
        m[12] = o.m[12];
        m[13] = o.m[13];
        m[14] = o.m[14];
        m[15] = o.m[15];
    }
    void operator=(const SceneTransform& o) { memcpy(m, o.m, sizeof(m)); }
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
    // Row i (0 right, 1 up, 2 forward, 3 translation) as a vector: the matrix is four rows of Vec3 + float.
    __forceinline Vec3& Row(int i) { return *(Vec3*)&m[i * 4]; }
    __forceinline const Vec3& Row(int i) const { return *(const Vec3*)&m[i * 4]; }
    // The numbers by index and the rows by name.
    union {
        float m[16];
        struct {
            Vec4 right;
            Vec4 up;
            Vec4 forward;
            Vec4 position;
        };
    };
};

struct SceneBounds {
    SceneBounds() { flags = 0; }
    void SetSphere(const Vec3& point, float r)
    {
        center = point;
        radius = r;
        flags |= 3;
    }
    // fakematch: 2027-01-02: only ModelFile::ReadMeshChunk uses it; with two plain assignments there 144 bytes differ.
    void SetBox(const Vec3& lo, const Vec3& hi) { min = lo; max = hi; }
    void Enable(int parts) { flags |= parts; } // 1: the sphere is valid, 2: the box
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
    // Sets the culling sphere of a CarLight (0x46e8e0) or CityLight (0x46eec0): both radii r around the origin, without a
    // box. It must stay an inline member for the match.
    void SetOriginSphere(float r)
    {
        flags &= ~2;
        center = Vec3(0, 0, 0);
        radius = r;
        originRadius = r;
    }
    Point3 min, max, center;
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
    // Adds the positions to the shared point list; build: then Build()
    void AppendVertices(SceneVertex* vertices, int count, int build); // 0x4b4530
    void ResetPoints();                // 0x4b47e0: empties the shared point list
    void Build();                      // 0x4b4820
    void BuildFromPoints(int count);   // 0x4b4870
    void SetPoint(const Vec3* point); // 0x4b4c40
    void SetPair(const Vec3* a, const Vec3* b); // 0x4b4c60
    void SetTriple(const Vec3* a, const Vec3* b, const Vec3* c); // 0x4b4cd0: the circle through three points
    // The sphere through four points.
    void SetQuad(const Vec3* a, const Vec3* b, const Vec3* c, const Vec3* d); // 0x4b4e80
    int Contains(const Vec3* point) const; // 0x4b50c0
    // A query's SceneSphere is also its TriCollector::sphere (Car 0x4581f0, ViewManager 0x456b10, StageSign::Step
    // 0x40a850). Center at +0, +4, +8, radius at +0xc.
    int Contains(const Vec3& p, float extra) const; // 0x414370: |center - p| <= radius + extra
    Vec3 center;
    float radius;
};

// The common base of the scene objects. See docs/analysis/scene-object.md.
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

// SceneSphere::SetTriple (0x4b4cd0) computes the circumcircle of a triangle; the Welzl helper SphereBoundary3
// (0x4b4bd0) calls it on the sphere it grows with SetPoint, SetPair and SetQuad. TriangleRecord::circle is a
// SceneSphere.

#endif
