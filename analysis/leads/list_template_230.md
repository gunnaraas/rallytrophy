# One intrusive list template (iteration 230, 2026-12-15)

Question: one template shape for `List<T>` (include/rallytrophy.h) and `ObjectList<T>` (include/sound.h) that keeps
every user's result and makes ~Stage 0x40ebc0 exact with `Stage::list98` (and listac / listc0) as `List<Sprite*>`.
Answer: no shape found; nothing landed. src/ and include/ are identical to the main repo. ~60 single-TU compiles,
no full run.

## Original call targets (E8 scan of .text)

| target | what | called from |
|---|---|---|
| 0x414490 | RemoveNode (generic unlink, head check) | ~Stage 0x40ebc0 x3 (member destruction), ~Car 0x461a40 x3 (explicit body loops), ~T_56b0b0 0x498650 x4 (member destruction), RemoveSource 0x499ec0, Update 0x499f80, ~RenderPluginLoader 0x4bbe20 x2 (explicit body loops) |
| 0x4144e0 | `delete node->data` (Sprite dtor 0x4a86d0) + inline unlink: List<Sprite*>::RemoveNodeDelete (S414List::RemoveNode / StList::RemoveNodeDelete are views of it) | ~Stage x3 (body loops) |
| 0x49ada0 | Node scalar deleting destructor | ~Stage (list98's free loop only), ~T_56b0b0 (m_samples' free loop only) |
| 0x4aecf0 | AddTail | Car ctor 0x45e480, ModelCacheState::Add 0x4ae160 x2, Reload 0x4ae1f0 x2, LoadPlugin 0x4bbf60 x2 |
| 0x49ad30 | out-of-line ~List (inline unlink loop, inline delete) | Reload 0x4ae1f0 |

## Facts established

- AddTail 0x4aecf0 is exact, with no EH frame, as the inline member `AddTail` with `Node() { next = prev = 0; data = 0; }`
  and `~Node() {}` (probe TU, explicit instantiation). `new Node()` on a ctor-free Node is not exact. So the Node has a
  constructor; the destructor is evidenced by the scalar deleting destructor 0x49ada0.
- RemoveNode is not an inline candidate in the original: RemoveSource 0x499ec0 (192 bytes) expands Find twice but calls
  0x414490. With RemoveNode defined in the class (or as an out-of-class template member: VC6 inlines those too) our
  build expands it there (383 bytes) and in ~RenderPluginLoader's explicit loops (416 vs 320).
- The destructor's unlink is an inline candidate: 0x49ad30, ~RenderPluginLoader's member part and ~Car's lists expand
  it (head check folded away: `node == m_head` with node loaded from m_head), ~Stage and ~T_56b0b0 call 0x414490.
  0x414490 can be both RemoveNode and the refused out-of-line copy of an inline unlink (identical-COMDAT folding).

## Best shape found ("H6b")

```
struct Node { Node() { next = prev = 0; data = 0; } ~Node() {} Node* next; Node* prev; T data; };
~List() { while (m_head) Remove(m_head); <free loop: delete node>; m_free = 0; }
void AddTail(T item) { ...inline, new Node... }    Node* Find(T item) { ...inline... }
void RemoveNode(Node* node);                         // declared only; unk_4bbdf0.cpp specializations stay (0x414490)
void Remove(Node* node) { ...inline unlink... }      void RemoveNodeDelete(Node* node);  // declared only (0x4144e0)
(+ RemoveHead / RemoveAll as today)
```

