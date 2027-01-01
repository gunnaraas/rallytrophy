# Attempt history: src/bink_video.cpp (formerly src/unk_409690.cpp)

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x40a0f0 `void BinkVideo::Render(RenderDevice* device)`

Matched 2026-11-13: Color (not a local struct) + RaceDeviceSlots::DrawQuad by value puts -1 in edi; repeated w*0.5f / h*0.6666667f (CSE temps, no x/y locals); chained pos/uv stores.

## Log statements of the 1.00 build (2026-12-28)

1.00 calls its log at these places (tools/v100log.py; place and arguments read from its code); 1.01 emits nothing for them:

- 0x40a060: "bink::soundskips: %i", "bink::totaliomem: %i", "bink::highestio: %i"
- 0x40a4a0: "WARNING: video lagging"

The constructor 0x4097a0 has none: 1.00 has one switch case per format, each with its name. With the seven statements 2232 bytes instead of 2203, 1454 differ:
the first exception text's constructor has share 280 (3364 / 12 sites) and expands _Eos (it has 54 nodes left, needs 46). Tried: std::string or literal in
the throws, no local for the handle, the size, slot 0 or the surface, and pairs of these: at best 268. One more inline call, whichever, makes it exact:
RenderDevice::GetTextures() (beside GetWidth and GetHeight, and exact in the six files tried that read `textures`) works, but the declaration in rallytrophy.h
breaks SaveGame::LoadSlot (1220 bytes) and SetupDlgProc (1973 bytes), wherever it stands in the class. Not taken. "%s: preloaded %i bytes" of 1.00
belongs to a loader that 1.01 does not have.

## Notes moved from the source (2027-01-01)

### BinkVideo::BinkVideo (0x4097a0)

The 1.00 build has one case per format in the last switch and logs its name there ("rgb 555", "rgb 565", "rgb 888", "xrgb 8888", "argb 1555",
"argb 4444", "argb 8888" for 1 to 7). With these seven statements 1454 bytes differ: the inline budget grows and _Eos of the first exception text
is expanded. One more inline call after it (any accessor) would make both true; none is known.
