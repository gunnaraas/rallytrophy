# Attempt history: src/bink_video.cpp (formerly src/unk_409690.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x40a0f0 `void BinkVideo::Render(RenderDevice* device)`

Matched 2026-11-13: Color (not a local struct) + RaceDeviceSlots::DrawQuad by value puts -1 in edi; repeated w*0.5f / h*0.6666667f (CSE temps, no x/y locals); chained pos/uv stores.
