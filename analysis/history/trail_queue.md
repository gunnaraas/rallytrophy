# Attempt history: src/trail_queue.cpp

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    float dx = quad[i][0].x;
    quad[i][1].x = quad[i][2].x = dx + 0.25f;
    float dy = quad[i][0].y;
    quad[i][2].y = quad[i][3].y = dy + 0.25f;
// ----
    float y = g_paceNoteOrigin.x - offset;
    y *= ys;
```
