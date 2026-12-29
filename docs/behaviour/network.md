# Network game

How a network game is set up, kept in step and ended. The layout of every message is in [formats/network.md](../formats/network.md), the DirectPlay calls in [platform.md](platform.md#network), the
clock correction, the movement of the other cars and the limits for old samples in [main-loop.md](main-loop.md#network-races), the rules in [race-rules.md](race-rules.md#network). All of this is read in the source; no
network game was recorded. Main sources: `NetSession` in [net_session.cpp](../../src/net_session.cpp), `NetRace` in [net_race.cpp](../../src/net_race.cpp), `Player` in [player.cpp](../../src/player.cpp).

## Getting in

The main menu has no entry for a network game, and the program does not search for hosts. `RunGameFlow` in [winmain.cpp](../../src/winmain.cpp) goes to `Game::RunNetworkGame` if the program was started for a session:

- by a DirectPlay lobby program (`NetSession::OnLobbyMessage`), which gives address, role, names and settings; or
- by the command line (`NetSession::ParseCommandLine`):

| Switch | Meaning |
|---|---|
| `+connect host[:port]` | join; port 0x7274 if none is given |
| `+host [port]` | be the host; same default |
| `+name x` | name of the player |
| `+hostname x` | name of the session |
| `+game x` | one of the 54 names in `g_rallyTable`: championship, a whole rally or one stage, each also as arcade. An unknown name leaves the first, "Rally Championship" |
| `+ghostmode 1` | ghost mode on; anything else switches it off |
| `+damage 0` | damage off; anything else switches it on |
| `+cars x` | `novice`, `intermediate`, `expert` or `all` |

`+connect` or `+host` is needed; the others alone do not start a network game. A word is taken as the value of a switch only if it is not itself a switch.

`NetSession::Start` hosts or joins with at most 6 players. Joining runs in the background: `NetSession::GetStatus` is 0 while it is under way, 1 when it worked, -1 when it failed or the session is gone.
A new player is refused if the data he sends are shorter than 4 bytes, his connect version is below 0x10002, or the lobby is closed.

## Course of a game

`Game::RunNetworkGame` in [game.cpp](../../src/game.cpp):

| State | Screen | Next |
|---|---|---|
| 0 | name | car; leaving ends the game |
| 1 | car | lobby; back to the name |
| 2 | lobby | the races; back to the car; leaving ends the game |

Rally, stage, arcade and mode then come from the entry of `g_rallyTable`. Laps: 3 in arcade, otherwise 1. The rest is as in a career: a service before every two stages, then the stages. A championship runs through all rallies.
Any result of a race other than "finished", and quitting the service, ends the network game for this player.

### Lobby

`LobbyScreen::Frame` in [lobby_screen.cpp](../../src/lobby_screen.cpp). It shows the players with state, car (only of those who are ready) and delay (`NetRace::GetLatency`, the round trip measured by DirectPlay), the settings and the state of the connection.

- On entering, each player sends his name, car, gearbox and flag to the host. The host counts as ready at once, the others are not ready.
- **Options** opens the usual options menu, until the player has pressed start or ready.
- **Start** (host) needs at least two players. It does not wait for the others to be ready.
- **Ready** (others) cannot be taken back in the lobby.
- If the host changes the allowed cars and the own car is no longer among them, the player is set to not ready and sent back to the car selection.
- When the state of the host rises above 2, everybody leaves the lobby for the race.

On start the host closes the session for new players, disconnects everyone who is not ready or whose product-key answer has not arrived, sets the size of the session to the number of players left, and sends the grid (`NetRace::AssignStartSlots`).

### Player states

Each player sends his state to the host only (`NetRace::SendState`). The host stores it and sends the list of all states to the others.

| State | Meaning |
|---|---|
| 1 | in the lobby, not ready |
| 2 | in the lobby, ready |
| 3 | host: the lobby is closed; later: race loop left, or results shown |
| 4 | loading; the progress in percent is shown to the others |
| 5 | loaded, waiting at the start |

When all active players have state 5 (`NetRace::AllLoaded`; the name misleads), the host is asked to press Return; only then the start times are sent (`RaceMode::WaitingScreen`). There is no time limit for this wait.

## Settings

Rally, ghost mode, damage, cars and kick-out time belong to the host (`NetSession::HostSendSettings`). They are sent when he leaves the page of network options, and again whenever a player joins. They are also stored in the description of the session.
A receiver writes them into its own options, so they stay there after the game.

## Traffic during a race

| What | From, to | When | Guaranteed (API) |
|---|---|---|---|
| state and controls of the car | everyone to the others | more than 100 ms after the last | no; given up after 200 ms |
| wear and damage, clock value | everyone to the others, with the above | more than 1000 ms after the last | no |
| split time and top speed | everyone to the others | at each split | yes |
| setup, body repaired | everyone to the others | after the service | yes |
| loading progress | everyone to the others | more than 150 ms after the last | no; given up after 150 ms |
| list of players, list of states | host to the others | after a change | yes |
| clock correction | host to one player | at most every 2000 ms | no |
| start times | host to all, himself included | once per race | yes |
| grid | host to all, himself included | when the lobby closes, then once for each further stage | yes |
| own state; name, car, gearbox, flag | everyone to the host | after a change | yes |
| settings | host to all, himself included | see [above](#settings) | yes |

"Guaranteed" is read from the send flags (8 = guaranteed in DirectPlay 8).

- **Threads:** messages are handled on the threads of DirectPlay (API) under the locks of `NetRace` and `Player`. Only car states wait in a list for the game loop.
- **List of car states:** 32 places (`Player::QueueSample`). When it is full, a new sample replaces the oldest one that is older than itself; without such a sample it is dropped.
- **Damage:** a message that is not newer than the last one is ignored, except for its clock value. States need no order: `Player::ApplyReceivedSamples` picks the newest one that is not in the future.
- **Controls between samples:** `Player::InterpolateInput` interpolates throttle, brake, handbrake, clutch and steering between the samples before and after the moment. With fewer than two samples nothing changes. Without a later sample it goes on in a straight line from the last two; the steering
  then uses the turning rate in the sample. All values are limited to their range.
- **Setup:** it is applied to the other player's car at the next `Player::ApplyReceivedSamples`, that is, in the next frame of a race, and snapshots 0 and 2 of that car are renewed.

### Clock

Every computer runs its own race clock; the start messages make them begin together. Each keeps, for every other player, the mean of the last 8 values "own time minus newest sample time", which contains the delay of the line.
Once a second a player reports the value it measured for the host; its own mean frame time is taken off the size of the value, not below 0. The host corrects a player only if the two sides see a difference of opposite sign, that is, if the clocks really differ
and it is not just the line (inferred). He sends half the difference; limits and use are in [main-loop.md](main-loop.md#network-races).

## Who decides what

| Matter | Decided by |
|---|---|
| position, damage, split times and finish of a car | the player who drives it |
| contact between two cars | each computer for itself |
| settings, grid, start, clock, removal | the host |
| results, ranking, records | each computer, from the times it received |

- Finish: `Player::HandleMessage` believes the split message. When its number completes the last lap the player has finished, with the time in the message.
- The sender's state of a car replaces the own calculation at every sample. Nothing tests whether the movement is possible.
- Messages of type 0 (states, names, grid, start, clock) are accepted from any player; it is not checked that the host sent them.
- Lengths, numbers and indexes are not checked: [formats/network.md](../formats/network.md#dangers).

## Leaving and losing the connection

| Event | What happens |
|---|---|
| a player leaves or is lost | he becomes inactive and his car is no longer moved. During the race "name: left" appears for 5 s (`NetRace::UpdateMessages`). His data are deleted only after the race (`NetRace::SetRemovalAllowed`) |
| the host leaves the lobby | the session is ended for all (`NetSession::Close`). The lobby shows that there is no connection and stays open until the player leaves |
| the host leaves after the lobby was closed | the session is not ended; DirectPlay chooses a new host (API). `NetRace::SetHost` gives him the duties, and "name: is host" appears |
| the own connection is lost | the race ends for the player as after a finish: 3500 ms later the results come |
| a player's samples are too old | the host removes him, if a kick-out time is set and the race time is above 1000 ms |
| the product-key check rejects a player | the host disconnects him; if it is the host himself, he closes the session |

- **Removal for old samples** (`NetRace::QueueRemoval`, `NetRace::RemovePlayer`) only marks the player as inactive on the computer of the host. In this path there is no disconnection and no message to the others, so they go on seeing him (inferred).
- **After a lost connection** the results screen of the stage goes on only when the host has sent the grid of the next race. That message can no longer come, and Esc has no function on this screen, so only closing the window seems to help (inferred, not checked).
- While the window is not active the race goes on, without sound and with the in-game menu open.
- A network game unlocks nothing (`RaceSession::RecordStageProgress`), but the records are kept ([career.md](career.md)).

The exchange with the product-key server is not described here.
