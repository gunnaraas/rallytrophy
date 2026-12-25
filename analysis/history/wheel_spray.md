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
