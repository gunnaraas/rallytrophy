# What is not game code

Which libraries are in Rally Trophy 1.01, how the program uses each, and which of them are inside the `.exe`. The original's import table is the evidence for the DLLs, the comparison in [linking.md](../../analysis/linking.md) for the static libraries.

## At a glance

| Library | Linked | Used for | Its caller |
|---|---|---|---|
| C and C++ runtime of Visual C++ 6 | in the `.exe` | everything | everything |
| zlib 1.1.3, only `inflate` | in the `.exe` | compressed entries of archives | `File` |
| GameSpy CD-key library | in the `.exe` | check of the product key among network players | `NetRace`, `NetSession` |
| DirectX identifiers | in the `.exe` | names of the COM interfaces | `NetSession`, `ControllerInput` |
| Miles Sound System, `mss32.dll` | DLL, 49 functions | all sound | `SoundSystem` |
| Bink, `binkw32.dll` | DLL, 13 functions | films | `BinkVideo`, `SoundSystem` |
| DirectInput 8, `dinput8.dll` | DLL, 1 function | game controllers, force feedback | `ControllerInput` |
| DirectPlay 8 | COM, no DLL in the import table | network games | `NetSession`, `NetRace` |
| `bbdx8.dll`, the renderer | DLL, loaded by name while the program runs | all drawing | `RenderPluginLoader`, then every user of `RenderDevice` |
| Direct3D 8, `d3d8.dll` | only by `bbdx8.dll` | | none in the `.exe` |

The engine library of the game (files, scene, models, fonts, and so on) was a static library too, but it is the game's own code: see [modules.md](modules.md#the-engine-library).

## In the program

### C and C++ runtime

The static, multithreaded libraries of Visual C++ 6 SP5: LIBCMT (C), LIBCPMT (C++ standard library), LIBCIMT (the old stream library). With the import stubs they are 75696 bytes of the program's code.

- **Standard library**: the one of that compiler. The source uses `std::string`, `std::vector`, `std::queue` over `std::deque`, and the exception classes. It uses no `std::map` and no `std::list`; the program has its own `List`, `Array` and `HashMap` instead.
  Templates are compiled into the units that use them, and the linker keeps one of several equal copies.
- **Old streams**: `File` reads and writes through the class `fstream` of `<fstream.h>`, not `std::fstream`.
- **Exceptions**: thrown are `std::runtime_error` and `file_error`, which is derived from it. See [linking.md](../../analysis/linking.md) for what is not settled there.
- **`rand`**: one sequence for the whole program, see [determinism.md](../behaviour/determinism.md).

These functions are not in `src/`: the link takes them from the compiler's own libraries.

### zlib

The unpacking half of zlib 1.1.3, 17920 bytes at 0x4cf7b0, compiled without optimization. The unchanged files are in [`third_party/zlib-1.1.3`](../../third_party/zlib-1.1.3/ORIGIN.md) and compile to the original's bytes
([zlibcheck.py](../../tools/zlibcheck.py)).

Only [`File`](../../src/file.cpp) uses it: `inflateInit_`, `inflate` and `inflateEnd`, for the entries of `.bzf` archives ([bzf.md](../formats/bzf.md)). The program does not compress anything with it.

### GameSpy CD-key library

Four C sources: [gcdkeyc.c](../../src/gcdkeyc.c) (client), [gcdkeys.c](../../src/gcdkeys.c) (host), [md5c.c](../../src/md5c.c) (MD5) and [nonport.c](../../src/nonport.c) (clock, sockets). They are in `src/` because they were compiled with the game.
The calls: `gcd_init`, `gcd_shutdown`, `gcd_think`, `gcd_authenticate_user`, `gcd_disconnect_user` on the host, `gcd_compute_response` on the computer of the player who is asked. Windows sockets are used only by this library and for one address conversion in `NetRace`. How the check works is not described here.

### DirectX identifiers

