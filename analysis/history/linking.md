# Attempt history: linking the whole program

The working notes behind [linking.md](../linking.md), newest first, as they stood until 2027-01-01. Later sections are older, and numbers and file names changed since.

## Where it stands (2026-12-25, iteration 358)

**98.18 % of the readable bytes are right wherever the linker put them, 17.59 % stand at the original's address as well; with the function order forced 70.46 %.** (Iteration 357: 98.53 %, 24.85 %, 67.34 %.)
Functions in the original's order: 2061 of 2111 (iteration 357: 2045); out of order: 36 inline or template and 12 out of line (44 and 12); places where the distance changes: 120 (128).

The numbers of iteration 356 below were measured before this work met the type cleanup of iterations 356 and 357; these are the merged state's.

**The runtime part is 16 bytes short again, and why is known.** .rdata and .data therefore start one page early (0x4e0000, 0x4f1000), so none of their bytes can stand at its address. The type cleanup removed many
empty constructors, so the list that `/OPT:ICF` sorts is shorter and other survivors fall out of it (cause 3 below). Compared with the link of iteration 356, which had the right size: the same 814 library functions, but five
pairs of equal ones stay in the other library object: `setbuf`, `_Init` and `flush` of the narrow and wide stream classes (iostream.obj, wiostrea.obj), ArrayUnwindFilter / FrameUnwindFilter (ehvecdtr.obj, frame.obj) and
`_strncnt` (a_map.obj, a_cmp.obj). The padding behind them makes the 16 bytes. Nothing in our sources is wrong or missing for it, and nothing was changed to steer it. The strict number will jump like this with every change of the list.
(Iteration 359, only function bodies changed: the pairs fell the other way again, the runtime part has the original's 75696 bytes, and the numbers are 98.56 %, 24.55 % and 67.34 % with 2068 functions in order.)

## Start-up and shut-down tables (2026-12-28, iteration 364)

`python3 -I tools/initorder.py` (after `match.py`): **the C runtime calls the same functions in the same order as in the original**, in the link by units and in the ordered link.

| table | original | ours | how an entry is identified |
|---|---:|---:|---|
| C++ initializers `__xc_a`.. | 288 | 288 | 265 of the game: our function has the original's bytes and names the same variables; 23 of libcimt / libcpmt: linked bytes |
| C initializers `__xi_a`.. | 5 | 5 | 2 by linked bytes, 3 (`__onexitinit`, `__inittime`, `__initstdio`) by place only: encrypted in the original |
| pre-terminators `__xp_a`.. | 1 | 1 | by place only (`__endstdio`, encrypted) |
| terminators `__xt_a`.. | 1 | 1 | linked bytes |

No entry is moved, extra or missing, and no entry of the tables is a folded body. The destructors run at exit are registered with `atexit` from inside these entries, and the functions they register are followed too, so their order is equal as well.
Limits: 157 game entries are the `ctype<wchar_t>::id` guards, identical functions on one shared guard byte, so their order among themselves cannot be seen and cannot matter. The library entries with equal code are told apart by place only. Nothing is run.

## Where it stood (2026-12-25, iteration 356)

**98.44 % of the readable bytes are right wherever the linker put them, 24.07 % stand at the original's address as well; with the function order forced 67.33 %.** (Iteration 355: 98.46 %, 24.15 %, 67.33 %.)

**The strict number does not show the progress, because cause 3 below hides it. With the original's survivors forced (a diagnostic) 79.17 % (843560 bytes) stand at the original's address and 99.10 % are right anywhere; with the sources of iteration 355 it was 41.57 % and 99.06 %.**
Functions in the original's order: 2065 of 2111 (iteration 355: 2043); functions out of order: 38 inline or template and 6 out of line (48 and 9); places where the distance changes: 110 (130). Without the forcing the strict number jumps with every change of the list: 25.26 % one step earlier,
with 2058 functions in order.

The order of the functions was the subject. Four causes are known now; two are repaired, one in part, and one cannot be repaired without the original's dropped functions.

**1. LINK's qsort is not in LINK (repaired).** LINK.EXE imports `qsort` from MSVCRT.dll. `/OPT:ICF` and the import tables sort lists with many equal elements, so the C runtime of the machine decides the result. Wine's qsort is another algorithm than that of 2001.
`tools/mklinker.py` makes a copy of link.exe that uses the `qsort.obj` of the toolchain's LIBC.LIB. Evidence that this is the original's: the import tables are sorted by DLL name only, so the order inside a DLL is nothing but qsort's permutation. With VC6's qsort the longest run of
mss32's names in the original's order is 41 of 49 (Wine: 36), and ole32 is equal.

**2. mss32.lib and binkw32.lib were libraries of the old form (repaired).** The Rich header counts 67 objects of tool (4, 8447): the 49 functions of mss32, the 13 of binkw32 and 5 library objects. So these two were long-form (VC5) import libraries, in which each call thunk is a function of its own
that takes part in `/OPT:ICF`. `tools/mkimplib.py` makes them so, with the hints of the original's table. That gives the runtime part its size back and puts the survivors 0x48e660, 0x4890b0 and 0x4890c0 right.

**3. Which of several equal functions stays (rule known, not repairable in general).** Read from link.exe (0x433690, comparator 0x4337f0, group loop 0x433fd0). The list holds every executable COMDAT that is not empty, in the order the objects are read: also funclets, library members, the thunks of
old-form import libraries, *and the functions that `/OPT:REF` drops later*. It is sorted by (size, number of relocations) with that unstable qsort, and in a group of equal functions the first *living* one stays. The survivor therefore depends on the number and the sizes of all functions the
original's objects held, dropped ones included. Those left no trace but a count: the Rich header has 157 short imports, ours 142, so 15 more imported functions were called from dropped code alone. The first address that differs, 0x401bb0, is such a survivor; it says nothing about our units.
The diagnostic above permutes the sorted list in an instrumented copy of the linker so that each group keeps the original's survivor; it is not part of link.py, and the normal link stays natural.

**4. What decides the order behind the last function (new rule, applied in part).** The compiler merges two streams of late functions *by position*: those of the precompiled header and those of the file itself (template instances, the ctype guard). An inline member of a precompiled class comes behind the
guard only if enough inline code stands in front of it in the precompiled header. Measured with sound.cpp and a header of N dummy inline functions (ten statements each) in front of the includes:

| N | place of `~Vector3 ~Matrix Transpose3x3 ~Sample` |
|---:|---|
| 0 | in front of 0x49adc0 |
| 34 | behind 0x49b380 |
| 46 | behind 0x49b550 |
| 50 | Transpose3x3 in front of 0x49b5a0, ~Sample behind it: the original but for the guard |
| 54 | ~Sample directly in front of the guard |
| 60 | all behind the guard |

- The dummies are a probe only, none is in the sources. Every function stays exact with them, so the bytes of a function cannot show this.
- The windows of the units agree: mesh_set.cpp has exactly the original's order with N = 25 to 40 (`<stdexcept>`'s members between `_Tidy` and `_Eos`), config.cpp up to about 38, sound.cpp needs about 50 to 54 for sound.h; car.cpp's tail is right with 100 and not with 30.
  So the original's precompiled header had much inline code in front of `<stdexcept>`, and more between it and the game's classes.
