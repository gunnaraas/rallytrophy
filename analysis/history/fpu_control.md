# Attempt history: src/fpu_control.cpp

## Notes moved from the source (2027-01-01)

### SaveFpuControlWord (0x4a7d30)

Why it matches: the original builds the forced control word in one hand-written asm block (mov ax,control; and/or/and; mov forced,ax;
fldcw forced) with C-style tests on the stack word, and returns it as a 16-bit value (mov ax,cx).
