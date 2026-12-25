# Attempt history: src/rec_pool.cpp

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
static inline int RoundF(float v)
{
    int r;
    __asm { fld v }
    __asm { fistp r }
    return r;
}
```

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline int RoundF(float v)
static __forceinline void SetControl(float& field, float value)
```
