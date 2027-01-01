# Attempt history: src/file.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4a6090 `void File::Refill()`

2026-12-04: matched by indexing the window/packed buffers (buf[i], pk[i] with start + i) instead of walking a
pointer, byte temp before the xor, and m_position += count last. Earlier note: XOR loops were scheduled differently.
original: FUN_004a6090
Refills the 8 KiB window, either straight from the stream or through zlib.

## 0x4a5d00 `void File::Close()`

original: FUN_004a5d00
Was: Same instructions and size (241); only ebx/ebp are swapped (original keeps npos in ebp, the name in ebx).
2026-12-03: ~25 helper/caller variants (count uses, n/ptr temps, compare forms, explicit npos, reorder) all stay at 17 differing bytes; also ptr[n] store is [esi+edx] vs original [edx+esi].
2026-12-04 (rung 7): ~35 more (FileNameString* local/this+4 views, count as local/param, file-local Er helper with p0/len-local/!=0 tails, stream local, m_size first) all 17 bytes or worse.
2026-12-04 (rung 10): exact with the real std::string member, m_name.resize(0) (expands to erase(0) with _Tidy/_Grow/_Eos out of line), instead of the EraseFileName hand twin.

## Notes moved from the source (2027-01-01)

### File: translation unit (0x4a4b10..0x4a63b0)

```
// One TU: File (0x4a4d40..), the archive cache (0x4a4b10, 0x4a5430..) and File::Reset 0x4a4e60 interleave in the original (0x4a4b10..0x4a63b0).
```

### File::OpenArchiveEntry

```
// Why it matches: single exit (`if (mode & 1) {..}`, `return result;` at the end) plus a second `return result;` closing the
// probe branch (fakematch): an exit inside ebx's live region makes VC6 save ebx in the prologue with one shared epilogue.
```

### File::Close 0x4a4e60 area, m_name

```
// m_name is the real std::string member; resize(0) expands to erase(0) with _Tidy/_Grow/_Eos out of line.
```

### File::Refill

```
// Index the window/packed buffers (buf[i], pk[i] with start + i); m_position += count goes last.
```
