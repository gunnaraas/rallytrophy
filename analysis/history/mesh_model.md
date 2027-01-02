# Attempt history: src/mesh_model.cpp (formerly src/unk_4b8b10.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b8c30 `void MeshModel::ComputeBoundsAndSphere()`

Was: 529/529 bytes, one instruction displaced: the original moves the saved control word into ebp after the three min
stores, VC6 does it right after the call. Tried 2026-12-03: decl orders of cw/min/max/dist, int vs unsigned, split
declare/assign, copy local: no change (only worse).
2026-12-04 (rung 7): ~35 more variants, no gain (26 bytes): cw declared after min/max/maxDistSq (call moves after stores, 37-448 bytes), const/int/register/short cw, comma-style, sphere hoisted, per-member min/max inits, left-counter loop.
2026-12-04 (rung 10): exact. The control word is an unsigned short, as model_triangle_cache.cpp defines the pair (fstcw/fldcw on a 16-bit local); with the 16-bit return, local and parameter VC6 copies ax to ebp after the min stores. Swept return x local x parameter types (48 builds): every all-16-bit combination is exact, any int in the chain is not.
Axis-aligned bounds, radius around the origin and the bounding sphere of all chunk vertices.

## 0x4b91c0 `void MeshModel::SetDeformSource(MeshModel* other)`

MATCH 2026-11-13 (was 124 insns differ): the first throw's string copy stays out of line and the second expands only
because one discarded inline call (BudgetId) ends the function (inline budget is spent from the last statement back);
ScenePoint operator= copies for posA/posB/nrmA/nrmB give the original's d / d+0x14 induction pair and store order;
d read before sa/sb; loop counter incremented last in the for-increment list.
original: FUN_004b91c0

## 0x4b95b0 `void MeshModel::Refresh()`

