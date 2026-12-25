# Attempt history: src/wheel_spray.cpp (formerly src/unk_477370.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x477b90 `void WheelSpray::SpawnCore(float scale, float age)`

2026-12-04 rung 0: fixed 1 relocation target (1/637.5 constant was 1 ulp high: 0.0015686274f)
Emits one particle with a probability from the body speed and the two slips.
