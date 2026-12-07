# Attempt history: src/text_renderer_name_tag.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4a9b40 `void WrappedGlyphFont::DrawNameTagWide(RenderDevice* device, Camera* camera, Vec3Slot* position,`

Was: NONMATCHING, built 2294 / orig 2277 bytes, most bytes differ: the original copies the position/axes through int moves and keeps the
Vec3 cursor/lineStart in different stack slots; control flow, calls (0x40b0c0 chains) and stores follow the original. Not iterated further.
2026-12-06 (rung 10, ~50 compiles): 2294 -> 2277 bytes (same size), 1692 -> 57 differing bytes. The 17 extra bytes were struct
copies: the original's Vec3 position/cursor copies are component-wise float assignments (VC6 turns float load/store pairs
into int moves, but keeps values live on the x87 stack where they are just computed: `fst`, `fld st(1)`), so `v[i].position
= cursor` / `cursor = lineStart` / `Vec3 cursor(x,y,z)` (implicit memberwise ints, or fld/fst) all differ; write
`.x = .x; .y = .y; .z = .z`. Also: all four `v[i].color` stores come before the four normals (colour then lives in eax, forward
address in edi), `u2` stores for all four vertices before the `v2` stores, and the loop is guarded `if (count > 0) for (...)`
so `p = text` is loaded after the test. Remaining: the original stores cursor.x before the depth fstp but sets the EH state of
`cursor` after it (ours hoists the state store and the lea of the operator* temp, and stores cursor.y/z late); tried cursor
decl at 6 positions, x/y/z split before/after depth, ctor form, px local, struct copy forms.
2026-12-06 (rung 10, 2nd pass): exact. The depth is computed first, then `Vec3 cursor = *(const Vec3*)position;` (a copy-construct
from the position slot): the state store then lands after the copy, just before the first operator* call, as in the original.
PE observation: draws a wide string as camera-facing glyph quads (a player's name tag): the text is laid out along the
camera's right/up axes, centred on the world position, one DrawQuad per glyph.
