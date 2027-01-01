# Attempt history: src/col_holder.cpp

## Notes moved from the source (2027-01-01)

### unit borders

0x41b7f0..0x41b9e0, the TU between the ctype<wchar_t>::id pairs 0x41b7c0 and 0x41b9f0: ColHolder, up to ColHolder::Update 0x41b9e0; the CarBody code
0x41ba30.. is the next TU.

### ColHolder::ColHolder (0x41b7f0)

FUNCTION: RALLYTROPHY 0x41b7f0
ColHolder derives from ColPtr, whose inline constructor clears the flag: the flag store then precedes the
EH state-0 store (base constructed) as in the original. A ColPtr member with flag(0) in the init list cannot.
