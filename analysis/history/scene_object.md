# Attempt history: src/scene_object.cpp

Moved from the source on 2026-12-25 (iteration 361); remaining replaced lines (helpers that were __forceinline are plain inline or gone, same bytes):

```cpp
static __forceinline float Row(const Vec3& d, const float* m) { return d.x * m[0] + d.y * m[1] + d.z * m[2]; }
```

## 2026-12-28 (fakematch tags replaced)

SceneNode::SceneNode 0x4b2830: Vec3::Clear instead of a file-local SetZero(Vec3&).

## 2026-12-28 (LightMask 0x4b3050, traced, nothing replaced)

Lead without goto: in the flag-4 loop `switch (s->kind) { case 2: { ...; if (distSq >= reach * reach) break; if (distSq >= radius * radius) { cone test; break; } } case 1: mask |= bit; }` (kind 2 falls
through to kind 1), with no `end` local. Registers and stack slots are the original's; 992 bytes instead of 997: the shared `mask |= bit` stands behind the cone test, in the original in front of it.
With an `end` local 62 lines; both cases with their own `mask |= bit` 191; the test as one inline function for both loops: not expanded, or 211.

## 2026-12-28 (LightMask 0x4b3050, second round, nothing replaced)

28 more forms of the flag-4 loop without goto. Fall-through, `continue` instead of `break`, a `lit` flag set in a switch, or `break` out of the switch to one `mask |= bit` behind it: all 992 bytes, 31 lines. The flag with
if / else if on kind: 996 bytes, 33 lines (`cmp eax,1` / `cmp eax,2` instead of the two `dec`). The flag as a bit mask (`mask |= hit`): 1005. An inline function that returns whether the light reaches the sphere: 1047.
In every form with one shared `mask |= bit` it stands behind the cone test; the original has it in front.

## Notes moved from the source (2027-01-01)

### SceneNode::SceneNode, 0x4b2830

Evidence: ev_10517f3127cb2180a7660aaf933f4be1b46ec86260f54c5ed748a4e00f32acbc
Member layout follows the five EH unwind states.

### SceneNode, the unit of the functions after CheckTriangles

From here on also the same object of the original (no ctype guard between them).

### SceneNode::LightMask, 0x4b3050

Why it matches: VC6 ranks register candidates by their reference counts before it merges
identical tails. The original's mask is the one that loses (stack slot, `or [esp+0x10],edi`), `end` takes ebx and node->id is hoisted
into ebp; with six `mask |= bit` statements (the flag-4 loop's case 1 is merged into the inner-sphere one only later) mask wins
ebx. Five statements flip the choice. Three fakematch pieces get there with the original's code layout: (1) `end` is not a local, the loop
condition reads ctx->specials.m_end (a CSE'd temp that outranks mask); (2) in the flag-4 loop kind 1 jumps into the inner-sphere
`mask |= bit` (goto hit; d/distSq/reach declared above so the jump skips no initialiser); (3) the dispatch is `k = kind - 1; if (k == 0)
goto hit; switch (k) { case 1: }`, which gives the original's dec/je/dec/jne (a switch on kind with `case 1: goto hit` instead makes VC6 merge the
inner-sphere and cone `or` blocks, one `or` short).

## 2027-01-01 (LightMask 0x4b3050, third round, nothing replaced)

1200 forms of the flag-4 loop without goto (switch, if chains, both case orders, early exits, both orders of the sphere test): none is exact, the nearest are 5
bytes shorter.

## 2027-01-02 (LightMask 0x4b3050, nothing replaced)

About 8,000 forms. The flag-4 loop as a plain `switch (s->kind)` with `mask |= bit; break;` under case 1 has the original's layout: the two `or`s merge. What
differs is the register of `mask`: with six `mask |= bit` statements in the function it is ranked before the two light mask locals and takes their register,
with five it goes to the stack as in the original. With the first loop plain and one shared `mask |= bit` in the second loop the first loop is exact, but the
second then lacks one `or; jmp` (14 instructions, 5 bytes short). The loop condition on `m_end` is ordinary code.

## 2027-01-02 (LightMask 0x4b3050, four tags retired)

Replaced: one `it` and one `bit` declared above both branches, `int k = s->kind - 1`, `goto hit` into the sphere test, and `d`, `distSq`, `reach` declared
above the goto. Each branch of `flags & 4` now has its own `bit` and its own loop variable, and the first loop is a plain switch on the kind with six
`mask |= bit` statements. Cause: `it` and `bit` shared by the two loops change the register ranking; that is what the goto and the five statements made up for. With the shared variables the plain switch is 685 to 852 bytes off.

1.00 (0x4aec30, 560 bytes) has no cone test in the first loop (only the sign of the distance along the light's axis), and a second loop that compares the distance
with `s->ownBounds.radius + ownBounds.originRadius`. Built that way it is 45 lines off with variables per branch and 78 with shared ones. 1.00 itself
loads the list and sets `bit` in each branch separately.
