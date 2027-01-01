# Attempt history: src/car_environment_map.cpp

## 0x459270 `void Car::DrawEnvironmentMap(Camera* view, DrawContext* context)`, 2026-12-25 (iteration 361)

Until iteration 361 (the first two locals had been in `#if 0` since iteration 219):

```
#if 0
        Vec3 pad;
        Vec3 tmp; // fakematch: never read; stands in for the result local the original passed to CrossProduct (frame slot and unwind state)
#endif
        // 2026-12-15 (iteration 207): CrossProduct is the one declaration in include/cross_product.h (by value); the call
        // keeps its shape through the address of the returned temporary (VC6 accepts it); it was (&tmp, up, fwd) on an EnvVec overload.
        const Vec3* right = &(m.SetIdentity(), CrossProduct)(up, fwd);
        m.m[0] = right->x;
        m.m[1] = right->y;
        m.m[2] = right->z;
        m.m[4] = up.x;
        m.m[5] = up.y;
        m.m[6] = up.z;
        m.m[8] = fwd.x;
        m.m[9] = fwd.y;
        m.m[10] = fwd.z;
```

The comma expression as the callee, the address of the returned temporary and the nine component stores were ours: `m.SetIdentity(); m.Row(0) = CrossProduct(up, fwd);
m.Row(1) = up; m.Row(2) = fwd;` is exact. A named result (`Vec3 right = CrossProduct(up, fwd)`) is not (16 insdiff lines).

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    RenderDevice* device = g_renderDevice;
// ----
    device->GetViewport(&vx
// ----
    const SceneTransform* frameSrc = &view->local;
// ----
lv.local = *frameSrc
// ----
b = *frameSrc
// ----
    DrawContext* ctx = &s_context;
    ctx->ambient
```

## Notes moved from the source (2027-01-01)

### Car::DrawEnvironmentMap (0x459270), the locals fwd, up, m and b

The original's unwind map has states 2 / 3 for fwd / up, constructed after Clear, before m (4) and b (5).
The three axes are the rows of the matrix, assigned whole.
