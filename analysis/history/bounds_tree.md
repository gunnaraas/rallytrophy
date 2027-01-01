# Attempt history: src/bounds_tree.cpp

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
    min.x = first->position.x;
    min.y = first->position.y;
    min.z = first->position.z;
    max.x = first->position.x;
    max.y = first->position.y;
    max.z = first->position.z;
```

## Notes moved from the source (2027-01-01)

### BoundsNode::~BoundsNode (0x418300)

The unwind states 0/1 of the child deletes are the min / max members.

### BoundsNode::PartitionAxis (0x418370)

No hand-walked pointers: one `short* idxs = indices;` and a plain swap of idxs[j] with idxs[n].

### BoundsNode::Split (0x418430)

Early `return false` first, `while (1)` with plain ++/compares, Vec3 ext declared then assigned (`ext = max; ext -= min;`),
and `axis = 1` before `ext.x = ext.y`.

### BoundsTree::BoundsTree (0x4186b0)

The original wrote a constructor and a destructor (their users are new and delete expressions, 0x41b730 and 0x41b190).