logic complete; float/int fast-rsqrt and Vec scale temporaries differ in codegen
original: FUN_004b95b0
Tried 2026-10-31: scale temps as a POD hidden-result call (no EH frame, matches stack size 0x48 and call shapes) + per-use d->vertex reloads; 106->~40 insns differ. Left: deform[i] pointer reuse at loop top (orig esi/ebx split), fadd operand order of the nrmB add, fst vs fstp+fld of z and x*x+y*y+z*z load order.
Tried 2026-10-31 night (re-pass): slot pointer `pl=&deform[i]` with count via (*pl)->count and temp-ordered nrmB x add 23->19 insns; left: orig loads l before lea of slot (esi/ebx pair), fstp+fld reload of n[2] and x*x+y*y+z*z load order; ~25 more variants (volatile slot/l reads, count-first, temp orders, volatile n[2], q chains) were no better.
Pass 2026-11-15 (r17): n[] normal read via `nn = &d->vertex->position.x + 3` (not CSE'd with the RV store) + one-expression x*x+y*y+z*z + `RV->n[0] += pt4->x`: 21 -> 12 insns, 473 -> 476 bytes. Left: l loaded before lea of slot (esi/ebx), count before dirty store; ~20 pl/l/count orderings (double deform[i], int dt, n first) all worse.
Match 2026-11-25 (from PR #88, ODanielCosta): independent deform[i] reads defer the slot LEA until after the dirty test; the n[0] snapshot restores the original x87 load order.
2026-11-18: real-vector double deform[i] / begin()[i] / *(begin()+i) / int dd=l->dirty / int c=count forms (~20) all worse (37-41 insdiff vs 11): any separate l=deform[i] flips edi/ebx (begin/i/dirty regs) globally.

## SetDeformSource: the string stand-in DefStr (retired in iteration 262, tag with it)

Moved from the source on 2026-12-25 (iteration 358).

```
// 2026-12-17 (iteration 262): DefStr retired: SetDeformSource's two messages are real std::string temporaries (the first one's
// assign stays out of line and the second expands _Grow / _Eos by the inline budget, as DefStr's two constructors modelled by hand).
// Old text:
#if 0
// 2026-12-15 (iteration 223): fakematch: std::string stand-in — pins VC6's inline/call choice for basic_string
// members in its users (analysis/leads/string_standins_222.md); convert per function once the rest of the function is real.
// 2026-12-17 (iteration 261): the allocator/ptr/len/res members and the destructor's TidyIn are the shared XStringRep
// (include/xstring_rep.h); the destructor is <xstring>'s `~basic_string() {_Tidy(true); }` shape instead of the real
// destructor called through a cast.
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old lines:
struct DefStr {                            // std::string(const char*) as the original expands it: Tidy(false); assign(s, strlen(s))
    std::allocator<char> alloc;
    char* ptr;
    unsigned int len;
    unsigned int res;
#endif
struct DefStr : XStringRep {               // std::string(const char*) as the original expands it: Tidy(false); assign(s, strlen(s))
    void Tidy(bool built);                              // 0x402700
    void AssignCall(const char* s, unsigned int n);     // 0x404ba0
    bool Grow(unsigned int n, bool trim);               // 0x402980
    void Eos(unsigned int n);                           // 0x402960
#if 0 // 2026-12-17 (iteration 261): XStringRep base. Old line:
    DefStr(const char* s, char, const std::allocator<char>& al = std::allocator<char>()) : alloc(al)
#endif
    DefStr(const char* s, char, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al)
    {
        Tidy(false);
        unsigned int n = strlen(s);
        if (Grow(n, true)) {
            std::char_traits<char>::copy(ptr, s, n);
            Eos(n);
        }
    }
#if 0 // 2026-12-17 (iteration 261): XStringRep base, xstring's destructor shape. Old lines:
    DefStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : alloc(al) { Tidy(false); AssignCall(s, strlen(s)); }
    ~DefStr() { std::string* p = (std::string*)this; p->~basic_string(); }
#endif
    DefStr(const char* s, const std::allocator<char>& al = std::allocator<char>()) : XStringRep(al) { Tidy(false); AssignCall(s, strlen(s)); }
    ~DefStr() { TidyIn(true); }
};
#endif
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4b99c0: "GetDeformationData: %i vertices"
- 0x4b9a60: "Model::SetDeformationData() failed because vertex counts differ"

Load 0x4b9a60: 1.00 returns early when the counts differ, with the log.

## Notes moved from the source (2027-01-01)

### IntVec::Resize 0x4b83a0

```
// Map: analysis/range-4b7a40.md. IntVec::Resize 0x4b83a0 in front is a vector<int>::resize instance (COMDAT) of the TU before
// (0x4b79f1..0x4b85b0, pair 0x4b8590).
```

### Find and Push

```
// LEAD (2026-12-25, iteration 350): Find and Push take a const Vec3&: every caller (src/car.cpp, src/car_damage.cpp) passes the x of a Vec3.
```

### MeshModel::ComputeBounds 0x4b8b10

```
// The Vec3 min/max locals with whole-point stores (min = minP, max = maxP) give the original's extra frame slot and fstp order.
```

### MeshModel::ComputeBoundsAndSphere

```
// The control word is an unsigned short (16-bit return, local and parameter); any int in the chain breaks the match.
```

### MeshModel::SetDeformSource

```
// The first throw's string copy stays out of line and the second expands (by the inline budget alone); d is read before sa/sb;
// the loop counter is incremented last in the for-increment list.
```

### MeshModel::Refresh

```
// Independent deform[i] reads defer the slot LEA until after the upToDate test; the Vec3 operators with `normal *= inv` give the
// original x87 load order.
                    // Whole-vector operators, exact together with `normal *= inv`.
```

## 2027-01-02: MeshModel::Scale 0x4b8ee0

The three products per component, twice, are `v->position *= s;` and `*p *= s;` with the operator of include/vec3_scale.h. Same bytes.