- Which header that was is **not known**. All of our own headers together (162) are not enough, nor are `<fstream>`, `<map>`, `<queue>` and `<algorithm>`; `<math.h>`, `<complex>` and d3d.h with `D3D_OVERLOADS` each move the functions in the right direction. The vector inlines of the DirectX 8 SDK
  (d3dx8math) would fit in kind and size, but the toolchain does not have them and nothing in the image proves them.
- config.cpp has a natural answer: with `<windows.h>` and `<math.h>` in front its late functions stand in the original's order, all but `compare` 0x409500 and the place of the two shared bodies 0x409690 and 0x409700 among the entry destructors.
- An implicit member (`~queue`, a deleting destructor) stands directly behind the first function that needs it; but if an inline function *in the precompiled header* already needs it, it stands with the others of that header. This explains the exceptions of rule 5 below (config.cpp, sound.cpp, car.cpp).

**Repaired in the sources with these rules** (all functions stay exact)

- *`m_speechQueue` and the keyboard queue are `std::queue`, not `std::deque`.* 0x4985b0 stands directly behind the constructor of SoundSystem, the place of the implicit `~queue`. With it `QueueSpeech` needs no steering (the wrapper PopFront is gone), the constructor needs less, and
  input.cpp no longer needs `#pragma inline_depth(0)`: 0x4b73c0 and 0x4b7490 are queue's constructor and destructor. Open: our `~queue` in input.cpp stands behind the first initialiser, the original's behind the guard.
