# Attempt history: src/draw_context.cpp (formerly src/unk_4b7a40.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b7c80 `void DrawContext::CullViews(DrawDevice* device, int)`

Matched 2026-11-11: the three lists are reset through the inline DrawArray::Clear() (hand-written stores never
scheduled the Init argument push right; ~700 store orders tried). `SceneNode** sp = 0; if (node) sp = stack;`
gives the loop-top lea/store order.

## Notes moved from the source (2027-01-01)

### DrawContext::CullViews, 0x4b7c80

The three lists are reset through the inline Array::Clear() (hand-written stores mis-schedule the Init push).
`SceneNode** sp = 0; if (node) sp = stack;` gives the loop-top lea/store order.
