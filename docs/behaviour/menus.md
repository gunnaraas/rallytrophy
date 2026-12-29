# Menus

The front end: how a screen works, what each screen does, and the order of the screens before a race. What the choices mean for the races is in [career.md](career.md) and [race-rules.md](race-rules.md); the places of the texts
come from the [menu layouts](../formats/config-keys.md#menu-layouts); clicks and music are in [sound.md](sound.md). The screens of the race itself (results, replay bar) are the overlay states of [main-loop.md](main-loop.md).

## From start to menu

`RunGameFlow` in [winmain.cpp](../../src/winmain.cpp) starts the network game if the program was called for one ([network.md](network.md)). Otherwise it shows logos, intro and a loading picture, and calls `Game::Run` in [game.cpp](../../src/game.cpp).

`Game::Run` loads the settings of `game.ini`, records, fonts and pictures, builds all screens (`Game::BuildFrontEnd`), starts the menu music, and then repeats the main menu until the player quits:

| Entry | Function | Set before |
|---|---|---|
| 0 rally | `Game::StartRace` | damage on |
| 1 arcade | `Game::RunArcade` | damage off, arcade flag |
| 2 options | `MenuManager::Run` | |
| 3 records | `HighScoreMenu::Run` | |
| 4 replays | `Game::RunReplays` | damage on |
| 5 credits | `Game::RunCredits` | music stopped, menu music afterwards |
| 6 quit | asks first | |

- `data/options.cfg` is saved before 0, 1 and 4. After them the loaded car models and textures are thrown away.
- The front end is taken down before each stage and built again after it (`Game::ReleaseFrontEnd`, `Game::BuildFrontEnd`). One of the films `menu1.bik` to `menu11.bik` is chosen by chance each time. It is seen behind the main menu, the mode screen and the main options screen; the other screens lay a still picture over it (`Game::DrawBackground(0)`), and the service has pictures of its own.
- `Game::RunDemo` plays demo races from a file that is not shipped. Its switch `g_startDemo` is only ever set to 0, so it cannot be reached.

## How a screen runs

All screens derive from `MenuScreen` ([menu_screen.h](../../include/menu_screen.h), [menu_screen.cpp](../../src/menu_screen.cpp)). `Setup` loads texts and rectangles, once, until `Release`; settings, names, lobby and service work out their rectangles again in each `Frame`. `Run` (in some screens `Open`) calls `Frame`, and `Frame` has its **own loop**. It returns when the screen is closed:
the number of the chosen entry, or -1 for "back". There is no list of open screens: a screen that opens another one simply calls it and goes on when it returns.

One pass of such a loop:

1. `PumpMessages` handles the Windows messages. While the window is not active it waits there.
2. In screens that can be used in a network game: `NetRace::ServiceNetwork`.
3. `Game::Update`: music and click volume.
4. First pass only: old key presses are forgotten and in most screens the entry under the mouse is selected (mode screen: only the first three).
5. Keys and mouse, then drawing, then all "pressed" flags are cleared.

The order of 2 and 3 differs from screen to screen.

The loop has no timer of its own; its speed is that of `Present`.

### Keys and mouse

| Input | Effect |
|---|---|
| Up, Down | previous, next entry. In most screens the selection goes round at the ends; not in car, track, load, save and replay selection |
| Left, Right | change the value of the entry |
| Return, left button | choose |
| Esc | back |
| mouse over an entry | selects it |

- Up and Down also move the mouse pointer to the middle of the new entry. So the mouse and the keys never disagree.
- In the main menu and the main options screen a click anywhere chooses the selected entry; so it does for "continue" and "back" in the car and track selection, for "back" on the pages of the options, and for "configure". Elsewhere the place of the click is tested.
- Values stop at their ends with the "limit" sound (`MenuScreen::AdjustValue`, `MenuScreen::AdjustVolume`).
- When the window is told to quit, the screens return -1, the main menu 6 (quit), the questions below "no", the lobby 1 or 2 while the player is joined. So the whole front end ends.

**Repeat:** the game has no repeat timer. `KeyboardHookProc` in [input.cpp](../../src/input.cpp) sets the "pressed" flag of a key at every key-down message, also at the repeated ones of Windows (`SetKeyRepeatEnabled(1)` in winmain.cpp). A held key
therefore repeats with the delay and rate set in Windows (API). Mouse buttons do not repeat.

**Typing:** name fields read characters from a queue of the renderer (`m_textInput`, `ReadChar`). The keyboard hook has a second queue for characters, but nothing switches it on or reads it.

### Asking yes or no

| Function | Use |
|---|---|
| `Game::ConfirmExit` | leaving the game (also Esc in the main menu), the service or the lobby; own loop, draws the screen below |
| `Game::RunConfirmDialog` | overwriting a saved game; own loop |
| `Game::ConfirmDialog` | quitting in the menus of a race; called once per frame |
| `Game::ConfirmOverwriteDialog` | overwriting a replay; called once per frame |

The first two start with "no" selected. The other two share `Game::dialogChoice`, which is "no" at the start of the program and after Esc, but otherwise keeps the last answer: after a "yes" the next question starts with "yes".
Left or the mouse on it selects yes, Right or the mouse on it no. Return or a click anywhere takes the selected answer, Esc means no.

## Fonts and text

[glyph_font.cpp](../../src/glyph_font.cpp); files: [font.md](../formats/font.md). Texts come by number from the language file: `GetText`, [language.md](../formats/language.md).

| Member of `Game` | Font | Used for |
|---|---|---|
| `bigText` | CounterFont | race time, distance and lap; entries of the in-game menu |
| `rankText` | mpFont16 | small print: details of the service, slots, records |
| `text20` | mpfont20 | large text over the country film |
| `smallText` | mpFont32 | menu entries; titles at double size, the name of the rally in the service at three times |
| `text` | mpfont32ariel | race display and results |

- All places are given for a screen of 1024 x 768 and multiplied by `g_screenScale` (width / 1024, height / 768). At other shapes of the screen the texts are stretched.
- `Print` turns the text into wide characters and draws one square per character. Space and line end are not drawn. A character that the font lacks is drawn as entry 5 of the font's character table.
- `PrintWrapped` breaks lines at spaces and line ends; a word that is too long is cut. For the breaks it measures a character that the font lacks as entry 0, not 5.
- Colours are in `TextColors`: one each for the selected entry, other entries, unavailable entries and titles.

## Main screens

| Screen | Entries |
|---|---|
| Mode, [game_mode_menu.cpp](../../src/game_mode_menu.cpp) | championship, single rally, single stage, time trial (not in arcade), back |
| Settings, [game_settings_menu.cpp](../../src/game_settings_menu.cpp) | players 1 to 6 (not in arcade); level; laps 3, 6 or 9 (arcade only); load game (championship only); continue; back |
| Name, [player_name_menu.cpp](../../src/player_name_menu.cpp) | one line per player with name and flag (64); continue; back |
| Car, [car_select_menu.cpp](../../src/car_select_menu.cpp) | car, gearbox, continue, back |
| Track, [track_select_menu.cpp](../../src/track_select_menu.cpp) | rally; stage (only single stage and time trial); continue; back |
| Load, [load_game_menu.cpp](../../src/load_game_menu.cpp) | load, back, eight slots |
| Save, [slot_menu.cpp](../../src/slot_menu.cpp) | save, back, eight slots |
| Replays, [replay_menu.cpp](../../src/replay_menu.cpp) | load, back, eight slots |
| Records, [high_score_menu.cpp](../../src/high_score_menu.cpp) | rally or arcade; rally 1 to 5; list; car (all or one of 22); back |
| Service, [service_menu.cpp](../../src/service_menu.cpp) | stage data, setup, repair, save, continue, quit |

- **Level:** the third level is offered only when it is unlocked, separately for career and arcade.
- **Names:** Return starts and ends typing. The first typing in a line after the screen was opened empties it. At most 16 characters; one more replaces the last. Esc brings the old name back. An empty name is refused on Return, but not when typing is ended with Up, Down or a click on "continue". The cheats are typed here ([career.md](career.md#cheats)); they are looked for only when typing ends with Return.
- **Cars:** which ones are offered is in [career.md](career.md#awards-game-over-and-unlocking). A locked car with an odd model number is shown but cannot be taken.
- **Records:** in rally mode the first three lists are the whole rally, one per level; the stages follow.
- **Load, save, replays:** with the keys the slots are reached only by Return on the first entry; Up and Down stay within the two entries or within the slots. Esc jumps from a slot to "back", and leaves from there. Load and save show rally, stage and players of the slot. A name has at most 22 characters. Writing over a used slot asks first.
- **Service:** entries that make no sense are hidden: setup and repair in arcade (not in a network game), repair in single stage, time trial and network games without damage, save outside championships and in network games. The rows are chosen in up to three levels: page, row, value. Esc goes one level up;
  on the top level it asks whether to quit. Costs and times: [career.md](career.md#service).

## Options

`MenuManager` in [menu_manager.cpp](../../src/menu_manager.cpp) opens five pages. Leaving it saves `data/options.cfg` ([settings.md](../formats/settings.md)).

| Page | Entry | Values and effect |
|---|---|---|
| Race, [race_options_menu.cpp](../../src/race_options_menu.cpp) | units | kilometres or miles |
| | ghost car | loads the record drive in a time trial ([race-rules.md](race-rules.md#ghost)) |
| | wildlife | animals; never in arcade and network games |
| | pace notes | pictures only, the voice stays |
| Graphics, [graphics_menu.cpp](../../src/graphics_menu.cpp) | view distance | 0 to 100 percent, steps of 10: `100 + 400 * percent / 100` m |
| | track detail | 0 to 3 |
| | alpha blending, fog | off, on |
| | reflections | off, standard, cube map; as far as the card can do it |
| | effects | 0 to 2 |
| | player's car, opponents | 0 to 4 each |
| Sound, [sound_menu.cpp](../../src/sound_menu.cpp) | engine, effects, speech, race music, menu music | 0 to 100, steps of 10 ([sound.md](sound.md#volumes)) |
| | comments | remarks of the co-driver, not the pace notes |
| Controls, [control_menu.cpp](../../src/control_menu.cpp) | configure | the dialog of DirectInput ([platform.md](platform.md#driving-controls)) |
| | force feedback, level, sensitivity, dead zone | off, on; the others 0 to 100 percent, steps of 5; see [platform.md](platform.md#force-feedback) |
| Multiplayer, [network_options_menu.cpp](../../src/network_options_menu.cpp) | damage, ghost mode | off, on |
| | cars | novice, intermediate, expert, all |
| | kick-out time | off, 0.5 to 3.0 s in steps of 0.5 |

The graphics settings take effect when the page is left (`ApplyDetailSettings`). The multiplayer settings in a network game: [network.md](network.md#settings).

## From the menu to the race

### Rally: `Game::StartRace`

| State | Screen | Forward | Back |
|---|---|---|---|
| 0 | mode | 1; time trial: 2, with one player | main menu |
| 1 | settings | 2; after loading a game: 5 | 0 |
| 2 | names | 3 | 1; time trial: 0 |
| 3 | car, for each player in turn | 4; championship: 5 | the player before; first player: 2 |
| 4 | track | 5 | 3 |
| 5 | the races | | |

A championship skips state 4, because its rallies are fixed. A relay race with a saved state begins in state 5.

After the last choice:

1. The players are created, and computer opponents up to 20 in all, except in a time trial. After loading they come from the file.
2. For each rally and each block of two stages: service, then the stages. The order is in [career.md](career.md#order-of-one-rally).
3. `RaceSession::Run` gives the way on: 1 the next stage, -2 back to the main menu, anything else the rally again from its first stage.
4. Quitting the service also leads to the main menu.
5. After a championship with rank 1 the victory film is shown.

### Arcade: `Game::RunArcade`

The same states, with these differences:

- no time trial and always one player;
- back from the car goes to the mode (state 0), not to the names;
- the player starts from slot 6, five computer cars from slots 1 to 5;
- a loaded game continues with the first arcade stage of its rally ([career.md](career.md#saving)).

### Replay: `Game::RunReplays`

One screen, then `RaceSession::RunAttract` with a `ReplayRace`, then back to the main menu.

### In-game menu

`RaceMode::InGameMenu` in [race_mode.cpp](../../src/race_mode.cpp), opened with Esc: [race-rules.md](race-rules.md). It is drawn over the race, once per frame, and has no loop of its own. The mouse chooses by height only: every point of the screen belongs to one of the entries. Its options page has the volumes of
engine, effects, speech and race music.

`RaceMode::SaveReplayMenu` saves a replay from the replay bar: eight slots, a name of at most 22 characters, a question before a used slot is written over.

## Quirks

| What | Where |
|---|---|
| The areas of two entries reach far below the screen | [quirks.md](quirks.md#race-and-career) |
| In arcade the area of the hidden entry "time trial" still takes a click; it chooses the selected entry | `GameModeMenu::Frame` |
| Clicking a slot while a name is typed saves into the clicked slot, not the selected one, and the question about overwriting looks at the selected slot. The typed name is not handed to the saved game in this way, only with Return | `SlotMenu::Frame` |
| Typing that was started with a click does not remember the old name. Esc, or Return on an empty name, then brings back the name remembered last with Return, which can be that of another line | `PlayerNameMenu::Run` |
| Names and flags are kept even if the name screen is left with "back" | `PlayerNameMenu::Run` |
