# The screen during a race

What is drawn over the picture, where, and how it is scaled. The meaning of the numbers (formulas of times, needles, distances, ranking) is in [race-rules.md](race-rules.md#what-the-screen-shows), the place in the frame in
[main-loop.md](main-loop.md#one-pass-of-racesessionraceloop). Marks as in [README.md](README.md#how-to-read-the-statements).

There is **no map** during a race. The track picture belongs to the menu before it ([track_select_menu.cpp](../../src/track_select_menu.cpp)).

## Scaling

All positions on this page are for a screen of 1024 x 768. The game multiplies x by `width / 1024` and y by `height / 768` (`g_screenScale`), each on its own, so on a wide screen everything becomes wider.
Texts are scaled in the same two directions. Exceptions are named below.

Everything is drawn with alpha blending 5/6, without depth and fog.

## Which parts are drawn

| Part | Function | Rally, time trial | Arcade | Network |
|---|---|---|---|---|
| Mirror | `Car::DrawMirror` | option | option | option |
| Dials and gear | `Car::DrawGauges` | yes | yes | yes |
| Pace note signs | `PaceNoteQueue::Draw` | option | option | option |
| Wrong way, damage | `DrawWrongWay`, `DrawCarMessage` | yes | yes | yes |
| Countdown | `DrawCountdown` | yes | yes | yes |
| Bar at the top right with the time | `DrawBars`, `DrawRaceTime` | yes | yes | yes |
| Distance to the finish | `DrawDistance` | yes | | rally |
| Lap | `DrawLapCounter` | | yes | arcade |
| Panel at the top left | `DrawBarsLeft` | standings (rally only) | lap times, position | standings, with signs for the connection |
| Split difference | `DrawSplitDelta` | yes | yes | yes |
| Names over the cars | `DrawNameTags` | option | option | option |

The three columns are `GhostRace::Draw` ([ghost_race.cpp](../../src/ghost_race.cpp)), `SingleRace::Draw` ([single_race.cpp](../../src/single_race.cpp)) and `NetRace::Draw` ([net_race.cpp](../../src/net_race.cpp)).
The parts themselves are methods of `RaceMode` ([race_mode.cpp](../../src/race_mode.cpp)) and `Car` ([car_render.cpp](../../src/car_render.cpp)).

In a replay only the names are drawn, and the replay bar below. After the end of the race the names stay as well.

## Top right: time, distance, lap

| Part | Place | Text |
|---|---|---|
| Background `onscreenbars.tga` | (512, 0), 512 x 64 | |
| Race time | (710, 10) | big font at 0.85, white |
| Distance or lap: the number | ends at x = 1014, y = 10 | big font at 0.85, white |
| Its label | starts at (890, 10) | big font, factor `56 / width` (distance) or `48 / width` (lap) |

`width` is measured while the factor 0.85 and the horizontal scale of the screen are still set, so a long label becomes 56 / 0.85 = 66 or 48 / 0.85 = 56 wide. The factor is multiplied by the scale of the screen, limited to 0.85, and multiplied by the scale again.
After the finish the race time stands still at the time of the last split.

## Top left

Background `onscreenbarleft.tga` at (0, 0), 512 x 256. Text font at 0.65. The first line is at y = 10, the next ones 20 lower each.

**Standings** (rally, network): place at x = 4, name at x = 44, time ending at x = 315. In network games the three are moved by 20, 4 and 4 pixels, which are not scaled, to make room for a sign of 16 x 16 at x = 5 that shows
how old the last car state of this player is (limits 250 and 450 ms). A long name is made narrower to fit into 182. The panel appears at the first split.

| Line | Colour |
|---|---|
| the local player | ffa62a, orange |
| else the first | d14a4f, red |
| else another human, if there is more than one player | ffd79b |
| others | white |

The name and the time are passed to `Printf` as the **format**, so a `%` in a name is taken as a command.

**Arcade**: labels at x = 16, values at x = 240, white.

| Line | |
|---|---|
| 1 | the time of the first entry in the record table of the stage |
| 2 | this lap so far |
| 3, 4 | last lap, best lap; from the second lap on |
| y = 112 | position, value at x = 270: `n/6`. The 6 is fixed text |

## Split difference

Text font at full size, centred on x = 512, y = 179. `+MM:SS:hh` in red (d14a4f) when behind, `-MM:SS:hh` in green (90c04b) when ahead; 0 counts as behind. Against whom: [race-rules.md](race-rules.md#what-the-screen-shows).

In arcade and network races `RaceMode::UpdateSplit` shows a difference for 3000 ms and starts the next one only after that. It compares only with cars that have already passed the split, so the leader sees nothing until another car comes. Of several cars the fastest counts. The code also asks for a time below `m_time + 60000`, but no time of a split that was passed is above that, so there is no limit.

## Dials and gear

`Car::DrawGauges`. Places come from the car's file ([config-keys.md](../formats/config-keys.md)).

| Part | Place | Picture |
|---|---|---|
| Dials | `OverlayMeterLocation`, 256 x 256 | `OverlayMetersKmh.tga` or `OverlayMetersMph.tga` of the car |
| Gear | the same + `OverlayGearLocation`, 16 x 32 | one of 8 columns |
| Speed needle | the same + `OverlaySpeedLocation` | upper half of the needle texture |
| Rpm needle | the same + `OverlayRpmLocation` | lower half |

`OverlaySpeedSize` and `OverlayRpmSize` are {width, length, distance of the pivot from the end}. The needle is turned first and scaled to the screen afterwards.

With the gauges option **off** the dials are not gone: the picture `overlayMetersDis.tga` and the gear are drawn, without needles.

## Pace notes

When a note is read: [sound.md](sound.md#pace-notes). When the voice starts a word, its sign appears; the numbers 14 and 15 have none. Without a sound system the signs appear at once. A word that the speech queue drops never gets a sign.

`PaceNoteQueue` ([pace_note_queue.cpp](../../src/pace_note_queue.cpp)) holds four; a fifth replaces the oldest. They stand in a row centred on x = 512, y = 100, each 64 x 64 with a gap of 16, the oldest on the left. Each lives 5000 ms of race time:

| Age (ms) | Alpha |
|---|---|
| 0 to 499 | rises from 0 to 1 |
| 500 to 4500 | 1 |
| 4501 to 5000 | falls to 0 |

The width of the row counts each sign by its alpha, but the whole row as at least one sign wide, so the row slides when one comes in. A sign that goes out counts `2 - alpha`, up to twice its width, so the row moves further to the left while the sign fades, and jumps back when it is gone.

The picture is `pacenotes.tga`, 4 x 4 fields. Speech 0 to 13 have fields of their own; 16 to 19 and 21 share the 15th, the other numbers up to 31 the 16th.

The option for pace notes hides the signs only; the voice goes on.

## Texts in the middle

| Text | y | |
|---|---|---|
| Wrong way | 300 | red, centred, [race-rules.md](race-rules.md#wrong-way) |
| Damage | 342 | red, centred, 5000 ms, [race-rules.md](race-rules.md#damage-messages-and-retirement) |

Both use the vertical scale for the width of the letters too. The width for centring is measured before this is set.

**Messages of a network game** (`NetRace::DrawMessages`): red, text font at 0.85, up to four lines of 28, the last one ends at y = 700. x = 44, also multiplied by the vertical scale. A line is opaque for 4000 ms and fades out within the next 1000.

Countdown: [race-rules.md](race-rules.md#start).

## Names over the cars

`RaceMode::DrawNameTags`, if the option is on: for every active player who is neither local nor a computed one (kind 3), 0.5 m above the top of the body, in the scene and so covered by what is before it. White with alpha 0xc0. One pixel of the font is 0.015 m,
so names become smaller with the distance. They also appear in the mirror, turned round so that they can be read ([car_mirror.cpp](../../src/car_mirror.cpp)).

## Waiting for the start

`RaceMode::WaitingScreen` draws the text in the middle of the screen. In a network game `DrawPlayerStatus` lists the players at the top left: name at x = 14 (also passed as a format), state at x = 200, loading in percent; the own line is orange, the others white.
With more than one player in the options the name of the one whose turn it is stands at (58, 18), at 1.25 times the size.

## Replay bar

`RaceMode::ReplayBar`. Tab hides it and brings it back.

| Part | Place |
|---|---|
| Dark strip, half transparent | y 704 to 768, full width |
| Place in the stage, not in a time trial | (8, 710), 1.5625 times the size |
| Flag | (84, 716), 32 x 16 |
| Name; car below it | (114, 708); (114, 738) at 0.625 |
| Stage time; difference to the first or to the record below it, unless it is 0 | (558, 708); (558, 738) at 0.625 |
| Seven buttons | from x = 710, y = 720, 32 x 32 each |

Buttons, by number: 0 restart, 1 play, 2 pause, 3 slow (a quarter), 4 fast (four times), 5 save the replay, 6 end. Between 4 and 5 one place is left free. The chosen one uses the lower half of the picture.

The fonts: [menus.md](menus.md#fonts-and-text).
