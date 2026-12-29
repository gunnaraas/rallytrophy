// The x87 control word helpers (0x4a7d30..0x4a7da0, src/fpu_control.cpp).
#ifndef FPU_CONTROL_H
#define FPU_CONTROL_H
unsigned short __stdcall SaveFpuControlWord(void); // 0x4a7d30: forces round-to-nearest and 24-bit precision, returns the old word
// Bits 8-9 = 00 is 24-bit precision (11 would be 64-bit). docs/behaviour/determinism.md.
void SetFpuControlWord(unsigned short control);    // 0x4a7d90
unsigned short GetFpuControlWord(void);            // 0x4a7da0: returns the current word and loads the one the first Save call saw
extern unsigned int g_reciprocalSqrtTable[4096];   // 1 / sqrt(x): exponent delta | mantissa [0x573bc0]
#endif
