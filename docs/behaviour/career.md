# Championship, service and records

What happens around the races. The races themselves: [race-rules.md](race-rules.md). Files: [career.md](../formats/career.md) (unlock state, car masks), [savegame.md](../formats/savegame.md),
[highscores.md](../formats/highscores.md), [config-keys.md](../formats/config-keys.md). "Shipped" values are from the files of the CD (version 1.00). Main source: `Game::StartRace` and `Game::RunArcade` in [game.cpp](../../src/game.cpp).

## Structure

There are no seasons. A championship is all rallies of its level, once, in fixed order: 1 Russia, 2 Kenya, 3 Finland, 4 Sweden, 5 Switzerland.

| | Championship | Single rally | Single stage | Time trial |
|---|---|---|---|---|
| Rallies | all of the level | the chosen one | - | - |
| Stages | all of the level | all of the level | one | one |
| Opponents | 20 competitors in all | the same | the same | none |
| Points, awards, game over, victory video | yes | no | no | no |
| After the end | next rally | menu | the same stage again, until quit | the same |

Number of rallies (`TrackSelectMenu::GetRallyCount` in [track_select_menu.cpp](../../src/track_select_menu.cpp)) and of stages (`info.ini` of each track, shipped values):

| | Novice | Intermediate | Expert |
|---|---|---|---|
| Rallies, career | 4 | 5 | 5 |
| Rallies, arcade | 3 | 4 | 5 |
| Stages in Russia, Kenya, Finland, Sweden, Switzerland | 4, 3, 3, 2, - | 6, 5, 5, 3, 3 | 8, 6, 6, 6, 6 |
| Arcade stages | 2 per rally | 2 | 2 |

A level always takes the first stages of a rally. The arcade stages are separate ones, from `FirstArcadeStage` on (9 in Russia, else 7).

## Competitors

- **Career:** 1 to 6 local players take turns on one computer. Computer opponents fill up to 20: `20 - players`, from `data/settings/cpu01.ini` on. They exist as results only.
  Name, flag and car model come from the file; the car depends on the level.
- **FTC race** (`ftcRace`): one local player with an even car model. The opponents then use the `CarModelFTC...` keys and the `CPUFTCSplit...` times.
- **Arcade:** the player and five computer cars that really drive ([ai.md](ai.md)). Names and cars are the tables `g_opponents` and `g_opponentCarModels` in game.cpp. Car models by level:

  | Novice | Intermediate | Expert |
  |---|---|---|
  | 1, 3, 7, 5, 1 | 3, 9, 15, 17, 13 | 21, 19, 17, 11, 13 |

### Computed times

`Player::SimulateStageTimes` in [player.cpp](../../src/player.cpp), before the stage is driven, for each of the 10 splits:

    base   = CPUSplit<i>.{x, y, z} * 1000            novice, intermediate, expert; ms
    spread = base * CPUGaps<level>                   shipped: 0.15 for all levels
    t      = base + spread * (1 - Rate / 100) + r * spread * Errors / 100          r = (rand() & 1023) / 1023
    if (rand() & 16383) < round(Fatals * 163.84):  t += rand() & 4095
    split  = round(t), then down to a multiple of 10; added to the split before

`Rate` is the value of the driver for this rally and stage, `Errors` and `Fatals` are per rally, all in percent. Shipped ranges: Rate 0 to 100, Errors 9.4 to 32.4, Fatals 1.1 to 13.1.
So a driver is never faster than the sum of the `CPUSplit` values (Russia stage 1: 180, 159 and 145 s), apart from the rounding. The player's own times have no influence. The times
are drawn when the stage is loaded, and in a single stage again at every restart. With several local players all race against the same times.

## Points

After the last stage of a championship rally (`RaceMode::PointsScreen`): places 1 to 6 of the rally get **10, 6, 4, 3, 2, 1** points (`g_championshipPoints`,
[race_mode.cpp](../../src/race_mode.cpp)). The rally is ranked by total time. There are no points for single stages.

Ties in time and in points are broken by `strcmp` of the names, so capital letters come before small ones and nobody shares a place. In a tie the first name gets the higher points.

## Awards, game over and unlocking

After the replay of the last stage of a rally, championship only, not in network games (state 2 in `RaceSession::RaceLoop`, [race_session.cpp](../../src/race_session.cpp)). `place` = place in this rally, `rank` = place in the championship;
with several local players the best one counts.

- **Not qualified:** `place` worse than 6 (arcade: 3) means game over, if `qualifyRequired` is 1 (the default; a cheat name switches it). The menu then offers only restart and quit.
- **Broken car:** also game over, see [race-rules.md](race-rules.md).
- **Awards screen:** after each rally but the last: won the rally, or top 6 (arcade: top 3) of it. After the last rally only the championship counts: won, or the top 3 (intermediate) or 6 (expert), arcade top 2 or 3.
  Also a bonus car and the opening of the expert level. After the last rally the screen is left out if none of this applies.
- **Victory video** after the last rally if the best local rank is 1.

At the end of the **last** rally:

| Rank needed | Novice | Intermediate | Expert |
|---|---|---|---|
| Bonus car, career | 1 | 1 to 3 | 1 to 6 |
| Bonus car, arcade | 1 | 1 to 2 | 1 to 3 |

