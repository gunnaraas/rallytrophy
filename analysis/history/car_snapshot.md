# Attempt history: src/car_snapshot.cpp

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x46bc90: "make snapshot: %i", "front left[%i]: %i", "front right[%i]: %i"
- 0x46be50: "restore snapshot: %i", "win f: %i", "win b: %i"
