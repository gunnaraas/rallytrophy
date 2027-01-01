# Attempt history: src/menu_screen.cpp

Moved from the source on 2026-12-25 (iteration 361); an unused helper, no caller left.

```cpp
static inline void ClampPlay(MenuScreen* g, int* value, int delta, int lo, int hi)
{
    int result;
    result = (*value += delta);
    if (result < lo) {
        *value = lo;
        g->m_game->Play(3);
    } else if (result > hi) {
        *value = hi;
        g->m_game->Play(3);
    } else {
        g->m_game->Play(0);
    }
}
```

## Notes moved from the source (2027-01-01)

### TextColors 0x437ea0

```text
Static colours (original: 0x437ea0-0x4381b4): ten colour objects with an inline constructor and an empty destructor. Each
gives four `_$E` COMDATs (initialiser, constructor, atexit registration, guarded destructor thunk). They are the static data
members of TextColors (include/text_colors.h): their guard bits share the bytes 0x508be4/0x508be5 and the destructor thunks
set them. The original has the two guard bytes behind all ten colours, ours stand between them. Tested with small sources:
the compiler does that when a function in front of these lines names the colours in this order; no such function is in the
image (the linker dropped it, or it was inline), so the difference stays.
```

### MenuScreen::Toggle 0x438ca0

```text
Lever: single combined conditions on a local copy of *value (nested ifs gave 84 bytes).
Evidence: ev_2ab283cfb89f84060c770854ed06878ade9425b940cbb1b45f575886fa0a0e38
Flips a 0/1 option: delta < 0 switches it off, delta > 0 on; anything else plays the limit sound.
```