The bonus car is the FTC version (even model number) of the car just driven ([bonus_cars.cpp](../../src/bonus_cars.cpp)). It opens for career or arcade separately. The **expert level** opens after an
intermediate championship: in the career if the place in the last rally is 1 to 6, in arcade whatever the rank, but only after a qualified last rally. The career
gives the bonus car before it tests the qualification, so a rank that is good enough counts even when the last rally ends in game over; then no awards screen is shown.

| Unlocked by | What |
|---|---|
| finishing a stage in any mode except network | the highest rally and stage reached, separately for career and arcade (`RecordStageProgress`) |
| loading a saved championship | all stages of the rallies before the saved one; if the saved stage is not the first of its rally, also that rally and the stages up to the saved one |

These limits apply only to single rally (number of rallies), single stage and time trial (rallies and stages). A new profile has rally 1 with 4 stages, arcade rally 1 with 2 stages, all odd car models, no
expert level. A network game offers everything.

Cars offered: the unlocked ones that are also allowed at the level: novice models 1 to 8, intermediate 1 to 10 and 13 to 18, expert all; a time trial uses the intermediate set until expert is open. Odd models that
are not allowed are shown as locked, even ones are left out ([car_select_menu.cpp](../../src/car_select_menu.cpp)).

## Order of one rally

    start of a rally: results of the rally cleared, cars repaired, tyres for the first stage, points and rank remembered
    championship: country video
    for every two stages (the last block may have one):
        snapshot 2 of the cars
        service, one local player after the other
        drive the one or two stages; damage and setup are carried over
    championship: points, awards

There is no service between the two stages of a block. **Restart** goes back to the first stage of the rally: points and rank as at its start, setup from snapshot 2, everything repaired, tyres for the
first stage.

Tyres preselected for a stage: `g_tyreDynamicsIds` (race_mode.cpp), by rally and stage. In arcade the tyres are fixed: `g_arcadeTyreDynamics` (game.cpp) = 1, 1 / 1, 3 / 0, 0 / 4, 4 / 1, 1. The
number is that of the dynamics file ([config-keys.md](../formats/config-keys.md)).

## Service

[service_menu.cpp](../../src/service_menu.cpp). Each player has **60 minutes** (`totalTime`) per service. The costs are in `data/menu/repairtimes.ini`; shipped values in minutes:

| Setup | Tyres | Gearbox | Suspension | Brake balance | Steering | |
|---|---|---|---|---|---|---|
| | 10 | 15 | 10 | 10 | 10 | |
| **Repair** | **Body, gearbox** | **Engine** | **Drive shaft** | **Brakes** | **Suspension (wheels)** | **Steering** |
| | 20, 15 | 25 | 25 | 10 | 20 | 20 |

- Each setup has five steps, 0 to 4. A change costs its time once, whatever the size; going back to the old value gives the time back.
- A repair is always complete (damage to 0). It can be chosen if the part is damaged and enough time is left.
- Damage below 0.01 counts as 0, above 0.95 it is shown as 0.95 (only shown; the car keeps its value). The damage picture changes above 0.33 and 0.66.
- Everything is applied when the player continues to the stage, and nothing if the player quits. Time left over is lost, and the service has no effect on the race time.
- No repair in single stage, time trial and offline arcade, and in network games without damage. No setup changes in offline arcade.
- Displayed stage data have two known faults: see the quirks in [config-keys.md](../formats/config-keys.md).

What damage does to the car: [car-physics.md](car-physics.md).

## Saving

- **Championship:** only from the service menu, offline, 8 slots for career and 8 for arcade. Saved are rally, stage, level, and for each player results, points, place, rank and the values at the start of the rally;
  in the career also snapshot 2 of the local cars (setup, damage, bent meshes). Snapshot 2 is taken **before** the service, so repairs and setup chosen in the same visit are not in the file.
- After loading, the career goes on with the service at the saved stage; a restart then goes back to stage 1 of the rally. Arcade has one service per rally, so it goes on
  with the first arcade stage of the saved rally.
- **Relay race** (`/r`): `savegame/relay.sav` is written after each service and after each second stage that was finished, and loaded at the next start.
- **Options and unlocks:** `data/options.cfg`, when career, arcade or replays are chosen in the main menu, and at the end of the program.

## Records

[record_table.cpp](../../src/record_table.cpp), ten places per list, one list for all cars and one per car model.

| List | Filled | Compared by |
|---|---|---|
| Stage | after each stage outside arcade, all modes | split 10 |
| Arcade stage | after each arcade race, every lap by itself | lap time |
| Whole rally, per level (network: expert) | after the last stage of a single rally or championship rally, not arcade, if all stages were finished | sum of the stage times |

A new time must be **faster** than the one it pushes down; with equal times the older one stays ahead. A new first place outside arcade also saves the replay that the time trial uses as ghost. Nothing is recorded if a
checksum of the car or tyre files was wrong (`dataCorrupted`). In a network game the finished times of the other players are entered as well. An empty list has 6:00.00 for stages and one hour for rallies.
With `/s` the same entries also go to `sessionscores.hs`, which is deleted at each start.

## Cheats

`PlayerNameMenu::CheckCheatName` in [player_name_menu.cpp](../../src/player_name_menu.cpp): as a player name, `KALJAKOPPA` opens all cars, stages and the expert levels; `QUALIFY` switches the qualification rule.
