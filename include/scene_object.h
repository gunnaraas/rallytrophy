#ifndef SCENE_OBJECT_H
#define SCENE_OBJECT_H

// 2026-12-15 (iteration 223): ScenePoint and Vec3 are one class (include/vec3.h); the struct below is the old text.
#include "vec3.h"
typedef Vec3 ScenePoint;
#if 0
struct ScenePoint {
    ScenePoint() {}
    ScenePoint(float x_, float y_, float z_) { x = x_; y = y_; z = z_; }
    ScenePoint(const ScenePoint& other) { x = other.x; y = other.y; z = other.z; }
    ~ScenePoint() {}
    ScenePoint operator+(const ScenePoint& other) const; // original: FUN_00419f00
    ScenePoint operator*(float scale) const; // original: FUN_0040b0c0
    ScenePoint operator-(const ScenePoint& other) const; // original: FUN_00414330
    ScenePoint& operator=(const ScenePoint& other)
    {
        x = other.x;
        y = other.y;
        z = other.z;
        return *this;
    }
    ScenePoint& operator+=(const ScenePoint& other)
    {
        x += other.x;
        y += other.y;
        z += other.z;
        return *this;
    }
    ScenePoint& operator-=(const ScenePoint& other)
    {
        x -= other.x;
        y -= other.y;
        z -= other.z;
        return *this;
    }
    float SquaredLength() const { return x * x + y * y + z * z; }
    float& operator[](int axis) { return (&x)[axis]; } // 2026-12-15 (iteration 219): BoundsNode's min/max are indexed by axis
    float x, y, z;
};
#endif

// 2026-12-23 (iteration 331): the vector part of one row of the 4x4 matrix. Not a Vec3: VC6 accepts Vec3 rows beside m[], but Vec3's own
// operator= then turns every matrix copy into a copy member by member, where the original copies 64 bytes as a block (measured: 21 functions
// differ, among them SceneNode::CopyFrom 0x4b2a10 and CarBody::UpdateInertia 0x41bed0).
struct MatrixRow {
    MatrixRow& operator=(const Vec3& v)
    {
        x = v.x;
        y = v.y;
        z = v.z;
        return *this;
    }
    float x, y, z;
};

struct SceneTransform {
    SceneTransform() {}
    ~SceneTransform() {}
    void Multiply(const SceneTransform* other); // original: FUN_004b55e0
    void Mul(const SceneTransform& o); // 0x4b5490: this = this * o (2026-12-15, iteration 217: was Mat4::Mul, include/unk_41b9e0.h)
    // 2026-12-15 (iteration 232): RawMatrix (include/unk_46c2c0.h) is this class; its methods (src/unk_4b5360.cpp):
    void SetIdentity()
    {
        m[1] = m[2] = m[3] = 0.0f;
        m[4] = m[6] = m[7] = 0.0f;
        m[8] = m[9] = m[11] = 0.0f;
        m[12] = m[13] = m[14] = 0.0f;
        m[0] = m[5] = m[10] = m[15] = 1.0f;
    }
    void FromAxisAngle(const Vec3& axis, float angle); // 0x4b5760
    void FromEuler(float rx, float ry, float rz);      // 0x4b5670
    void Multiply(const SceneTransform* a, const SceneTransform* b); // 0x4b5540: this = a * b (defined as Mat4Local::Multiply, a view of this matrix)
    // 2026-12-17 (iteration 260): Mat4Local (include/unk_4b9d30.h) is retired; 0x4b5540 is defined as this member (src/unk_4b5360.cpp).
    // 2026-12-15 (iteration 233): ViewMat (include/unk_47b4c0.h) is this class; its SetInverseOf (src/unk_472c90.cpp):
    void SetInverseOf(const SceneTransform& src); // 0x472c90: transposes the 3x3 part, copies the rest
    void Identity()
    {
        m[0] = m[5] = m[10] = m[15] = 1;
        m[1] = m[2] = m[3] = 0;
        m[4] = m[6] = m[7] = 0;
        m[8] = m[9] = m[11] = 0;
        m[12] = m[13] = m[14] = 0;
    }
    const ScenePoint& translation() const { return *(const ScenePoint*)&m[12]; } // row 3
    // 2026-12-20 (iteration 281): row i (0 right, 1 up, 2 forward, 3 translation) as a vector: the 4x4 matrix is four rows of
    // Vec3 + float; the users' `*(Vec3*)&m[i * 4]` casts read the rows through these.
    Vec3& Row(int i) { return *(Vec3*)&m[i * 4]; }
    const Vec3& Row(int i) const { return *(const Vec3*)&m[i * 4]; }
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
        a = other.a;
        b = other.b;
        c = other.c;
        d = other.d;
        e = other.e;
        flags = other.flags;
        return *this;
    }
    void SetSphere(const ScenePoint& point, float radius)
    {
        c = point;
        d = radius;
        flags |= 3;
    }
    // 2026-12-15 (iteration 215): CarLight's culling sphere (0x46e8e0): both radii r around the origin, bit 1 cleared. The stores are an
    // inline member of the sub-object (the old CullSphere::SetSphere), which keeps the flags byte and z stores ahead of the vptr store; the
    // ctor sets bit 0 with a plain `boundsA.flags |= 1` (exact; an Enable() member is not needed).
    void SetOriginSphere(float r)
    {
        flags &= ~2;
        c = ScenePoint(0, 0, 0);
        d = r;
        e = r;
    }
    ScenePoint a, b, c;
    float d, e;
    unsigned char flags;
};

