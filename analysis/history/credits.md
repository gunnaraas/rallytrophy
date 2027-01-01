# Attempt history: src/credits.cpp (formerly src/unk_425d80.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x425e50 `void __fastcall FUN_00425e50(MenuGame* game)`

2026-12-04 rung 0: fixed 6 relocation targets (operand order of the scroll position, x and line step; local-then-compound-assign form)
Matched 2026-11-15: the ring index is computed into a local first (`int idx = (slot + 1) % 25;`), then the
store reads `DAT_005089b0[DAT_005089a8++]`; that statement order gives the `mov eax,ecx` copy of the held a8.
The font string at 0x4f6940 is a guess (not read from rdata).

Moved from the source on 2026-12-25 (iteration 361); plainer spellings with the same bytes; the old lines of each place:

```cpp
            double pos = head >= 25.0f ? head - 25.0f : head;
```

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x4263f0: "[%i] %s"

## Notes moved from the source (2027-01-01)

### g_creditLines and the other credit globals (0x5089b0)

0x5089b0: vector of credit lines (allocator byte, start, finish, end of storage)
RunCredits is exact with g_creditLines.resize(0) when the input is cleared by an inline function (ClearInput, inferred):
one inline site after the resize.
The definitions without initialiser are in the original's order: with a precompiled header the compiler lays them out
from the last to the first. g_creditText has 512 bytes: nothing else uses the second half.
