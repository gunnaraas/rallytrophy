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