struct SceneVertex {
    ScenePoint position;                // 0x00
    ScenePoint normal;                  // 0x0c
    unsigned char blue, green, red, alpha; // 0x18: packed ARGB colour
    float u, v;                         // 0x1c: texture coordinates (read by SkySampleBit 0x4bba10)
    unsigned char payload[0x2c - 0x24];
};

struct SceneSphere {
    void AppendVertices(SceneVertex* vertices, int count, int build); // original: FUN_004b4530
    void ResetPoints();                // original: FUN_004b47e0 (shared scratch list)
    void Build();                      // original: FUN_004b4820
    void BuildFromPoints(int count);   // original: FUN_004b4870
    void SetPoint(const ScenePoint* point); // original: FUN_004b4c40
    void SetPair(const ScenePoint* a, const ScenePoint* b); // original: FUN_004b4c60
    void SetTriple(const ScenePoint* a, const ScenePoint* b, const ScenePoint* c); // original: FUN_004b4cd0
    void SetQuad(const ScenePoint* a, const ScenePoint* b, const ScenePoint* c, const ScenePoint* d); // original: FUN_004b4e80
    int Contains(const ScenePoint* point) const; // original: FUN_004b50c0
    // 2026-12-19 (iteration 274): 0x414370 (was S414Sphere::Contains, include/unk_414330.h): every caller of Stage::CollectNearPoint /
    // CollectInSphere passes the SceneSphere it also stores as the query's TriCollector::sphere (Car 0x4581f0, ViewManager 0x456b10,
    // StageSign::Step 0x40a850), and 0x414370 reads it as centre (+0 / +4 / +8) and radius (+0xc).
    int Contains(const float* p, float extra) const; // original: FUN_00414370: |centre - p| <= radius + extra
    ScenePoint center;
    float radius;
};

