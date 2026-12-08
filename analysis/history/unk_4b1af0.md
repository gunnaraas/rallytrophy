# Attempt history: src/unk_4b1af0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4b1ec0 `void ModelFile::ReadBatchSmall(File* file, ModelOut* out)`

Matched 2026-11-11. What it took: record temp sized to the record (TmpN<9>), vertex cursor based at word 5,
explicit `if (n > 0)` guards on both loops, all three index stores volatile with p++ after the first two, and
the first index read into an unsigned short before the third p++ (the other two compared through volatile
int reads). The volatile casts only steer scheduling; the original source form is unknown.
