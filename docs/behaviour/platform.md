# Input, sound, video, network, system

## Keyboard and mouse

[input.cpp](../../src/input.cpp) and [input_mouse.cpp](../../src/input_mouse.cpp) install Windows hooks for the own thread. The keyboard code keeps for each virtual key: held (bit 7), toggled (bit 0), pressed since the last
clear. The race loop clears the last one at the end of each pass, so a key counts once. The mouse gives the position in screen pixels and presses and releases of two buttons.

Name fields take their characters from the **renderer** (`ReadChar`, `FlushChars`; [render-device.md](render-device.md)). `input.cpp` has a queue for typed text too, with fixed key codes for å ä ö, but it is dead code:
nothing sets `g_textInputEnabled` and nothing reads `g_keyboardCharacterQueue`.

## Driving controls

[controller_input.cpp](../../src/controller_input.cpp) uses DirectInput 8 **action mapping**: the game has a table of 37 entries (`g_inputActions`) for the actions 1 to 29, Windows assigns them to devices and shows the settings dialog (`ConfigureDevices`).

| Action | Meaning | Action | Meaning |
|---|---|---|---|
| 1 | steering axis | 9, 10 | gear down, up; after the race and in some replays: previous, next car ([cameras.md](cameras.md)) |
| 2, 3 | throttle axis, brake axis | 12 | camera |
| 4, 5 | throttle, brake as buttons | 13 | reset car |
| 6, 7 | steer left, right | 14 | pause |
| 8 | handbrake | 15 | reverse gear, below 10 m/s; only with automatic gears |
| 11 | one axis for both pedals | 16, 17, 18 | mirror, name tags, gauges |

19 to 28 are the digit keys 1 to 9 and 0, 29 is Tab. They have no name in the dialog and `Poll` ignores them; the camera keys 1 to 0 come from the keyboard code above.

Default keys: arrows steer, throttle and brake; Space handbrake; Z, A gears; C camera; R reset; Esc pause; left Ctrl reverse; M mirror; N name tags; G gauges.

- Axis range: with `OverrideRanges` = 0 the device is asked for the range of each axis (`DIPROP_RANGE`). With 1, or if the device does not answer, the range for the type of the axis is used
  (`GetAxisRange` in [controller_input.cpp](../../src/controller_input.cpp)): ±1000 in the code, replaced by `data/settings/input.ini` (±100 in the 1.01 patch). Also there: exponents, forced digital steering.
- `ControllerInput::Poll`: `value = sign(x) * |x|^exponent`; x from -1 to 1 for the steering and the joint pedal axis, 0 to 1 for a single pedal.
- The following is in [car_input.cpp](../../src/car_input.cpp).
- Buttons are turned into pedals by ramps, per second: throttle +4 / -10, brake 5 / 5, handbrake 2 / 5. The steering ramp is in the physics.
- Gears are automatic or manual, an option of the player. Automatic: 1.4 s must pass before a change in the other direction.
- Devices are opened for this window only, joysticks and wheels exclusively.

## Force feedback

`CarInput::Update` computes, `controller_input.cpp` sends. Two timers of 100 ms, 50 ms apart: one for spring and square wave 1, one for friction and square wave 2. Automatic centring of the device is switched off only when
force feedback is enabled. Largest force 10000. Options: gain `level * 100`, saturation `10000 - sensitivity * 70`, dead zone `deadZone * 25`.

| Effect | Strength |
|---|---|
| spring | coefficient `w = clamp(10000 * (0.3 * (ff0 + ff1) + 0.2 * (ff2 + ff3)), 0, 10000)`, ff = `ffCentering` of the wheels; centre `c / 2`, below |
| friction | `w / 2` |
| square wave 1 | the larger of the rumble below and an impact, `min(10000, 25000 * feedback)`; `feedback` = strongest contact, 0 to 1, fades by 0.7 per second |
| square wave 2 | rumble: `10000 * mean ffFriction of the front wheels`, growing from 0 at 5 m/s to full at 20 m/s; twice the period |

    q = (force of the front left spring - force of the front right spring) / (mass * 2.4525)
    c = clamp(±q² * 10000 + (steerDamage1 - steerDamage0) * 5000, -10000, 10000)            sign of q

Period of the rumble: `0.2 - 0.175 * min(1, speed / 35)` seconds; of an impact `0.1 + 0.1 * feedback`. When both act, wave 1 takes the mean of the periods weighted with the two strengths. `ffCentering` drops when the front tyres slide: the wheel gets light.

## Sound

[sound.cpp](../../src/sound.cpp), [sound_source.cpp](../../src/sound_source.cpp), with the Miles Sound System. Which sound plays when, and how loud: [sound.md](sound.md).

