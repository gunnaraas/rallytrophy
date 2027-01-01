# Attempt history: src/sprite.cpp

## Notes moved from the source (2027-01-01)

### unit borders of Sprite

Sprite (0x4a8580..0x4a87f0).
One TU per ctype<wchar_t>::id pair segment of 0x4a65b1..0x4aac40; this TU ends with the pair at 0x4a8ab0
(tools/tu/boundary_map.py). History: analysis/history/model_triangle_cache.md

### Sprite::InitDefaults (0x4a8710)

FUNCTION: RALLYTROPHY 0x4a8710
Members are written in plain address order (0x18..0x34 are four value/1 pairs); each colour goes through an inline
four-float setter, which lets VC6 hoist the 1 stores and keep 3 as an immediate.
History: analysis/history/model_triangle_cache.md
