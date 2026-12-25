# Input, sound, video, network, system

## Keyboard and mouse

[input.cpp](../../src/input.cpp) and [input_mouse.cpp](../../src/input_mouse.cpp) install Windows hooks for the own thread. The keyboard code keeps for each virtual key: held (bit 7), toggled (bit 0), pressed since the last
clear. The race loop clears the last one at the end of each pass, so a key counts once. Typed text goes through a queue; only letters, digits, space, return, delete, backspace and å ä ö
are accepted. The three Nordic letters are on fixed key codes, whatever the keyboard layout. The mouse gives the position in screen pixels and presses and releases of two buttons.

## Driving controls

[controller_input.cpp](../../src/controller_input.cpp) uses DirectInput 8 **action mapping**: the game names 37 actions, Windows assigns them to devices and shows the settings dialog (`ConfigureDevices`). No modern system has this; a port
needs its own table and its own menu.

| Action | Meaning | Action | Meaning |
|---|---|---|---|
| 1 | steering axis | 9, 10 | gear down, up |
| 2, 3 | throttle axis, brake axis | 12 | camera |
| 4, 5 | throttle, brake as buttons | 13 | reset car |
| 6, 7 | steer left, right | 14 | pause |
| 8 | handbrake | 15 | reverse gear, below 10 m/s |
| 11 | one axis for both pedals | 16, 17, 18 | mirror, name tags, gauges |

19 and above are function keys or unused (not checked one by one).

- Axis range -1000 to 1000. Settings in `data/settings/input.ini`: range, exponents, forced digital steering.
- [car_input.cpp](../../src/car_input.cpp): `value = sign(x) * |x|^exponent`.
- Buttons are turned into pedals by ramps, per second: throttle +4 / -10, brake 5 / 5, handbrake 2 / 5. The steering ramp is in the physics.
- Gears are automatic or manual, an option of the player. Automatic: 1.4 s must pass before a change in the other direction.
- Devices are opened for this window only, joysticks and wheels exclusively.

## Force feedback

`CarInput::Update` computes, `controller_input.cpp` sends every 100 ms. Automatic centring of the device is off. Largest force 10000.

| Effect | Strength |
|---|---|
| spring | `w = 10000 * (0.3 * front ffCentering + 0.2 * rear)`; centre moved by the difference of the front springs and by steering damage |
| friction | `w / 2` |
| square wave 1 | road and impacts; an impact fades by 0.7 per second |
| square wave 2 | rumble from `ffFriction`, growing from 5 to 20 m/s, twice the period |

Period: `0.2 - 0.175 * min(1, speed / 35)` seconds. `ffCentering` drops when the front tyres slide: the wheel gets light.

## Sound

[sound.cpp](../../src/sound.cpp), [sound_source.cpp](../../src/sound_source.cpp), with the Miles Sound System.

| Group | Functions (`AIL_...`) | Use |
|---|---|---|
| start | set_redist_directory, startup, shutdown, open_digital_driver, set_DirectSound_HWND | 16-bit stereo |
| 3D output | enumerate, open, close_3D_provider, set_3D_speaker_type | choice in the sound menu |
| 2D voices | allocate, init, file, type, playback rate, volume, pan, loop count, start, stop | menu, speech |
| 3D voices | allocate_3D_sample_handle, file, position, velocity, distances, volume, rate, loop, update_3D_position | cars, stage |
| files | file_type, WAV_info, decompress_ADPCM, decompress_ASI | WAV, ADPCM and MP3 are unpacked when loaded |
| streams | open_stream, volume, loop count, start, close | music |

- Four 2D voices; voice 0 belongs to the co-driver and has a queue. A sound without a free voice is dropped.
- 3D positions are given **relative to the listener**, velocities in metres per **millisecond** (for the Doppler effect).
- Volume of a 3D sound: Miles gets a smallest and a largest distance, not a loudness: `min = near * v / 127 + 0.001`, `max = far * v / 127 + 0.1`. Inside `near`: `min = distance * rolloff + 0.001`.
  Beyond `far` the sound is off. The fall-off between them is that of Miles, about `min / distance` (API).
- More sources than voices: sorted by `near / distance` plus a bias for the kind of sound; the first ones play.
- Updated about every 64 ms, not every picture.

## Video

[bink_video.cpp](../../src/bink_video.cpp). `BinkOpen`, `BinkSetSoundSystem` (through Miles), `BinkSetVolume`; then for each picture `BinkService`, `BinkWait`, `BinkDoFrame`, `BinkCopyToBuffer`, `BinkNextFrame`. Pictures are cut
into textures of at most 256 pixels. Only 320 x 240 and 512 x 384 are accepted, others throw. `Update` returns 1 for a new picture, 0 for none, -1 at the end. A port needs a Bink decoder or converted files
([media.md](../formats/media.md)).

## Network

[net_session.cpp](../../src/net_session.cpp), [net_race.cpp](../../src/net_race.cpp). DirectPlay 8, every player connected to every other, up to 6, UDP port 0x7274. **The messages with number, size and layout are in [network.md](../formats/network.md).**

| Used | Purpose |
|---|---|
| peer: Initialize, EnumServiceProviders, SetSPCaps, SetPeerInfo | start |
| Host, Connect, SetApplicationDesc, TerminateSession, Close | session |
| SendTo | all messages |
| lobbied application: RegisterLobby | start from a lobby program |

Callbacks handled: connection asked for, connect complete, player created, player gone, message received, host changed, session ended. They come on another thread (API); messages are queued for the game's thread.

The program contains no search for hosts (`EnumHosts` is never called); it joins at a given address or through a lobby.

There is no server. Each computer simulates its own car and only its own result counts. Contacts between cars are computed on both sides separately. DirectPlay's own packet format is
not documented here, so a port can play with the original only by implementing DirectPlay 8. The original trusts every length and index it receives: check them all.
The product-key messages are not described and are not needed.

## Settings, files, window

- **Registry**: `HKEY_LOCAL_MACHINE\Software\Bugbear\Rally Trophy`, opened for writing, so it needs administrator rights on newer systems. The game writes the install path `HDPath`; settings are in files.
- **Settings**: `data/device.cfg` and `data/options.cfg` ([settings.md](../formats/settings.md)).
- **Files**: [file.cpp](../../src/file.cpp). All names are relative to the working directory, with `/` and in any upper or lower case: a port for Linux needs a search that ignores case. A folder can be replaced
  by an archive `<folder>.bzf` beside it ([bzf.md](../formats/bzf.md)). The archive wins when reading.
- **Folders the game does not create**: `data/replay`, `data/highscores`, `savegame`, `screenshots`. The installer makes them. Without them the end of a race fails with "Cannot open file".
- **Text**: one byte per character, Windows code page ([language.md](../formats/language.md), [font.md](../formats/font.md)).
- **Window**: made by the renderer, not by the game. `PumpMessages` in [message_pump.cpp](../../src/message_pump.cpp) waits while the window is not in front. Outside network games the race pauses.
- **Command line**: `setup` or `-setup` opens the settings dialog only; `/r` starts the relay mode; `/s` keeps high scores for the session.
