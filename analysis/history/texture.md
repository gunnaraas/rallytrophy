# Attempt history: src/texture.cpp

Moved from the source on 2026-12-25 (iteration 361); an unused local removed (same bytes):

```cpp
    int height = source->height;
```

## Notes moved from the source (2027-01-01)

### Texture::Upload (0x4a8350)

The x-shift loop halves a fresh copy `int w = width`, like `int h` below: the extra variable gives the original's
regalloc.
