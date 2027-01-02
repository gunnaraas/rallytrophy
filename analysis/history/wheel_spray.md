# Attempt history: src/wheel_spray.cpp (formerly src/unk_477370.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x477b90 `void WheelSpray::SpawnCore(float scale, float age)`

2026-12-04 rung 0: fixed 1 relocation target (1/637.5 constant was 1 ulp high: 0.0015686274f)
Emits one particle with a probability from the body speed and the two slips.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            v[0].position.x = p->position.x;
            v[0].position.y = p->position.y;
            v[0].position.z = p->position.z;
// ----
            v[1].position.x = p->position.x;
            v[1].position.y = p->position.y;
            v[1].position.z = p->position.z;
// ----
            v[2].position.x = p->position.x;
            v[2].position.y = p->position.y;
            v[2].position.z = p->position.z;
// ----
            double atlasV = kAtlasStep;
// ----
            v[2].v = v[3].v = (float)atlasV;
// ----
    float t = (float)sqrt(s_body->vel.x * s_body->vel.x + s_body->vel.y * s_body->vel.y + s_body->vel.z * s_body->vel.z);
// ----
            p->position.x = world.x;
            p->position.y = world.y;
            p->position.z = world.z;
            pv->x = vel.x;
            pv->y = vel.y;
            pv->z = vel.z;
```

2026-12-28 (iteration 364): Update 0x477460: SceneBounds::Extend, FloatBelow and `p->velocity` read directly. Render 0x477690: ViewDepth, `normal.Set`, whole vectors and `v[3].u + kAtlasStep`: exact only all together, then without the double. The replaced lines:

```cpp
        if (*(int*)&p->age < *(int*)&p->lifetime) {
            Vec3* vel = &p->velocity;
            p->position += *vel * dt;
            if (p->position.x > ownBounds.max.x) {
                ownBounds.max.x = p->position.x;
            } else if (p->position.x < ownBounds.min.x) {
                ownBounds.min.x = p->position.x;
            }
            if (p->position.y > ownBounds.max.y) {
                ownBounds.max.y = p->position.y;
            } else if (p->position.y < ownBounds.min.y) {
                ownBounds.min.y = p->position.y;
            }
            if (p->position.z > ownBounds.max.z) {
                ownBounds.max.z = p->position.z;
            } else if (p->position.z < ownBounds.min.z) {
                ownBounds.min.z = p->position.z;
            }
            vel->x = damp * vel->x;
            vel->y = damp * vel->y;
            vel->z = damp * vel->z;
            p->rotation = dt * p->spin + p->rotation;
            p->size = dt * p->gravity + p->size;
            p->age = dt + p->age;
// Atlas sums are double locals (stored back as float): the x87 add then schedules the depth argument load after it, as the original does (float locals put the load one slot early).
    v[0].normal.x = 0;
    v[0].normal.y = 0;
    v[0].normal.z = 0;
    v[1].normal.x = 0;
    v[1].normal.y = 0;
    v[1].normal.z = 0;
    v[2].normal.x = 0;
    v[2].normal.y = 0;
    v[2].normal.z = 0;
    v[3].normal.x = 0;
    v[3].normal.y = 0;
    v[3].normal.z = 0;
        float depth = p->position.y * m[6] + p->position.z * m[10];
        depth += p->position.x * m[2];
        depth += m[14];
            c.x = a.x + b.x;
            c.y = a.y + b.y;
            c.z = a.z + b.z;
            d.x = a.x - b.x;
            d.y = a.y - b.y;
            d.z = a.z - b.z;
            v[3].position.x = p->position.x;
            v[3].position.y = p->position.y;
            v[3].position.z = p->position.z;
            // fakematch: 2026-12-25 (iteration 361, untagged until now): a double only for the bytes; as a float, like atlasV, 8 bytes differ.
            double atlasU = kAtlasStep;
            atlasU += v[3].u;
            v[1].u = v[2].u = (float)atlasU;
            float atlasV = kAtlasStep;
            atlasV += v[1].v;
            v[2].v = v[3].v = atlasV;
```

## 2027-01-01: fakematch tag removed

`WheelSpray::Update` 0x477460: the box starts with two whole copies of the position, and the age test is written out as in CarParticles::Update 0x47c5a0
(`*(int*)&p->age < *(int*)&p->lifetime`). With FloatBelow() the whole copies give 4 differing bytes. The old lines:

```cpp
        ownBounds.min.x = p->position.x;
        ownBounds.min.y = p->position.y;
        ownBounds.min.z = p->position.z;
        ownBounds.max.x = p->position.x;
        ownBounds.max.y = p->position.y;
        ownBounds.max.z = p->position.z;
        if (FloatBelow(p->age, p->lifetime)) {
```
