# Attempt history: src/replay_race.cpp (formerly src/unk_48f130.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x48f500 `void RaceMode::FUN_0048f500()`

2026-12-04 rung 0: fixed 1 relocation target (5000.0f, not 1500.0f)
Players that have been flagged long enough and whose car is not in
contact with any other unflagged car are reset by FUN_00491110(0, 0).
