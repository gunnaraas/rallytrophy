
## Game::ShowCountryVideo 0x4526e0 (2026-12-28, tag kept)

`float y2 = g_screenScale.y * 465.0;` (double constant) has the right size and 21 differing bytes; no order of the four
declarations is exact. `Vec2` positions give 1048 to 1074 bytes for 1040.

## Notes moved from the source (2027-01-01)

### Game::ShowCountryVideo (0x4526e0)

A volatile store through y2's address keeps the final caption-coordinate
store ahead of the first PumpMessages(0) argument push without changing y2's type or the function's frame.

## Game::ShowCountryVideo 0x4526e0, 2027-01-01

240 forms of the loop, `skip` / `first` and `y2`, and 700 mixes of the lines before the loop: 21 bytes at best without the volatile store.

## 0x4526e0 `Game::ShowCountryVideo`: compared with the 1.00 build

2027-01-02: The 1.00 source is ours with three arguments for LoadingScreen. The volatile store then gives the same code; a plain store is 11 lines off in both builds.
