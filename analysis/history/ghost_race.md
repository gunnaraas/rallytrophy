# Attempt history: src/ghost_race.cpp

Moved from the source on 2026-12-25 (iteration 363); plainer spellings with the same bytes; the old lines of each place (commit d639a041):

```cpp
    Player* local = m_localPlayer;
    int split = local->splitsPassed;
```

## GhostRace::UpdateStandings 0x48fb10 (2026-12-28, tag kept)

A pointer or reference to `g_game->records` read first is what is needed; `record` is not. Direct use (54 lines), a local for `g_game` (14) and an
inline accessor returning `&records` (472 bytes for 471) differ.

## Notes moved from the source (2027-01-01)

### GhostRace::UpdateStandings, 0x48fb10

The rank search is driven by rank itself (`rank - 1 < count`, `g_sortedPlayers[rank - 1]`): the zero-based index is then
a derived induction variable, set up after the count test and stepped after the pointer, as in the original.
