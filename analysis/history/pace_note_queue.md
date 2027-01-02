# Attempt history: src/pace_note_queue.cpp

## Notes moved from the source (2027-01-01)

### PaceNoteQueue::Draw (0x40b600)

Draws the pictures in a row centred on g_paceNoteOrigin. A picture fades in for 500 ms, fades out from 4500 ms and is dropped after 5000 ms.
The cutoff is a named local (cut = now - 5000) and the loop is k < 4: without the local, k < 4 materialises
the used[] cursor through eax and only k <= 3 keeps the original's register use (with cmp 3/jle).

### PaceNoteQueue::Draw (0x40b600), the fade-in factor

The original divides (the constant has its own place in .rdata, 0x4e13b0: VC6 names an unrounded reciprocal differently).
                    float scaled = (float)age / 500.0f; // original: (age * 0.002) * 255, VC6 regroups the one-liner

## 2027-01-01 (tools/search.py, nothing replaced)

0x40b600: 5,480 generated forms, none exact (2 bytes at best, with `k <= 3` as the loop test).

## 0x40b600 `PaceNoteQueue::Draw`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours without the test of g_assists.paceNotesEnabled. With that edit the text with `cut` gives the same code as 1.00; `t < now - 5000` is 3 lines off there too.

## PaceNoteQueue::Draw 0x40b600, 2027-01-02: shorter arms, the tag stays

The locals `a`, `alpha` and `delta` are gone; the alpha is stored and read back from color[k].a. Same bytes, 1.00 unchanged (3 lines). 648 forms: all 48 exact
ones have the local `cut`.
