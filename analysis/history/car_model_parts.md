# Attempt history: src/car_model_parts.cpp (formerly src/unk_468c40.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x468c70 `void Car::FUN_00468c70(int a)`

Matched 2026-11-11: the visibility write goes through the inline SetVisible above; written out in place
(with or without a BYTE temp) the part pointer and `visible` swap edi/ebp.
The inverted `visible = 1` branch gives the target's `jne X; jmp end`, and direct list->data expressions
place the old-buffer argument after the rep movs.

## 0x4691e0 `void Car::SetCockpitView(int cockpit)`

2026-12-04: EXACT once the five flag bytes became embedded ModelPart members (cockpitFx0..4, flags at +0xc) reached through
ModelPart* locals: the middle three then compile to `or [mem],cl` (direct member access `v->cockpitFx1.flags` does not). Earlier: |=, x = x | 1, shared BYTE one, signed char fields, casts of BYTE members
(the compiler sees through those; it needs the member to be a ModelPart object).
original: FUN_004691e0
Evidence: ev_1d991568c7a83c95b1d5c586c6965d6bdba8cbe772e61940c40ab59c58b2061c.
Switches between the outside and the cockpit camera: re-parents the interior effects, picks the cockpit variants
of the 0x200c / 0x2048 effects and flips the cockpit bit of the part flags and the wheel flags.

## 0x4693a0 `void Car::FUN_004693a0(int mode)`

2026-12-03: b-first decl, o dropped/inlined into test, store order of unk98/advance, for(;a&&b;): all same 18 B.
Same size (543); restore branch and damaged-loop stores follow the target order. 18 register-assignment bytes remain.
Tried 2026-10-30 night: ~25 variants (a/b decl order, loop forms while/for/swapped cond, o declared late/hoisted/inlined, const locals for 1/2, volatile barriers); always 16-17 insns differ, original puts a=edx,b=esi,2=ebp,1=edi,o=ebp but we get a=esi,b=edi,2=edx,1=ebp.
Tried 2026-10-31 re-pass: 16 more (o decl early/late, for/while, b&&a cond, advance order, unk98 store moved, volatile on unk24/nodes1, two/one int locals) all 16-17 insns differ, pure regalloc a/b/2/1 rotation; permute.py -r 40 found no MATCH.
2026-11-15 tie-break study: 27 more (a/b def order, one/two consts, register hints, loop forms, tail order); none better, const locals grow to 547. Original ranks b>1>2/o>a (a lands in edx); ours a>b>1>2.
2026-11-16 const-weight pass: 13 more (cond order, o first/hoisted m,o, a/b load order, advance order, early next, b->data in test, for(;;) break, unk98 first) none better; same 18 bytes/17 insns.
2026-11-16 weight pass 2: 16 more (a pre-loop test, a split a0/a, do-while, early next, b break-in-loop, cond via break either order, o declared outside, b->data in test); none better (a2 while(b){if(!a)break;} gives 16 insns but 20 bytes).
2026-11-16 pass 3 (~45 compiles): kept while(b){if(!a)break;} (16 insns, 20 bytes, same size; was 17/18). Also none better: flat int stores for quads, shared a/b decls, early next, chained 1/2 stores, for(;;) breaks, a-first/b-first orders. Original ranks b>1>2>a; a stays above 2.
2026-11-16 pass 4 (~45 compiles): const locals one/two in all 24 def orders, duplicate stores, inline-helper stores (St4/St6/St7): zero effect (16 insns/20 bytes). Original tests a (nodes1) first and loads it first; `while(a){if(!b)break;}` with the else branch loading b first gives that shape but 17 insns/18 bytes (same rotation), so kept while(b){if(!a)break;}. With the else branch loading a first the nodes1 load is hoisted above the damaged test (537 bytes).
2026-11-18: a-driven loops (while(a){if(!b)break;}, for, if(a)do..while(a), a&&b) all worse (46-61 raw vs 34; b load hoisted above damaged test); a-first decl with while(b){if(!a)break;} stays 34.
2026-11-18 (lever8): A-driven while(a){if(!b)break;} works once the ELSE branch loads b then a (a-then-b there CSEs nodes1 above the damaged test: 537 bytes); now 543/18 bytes (was 20), 36 raw lines; ~20 more variants (if(a){while}, do-while, o first, next order, a?b:0) same 18; volatile still needed (40 bytes without).
2026-12-04: EXACT. Testing the alternate-blend flag as `o->unk9c & 0x4000` (byte test at +0x9d, as before) instead of ((BYTE*)o)[0x9d] & 0x40 settled the a/b/1/2 register order; ~35 compiles (helpers m/o, a/b, next-early, o placement all inert). Without the volatile the test hoists above the quad stores (26 B).

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    SceneNode* fx0 = &spray;
    SceneNode* fx1 = &tyreSmoke;
    SceneNode* fx2 = &dust;
    SceneNode* fx3 = &sparks;
    SceneNode* fx4 = &exhaust;
// ----
        fx0->flags |= 1;
        fx1->flags |= 1;
        fx2->flags |= 1;
        fx3->flags |= 1;
        fx4->flags |= 1;
// ----
        fx0->flags &= 0xfe;
        fx1->flags &= 0xfe;
        fx2->flags &= 0xfe;
        fx3->flags &= 0xfe;
        fx4->flags &= 0xfe;
// ----
// fakematch: 2026-12-25 (iteration 361, untagged until now): the helper is ours and used once; the same lines written out, as at the other parts, give 851 differing bytes.
```

## Notes moved from the source (2027-01-01)

### SetVisible

Two functions need it: with the flags written out 851 bytes of the drive light's function and 268 of SetCockpitView differ.

### Car::BuildVisibleParts, 0x468c70

The visibility write goes through the inline SetVisible; the inverted `visible = 1` branch gives `jne X; jmp end`.
Use direct list->data expressions so the old-buffer argument lands after the rep movs.

### Car::SetCockpitView, 0x4691e0

The five emitters are reached through SceneNode* locals (their flag bytes). Switches between the outside and the cockpit camera: takes the

### Car::SetTransparent, 0x4693a0

Test the alternate-blend flag as `orig->flags & 0x4000`: it settles the live/saved/1/2
register order.
Loop is `while(live){if(!saved)break;}` with the else branch loading saved then live.

### Car::SetTransparent, the colors

The four colours through Sprite::SetColor: its reference stores keep the flag words in place.