// VC6 string layout: keep construction cleanup out of line and destruction inline.
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
struct SceneName {
    SceneName(const std::allocator<char>& a = std::allocator<char>()) : alloc(a) { Tidy(false); }
    SceneName(const SceneName& other) : alloc(other.alloc)
    {
        Tidy(false);
        *(std::string*)this = *(const std::string*)&other;
    }
    ~SceneName() { Free(true); }
    unsigned char& Refcnt(const char* u) { return ((unsigned char*)u)[-1]; }
    void Free(bool built)
    {
        if (!built || ptr == 0) {
        } else if (Refcnt(ptr) == 0 || Refcnt(ptr) == 255) {
            alloc.deallocate(ptr - 1, capacity + 2);
        } else {
            --Refcnt(ptr);
        }
        ptr = 0, length = 0, capacity = 0;
    }
    SceneName& operator=(const char* text) { *(std::string*)this = text; return *this; }
    SceneName& operator=(const SceneName& other)
    {
        *(std::string*)this = *(const std::string*)&other;
        return *this;
    }
    void Tidy(bool built); // original: FUN_00402700
    void Assign(const std::string&, unsigned int, unsigned int); // original: FUN_004024f0
    // 2026-12-15 (iteration 236): the camera's name (SceneNode::name of the Camera) was the CameraName stand-in of include/unk_481390.h
    // (RaceSession assigns "Car camera": _Grow and _Eos out of line, the copy inline); its members:
    void Assign(const char* text);     // inline (src/unk_491fb0.cpp): _Grow(n, true), copy, _Eos(n)
    bool Grow(unsigned int n, bool trim); // 0x402980
    void Eos(unsigned int n);          // 0x402960
    std::allocator<char> alloc;
    char* ptr;
    unsigned int length, capacity;
};

// Local layout of the common scene-object base. See docs/analysis/scene-object.md.
class SceneNode {
public:
    SceneNode();
    virtual ~SceneNode();
    virtual void UpdateWorldTransforms(void* view);  // 0x4
    // 2026-12-24 (iteration 339): slots 2, 7 and 8 have the names of ModelObject's overrides (include/model_object.h; they were Slot2, SetFlag04
    // and Slot8), slot 4 takes the SceneSphere its two callers pass (was void*) and slot 6 the RenderDevice and Camera of slot 5 (was DrawDevice*, void*):
    // ModelObject and the effects hand them on to Render. Previous lines: commit 0d22901a
    virtual void UpdateBoundsFromMesh();   // slot 2: empty here
    virtual void UpdateBounds();  // 0xc
    virtual void AppendToSphere(struct SceneSphere* sphere);  // 0x10
    // 2026-12-15 (iteration 215): slot 5 is the render hook (CarLight::Render overrides it); the old declaration follows, disabled.
#if 0
    virtual void Slot5(void* renderer, void* view);
#endif
    virtual void Render(class RenderDevice* device, class Camera* camera);
    virtual void Draw(class RenderDevice* device, class Camera* camera, class DrawQueue* queue); // vtable +0x18
    virtual void SetBaked(int baked);      // slot 7: flag bit 4, the node is already in world space
    virtual int CheckTriangles();          // slot 8: returns 1 here

    SceneNode& CopyFrom(const SceneNode& source);
    void Assign(const SceneNode* source);
    void AttachTo(SceneNode* parent);
    void Detach();
    int IsCurrent();

    int type;                         // 0x04
    int id;                           // 0x08
    unsigned char flags;              // 0x0c
    unsigned char pad0d[3];
    int stamp;                        // 0x10
    ScenePoint position;              // 0x14
    SceneTransform local;             // 0x20
    SceneTransform world;             // 0x60
    SceneBounds boundsA;               // 0xa0 (roles of its scalar fields pending)
    SceneBounds boundsB;               // 0xd0
    SceneNode* next;                   // 0x100
    SceneNode* previous;               // 0x104
    SceneNode* firstChild;             // 0x108
    SceneNode* parent;                 // 0x10c
    SceneNode* lastChild;              // 0x110
    SceneName name;                    // 0x114
};

// 2026-12-19 (iteration 274): TriangleCircumcircle is the SceneSphere: its Calculate 0x4b4cd0 is SceneSphere::SetTriple (the Welzl helper
// SphereBoundary3 0x4b4bd0 calls it on the sphere it grows with SetPoint / SetPair / SetQuad, and it lies between SetPair 0x4b4c60 and
// SetQuad 0x4b4e80); center_radius is centre + radius. TriangleRecord::circle is a SceneSphere. Old text:
#if 0
struct TriangleCircumcircle {
    float center_radius[4];
    void Calculate(const float* p0, const float* p1, const float* p2);
};
#endif

#endif
