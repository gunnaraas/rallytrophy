# Attempt history: src/file_archive.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4a4c90 `void Generated_4a4c90();`

Generated vector destructor thunk. Was 37 bytes (dead stack slot for the empty _Destroy) while the vector had
external linkage; a file-static vector gives the original's 32 bytes. 2026-12-04: matched by making it static.
SYMBOL: _$E35
