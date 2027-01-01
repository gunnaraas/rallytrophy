# Attempt history: src/dxguid.cpp

## Notes moved from the source (2027-01-01)

### origin of the GUIDs

The GUIDs of the DirectX 8 SDK the game uses, names and values as in dplay8.h and dinput8.h. Not a unit of the game: the original has exactly
the ones it uses, in one piece (0x4e27d0..0x4e292f, .rdata) between the constants of ai_obstacles.cpp and model_triangle_cache.cpp, where the
linker put the other libraries too (0x4a4b00). So they are probably members of dxguid.lib of that SDK, which the toolchain has only in an older
version without them (a guess).