22 constants at 0x4e27d0: class and interface identifiers of DirectPlay 8 and DirectInput 8, effects and axes. [dxguid.cpp](../../src/dxguid.cpp) lists them. That they come from `dxguid.lib` is a guess.

### Stubs

`mss32.lib` brings a small function that calls `AIL_shutdown` when the program ends ([winmain_init.c](../../src/winmain_init.c)). [import_thunks.cpp](../../src/import_thunks.cpp) is the linker's jump to `DirectInput8Create`.

## DLLs

The import table names eleven DLLs and 193 functions.

| DLL | Functions | Use |
|---|---:|---|
| `binkw32.dll` | 13 | films |
| `mss32.dll` | 49 | sound |
| `dinput8.dll` | 1 | `DirectInput8Create` |
| `winmm.dll` | 4 | `timeGetTime` and the resolution of that clock |
| `kernel32.dll` | 87 | the runtime library, threads' locks, `LoadLibrary` |
| `user32.dll` | 20 | messages, hooks, dialogs |
| `gdi32.dll` | 1 | `DeleteObject`, for the pictures of the setup dialog |
| `advapi32.dll` | 2 | writing the registry |
| `shell32.dll` | 1 | `ShellExecuteA`, the web links of the setup dialog |
| `ole32.dll` | 3 | COM: start, end, `CoCreateInstance` for DirectPlay |
| `wsock32.dll` | 12 | the CD-key library; `inet_addr` in `NetRace` |

### Miles Sound System

Version 6.1a, by the version entry of the DLL on the disc. [sound.cpp](../../src/sound.cpp) is the only file that calls it, apart from the stub above. The program gives it the folder `SndDrivers` for its 3D providers and decoders (API). Miles calls back into the program at the end of a sample. The functions by
purpose are in [platform.md](../behaviour/platform.md#sound), the behaviour in [sound.md](../behaviour/sound.md).

### Bink

Version 1.2c, by the version entry of the DLL on the disc. [`BinkVideo`](../../src/bink_video.cpp) opens a film, lets Bink unpack each picture into a texture in system memory and draws it through the renderer. The sound of the films goes through Miles: `SoundSystem::OpenOutput` passes the Miles driver to
`BinkSetSoundSystem`. See [platform.md](../behaviour/platform.md#video).

### DirectX

- **DirectInput 8**: `ControllerInput::Init` in [controller_input.cpp](../../src/controller_input.cpp) calls `DirectInput8Create`. Only game controllers go through it; keyboard and mouse are Windows hooks.
- **DirectPlay 8**: `NetSession::Initialize` in [net_session.cpp](../../src/net_session.cpp) makes the peer and the lobby object with `CoCreateInstance`. Its callbacks run on other threads (API). See [network.md](../behaviour/network.md).
- **Direct3D 8**: the program has no import and no call of it. It is behind the renderer.

The headers [dinput8.h](../../include/dinput8.h) and [dplay8.h](../../include/dplay8.h) are ours: they declare only what the program uses.

### The renderer `bbdx8.dll`

`RenderPluginLoader::LoadPlugin` in [render_plugin_loader.cpp](../../src/render_plugin_loader.cpp) loads `device/bbdx8.dll` with `LoadLibraryA` and calls its one export, `BeGetDevices`. That returns a list of `RenderDevice` objects, one for each adapter that can be chosen in the
setup dialog. From then on everything goes through a few data members and the virtual functions of `RenderDevice`, `VidDevice` (textures) and `ModelUploadBuffer` (vertex and index buffers). The loader could hold several such DLLs; the program loads one.

The DLL also opens the window. It imports `Direct3DCreate8` from `d3d8.dll` (DLL). It is not part of this decompilation. Its interface is described in [render-device.md](../behaviour/render-device.md).

## Copy protection

The sections `.cms_t`, `.cms_d` and `.idata` of the shipped file were added after linking by the copy protection. They are not part of the program and are left out of this project.