Measured with ObjectList retired (sound.h lists = List<T>, sound.cpp `ObjectList<` -> `List<`, 0x49ada0 SYMBOL
`??_GNode@?$List@PAUSample@@@@QAEPAXI@Z`, Car's `sprites` = List<FlareSprite*>):

| TU / function | result |
|---|---|
| sound.cpp | 48/48 as before: ~T_56b0b0 exact (the dtor's Remove refused, m_samples' ??_G out of line as in the original), RemoveSource, 0x49ad30, 0x49ada0, LoadSample's inline AddTail; Update unchanged (1298 / 60) |
| unk_4bbdf0.cpp | 7/7 (AddTail 0x4aecf0 as the inline member's out-of-line copy; the RemoveNode specializations kept; SelectDevice / UnloadPlugins keep `Remove`) |
| unk_45e480.cpp | unchanged (22/22, ctor and LoadTextures as before) |
| unk_4af230.cpp ReadMaterial 0x4b0180 | breaks if its hand expansion keeps `new List<Sprite*>::Node` (the ctor now runs: 1491 / 1626). Real `materials->AddTail(result)` (Bal pads dropped): 1482, the texture3 `insert(0, ..)` is then called, not expanded (InsReal -> direct insert: same; ctor-free Node: 1468). Exact again with raw `operator new(sizeof(Node))` + the ctor stores + `Bal(1); Bal(1);` (fakematch, like sound.cpp's AddTailInline) |
| unk_4ade80.cpp Reload 0x4ae1f0 | 847 / 699: both `pending.AddTail(d)` expand (the original calls 0x4aecf0). Dropping CachePendingList's declared `~CachePendingList()` makes ~List the out-of-line call as in the original, but AddTail still expands and ResizeB is then called (the original expands it) |
| winmain.cpp FUN_004a2440 | flips (3099 / 1973 differing): rallytrophy.h declaration count (residue would need settling) |
| unk_40c790.cpp ~Stage, list98 / listac / listc0 = List<Sprite*> | 1977 / 1975: the only difference is list98's free loop, where the original calls the Node ??_G 0x49ada0 (push 1; call) and ours expands `delete node` (ebp then saved early: 2 bytes) |

Full 26-TU set under H6b (ReadMaterial fallback applied): only ~Stage, Reload and FUN_004a2440 changed; every other
list user (unk_4aed60, unk_4ae4b0, unk_403c90, unk_401270, unk_401c10, unk_416240, unk_416e70, unk_414fe0, unk_414330,
unk_416f30, unk_4303e0, unk_49b630, unk_495640, unk_414870) and the LoadConfig / LoadSlot / SnowFall / SunFactor /
CheckTriangles TUs were per-function identical.

## ~Stage variants (all with the three lists List<Sprite*>, RemoveNodeDelete declared only)

| destructor shape | ~Stage |
|---|---|
| `while (m_head) Remove(m_head)` + free loop (H6b) | 1977 (all three free loops inline) |
| same with RemoveNode (non-candidate) in the loop | 1977 |
| RemoveNode inline-defined in the class (H1), direct or via RemoveAll | 1977 |
| `RemoveAll()` helper + free loop | 1977 |
| loop + `FreeAll()` helper | 2004 (listc0's Remove expanded, FreeAll called) |
| `RemoveAll()` + `FreeAll()` helpers | 1971 (all three ??_G out of line) |
| free loop through a static `DeleteNode(n)` helper | 2044 with Remove, 1977 with RemoveNode |
| free loop through a member `FreeNode(n)` helper | 1977 |
| listac / listc0 as List<void*> (type split, diagnostic) | 1977 |
| RemoveNodeDelete inline-defined | 2052 (expanded in the body loops) |

The iteration-229 exact probe (list98 ObjectList<Sprite*>, listac / listc0 StList<StNode> with the static `Free`
helper) had different per-list inline costs: listc0 / listac spent the helper level, so list98's ??_G was refused.
With one type for all three lists, no tried shape gives "inline, inline, out of line" (the original's pattern), while
~T_56b0b0 gets "inline x3, out of line" under H6b.

## Leads

- H6b is consistent with every original call target except ~Stage's list98 ??_G and Reload's two AddTail calls; both
  are inline-budget outcomes in functions full of stand-ins (~Stage: StVecD / StPtrVecOut / StString views with
  declared-only members, i.e. non-candidates where the original has refused candidates; Reload: PopHeadB / PopHeadC /
  CacheBatch views). Landing H6b needs those functions' remaining stand-ins made real first (the iteration-229 lead:
  Stage's vectors as std::vector with the out-of-line `_Destroy`), then re-measure ~Stage and Reload.
- Without Stage, H6b alone (ObjectList retired) costs: ReadMaterial's in-place expansion switching `new Node` to raw
  operator new (fakematch), Reload (needs a pin or the real PopHead / vector code), and a FUN_004a2440 residue.
