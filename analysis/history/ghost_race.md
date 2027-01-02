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

## 2027-01-01 (tools/search.py, nothing replaced)

UpdateStandings 0x48fb10: 5,200 generated forms, none exact (18 bytes at best). Exact with an inline accessor in RecordTable, `RecordEntry* BestRecord(int rally,
int stage) { return GetStageRecord(rally, stage, 0, 0); }`, but the other callers with (.., 0, 0) differ with it (0x4866b0, 0x487e00, 0x442b20), so it would have
one user.

## GhostRace::UpdateStandings 0x48fb10, 2027-01-02 (tag stays)

Exact only with a pointer or reference to the record table. An accessor Game::GetRecords() (pointer or reference) gives 472 bytes instead of 471 as the plain member
does, and HighScoreMenu::DrawRanking 0x42ddc0 is not exact with it (1062 bytes). A local for `g_game`: 18 bytes.