- *`LightRec()` 0x464a70 and `ConfigEntry()` 0x409670* are inline members (`Transpose3x3` 0x49b570 was one too while it belonged to the stand-in class Matrix; as a member of the real SceneTransform, SoundSystem::Update expands it, so it is out of line again since iteration 358); `SceneTransform::SetInverseOf` 0x472c90 is an inline function of a game header (the engine's TraceNodeSweep calls it, so the engine did not see the body).
- *The config entries are ordinary classes*, no template: their destructors stand behind the guard. The pointer `g_tidy` that forced `_Tidy` is gone.
- *0x403c90 is `ReplayFiles::ReplayFiles()`*, in front of the class's first function, and not a stand-in; the constructors of ReplayFiles and SaveGame moved from game.cpp to their own files.
- *Nine dead stand-ins are gone* (StageUcopy, StageUfill, StageConstructPair, SoundHolder416000, CpRecord, PtrArray::At, MaterialSprite::ScalarDelete, LoadScreen::Self, DequeIterator): the objects emit the real function in each case, and the dead copies only disturbed the list of cause 3.

**Leads that failed or are open**

- `MouseInput::GetPosition` 0x4243c0 stands among the inline members behind the guard of car_select_menu.cpp. Written inline, LobbyScreen::Draw 0x43b1d0 and four functions of race_mode.cpp (0x489300, 0x48b620, 0x48bd10, 0x48cf80) change; it stays an ordinary function of control_menu.cpp.
- `Vec3::operator*(float)` 0x40b0c0 stands behind the guard of stage_sign.cpp, in front of `TriCollector()`: an inline member. Written so, StageSign::Step 0x40a850, CarBody::Respond 0x41ef60 and Car::PhysicsStep 0x45bc20 change.
- 0x4a8560, the deleting destructor of Texture, stands behind the guard: an inline function of the precompiled header needed it. Ours stands behind the first constructor.
- `IntVec::Resize` 0x4b83a0 is a stand-in for `std::vector<int>::resize` in draw_context.cpp's part; no object of ours emits the real one.

Where the older text below says otherwise, this holds; in particular the import libraries did not come "from a newer SDK" alone, and the order inside the import tables is qsort's.

## Where it stood (2026-12-25, iteration 355)

**98.46 % of the readable bytes (1029237 of 1045302) are right wherever the linker put them, 24.15 % stand at the original's address as well; with the function order forced 67.33 %.**

- **.text has the original's size to the byte** (game code 770048, runtime 75696, zlib 17920, exception funclets 49756), so .rdata, .data and .rsrc start on the original's pages.
  zlib, nearly all funclets and .data stand at their addresses now.
- **0x495640 was a static function.** `/OPT:ICF` of LINK 6 merges in three groups that never mix: inline or template functions (0x402c90 is the empty one), public functions defined out of line (0x48e660), and
  *static* functions (0x495640). Tested with a small program: same bytes, same section flags, only the storage class differs. Size-optimised code (`#pragma optimize("s")`) is a further group, but there the linker
  fills the gap with 0xCC, and the original has 0x90. Earlier rounds could not see it because link.py made all static functions public; it leaves them static now, and the ordered link, where
  `/ORDER` needs public names, separates them by another COMDAT selection type.
- *Use it as evidence:* an address in the original shared by functions of two groups is impossible, so a static function never shares its address with a public one.
- **.rdata: 47 bytes short, traced.** 48 bytes are the six entries without cleanup in the unwind table of Game::CreateTextRenderers (0x4e7a98; tested: with six dead `new` our .rdata is 65855 bytes). The remaining byte
  too many is in the import tables, whose names stand in another order; the constants in another form (below) add nothing, their gains and losses cancel (32 bytes each).
- *Ordered link: one place left*, the thunk 0x4a4b06, which only `/ORDER` moves. The pair 0x403c90 / 0x490ad0 is right in this link.

Where the older text below says otherwise, this holds.

## Where it stood (2026-12-24, iteration 348)

`python3 -I tools/link.py` (after `match.py`) links the program and ends with one table: how many bytes of the original our linked image reproduces.

**98.04 % of the readable bytes (1024831 of 1045345) are right wherever the linker put them; 7.21 % stand at the original's address as well.**

| | bytes | equal, same address | equal, moved | encrypted | rest |
|---|---:|---:|---:|---:|---:|
| game's code | 770048 | 31815 | 736164 | 0 | 2069 |
| runtime library | 75696 | 1933 | 46855 | 20120 | 6788 |
| zlib | 17920 | 1003 | 16903 | 0 | 14 |
| exception funclets | 49756 | 5696 | 35734 | 0 | 8326 |
| .rdata | 65854 | 16267 | 46318 | 0 | 3269 |
| .data | 86191 | 20066 | 66077 | 0 | 48 |
| total | 1065465 | 76780 | 948051 | 20120 | 20514 |

How to read it. A byte counts if it is the same; the four bytes of an address count if they lead to the same function or variable, wherever that stands in our image. "Same address" is the strict number: the linked file as it is.
"Moved" bytes are right but stand elsewhere, because the linker put a function, constant or import in another place. "Encrypted" is the part of .text that the copy protection stores
encrypted (0x4c0000..0x4c4fff); it cannot be compared. The number does not cover the resources (equal), the relocation table, the file header's time stamp and the sections the copy protection added.
**The strict number is low for two reasons, and it jumps.** The first body the linker places differently (0x401bb0) moves nearly everything behind it. And the original's .text ends at 0x4e000c, 12 bytes into a page: ours lacks one 16-byte function (0x495640) and
ends just below it, so .rdata and .data start one page (0x1000) too low. Before the 144 bytes of extra bodies were removed they hid that, and the strict number was 14.49 %. So it can fall when the program gets better: use the "moved" total to judge a change.
With the functions forced into the original's order (`/ORDER`) it is 10.35 % (69.52 % while the sections stood on the right page).

| | original | iteration 347 | now |
|---|---:|---:|---:|
| .text, the game's own code | 770048 | 770176 | 770032 |
| .text, runtime and import thunks | 75696 | 75540 | 75680 |
| .text, exception funclets | 49756 | 49788 | 49756 |
| .rdata | 65854 | 65761 | 65807 |
| .data, initialized part | 86191 | 86167 | 86191 |
| .data with .bss, without page rounding | 596584 | 596264 | 596200 |
| address fields filled in by the linker | 26312 | not noted | 26311 |
| public .data items in order | 154 | 152 | 154 |
| runtime members in order (of those located) | 145 | 137 | 144 |
| imported functions | 193 | 192 | 193 |
| functions in the original's order | 2111 | not noted | 2044 |
| distance changes, by units / ordered | 0 | not noted / 3 | 132 / 5 |

**What was wrong and is right now** (each from the image: a constant's place, a table, the order of the library members, a vtable or a call)

- *A bug the function comparison cannot see:* `Stage::LoadConfig` patches a digit in "CPUSplit0" and "CPUFTCSplit0" and then read the unpatched literal. The linked program would have used split 0 ten times. It reads the patched name now.
- The three lights share one destructor: `~Light` is inline (0x4ba5f0, behind the guard of light.cpp). `QuadPoints` in glyph_font.cpp was the `SpriteQuad` (one destructor, 0x4a94c0). Both had left extra bodies in the image.
- 0x402c90 is not a function of hash_map.cpp; it is the empty inline body behind the guard of mesh_set.cpp, which all empty inline functions share. The empty constructor of model_file.cpp's matrix is inline as well.
- The game uses `cout`, not `cerr`, in controller_input.cpp, and `stricmp`, `strnicmp`, `itoa` without the underscore. That puts 144 of the 145 located runtime members into the original's order.
- `GetSystemTimeAsFileTime` is imported because the runtime's `clock.obj` is in the original: its start-up function `__inittime` stands at 0x4c21ec and in the C initialiser table (0x4f2490). `clock()` itself was dropped, so only a function the linker dropped called it, in a unit
  between gcdkeys.c and net_race.cpp. Which one is unknown. We have no such function, so link.py adds a bare reference (`libref.obj`, no code or data) instead of an invented one.
- Constants: several literals or divisions that were named constants, or the reverse; the constants nobody reads (0x4e205c, 0x4e2060, 0x4e2290..0x4e22b0, 0x4e22e0, 0x4e2310) and one variable (0x4fdf2c; which of three units holds it is a guess).
- .data: service_menu.cpp's tables in the original's order with the unread 970.0f (0x4f9f8c), the TGA signature as an array (0x502170), and the icon table at 0x501138, whose unit is a guess. `mkdata.py` no longer writes empty sections, which had added 12 bytes of padding.

**What still differs, and why**

- *Which of several equal bodies stays* (first at 0x401bb0). LINK 6 sorts all functions with an unstable sort and keeps one of each equal group; the choice depends on the whole list, including functions that were dropped and that we do not know. Most functions out of order, two
  runtime helpers (22 and 43 bytes) and the moved bytes follow from this. It cannot be set in a source.
- *The ordered link has 5 places instead of 3*: 0x495640 and what follows it (2), the thunk 0x4a4b06 (1), and two from the group `return this` (0x403c90, 0x490ad0), whose out-of-line and inline copies `/ORDER` puts the other way round. That pair comes and goes with the choice above.
- *0x495640*, an empty function called once, from 0x495521. The original keeps it apart from 0x48e660, the empty body of the other out-of-line functions. Ours are the same bytes and flags, so the linker merges them. Cause unknown (making it `static` changes nothing).
- *0x4a4b06*, a call thunk of dinput8.dll: right in the normal link; only `/ORDER` moves it.
- *.rdata, single constants (4 bytes each)*: 42.0f, 166.0f, 0.5f in vid_image.cpp, 1/32767 in car_debris.cpp and the zero of trace_ray.cpp have another form in the original, but with it the function does not match (the notes are in the sources). A double 1.0 (0x4e2978) is first used by a
  dropped function between texture.cpp and vid_image.cpp.
- *.rdata, import tables*: the original's import libraries came from another SDK (Rich header); they decide the order of the functions inside 7 of the 11 DLLs.
- *.rdata, size*: 47 bytes too few. 40 bytes of exception tables of the extra bodies had hidden most of that until now. The constants above account for part; the rest was not traced.
- *.bss*: 260 bytes at 0x564614 (between gcdkeys.c's and net_race.cpp's variables) and 72 at 0x508c18 (between track_select_menu.cpp's and car_animation.cpp's) that nothing refers to, so nothing says what they are; they are not filled. The rest are steps of 4 to 40 bytes, mostly alignment behind these.
  gcdkeys.c's variables lie by a hash of their names, and our names are not the original's. The two guard bytes of TextColors (0x508be4) stand between the colours in ours: the compiler puts them behind if an earlier function names the colours; no such function is in the image.
- *Rich header*: 158 C++ objects against 157 (ours counts dxguid.cpp, a library in the original), and two C runtime members fewer; which ones is unknown.

Everything below is older; where numbers differ, the ones above hold. **The linked file must not be shared (it holds the game's data).**

**2026-12-24, iteration 347:** 157 C++ and 4 C units as in the original (`analysis/units.csv`), 2109 of 2111 functions exact, no stand-ins.
.rdata 65761 of 65854 bytes, .data 86167 of 86191, .data with .bss 596264 (original 596584 without page rounding); with the function order forced, 3 distance
differences (+0 and -32 bytes). Start and `setup` of this link: same screenshots and same files opened as the original. Numbers further down are older where they differ.

State of 2026-12-24 (iteration 341, part 2: 2108 of 2110 functions exact). Repeat with `python3 -I tools/link.py` (25 s, after
`match.py`); `--list PART|all` prints what is behind each number. **The linked file must not be shared (it holds the game's data).** It was
first started on 2026-12-24: see "Running the linked program".

It links: exit 0 without `/FORCE`, no unresolved and no duplicate symbols, with 78 stand-ins (68 other names of our own functions,
7 names whose original address holds a merged body, 3 `int 3` stubs for zlib). The list is `build/link/stubs.txt`.

## Settings of the original

| Setting | Value | From |
|---|---|---|
| Linker | 6.0, build 8447 | PE and Rich header |
| Base, subsystem, versions | 0x400000, Windows GUI, OS 4.0, subsystem 4.0 | PE header |
| Alignment | sections 0x1000, file 0x1000 (LINK 6's default `/OPT:WIN98`) | PE header |
| Stack, heap | 1 MB reserved, 4 KB committed, each (defaults) | PE header |
| Relocations | kept: `/FIXED:NO` | flag and `.reloc` |
| `/OPT:REF,ICF`, no incremental link | identical functions share an address, no padding thunks | code |
| Entry point | `WinMainCRTStartup` of LIBCMT; the header's entry belongs to the SecuROM sections | NOTES.md |
| Sections of the linker | .text, .rdata, .data, .rsrc, .reloc (`.cms_t`, `.cms_d`, `.idata` were added later) | section table |
| C and C++ runtime | static, multithreaded: LIBCPMT, LIBCIMT, LIBCMT | below |

Eleven header fields of our link are equal to the original's; stack, heap and base are passed on, the others follow from the linker and options.

**Library order**, from the linker's own import table and the order of the code: units up to 0x4a4b00, then binkw32, mss32, dinput8 (their
call thunks at 0x4a4b00 and 0x4a4b06 stand between two units), units from 0x4a4b10 on (`file.cpp` ...; inference: a shared library
or a second group of files), winmm, kernel32, user32, gdi32, advapi32, shell32, ole32, LIBCPMT, LIBCIMT, LIBCMT, wsock32, zlib. With this order
the 11 DLLs come out in the original's order. One import is missing in ours: `GetSystemTimeAsFileTime`; no direct reference to it is visible in the original.

**Runtime.** Compared by their bytes outside the encrypted range 0x4c0000..0x4c4fff, 57 functions of LIBCMT are in the original in the form only LIBCMT has, against 2 for LIBC (short
functions that both can explain); LIBCPMT 44 to 0, LIBCIMT 18 to 0. Our link takes 195 members of these libraries; 145 were located in the
original (by signature or by our calls), 127 of them in the same order, and the size differs by 156 bytes of 75 KB. The other 50 are mostly in
the encrypted range, where nothing can be compared. No runtime function is also defined by an object of ours (no LNK4006, no LNK2005).
`match.py` compiles without `/MT`, so the objects ask for LIBC; the link overrides that.

**Resources.** 9 entries, taken from the user's own exe into `build/link/rsrc.res` and passed through CVTRES: equal after the link.

**zlib.** The code at 0x4cf7b0..0x4d3daf is inflate 1.1.3 (version string at 0x4e36b9). It is the only library without a source or `.lib` here.
2026-12-24: it has one now: `third_party/zlib-1.1.3` compiled with `/Od` is byte-exact, and linked as `zlib.lib` it has the original size (17920) and order.

## Comparison

`units`: objects in the order of the original's units. `ordered`: the same objects, every function put in the original's order by `/ORDER`.

| | original | units | ordered |
|---|---:|---:|---:|
| .text, the game's own code (bytes) | 770048 | 775228 | 775228 |
| .text, runtime and import thunks | 75696 | 75540 | 75540 |
| .text, zlib (2026-12-24: 17920 in all columns) | 17920 | 0 | 0 |
| .text, exception funclets | 49756 | 49840 | 49840 |
| .rdata | 65854 | 64761 | 64761 |
| .data, initialized part | 86191 | 82068 | 82068 |
| .rsrc | 20288 | 20288 | 20288 |
| address fields filled in by the linker | 26312 | 26078 | 26078 |
| functions of the list in the image | 2110 | 2084 | 2084 |
| at their original address | 2110 | 12 | 25 |
| in the original's order | 2110 | 1874 | 2080 |
| places where the distance changes | 0 | 342 | 35 |
| first address that differs | - | 0x4013c0 | 0x4027d0 |
| static initializers | 265 | 277 | |
| aligned with the original, in its order | 265 | 263 | |

Few functions are at their address because one difference moves everything behind it. The number to watch is "places where the distance
changes": **35 in the ordered link, +3968 and -768 bytes in 770 KB.** Of the 26 functions not in the image, `/OPT:REF` dropped them
because nothing refers to that name; for 18 another name of the same body is there, 8 bodies are absent.

Static data has no names in the map file, so the data order is measured on public variables only.

## What the link shows that the function comparison cannot

1. **LINK 6 merges inline and out-of-line functions separately.** In our image none of the 2403 bodies holds both sorts (the tool
   asserts it). So one address in the original means one sort. 16 bodies are double in ours because we have some of their names
   inline and some out of line: 30 empty functions defined out of line share 0x402c90 with 102 inline ones; `SceneNode::Render`
   (0x4b3000), `RaceMode::SendState` (0x4890b0) and 0x495640 are the original's out-of-line copies of `ret 8`, `ret 4` and `ret`. This is
   evidence for where a function was defined, for every trivial function (`--list folds`).
2. **The game throws only `std::runtime_error`.** The one `logic_error` throw record in the original belongs to LIBCPMT (its copy constructor is 0x4bd14c). The members at 0x402750,
   0x4027b0, 0x4027f0 and 0x408ba0 are `runtime_error`'s; `UseLogicError` (unk_4024f0.cpp) and `ConstructLogicError` (config.cpp) name them
   wrongly, which gives second copies. Still thrown as another type: 3 `logic_error` in bink_video.cpp, `ColLogicError` in col_model.cpp.
3. **The mouse cursor has two storages** (behaviour bug): 0x57ba00 is `g_mouseX` (written by the mouse hook, read by the menus) and
   `MouseState::cursor` (written by SetPosition), both in input_mouse.cpp. The two other split items are constants and harmless.
4. **race_mode.cpp sees `std::string`'s private members as public**, so `_Grow`, `_Copy`, `_Split` get other names and second copies.
5. **One function is missing from our lists: 0x4b8580** (14 bytes: `operator delete` of the first member), called only by four unwind
   funclets (0x4df7b1..0x4df7db, members at +0x124, +0x138, +0x14c, +0x160). It is the 16 bytes behind 0x4b8340 in the ordered link. `linkcheck.py` cannot
   find it because it looks at pointers, not at jumps.
6. **The unit list adds up.** The Rich header counts 157 C++ and 4 C objects of the game's compiler; we have 171 and 3. Merging the units
   that share an initializer segment (13 fewer: 4024f0 into 401c10; 411170, 414330, 414750 into 40c790; 414fe0, 416240 into 414870;
   416f30 into 416e70; 4ade80, 4ae4b0 into 4ade40; 4b2530 into 4af230; 4b3050 into scene_object; 4b83a0 into 4b8b10; 4b9d30 into 4b9b20), nonport as C, winmain_init and
   import_thunks as no units, and the two missing units (guards at 0x40c4f0 and 0x4a4ab0) gives exactly 157 and 4. An inference, but each step has its own evidence.

## Running the linked program

`tools/playtest.py` starts an executable under Wine on an Xvfb display of its own, without sound, with a time limit; it takes screenshots, sends keys
and clicks, lists the opened files, and compares them with another run. Prepare once: a COPY of the Wine prefix (never the compiler's), and two copies of
the installed game with patch 1.01 unpacked over them, with DXVK's 32-bit d3d8.dll and d3d9.dll beside the exe: one with the 1.01 no-CD executable, one
with build/link/RallyTrophy.exe (link.py writes it read-only: `chmod 755` the copy). The zip spells `DEVICE/`: put its bbdx8.dll into the existing `Device/`.

The installer also makes empty folders the game writes into and never creates: `Data/Replay`, `Data/HighScores`, `SaveGame`, `ScreenShots`. Without them the first
finished stage ends in "File error: Cannot open file data/replay/replay1_1.ini" (2026-12-24).

    tools/playtest.py ref/RallyTrophy.exe  --prefix P --out out/ref  --do wait:8,shot:a -- setup
    tools/playtest.py ours/RallyTrophy.exe --prefix P --out out/ours --do wait:8,shot:a --compare out/ref/files.txt -- setup

State of 2026-12-24 (commit 964b1563, no source change needed so far). Each line was run with both executables; the files opened and their order are the same,
and every screenshot is equal in all pixels:

| Run | Reaches | Result |
|---|---|---|
| normal start | product key dialog | same; Cancel ends both with -1 |
| `setup` | setup dialog: languages, sound providers, renderer plugin, adapter, modes | same |
| `setup`, Advanced, three options changed, OK | writes data/device.cfg, exit 0 | same, device.cfg equal byte for byte |
| `setup` again | reads device.cfg back | same |

This covers the runtime's start, all static constructors, the archive reader, Miles' provider list, the renderer plugin, the settings file and the normal end.
**Not covered: everything behind the product key** (game window, menus, races). The game keeps the key in data/options.cfg of its own folder, not in the
registry or the prefix, so a new copy of the game asks for it. The owner has to type it once, or supply their own options.cfg; no test may
type, make up or bypass it. With that file in both folders the comparison can go on, and the split mouse cursor will matter then.

## What remains for a program that could run

1. ~~zlib 1.1.3 (inflate part)~~ Done 2026-12-24: `third_party/zlib-1.1.3`, `tools/zlibcheck.py`.
2. One storage for the mouse cursor (point 3 above).
3. The 75 names that need an alias: give the declarations the real class or signature. Until then the link needs `stubs.obj`.
4. The 4 throws of another type (point 2).
5. The generated data object (278 names) works but is the game's own data; a build from source alone needs those definitions.
6. ~~A first start under observation.~~ Started 2026-12-24, as far as the product key dialog. Before that: 6841 addresses in 2063 functions were followed through the image and are consistent; that check executed nothing, and
   the 2 inexact functions, the other functions and pointers inside data were not covered.

## What remains for a byte-identical program

1. The unit list (point 6 above), then the order of definitions inside the units: 164 out-of-line functions and 46 inline or template ones
   are out of the original's order (`--list units`); most are in RaceMode, NetRace, Player, Game, StageScreen and ModelObject.
2. The 35 places of the ordered link: inline or not (16 bodies), exception names, std::string access, and stand-ins for bodies
   the original has under another name, and 0x4b8580 (0x409690, 0x4096e0, 0x409700, 0x409720 are probably `ConfigValue<>`'s destructors, which we have as separate functions of the same four sizes; 0x40eb80, 0x4143e0, 0x414420).
3. The 2 inexact functions.
4. ~~zlib with the original's compiler options~~ (done 2026-12-24: `/Od`, linked as a library: 28 functions exact, same size and order), and the SDK import libraries of the original (16 objects by a newer implib: they decide the order inside the import tables).
5. All data in source, in the original's order, with the unused tables (0x500e9c..0x5012d0).
6. The time stamp, and the sections SecuROM added: the comparison target is the linker's output, which only the protected file is left of; 20 KB of its .text are stored encrypted and its import calls redirected.

## Update 2026-12-24 (iteration 343)

Points 2 to 5 above are done: `runtime_error` everywhere, one `MouseState::cursor` (include/mouse_cursor.h), no `#define private public`, and 0x4b8580 is
`Array<SceneNode*>`'s destructor (10 bytes, emitted by unk_4b7a40.cpp). Ordered link: **7 places, +16 / -144 bytes** (was 31, +3888 / -752); 2096 of 2111 functions
placed, 2095 in order; initialisers 274 against 265.

- Most second copies were stand-ins with an out-of-line body beside the real inline or template one. With the real class the call or expansion follows from the
  number of inline call sites (accessors) in the caller: NetRace, StageSign::Step and RainEffect::Update are exact with plain `std::vector`.
- An address of a function (qsort) that is `inline` and defined after its use gives an inline-kind body in place: 0x482850 beside 0x485ad0.
- Left: the guards 0x40c4f0 and 0x4a4ab0 of two units we lack, the import thunk 0x4a4b06, the empty 0x495640 that the original does not fold with 0x48e660
  (`static` does not separate them), and the order of 0x403c90 (out-of-line empty constructors) against 0x490ad0 (inline ones).

## Update 2026-12-24 (iteration 344)

Measured with `link.py --list all` after a full match (2106 exact, 2 NONMATCHING, 4 DIFF: Stage::Stage, LoadConfig, ServiceMenu::Init, RunAttract).

| | original | before | now |
|---|---:|---:|---:|
| .rdata | 65854 | 65129 | 65849 |
| .data, initialized part | 86191 | 82871 | 84471 |
| .data with .bss (the original's exact size is 596584) | 598016 | 588616 | 592264 |
| .text, the game's own code | 770048 | 771100 | 771100 |
| address fields | 26312 | 26100 | 26202 |
| functions out of order, inline or template / out of line | 0 | 61 / 15 | 45 / 11 |
| places where the distance changes, by units / ordered | 0 | 146 / 7 | 129 / 7 |

**Order inside an object** (tested with small sources and the game's flags):

1. Functions defined out of line, in the order of definition.
2. Implicit members, and inline functions of classes the precompiled header does not hold, directly behind the first function that needs them.
3. Template members, behind the last function.
4. The `ctype<wchar_t>::id` guard pair.
5. Inline members that are written out in a header of the precompiled part, in the order of declaration, BEHIND the guard. (Only if enough inline code stands in front of them in that header: iteration 356, cause 4.)

So a small function between a guard and the first real function of the next unit belongs to the unit in front, and was written in a class. Exceptions seen: when the group of 5 needs a template
nothing else needs, it comes before the guard (config.cpp); in unk_45e480.cpp and sound.cpp it does too, reason not known.

**Folded bodies.** The address of a merged group is not that of its first member: LINK 6 sorts all COMDATs with an unstable sort, and the survivor follows from the position in the whole list. Those addresses
(0x402c90, 0x403140, 0x4414c0, 0x490ad0 ...) can only become right when the whole list is equal; until then they say nothing about our units.

**Constant or literal.** VC6 puts a string literal into .data and a `const char x[]` into .rdata. That showed 46 named constants: the part names of the car and driver models, the camera file's path and the set of characters a player may type.

**Unused data**: an unused variable with external linkage stays in the image, an unused static one is dropped by the compiler. Defined now: 0x500ea0..0x5012cf (two tables of a pace-note editor; they lie where only the seven units without
functions, 0x4a1500..0x4a1750, can have put them), 0x500d0c, 0x500d24, 0x4ff06c, 0x5014f0, 0x4fe6e0 (four wide strings with the game's title) and 0x564768 (2048 bytes of .bss).

### What a byte-identical image still needs, in order

1. **The 6 inexact functions.** Stage::Stage is 30 bytes too long and RunAttract 4 too short: with 0x414490, which only follows from the first, they make 3 of the 7 places of the ordered link. They come first because their size moves everything behind them.
2. **Three small places of the ordered link**: the empty 0x495640 (16 bytes; we fold it with 0x48e660), the second copy of `AddTail` (`AddTailCall`, 16 bytes; goes with the string stand-ins of Car::Car), and the thunk 0x4a4b06 (ours stands with the import code at the end).
3. **Definition order**: 56 functions. About 20 are folded bodies (above). Known causes for others: `UIRect::GetTopLeft` / `GetBottomRight` are inline members in the original (see below); `Car::ResetMessage` and `LightRec` too, but Car::Car then expands
   ResetMessage (13 bytes); the `ConfigEntry` classes; `StageAnimator` and `WeatherEffect` are implicit or outside the precompiled part.
4. **.data, 1720 bytes, and .bss, about 2600.** The original has 636 zero words more in .data, probably variables initialised with 0 and alignment. Known and unread: 0x4fa7b0 (17 ints), a "0123456789" at 0x4f6068. Order: 134 of 148 public items of .data and 97 of 208 of .bss.
5. **.rdata, 5 bytes**; 96 of 105 public items in order.
6. **Stand-ins**: 34 other names and 5 folded ones in `build/link/stubs.txt`; 28 of them are string classes.
7. **Runtime, 236 bytes less than the original**, 129 of 145 found members in order, import libraries of a newer SDK (16 objects) and `GetSystemTimeAsFileTime`.
8. The time stamp and what SecuROM changed (see above).

**Lead for 3 and 6.** With the six small members of UIRect written in the class (the two getters make the difference), everything stays exact except three functions. GameScreen11A4::LoadLayout 0x4286d0 then comes within 18 bytes with twelve plain `push_back` and without its vector stand-in (if 4 of the 10 `SetEnabled(0)` stay
calls of the accessor and 6 are plain stores). SlotMenu::Frame 0x44ed90 gets too little inline budget (3104 of 3386 bytes), and SetupDlgProc 0x4a2440 is a symbol-count tie.

## Update 2026-12-24 (iteration 345): the data sections

Each data item of ours was put beside its address in the original, object by object. Up to the end of winmain.cpp's strings every distance in .data is now explained.

| section | original | before | now |
|---|---|---|---|
| .data, initialised | 86191 | 84471 | 85671 |
| .data with .bss (true size 596584) | 598016, rounded | 592264 | 595976 |
| .rdata | 65854 | 65849 | 65801 |
| address fields | 26312 | 26202 | 26300 |

**Rules found**

- A `static` variable that is not `const` stays in the object when it has an initialiser, used or not (VC6, tested). So tables in a header exist once per unit that includes it. (The note of iteration 344 that VC6 drops an unused static one holds
  for `static const` and for variables without an initialiser.)
- A variable initialised with 0 lies in .bss, also with `= 0` or `= {0}`. The missing zeros of .data were padding and tables, not variables set to 0.
- An array of structures starts at a multiple of 8, an array of `int` or `float` at a multiple of 4. This shows types: `g_arcadeTyreDynamics` and `g_aiWander` are arrays of structures.
- In an object the variables come in the order of their definitions (an `extern` declaration in front does not count), then the string literals. A text in front of the variables is an array.
- C puts external variables without an initialiser behind all other data (common symbols).

**Causes, largest first**

1. The tables of the pace-note editor are static in headers: include/editor_note_icons.h and include/editor_stage_icons.h. unk_414fe0.cpp has both (0x4f52c8, 1060 bytes), and so has one of the units without functions (0x500ea0). The second one is also in
   unk_491fb0.cpp in front of `g_nextScreenshot` (0x4ff918, 408 bytes): **still to do there**; tried, RunAttract keeps its 751 bytes. Two zero words (0x4ff910) stand in front of it, not explained.
2. .bss: `g_printText` 4096 bytes (was 2048), `g_creditText` 512 (was 256), a fourth 256-byte table beside the three of the shadow colours, and the variables of gcdkeys.c, which are static. The new sizes are read from the free space behind each variable.
3. Unread items added: 24 ints at 0x4fa794, a "0123456789" at 0x4f6068, " N" at 0x4f7610, 1 at 0x4fe6a0, 148 at 0x4f8f18.
4. Arrays that were literals: the high-score path, "No Sound", one of the two "None", the digits of unk_441370.cpp.
5. 65 layout values were writable statics; they are `static const float` in .rdata. 19 named constants whose address other units share are literals now (`#define`).
6. gcdkeyc.c is two objects: the answer to the challenge, and gcdkeys.c, whose data starts with the 64-byte name of the key server.

**Still open**

- .data, 520 bytes: 408 and the 8 zero bytes in unk_491fb0.cpp; about 100 in unk_445e80.cpp, whose tables are `const` (.rdata) in ours. The original's order there: 0x4f9ca8 `g_rallyTabTextIds`, 0x4f9cc0 `G_names`, 0x4f9cd8 `G_icon`, 0x4f9cf0 `SMH_PartText`,
  0x4f9d0c `SMH_PartSprite`, 0x4f9d28 `G_values`, 0x4f9d3c `G_left`, 0x4f9d50 `G_right`, 0x4f9d68 `g_rallyInfoKeys`, 0x4f9f78 "0123456789" (an array), 0x4f9f84 `SMI_TITLEX`, `SMI_TITLEY`, 0x4f9f8c 970.0f (unread), `SMI_RALLYY`, 0x4f9f94 `SMD_TABX` and the rest, 0x4f9fb0 `SMA_Keys`.
  In the other direction, 64 bytes too many in unk_427600.cpp: its explicit instantiation of `std::vector<UIRect*>` brings `vector::at` and two type descriptors.
- .bss, 88 bytes: 260 unread bytes at 0x564614 (gcdkeys.c, md5c.c or nonport.c) and 72 at 0x508c18.
- .bss order: VC6 does not write variables without an initialiser in the order of their definitions; the rule is not known.
- Stage::LoadConfig: with the key tables where the original has them (all but the flare keys behind the function), it is exact with 7, 12, 56 or 57 more symbols in front (so 7 or 8 fewer should do the same: the rule counts mod 64, not compiled). With the tables in front of it no number of symbols makes it exact.
- The 5 ordered places and the 44 + 13 functions out of order are unchanged.
- .rdata: 53 bytes too few now (it was 5 while the layout values and tables lay in the wrong sections and hid each other); not traced yet.

## Update 2026-12-24 (iteration 345, second part): how the original was compiled and linked

| | original | before | now |
|---|---:|---:|---:|
| public .bss items in the original's order | 209 | 98 | 209 |
| public .data items in order | 154 | 148 | 152 |
| .data with .bss (true size 596584) | 598016, rounded | 596456 | 596264 |
| .rdata | 65854 | 65705 | 65721 |
| runtime members in order | 145 | 129 | 137 |
| places where the distance changes, by units / ordered | 0 | 137 / 4 | 125 / 4 |

**The original was compiled with a precompiled header (/Yc and /Yu).** VC6 lays out variables without an initialiser in two ways (tested with small sources):

- without a precompiled header, and with /YX: by a hash of the name. Definitions, uses and linkage have no influence. C files are always so (gcdkeys.c: its names are ours, so its order is not right);
- with /Yu: from the last to the first, by the first use or definition of the variable in the file. The original has this order. The constructors prove it: the initialisers of the HUD positions of unk_4856e0.cpp run against the addresses.
- Variables written `= 0` come behind these, in the order of definition (seven in winmain.cpp, behind `std::_Ios_init`).

So the addresses in .bss give the order of the definitions in the original's files, and `match.py` now makes a real precompiled header of each file's leading `#include` lines. All matches held but one symbol-count tie.

**What was in the precompiled header.** `#pragma hdrstop` in a source ends the precompiled part. Two things tell that a header was outside:

- its static tables are in the object although nothing reads them (VC6 drops them if the header is precompiled): the editor's icon tables;
- its inline and implicit members stand behind the first function that needs them, not behind the ctype guard. In unk_472c90, unk_46fdf0, unk_441370, unk_4303e0 and unk_40c790 that is the unit's own header or that of its base class.

**The units from 0x4a4c20 on were a static library.** LINK puts everything from libraries behind the last .obj. In the original the call thunks of mss32.dll and dinput8.dll and the 22 DirectX GUIDs (0x4e27d0) stand in the middle, so what follows them came from a
library too. With `engine.lib` (39 objects) on the command line behind mss32, dinput8 and binkw32, the thunks and all 39 units fall into the original's order. link.py does this now.

**Float constants.** VC6 names a literal by its 80-bit value. `x / 1000.0f` becomes a multiplication by the unrounded reciprocal, which is another constant than `0.001f` with the same four bytes. So two places for one value mean a division, or a named constant. Named constants
of a file form one block in front of its literals and vtables. 15 divisions and about 20 named constants were found this way.

**Objects with an empty constructor and destructor.** The eleven `g_unusedPoint` of unk_40c790.cpp did not exist: their initialisers belong to the eleven water and river values at 0x5083e8. In winmain_preinit.cpp the same holds for `g_screenScaleX` / `g_screenScaleY`, which are one
Vec2 in the original. With `g_screenScale.x` / `.y` everywhere all but four functions stay exact: LobbyScreen::Draw 0x43b1d0, ReplayMenu::DrawReplayDetails 0x44c580, GameScreen1E9C::Setup 0x42c400 and DrawRanking 0x42ddc0, which differ in what is expanded of std::string. Since iteration 347 it is one Vec2 here
too: a member read costs the inliner two nodes more than a global, and one accessor in each of the four (in DrawSlotDetails and DrawRanking of the record, in Draw and Setup of the scale) pays for it.

**Function order.** For all but four of the misplaced functions our object of the right unit holds the same body, so no use of a template is missing or too many. What is left is the choice among folded bodies, which follows from the whole list, and the
place behind or in front of the guard in config.cpp, sound.cpp and unk_45e480.cpp. The four: SoundLayer's constructor and destructor (0x464a90) and two members of ConfigValue (0x4096e0, 0x409720) lie behind the unit border of units.csv.

**Still open**

- .rdata, 133 bytes: about 30 for an import of `GetSystemTimeAsFileTime` (probably the runtime's clock(), a guess); 76 are constants of functions the linker threw away (particle emitters around 0x4e2290..0x4e2327); the rest are separate places of equal values.
- .data, 24 bytes. .bss, 320 bytes: 260 unread at 0x564614, 72 at 0x508c18.
- The guard bytes of TextColors (0x508be4) stand in front of all ten colours, ours between them.
- Ordered link: 0x495640 (an empty function the original does not fold), `AddTailCall` 0x4aed60 (string stand-ins of Car::Car). The thunk 0x4a4b06 is right in the link by units; /ORDER moves it to the end.
