# Attempt history: src/md5_transform.c

Moved verbatim from the source comments of functions that are now exact.

## 0x47fd00 `void MD5Transform(UINT4 state[4], const unsigned char block[64])`

```
__declspec(naked)
// Exact PE-byte transcription; behavior is summarized in range-47c460.md.
// 2026-12-14 (iteration 157, rung 3b, 1 compile): replaced the _emit transcription with the plain RFC 1321 body (Decode, 64 FF/GG/HH/II rounds, state += regs, MD5_memset(x)); byte-exact first try, naked removed.
// 2026-12-14 merge review: the 2250-byte _emit dump (counted as inline assembly to convert) is gone; renamed FUN_0047fd00 -> MD5Transform (RFC name; callers in md5c.c updated).
```
