# Attempt history: src/car_render.cpp (formerly src/unk_469630.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x469a20 `void Car::EmitEffects(float a, float b, float c)`

2026-11-16: wheel and surface walked as two explicit cursors (`i++, sp++, w++`) matches; the wheel loop is the same, cursors replace [i] indexing.
Per-frame particle emission of a car: exhaust smoke, spray/debris from the body, and the dust, smoke and
spray of each wheel that touches a surface with effects.

## 0x46a000 `void Car::UpdateTyreTracks()`

Was: NONMATCHING, 511 vs 511 bytes. Identical except register choice: the original keeps the wheel pointer in ecx/memory and uses ebx for
the track-id test, the compiler here promotes the wheel pointer to ebx. A per-iteration EmitWheel* alias raises
the diff 55→62; an offset alias based at wheel.position expands it to 348; a volatile pointer object gives 523/384.
All three probes were reverted.
Tried 2026-10-30 night: 17 variants (mark declared/hoisted/split/unsigned/volatile, surf inlined, i declared outside, !! and !(>=) forms, mark reused in the call); all stay at 35 insns or worsen; still differs: wheel pointer takes ebx instead of the track-id test value (original ebx=mark, ecx=wheel) and VC6 gives no source-level handle on that.
Tried 2026-10-31 re-pass: 22 more variants (mark before contact test, nested ifs, continue-form, tm pointer, volatile contact/surf/mark/trackMark reads, unsigned char mark, operand-order flips, mark in final call, i outside); all stay at 35 insns (best 34, bytes worse); still differs: original ebx=mark, ecx=wheel cursor, ours promotes the wheel cursor to ebx.
2026-11-16 pass: 17 more variants (mark/surf decl order and nesting, mark in final call, register mark, slip via char offset/reference, in via byte offset, (int)contact, !=0 forms, i outside, brace forms); all 55 bytes / 35 insns or worse (reference slip 22 insns but 513 bytes; dropping surf 45). Remaining: only the ebx allocation (original keeps no loop variable in ebx; ours promotes the wheel cursor).
2026-11-16 pass 2: slip as const float&/float* (ref, *sp, in[0xa0], loop-top decl, !(>=), (void)slip) frees ebx (insn diff 35 -> 22) but reloads slip twice (fld+fcomp, fld) and hoists &slip: 513 bytes, 372 differ; none reach 511.
2026-11-18: ~38 more forms (pos at loop top gives ebx=mark/ecx=wheel like the original but hoists the EH state store to the loop top and drops the shared else tail: 500 bytes; pos after contact/mark tests, go-flag, nested ifs, wheel ref/ptr, contact local, surfaces/body cached, mark in call, nested/early mark) none better than 55 bytes at 511.
2026-12-04 rung 10: exact (55 -> 0). Early-continue form: each arm leaves the pos scope on its own (no scope-exit join
block after the two in-scope calls), so VC6 no longer splits the wheel cursor into ebx around the asm block; the
track id read into a local before the last call gives the original argument registers.
Stamps a tyre mark for each wheel on a marked surface whose slip exceeds 2.5, or ends its mark.

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            target->position.x = src->position.x;
            target->position.y = src->position.y;
            target->position.z = src->position.z;
// ----
                dir.x = body->workNormal.x;
                dir.y = body->workNormal.y;
                dir.z = body->workNormal.z;
                origin.x = body->workPos.x;
                origin.y = body->workPos.y;
                origin.z = body->workPos.z;
// ----
                float speed = (float)sqrt(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z);
// ----
        float speed = (float)sqrt(vel->x * vel->x + vel->y * vel->y + vel->z * vel->z) * 3.6f / overlaySpeedMax;
```

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
                const Vec3* vel = &body->vel;
// ----
                float speed = vel->Length()
// ----
        Vec3* vel = &body->vel;
        float speed = vel->Length()
```

## Notes moved from the source (2027-01-01)

### g_unreadHalf 0x4fdf2c

```
// 0x4fdf2c, nothing in the image reads it. It stands behind the data of car_sounds.cpp and outside the 8-byte alignment of
// drivetrain.cpp's, so it belongs to one of the three units between them (car_checkpoints, car_model_parts, this one); which one is a guess.
```

### Car::EmitEffects 0x469a20

```
// Wheel and surface walked as two explicit cursors (`i++, sp++, w++`).
                // Unwind map order: pos, vel2, vel (vel2 declared before vel, vel copy-constructed from body->vel).
                // origin is constructed before dir in the original (unwind states 3 / 4).
```

### Car::UpdateTyreTracks 0x46a000

```
// Early-continue form: each arm leaves the pos scope on its own; read the track id into a local before the last call.
```

### Car::DrawGauges 0x46a200

```
// Color is default-constructed (EH state 2) and assigned afterwards; Color color(0xffffffff) stores the
// value before the state byte.
```
