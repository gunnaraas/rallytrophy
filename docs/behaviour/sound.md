# Sound

How the game chooses, mixes and places its sounds. The table of the Miles functions, the formulas of the 3D volume and the update interval are in [platform.md](platform.md#sound); the files are in
[media.md](../formats/media.md), the keys of the sound settings in [config-keys.md](../formats/config-keys.md). Main sources: [sound.cpp](../../src/sound.cpp), [sound_source.cpp](../../src/sound_source.cpp),
[car_sounds.cpp](../../src/car_sounds.cpp), [stage_sounds.cpp](../../src/stage_sounds.cpp), and the music part of [game.cpp](../../src/game.cpp).

## Start

- `SoundSystem::Startup` lists the 3D providers of Miles behind an own first entry "No Sound". The preselected one is that whose name contains "Miles Fast 2D".
- `OpenWindowAndCreateSubsystems` in [winmain.cpp](../../src/winmain.cpp) opens the output with 16 bits, stereo, four 2D voices, and the rate, provider, number of 3D voices and speaker type of the start dialog.
- With "No Sound" the system is switched off (`m_disabled`) and nothing is played. A queued speech sample counts as started at once, so the pictures of the pace notes still appear.
- If a provider does not open, the preselected one is tried. If that works, its name is stored in the settings; if not, there is no sound and the stored name is removed.
- The number of voices is the number of handles Miles really gave (`SoundSystem::AllocateVoices`).

A sample is loaded once per file name and counted (`SoundSystem::LoadSample`). A missing file or an unknown format throws an error.

## Voices

| Voice | Use |
|---|---|
| 2D voice 0 | co-driver only |
| 2D voices 1 to 3 | menu clicks, the background loop of a stage and its random events |
| 3D voices | cars and sound points of the stage |
| stream | music |

**2D** (`SoundSystem::Play`): the source keeps the voice it had. Otherwise a free voice that already holds the sample is taken, else the first free one. If none is free the sound is dropped. There are no priorities.

**3D** (`SoundSource::Play`, `SoundSource::Stop`): these calls only note a wish. `SoundSystem::Update` carries it out, so a 3D sound starts and stops with the next update.

One update does this:

1. Set the master volume if it was changed; start the next speech sample if the voice is free.
2. Collect the 3D sources that play, wait to play, or are loops without a voice ("culled").
3. **No more sources than voices:** every source beyond its far distance is stopped; the others play.
4. **More sources than voices:** sort by priority, and the first ones play. Here a source beyond its far distance can still get a voice, if it is among the first.
5. A loop that loses its voice, or gets none, is marked and comes back later. A one-shot sound that is cut off, or is beyond its far distance, is lost. One that only finds no voice keeps its wish and tries again at the next update.

A source with volume 0 still takes part, so silent engine layers and surface loops use up voices.

The priority is a number between 0 and 1 from the distance alone (formula in [platform.md](platform.md#sound)) plus 0.001 * class. The volume does not count. All sources inside their near distance have the same number, so there the class decides:

| Class | Sounds (`Car::InitSounds`) |
|---|---|
| 15 | engine and exhaust layers |
| 14 | rolling, sliding |
| 10 | ground, acceleration, braking |
| 3 | broken window |
| 2 | impact |
| 1 | broken light |
| 0 | sound points of the stage |

Positions are turned into the axes of the listener. The listener is the camera, not the car (`RaceSession::RaceLoop` in [race_session.cpp](../../src/race_session.cpp)). Velocities are passed to Miles, but no code in the
game ever sets the velocity of a source: it stays 0, so there is no Doppler effect.

## Volumes

Six values, `g_volumes`: engine, effects, speech, race music, menu music (0 to 100, steps of 10 in the menus), and a flag. A source has a volume from 0 to 127.

| Setting | Works on |
|---|---|
| engine | engine, exhaust, and also the five surface loops |
| effects | impacts, glass, stage sounds, menu clicks |
| speech | co-driver; read when a sample starts |
| race music | music sets 1 and 4 to 13 |
| menu music | music sets 0, 2 and 3 |

- The volumes of the background loop and of the sound points of a stage are worked out when the stage is loaded (`Stage::LoadSounds`). A change of the effects setting during the race reaches only impacts, glass, random events and clicks.
- The menu clicks use the setting directly, so 100 percent is volume 100 of 127 (`Game::Update`).
- The master volume (`SoundSystem::SetVolume`) is 0 while the window is not active and while the in-game menu is open after Esc. Leaving that menu, the waiting screen, the replay bar and the result screens set it to 127.

## Engine

`Car::UpdateSounds`, once per drawn frame, for every active car except the ghost of a time trial (kind 2), so also for the other cars of arcade and network races. Three engine and three exhaust samples, each made for a range of engine speeds, all looping at the same time:

    rpm    = smoothed rpm + EngineThrottleRpm * throttle
    fade   = 1 inside low..high, falling to 0 over FadeRange rpm outside
             sample 1 has no lower limit, sample 3 has no upper limit
    volume = round((VolumeAcc * throttle + Volume) * fade) * engine setting / 100
    rate   = rate of the file * rpm / middle value of the range        only while the volume is not 0

The sources sit at `EngineLoc` and `ExhaustLoc`, given in the axes of the car. In the cockpit view the sideways position (x) of both is that of the driver's eye. The two "Idle" samples of the file are never used.

## Surface

Only for the car of the local player. The surface is the one under most of the touching wheels; wheels on surface numbers from 15 on do not count for this choice, and with equal numbers of wheels the surface that reaches the number first wins (wheels 0 to 3 in turn). If no wheel is left, all five loops are silent. The means below are taken over all wheels that touch the ground.

| Loop | Value x that drives it |
|---|---|
| roll, ground | speed of the car |
| slide | abs(mean sideways slip speed) * abs(mean slip angle) * 2 / pi |
| acceleration | mean lengthwise slip speed, if positive |
| brake | its absolute value, if negative |

Volume and pitch rise linearly with x between two limits from the surface file (`SoundVolumeCurve`, `SoundPitchCurve`). The volume is also multiplied by the engine setting.
On a change of surface the old loop fades out within 256 ms, then the new one fades in within 256 ms. If the new surface has no sample for a loop, it is silent at once. The acceleration and brake loops stop at once when the sign of the slip changes.

`SoundPitchCurve` subtracts the lower limit of the **volume** range where the lower limit of the pitch range is meant (inferred). If the two differ, the pitch jumps at the lower limit.

## Impacts and glass

Only for the car of the local player.

- `Car::ProcessContacts` in [car_damage.cpp](../../src/car_damage.cpp) looks at the strength of each contact: above 15 it is a hard hit, above 6 a soft one. `volume = strength / 30 * 127`, at most 127; the strongest one counts.
- `Car::UpdateSounds` plays one of two hard or one of two soft samples by chance. A hard hit in the same frame hides the soft one. The position is the middle of the box of the car body.
- A broken window has two samples, a broken light one. Both play at the full effects volume, the window at the middle of the body, the light at the lamp.
- There is one source each for impact, window and light, so a new impact ends the last one.
- Impacts need damage to be switched on: without it the contacts are thrown away before this step, so arcade races have no impact sounds. The same happens after the finish of the player, except in a replay.

All of them reach from 5 m (full) to 300 m.

## Co-driver

68 samples, `g_speechFiles`. The language is patched into the file name ([media.md](../formats/media.md#speech-files)).

`SoundSystem::QueueSpeech(number, priority, done)`:

- lower priority than the last accepted one, and samples still waiting: dropped;
- higher priority: the queue is emptied, the running sample is cut off;
- otherwise: put at the end of the queue.

A sample that is dropped, also because there are no voices, never sets `done`. The next sample starts from `QueueSpeech` itself, from `SoundSystem::Update`, or from the end-of-sample callback of Miles, on another thread (API), under a lock. `done` is set when the sample starts. The remembered priority is not reset when the queue runs empty;
then a sample of lower priority is accepted and waits for the running one.

| Numbers | When | Priority | Needs the option "comments" |
|---|---|---|---|
| up to 0x1f | pace notes | 1 | no |
| 0x20 | the countdown starts (race time -3000) | 0 | no |
| 0x21 to 0x2e | finish ([race-rules.md](race-rules.md)) | 1 | yes |
| 0x2f to 0x38 | after a hard hit, at most every 5000 ms | 0 | yes |
| 0x39 to 0x3f | after a reset, at most every 5000 ms | 0 | yes |
| 0x40, 0x41 | an animal of the stage is within 80 m: a chance of 1/2; then 10000 ms pause, also if nothing was said | 2 | no |
| 0x42 | the rank of the local player becomes 1; only the rally standings work it out, at each split | 1 | no |

Hit and reset comments take the first number of their group with a chance of 92/256, otherwise any of the group. None of the lines of this table is spoken in a replay.

### Pace notes

`Car::UpdateSurfaceSound` (the name misleads) runs in every step for the local car, but not while it drives the wrong way.

1. Take the nearest pace note (`Stage::FindPaceNote`). It must not be the last one spoken.
2. The car must be closer than 10 m to it on the map, and less than 0.5 m before or behind the line across the road at the note.
3. Its up to four samples are queued.

Because the car has to be found within a strip 1 m wide, a very fast car at a low frame rate can miss a note (inferred). The pictures: [hud.md](hud.md#pace-notes).

## Stage

`Stage::LoadSounds`, `Stage::PlayAll`, `Stage::UpdateAmbient`:

- one background loop, 2D, named in `data/stage<N>.snd`;
- up to eight events, 2D, from the same file. An event waits a time between its two `Delay` values (s), then plays with a volume between its two `Volume` values. Its first wait is a random part of the longer delay;
- sound points, 3D loops at fixed places, from the `.spf` files ([stage-data.md](../formats/stage-data.md)).

They run from the start of the race loop to its end, also in replays. The waits go on while the race is paused.

## Music

`g_musicSets` in [game.cpp](../../src/game.cpp):

| Set | Use |
|---|---|
| 0 | menus |
| 1 | replay |
| 2 | credits |
| 3 | loading screen |
| 4 to 8 | rally 1 to 5, two titles each |
| 9 to 13 | arcade rally 1 to 5 |

- A title is streamed from its file in an endless loop.
- `Game::SwitchMusic(set, 1)` fades: 500 ms out, change, 500 ms in. Each such change to a set takes its next title in turn.
- `Game::SwitchMusic(set, 0)`, or a change while no music plays, is immediate and always takes the first title.
- `Game::Update` runs the fade and sets the volume: `setting * fade / 100`, fade from 0 to 127. It is called in the menus, on the loading screen and in the race, and uses the real clock.
- During a fade the menu setting counts if the old or the new set is 0, 2 or 3.