| Group | Functions (`AIL_...`) | Use |
|---|---|---|
| start | set_redist_directory, startup, shutdown, open_digital_driver, set_DirectSound_HWND | 16-bit stereo |
| 3D output | enumerate, open, close_3D_provider, set_3D_speaker_type | choice in the sound menu |
| 2D voices | allocate, init, file, type, playback rate, volume, pan, loop count, start, stop | menu, speech |
| 3D voices | allocate_3D_sample_handle, file, position, distances, volume, rate, loop, update_3D_position | cars, stage |
| files | file_type, WAV_info, decompress_ADPCM, decompress_ASI | WAV, ADPCM and MP3 are unpacked when loaded |
| streams | open_stream, volume, loop count, start, close | music |

- Four 2D voices; voice 0 belongs to the co-driver and has a queue. A sound without a free voice is dropped.
- 3D positions are given **relative to the listener**.
- There is no Doppler effect. The code to pass a velocity exists, but `SoundSource::velocity` is only ever cleared and `SOUND_CHANGED_VELOCITY` is never set.
- Volume of a 3D sound: Miles gets a smallest and a largest distance, not a loudness: `min = near * v / 127 + 0.001`, `max = far * v / 127 + 0.1`. Inside `near`, if the volume is not 127: `min = distance * v / 127 + 0.001`.
  Beyond `far` the sound is off. The fall-off between them is that of Miles, about `min / distance` (API).
- Only if there are more sources than voices: sorted by 1 inside `near`, 0 beyond `far`, else `near / distance`, plus 0.001 * kind of sound (0 to 15); the first ones play. A loop that lost its voice comes back later.
- Updated about every 64 ms, not every picture.

## Video

[bink_video.cpp](../../src/bink_video.cpp). `BinkOpen`, `BinkSetSoundSystem` (through Miles), `BinkSetVolume`; then for each picture `BinkService`, `BinkWait`, `BinkDoFrame`, `BinkCopyToBuffer`, `BinkNextFrame`. Pictures are cut
into textures of at most 256 pixels. Only 320 x 240 and 512 x 384 are accepted, others throw. For 320 x 240 the picture is decoded but never copied into the textures: the function called there is empty. `Update` returns 1 for a new picture, 0 for none, -1 at the end. Files:
[media.md](../formats/media.md).

## Network

[net_session.cpp](../../src/net_session.cpp), [net_race.cpp](../../src/net_race.cpp). DirectPlay 8, every player connected to every other, up to 6, UDP port 0x7274. **The messages with number, size and layout are in [formats/network.md](../formats/network.md)**, the course of a network game in [network.md](network.md).

| Used | Purpose |
|---|---|
| peer: Initialize, EnumServiceProviders, SetSPCaps, SetPeerInfo | start |
| Host, Connect, SetApplicationDesc, TerminateSession, Close | session |
| SendTo | all messages |
| lobbied application: RegisterLobby | start from a lobby program |

Callbacks handled: connection asked for, connect complete, player created, player gone, message received, host changed, session ended. They come on another thread (API) and most messages are handled right there, under a lock; only the car states are queued and applied by the game's thread (`Player::ApplyReceivedSamples`).

The program contains no search for hosts (`EnumHosts` is never called); it joins at a given address or through a lobby.

There is no server. Each computer simulates its own car and only its own result counts. Contacts between cars are computed on both sides separately. DirectPlay's own packet format is
not documented here. The game trusts every length and index it receives. The product-key messages are not described.

## Settings, files, window

- **Registry**: `HKEY_LOCAL_MACHINE\Software\Bugbear\Rally Trophy`, opened for writing, so it needs administrator rights on newer systems. The game writes the install path `HDPath`; settings are in files.
- **Settings**: `data/device.cfg` and `data/options.cfg` ([settings.md](../formats/settings.md)).
- **Files**: [file.cpp](../../src/file.cpp). All names are relative to the working directory, with `/` and in any upper or lower case. A folder can be replaced
  by an archive `<folder>.bzf` beside it ([bzf.md](../formats/bzf.md)). The archive wins when reading.
- **Folders the game does not create**: `data/replay`, `data/highscores`, `savegame`, `screenshots`. The installer makes them. Without them the end of a race fails with "Cannot open file".
- **Text**: one byte per character, Windows code page ([language.md](../formats/language.md), [font.md](../formats/font.md)).
- **Window**: made by the renderer, not by the game. `PumpMessages` in [message_pump.cpp](../../src/message_pump.cpp) waits while the window is not in front, if the caller asks for it by passing the device; network races, videos and the credits do not. Outside network games the race pauses.
- **Command line**: `setup` or `-setup` opens the settings dialog only; `/r` starts the relay mode; `/s` keeps high scores for the session.
