# RallyTrophy.exe 1.01: analysis notes

Target: `orig/RallyTrophy.exe`, the official Patch 1.01 build
(sha256 `2d5b2632a6467edb31eb43e8decf237d47e11d62e9b6f37bf8d528e4ad0d83b7`, image base `0x400000`).

## Toolchain (from the Rich header)

| Objects | Tool | Build | Meaning |
|---|---|---|---|
| 157 C++, 4 C | cl (Utc12) | 12.00.8966 | **VC6 SP5**: the game code |
| 1 C | cl (Utc12 PP) | 12.00.8943 | VC6 SP4 Processor Pack: one object |
| 153 C, 20 C++ | cl | 12.00.8047 | VC6 static libraries (CRT) |
| 1 C, 14 C++ | cl | 12.00.8168 | VC6 RTM: a prebuilt third-party or SDK lib |
| 35 | MASM | 6.13.7299 | CRT assembly |
| 16 | implib | 7.00.9210 | Import libraries from a newer SDK |
| 1 / 3 | VS2002 C++ / linker | 8830 / 8755 | SDK static libs (probably DirectX 8 SDK) |
| - | link | 6.00.8447 | **VC6 SP5 linker** |
| 1 | cvtres | 5.00.1735 | Resources |

Build IDs looked up in [richprint's comp_id.txt](https://github.com/dishather/richprint/blob/master/comp_id.txt).
To match, build with **Visual C++ 6.0 SP5** (`cl` 12.00.8966, `link` 6.00.8447).

## SecuROM

- The PE entry point (`0x591fdc`) is SecuROM's loader in `.cms_t`/`.cms_d`, which has its own statically linked CRT. It isn't game code; ignore it.
- `0x4c0000`–`0x4c4fff` (20 KB) of `.text` is encrypted. It contains the real entry point `0x4c2652` (`WinMainCRTStartup`) and the surrounding VC6 CRT functions (all unaligned). It's library code, so it isn't decompiled.
- Every import call in game code (`call [__imp_X]`) was redirected to one dispatcher slot, `0x59b2f8`. [`api_callsites.csv`](api_callsites.csv) maps all 304 sites to their real API; `tools/securom_api_map.py` generated it from the official exe plus a locally prepared reference exe with the same code and a resolved import table.
- Matching compares the pre-SecuROM code. Import-call operands are relocations, so they're masked anyway.

## Analysis database


Analyse a locally prepared reference exe with the same code at the same addresses but a resolved import table, so Ghidra types every API call. Analysing the official exe produces broken stack tracking around the ~300 dispatcher calls. **Match against the official exe.** The reference exe is not part of this repository.

[`functions.csv`](functions.csv) is the full Ghidra function inventory (entry, size, alignment, name source), exported by [`../tools/ghidra/ExportFunctions.java`](../tools/ghidra/ExportFunctions.java).

## Build and matching environment

- **Toolchain** (`toolchain/`): VC6 Professional (1999 MSDN disc) with the SP5 English files laid on top, all names lowercased. The SP5 code generator is hidden on the disc as `enu/os/system/msvcep.dll` and installs as `c2.dll` 12.0.8966. Versions: cl 12.00.8804 (driver), c1 8867, c1xx 8964, **c2 8966**, link 6.00.8447. Compiled objects carry `@comp.id` 0x000A2306 (C) and 0x000B2306 (C++), the same as the game's Rich header.
- The VS6 disc stores some headers under 8.3 names that its installer renames; the toolchain now has the long names too (`algorithm`, `exception`, `functional`, `stdexcept`, `streambuf`, `strstream`, plus a few COM/SDK files), taken from `SETUP/VS98PRO.INF`.
- **Flags: `/O2 /Oa /G6`** (C++ files also `/GX`). `/G6` fixed scheduling (`0x4a1ad0`); `/Oa` (assume no aliasing) was found by sweeping flags over the NONMATCHING set: it fixed three of them without breaking any existing match. Symptoms of a missing `/Oa`: same size, but a stack slot/register difference and reloads of values the original keeps cached. `RT_EXTRA_FLAGS="/Ox" python3 -I tools/match.py` runs such a sweep.
- `tools/vc6.sh <tool> args...` runs cl/link/dumpbin under Wine in distrobox `rt-vc6` (Wine prefix `~/.local/share/wineprefixes/rt-vc6`). It works from the host or inside the container.
- **Match loop:** `python3 -I tools/match.py [files]` compiles everything under `src/` and checks each `/* FUNCTION: RALLYTROPHY 0x<addr> */`-marked function against `orig/RallyTrophy.exe` with `tools/objcmp.py`. Linker-filled fields are masked, and a disassembly diff is printed on mismatch.
- **NONMATCHING:** mark a function `// NONMATCHING: RALLYTROPHY 0x<addr>` (with a note on what differs and what was tried) when it's logically right but not byte-exact after a time-box. match.py compiles and reports it without failing.
- **`tools/try_variants.py SOURCE 0xADDR variant.cpp...`** swaps alternative definitions of one function in turn (each variant file holds a full definition with its marker) and reports MATCH/DIFF for each, without touching the source.
- reccmp 0.1.7 can be installed in an optional local virtual environment for whole-exe comparison once there's a linked build, using the reference exe above as its "original" so import calls resolve to names. The environment is not tracked.

## Code layout (`.text`)

| Range | Contents |
|---|---|
| `0x401000`–`0x4bcfc6` | **Game code**: about 1,690 functions, 714 KB, all 16-byte aligned (exception: `0x4a4b06` is the DirectInput8Create import thunk) |
| `0x4bd000`–end | VC6 static libraries: CRT, C++ standard library, old `iostream.h` library, EH helpers, math. Starts with `operator delete` (`0x4bd000`). Linked from LIBC/LIBCP/LIBCI; not decompiled |

RTTI is **off** (`/GR-`). Type descriptors exist only for thrown types: `exception`, `file_error`, `assertion_error` and the standard exceptions. The release build has no `__FILE__` strings, and none of the shipped binaries has a PDB path.

`Device/bbdx8.dll` (the D3D8 renderer plugin) has the same VC6 SP5 compiler plus VC6 RTM (8168) objects, like the game. The 15 RTM objects are probably a shared Bugbear base library.

## Landmarks

| Address | What |
|---|---|
| `0x4c2652` | `WinMainCRTStartup` (encrypted in the official build) |
| `0x4a1b40` | `WinMain` |
| `0x4a3390` | Display-mode / renderer init: creates the "Rally Trophy" window through the device-plugin interface |
| `0x4a1770`–`0x4a1ab0` | Global-object initialisers in WinMain's module, including the display-mode list at `0x56b968` (64 × 20-byte entries) |
| `0x4a1820`, `0x4a4170`–`0x4a43b0` | Start-up registration check and its dialog |
| `0x4a4440`/`0x4a45c0` | Settings file load/save (`Settings` at `0x56b8c8`, 0x98 bytes, magic 0x20011015) |
| `0x4a4660`/`0x4a4870` | Progress file load/save (`Progress` at `0x56b700`, 0x1c8 bytes, magic 0x20011217); snapshot of option blocks `0x501300`–`0x5014ef` |
| `0x4a1b40` | `WinMain`: settings → progress → key dialog → setup dialog (`0x4a1fe0`) → display init (`0x4a3390`) → game flow (`0x4a3ca0`), all inside nested try/catch |
| `0x4a3390` | Display init: window (device slot 0x2c, retried without flag bit 0), render states 5-9, 1/1024 and 1/768 scale factors, 24 shaders `data/shaders/*.sha` into slots 1-24 via `0x4a3390`→`0x4a3930`, device feature probes, then creates input/sound/game subsystems |
| `0x4a3ca0` | Game flow: JoWooD, Bugbear and intro videos (`data/video/*.bik`), loading screen, `Game` object (0x139894 bytes), then saves `data/options.cfg` |
| `0x4a1fe0` | Setup: loads `device/bbdx8.dll` (`T_56b980`), lists adapters into `Array<AdapterEntry>` at `0x56b968`, runs the setup dialog (resource 0x65, proc `0x4a2440`) |
| `0x404c80`–`0x40555f` | Language and text table (`src/language.cpp`): 20 languages, 419 texts, a ';'-statement / '#'-comment text format parser |
| `0x4bbdf0`–`0x4bc1db` | Renderer plugin loader `T_56b980`: LoadLibrary("device/bbdx8.dll"), `BeGetDevices()` export returns the plugin's `List<RenderDevice*>` |
| `0x57ba28` | Key states (256 bytes, indexed by virtual-key code); cleared by `T_56b0bc::ClearKeys()` (`0x4b7390`) |
| `0x4b7520` | `Timer` class (ctor/dtor/Update/Reset/GetCycles, matched) |
| `0x59b2f8` | SecuROM API dispatcher slot (see `api_callsites.csv`) |

### Library functions (VC6 CRT, called from game code)

| Address | Function |
|---|---|
| `0x4bd000` | `operator delete` |
| `0x4c1276` | `operator new` |
| `0x4c0d01` | `atexit` |
| `0x4c198b` | `srand` |
| `0x4c2414` | `wcslen` |
| `0x4ce290` | `_stricmp` |

### Decomp conventions learned so far

- An aligned switch table can follow Ghidra's body size after padding; compare its relocated entries too (mouse callback `0x4b6c10`). `objcmp.py` requires matching short padding, corresponding table relocations, and a known next-function boundary; verify local table targets independently.
- Source files are C++ (`.cpp`, `/GX`). Unknown modules are named `src/unk_<first address>.cpp` until we know what they are; functions inside stay in address order.
- Each global object with a constructor produces a 10-byte initialiser (`mov ecx, offset obj; jmp ctor`) and a 12-byte `atexit` registration of its destructor thunk. These are compiler-generated, so declaring the globals in the right order is enough to reproduce them.
- **Inline accessors:** Bugbear's classes use small inline getters (`GetWidth()`, `GetArg(i)`...). They change register allocation: a getter's result lands in a register (e.g. then spilled to one shared temp before `fild`), and a field read through a getter may be reloaded into a different register. When only registers/temps differ around member reads, try a getter. Likewise a computed call argument may have been a named temporary (`int value = x ? 12 : 0; f(9, value);`).
- **Store order = source order** (with `/Oa`): when a function's only difference is the order of stores into a struct/locals, write the assignments in the order the original performs the stores (see `0x4a1fe0`).
- Declaration order affects VC6 register allocation: in `0x4a49b0`, a local declared early but assigned after other locals was needed for an exact match. Try that when only registers differ.
- `delete p` on a class with a non-virtual destructor compiles to `mov esi,p; test; je; mov ecx,esi; call dtor; push esi; call operator delete`.
- Unknown classes are named after the global that holds them (`T_56b0bc`) until their purpose is known; vtables are declared with placeholder slots `vfNN` (slot N at `+4*N`).
- Message handlers compiled to `cmp`/`jne` chains were `if`/`else if`; a `switch` with consecutive cases compiles to `sub`/`dec` chains instead.
- Block layout: for `if (!x) { A } else { B }`, VC6 emits B inline and moves A out of line after the epilogue. A function whose failure path sits after the `ret` likely used this form (see `0x4a4660`).
- Functions Ghidra didn't find (only referenced as data, e.g. dialog procedures) go in `analysis/functions_extra.csv` (entry,size,note) so match.py knows their size.
- **Identical-code folding:** the linker merged identical functions, so e.g. `0x402c90` is every empty function at once (the release-build debug logger `FUN_00402c90(fmt, ...)`, trivial constructors/destructors passed to the vector iterators). Calls to it are calls to some empty function, not necessarily the same one in source.
- **C++ exceptions:** an `ebp` frame with `mov [ebp-0x10], esp` means a `try` block. The catch clauses, their order and types can be read from the FuncInfo the handler thunk loads (`mov eax, FuncInfo; jmp __CxxFrameHandler`): magic 0x19930520, unwind map, try map → HandlerType {adjectives, TypeDescriptor, catch object offset, handler}. Type names: `.PAD` = `char*`, `.H` = `int`. The catch handlers follow the function body; objcmp compares them too. `0x4c13ca(0, 0)` is `throw;`.
- **`switch` case order:** case bodies are emitted in source order (not numeric). Recover the order from the case blocks' stores and write the cases in that order. A `switch` mapping with `case 0 / case 1 / default` shows up as `sub eax,0; je ...; dec eax; je ...`.
- Dialog notifications: check the actual code value (e.g. 9 = `CBN_SELENDOK`, not `CBN_SELCHANGE` = 1); Ghidra doesn't name them.
- A function that walks two lists with one counter (Ghidra shows the same variable/parameter slot for both loops) reused one `i` in the source.
- A `switch` with a few non-consecutive cases (e.g. -1 and 1) compiles to a `cmp`/`je` chain with the default case inline.
- When a variable is set to a constant on one path, VC6 drops later tests of it on that path (e.g. `DAT_0057ba20` right after zeroing it). Don't add an `else` for that.
- The game has its own growable array template (`Array<T>` in rallytrophy.h: data, end, count, capacity, grow; inline `Add` reallocates with `operator new` + `memcpy` + `operator delete`). Spot it by the `count == capacity` check followed by `new((capacity + grow) * size)`.
- **`std::string` is used** (VC6 STL, reference counted: a count byte at `_Ptr[-1]`, 0/0xFF meaning unshared/frozen). Inline `assign`/`append` show up as "len > npos-2 → `_Xlen` (`0x4bd00b`)", then `_Grow` (`0x402980`) / `_Tidy` (`0x402700`) / `_Copy` (`0x402ab0`). Write plain `std::string` operations (`=`, `+=`, `c_str()`); `c_str()` is the "ptr ? ptr : \"\"" pattern.
- **Thrown types:** `push offset ThrowInfo; ...; call __CxxThrowException@8`. ThrowInfo = {attributes, destructor, forwardCompat, CatchableTypeArray}; each CatchableType = {properties, TypeDescriptor (name at +8), mdisp, pdisp, vdisp, size, copy ctor}. The first type is the thrown class (e.g. `std::runtime_error` in Config::GetInt).
- `std::vector::resize(0)` shows up as a size check, a zero stored to a stack slot (the default `T()` argument), then an inline erase/copy loop.
- **Inlining budget:** VC6 `/O2` inlines STL members (e.g. `std::string::compare`) in some functions but not others. For Config accessors, direct vector indexing reproduces the original out-of-line comparison; caching begin() changes inlining and register allocation. See loop 15.
- `.ini` files are read through `Config` (rallytrophy.h): Define(key table, entry count), Load, GetInt/GetString, Close.
- The game also has its own linked list `List<T>` (rallytrophy.h): nodes {next, prev, data}, list {head, tail, free, count, freeCount}; removed nodes go to a free list that the inline destructor deletes. Spot inline `RemoveHead`/`Remove` by "node->next = free; node->prev = 0; free = node; freeCount++; count--". `AddTail` (`0x4aecf0`) and `RemoveNode` (`0x414490`) are out-of-line instances shared by all pointer types (identical-code folding).
- **Keep original bugs.** A matching decomp reproduces them; mark them with a comment (e.g. `T_56b980::FUN_004bbff0` frees the wrong module).
- Inline `strcmp` (byte-pair loop ending in `sbb eax,eax; sbb eax,-1`) and `memcmp` (`repz cmpsd`) come from `/O2` intrinsics: write plain `strcmp`/`memcmp` calls.
- Windows `min`/`max` macros show up as duplicated comparisons (see `Timer::Timer`).
- A WinMain-module file starts with guarded initialisers for header statics (guard byte `0x5826d5`), so `0x4a1670` is the start of winmain.cpp.
- VC6 may store a local into a dead parameter's stack slot (e.g. a checksum local in `0x4a4170`); that's normal codegen, not a hint about the source.
- Loops whose result is only assigned at the exits came from `for (;;) { ... result = X; break; }`.
- An `rdtsc` in inline assembly is written with `_emit 0x0f` / `_emit 0x31` (VC6 SP5's inline assembler doesn't know the mnemonic).
- `0x4b73c0`–`0x4b751f` are VC6 STL `std::deque` template internals (4 KB blocks). They're skipped for now.

Distilled from the per-loop history; "(A: X)" means `NOTES-archive.md`, section X.

- Test header experiments in a scratch copy of the repository; concurrent full runs can race on `build/obj` (rerun) (A: Sound system, iteration 2).
- Shared-header edits can change unrelated files (setup dialog `0x4a2440`): keep module classes in their own header, run the full check after header edits (A: Sound system, iteration 2; Game controllers T_56b0b4).
- Renderer vtable calls: use a module-local class with only the needed slots, not a wider RenderDevice (A: Game controllers, iteration 8).
- A class too entangled to widen can be redeclared under another name with `// SYMBOL:` (CarObject); per-file view structs cast from `this` keep parallel edits mergeable (A: Derived race modes).
- Merge drafts by splitting on the FUNCTION/NONMATCHING markers, then re-read the `_$E` numbers (A: Networking T_56b0b8; Derived race modes).
- match.py masks relocated .rdata constants: a float literal one ulp off still MATCHes; check bit patterns (1/768 = `0.0013020834f`) (A: Derived race modes).
- `/FAs` shows frame slots; compile many variants as members of throwaway derived classes in one TU (A: Derived race modes).
- Store order is a first guess: `0x4989c0` matched only via a 720-order try_variants search (A: Sound system T_56b0b0).
- **Generated code.** Mark at file end: `// FUNCTION:` + `// SYMBOL: <COFF name>` + `typedef void Generated_<addr>();`; find names with `objdump -t` (A: Marking compiler-generated functions).
- Module-end stubs (guard bit 0 of `0x5826d5`, `atexit(0x402c90)`, 25 + 12 bytes) are the STL `_$E<n>` pair, one per .cpp; only TUs whose includes instantiate STL statics emit it (A: Derived race modes).
- `_$E` numbers depend on the whole TU (static guards, reference-bound temporaries use counters); module-end guard = higher number (A: Derived race modes).
- File-scope objects with inline ctor + empty dtor give four `_$E` COMDATs; static data member arrays give guarded dtor iterators (A: Networking T_56b0b8; Derived race modes).
- Vtable-only functions are often missing from functions.csv: dump vtables (A: Networking T_56b0b8). A template instance inside a range may belong elsewhere (A: Marking compiler-generated functions).
- **EH states.** Members/locals with a non-trivial (even empty) dtor get unwind states; the ctor's unwind table recovers layouts (Vec3 vs float[3]) (A: Sound system T_56b0b0; Derived race modes).
- By-value class params with a dtor take EH state 0 in the callee; with an out-of-line copy ctor and no dtor, none (A: Networking T_56b0b8; Derived race modes).
- A state store vanishes when an earlier-defined callee can't throw: leave callees undefined, keep source order = address order (A: Derived race modes).
- An EH frame in a trivial ctor can be `resize(0)`'s default-argument temp; `v.resize(0)`, not `clear()`, empties vectors (A: Game controllers, iteration 2; Derived race modes).
- Read FuncInfo (handler's `mov eax, imm32`) for EH locals and offsets (A: Derived race modes).
- **Inline budget / STL.** Early std::string/vector sites stay calls, later ones expand: pin sites with declared-only wrappers or hand expansion using `char_traits<char>::copy` (A: Derived race modes).
- Out-of-line STL calls in inlined code: derived wrapper defined under `#pragma auto_inline(off)` (A: Networking T_56b0b8).
- `push_back` vs `insert(end(), x)` via a local `vector&`, and element ctors, change inlining; a dummy inline call shifts the cutoff (A: Sound system T_56b0b0; Derived race modes).
- `std::string s("lit"); s += x` keeps `_Grow`/`_Eos` out of line; `= "lit"` inlines `_Eos`; `a = b` calls `assign(src,0,npos)` 0x4024f0 (A: Derived race modes).
- Allocator-byte read `mov al,[esp+X]` + out-of-line `_Tidy`: layout twin with `Ctor(const allocator& a = allocator()) : alloc(a) { Tidy(false); }` (A: Derived race modes).
- `resize(n)` / `+= c` are erase 0x408de0 / append(count, c) 0x408d10; string arrays copied via 0x408a80 need a layout twin (A: Derived race modes).
- **Floats.** `static const float` objects aren't folded (literals are); `literal * scale` order needs a non-const `static float`; `mov reg,[.rdata]` member stores come from an extern const (A: Derived race modes).
- fld/fstp float copies pass through inline float parameters (ctors, `SetScale`, `PassFloat`) (A: Networking T_56b0b8; Derived race modes).
- `(float)fabs(x)` per use; `(float)cos/sin` inline; sign tests may be integer (`*(const int*)&a < ...`) (A: Game controllers T_56b0b4; Derived race modes).
- VC6 re-associates float products: split into locals or `r *= e` statements; `x / 0.25f` becomes a multiply unless k is static const (A: Derived race modes).
- Inline float args go right to left onto x87; accumulator declaration order sets the x87 layout; `x*x+y*y+z*z` is emitted z, y, x (A: Networking T_56b0b8; Derived race modes).
- **Frames.** /O2 slots follow weighted reference counts; aggregates go below scalars; sibling-block locals overlap unless declared at function scope (A: Networking T_56b0b8; Derived race modes).
- The most-used constant takes a callee-saved register; open: shared fild temp slot (A: Networking T_56b0b8; Derived race modes).
- **-1 colour in a register** (`or edi,-1`, slot store, `push edi`, 4-byte larger frame): the callee takes `Color` *by value* and the caller passes the `Color` object (`f(..., color, ...)`, not `color.value`). Renderer slots 0x108/0x10c: call through `RaceDeviceSlots` (`DrawQuad((Vec2*)pos, (Vec2*)uv, color, ...)`); declaring `Color` in rallytrophy.h breaks 0x4a2440 (any extra type there does) (MenuScreen 0x438990).
- Cached `Player* p` vs repeated `m_players[i]->`, named pointer locals and `#define V ((View*)this)` change register choice (A: Networking T_56b0b8; Derived race modes).
- **Statements.** `a = b = v` stores the right target first; `G = m = v` stores the member first (A: Networking T_56b0b8; Derived race modes).
- `if (x != K)` vs the inverted test swaps blocks; read jump tables for shared case bodies (an empty case turns a table into a chain) (A: Game controllers, iterations 2-3).
- Constant ternaries compile branchless; the original often used if/else (A: Networking T_56b0b8; Derived race modes).
- Loops: `for (done = 0; done < dt;) { ...; done += step; }` keeps the shape; increment order matters; NULL-terminated arrays use an index (A: Derived race modes; Game controllers, iteration 4).
- `int r = 0; ...; return r` keeps 0 in a register; `test eax,eax` callers mean int, not bool; `bool b = (x == y)` gives `sete al; test al,al` (A: Derived race modes).
- Condition chains must read the member, not a local copy (A: Derived race modes). A call computed inside an argument list runs last: name it (A: Networking T_56b0b8).
- `x--` is `dec [m]`; flags-word load/or/store needs `*(volatile unsigned*)&f |= N`; `BYTE = int` narrows loads (A: Derived race modes).
- `memset` of small structs gives stores, larger `rep stos`; `= {0}` differs; 44-byte struct copies are `rep movsd`; /Oa elides copy-in/out temps (A: Game controllers, iteration 3; Networking T_56b0b8; Derived race modes).
- `delete p` adds its own null check; a shared empty dtor call needs an undefined out-of-line dtor (A: Networking T_56b0b8; Derived race modes).
- Mouse warps use an argument temporary with inline ctor and empty dtor (A: Derived race modes).
- **Types.** Empty-dtor classes (Color, Vec3) add EH states; use POD where the original has none; a user copy ctor on a small POD enables NRV (A: Derived race modes).
- `ObjectList<T>` (sound.h): out-of-line RemoveNode 0x414490, inlined AddTail (A: Sound system T_56b0b0). Bitfield clears: separate statements, not `&=` masks (A: Sound system, iteration 2).
- A thiscall that never reads `this` stays a member (A: Derived race modes).
- **Misc.** Any `__asm` forces an ebp frame and memory homes; `rdtsc` needs `_emit`; `far`/`small`/`big` are reserved or macros (A: Sound system, iteration 2; Derived race modes).
- **Inline asm helpers.** `inline` functions whose body is `__asm` are still inlined; their pointer arguments land in ebp slots that the asm reloads (`mov ecx,[ebp-x]`). That is the shape of the x87 transform/cross blocks (0x4150b0, 0x41b270, 0x41c540): write them as inline functions, not macros with block locals. Act on vector fields directly (`rec->dir -= ...`), not through a pointer local, or VC6 forwards the stored components instead of reloading them like the original.
- **Missing asm helpers.** If the original has an ebp frame (`push ebp; mov ebp,esp`) and the build does not, look for an inlined asm helper first: `fld [ebp+x]; fistp [ebp+y]` is `FloatToInt` (VC6 emits `__ftol` calls for casts, never `fistp`), and `fld [ecx]; fmul [edx]; fld [ecx]; fmul [edx+4]` is the Xform/Rot block. `tools/asm_helpers.py` lists NONMATCHING functions whose original has more of these patterns than the build (14 on 2026-10-30, 37 KB). Example: `FColor::Set` in `src/unk_420490.cpp` uses `(BYTE)v`; the asm form gives `DrawBook` 0x4239c0 the original frame and takes it from 278 to 219 differing bytes (A: Claude, 2026-10-30).
- **Float bit-compares.** `fstp [x]; mov reg,[x]; cmp`/`test` in the original is a compare of float bit patterns (`*(int*)&d2 <= *(int*)&rr`, `*(int*)&dot <= 0`), not an `(int)` cast; casts compile to `__ftol` calls. `tools/structural.py` groups NONMATCHING functions by frame, EH-state and call-count differences (A: Claude, 2026-10-30).
- **Judge structural fixes by instructions.** `try_variants.py` byte counts are positional, so a fix that changes size early can score worse; use its `insns differ` (aligned) count instead (A: Claude, 2026-10-30).
- **Double constants.** A `QWORD PTR` FPU operand in the original means a double literal or `extern double` (0.9999, 1.0001, 0.0001, `+ 0.01`, `1.0 / x`); a DWORD operand on a float constant can be a float global (`DAT_004e13e0` = 1e6) rather than a literal. `structural.py` tags these as `double` (A: Claude, 2026-10-30).
- **EH frame from a vector temporary.** An original EH frame with one state around an out-of-line vector op (0x414330 `operator-`, 0x419f00 `operator+`) comes from a 3-float type with an empty destructor that is live across the call; see `FrVec` in `src/unk_4ba440.cpp` (A: Claude, 2026-10-30).
- **Agent wave 2026-11-04 (Claude orchestrating Sonnet agents, one scratch workspace each via `tools/mkws.sh`).** Leads came from `tools/ehmap.py` (original unwind map) and `tools/calls.py` (call-sequence diff), not from byte counts. Findings: (1) the triage `eh` column is a false positive for non-EH functions that store constants to `[ebp-4]` (0x4578c0, 0x490050 have no EH frame; check ehmap first). (2) A funclet that calls a class destructor which itself destroys two 2x8-byte empty-dtor arrays (FUN_004a94c0) means ONE struct with inline ctor/dtor holding both arrays plus scalar members; its states are 0 (first array), 1 (whole object), 2 (second array dying). The dead tint/alpha stores in PrintWrapped are that struct's members, set in its constructor (`QuadPoints`, 0x4aa690: 529->371). (3) `calls.py` showing `??HScenePoint` where the build has `??HVec3` means the sum is a ScenePoint (0x41d7d0). (4) EH state numbers follow declaration order, the state *store* follows construction time: a local declared inside the block where it is first used gets its store right before that use; hoisted locals get one combined store before the loop (0x41d7d0 tmp/hit). (5) `v -= a * k` consumes the out-of-line `operator*` result directly; `Vec3 t = a * k; v.x -= t.x` adds a slot, a copy and a state (0x45c700). (6) `throw std::logic_error("lit")` whose original shows `_Grow` + `_Eos` + `exception("")` 0x4c12db + out-of-line `assign` is a `CStr` temp plus an `exception`-derived class with an out-of-line-assign string member (0x419f30 `ColLogicError`); int arrays zeroed with `rep stos` dword + `and ecx,3` byte tail are `memset(p, 0, n*4)`. (7) VC6 sinks state stores of consecutive empty-dtor locals to the next throwing call or scope join; a mid-function `mov [state],N` with no call nearby means a throw point or loop pop-target the source lacks (0x4193a0). (8) An unused empty-dtor local costs no frame space or code but adds an EH state (placeholder only; the original's object was used, find its role). (9) A `memcpy` whose byte count ends in `*2` always gives `shr 2 / rep movsd / and 3 / rep movsb` here; the original's `shr 1 / rep movsd / adc / rep movsw` (0x4aa690) is some other construct, unresolved after 11 spellings. (10) `T* e = member = new T[n];` with `int i = 0;` declared first makes VC6 use one register for the `new` result phi and the stored zero (0x420db0 prologue exact); `member = new ...; e = member;` does not. (11) Register-only near misses (0x4b8640, 0x4b6800, 0x491c10, 0x41b270) resisted another 30 cycles of declaration/loop-shape variants: do not assign them again without a new idea.
- **Agent wave 2 (2026-11-04, Claude orchestrating; targets from `tools/dossier.py`).** Nine agents on 16 functions chosen by unwind-map/call-sequence leads; 13 merged, 0 exact. Patterns confirmed across many functions: (1) **Out-of-line helpers return POD.** `Sub` 0x414330, `Vec3*RotMatrix` 0x4b5850 and the `*`/`+` operators return a plain struct read through eax; model them as a file-local POD (`struct PV {float x,y,z;}` + `/alternatename` to the real symbol, or `SubPod* Sub(SubPod*, ...)`) and declare a destructible `Vec3` only where the unwind map has an entry (AIDriver 0x49c130/0x49ffa0/0x4a0420, 0x4b3800). (2) **State-store placement.** `Vec3 h = a + b;` is NRV: `h` becomes the hidden-return temp and its store follows the call; the original's "store before the call" means `Vec3 h; h = a + b;` (0x470940). Consecutive empty-dtor locals share one store; declare one *separately* (or as the function's first statement) to get its own early store (0x4ad1d0, 0x49c130). A copy constructor (`Vec3 d(*(Vec3*)p)`) moves the store to the declaration; default-construct-then-assign defers it (0x41fc60). Nested ifs instead of `continue` give the shared "reset to state N" loop tail (0x41fc60). (3) **Arrays with a destructor** show as `push dtor; push count; push size` funclets: `Tri3 ta, tb` with empty ctor/dtor plus an out-of-line `Init()` (0x41ca70), `Vec3 corners[8]` (0x470940), `Vec3 a[3], b[3]` with an original that destroys them on every early `return` = a flat chain of `if (...) return 0;` tests, not nested ifs (0x4ad1d0). (4) **A function-local struct with inline ctor/dtor gets out-of-line ctor/dtor calls**; put empty-dtor vector types at file scope (0x4b9d30). (5) **Component-wise stores** `arr[i].x = src.x` give integer register copies; `arr[i] = Vec3(x,y,z)` gives fld/fstp pairs through the float parameters (about 180 bytes over 24 stores, 0x470940). (6) **String twins per local:** early locals destroy via out-of-line `_Tidy(true)` (`~S(){Tidy(true);}`), only the last local gets the inline refcount expansion (`~S(){Free(true);}`): one destructor-less base with two derived twins (0x4137c0); a "missing last state" can be a copied 16-byte empty-dtor value (`FlareRect rc = AT(FlareRect, off)`). (7) **Frame slots:** an array in its own `{ }` overlaps an earlier sibling block's arrays, one at function scope does not. A block-local array shares its pool slot with statement temporaries (e.g. the `resize(0)` default-argument temp) and sorts *below* them; a function-scope array is allocated in the parent frame so the temporaries sort *above* it. 0x495a60 MATCHED by moving `char number[32]` from the loop to function scope: try the real array at function scope before inventing pads or unused locals. (8) **Placeholders that stay:** state 7 of 0x418b90 has its funclet slot at ebp-0xc (the EH registration node), so an empty-dtor placeholder is the only way to get that state; 0x41ca70 keeps one `Vec3 dead` sharing a slot with `ex`. (9) An unwind entry whose address lies inside another object is a block-scoped local overlapping a sibling block's local (0x45c700 dir.y). (10) After the EH map, frame size and call sequence all equal the original, what is left is register roles (`this` in ebx/edi vs esi/ecx) and slot order; `volatile` on a loop pointer reproduced a spill once (0x418b90) but adds reloads. No source-shape idea moved those in 20+ cycles per function; the next lever is a tool that compares slot layouts/weighted reference counts, not more variants.
- **Agent wave 3 (2026-11-04; targets = frame-size mismatches with small inst delta + remaining unwind leads).** Two MATCHES by *frame-slot* reasoning: (a) 0x495a60: `char number[32]` moved from loop scope to function scope so the resize temp sorts above it; (b) 0x487b50: `char buffer[4]` (the original overflows it for 4+ digits; keep the bug), `text` pointer declared before `lap`/`laps` (edx/ecx load order), `sx = scale; sy = scale; sx *= A; sy *= B;` (`fld st(0); fmul m32` instead of `fld m32; fmul st,st(1)`). **Slot-map method:** translate each original `[esp+X]` operand to a frame-base offset by subtracting the pushes in flight (saved registers plus pending argument pushes); locals that land *inside* an aggregate's natural slot mean the original aggregate is smaller than natural (or shares a slot). `cl /FAs` on the build names the built slots. Other wave-3 findings: a `Vec` copy from a call result that the original stores straight to `[this+off]` via ecx/edx/eax is a scalar-int copy through `const int*`; a Vec4 copy that goes through `lea ecx; [ecx]..[ecx+0xc]` is a real struct copy (test per site, 0x411600). A global float read as `fld rdata; fmul [member]` is a literal in the original (`fld [member]; fmul rdata`): check the bit pattern against the exe before replacing (0x411600 1/255, 1000.0). Inline `Set4(float*, a,b,c,d)` reproduces right-to-left x87 argument evaluation with in-order stores. A loop-local `T v = f();` gets no EH state when nothing can throw after it; `T v; v = f();` does. `char* e = t.p; t.n = n; e[n] = 0;` gives `[ecx+eax]` where `t.p[n] = 0` gives `[eax+ecx]`. A constant-count copy loop over a stack temp becomes `rep movs` unless the source is read through a `volatile` pointer (0x44deb0). A named `int* fa = &info->firstArcade` with `*fa`/`fa[-1]` anchors the hoisted element pointer at a non-lowest field; `d = x + 1; s - d + e` keeps `inc; sub` where `s - (x + 1) + e` folds to `dec` (0x433bc0). Original frames where message/text buffers share esp offsets are one function-scope buffer/union, not sibling locals; a toy test showed VC6 does not overlap sibling-block *arrays* in that function, while 0x4137c0's `num[32]` in its own block did overlap the key arrays: treat sibling overlap as something to measure per function (0x4831c0, not merged: only a fitted 0x304 pad reached the frame size). Identical `delete[]; return 0;` exits always cross-jump once the epilogue has 4 pops (0x44deb0's three duplicated epilogues unresolved). `#define private public` around `<string>` reaches `_Grow`/`_Tidy` for a twin with out-of-line `_Eos` (0x411600; mangling of std::string members changes in that TU: replace with a cleaner twin when possible).
- **Per-file flag sweep (2026-11-01).** Full match.py passes with RT_EXTRA_FLAGS = /G5, /Oy-, /Op, /Ob2, /Ob0, /Ox, /O1, /Ow, /GB, /Oi-, /GF and /G5 /Oy-: no flag set gains a single match in any file; every flag that changes codegen loses 155-1077 existing matches (/Ox and /GF are no-ops). The 22 files with no exact function (so unconstrained by matches) improve by at most 0.5-4% of their differing bytes under any flag set, which is shuffle noise rather than convergence. The compiler build is pinned by the Rich header (c2 12.00.8966, VC6 SP5). The remaining NONMATCHING bytes are source-shape differences, not a toolchain or flag mismatch.
- **Checked cluster hypotheses (2026-10-30, A: Claude).** `structural.py` clusters after the fixes above: calls 45, frame 53, eh-states 19. calls: most deltas are naming artifacts (library `new`/`delete`, `Print`=0x4a97a0); std::string `_Tidy`/`_Grow` deltas run both ways and an `inline_depth` 0-255 sweep over 12 of them helps only TrackSelectMenu::Run (depth 1). frame: direction splits 28/25 with deltas 4-472 and no correlation with `volatile` hacks. eh-states: 10 orig-more vs 9 build-more; removing V3D's destructor helped ShadowUpdater by one state only. Permuter wins on EmitEffects (142->64) and RecordTable 0x490310 (70->52) reorder dependent statements and change behaviour; rejected.
- Ghidra pseudocode may run past a `throw`: take boundaries from the inventory (A: Loop 13; Loop 15).
- Separate a declaration from its assignment for store-order mismatches (A: Loop 13); member-initializer vs body assignment changes vptr store order (A: Loop 14).
- An empty user-declared derived dtor stores the derived vptr first; if the target skips that store, drop the dtor so VC6 generates it (e.g. `NamedDerived` 0x409720).
- EH-state mismatches: an early state-0 store before a base/member ctor means a destructible (often empty-dtor) member precedes it; hand-rolled vector structs add per-member unwind states where real `std::vector` members add none (`StageLoader` 0x40c520/0x40c5e0, `SceneXform` 0x40a680).
- Config accessors: unsigned index, `size()` bound, direct `m_entries[i]` (A: Loop 15).

- A this-adjusting forwarder (`add ecx,N; call f; ret 4`) is a plain member calling the embedded object's method; no asm needed (MenuManager 0x43cb50).

- **Triage first.** `python3 -I tools/triage.py --md analysis/nonmatching-triage.md` (after a full match.py run) classifies every NONMATCHING function: cause of the first difference, byte counts, an instruction-multiset delta (0 = pure register/scheduling permutation; leave those for last) and `ret N` / cleanup-state sequence mismatches. `tools/try_variants.py` compiles variant files in parallel and ranks them by differing bytes (`-k` keeps `build/try/<n>/` for objcmp).
- Check `ret N` of every NONMATCHING function against the original (the triage notes column): `CullViews` 0x4b7c80, `ColBody::Collide` 0x41ca70 and `FUN_0041fc60` all take a trailing argument the body never reads, and 0x417ee0 is `vector<StageProp>::insert(pos, n, x)` emitted out of line (three arguments), not a wrapper.
- A cleanup-state number that jumps ahead before a call (DrawContext 0x4b7a40: arrays give states 0-3, the next store is 7) counts destructible members whose constructors emit no code: add that many empty-destructor members (two ScenePoints and a float wrapper) in the layout gap.
- VC6 canonicalises commutative operands: swapping `a*b`, `a+b` or `n = len + m` in the source never changes `fld`/`fmul`, `imul` or `lea [base+index]` operand order (ExhaustSmoke 0x478220, FUN_004ac730, Car::LoadDriver 0x455070). Those are register-class differences; do not spend variants on them.
- A dead zero store to a stack slot right before an inline `size()` test and an out-of-line erase (0x484380) is `v.resize(0)`'s default argument: write a `Resize(n, const T& x = 0)` twin with inline `size()` and the erase as a call (NetRace::~NetRace 0x4815a0); where the original inlines the erase but calls `_Destroy` (0x403130), the twin's erase is written out with `Destroy()` declared under `auto_inline(off)`.
- **Layout from the unwind map.** A big class's destructor matches once its members are real types: the constructor's/destructor's FuncInfo unwind map (handler `mov eax, FuncInfo`; map entries `lea ecx,[this+off]; jmp dtor` or `push dtor; push count; push size; ... call __ehvec_dtor`) lists every destructible member with offset, size and destructor; states chained to an earlier parent are an inlined member constructor/destructor (Stage 0x40ebc0: 42 members, `include/stage.h`). Keep the partial declaration other modules use under `#ifndef <CLASS>_FULL_LAYOUT`.
- Member twins used in stage.h: `~T()` declared only keeps a vector destructor a call (0x401bb0); an inline `Destroy(first, last)` call reproduces `_Destroy` out of line (0x403130); a node with an inline empty destructor is freed with `operator delete` and its own null check, a node freed through `push 1; call ??_G` needs an explicit `if (n) n->Delete(1)` (VC6 never emits that call for plain `delete`); `v.resize`-style element loops with `push 0; call ??_G` likewise need an explicit `p->Destroy(0)` loop; `std::string` members destroyed by `_Tidy(true)` alone are a layout twin whose dtor calls a declared `Tidy(bool)`.
- `for (k = 0; k < count; k++)` over an array becomes a down-counting copy of `count` (`mov ebp,eax`) after the pointer setup; a named `Sample* sample = p->sample` local before a call picks eax where the inline expression picks edx (Stage 0x40ebc0).
- `std::string::npos` passed to an out-of-line call is loaded from its static (`mov ecx,[0x4e1340]`); write `std::string::npos`, not `(unsigned)-1`, in string twins (Stage ctor).
- **Compare call sequences first** on a big function: list the original's `call` targets and the built object's call relocations side by side (scratch `calls.py` idea); the first misaligned index points at the structural difference (missing inline, extra expansion, moved block) far faster than the byte diff.
- A `static` helper is not inlined under /O2 (/Ob1): mark file-local helpers `static inline` when the original has their body expanded (`NameOf` in the Stage ctor).
- Identical statement tails in two branches are cross-jumped by VC6 (the `_itoa` + append in the Stage ctor label block): write the tail in both branches when the original shares one copy.
- The same string type takes several twins in one TU as the inline budget changes: early locals = out-of-line assign/append/dtor, later locals = inline `_Tidy` ctor with appends expanded around `_Xlen`/`_Grow` calls, the member = inline `_Tidy(true)` dtor (Stage ctor `StPath` / `StPathLate` vs `StString`).
- Error paths in loaders: `FUN_00402c90(fmt, name)` (the empty debug logger, two pushes) precedes a string-like local, `_Freeze` calls at 0x414750, a call to 0x414550, and `throw std::logic_error` (= `exception("")` 0x4c12db + assign 0x4024f0 + `__CxxThrowException`). The 505-byte helper at 0x414550 performs range replacement by pointer differences and string growth/copy operations; the caller pushes a format literal and an object field as the source pair, whose meaning remains unresolved. Do not describe this as printf formatting until that mismatch is explained (Stage ctor).
- The last string flavour (Stage ctor `ai`): assign(x, 0, npos) expanded with the `this == &x` erase calls (0x408de0) and the refcount-sharing branch, `_Grow` expanded around `_Copy` 0x402ab0 / `_Tidy` 0x402700 / `_Eos` 0x402960, `c_str()` through an out-of-line `_Nullstr` (0x414480).
- A string local whose cleanup state is stored *after* its first assign call was built by a `(const char*)` constructor of one class (`_Tidy(); assign(s, strlen(s))`); a derived twin (`BmfString : ModelRecordString`) with the same body adds a base-subobject state instead (BmfReader ctor).
- Drafts "written from pseudocode" can be logically wrong where Ghidra lost structure: PropStage::Load's loop had read-and-insert where the original reads two points, looks up the midpoint's checkpoint and stores index/flag/length. Walk the original's call list against the source before tuning registers.
- Model-file temporaries are constructed with the real five-argument constructor (path, dir, texture cache, material list, 0) and destroyed implicitly; give the opaque type declared-only ctor/dtor rather than wrapper calls (PropStage::Load).
- Two `File` locals of sibling blocks overlap in VC6 unless one is at function scope; a second big local with its own slot after an `if (!Exists) return;` reproduces the original's two-slot frame (LoadSoundFiles: 0x812c = 2 × 0x4078 + scalars). A path string that is reassigned (`assign(name, 0, npos)`) for the next file is one local, not two.

- A standalone out-of-line copy of a class's inline method (UIRect ctor 0x4390a0) is defined on a file-local layout twin with `// SYMBOL:`; don't make the shared inline definition out of line.

- Several default-constructed `Color` locals declared back to back, values assigned afterwards, merge their EH state writes into one dword store (DrawSpinner 0x438810).
- Pass a POD twin as the hidden result of a call whose return value is discarded when the original has no EH state for it (HudPoint has an empty dtor).

- A class whose full layout clashes with an opaque declaration in rallytrophy.h: wrap the opaque one in `#ifndef <MODULE>_FULL_LAYOUT` and `#define` it at the top of the module's .cpp (Game; adding new types to rallytrophy.h breaks 0x4a2440).
- Out-of-line empty dtors folded to 0x48e660 need a declared-but-undefined `~T()` (RecordTable, RaceSession).

- Layout loaders whose first N push_backs stay calls: a vector twin with an undefined `insert(pos, const T&)` (0x4293c0) for those N and a real `push_back` for the expanded tail (GameScreen11A4 0x4286d0); better than inline-call ballast.
- `template class std::vector<T*>;` forces an otherwise unused member instance into the TU (warning C4660).
- The inline budget is spent from the end of a function backwards: inline calls added late push early STL sites out of line (MenuScreen2A8::Setup 0x4298c0).

History (Config loops 13-17, sound, controllers, networking, race modes, screens): `analysis/NOTES-archive.md`, verbatim.

There are no Direct3D imports. Rendering goes through a device plugin (`Device/bbdx8.dll`) that the game calls through a vtable (`DAT_0056b0ac`).

## Emission order and "already compiled means non-throwing" (2026-11-10)

Measured on `config.cpp` and small test files; this is what made `file_error::file_error` (0x409390) match.

- **VC6 treats a callee as non-throwing once a body for it has been compiled earlier in the same object**, and then
  drops the EH state store in front of the call. A body compiled later has no effect. It holds for extern, static
  and inline definitions alike (bisected by moving an empty function body through config.cpp).
- **`/YX` (automatic precompiled header) is now part of the C++ flags.** It changes no bytes in any matched function
  (full run 1880/1880 with one fresh PCH per source file), but it changes WHEN header inline functions get their
  out-of-line copy: without a PCH the copy is compiled right after the first function that calls it; with one it is
  deferred to the end of the object, after all normal functions. The original layout shows the deferred form: the
  out-of-line copies sit in a block at the end of each file's address range (config: 0x408a60-0x40968f).
  `tools/match.py` passes `/Fp<source>.pch` and deletes it afterwards, because a PCH made from another file's
  headers is silently ignored and the file then compiles in the non-deferred way.
- **The release-build logger `FUN_00402c90` is an inline empty function in the header**, not an extern. Every object
  emits its own copy late (all fold to 0x402c90), so normal functions still see it as may-throw (they keep their
  state stores, as the original does) while header inline copies compiled after it see it as non-throwing.
- Order inside the late block, as far as measured: first the instances that this file's own code references
  directly (e.g. `string(const allocator&)`, the copy constructor, members whose address is taken), then
  non-template header inline functions in header definition order, then template instances first reached through
  inlined code (`_Tidy`, `assign`, `operator+` ...). The original has template instances ahead of
  `file_error`'s constructor, so its order is not fully reproduced; config.cpp forces `_Tidy` forward with a direct
  reference (`g_tidy`, needs `#define private public`). What the original source did instead is unknown.
- Three further copies of non-template inline functions (`runtime_error`/`logic_error` members, implicit copy
  constructors) are still emitted immediately in our build but late in the original.
- `FUN_004a2440` (setup dialog, winmain.cpp) flips between two register allocations when the number of symbols
  declared in rallytrophy.h changes by one (any declaration or typedef; comments do not count). Its match is tied to
  that count; four `language.cpp`-private externs were moved out of the header to keep it matching with the inline
  logger. Expect it to flip again when rallytrophy.h gains or loses a declaration.
  2026-11-22: `SnowFall::SnowFall` (0x474c50, unk_474c50.cpp) has the same sensitivity, to declarations reached
  through rallytrophy.h (sound.h included): one prototype added to sound.h, or four private `File` member
  declarations, flipped it by 4 bytes. Keep module-private declarations in module headers (statement_reader.h)
  or behind `RT_FILE_TYPED_LAYOUT`, and run both files after any change to rallytrophy.h or what it includes.
- Where to look for this effect elsewhere: a late (header inline or template) function whose build has an EH state
  store in front of a call that the original lacks.

## Stack slot sharing between blocks (2026-11-11)

Measured with small test files (VC6 /O2 /Oa /G6 /GX), frame size read from `sub esp`:

- Locals of blocks whose lifetimes do not overlap can share stack space. Two sibling blocks with `char a[0x200]`
  and `char b[0x2e8]` give a 0x2e8 frame. The same holds through loops, nested ifs, plain structs and inlined
  functions.
- A local reuses a dead slot only if it is at least half the slot's size. 372 and 376 bytes share a 744-byte
  slot; 256 or 192 bytes do not (the frame grows by their size). Two 256-byte arrays in one block next to a
  744-byte block give 744 + 512; the same 512 bytes as one struct give 744.
- Small locals of equal size in sibling blocks share with each other (two `char[256]` blocks: 256).
- A block that holds an object with a destructor does not share (0x300 instead of 0x200 in the first test).

Use: compare the first `sub esp` with the original (insdiff). If ours is larger, look for buffers that should be
one object, or objects with destructors inside a block; if smaller, look for locals declared once at function
scope that the original has per block, or a buffer that is too small. Read the buffer addresses in the original
(`lea reg,[esp+N]`) to see which locals sit in the same slot.

## Member path vs local alias after `new` (2026-11-11)

Measured on the effect constructors (`ParallelShadow` 0x4703c0, `SnowFall` 0x474c50, `RainEffect` 0x472d00):

- With `/Oa`, VC6 forwards a value stored through a local pointer (`m->vertices = new ...; v = m->vertices;` gives
  `mov ecx,ebp`). Stored or read through the member (`mesh->vertices`) it reloads the field after the next
  `operator new`, as the original does (`mov ecx,[edi+4]`), and `add esp,4` sinks below the store and the reload.
  The earlier `*(T* volatile*)&m->field` reloads imitate that but pin the `add esp,4` and the load one slot off.
  Which accesses go through the member differs per function; a sweep over m/member per statement group finds it
  (typically: material and array stores through the local, counts and the two array reads through the member).
- `if (n > 0) { cursors...; int j = n; while (j--) { ... } }` puts the cursor setup after the guard and reloads the
  count before `this` at the loop exit; `do { } while (--j)` and `for` forms reload them in the other order.
- A store that sits between a member's field init and that member's EH state store belongs to the constructor body
  of a struct wrapping those fields (`TrackQuery` at 0x48 of `RainEffect`); neither a body statement nor a
  mem-initializer of the outer class lands there.
- Loop counter forms (measured on 0x4ae4b0 and 0x48fb10): inside `if (n > 0) { ... }`, `for (; n; n--)` copies the
  count with `mov reg,reg`, `while (n--)` with `lea reg,[reg]`. A loop driven by a one-based value with the
  zero-based index written as `rank - 1` (`for (rank = 1; rank - 1 < count; rank++) a[rank - 1]`) makes the index a
  derived induction variable: its `xor` comes after the guard and its increment after the pointer step. A separate
  `n` counter gives the hoisted `xor` and the swapped increments instead.
- Typed copies and indexing (measured on `WaterAnimator::Update` 0x46fc10): a 4-byte value copied through a float
  lvalue is scheduled later than the same copy through an int local (`int now = clock->time; stamp = now;` keeps the
  load at the top and reuses eax). Implicit struct assignment copies as a block (`mov` pairs, not forwarded); explicit
  member copies (`d.x = o.x; d.y = o.y;`) let VC6 take a following `x += k` straight from the source (`fld [eax];
  fadd; fst`). Indexing `saved[i]` instead of walking a pointer declared before the loop moves the pointer setup
  after the guard and changes which register holds `this`. Check field offsets against the original first: this
  function had been writing the wrong field (+0 instead of +4).
- Check the numbers first (`tools/numdiff.py`, 2026-11-11): an instruction that differs from the original only in a
  displacement or immediate usually means the source is wrong, not the codegen. Found this way: the wrong texture
  slot in 0x46fc10, the wrong body field in 0x452eb0 (0x88 for 0xa8) and `sizeof(ShadowObject)` 0x17c for 0x178.
  Empty-destructor members used to reproduce EH states must sit at the offsets the unwind funclets name
  (`lea ecx,[this+N]`), not be appended as padding.
- `std::vector::operator[]` used twice on the same element loads it twice (0x45dac0); a raw pointer array is CSE'd.
- A ternary over a bool-returning inline keeps the byte-wide test: `Odd(c) ? A+1 : A` gives `and al,1 / neg al /
  sbb eax,eax / neg eax / add eax,A`; arithmetic forms fold to `and eax,1`.
- `memset(p, 0, 12)` emits a local `xor reg,reg` + three stores and keeps other literal zeros from being pooled
  into a callee-saved zero register.

## Hand-written STL instances: use the real template (2026-11-11)

Some NONMATCHING functions are out-of-line instances of VC6 library templates that the source re-implemented by
hand (`StMsg::Format` = `std::string::replace(iterator, iterator, const char*, const char*)`, `S10Vec::Insert` =
`std::vector<T>::insert(iterator, size_type, const T&)`). Instantiating the real template gives the original bytes.

- Force the out-of-line instance by taking the member's address through a typed pointer-to-member
  (`typedef void (V::*Ins)(T*, unsigned, const T&); Ins g = &V::insert;`); a direct call is inlined. Mark it with
  `// FUNCTION` + `// SYMBOL: <mangled name>` + a `typedef void Inst_xxx();` like the other instances.
- The element type decides the bytes. Read it off the original's `_Construct` and `operator=` helpers:
  which fields are copied one by one and which as a block; an out-of-line destructor gives the per-element call to
  the empty function. A float field is re-read inside a fill loop where an int field is hoisted out of it.
- How often VC6 inlines `operator=` inside `insert` depends on the number of copy statements (9 single copies: two
  out-of-line calls of three; 6-7: one; two sub-struct copies: none).
- Real `std::string` in `SaveReplay` compiles to the same bytes as the `H6Str` emulation, so those emulations are
  faithful; the cloned-epilogue difference there is not caused by them. Thirty flag sets did not remove it either.
- Locals read by inline asm (measured on 0x4578c0, 2026-11-11): stack slots follow declaration order within a block
  (first declared at the highest address), and a local that is assigned twice sorts apart from the single-assigned
  ones. Two asm blocks that each need their own pointers want two inner `{ }` blocks with their own declarations,
  not one set of pointers reassigned between them. Names and split/unsplit declarations do not matter.
- Term order of a float sum: a product held in a named temporary (`float fz = a * b; x = fz + c * d + e;`) is the
  first term loaded; reordering or parenthesising the written sum does not change the emitted order.


## Stack slots of plain locals follow reference counts (2026-11-11)

Found with standalone compiles and add/remove-one-reference probes on 0x427c10 and 0x43cc50:

- VC6 orders the stack slots of non-register locals by **reference count, highest count at the lowest offset**;
  references inside a loop weigh more than ones outside; ties keep declaration order. Declaration order, names,
  types and initialiser form do not move a slot otherwise (30+ such variants on 0x427c10 changed nothing).
- The count is taken after constant folding (reads of a known constant member do not count) but before tail
  merging. So when two locals sit in swapped slots with otherwise identical code, the original has one more (or one
  fewer) *source* reference that folds to the same instructions. The natural case: `if (a || b) { v = 1; }` was
  written as two ifs with the same body, which VC6 merges back (0x427c10: clicked/sy slots, 12 -> 3 bytes).
- Probe to confirm before searching: replace one read of the lower variable by another variable; if the slots flip
  to the original's, hunt for the missing/extra reference.
- 8-byte objects with destructors obey the same rule. In 0x43cc50 the per-item (1, 1) scale is an empty-ctor
  object assigned in both arms of `if (selected) {...} else {...}`; the arms merge, the count doubles, and the stores
  land where the original has them (25 -> 1 insn). Look for an if/else or `||` whose arms could have repeated a store.
- Slot sharing follows source variables: a temporary shares the slot of a variable whose lifetime it does not
  overlap. If a temporary sits one slot off, try merging or splitting variables around it. 0x44b510: the rally
  title's x and the item list's x are ONE variable (`float x = ...; Print(x); ... x = k;`); with a separate `rx`
  the title temporaries shared y's slot instead.
- A variable whose first value is used once and then reassigned under an `if` is one stored variable with a high
  count. If the original has it above another local, the first value was its own variable:
  `float y0 = ...; Print(y0); float y = y2;` (0x48cca0, y/y2 slots).

## Menu frame title block: inline colour setter (2026-11-11)

Five menu `Frame` functions (0x4267a0, 0x427c10, 0x424960, 0x42a330, 0x43cc50) were stuck on the title block
(`fld scale; <load>; fadd st,st`). The title colour is set through an inline setter that takes a `Color` object:
`text->SetColorObj(Color(DAT_00508bfc))` (TextRenderer, `void SetColorObj(const Color& c) { color = c.value; }`).
A plain `text->color = DAT` schedules the load correctly but hands ebp to -1 instead of 0 later in the function;
a volatile read keeps ebp but pins the load after `fadd`. Try this form in any remaining screen with a title block.

## Hand-written member stores vs inline member functions (2026-11-12)

When a run of member stores next to a call schedules differently from the original no matter how the statements are
ordered, the original probably called small inline members. 0x4b7c80: `solids.Clear(); normals.Clear();
specials.Clear();` with `void Clear() { m_end = m_data; m_count = 0; }` matched after ~700 orders of the six
hand-written stores had not. Same family: `SetColorObj(Color(x))` for the menu title colour.

## Frame too large by 4-8 bytes: constructed temporaries (2026-11-12)

0x48d7f0: when the only differences are stack offsets and the frame is a few bytes too large, an object the
original built as a temporary is a named local here. `SetPosition(&Pt(x * sx, y * sy))` with an inline two-argument
constructor stores straight into the temporary, sets the EH state after both stores, and lets the temporary share
the slots of floats that die in its arguments. A named `HudPoint position; position.x = ...` does not share.
Do not add such a constructor to the shared HudPoint class: it changes SnowFall::SnowFall; use a local subclass.

## Wave 2026-11-12 (inline-member lever, six Sonnet agents)

- Constant folded into a computed offset (`[eax+ebp+0x39a8]` vs ours `lea` with the constant): the original indexed a
  real struct array, `((Rally*)(base + 0x39a4))[r].a[s]`, not `off = r*1512 + s*16 + 0x39a4` (0x448f80 matched).
- Quad helpers: `SetQuad(uv, ...)` called before the position stores, colour assigned last (0x48e4c0, 0x48eb20).
- Reusing an existing float local as the FPU temporary (`x = ...; pos[0].x = pos[3].x = x;`) fixed an `fld st(1)` schedule (0x449860 229 -> 63).
- The inline-setter lever did nothing for register-swap-only near misses (0x44c580, 0x43a6e0, 0x450be0, 0x436250).
- slotmap.py survey over all 172 NONMATCHING functions (2026-11-12): in the 17 where the frames anchor at >= 90%,
  no local sits in a different slot. Slot flags appear only where anchoring is weak, i.e. where the code itself
  differs (e.g. 0x49d970 is 91 bytes short). Slot order is not the main remaining cause; fix structure
  (calls.py, size) first and use slotmap.py once a function is the right size.
- TrackSelectMenu::Run 0x443790: the original copies name/description of the by-value RallyInfo inline (_Tidy +
  assign); ours calls the copy ctor out of line. An inline/__forceinline subclass copy ctor does not inline.
- Sizegap wave (2026-11-12, six Sonnet agents, 25 functions with 1-4 hunks + six RaceMode menus): 0 matches, gains on
  0x443790 (387 -> 95, two-arm colour/scale before `std::string buf`), 0x422fc0 (62 -> 3, insert grow arm expanded with
  end stored before last), 0x4721b0 (34 -> 30, light-direction y/z read into locals first), 0x479f60 (9 -> 3, volatile
  j2 write like j1). Recurring blocker in 4 functions (0x443790, 0x44d6a0, 0x403ca0, 0x48bd10): where VC6 stops inlining
  std::string helpers in a function (inline vs call to _Tidy / copy ctor / resize). `#pragma inline_depth` 1-4 and
  `auto_inline(off)` change nothing; `inline_depth(0)` disables all inlining. Needs its own investigation.
- 0x46c2c0 Wheel::Wheel: the original reloads `this` into ecx and discards it between Reset() and the normal stores,
  hinting at an inline call with a discarded result there.
- slotmap.py gives 0 aligned hits on 0x480ce0 (bug to fix); sizegap's "original size" is wrong for some variants of 0x489300.

## VC6 inline budget, measured (2026-11-12)

Standalone probes (`build/inl`, project flags /O2 /Oa /G6 /GX) with K `{ std::string s(p); use(s.c_str()); }` scopes
followed by M calls to an inline function:
- Every function has a fixed budget of inline EXPANSIONS (call sites), not bytes: a one-line inline and one with a
  loop cost the same. Pragmas do not move it (inline_depth 1-4, auto_inline(off): no change).
- The budget is spent from the LAST statement backwards. With K=4, M=0 the last two string scopes expand their
  destructor inline (delete) and all four expand the ctor's assign (_Grow); each extra trailing inline call
  (M=1..8) turns one more step, walking backwards, into a call: dtor -> _Tidy(true) call, ctor -> assign call.
  K=2 inlines everything; from K=4 the earliest sites are calls.
- Consequence for a mismatch at site S: if the original CALLS a helper at S that we expand, our code after S spends
  fewer expansions than the original's (look for something the original inlined later that we call or hand-model);
  if the original EXPANDS at S and we call, we spend more after S. Hand-modelled twins (FB2_Path, TSE_Str16,
  TSE_Str::Grow) bypass the budget entirely: their inline/call choice is whatever we wrote, so for them fix the
  twin at that site instead of searching for budget.
- 0x44d6a0: every call after the fail exit is identical (calls.py); the fail-exit difference is FB2_Path's hand-
  inlined destructor, i.e. a twin modelling choice, not budget.
- Limit found the same day: in 0x44d6a0, an FB2_Path destructor written as `~FB2_Path() { Free(true); }` (inline
  member, so the budget could choose) stays inline at BOTH exits even with 16 extra value-returning inline calls
  added before the final return (empty inline calls are not counted at all). So the standalone rule does not by
  itself explain why the original calls _Tidy(true) at the fail exit; something else (exit kind, EH state, or the
  order the compiler visits exits) decides there. Unresolved.
- Issue pass 2026-11-12: #3's one-hunk functions (0x4ae4b0 `lea ebx,[ecx]` vs `mov`, 0x4b0180 load+test vs
  `cmp [esi],0`, 0x4b0e90 and 0x4b13c0 deferred stores) are all scheduling/encoding choices with 100-220 recorded
  variants each; a small sizegap hunk count does not mean an easy function. 0x42d710's out-of-line size() in the last
  push_back is unaffected by `#pragma inline_depth` 8..255. 0x43df70: 52 -> 48 via SetScale for the final restore.
- sizegap.py limits: it disassembles switch jump tables after `ret` as code (bogus top hunk on 0x43df70) and can
  misalign a hunk onto a matching EH-state store (0x4b0e90); confirm a hunk with insdiff before acting on it.

## Corpus lookup and a dead lever (2026-11-13)

- `tools/idiom.py` indexes the 1500 byte-exact functions (original instruction -> source line, from `/FAcs`
  listings) so a NONMATCHING hunk can be looked up instead of guessed: e.g. `lea R,[R+N]; mov R2,R` (the copy
  0x461a40 lacks) comes from `SpeechItem item = queue.front();` and from `for (int j = 0; j < 7; j++)` loops.
- Corpus survey over all 169 NONMATCHING functions (shape-aligned hunks): 5721 hunks, 2595 with an exact-text hit in
  the corpus; the big "size" functions get the most leads (Stage::Stage 119 of 262 hunks, StageScreen::Layout 98/164).
- **Runs of four identical stores are an inline helper** (`static inline void Quad(float* v, float f)`): that is what
  hoists the next allocation's `push <size>` above the quad stores (0x486240 LoadOverlays matched, from the corpus hit
  on G4_Quad in unk_4303e0.cpp). Swept over the other six functions with such runs: no change, so it only matters next
  to a `new`.
- **Stale `volatile` workarounds**: a `*(volatile T*)&x = e` or `T volatile x` added in an earlier pass can be what
  blocks the function now (0x469a20: plain `float kk = ...` 17 -> 6 bytes). Swept over all 57 NONMATCHING functions
  that carry one (one site at a time and all at once): closer in 8 (applied), same or worse elsewhere.
- Local NAMES do not matter either: 12 random renamings of 0x436250's locals gave identical bytes.
- Neutral reference-count rewrites swept mechanically (`if (A || B)` -> `if (A) {} else if (B) {}` with the same
  body; `v = e;` moved into both arms of a following if/else) over the 38 functions that have such sites: no match,
  noise-level gains only in two 5-10 KB functions. These forms matter only where the slot order is the last difference.
- Declaration count is NOT a general lever: forcing 1..32 extra global typedefs into unk_4303e0, unk_43a390,
  unk_452b20 and unk_490950 changed no byte in any of their 19 NONMATCHING functions. The winmain flip was a
  one-off.

## Big-function rounds (2026-11-13)

- **Chained assignment = load once, copy registers.** `a.x = b.x = c.x = d.x = lo.x;` reproduces the original's
  `mov ecx,eax; mov edx,eax` fan-out where per-field stores reload (0x470940 corner block now exact).
- **A named temporary re-addressed with `lea` is a sign the original passed the call result straight through**
  (`dst.Assign(Plus(a, b))` instead of `T tmp = Plus(a, b); dst.Assign(tmp);`): 0x4418d0, seven 7-byte hunks.
- **Register roles follow use weight, so lower the weight of the wrong winner**: reading `m_game->text` in two blocks
  instead of the `text` local fixed 0x421fa0's ebx/edi swap; testing `info == rally` instead of `r == 0` fixed
  0x4418d0's. Adding uses to the intended winner rarely works; removing uses from the wrong one does.
- **`fcompp` vs `fcomp; fstp st(0)`**: write the compare as one expression with the sum on the left
  (`if (d.z*d.z + d.y*d.y + d.x*d.x <= r*r)`), not via a named d2.
- **Literal constants as named file statics** (`static const float K262 = 262.0f;`, used `K262 * sy`) give the
  original's `fld [const]; fmul [local]` order and stop folding of `25 + 575` (0x421fa0).
- Unexplained: in 0x411600 the score moves with the number of unused `__forceinline` helpers defined in the file
  (0, 2 -> 124 insns; 1, 3 -> 127; 4 -> 121). Same family as the winmain declaration-count flip; not used.
- FillCells 0x40f390: the inline-asm RoundF costs register allocation (plain casts free esi/edi/ebx but call
  __ftol, which the original lacks). `/QIfist` on the cast form does not reproduce the original either (2128 bytes
  vs 2101 without); how the original rounds inline without asm demoting registers is open.
- x87 operand order (toy compiles, 0x470940): VC6 canonicalises commutative fmul/fadd operands; local-struct x
  global always emits `fld global; fmul local`, whatever the source order, helper or alias. A one-expression sum is
  emitted z,y,x; a statement chain (`t = c.x*D.x; t += c.z*D.z; t += c.y*D.y`) keeps source order. Where the original
  is local-first, the local term is probably a different kind of node (e.g. produced by an inline `+=` through a member
  path); unresolved.
- Unrolled loops: where the original has N copies of a small search with no loop counter, write N copies (a macro is
  fine); `while (1) { if (a) break; if (b) break; e++; }` stays top-tested where `for (; cond;)` gets rotated
  (0x419f30, 490 -> 362 insns with the e[] fixup also unrolled).
- **`/Oa` caches a plain pointer field across calls**: a `m->name` load is CSE'd through a chain of strcmp calls.
  Reading it through a string-like sub-object (`struct { const char* ptr; int len; ...; c_str() { return ptr ? ptr : ""; } }`)
  reloads it per use as the original does (0x45e480, ~300 insns of the glow/window chain).
- **Right-to-left setters**: `fld b; fld a; fstp d0; fstp d1` is an inline `Set2f(d, a, b)` call (arguments evaluated
  right to left), not two stores (0x45e480).
- **Identity matrices**: a struct without a constructor, stores written inline right after the declaration, puts the
  EH state store before the identity stores as in the original (0x493650 IdentityMatrix, 0x473470 RainMatrix).
- **Stale volatiles keep paying**: removing `volatile BYTE* hit` aliasing in 0x45cc30 was its biggest single gain.
- **A named local/helper can renumber `_$E` static initialisers** (0x45bc20: `Vec3 f = vel * -down;` or a helper broke
  two matched `_$E` functions in unk_45ad10.cpp). Always rerun match.py on the whole file, not only the target.
- **Vector-style `size()` stops VC6 hoisting a base pointer** (`first == 0 ? 0 : last - first` as an inline member):
  0x417540 got the original's register map. Arrays instead of scalar locals give the original's real frame slots
  (0x4ad1d0 r[9]/a[9]).
- **Inline budget mystery solved (0x443790)**: `#pragma inline_depth(1)` forbids the second level a by-value struct
  copy needs (implicit copy ctor -> string copy ctor). With depth 2 VC6 inlines _Tidy + assign as the original does
  (standalone probe confirms). Check any file that sets inline_depth(1) where the original inlines string copies.
- **Tail merging of identical leaves**: VC6 cross-jumps textually different but identical-code blocks. Regrouping with
  parens (`(e + e + dist) + c`, same value) stops a merge without changing bytes elsewhere (0x4b3800); a cast on a
  late arm (`(float)(v1 - v0)`) does the same (0x4b59b0).
- **bool vs int parameters**: an `int` parameter receiving a bool emits `and edx,0xff; push edx`, a `bool` one does not
  (0x443790 DrawSelector).
- **Re-read the member, do not cache it in a local**: `MakeTexture(F(int,0))` per call instead of `int f = F(int,0)`
  fixed BinkVideo::BinkVideo's register map (0x4097a0 MATCHED).
- **Color by value puts -1 in edi**: `DrawQuad(pos, uv, color, 1, 1)` with a `Color color(0xffffffff)` local passed by
  value reproduces the original's shared -1 register (0x40a0f0 MATCHED, lead from MenuScreen::DrawIconCell via idiom.py).
- **Expressions written out per use let VC6 make its own CSE temps** (`w * 0.5f` at every use instead of an `x` local):
  that is where the original's fld/fst temp slots come from (0x40a0f0).
- **Budget padding, re-swept**: one discarded value-returning inline call pushes the first throw's string copy out of
  line (0x4b91c0 MATCHED with K=1 after struct copies were added; K was 10 before). Re-sweep K after any change that
  adds or removes inline calls.
- **Struct copies of a ScenePoint give the original's two-pointer induction** (d and d+0x14) and the for-increment
  order (`d++, sa++, sb++, n++`) can swap two spilled registers in a loop tail (0x4b91c0).
- **Word copy loops**: `shr ecx,1; rep movsd; adc ecx,ecx; rep movsw` is VC6 turning a plain `for (k...) dst[out++] = src[k];` loop over unsigned shorts into a string copy; no memcpy form gives it (0x4aa690, lead from FillTriangle 0x472710).
- **Raise a variable's weight with a second written-out use** (not an unused copy, which does nothing): `r * (float)target[i] * error` instead of reusing `t` made VC6 step `target` as the induction pointer (0x491e20 MATCHED).

## Scheduler and register tie-break study (2026-11-15, synthetic VC6 experiments, ~270 compiles)

Proven (each reproduced in several independent synthetic functions):
- **Callee-saved register order is esi, edi, ebx, ebp by use weight** (loop uses weigh more). Equal-weight ties go to
  the variable whose *defining assignment* comes first in flow order; the last-defined one is spilled. Declaration
  order and first-use order have no effect. Between parameters, the later parameter wins a tie. To swap two
  registers, reorder the defining assignments (when independent) or change use weight.
- **`lea r,[r2]` vs `mov r,r2` for a counter copy:** `while (n--)` (post-decrement in the condition) gives `lea`;
  `for(;n;n--)`, `for(;n>0;n--)`, `do{}while(--n)` give `mov` or no copy. Switching form also moves stack slots.
- **Loop tail:** the counter `dec` is hoisted right after the independent ALU ops and independent stores sink to just
  before the branch (`add; dec; store; jne`). A store stays before `dec` only with a real dependence or a real
  conditional block boundary between them; labels/goto and folded conditions do not split the block.
- **Constant initialisers** are emitted in source assignment order (`a=0; b=1` vs `b=1; a=0` swaps xor/mov);
  declaration order does not matter. Constants the allocator re-materialises after an inlined destructor
  (0x436250 back-edge) follow no source lever found.
- **x87 gap filling:** ready integer instructions are hoisted into the gap between an `fld` and its dependent
  `fadd`. A named accumulator (`float a = K; a += x;`) lets an independent int load move above the final `fadd`; a
  single expression tree (`K + x`) keeps it after. Frame/global loads hoist across fst/fstp; loads through a pointer
  did not.
- **`lea [a+b]` base/index:** source operand order never changes it; in register cases the base is the later-defined
  operand. Inside std::string inlines it flipped with the stack string object's member layout.

Residuals explained but not fixed: 0x41b270 (store-before-dec order has no plain-tie source form; idiom.py finds 0
matched examples), 0x436250, 0x4ae4b0 (needs `while(n--)` for lea but that loop's slot layout), 0x477690 (one-tree
form gets the schedule but VC6 then emits `fld x; fadd K`, 2 insns).
Findings and synthetic files: session scratchpad `sched_{A,B,C}/study/`.
- Sweep test (2026-11-15, 7 "registers" triage rows): the defining-order rule moved none of them. In 5 the diff was
  not a register tie at all (lea operand order inside std::string appends, a load scheduled above a multiply, spill
  slots, a strength-reduced loop pointer that takes the leftover register). Gains came from ordinary statement-order
  edits: TrackSelectMenu::Run 8 -> 4 insns, AIDriver 0x4a1050 18 -> 17. The triage "registers" label overstates how
  many residuals are pure allocation ties.

## Rounds 13-16 levers (2026-11-15)
- A local alias of a just-allocated member (`T* W = new ..; member = W;` then `W[i]`) holds a callee-saved register;
  storing straight to the member and indexing it (`member = new ..; member[i]`) freed edi for the original's zero
  (ColModel ctor 213 -> 46 insns).
- Use the out-of-line helper the original calls (calls.py): VC6 `vector::erase(begin,end)` body, `Sub` returning its
  out pointer (use the returned pointer as the next call's argument), the file's std::string model (`assign`,
  `AppendStd`, `AppendInl`) instead of `operator=`/`+=`.
- Float accumulators: `sum += (double)x` gives `fld; faddp st(N)` pairs (exact widening; result still stored float).
- `?:` as a call argument -> two calls in an if/else; an index expression into its own statement first; an early
  `return` turned into a nesting `if` around the tail; an element pointer recomputed from the member slot after a call.
- A global known to hold 1.0f (DAT_004e1348) may be an immediate `1.0f` in the original; check the data before using it.

## Inline budget for vector push_back (2026-11-16, synthetic study + 2 matches)
- With N `push_back`s on one vector in a function, only the LAST site is expanded inline; earlier ones stay
  `call insert(P,1,X)`. How fully the last one expands depends on R = the number of real push_back sites:
  R=3 none of the growth-arm size() calls out of line, R=5 one before `new` and one after `delete`, R=6 2/1,
  R=7-8 3/1, R>=9 the last site is not expanded either. Extern calls, non-inline wrappers and discarded inlines cost 0.
- To lower R without changing behaviour, route the first k sites through a layout-compatible twin class with a
  declared-only `insert(P, unsigned, const T&)` (`((Twin&)v).insert(((Twin&)v).end(), 1, x)`) - same thiscall to
  the same out-of-line insert, budget cost 0 (precedent: H2c_Vector in unk_427600.cpp). A local
  `std::vector<T>& items = member;` also costs budget, so its position matters.
- BuildRects (8 sites, twin 3-5) and LoadLayout (14 sites, twin exactly 4, keep its Bal(1)) both MATCH this way.
  inline_depth/inline_recursion pragmas do not help; Bal() padding only raises the count.
- Limits (2026-11-16): the rule is for runs of real `push_back` on one vector. StageScreen::LoadLayout 0x422fc0 (7
  push_back + one hand-expanded 8th site) did not fit: twinning a prefix made the next real site expand too (2-3
  out-of-line size() calls before `new`); the original's shape sits between k=0 and k=7, so the hand expansion stays.
  Stage::Stage has only out-of-line inserts (17 vs our 18: the original cross-jumps two identical sign_ tails).
- Float copies: when the original copies a 3-float vector with fld/fstp, use the float copy helper (G_Copy) rather than
  an int-bits copy (G_Copy3); that alone matched Car::FUN_00452eb0.

## Exit-path cleanup and epilogue cloning (2026-11-16 study, 2 matches)
- Inline budget is per inline call site, spent from the end of the function backwards: the ctor's Tidy(false) goes
  out of line first, then the textually earliest exit. To get "failure exit calls _Tidy(true) out of line, success
  exit inline", the failure `return` must come before the success one, the destructor must be `~T(){ Tidy(true); }`
  with Tidy defined inline in the class, and discarded `Bal()` calls before the success cleanup spend the budget
  (Load needs >=10, LoadSlot >=27).
- The `mov [state],-1` before the out-of-line Tidy call is dropped if the same Tidy was already compiled earlier in
  the TU; a per-function twin class (ReplayPath, FB2_LoadPath) restores it.
- SkidMarks ctor matched (cloned per-return epilogues) after moving SetQuality below it in the file. The general rule
  "only the first emitted function clones epilogues" is NOT confirmed: a follow-up sweep found synthetic EH and non-EH
  functions cloning at every return in any position, and moving LoadRelay / FUN_004ad1d0 first changed nothing.
  Function order can matter in a specific file; treat it as a variant to try, not a rule.

## Exit tail-merge rules (2026-11-16 study)
- Default is to clone every `if (t) return 0;` exit (with epilogue/dtors); distance, function size, pop count alone
  never trigger merging.
- A trailing return identical to the test exits (`if (c) {...return 1;} return 0;`, else-return, flat trailing
  `return 0`) merges ALL of them into it. Early-return form `if (!c) return 0; {...}` keeps them cloned.
- Exits with vector-dtor calls clone in a fixed pattern: first 2-3 and last 3 get own exits, the middle ones jump to the
  exit three tests earlier; distinct copies cap at ~6 (one dtor array) / 5 (two).
- `if (a || (read, b)) { delete f; return 0; }` lets later delete[] exits tail-merge into it; split into two plain ifs
  to keep them cloned (LoadRelay 119 -> 75).
- Unexplained: some dtor-call counts (k=3,6,9) merge everything, k=5 clones everything; int vs x87 compare can flip it.
- Translation-unit boundaries matter (2026-11-16): ReplayFiles::SaveReplay 0x404100 matched only after its file was
  merged into src/unk_403270.cpp (the replay loader TU at 0x403270-0x403ca0). As the first emitted function of its own
  TU it cloned an epilogue; any emitted function before it (even a trivial extern one) made it share the epilogue as
  the original does. When a function at the start of a .cpp differs only in epilogue cloning, check whether the
  original's TU actually started earlier (address-contiguous neighbours) and merge files accordingly.
- TU-boundary sweep (2026-11-16): of 29 NONMATCHING functions first in their .cpp with an address-contiguous
  neighbour in another .cpp, real merges helped three, by small amounts: StageGrid::Build (into unk_40f390.cpp,
  StageGrid unified in unk_40fcc0.h), StageConfigLoader::LoadConfig (into unk_411170.cpp) and SweepQuery::Cast (into
  unk_418570.cpp, at its address position). Plain concatenations elsewhere changed nothing; neighbours separated
  by an atexit `_$E` stub are genuine TU ends.

## x87 keep-vs-spill rules (2026-11-16 study; matched SpawnCore2)
- A float local used once is just its expression: VC6 evaluates it at the use. A second reference (a real use, or the
  same store written twice - the duplicate store is deleted but its effect stays) pins evaluation at the definition,
  so the value is spilled across a later call as the original does. Dead assignments / (void)x do not pin.
- Held-then-popped (`fld yv; fadd st,st(1); fstp [m]; fstp st(0)`) needs the duplicate store PLUS a `double` local.
- Across a call a float is always spilled; later plain copies become int movs from the slot.
- FPU depth: ~6-7 live values stay on the stack; a spill with fewer live values means a pinned value, not depth.
- Struct copies / field copies into a struct / by-value inline struct args are int movs; separate float locals give
  the mixed copy (multiply-used component fld'd and kept, others int-copied). A 2-float struct temp gives
  int copy-in, fld/fadd/fstp temp, int copy-out.
- Statement chains spill per step only on a local struct member; on float locals or fused they stay on the FPU.

## Int ops in x87 gaps (2026-11-16 study; matched WheelSpray::Render)
- Independent int instructions fill x87 stall gaps (after fld/fsub/fadd/fmul), ~1-2 per gap; a load takes one gap and
  the store using it the next. Source (param/local/global/member) does not matter; stores through a pointer are not
  a barrier.
- How far an int climbs depends non-monotonically on the block's instruction count; extra independent int stores
  before a chain move the landing one gap earlier.
- fcos/fsin take exactly one int ahead of them.
- A `double` local (stored to memory only through a `(float)` cast store) moves the following int one slot LATER
  without changing the x87 ops - the lever that matched WheelSpray (atlasU/atlasV). No lever found to move an int
  EARLIER (FUN_00491c10, LoadCarIni's push-before-fcos).

## Stack slot allocation (2026-11-16 study; matched CarEmitterB::SpawnCore1)
- Slots are ordered by per-variable reference count (higher count = lower address); ties go to the first-referenced
  variable, not the first declared. A variable read several times in one expression counts once if loaded once.
- Counts are per VARIABLE, not per slot: disjoint scratch floats sharing a slot keep separate counts, while one
  reused variable sums them. Merging or splitting scratch locals therefore moves slot order (SpawnCore1 matched by
  reusing one `sv` for slip/speed/lat as SpawnCore2 does).
- An int living in a register but read by `fild` gets a home slot ranked only by its home stores and fild reads.
- A local whose lifetime starts after a parameter's last use takes that dead parameter slot (highest-count local
  wins); if the parameter is used later, the local gets a fresh slot.
- Disjoint lifetimes share slots even in one scope (float+double share an 8-byte slot). A call result held in a
  register gets no slot; a float held across a call always spills; `$T` slots come from fistp/fild casts and EH new.

## Zero-constant register (2026-11-16 study; no match yet)
- A constant 0 gets a register only after enough zero STORES: 4 stores trigger `xor reg,reg`, 3 do not; push 0 /
  mov eax,0 args never trigger it but use the register once it exists. Int/short/pointer zero stores share it.
- Once it exists, `test r,r` for p==0 / h>0 becomes `cmp r,zero`; the zero is hoisted to the dominator of its uses.
- Zero (Z stores) beats a parameter pointer with K simple uses when Z >= 2K+3 (thiscall needs more); ties go to the
  earlier-defined. First-use order and 0/NULL/(T*)0/!p spelling do not matter.
- A byte zero store forces the zero into ebx (xor bl,bl) and the other zeros share ebx; a 16-bit zero uses esi.
- `int r=0; ... if(c) r=2; return r;` with an early `return r` and no calls between uses puts the entry zero in eax
  and inlines the early epilogue (ColBody::Collide's original shape); calls between uses push it to edx.
- The original re-materialises zero (split ranges), so only the first range's weight decides the register.

## x87 commutative operand choice (2026-11-16 study)
- For one product, source operand order never decides the fld (except two locals / two global-pointer derefs,
  where the RIGHT source operand is fld'd).
- The operand with the larger address tree gets the fld; a constant offset (p[1], p->f) outweighs one extra
  indirection, two indirections outweigh *p. So only the x term (offset 0) flips in many dot products.
- Equal trees: lower-numbered param wins; a global beats a stack local/param; a plain-copy float local reverses that.
- A pointer already shared in a register counts as a one-node tree and loses to an operand with an offset.
- A hidden tie-break exists (an extra unused param or an alias local flips some terms); renames change nothing.
- One-expression sums emit the written last term first; statement chains keep source order (ParallelShadow plane sum).

## EH unwind states and frames (2026-11-16 study)
- Each constructed destructible object gets one unwind entry, numbered in construction (code) order; empty or
  inline destructors count the same; PODs add nothing.
- A state store is emitted only if a throwing call follows; constructions with no call between merge into one store
  of the last index. A first store of N means N earlier silent constructions, not missing stores.
- A destructible temporary gets an entry only if a throwing call runs while it is alive (`useref(a+b)` yes,
  discarded `mk(); g();` no). `V c = a+b+a` gives entries a, b, T, c, c'.
- By-value parameter: entry 0 at [ebp+8] in the callee, none in the caller. A sole named return value lives in the
  hidden return slot with no state stores.
- An object whose fields are never touched has an entry but no frame slot; destructible objects follow the
  ref-count slot rule, `$T` temps sort above named objects, siblings share slots.
- Recipe for reading an original map: same [ebp-X] + same parent = sibling blocks / reused slot; a parent chain =
  one block in declaration order; an entry sharing a slot with a call's out-pointer is that call's result.
- Findings: AIDriver 0x49ffa0/0x4a0420 maps already match (frame gaps are scalar slots); PhysicsStep's original has
  9 entries (drag function-scope, wp2 in the speed2 block, f before arm2) - the map-exact variant scores worse
  on insns, so not adopted; ColModel 0x41a890 entry 8 is the first Sub's P3 temporary (map-exact form re-allocates
  the whole function, not adopted).

## Levers from 2026-11-17 (matched PropStage::Load 0x416f30)
- **`fstp st(N)` after a computed result** (`fsqrt; fstp st(2); fstp st(0); fstp [m]`): the result is assigned back into a float local that is still on the x87 stack (`dx = sqrt(dz*dz + dx*dx); m = dx;`). A fresh local or a direct `m = sqrt(...)` stores at once and pops the dead operands instead.
- **Literal vs named constant:** `x * DAT_xxx` (an extern float) makes VC6 `fld` the constant first; `x * 0.5f` keeps x on the stack and emits `fmul [const]`. Check the .rdata value (it was exactly 0.5) and use the literal when the original's operand order says so.
- **Calling conventions of hand-declared callees:** a helper declared `__fastcall` that is really a member (thiscall, ecx = this + stack args) still compiles but shifts pushes/registers (`push edx`, `xor edx,edx` vs `push ebp`). Check the callee's own definition (grep its address in src/) before chasing scheduling.
- **Per-component vector sums** (`v.x = a[0]; v.x += e.x; v.y = a[1]; ...`) reproduce x87 sequences that struct copies plus `+=` do not (SweepQuery::Cast 251 -> 181).

## Register swaps that one extra use fixes (2026-11-17)
- RecPool::Push 0x4013c0 (car/clock ebx/ebp) and ServiceMenu::DrawRepair 0x44a420 (-1 constant vs dp) both flip to the original's registers when one more REAL use is added (a redundant loop compare; a second `col.value = -1` store in the loop). Inert uses (`x;`, `x += 0`, self-assignment) are optimised away first and change nothing. Both variants cost 2-7 bytes, so they were not kept, but they show the original source has one more use of that variable somewhere that compiles to no extra code (e.g. a value reused from a register in a compare or call argument). Look for such a use before trying more statement orders.

## Dossier caveat (2026-11-17)
- `tools/dossier.py`/`triage.py` EH-state columns count only immediate `mov [ebp-4],N` stores. A state stored from a register (`mov [ebp-0x4],edi` with edi = 0) or byte flags near the frame end make phantom "missing/extra state" leads: ColModel 0x41a890, TriCollector::ContactList 0x419be0 and GameG8 0x433bc0 all store the original's state sequence already. Check the raw stores with objdump before briefing an EH lead.

## Store placement outside loops (2026-11-16 study, ~85 compiles; matched SceneEntry::SceneEntry)

With /Oa, measured in synthetic reductions:
- A store written before a block-ending compare is scheduled after the compare, just before the jump, whenever its value and address are already in registers. Aliasing has no effect: same base, other base, global, parameter and through-pointer cases all sink. Disambiguation is not the lever.
- The exception: a store whose base is a single-use reload from the stack (`mov edx,[t]` used only for that store) stays at its source position. If that base is used again, the store sinks.
- A store sinks only until its value register is reused. A value in ecx is pinned ahead of `mov ecx,this`; a value in eax can follow it. Stores cross `add esp,N` and `mov ecx,this`, but never a call. A late store before a call is therefore usually a register choice, not a scheduling choice (StageScreen::LoadLayout).
- A member initialised inside a nested sub-object's inline constructor is emitted in source order, so it lands first. The same member in the outer constructor's flat initialiser list sinks below the following dword zero stores and lets both allocator bytes share `dl`. A wrapper struct is not codegen-neutral; flattening it matched SceneEntry::SceneEntry.
- Inlined list PopHead (ModelCacheState::Reload): the `m_head` store sinks when `prev` is hoisted before the branch and stays early when `prev` is read in each arm. That flips the other inline site too, so it produced no net gain.
- **Inline helpers pin stores (2026-11-16 rounds 8-9).** A store written inside a small inline function stays where the source puts it, the same as a store in an inline sub-object constructor. The same store written flat in the caller sinks. Two places used this:
  - Wheel::Wheel: `SetNormalY(normal)` replaced a `volatile` store and went from 27 to 8 bytes.
  - ModelCacheState::Reload: two inline sites need different orders, so phase 1 calls a twin `PopHeadB` with identical semantics that reads `prev` inside each arm, and went from 18 to 12 bytes.
  
  Two related forms:
  - Accumulators move integer instructions earlier inside x87 code: `float s = b; s -= a; s *= inv;` instead of `(b - a) * inv` (FUN_00491c10, 2 -> 1 insn).
  - Writing the constant first, `ny = 0.85f; ny *= oldY`, moved a lea after the fmul (TrackSelectMenu::Run, 4 -> 3 insns).

## Scratch registers and lea operand order (2026-11-16 study, ~45 synthetic compiles; no residual fixed)
- **`lea r,[a+b]`.** The base is whichever operand is defined LATER in the IL. Source spelling never matters: `len+ptr`, `&ptr[len]`, casts and `ptr-(0-len)` all compile identically. A member of a stack object that is reloaded after a call counts as a fresh, late definition, so it becomes the base. Copying it into a local before the other operand flips the order in synthetic tests. In Car::LoadDriver that local takes a callee-saved register and wrecks the function (984 insns).
- **A temp loaded as `[r+off]` reuses r when r dies at that load.** If r stays live, the temp takes edx instead, and an independent two-load chain is not hoisted above a following shl/sub/lea multiply. This is exactly the ReplayMenu::DrawField split (ours reuses the dying register, the original keeps it live). No code-free way to keep `rec` live was found.
- **An independent load chain is hoisted above a multiply only when a scratch register is free.** The heavier subtree goes first, whatever the source order.
- **First temps.** Pointer temps take eax, then ecx. A value later needed in cl or eax is allocated there. Inside an EH frame, a result instead reuses the register of an operand that is dying. These are weak rules. Synthetic tests reproduce StageScreen::LoadLayout's original shape, but no source lever reproduces it in the real function.
- **Disproved:** the lea base is not chosen by register number, by listing order, or by source operand order.
- **Helper sweep on constructors (2026-11-16 rounds 12-14).** Wrapping groups of member stores in `static __forceinline` free helpers matched four functions: SceneXform::SceneXform, BmfReader::BmfReader (`Zero3`), CarBody::CarBody (`Z3` on eight vectors, which also removed a volatile) and AIDriver::Init (`StoreTuning345`). Each match needed EVERY drifting group wrapped; wrapping only some groups was worse. The helper does nothing when the residual is a register choice or a register copy (ServiceMenu::Init, ReplayHeader::Load, StageScreen::LoadLayout) or a loop-entry compare (WindowRain::Init).
- **Helper parameter order sets the x87 operand order (2026-11-17, matched Car::FUN_00452b20).** `p = a + l` written inside a `__forceinline` helper loads the operand whose PARAMETER comes first: `H_P(p, l, a)` gives `fld l; fadd a`, `H_P(p, a, l)` the reverse, whatever order the expression inside the helper uses. Combined with the helper pinning the p stores past the copy loads, this replaced two volatile hacks. LIMIT (same day): it does not generalise. With stack-local or global operands (0x4ad1d0 box-axis dots, 0x470940 plane sums: 16-32 helper variants each, both parameter orders, every body shape) VC6 emits identical code; the operands in 0x452b20 were members reached through a pointer parameter.

## Global-cause audit (2026-11-17): there is no hidden switch

Question: is one global cause (flag, toolchain, compiler state) behind the 138 NONMATCHING functions? Every candidate
was measured over the whole tree. Result: none. The build setup is right and the compiler is deterministic; each
residual is a source-shape difference. Do not repeat these sweeps.

- **Second witness: the 1.00 build.** `tools/v100.py` maps every 1.01 function onto the disc's 1.00 exe (counts below are from before the 2026-12-08 start-snapping fix; now same 1060, numbers 235, changed 449, none 341) (same source
  four months earlier; both keep `.reloc`, so masking is exact): 1059 byte-identical, 206 differ only in constants or
  offsets, 491 changed, 328 not located. Of the 491 changed ones only two differ purely in operand or store order:
  0x4b76c0 (a source edit, reproduced below) and 0x4baf40 (two member zero stores moved, a reordered initialiser).
  So the original compiler gave the same code for the same source across two builds with different headers: no
  "lottery". Where a small source edit happened (0x420db0: two extra call arguments), only that site moved.
- **Flags.** Removing `/Oa` (match.py could only add flags before): 0 matches gained, 487 lost, in every file. Added to
  the base set, over all 192 files: `/Z7` 0 gained / 0 lost (debug info is codegen-neutral; objcmp needs `.bf/.ef`
  symbols ignored to see that), `/EHa` 0/415, `/GR` 0/1, `/MT` 0/2, `/MD` 0/292, `/J` 0/9, `/GA` 0/0, `/vmg` 0/0,
  `/Gz` 0/145, `/Og` 0/0, `/DNDEBUG /DWIN32 /D_WINDOWS` 0/0, `/D_DEBUG` 0/0. `/Za` does not compile the tree.
- **Declaration count ("entropy").** 1-12 dummy typedefs / prototypes / inline helpers / structs / classes after the
  includes of all 78 files with NONMATCHING functions (4,680 compiles): 0 matches gained. Only four functions react at
  all: 0x4a2440 (known), 0x411600 (487-496 bytes), 0x419f30 (1932 -> 1926) and the matched 0x44d6a0 (breaks under 5
  variants). The flip pattern has period 7 in struct count, so it looks like compiler-heap layout, but it is too rare
  to be a lever.
- **Names.** Renaming every `DAT_`/`FUN_` identifier of a file to random names of random length (7 files, 16 variants
  each): no byte changes anywhere, including in the two count-sensitive functions.
- **Previous function.** Twelve differently shaped functions (empty, loop, x87, EH, big frame, switch, `__asm`, try)
  inserted right before eight near misses: no byte changes. Codegen does not depend on what was compiled before,
  apart from the known epilogue-cloning and "already compiled means non-throwing" effects.
- **Unused locals** (8 kinds x 1-6, ten near misses): one function changed, for the worse.
- **`T* v = (T*)this;` aliases** (24 NONMATCHING functions use one): replacing the alias with the direct expression
  gives identical code in all 21 non-volatile cases.
- **`__assume(x)`** is accepted by VC6 SP5 and can change code, but only where the assumption enables an optimisation;
  it adds no register weight (RecPool::Push, 136 placements). It is not the "one more use with no code" of 2026-11-17.

## Base/index order of `[a+b]` is source-controlled (2026-11-17; lab found through the 1.00 witness)

0x4b76c0 is identical in 1.00 and 1.01 except `[esi+edi-1]` vs `[edi+esi-1]`. No spelling of `dst[len - 1]` flips it
(26 forms), no declaration count either. What does: 1.00 indexes with a fresh local (`int n = len; if (n == -1)
n = wcslen(src) + 1; ... dst[n - 1] = 0;` matches 1.00 exactly), 1.01 with the parameter. Rules measured on
synthetic functions:

- Two registers: the base is the value **defined later** (assignment order, not declaration order). Between two
  parameters the first parameter is the base. A local copy of a parameter beats any parameter.
- Two fields loaded through one pointer: the field at the higher offset is loaded first and is the base.
- A member load made at the use counts as the latest definition, so it is the base against any earlier local.

**Expanded `std::string::append` sites.** The original has 137 of them (pattern: `call _Xlen` ... `lea n,[a+b]`).
In 123 the appended length m is the index and the copy destination is `[len+ptr]`; our compiler gives that for every
plain `s = a; s += b;` and for every twin. In 14 the order is swapped (`[m+len]`, then `[ptr+len]`), and all 14 are in
NONMATCHING functions: Stage::Stage 4, Car::LoadDriver 5 (its entire residual), StageScreen::RefreshUnits 3,
StageScreen::LoadCars 1, BmfReader::ReadMaterial 1. One unidentified source idiom, five functions.

What reproduces the swapped order in small functions (`[m+len]` and `[ptr+len]` together):
- assign and append expanded inside ONE inline member function of the object that owns the string, either a holder
  (`struct H { std::string s; void Set(a, b) { s = a; s += b; } }`) or a class derived from `std::string`, with the
  local declared as that type. Two separate members (`Asg`, `App`), `operator=` + `operator+=` wrappers, a free inline
  function taking `std::string&`, chained `(s = a) += b` and plain statements all give the normal order.
- It needs the real class: with a renamed copy of `<xstring>` the order is kept, but it is lost when the constructor
  stores the three zeros directly instead of calling `_Tidy()`, or when `_Tr::copy` is replaced by `memcpy`. Whether
  `_Grow`/`_Eos` have bodies does not matter. Any twin reached through a cast (`(Twin*)&path`, `(Twin*)this`) gives
  the normal order; a twin declared as the local's own type gets `[m+len]` but not `[ptr+len]`.
- It is lost as soon as another object with a destructor is alive at the site (a `File f(...)` before the append, in
  either declaration order, also a `new`'d one deleted later). A temporary that dies in its statement or an object in
  a closed block does not disturb it; plain live values do not either.

Open: LoadDriver's swapped sites run with two ModelFile objects alive (unwind states 1 and 4), which no form above
survives, so the original's construct is still unknown. In LoadDriver itself, combined members on the cast twin, on a
holder twin and on a class derived from the real string with the real fields (`#define private public`) all leave the
same 10 bytes; plain `path = dir; path += "x";` statements expand all eight appends (3805 bytes), one inline helper
called eight times expands too few (3540). Next step with a real chance: read how c2 orders the operands of an
address add (c2.dll, the routine that builds `[base+index]`), instead of more source variants.

## Inline by-value members keep stores and FPU values (2026-11-18; matched ViewFrustum::Init 0x4ba620)

- When the original STORES components of a local vector that our build keeps on the x87 stack (`fstp [m]` / `fst [m]`
  missing on our side) and squares a value with no multiply that produced it (`fld st(2); fmul st,st(3)` for z*z), the
  local is an object whose INLINE MEMBERS do the work: a ctor taking floats, `operator*=(float s)` scaling all three
  components, and an inline length. The this-pointer makes the object address-taken, so every component statement
  stores; a component initialised to 1.0f and scaled folds to the scale itself (`z = 1.0f; z *= f` -> f).
- The length's term order is not free: `float l = y*y + z*z; return l + x*x;` matched; `y*y + z*z + x*x` and
  `x*x + y*y + z*z` in one expression gave 10 lines, a three-statement `l +=` chain 15.
- A dead store to a parameter that the original keeps in memory (`mov [param],0`, read back later) can be written
  through an existing alias of that slot (PauseMenu: `float& y = *(float*)&reset; y = 0.0f;`), which the compiler
  cannot fold; no volatile needed.
- `insdiff --norm` hides frame offsets: a function at "4 lines" can still have its whole frame permuted (FUN_004ac920:
  216 raw lines). Check the raw diff before calling something a near miss.

## Normalise tails and store groups (2026-11-18, iteration 2)

- **Normalise with values held on the x87 stack** (`fld z; fld y; fld st(0); fmul st,st(1); fld st(2); fmul st,st(3);
  faddp; fld x; fmul x; faddp; fsqrt; fstp st(2); fstp st(0)` then `fdivr; fld st(0); fmul [x]; fstp [x]; fld [y];
  fmul st,st(1); fstp [y]; fld [z]; fmul st,st(1); fstp [z]; fstp st(0)`), exact in TriCollector::ContactList:
  `double zv = v.z, yv = v.y; double l = yv*yv + zv*zv; l = l + v.x*v.x; zv = sqrt(l); float len = (float)zv;
  double k = K / len; float kf = (float)k; v.x = kf * v.x; v.y = v.y * k; v.z = v.z * k;`. Float locals for y/z fold
  back into the members (no change); the held values need `double`. `double k` alone gives y/z right, the float copy
  `kf` gives x its `fld st(0); fmul [x]`.
- **A scale through an inline by-value member** (`struct SV3 : Vec3 { void operator*=(float s) {..} }`, `u *= size`)
  holds the scale on the stack (`fld s; fld st(0); fmul [x]`); operand order inside the member body is ignored (all
  commuted bodies compile alike).
- **Store-group helpers need the right grouping, not the right order.** Source order of independent constant stores is
  ignored (LoadEffect: 120 permutations identical); what moves them is which stores share a `__forceinline` helper.
  Groups that worked: four equal stores (`S4`), pairs (`S2`), and in LoadTextures `Ones60` called BEFORE `LightState`
  although the original emits the state stores first. A helper does not stop stores sinking below a following `cmp`
  (LoadTextures meters), and a helper on one more block can wreck the function (Ones40 on a flare: 266 lines).
- **A statement after a destructible local's scope** (`{ ...ScenePoint p...; } i++;`) puts its store after the EH
  state reset, as the original does (StageGrid::Build).
- `add eax,-4` in an insert expansion is the template's `_Last - _M` pushed as a call argument (last use of the
  register); the real copy_backward loop gives `lea eax,[edx-4]`, a hand loop `sub eax,4`. StageGrid::Build's
  `mov ecx,eax; add eax,-4; cmp` matches neither (20 forms).
- Judge agent results by the RAW insdiff too: two changes this iteration lowered the normalised count while the raw
  count rose (frame permuted or a call moved); both were rejected.
- (iteration 3) The double-held normalise needs the accumulator's kind to match too: with a plain `float s[3]`
  accumulator (TriCollector::Contact) the same source puts `fsqrt` after the `fstp st(2); fstp st(0)` pops; with a
  `ScenePoint` (EH object) it comes first as in the original. Term order and which double receives the sqrt are read
  off the original per site (ShadowUpdater: `a` is x*x + y*y + z*z into z, `u` is x*x + z*z + y*y into y).
- The x87-stack signature scan (`fld st(N)` original-only lines) also flags quad-vertex UV stores (WindowRain ctor),
  where no vector scale exists; read the hunk before assigning the lever.
- (iteration 4) **Mixed vector copies are per component.** Where the original loads one component as a float and
  int-copies the others (`fld [src]; fsub r; mov y; mov z; fstp x`), write exactly that: the float component from the
  SOURCE (`lo.x = pos[0] - r;`) or from a float local held across the copy (`float rx = r.x; ... r.x = s * rx;`),
  the others as int copies followed by in-place `-=`/`*=`. A whole-struct copy constructor lets VC6 fuse the y/z
  loads and deletes their stores (TriCollector::Contact lost 20-40 bytes that way).
- `fld s; fld st(0); fmul [x]` for only the x term of a scale while y/z use `fld [y]; fmul st,st(1)`: x is multiplied
  by a second float COPY of the scale (`float k = size; float k2 = k; u.x = k2 * u.x; u.y = u.y * k; ...`), the same
  shape as `double k; float kf = (float)k` in the normalise form.
- A chained zero store `a.x = a.y = a.z = 0.0f` emits z, y, x (reverse of the written order).
- AIDriver 0x49ffa0: a this/other register swap was cured by REMOVING uses of `this` (caching forward.x/y/z in
  locals), not by adding uses of the other pointer; the size then moved away, so it was not kept.
- (iteration 5) Raw insdiff counts on exact-size functions are dominated by shifted jump targets: PlayerNameMenu::Run
  shows 96 raw lines for ONE real hunk (2 bytes early). Count the hunks, not the lines, before ranking.
- A by-value `SinCos(float a, float& s, float& c)` helper does not lower the angle's slot rank (UpdateSteering: no slot
  moved); merging two disjoint scratch floats into one variable does move the homes but changes the size.

## The double-temp lever on last-instruction residuals (2026-11-18, iteration 6; matched StageSounds 0x4150b0)

- When ONE int instruction (a pointer local's home store, a reload after a call) sits one x87 gap too EARLY, compute
  the neighbouring float expression in a `double` local and store it through a `(float)` cast:
  `double inv = 1.0f / len; v *= (float)inv;` (StageSounds, match) and `double yd = K * sy; float y = (float)yd;`
  (TrackSelectMenu::Run, reload order after a call fixed). The x87 instructions do not change. The one-expression
  product form works; accumulator-style doubles (`yd = sy; yd *= K`) and doubles on the wrong operand do not.
- Combine it with moving the int's source statement: declaring the pointer local AFTER the float statement put its
  store one gap early, the double then moved it into place. Neither change alone matched.
- A statement written before a function-static's declaration sinks past the guard test to just before its `jne`
  (store-placement rule), and the guard byte load still hoists: Car 0x454d10's original order is scale, then
  `static axis`.
- A pointer local declared after the inline helper that stores through the same object puts its home store after the
  member stores (0x454d10 H3).
- `fld st(0); fmulp st(1),st` for a square (0x454d10, AIDriver 0x49f1f0) is still unreproduced: mixed local/member
  products, copy locals, doubles and accumulators all give `fmul [mem]` or `fmul st,st(1)`.
- Helpers in budget-padded functions: a new `__forceinline` helper costs about one unit of inline budget; raise the
  trailing `Bal(1)` count (ReadMesh: 5 -> 6 or more restores the string-function shape) before judging the helper.
- (iteration 7) Limits of the double-temp lever: it moves an int instruction LATER only; where the original has the
  int EARLIER than ours (FUN_00491c10) every double pushes it further away. It does nothing to a volatile read's
  position (AIDriver 0x4a1050), to an `fstp` of a held value among int copies (ModelLoader::ReadMesh), or to slot
  homes (a `double` local gets a QWORD slot the original does not have).
- A `(float)(double)(a * b)` cast on ONE term of a sum makes that term the first one loaded (PhysBody 0x41c540), and
  `double d = a * b; t = (float)(d + c * e) + ...` sets the term order of a sum that plain reordering cannot change
  (CarLight::Render depth).
- Register roles of two chained int values (`c`, then `g = c | c << 8`) flip when ONE variable is reused for both
  (`g = F(...) & 0xff; g = g | (g << 8);`) instead of two locals; that removed CarLight::Render's volatile.
- (audit, 2026-11-18) Three scores can disagree: normalised insdiff lines, raw insdiff lines, and match.py's
  "differing bytes". A 1-byte size change shifts every later jump target (raw lines and bytes explode while the
  hunk count drops), and agents' reported sizes were wrong twice today. Before merging a partial, read the
  `built N bytes, original M; K differing bytes` line from match.py yourself and compare all three with the previous
  state; keep a change only if the size gap does not grow and the differing bytes do not rise, or say explicitly why.

## Reload hacks are real containers; base/index via inline member reads (2026-11-18, matched GameG6 0x432e10)

- `*(T* volatile*)(base + off)` reads repeated to stop CSE across calls: the original reads a `std::vector` element.
  View the three-pointer block as `struct V { std::vector<T*> v; }` at its real offset (allocator byte at +0, begin at
  +4) and index through `&*v.begin()`: every site reloads begin after the preceding call, exactly like the original,
  and the receiver load lands before the temporary's EH state store.
- Base/index order (NOTES "Base/index order of [a+b]"): with begin reloaded at the use it is the latest definition
  and becomes the base (`[edi+esi]`). Reading the INDEX member inline at each site as well
  (`... + *(int*)((BYTE*)this + N) * 4`, no `int sel` local) makes the index the later definition, giving the
  original's `[esi+edi]`; VC6 still CSEs the index load into one register with one `shl`. A cached `sel` local, a
  second local, comma-expression assignments and helpers all keep begin as the base.
- `rects[sel]` with a plain index gives a scaled address (`[edi+esi*4]`); the original's unscaled `[esi+edi*1]` with a
  separate `shl esi,2` is the byte-offset form `(BYTE*)begin + sel * 4`.
- A volatile read that only keeps a float on the x87 stack across int copies is a `double` temp
  (`double kd = mass; float k = (float)kd;`), byte-identical (Car::LoadCarIni).
- (iteration 9) A member load hoisted above an earlier test can come from the OTHER branch reading the same member
  first: both arms read it, VC6 merges the reads and hoists one. Reading a different member first in the other arm
  removes the hoist (Car 0x4693a0).
- Swapped append sites (LoadDriver, 2026-11-18 lab): at all five sites the instructions and the LOAD order already
  equal the original's; only the operand order inside the two `lea`s differs. Insert/replace/iterator-range/explicit-
  length forms change the call sequence (1650-1730 differing bytes). In a synthetic `Set(a, b) { s = a; s += b; }`
  member the swap appears exactly when no destructible object is alive before the call; with one alive the only asm
  difference is one EH state byte store scheduled into `_Grow`'s call setup. The original swaps with two ModelFiles
  alive, so the construct is still unknown; register choice does not predict the order.

## Plain-copy float locals set fld/fmul roles in dot products (2026-11-18; FUN_004ad1d0 129 -> 37 bytes)

- In a sum of products over STACK-LOCAL vectors, operand swaps, parentheses, term order, statement chains, helpers
  (value or reference parameters) and double casts all compile identically. Copying a SUBSET of the scalar factors
  into plain float locals in a braced block flips which factor is `fld`'d per product and with it the term order:
  `{ float ax = A.x, ay = A.y, az = A.z, bx = B.x; r = ay*B.y + (az*B.z + ax*bx); }`. The subset differs per site;
  search all 2^6 subsets for one site (script it), keep the best, replicate to same-shaped sites.
- For a single product `v.z * k`: `{ float c = v.z; v.z = c * k; }` gives `fld [v.z]; fmul [k]`; copying the scale
  instead does nothing (AIDriver 0x4a0420).
- It does NOT work when the operands are mixed locals, globals and pointer fields (ParallelShadow::Prepare: 460
  compiles, roles never flip, many copies change the size), nor when one term is a volatile read (the volatile term
  is always emitted first).
- Centre/sum init interleaved with int copies: hold the float add in a double and store it after the neighbouring
  struct copy (`double sx = c.x + b[3]; c.y += b[4]; Vec3 d = *src; c.x = (float)sx;`).
- A copy-constructed struct (`Pos3 a = position;`) and a member-wise copy schedule their loads differently; use the
  one whose load/lea interleave matches, per object (SingleRace::Slot6: a copy-constructed, b member-wise).

## Swapped append sites: solved (2026-11-18, matched Car::LoadDriver 0x455070)

The 14 `std::string::append` sites with `[m+len]` / `[ptr+len]` operand order (see "Base/index order") are the REAL
template members, the 123 normal-order sites in NONMATCHING code are our hand-expanded twins. Recipe:
- Declare the string as a class DERIVED from `std::string` (not a cast twin: any twin reached through a cast gives the
  normal order), with the helpers the original calls out of line (`Grow`, `Eos`, `Tidy`, an out-of-line `Append`)
  declared in the derived class, fields read through a raw `{char a; char* ptr; size_t len; size_t reserve;}` view.
- At each swapped site call the real members through thin inline wrappers: `void AssignStd(const char* s)
  { assign(s); }`, `void AppendStd(const char* s) { append(s); }`. Leave the normal-order sites of the same function
  as the existing hand forms: the original source really mixes the two.
- The real members would expand `_Eos`/`_Grow` inline (+83 bytes in LoadDriver). Spend the inline budget with
  trailing `Bal(1);` calls at the END of the function (budget is consumed from the last statement backwards; padding
  at the start or before the first string statement has no effect). LoadDriver: exact size for 2-6 `Bal(1)`, more
  shrinks the function (appends stop expanding).
- Model: `LDStd` in src/unk_452b20.cpp; `StageStr` in src/unk_420490.cpp flipped one RefreshUnits site the same way.
- Still to convert: Stage::Stage (4 sites), StageScreen::RefreshUnits (3), StageScreen::LoadCars (1),
  BmfReader::ReadMaterial (1).
- (same day) BmfReader::ReadMaterial matched the same way with the real `insert(0, x)`: a hand-expanded std::string
  member can distort code AROUND it (a null test's `mov/test` vs `cmp [m],0`, which register reloads `this`), not
  only its own leas. Where a function still carries a hand-written string twin member, try the real member on a
  derived class and re-sweep the trailing `Bal(1)` count (ReadMaterial: exact only at N = 2; 0-1 too big, 3+ far
  too small) before chasing the neighbouring hunks.
- (iteration 16, limits of the recipe) Swept on eight more near misses: where the original's string site is an
  out-of-line call or a hand-shaped ctor/dtor, the real member at the right `Bal(1)` count compiles to exactly the
  hand twin's bytes (0x436250, 0x443790, 0x44c580, 0x403ca0, 0x4b0e90, 0x4b1640). The recipe only pays where insdiff
  shows a swapped `[m+len]` lea pair or a hunk INSIDE/adjacent to an inline-expanded member (ReadMaterial's null test
  sat directly after the insert). Do not sweep it on residuals that are far from every string statement.
- A by-value 8-byte struct copy of two adjacent float fields loads high-then-low (`mov ecx,[m+4]; mov eax,[m]`), but
  the struct takes a different stack slot than two scalar floats (declaration position does not move it), and
  float arguments of a forceinline helper are loaded left to right, not right to left.

## Compiler-build and renderer-DLL witness check (2026-11-19): both ruled out

- **VC6 RTM compiler (cl 12.00.8168, the Rich header's "1 C, 14 C++" objects).** `RT_VC_BIN=bin_rtm tools/vc6.sh` selects
  a side-by-side copy of `toolchain/vc98/bin` with `C1.DLL`, `C1XX.DLL`, `C2.DLL`, `CL.EXE` from `VC98/BIN` of the VS6
  disc image (objects carry `@comp.id` 0x000B1FE8). A full `match.py` run under it gains no function and loses six
  (0x42ddc0, 0x474c50, 0x483de0, 0x488690, 0x4a2440, 0x4a4170); of the 133 NONMATCHING only 0x40a850, 0x411600 and
  0x41ef60 change at all. No game function wants the RTM code generator; the RTM objects are not in 0x401000-0x4bcfc6.
- **`Device/bbdx8.dll` as a witness.** Game functions found byte-identical (relocations and external calls masked) in
  the DLL: image conversion 0x4aafa0, 0x4ab010, 0x4ab910, 0x4ac920 (DLL 0x1001e7c0-0x1001fb38), transform math
  0x4b5360/0x4b5430/0x4b5540, 0x4b73f0, 0x4bc680, 0x49b380, 0x49ad30, 0x472c90 and the small STL helpers. The three
  NONMATCHING image functions are identical there, so the DLL adds no second form of any NONMATCHING function (no fuzzy
  hit above 0.5 for the other 130).
- **RecordTable inserts 0x490050/0x4901b0/0x490310.** An inline copy of the 0x48ffd0 accessor at every use is not the
  source (group is recomputed per use: 545-567 bytes vs 341). `record->time` in the compares instead of a `key` local
  does not give `record` a register (13 -> 14-19 insns; flat final store stays at 54-56).

## Whole-function twins and the naked-predecessor effect (2026-11-20, 2 matches)

- **`tools/twins.py`** (the similarity scheduling other AI decomp projects use: rank stuck functions by their nearest
  matched function, here difflib ratio over instruction shapes of the ORIGINAL). Three NONMATCHING functions had a
  matched twin above 0.99. Port the twin's source form and helper classes verbatim before trying anything else:
  - 0x422fc0 StageScreen::LoadLayout MATCHED with the vector view of TrackSelectMenu::BuildRects 0x4451c0
    (`PushBack` x7 + `PushBackExpanded`), which the hand-expanded eighth site never reached (stuck at 11 bytes).
  - 0x437220 MATCHED as the same body as 0x437770 on the same class (the originals differ in one text id).
  - 0x4b1af0 (twin 0x4b1ec0, 0.992): the twin's index-store form changes 604 -> 601 bytes only; ebx/ebp roles stay.
- **A function compiled right after a `__declspec(naked)` function clones its epilogues**, like the first function of
  a TU. 0x437220 with the correct source still failed (1384 vs 1346 bytes) until a compiled function preceded it; any
  emitted non-naked function works (even `int f(int a) { return a + 1; }`), a declaration does not. Fix used: move the
  naked transcription to the end of the file. This is why the 2026-10-30 and 2026-11-16 attempts with "the twin's
  shape" were rejected as worse.
- Sweep: a trivial function after each of the 338 naked functions (100 files) changes one byte count (0x411600,
  493 -> 496) and no status. The effect only decides the match once the source is right, so **context levers must be
  re-tested on the candidate source form, not only on the current NONMATCHING body** (the 2026-11-17 "previous
  function" audit tested the latter). Ten NONMATCHING functions follow a naked one (0x411600, 0x417ee0, 0x421e30,
  0x436250, 0x459910, 0x4693a0, 0x4746b0, 0x49ffa0, 0x4b59b0, 0x4b95b0, 0x4bbb30): when a variant of one of these
  comes out with duplicated epilogues, retry it with a compiled predecessor before discarding it.
- **RecordTable inserts 0x490050/0x4901b0/0x490310 MATCHED (2026-11-20)**, the stuck sibling cluster twins.py lists as
  `N` twins. Reading the original's address arithmetic showed every access is `records + ((list*23 + car)*10 + i)`
  (the accessor 0x490010 with the group precomputed): the loop test, both sides of the shift and the final store are
  that same expression, with `record->time` re-read in the compare and fresh `i`/`k` counters. Our hand-made `first`,
  `p` (strength-reduced pointer) and `key` locals were the whole residual; three weeks of register-order variants
  kept them. Rule: **when the original recomputes an address from its indices at the store, drop every cached
  pointer/key local and write the indexed expression at each use.** 0x490310's list is `(!a ? 0 : a*11+2) + b` in
  one expression (`list += b` as a statement: 337 vs 339 bytes).
- 0x450be0 SlotMenu::Slot3 (twin 0x44cfb0): partial, title block exact, 272 -> 203 bytes; see its comment.
- **0x490470 RecordTable load: 543 -> 2 differing bytes, size exact (2026-11-20)** with the same rule. What did it:
  `RT_REC(base + h, k, e)` written out three times in the first old format (no `record` pointer: this alone moved
  `this` to ebx and fixed the field-copy scheduling of the *second* format), `base + h + 3` left inside both
  expressions of the second format (the compiler then folds `(base+h+3)*23 + c + 1` into the original's
  `base*23 + 0x46` induction slot), `c = unk1f - 1` with car `c + 1`, and `counts[c]++` on an `unsigned char` array
  as the index (gives the original's `xor edx,edx / mov dl / and ecx,0xff / inc dl`). Residual: one temp register
  (the 23-slot is loaded into esi, ecx here); ~45 variants and permute.py did not move it.
- Mechanical trial of the rule on the other stuck functions (inline each cached pointer local of the 28 NONMATCHING
  functions that have one in a loop, score with match.py; 53 trials): no match. One kept gain (0x4a0420 side loop,
  184 -> 173 bytes). 0x45e480's `row` looked good by size (gap 99 -> 11) but the original does keep that pointer in
  a slot (`lea edx,[edx*4+0x4fb0f8]` at 0x45feaf): **size gap alone is not evidence, check the original's access
  pattern first.** Small size-gap moves left unexamined: 0x401cf0 `a`/`b`, 0x419f30 `s`, 0x459910 last `r`.
- Sibling clusters from twins.py (2026-11-20, four Sonnet agents, one per file, plus own checks): no gain on
  0x492e40/0x4921d0, 0x449860/0x44a420, 0x419be0/0x4193a0/0x419770. Findings worth keeping:
  - 0x492e40 RunAttract rect hunk: in the original the local rect has **no EH state**; state 6 belongs to the by-value
    argument temporary and drops back to 2 after `call [edx+0x58]`, and the four fields are stored as immediates and
    reloaded for a memberwise copy. Tried: destructor-less `RectVals` local + `RectArg(const RectVals&)` converting
    ctor (values forwarded, 303 bytes differ vs 264), `RectArg : RectVals` with base copy (reloads appear but in
    ecx/edx pairs, 299), `int r[4]` forms (275/771). Open: a local type whose copy into the argument is the
    compiler-generated one yet whose argument type has a destructor.
  - 0x449860 DrawTune: original re-reads `unk28` after the colour store and spills `tuneTime[unk28]` before the
    itoa call; `cost`/`row` placements give identical bytes; the SetColorObj setter is worse here (3000 bytes).
  - 0x419be0 ContactList: original int-copies all three fields of e1/e2 before the fsub (ours fuses the z load),
    copies `pos` field by field; ScenePoint(x,y,z) ctor, un-hoisted operands, dropping `ok` are all worse.
  - 0x401cf0 MeshSetLoader::Load: indexed `elems[j].a = new MV[frames]` loop compiles identically to the `q++`
    form. The open cause is unchanged: the original reloads `this->frames` at the allocation loop and at the frame
    loop, ours forwards it in ebx from the first statement (/Oa).
  - RaceMode 0x48a920/0x48b080/0x48a070 (agent, light pass): no gain. 0x48b080: the original keeps the row counter
    in ebp (`inc ebp; push ebp` for the rank) and a separate edi cursor over DAT_00565494; a do-while row loop with
    `i` declared before the first Draw reproduces `xor ebp,ebp` and removes the duplicated guard (750 -> 732 bytes
    differ, but size 1410 -> 1393 vs 1422, not kept). Untried: that form plus an explicit `Player**` cursor.
    0x48a920: x184/x510 are moved to fresh slots before the row loop ([0x1c]->[0x30], [0x20]->[0x1c]); an inline
    identity helper folds away; a two-float struct assignment is untested.

## Levers from 2026-12-03 (asm -> C++ conversion day, ~20 near misses matched)
- **Unwind map shows extra destructible members.** If `tools/ehmap.py` lists objects destroyed with a shared empty dtor
  (0x402c90) that our class lacks, add them as typed members with an inline empty `~T(){}` (same layout). Matched
  WrappedGlyphFont ctor/dtor (GlyphColor at +0x120, GlyphTail at +0x148). Out-of-line dtors add calls; keep them inline.
- **Reference local for a dead arg slot.** `GrowArray& o = *out;` puts the loop iterator in the original's dead
  argument slot (TimedLists::Collect).
- **Pointer alias in a loop test.** `S6Vec* v = &elems; for (i = 0; v->Has(i); i++) elems.first[i]->F();` hoists
  `first` into ebx for the test while the body re-reads `this->first` (RaceScene 0x411260 / 0x4112e0).
- **`double` accumulator over separate statements** in the original's fld order: `double z = a*w1; z += b*w2; ...`
  (TriangleCircumcircle::Calculate). Single expressions are reordered by VC6.
- **Accumulator to fix fld/fadd operand order:** `float right = size; right += x;` gives `fld size; fadd x` where
  `size + x` / `x + size` both give `fld x` (Game 0x437cc0).
- **Chained assignment order** sets fst/fstp order: `a[2].x = a[1].x = v;` (Game 0x4360c0).
- **Running index for byte stores:** `text[i++] = ':'` keeps colon/terminator stores in place; constant offsets get
  hoisted (FormatSplitTime).
- **Read a member into a local right after a store** to move its load earlier (`int u = sprite.unk9c;`,
  WrappedGlyphFont::CreateTexture).
- **Plain-copy float local inside a forceinline helper** pins one component's load order (CarEmitterC::AddTo).
- **Volatile store barrier (fakematch).** `*(volatile int*)&unk40 = 0;` orders the race-mode Reset stores
  (Replay/Ghost/Single/NetRace::Reset); a volatile reference to bitfield flags gives one load/and/store per clear
  (T_56b0b0::Update3D). Use only when it makes the function exact, with a `// fakematch:` comment.
- **Naked-predecessor effect, again.** Converting a naked asm body can flip the NEXT function (string operator+
  0x408fd0 after Config::Validate) - that match was an artefact of the asm predecessor.
- **Header-count effect, again.** Four more public declarations in `File` flipped FUN_004a2440; the methods are now
  declared only under RT_FILE_TYPED_LAYOUT / RT_FILE_CHUNK_HELPERS.
- **Dead zero stack store = returned object with a destructor.** `push ecx; mov [esp],0` that is never read is VC6's
  return-value flag when a function returns a class with a dtor by value (hidden return pointer, `ret 8`). 0x414330 was
  `ScenePoint ScenePoint::operator-(const ScenePoint&) const` (twin of operator+ 0x419f00), not a float* Sub.
- **Loop store over a small array** (`for (i = 0; i < 4; i++) used[i] = 0;`) gives VC6's lea/dword-store form where
  memset gives the wrong store order (TrailQueue::Clear).
- **Inline helper parameter order picks stack slots.** Params of an inline (x87 asm) helper get slots in declaration
  order; the first reuses a dead argument slot. `CrossAsm(float* result, const float* a, const float* b)` (result
  first) matched BodyAxis::PointVel 0x4204f0, together with a `ScenePoint` by-value return (dead flag store).
- **Chained assignment can cost registers.** `pos[1].y = pos[0].y = y;` made VC6 copy x/y into spare registers (+2
  bytes) in MenuScreen DrawCellA/DrawCellB/DrawBar; plain per-point stores matched. (The opposite of the fst/fstp case
  above: try both.)
- **Test the stored value, not the result local**, to reuse the add's flags: `result = (*value += delta); if (*value < 0)`
  gives `jns` (AdjustVolume); `if (result < 0)` re-tests.
- **Combined conditions vs nested ifs**: `if (cur != 0 && delta < 0) ... else if (cur == 0 && delta > 0) ... else ...`
  matched MenuScreen::Toggle where nested ifs were 1 byte short.
- **Parenthesised assignment chain for `fst tmp; fstp [mem]`:** `d->age = (age = step + d->age);` (age used later)
  matched WindowRain::Update and fixed CarRain::Update; a separate `int left = n; do {...} while (--left);` counter
  gives the original's `mov ebx,eax` loop counter.

## Levers from the overnight loop (2026-12-03/04)
- Re-read a global instead of copying it into a second local (`int i = G; if (G >= end) return 0; p = &buf[G];`):
  a copy `i = pos` merges both into one register and moves the pushes; re-reading keeps them apart
  (FUN_004054f0 matched, 129 -> 130 bytes).
- `if (100.0f < expr) { ... }` around the body, with the sum written again inside `sqrt`, instead of a `len2` local
  and an early return (TrackOwner::AddPoint 322 -> 324, size exact).
- Counted array walk as `for (int k = 8; k; k--) { T* p = &arr[8 - k]; ... }` instead of `p++` (one byte shorter
  loop head; FUN_004a1390 287 -> 286, size exact).
- Two pointer locals initialised from the same member: their declaration order decides which one gets the copy
  instruction (`short* src = indices; short* dst = indices;` closed PartitionAxis 187 -> 189).
- Digit chains: declaring `q = m / 10` straight after `m`, then the digits, keeps the division where the original
  has it (FormatTimeDelta 274 -> 149 differing).
- Constructor/init store order: VC6 moves independent stores, but where a repeated constant's stores sit in the
  source decides whether it becomes an immediate or a register (Sprite::InitDefaults 216 -> 219).
- Declare a float temp before a struct local and write the struct's members inline, rather than through a
  forceinline setter (Drivetrain::TorqueAtRpm 311 -> 307).
- Linkage of a global changes its compiler-generated destructor thunk: an external `std::vector` global keeps a
  dead stack slot for the inlined empty `_Destroy`; a file-static one does not (`_$E35` 0x4a4c90 matched).
- tools/objcmp.py now accepts a relocated pointer table followed by a byte index table after the body (sparse
  `switch`); the table bytes are still compared exactly (StageScreen::Fun_004242a0 matched with no source change).
- One trailing store reached from every path (`best = previous;` instead of storing early) lets VC6 clone the
  store per exit like the original (AIDriver 0x49d560). Storing early on one path merges the exits.
- A vector whose original destructor calls `_Destroy` out of line while ours inlines it: a same-layout twin with
  an out-of-line `Destroy` (StVecD style), switched on only in the destructor's file if the full twin changes other
  functions' inlining (T_56b0b0 dtor via SOUND_DEVICELIST_TWIN; a typedef in the #else broke 0x4a2440).
- Edges built as "copy, then subtract in place" with the copy done as int bits: forceinline CopyBits/SubFrom
  helpers keep VC6 from forwarding the copy (CShape::Init).
- Functions whose original starts `push ebp; mov ebp,esp; push ecx; mov [ebp-4],ecx; mov ecx,[ebp-4]` and then has
  hand-scheduled x87 are inline `__asm` bodies in the original (unk_4b5140 matrix routines); C++ cannot match them.
- A strength-reduced `p->first[j]` (cached pointer) where the original re-reads `first` each pass: make the list a
  nested vector member and index it with operator[] (StageScene::ScanEffects).
- XOR/decrypt loops: index the buffer (`buf[i] = c ^ key[(start + i) & 0xff]`) rather than walking a pointer; VC6 then
  strength-reduces exactly like the original (File::Refill).
- Store order of independent colour/field stores can be the whole difference: sweep all read x store orders
  (TintVertices matched only with red, green, blue for both). A clamp helper with a result local (`int r = v; if
  (v < 0) r = 0; else if (v > 255) r = 255; return r;`) gives the original's `mov ebx,ecx` before the compare.
- "Recompute after the compare" (`if (d.Length() < best) best = d.Length();`) when the original calls sqrt twice.
- Missing EH frame with a destructible temp present: VC6 /GX drops the frame when every callee is already known not
  to throw, i.e. defined earlier in the same TU. Defining that callee after the function restores the frame
  (ModelObject::Draw, FindByRadiusSquared moved to the end of model_triangle_cache.cpp). Check `calls.py` callees
  defined above the target before anything else when the original has an EH frame and ours doesn't.
- The original re-reading a vector's `first` every pass (plus a stack temp): index through a reference to the
  member, `T**& first = v.first; ... first[i]` (StageScene::CollectHandles).
- Not a lever: `volatile` bitfields in SoundFlags reproduce Play3D's separate load/and/store clears but break
  Update3D's read-side copy; a volatile member breaks compiles. The local volatile in Update3D stays.
- Division operand order: `float q = a; q /= b * c;` gives the original's `fld a; fild b; fmul; fdivp` where
  `a / (b * c)` gives `fild; fmul; fdivr [a]` (LoadRallyData 2393 -> 2395 bytes, 2 left).
- Lead (QueueSpeech): a file-local layout twin of std::deque with the iterator ctor out of line reaches the original
  size (887, 553 differing) but was used through a cast; the principled form is declaring m_speechQueue as the twin
  type under a per-file #define in sound.h, as SOUND_DEVICELIST_TWIN does.
- Loose BYTE "flags" spread at irregular offsets may be the `flags` member of embedded objects: type them as the
  object (ModelPart cockpitFx0..4) and write through `ModelPart* fx = &v->cockpitFxN;` locals to get `or [mem],cl`
  (Car::SetCockpitView). Direct member access did not.
- A re-read of an index after each store: the stores go through a typed array indexed by wheel (`wheel[n].rate`,
  CarWheelSetup[4], stride 0x34, recovered from where the drivetrain starts), via a forceinline SetRate(v, n, rate).
  Separate scalar members let VC6 forward the index (Car 0x466520).
- switch cases that jump past a following `if (ch)` zero test: `goto` a label inside the if block (keyboard hook);
  int-typed ternary constants (`upper ? int('A') : int('a')`) give `and -32; add imm` where char constants give movsx.
- Independent float scale statements: their order alone decides the x87 schedule; sweep permutations (SetBounds
  122 -> 70) before trying temps or helpers.
- Squared-distance sums: `d2 = y*y; d2 += z*z; d2 += x*x;` in three statements (and per-component copies instead of
  a struct cast) fixed FindZone's store/reload pair and kept `best` on the FPU (317 -> 36). A 1e6 bound compared as
  double came from the .rdata float (`double best = DAT_004e13e0;`), not a double literal (QWORD load).
- `x = drag * x` with a float `drag` (left operand) gives `fld st0; fmul [mem]` (drag kept on the x87 stack);
  `x *= drag` and `x * drag` do not (ExhaustSmoke::Emit). Per-component Vec3 copies instead of `p->pos = *pos` drop
  an extra lea/ebx/ebp.
- Each sqrt in its own named float statement (`lf = sqrt(..); lc = sqrt(..); r = lf / lc;`) restored the call order
  and size of FUN_004b3470 (770 -> 489).
- Not a lever: the FormatTimeDelta digit-chain order does not carry over to FormatSessionTime (0x486be0).
- StageScreen::Free: an indexed loop gives the ebp zero; the original's redundant inner `h != 0` check is still
  unexplained (an `s[0]` re-read reproduces it, steering only; inline delete helpers fold it).
- Rung 5 (brute force, 2026-12-04): both matches came from hand structure, not from permute.py (six 60+ minute runs
  found nothing). PlaneMask: index `planes + 4 * i` instead of advancing the pointer. AIDriver 0x49bfa0: a `Car*` local
  with `c->body` re-read per statement instead of one `CarBody*` local. A tiny standalone .cpp with the same flags
  compiles in ~2 s and is the fastest way to probe a register tie-break.
- Left as allocator tie-breaks no source spelling reached (permuter 60+ min each): VidImage::Create (esi/edi on the
  throw path), RecordTable 0x490470 (esi/ecx temp), GlyphFont::GetWidthW and Measure (b+a+w vs b+w+a, the source
  already reads b+w+a), LoadRallyData (AssignC terminator base/index). Candidates for rung 6 (context/TU).
- Rung 5, iteration 16 (2026-12-04): six more 3-4 byte tie-breaks (0x4a3a00, 0x436250, 0x443790, 0x456820, 0x474c50,
  0x4a7920) did not move under 30-150 hand forms plus permute.py each. 0x436250 is a two-sided bind: the
  prologue stores and the loop back-edge reloads both follow the local init order, in opposite directions. It also
  follows a naked function (see "naked-predecessor effect"). 0x4a3a00: only the delete block right after the
  `Release()` block gets the ecx temp; every other delete block in the function already matches.
- Rung 6, iteration 17 (2026-12-04): TrackSelectMenu::Run 0x443790 matched with a `float*` pair over two adjacent
  members (`float* scale = &text->scaleX; oldX = scale[0]; oldY = scale[1]`), marked `// fakematch:`: member reads
  in either order, float& aliases and an 8-byte struct copy all failed. Same-shape loads in the wrong order after
  every member spelling are a sign the original indexed the pair.
- Context levers that changed nothing on 2-4 byte tie-breaks: function position in file, a trivial or throwing
  predecessor, moving into the real TU at its address (0x4a3a00 into winmain.cpp), include order, helper vs inline
  forms. Note: 0x436250's file has no naked function; its "naked predecessor" listing above was by address only.
- Rung 6, iteration 18 (2026-12-04): two levers.
  - **Loop as a forceinline helper**: SnowFall 0x474c50's 4-byte reload swap after the vertex loop went exact once the
    whole loop moved into `static __forceinline void FillSnowVerts(EffectVertex* v, int n)`. Only works where VC6 does
    inline the helper: CheckTriangles' chunk/triangle loops stayed calls (133 / 69 bytes).
  - **Raw byte offsets change register allocation**: Car 0x4693a0's a/b/1/2 register rotation (18 bytes, called an
    allocator tie-break in five passes) went exact when `((BYTE*)o)[0x9d] & 0x40` became `o->unk9c & 0x4000`, the
    same `test byte [reg+0x9d],0x40`. Removing raw-offset casts is a matching lever, not only cleanup: 32 NONMATCHING
    functions still have them (iteration 19 targets the closest).
- Rung 7, iteration 19 (2026-12-04), raw offsets to typed members on six near misses: one match (ColModel::Transform,
  which also needed the sqrt in a named `float len`), one gain (ReadMesh 74 -> 58), three readability-only. The
  lever is real but not universal: typing the fields did not move Reload (store/cmp order), LoadRelay (frame size)
  or DrawField (rally index register). A typed `MenuGame::stages[]` at +0x3680 broke the matched SaveGame::LoadSlot
  (2059 vs 2053 bytes): splitting MenuGame's `unk0` pad changes LoadSlot; keep that access raw until a spelling
  that keeps LoadSlot is found.
- Rung 7, iteration 21 (2026-12-04): CarRain::Update matched by writing the counted loop as
  `for (int left = n; left; left--, d++)` instead of `do { ...; d++; } while (--left)`: the loop form decides where
  the count is spilled relative to the first `lea`. Try the for/do-while swap whenever a near miss differs only in a
  spill next to the loop head.
- Rung 7, iteration 22 (2026-12-04): PropStage::Reset matched by writing three adjacent float members through one
  local view (`struct V { float x, y, z; }& c = *(V*)&cx; c.y = 0; c.z = 0; c.x = 0;`, `// fakematch:`; a float*
  pair also works): the second time tonight that a view over adjacent members moved a store/load past a neighbour
  (TrackSelectMenu::Run was the first). If cx/cy/cz become a real Vec3 member in unk_416f30.h the view can go.
  SkidMarks::Render: splitting the last term off a float sum (`d += view[14];`) fixed the sum's schedule (13 -> 6).
- Rung 7, iteration 23 (2026-12-04): reading two adjacent ints through one `int*` (typed as `int position[2]`) moved
  a base pointer into esi (SaveGame::FillHeader exact); replacing raw `*(int*)&` member copies with the existing
  typed `SetBits` helper matched Car 0x45b2c0. A reference local to a sub-object (`Drivetrain& drive = wc->drive`)
  changed the load schedule; using `((WheelCar*)car)->drive.` at each call fixed it (IntegrateSpin 18 -> 2), and
  reusing a local (`I = 1.0f / I`) instead of a new `inv` fixed a spill slot. The counted `left` loop fixed a
  register swap in PartitionAxis (18 -> 8), its second success tonight.
- Rung 8, iteration 24 (2026-12-04): per-function pragmas are not the cause of the stuck 2-8 byte near misses. Each of
  0x442b20, 0x490470, 0x4aa460, 0x4aad10, 0x4a3a00, 0x436250, 0x456820, 0x4a7920, 0x46d5d0, 0x474a80 and 0x418370
  was wrapped in `#pragma optimize("a"|"g"|"y"|"t", off)`, `#pragma optimize("s"|"p"|"w", on)` and
  `#pragma auto_inline(off)`: same bytes or worse in all 88 compiles ("y" off and "t" off change the size). With the
  2026-11 per-file sweep this closes rung 8 for register-choice ties. v100.py classes: 0x4a5d00, 0x475030,
  0x49b670, 0x4b8c30 are byte-identical in 1.00 (no source edit to learn from); 0x4a3a00's delete blocks are new in
  1.01; 0x4aad10's format switch became calls in 1.01.
- Rung 9, iteration 25 (2026-12-04): four exact matches and a 35 -> 2, all by making the source look more like
  ordinary code, not less. Shared theme: VC6 schedules stores differently depending on WHICH pointer expression they
  go through. Stores through a base-class pointer (Car 0x464530 SetEffectTexture), through the container each time
  (gcd_think `NODE_REQ(node)->x`), or through a forceinline helper's parameter (WindowRain SetVec, SnowFall
  FillSnowVerts) keep source order; stores through one cached local or a derived member can be hoisted, sunk or
  regrouped by value. Also: indexed `&a[j]` lets VC6 create its own induction pointers (hand-walked pointers do not
  reproduce them); `double` temps give `fld st(0)` reuse; `int n = count; if (n <= 0) return; T* list = entries;
  do {...} while (++i < n);` reproduces count-before-guard / array-after-guard loads. The 1.00 build is a second
  witness: where 1.00 and 1.01 agree byte for byte, the gap is source shape, not a 1.01 edit. v100.py can mis-locate
  a function start (0x456820, 0x423b90): check the prologue. A ~40-line standalone copy that compiles in 2 s is a fast
  bench for 1000+ variant searches.
- Rung 9, iteration 26 (2026-12-04): when OUR build reproduces the 1.00 code but not 1.01, the 1.01 source differs
  in a small detail right there (language.cpp: dropping a `number = i + 1` temp switched to the 1.01 register choice).
  One reused local instead of two (`int type = ...; ... type = ...;`) changed frame-slot packing everywhere
  (ServiceMenu::Init 61 -> 25). VC6 hoists a following `new`'s size push above DWORD stores but not above float stores
  (LoadCars: SetQuad4 float helper). Under /Oa a memcpy through a reference lets VC6 move a later clear of the
  copied range ahead of the copy (ReadLight; the 1.01 binary does exactly that). `int i = 0; if (i < n) { T* e =
  entries; do {...} while (e++, ++i < n); }` reproduces a guard against esi with e kept on the stack (LoadCars).
- Rung 9, iteration 27 (2026-12-04): six exact. Read the ORIGINAL's operands, not just its order: which base register a
  load uses names the source expression (SkidMarks: x via the quad pointer, y/z via the loop pointer); a "reload of a
  dead argument slot" can be an uninitialised local VC6 put in that slot (get_sockaddr, public GameSpy SDK shape);
  follow esp shifts from pushes before deciding which local a store hits (IntegrateSpin's "swapped slots" were a real
  bug: the term goes to the inertia). Where a global string pointer is defined changes register choice (file-static
  vs extern: VidImage::Create); the throwinfo names the real exception type (runtime_error). GameObj 0x436250: VC6
  orders a loop's back-edge constant reloads by the first constant that survives optimisation in the entry block,
  and the prologue stores by init order (open: a surviving `1` before `wait = 0` that emits nothing).
- unk_4ab910/unk_4ab010 also throw "Out of memory" through `extern char* PTR_s_Out_of_memory_0050216c`: the
  file-static form gave FUN_004abf30 587 -> 583 but FUN_004ab910 got worse with a changed original size (1556 ->
  1523, suspicious: check how match.py sizes it) and unk_4ab010's CStr/AStr wrappers need a non-const char*. Reverted.
- Rung 10, iteration 28 (2026-12-04, Fable): five exact on functions that survived rungs 5-9.
  - Callee-saved register for a reload while a scratch register looks free = some other value was evaluated
    earlier than the emitted order shows; a named local read ahead of the statement reproduces it
    (RecordTable: `int n = counts[c];` before the store, `counts[c]++` after).
  - Base/index order (`[a+b]`, base = later-defined value) applies to string terminators too: the original's
    `[n+dst]` means the pointer variable was defined before strlen (LoadRallyData).
  - A `push` scheduled one slot off between FP instructions sits a fixed number of INSTRUCTIONS into its basic
    block: one dummy store earlier in the block moves it one slot (test that first), then find a source form with one
    more scheduled-then-removed instruction (ViewManager: `dt = pow(..); dt = 1.0f - dt;`). Bench scripts:
    scratchpad keep/n2_tools (pv.py parallel runner, blk.py block printer, w11.py sweep).
  - The "14 swapped string-append sites" are not a source idiom: an expanded append's operand order depends on
    which OTHER std::string members VC6 expands in the function (inline budget). Delete hand std::string twins, write
    plain std::string (=, +=, operator+), then sweep a trailing no-code ballast / a discarded c_str() (RefreshUnits,
    LoadCars). Inline calls AFTER a site change what expands at it; ballast before it does not.
  - match.py/objcmp.py do NOT check relocation TARGETS: GameObj 0x436250 stored ba24/ba20 in swapped order with
    identical bytes. A relocation-target audit is being built (tools/reloccheck.py).
- Rung 10, iteration 29 (2026-12-04, Fable): six of six exact.
  - Hand-walked pointer pairs -> plain indexed access; VC6 makes its own induction pointers (PartitionAxis).
  - Hand std::string erase twin -> the real member that expands the same way (`resize(0)` = erase(0) with
    _Tidy/_Grow/_Eos out of line) (File::Close). Before writing a library twin, try every real member spelling.
  - Inline 3-float operator= plus an element-loop matrix copy (still rep movsd) moves a store past the copy (Sync).
  - Back-edge reload order also follows the TREE SHAPE of entry-block assignments: `j = (mesh = At(i), 0)`
    (CheckTriangles); try on GameObj 0x436250 (`wait = (x = ..., 0)`).
  - An int one slot LATE among x87 ops = block short of scheduled-then-removed instructions: count with dummy stores,
    then supply them with two-step float conversions `float x = int_expr; x *= K;` (FUN_00491c10). This is the
    "move an int earlier" lever the 2026-11-16 study had not found; try it on LoadCarIni's push-before-fcos.
  - `mov esi,ecx` before `call dtor; push esi; call delete`: dtor `this` and the delete argument are two values;
    destroy through the global, free through a copy taken inside the if (FUN_004a3a00).
- Rung 10, iteration 30 (2026-12-04): two exact.
  - Callee-saved register stolen from a named pointer by a lazily saved temp: type the local as the struct pointer
    and let member access supply the offset (`M2_Box* boxA = a->box; ... boxA->lo`) (Car 0x458590).
  - Stack-slot signature (which locals share slots across loops) shows variable SCOPE: one function-scope variable
    shared by several loops keeps its slot, per-loop locals pool and alternate (BuildColourLuts).
  - Instruction-count lever confirmed again on LoadCarIni's wiper push (exactly one removed float store: 11 -> 4),
    but only with a dead store in one of two twin blocks; not kept (steering in a non-exact function).
- tools/reloccheck.py (2026-12-04): MATCH does not imply right targets. Commutative x87 operand swaps
  (`fld A; fmul B` vs `fld B; fmul A`) are the commonest wrong-target finding; the bytes are identical.
- Rung 0, iteration 31 (2026-12-04): operand order of `const * global` under VC6 (relocation targets, same bytes).
  - A plain literal is always loaded SECOND (`fld global; fmul literal`), whatever the source order.
  - A named constant is loaded FIRST in `kName * global` (named `static const float`, or an extern at the original
    .rdata address): `static const float kRecordLeft = 16.0f; x = kRecordLeft * DAT_0056aea8;`.
  - Two globals: the order follows the source (`DAT_004e1488 * DAT_0056aea8`).
  - Sums of two globals keep VC6's order whichever way written; `float t = A; t += B;` gives the source order but can
    shift the schedule (DrawPhoto/DrawBook: right order, DIFF 2; open).
- Rung 10, iteration 32 (2026-12-04):
  - Check helper types against their real definitions: a 16-bit return/param/local chain (`unsigned short`) moves the
    `mov reg,eax` after the call (ComputeBoundsAndSphere); any `int` in the chain breaks it.
  - Frame size short by one slot and two block-scope copies of the same struct: one FUNCTION-scope temp reused by every
    copy (SlotStore::LoadRelay 26 -> 1); try on SaveRelay 0x44e3e0.
  - `/FAs` listings print the named stack-slot map; slot packing follows reference counts and first reference
    (model in unk_474c50.cpp history), decided before register allocation.
  - SoundSource::Reset: the /G6 scheduler issues constant-load chains first and successor-less stores in source order;
    a real basic-block boundary reproduces the original. Bench: scratchpad keep/p1_bench.
- Rung 10, iteration 33 (2026-12-04):
  - Callee-saved swap between a result variable and a hoisted loop bound: `continue` exits vs nested positive ifs
    (FindZone; the `always` case in an else arm duplicating the update).
  - Dot-product term order inside ONE expression is canonical: write the sum as statements (`t = a; t += b; t += c;`)
    to set it (FindZone, also d2-style sums).
  - Addresses holding round numbers shared across files (0x4e14e0 = 256.0, 0x4e14e4 = 417.0, 0x4e14e8 = 512.0) are
    pooled `__real@` literals: write the literal, it is loaded second (DrawPhoto/DrawBook).
  - A hand-written down-counter loop vs `for (int k = 0; k < n; k++)`: VC6 makes its own down-counter for the `for`
    with a different register/guard layout (StageScreen::Start). Prefer the plain counted loop.
  - Struct copy through a temp optimised away: fill the temp with an element loop (VC6 still emits rep movs) and
    memcpy it out (SaveRelay).
  - A value VC6 computes early may be its own statement in the original (SaveRelay `int words = slot * 35;`).
- Rung 10, iteration 34 (2026-12-04):
  - A value computed EARLY in the original but late in ours may need a second use that dies late: a dead conditional
    on it (FormatSessionTime `if (tens > 9) tens = 9;`, fakematch). Dead plain assignments are removed too early.
  - `fabsf(x)` vs `(float)fabs(x)` changes the scheduler's ready list (where a `mov reg,imm` filler lands)
    (fun_004b3ee0). Swept repo-wide: 3 more small gains.
  - Field stores in plain address order with colours through an inline 4-float setter: VC6 hoists the `= 1` stores
    and keeps the other constant immediate (Sprite::InitDefaults).
  - Indexed array members instead of hand-made element pointers, and counted `for` instead of down-counters, again
    (FUN_004a1390, RasteriseObject: an `__asm` clear loop became a plain loop).
  - Per-branch named locals fix eax/ecx/edx rotation; the rotation state carries across the join (AIDriver 0x4a1050).
- Rung 10, iteration 35 (2026-12-04/05):
  - Stores that stay above the argument loads of a call: the local was built by a CONSTRUCTOR (`SplineParam u(x, x*x, x*x*x)`)
    (TorqueAtRpm). A constructor added to a shared header type changed an unrelated function (SnowFall::SnowFall): keep
    it file-local until that is understood.
  - An update the original applies just before a copy overwrites it = copy-then-update through an inline operator=
    under /Oa (CarRain::SetBounds).
  - Inline budget: vector size()/empty()/capacity() and string max_size() count one unit each; operator[]/begin/end do
    not (Config::Validate).
  - A destructible local whose scope ends in a join block splits a loop pointer into a callee-saved register:
    early `continue` from each arm removes the join (UpdateTyreTracks).
  - Raw float* stores into a struct vs typed member stores through inline operator=: changes which stores VC6
    forwards (ModelLoader::ReadMesh).
- Rung 10, iteration 36 (2026-12-05):
  - Hand std::string twins: write the inline paths exactly as VC6's xstring does (operator[] -> _Freeze -> _Grow, a
    `unsigned char& Refcnt(p)` read at every use, never a cached char): register choice eax/cl follows (StageSounds 0x414fe0).
    Same for _Tidy: call it, don't inline its three stores (CarObject).
  - A local struct copied from a global: copy-INIT (`HudPoint m = *(HudPoint*)&g;`) not field stores (NameMenu).
    Ternary call argument vs if/else with two calls: check which the original's push order shows.
  - Field stores via local pointer copies let VC6 sink successor-less stores; through the member they stay in source order
    (Screen1378::Setup).
  - A store reached through an inline function's returned pointer + non-zero offset is pinned in source order (VC6 treats
    it as aliasing); named pointer locals, helper parameters and index 0 are not (Sky::AddLayer).
  - Permuted stack slots consistent across repeated blocks: enumerate variable-merge partitions that agree with the
    original's slot sharing (UpdateSteering: one shared cos/sin/sinToe set for both wheels).
  - Hand byte offsets (`idx*12`) often hide typed element references; VC6 hoists the multiply in reference declaration
    order (MeshSet::Interp).
- Rung 10, iteration 37 (2026-12-05):
  - A register swap that no change to one variable's uses moves: add uses of the OTHER variable. A goto past a shared
    store (or a tail-merged duplicate store) hides a source use the allocator still counts (Screen1378::Frame).
  - `jl` vs `jb` decides a counter's signedness; vector appends through an inline PushBack wrapper change the push
    order; `i++, p++` in the for header puts the increments in that order (ModelObject ctor).
  - A hand-walked struct cursor at an odd offset is VC6 strength reduction of `list[j].field`; the base field is chosen
    by last-reference order (Car::SunFactor).
  - Two byte stores to the same flags field with no reload between them: two RMWs through `BYTE&` inline helpers on
    the member (CityLight; candidate: CarLight 0x46e8e0).
  - A spilled loop offset with a `First+k` temp: re-read `begin()` into a local at the top of each iteration so the
    address stays [k+first+off] (T_56b0b0::Play; candidates Play3D 0x499770, ReleaseSample 0x499340).
- Rung 10, iteration 38 (2026-12-05):
  - DEAD DEBUG-LOG STATEMENTS COUNT: 1.00 has logger calls (1.00 0x470cf0) that 1.01 compiles out, but the dead
    statements still change VC6's inlining of STL members (_Eos/assign/append) at earlier sites. Restoring them as a
    compiled-out macro (`#define SOUND_LOG if (1) {} else DebugLog`) made LoadSample match with plain string code.
    Likely the real cause behind the discarded size() "inline budget" pads in ~20 files: check 1.00 for log calls there.
  - Argument pushes land part-way through constant stores: write every float group through an inline setter with float
    parameters (all groups, not a subset) and move early-loaded int assignments first (ParallelShadow::Create).
  - A float result's fstp sinking past the next call's argument loads: store it through an inline setter (RecPool::Push).
  - Store order pinned via sub-object accessors returning a pointer (Car::FUN_004658a0, as Sky::AddLayer).
- Iteration 39 (2026-12-05), debug-log lever results:
  - Restored 1.00 logs changed bytes only where they shift STL inline decisions (LoadSample); in eight other functions
    they were byte-neutral, and in Stage::Stage five of them cost a byte. The 1.00 logger 0x470cf0 is an empty `ret`.
    Dead logs move _Eos decisions non-monotonically (0 and 3 logs gave the same code in LoadSoundFiles).
  - The inline budget counts inline CALLS: plain std::string in LoadSoundFiles needed exactly 3 more inline calls than
    our source to get the original's call pattern (unidentified).
  - Frame slots are ordered by reference count BEFORE tail merging: one extra reference in a branch (`before += progress`
    in each branch, merged by VC6) moves a variable's slot (Slot6).
  - tools/v100.py locates the 1.00 twin of very large functions mid-function (Stage 0x40c9b0 -> real 1.00 0x40b330;
    CarObject 0x45e480 -> real 0x4583b0); v100log then undercounts. Check the prologue by hand for big functions.
  - Hand-unrolled clear stores where the original has `xor reg,reg` per group: they were loops (CarObject).
  - memcpy in hand string twins vs `std::char_traits<char>::copy` (xstring's _Tr::copy): the destination through a
    parameter gives `add eax,ecx; mov edi,eax` (RunAttract, Run 0x4921d0).
  - Check by-value argument TYPES against the callee's slot: an "int rect" that was really a float colour explained a
    volatile hack (RunAttract).
- Rung 10, iteration 40 (2026-12-05):
  - A loop that consumes its bound (`width >>= 1`) vs a fresh copy (`int w = width`): one extra variable re-ranks
    registers and decides an [ebp+0] encoding (Texture::Upload).
  - 1.00 struct copies that 1.01 emits as interleaved per-component stores: give the field type an inline
    component-wise operator= (Car::AddContact).
  - A "zero register" that moves around is VC6's own constant, placed wherever a register is free; free the register,
    don't add a zero variable (SkidMarks::Expire/AddSegment). 1.00 can inline a callee 1.01 calls (Expire).
  - Object declared early (EH state before a computation) makes VC6 sink scalar temps to their use; a block boundary
    the optimiser removes late (one-trip loop / constant-flag if) keeps them in place (PhysBody, fakematch).
  - `/FAs` frame offsets (build/slotmap/*.asm) show slot sharing more clearly than slotmap.py's table (AIDriver).
- Rung 10, iteration 41 (2026-12-05):
  - `if (x == C) return 0; return x;` compiles to sete/dec/and; `if (x == C) x = 0; return x;` gives the branch
    (T_56b0b8::Start). Similar SDK-sample shapes (DX8 NetConnect) are worth reading for networking code.
  - `continue` vs `goto next` (label at the end of the body): same branches, different register ranking (SlotMenu::Slot3).
  - `x * 4` vs `x << 2` inside an OR expression changes how VC6 distributes shifts (ColModel::ComputeSel).
  - A by-value `const float&` vs `float` parameter of an inline operator changes register choice (LoadSounds).
  - Plain colour store vs `SetColorObj(Color(c))` temporary shifts the scratch-register phase of the rest of a draw
    routine (ServiceMenu::DrawTune/DrawRepair).
  - Real container/string calls (ObjectList::AddTail, std::string operator+) spend the inline budget that Bal() pads
    were faking (LoadTextures: 30 pads -> 2).
- Rung 10, iteration 42 (2026-12-05):
  - `cosf`/`sinf`/`atanf` (math.h inline float wrappers, by-value float parameter) vs `(float)cos(x)`: moves an x87 op one
    slot against an integer copy (UpdateSteering). Try wherever `(float)cos/sin` remains, like the fabsf lever.
  - Frame slots, two swapped with equal instructions: enumerate scope partitions of the neighbouring variables
    (loop-local vs function scope, uninitialised locals). Counts are flat per variable; ties go to the variable whose
    last reference comes first (AIDriver 0x4a0420, toy bench).
  - A load from an argument slot that looks like `x = arg` can be an uninitialised local homed in that slot
    (AIDriver 0x4a1050; an original bug, like get_sockaddr).
  - The EH unwind map counts named locals and temporaries: compare state counts (tools/ehmap.py vs /FAs) to recover which
    intermediate results were named (FUN_004b3470 onAC).
  - Declare-then-assign (`ScenePoint ab; ab = vb;`) through a user-written operator= sets frame slots and copy schedule
    differently from copy-init (FUN_004b3470).
  - A one-argument inline helper around a call (`CarTypeName(t)` = FUN_00405380(t + 0x138)) shifts the scratch-register
    rotation by its parameter/return temps (RaceMode 0x48b620). Same for `SetColorObj(Color(c))` temporaries.
  - `if (x == C) x = 0;`-style: where a variable holds a byte flag and al must stay live, the position of `flag = 1`
    decides add al vs add bl (FormatTimeDelta size gap).
  - Assigning a constant at the top of a switch case instead of before the return stops VC6 folding it into the return
    (NetRace::OnMessage: result in ebp).
- Rung 10, iteration 43 (2026-12-05):
  - Raw `__asm { fld; fistp }` blocks in a function body change VC6's global register allocation; the same code through
    an inline FloatToInt() helper does not (CarInput 0x458b30: exact, volatile removed). Sweep other bodies with raw asm.
  - Duplicating a call into both if/else arms (VC6 tail-merges them to identical code) still counts the uses for
    register ranking (ReplayMenu::DrawField).
  - Loose members that the engine reads as one block (b8..cc: centre, radii, flags) are a typed sub-object; inline
    setters on it keep byte flag stores and ordering that plain member stores lose (CarLight ctor; CityLight 0x46eec0
    has the same pattern).
  - Re-reading an element through its container at each use instead of a `T* g = &arr[i]` local changes the add order
    (GlyphFont::GetWidthW).
  - Hand string twins can be replaced by real std::string once the inline budget of the rest of the function is right;
    a grid over "inline helper vs open-coded" sites finds the budget (Game 0x430f60).
  - Slot packing (SlotStore::LoadRelay probes): variables by descending reference count, ties by first reference; each
    takes the most recently created free slot, else a new one. Was: "address-taken locals never share" (corrected
    2026-12-08, see iteration 67: a block-scoped address-taken local is live to the end of the function only until
    another address-taken local is declared in a LATER block; then its slot is reusable after its own block).
  - math.h f-wrappers (sqrtf/powf/sinf/cosf/atanf) swept over all NONMATCHING functions: small gains in five, none exact;
    floorf is much worse where tried.
- Rung 10, iteration 44 (2026-12-06):
  - EH unwind maps show control flow: a state store reached from several exits ("jumps into the middle of
    `mov dl,1 / mov [state],dl`") means `continue`-style early exits, not nested ifs (TriCollector trio).
  - Copy-construct at first use (`ScenePoint e1(*p1)`) vs declare-then-assign: both levers exist; which one is
    right per local is visible in the int-copy grouping before the first fld.
  - A dead store `mov [esp+8],eax` in a small free routine can be a template instance (`_Destroy(_First,_Last)` in
    an out-of-line `std::vector<T*>::~vector`): try `template class std::vector<...>;` + SYMBOL (PtrHolder::Release).
  - Under /Oa, which side of an overlapping copy/clear pair goes through a reference decides which stores the
    scheduler lets pass a rep movs (ReadLight).
  - Back-edge constant reload order responds to the body's inline expansions: replace hand string twins with real
    std::string and grid the inline-helper sites (GameObj 0x436250, Game 0x430f60).
  - When the 1.00 build inlines a function (v100.py "none"), byte-search its inlined copies for the store order
    (SampleBuffer::Reset).
  - Global "dat_" clusters can be fields of a known table (CameraTable::presets[6]): check other references.
  - Raw asm macros identical to shared helpers (X87Xform/X87Cross): the helper with direct arguments can change code;
    with the same named locals it is byte-identical.
- Rung 10, iteration 45 (2026-12-06):
  - Hand first/last vector structs with Size() helpers hoist both pointers and strength-reduce; VC6's real
    std::vector re-reads `last` for size() and indexes `first` with lea (FindZone, NearestCheckpoint). Candidates:
    CpVec, SceneVec, TrackVec and any `first ? last - first : 0` pattern.
  - A per-iteration copy of a loop-invariant input (`float q[3] = {p[0], p[1], p[2]};`) reproduces the original's
    forwarded/dword-copied stack copy inside the loop.
  - A static fallback object's field type shows in the zero store (`int` field -> zero register kept): use the real
    struct (TrackPoint) instead of float arrays.
  - Model loader family: second position copy field-wise; translation clear through a reference after a plain memcpy.
  - Mat4::Mul / Mat4Local::Multiply / SceneTransform::Multiply have asm-body frames (push ecx; mov [ebp-4],ecx) and
    hand-written dec/jne row loops: not reachable from C++ under the no-asm rule.
- Rung 10, iteration 46 (2026-12-06):
  - Two identical virtual calls in sibling branches get tail-merged; per-branch locals (and reading the pointer
    directly in each branch) keep them apart (OnLobbyMessage).
  - A cascade of ternaries vs one if/else-if chain with -1 sentinel indices changes block layout (GetAxisRange).
  - A "redundant inner null check" before a destructor call is plain `delete p` with an out-of-line destructor.
  - VC6 copies an epilogue into an early exit only when the previously compiled function has a catch handler: some
    size gaps in out-of-line template copies are emission-order (PCH) effects, not source (std::operator+ 0x408fd0).
  - Vector conversions do not help where the original strength-reduces the loop (StageGrid::FillCells): the original
    did not use vector inlines there.
  - A file-local `struct AVec3 : Vec3` with a field-wise operator= lets VC6 drop dead component copies without
    touching the 125-includer header.
- Rung 10, iteration 47 (2026-12-06, Sonnet):
  - A function that fills a two-float out array may really return a small struct by value (hidden return slot):
    GlyphFont::Measure became exact as `Vec2 Measure(...)`; its caller then reuses the result slots.
  - `(float)i + f + j` (int first, cast) gives fild/fiadd/fiadd; integer adds before the conversion do not.
  - A `c ? a : a*t` operand to an out-of-line operator+ makes VC6 add a conditional-destruction flag; the
    original shares one call tail without it (FUN_004b3dd0, open).
- Rung 10, iteration 48 (2026-12-06, Sonnet):
  - Inline budget: VC6 stops inlining once a function has used its budget; ten discarded inlinable calls
    anywhere in the T_56b0b0 ctor make the second deque const_iterator() go out of line as in the original
    (nine do not). A real source of the extra inline calls is the lead; the dummies are only allowed in an
    exact function.
  - Read `test ah,0x40` / `je` pairs carefully: the Tri3::Overlap chain had been read inverted for weeks; the
    original ends in a third `else if` plus a shared Coplanar call, and the tail is Moller's published code.
  - Published algorithms (Moller tri-tri, SDK samples) are worth reproducing literally, temporaries included.
- Rung 10, iteration 49 (2026-12-06, Sonnet):
  - Into a memset-zeroed struct, VC6 keeps stores in source order relative to argument loads: put the
    remaining explicit zero stores last if the original does (ForceEffect::SetParameters).
  - A pointer field aimed at a parameter (`p = &a`) vs at a per-iteration local filled later (`p = &m; ... m = a;`)
    changes the frame and size.
  - `if (j < n) do {...} while (++j, p++, j < n);` reproduces a guarded loop entry that `for` does not.
- Rung 10, iteration 50 (2026-12-06, Sonnet):
  - A product used first as a call argument and only later named (`Print(sx * 184.0f); ... float x184 = sx * 184.0f;`)
    makes VC6 reuse the argument temp and copy it into the local (`mov eax,[slot]; mov [new],eax`).
  - Inline budget again (QueueSpeech, T_56b0b0 ctor, FUN_004abf30): VC6 1.01 builds put some std::deque /
    std::string helpers out of line where ours inlines them. Discarded vector calls and deque back() count toward
    the budget; deque size()/front()/begin()/end() do not. Look for the real code that spent the budget.
- Rung 10, iteration 51 (2026-12-06, Sonnet):
  - A 200+ byte shortfall in geometry code can be a hand-written C++ transform where the original has the x87
    block (X87XformT / X87Cross): try the shared helper first (SetBaked, MeshTriangleCache, SpawnCoreB).
  - An `__asm` inline helper placed before an unrelated function in the same file can change that function's
    code (MeshList::Copy 217 -> 236); move the asm user later in the file.
  - A function that becomes exact gets reloccheck for the first time: expect wrong targets (imports such as
    timeGetTime vs GetTickCount, literal floats vs the original's constants) and fix them before merging.
  - x87 helper sweep (2026-12-06): all 36 NONMATCHING functions whose original has the X87Xform/X87Cross block already use it (or an equivalent file-local asm helper); the lever is exhausted. PtRot::Rot 0x4b5850 is the reverse case (ours has a block, the original none).

## Iteration 55 (2026-12-06): locals that the original never had
- LoadingScreen::Load became exact by *removing* cached locals (imageWidth/imageHeight, a Sprite* alias): the original re-reads `image->width` and indexes `tiles[index]` at each store. When ours has an extra frame slot or a value pinned in a callee-saved register that the original spills or re-reads, try deleting the local first.
- Loops that advance by a clamped size (`y += rowHeight` where rowHeight = min(rest, tile)) instead of the nominal step stopped VC6 carrying `(float)x` across iterations.
- StageGrid::Build 1200 -> 29: hand begin/end pointer pairs were real std::vector members again (size() includes the null check; front(), empty()). Subclass std::vector with an out-of-line member (GridRefVec::Ins at 0x4bc680) when the original calls _Insert_n out of line.
- Remaining-volatile sweep: CityLight's FlareUV and RaceMode 0x48a070 still had untagged volatiles in inexact functions; both came out (and both diffs shrank). Look for more: `grep -n volatile src/*.cpp` near NONMATCHING markers.

## Iterations 56-59 (2026-12-06): copies, idiom hunt
- DrawNameTagWide became exact in two steps: first component-wise Vec3 copies where the original moves floats through int registers (1692 -> 57), then the head's `Vec3 cursor = *(const Vec3*)position;` copy-construct placed after the depth sum (EH state store lands before the first call). Copy shape (ctor, copy-construct, component-wise) is a per-site choice: try each site separately.
- Idiom hunt over the matched corpus (tools/idiom.py): `lea eax,[reg+imm]; mov <callee-saved>,eax` appears only for memcpy/struct-copy destinations and string-copy loops; `add reg,-4` only as the pushed `_Last - 1` argument of vector's `_Ucopy`. No source spelling reproduces either in CarObject::~CarObject or StageGrid::Build (every `last - 1` spelling folds to `sub eax,4`): treat both as register-allocator outcomes and stop spelling variants.
- Merge policy reminders used this week: duplicate variables (`scaleK = scale = ...`), double reads of a field, `int zero` holders, int<->float round trips through helpers are steering and are rejected in inexact functions even when they gain; keep the honest remainder if it still beats the baseline.

## Iteration 65 (2026-12-08): x87 values kept by repeated member calls

- A length that the original keeps partly on the x87 stack (y/z loaded once, reused) is reproduced by repeating an
  inline MEMBER call in the condition (`v0.LengthXZY() < v1.LengthXZY() && v0.LengthXZY() < v2.LengthXZ()`), not by
  a cached local or a free helper: VC6 CSEs the member call through `this` and keeps its loads live. Free helpers and
  float locals copy the floats from memory instead. (AIDriver 0x49e3d0, 2525 -> 2258, no steering.)
- Put such helpers on a file-local subclass (`struct AiVec3 : Vec3`) rather than on a shared header type: adding
  the members to Vec3 itself changed SaveGame::LoadSlot and SnowFall::SnowFall in other files (inline budget).
- A zero that the original loads once and keeps on the FPU across several stores is the .rdata 0.0f global
  (DAT_004e134c) read at each store; literal `0.0f` stores become integer `mov [m], 0` instead.
- Still open, same function: arms where the original holds a value as an x87 double (width, speed-cap k) only
  reproduce with `double` temps, which is steering until the function is exact.

## Iteration 66 (2026-12-08): x87 square order, constant registers

- VC6 squares the top-of-stack value first in any single-expression `a*a + b*b`, whatever the operand or argument
  order (arguments of an inline helper load right to left, so they only decide which value sits deeper). To square
  the deeper value first, compute its square in its own statement inside the inline helper:
  `double yy = y * y; return yy + z * z;`. Made TrackOwner::AddPoint exact (with `// fakematch:` double temps).
- A constant the original keeps in a register (`mov ecx,1; cmp eax,ecx; ... mov [m],ecx`) appears when the
  register's definition dominates only the arms that use it. If the first test is for the other value
  (`if (delta == -1) ... else if (delta == 1) ...`) VC6 keeps the register local to the chain; a shape whose
  `ecx = 1` dominates a later chain spreads it there (extra `mov ecx,1` at the join). PauseMenu 1254 -> 24.

## Iteration 67 (2026-12-08): locals packed into dead parameter slots

- VC6 reuses the stack slot of a parameter that is dead after its last use for fresh locals and uninitialised
  temps. A zero the original stores into a parameter's slot and reads back is usually a REAL local (`int enter = 0;
  ... if (key) enter = 1;`) placed there by the allocator, not a pun on the parameter. Modelling it as
  `float& y = *(float*)&reset` moved two other temps into the wrong slots and spread a constant register into a
  later chain. With the real locals, RaceMode::PauseMenu went exact with no fakematch, and the natural `if (delta == 1)
  ... else if (delta == -1)` chain matched (the earlier "1-first spreads ecx=1" finding was an artefact of the pun).
- Before writing a parameter pun, test the real-local form: declare the local where its first store is, give it a
  stack home by keeping it live across a call, and let VC6 pick the slot.

- Slot sharing of address-taken locals (SlotStore::LoadRelay, exact): VC6 treats a block-scoped local whose
  address is taken (an object with a member call, e.g. a cipher) as live to the END OF THE FUNCTION, unless another
  address-taken local is declared in a later block (even one that is optimised away); then it is live only to the end
  of its own block and later temps can take its slot. Where a block starts also decides which slots are free when
  it opens. Lever: move such objects (and the temps around them) into the blocks where they are used; test with
  small /FAs probe programs, which are cheaper than the real file.

## Iteration 68 (2026-12-08): what does not decide base/index order and slot weights

- SIB operand order (`[edx+edi]` vs `[edi+edx]`, MeshSet::Interp probes): the written address form does not matter
  (`e->b[idx].f`, `e->b + idx`, `&e->b[idx]`, `(float*)e->b + idx*3`, inline accessors all compile identically).
  `[T+b]` appears only when the base is a pointer VARIABLE used more than once (a single-use local is copy-propagated
  back). Hoisted `idx*12` products are placed at their term's last reference definition and take ebx, eax, ecx, edx
  in that order, so which register an index gets follows the order of those definitions.
- Slot packing weights (SnowFall::InitParticles probes): dummy copies and self-assignments are removed before packing
  and change nothing; only real memory references move the layout. The greedy model (rank by references, ties by
  first reference, most recently created free slot) reproduces our layout but not the original's for that function.
- Probe method (both): a stand-alone copy of the function compiled with /FAs in 0.4 s reproduces the diff; sweep
  shapes there and port only the winner to the real file.

## Iteration 69 (2026-12-08): globals counted in place, scope blocks for operand locals

- An "unexplained early store" to a global counter (`mov [DAT_x],edi` before a loop) is the memory home of a global
  that VC6 keeps in a register across the loop: write the plain `table[count_global++] = v;` with the global itself,
  not a local count plus a volatile store. RaceMode::DrawStageResults (0x48a070) went exact with no fakematch.
- When the original re-stores a pointer into a NEW frame slot before a second use (e.g. a matrix operand of a second
  transform), give each use its own `{ }` block with its own operand locals (Car::ApplySuspensionForces, 464 -> 188).

## Iteration 70 (2026-12-08): slot order by weight, int-compare operands

- Stack slot ORDER (RaceSession::Run probes): VC6 orders frame slots by weight = references / declared size, the
  heaviest nearest esp (short disp8 operands). That is why declaration order and scope don't move slots. A frame
  that is larger than ours with an unreferenced hole means some local in a shared group is bigger than ours (an
  array sized like the original's). Reference: analysis/wip/run_4921d0_steered.cpp (16 bytes, steered).
- Naming both operands of an int compare as locals (`int comp = ...; int limit = ...; if (comp < limit)`) can fix
  a whole-loop register rotation (Car::ApplySuspensionForces 188 -> 87, no steering).
- Induction variables: VC6 places compiler-made pointer IV inits after all user pointer inits, and picks the IV's
  base field from the set of fields read through it (not from how the expression is written); a user `float*`
  aimed at a field is not rebased.

## Iteration 71 (2026-12-08): register rotation across branches, IV base choice

- VC6 picks scratch registers in a rotation that follows code order, across branches: a named local in an EARLIER
  branch (`int value = mode->unk248; DAT_x = value;`) shifts which register a later load gets, with no other visible
  change. RaceSession::Run went exact this way (with the slot-weight frame recipe of iteration 70, tagged).
- Compiler IV base field: roughly the memory operand of the first operation that combines two loads from the same
  array element; fields also read as int or used in another basic block are skipped. A `?:` factor and an if/else of
  two products give different bases (Car::ApplySuspensionForces: if/else bases the spring IV at vel, 87 -> 51).
- Two swaps that share one temp make VC6 share its slot; a second temp for the second swap moved it to the
  original's slot (Tri3::Overlap 18 -> 14).

## Iteration 72 (2026-12-08): EH-state order of default-constructed objects, output pointers at the loop top

- A local object with an (empty) destructor that the original default-constructs and THEN assigns (`Color color;
  color.value = X;`) sets its EH state before the value store; `Color color(X)` stores first. RaceMode::DrawTotalResults
  (0x48a920) went exact with that plus the DrawStageResults place loop (`i < global` with a `Player* p` local), no steering.
- A per-iteration output pointer declared at the top of a loop body (`float* last = &c->lastLoad[i];`, written in
  both branches) changes the latch order of the compiler's IVs and fixed a commuted add (ApplySuspensionForces 51 -> 38).

## Iteration 73 (2026-12-08): helper IR decides x87 interleave, tail merges

- Where an inline helper puts an x87 multiply decides how the scheduler interleaves it with integer setup: moving
  the `* rate` INTO the anti-roll helper (`W6_Roll(a, b, rate)`) fixed Car::ApplySuspensionForces' preheader (38 -> 9).
- VC6 tail-merges identical arm tails (e.g. `SetVolume(); first = 0; break;` in several switch arms) into one block;
  the original's per-arm copies came back when the switch only sets values and the shared call follows it
  (`switch (r) { ...quit/result... } if (r != 0) SetVolume(0x7f); first = 0;`). RaceSession::FUN_00493650.

## Iteration 74 (2026-12-08): tail cross-jumps, first-component temps, loop counter sharing

- VC6 cross-jumps (merges) identical exit tails only for a common suffix of 3 or more stores; two stack stores never
  merge. Writing the full tail (`first = 1; DAT_x = k; state = 10; awards = 0; view = -1; break;`) in each exit lets
  one exit jump into the other's shared part (RaceSession::FUN_00493650 5716 -> 5700).
- A commuted x87 add (`fld dst; fadd [src]` where the original has `fld [src]; fadd dst`) flips when the FIRST
  component of the source is read into a temp (`float x = v.x; dst[0] = x + dst[0];`): last hunk of
  Car::ApplySuspensionForces (exact, tagged).
- Loops that the original runs on one shared counter (`unsigned k` reused by two loops) vs separate `int j`/`int m`
  change slot sharing and register style (StageGrid::Build 29 -> 12).
- tools/progress.py now counts calls of `#define NAME()` macros containing `__asm` as inline assembly: 36 exact
  functions (not 13) still use multi-instruction asm transform/cross macros and are "to convert".

## Iteration 75 (2026-12-08): asm cross macro is original asm, register-order fixes, review rejections

- The x87 cross-product block (CROSS / W7_CROSS, `fsubp st(5),st`) is hand-written inline asm in the original: all 57
  sites in the exe are this exact block with ecx=a, edx=b, eax=result reloaded from their slots right before it, and
  some sites store a register and reload it two instructions later (VC6 never does). No C++ form (six double
  products, members, helpers, arrays) reproduces it: VC6 always folds single-use temps back into per-component
  fld/fmul/fsubp/fstp. These sites are faithful copies; whether they stay "to convert" is a project-rule question.
- RaceSession::FUN_00493650: taking `float* limits = m_stage->unk24d8;` before rand() moved `this` out of ebx and
  fixed the register allocation of a whole block (insdiff 319 -> 78); init order phase/accum/timer before the
  m_unk34 store fixed the loop top. VC6 copies a jump target of <= 2 stores into each jumping block (no cross-jump).
- Bug fixed: the phase-1 exit is `(DAT_00501458 != 0) + 3` (the original compares against the zero register), not `!= 1`.
- Not merged: an invented header class with a catch (TH/MakeTH) that made std operator+ 0x408fd0 exact by becoming
  its predecessor in the object: code with no counterpart in the game. Find the real header inline instead.

## Iteration 76 (2026-12-08): tie-breaks by name, member length helpers, tail merge rules

- When two locals tie for stack-slot order, VC6 breaks the tie by the variable NAME (a hash order), not by
  declaration order: enginePos/exhaustPos and pos0/pos1 come out swapped, engine/exhaust match (Car::FUN_00467440, exact).
- A Vec3 member function (`struct SoundVelocity : Vec3 { LengthYZX() }`) reads z through disp32 BEFORE the `add
  eax,0x1cc` the way Length() does; a free helper on a reference folds the pointer back into the loads.
- Tail merging (probes): VC6 copies a jump target of <= 2 stores into the jumping block (also after a merge shrank
  it) and does no merging after that copy; it merges identical tails only when one block jumps to a label and the
  other physically falls through into it (then even 2 stores merge); two blocks that both jump never merge.
- `fld len; fdivr 1.0f` instead of `fld 1.0f; fdiv len` came only from `1.0f / (*p + 0)` with p = &len (tagged,
  SegmentInfo::Update exact).

## Iteration 77 (2026-12-08): indexed elements interleave stores with argument pushes

- In a call sequence like `src.SetRange(a, b)` preceded by byte stores to the same element, VC6 SINKS the stores
  below the argument pushes when the element address is constant (`&v->slot[0]`), a pointer local or a pointer
  parameter, but INTERLEAVES them (`push; store; push; mov ecx; store; call`) when the element is indexed by an int,
  even one that folds to a constant (an inline helper's `int k` parameter). Car::InitSounds went exact with
  InitSlot(v, k, ...)/InitCrash(v, k, ...) helpers, no steering.
- PtRot::Rot (0x4b5850) is hand-written inline asm in the original (like the CROSS macro); its 5-byte gap is the
  asm frame scaffolding.
- A three-flag clear on one bitfield word that the original does as three separate load/and/store sequences is
  merged by our build into one `and` (T_56b0b0::Play3D, all 20 missing bytes): the original's fields may be
  separate (non-bitfield or volatile) or written through different expressions.

## Iteration 78 (2026-12-08): the indexed-element lever generalises

- NOTES 77's int-indexed element lever made SoundSource::Reset exact (20 bytes that ~1900 earlier compiles could not
  move): two stores written through an int-indexed helper are scheduled after the other stores, like the original.
  It also took SkidMarks::AddSegment 28 -> 20 (SkVert(s, k, ...) helpers over the real `v[k]` array).
- Inline-helper stores with an int index also stop VC6 from CSE'ing a repeated same-type load between them (the
  CarObject ctor reloads setup[2] after each SetSpringC(spring, k, v) as the original does); a store through a
  reference parameter (`SetTouching(Wheel&)`) keeps a later `|=` on the same word as a read-modify-write.
- VC6 folds a hand-written `F != v->last` copy loop away where the original keeps the second _Ucopy loop: write it
  as the inline `_Ucopy` form (CarObject ctor +51 bytes, size gap 104 -> 43).
- Lead: the original keeps a list-iterator variable in memory across calls (reloads [ebp+0x20] in every arm); a
  call taking `&it` reproduces that, no natural form found yet.

## Iteration 79 (2026-12-08): where the indexed-element lever stops

- The int-indexed element lever (77/78) did nothing for ViewManager 0x458150, FUN_004ad1d0, ExhaustSmoke::Emit or
  MeshSet::Interp: it moves stores past argument pushes and other stores, not x87 pops, epilogue pops or
  address-operand order.
- VC6 copies a jump target of <= 2 stores into every unconditional jumper, whether the jump comes from threading or
  a goto (RaceSession 0x493650: the original's exits jump to a shared `first = 1; view = -1` block, ours copy it).
  A third store in the shared block (test only) gives the original's multi-player exit byte for byte, so the
  original's join holds something more than those two stores or is reached differently. Open.
- Read jump targets in the original before trusting a reconstructed condition: the CarObject ctor had the tyre and
  obj2018..obj1ff0 releases inside the `kind != 1 && (noLod || !DAT_0050145c)` test, but the original's false
  branch jumps straight to the tyre loop (behaviour fix, iteration 79).
- 1.00/1.01 source diffs explain doubled stores: 1.00 has Set3f(tint) then f134 = 0; 1.01 adds a colour block after
  it, so both stores are real (CarObject ctor, no alias needed).

## Iteration 80 (2026-12-08): branch layout via a flag; FloatToInt conversions

- VC6 lays an `if (a && b) else` pair out with the else block first whatever the source order; the original's
  layout (save block first, reject after it) came from a flag: `int ok = 1; if (kind > 0 && F() == 0) ok = 0;
  if (ok) {save} else {reject}` (SlotMenu::Frame 1950 -> 237 differing, a `volatile` removed). Try this when the
  original's block order is the reverse of every if/else form.
- A `C_Str* p = ...; p->Op(...)` local for a string member evaluates `this` first, like the original's
  hand-expanded std::string sites (SlotMenu::Frame erase/assign).
- Raw `__asm { fld x; fistp y }` blocks in exact functions convert to FloatToInt() byte-for-byte (0x487920,
  0x491e20 x2, 0x495080); the inline-asm count is 34 -> 31.
- A loop step written as `r1 = r + 1; ... r = r1;` closes TrackSelectMenu::Setup's size gap (4672 -> 4683) but is a
  duplicate variable (steering): not merged, recorded as a lead.

## Iteration 81 (2026-12-08): small register levers

- A compare against a register zero (`cmp eax,ebx` instead of `test eax,eax`) came from assigning the call result
  to a flag initialised to 0: `int ok = 0; if (kind > 0) ok = F(this); else ok = 1;` (SlotMenu::Frame 237 -> 223).
- `const std::string& src = member; C_STR(dst)->Assign(src, 0, npos)` fixed an edx/ecx swap in a hand-expanded
  string assign.
- Declaring a member-array pointer local (`float* matrix = V->matrix;`) before the first store frees that
  parameter's slot for later locals (ViewManager 0x456b10 2473 -> 2042 differing); reading a source field before
  the stores that follow it in the original (zoneFov before the camPos copies) is also safe when they are
  different objects.
- Open leads (no natural form found): the original keeps a pointer local in memory across calls where ours keeps it
  in a register (ConvertImageFormat `src`, CarObject ctor's material iterator, StageScene::LoadEffect `kind`): only
  `volatile` or an alias reproduces it, which is steering.

## Iteration 82 (2026-12-08): pointer locals that the original never had

- Car::PhysicsStep 1505 -> 276 differing at its size: the volatile `rotp` and the `posp` local were the first
  divergence. The original keeps b->rot and b->position as compiler CSE temps (spilled), so removing hand-made
  pointer locals gave the original frame and EH states. Check other functions for pointer locals the source never
  needed (the same held for Screen1378::Slot3: dropping `self = this` and `race = net` removed spill slots).
- PhysicsStep sits exactly at VC6's inline budget: one more inline site turns a later force/torque add into a call.
  When an inline helper unexpectedly stays out of line, count the function's inline expansions.
- Dropping a reference-bound temporary (`const Vec3& f = ...`) renumbers the file's `_$E` static-initialiser symbols.
- A plane offset as a named `PlaneD(point, normal)` helper and Sub() results fed straight to X87Cross gave
  ColModel 0x41a890 the original's size (327 -> 239).
- Rejected as steering (recorded): a one-use `Snd()` accessor for DAT_0056b0b0 (LoadSoundFiles size gap closed)
  and a redundant `tr = tris + i` re-assignment (ColModel 0x419f30 size gap closed). Both are leads: the original
  reloads the global/member at those points.

## Iteration 83 (2026-12-08): steering cleanup in non-exact functions

Every `volatile`, `self = this` alias and `Bal()` ballast call in NONMATCHING functions was removed (LOOP.md: steering
only with `// fakematch:` in an exact function). Each function's history line records what the steering bought.
- Removal helped: Car::PhysicsStep 276 -> 56 differing (no steering; `Vec3 wp` declared just before its Xform block
  stops the parameter stores being hoisted; W5_PassFloat removed frees an inline site), Car::UpdateWheelContact
  669 -> 565 (walking `volatile nz` pointer replaced by indexed hitNormal[i]/hitDepth[i]/hitPoint[i]),
  Car::ProcessContacts 3035 -> 2810, Stage::Stage 5252 -> 5245.
- Removal cost (leads): ParallelShadow::RasteriseObject 38 -> 758 (the volatile kept `h` in memory: original
  `fst [h]` where ours keeps st(0)); WindowRain 185 -> 338; AIDriver 0x49d970 +146 (VC6 folds `dir.y * dir.y` after
  `dir.y = 0`; the original keeps all three products, so in the original y was not a known zero there);
  RaceMode 0x48b080 750 -> 828; RainEffect::Update 2376 -> 2749; U40A850Prop::Fn 1472 -> 1668; LoadEffect 890 -> 1278.
- Bal() ballast removed from six functions: ReplayHeader::Load 27 -> 830, Car::LoadTextures 35 -> 1459,
  StageConfigLoader::LoadConfig 496 -> 4247, ConvertImageFormat 1313 -> 1750, 0x4ab910 1221 -> 1304,
  0x4abf30 559 -> 829. Each ballast call stood in for one inline expansion the original spends and we lack;
  the next pass should find the real inline sites (hand-expanded STL, inline accessors/ctors, NOTES 'VC6 inline
  budget' and 'Inline budget for vector push_back').
- ReadBatch: an agent's test-before-store order scored better but the original stores the three indices before the
  bounds test; behaviour order wins.

## Iteration 84 (2026-12-08): the ballast had real counterparts

The Bal() ballast removed in iteration 83 stood for real inline expansions; three functions got all of it back with
natural code:
- ReplayHeader::Load 830 -> 27 (as with 10 ballast calls): typed inline helpers the original plausibly had —
  `ReplayFile::ReadInt(int&)`, `ReadArray(int*&, n)` (alloc + read, x3, the biggest lever), `CloseReplay(f)`
  (close + delete, both exits), `ReplayCar::Body()`, `CarBody::Track()/Log()`. Each inline accessor costs one
  budget unit even when it emits no code.
- StageConfigLoader::LoadConfig 4247 -> 489 (ballast version 496): LensFlareSettings assigned SetSnd-style (out-of-line
  _Grow) instead of a fully expanded operator=, and the stage-name copy as a `NameStr` twin (J_Path pattern: inline
  allocator copy + member zeroing, declared-only Assign mapped to assign with /alternatename).
- Car::LoadTextures 1459 -> 35 (ballast version 35): the overlay-meter blocks write blend.src/state.unk98 through the
  BlendOf/StateOf accessors they already use for the sibling fields (two expansions after the Mph assign).
- Probing method: put N Bal() calls at a position as a temporary measuring stick to find WHERE and HOW MANY
  expansions are missing, then replace them with real inline sites (never merge the probes).
- 0x4abf30: the original spends roughly 14 expansions BEFORE its first throw (Bal probes at the start: 14-22 give
  2034/110); `File file(name, 0xa1)` / `Error()` are plain calls in our source — an inline File class (ctor/Error
  inline) is the likely real site. Open.
- Car::PhysicsStep 56 -> 51 (named `weight` for the gravity vector, saved[] in order); single-use float copies of
  rate/dt reach 32 but are temp-copy steering, not merged.

## Iteration 85 (2026-12-08): probe results and frame layout

- ConvertImageFormat back to 2317/1313 (its ballast-era numbers) with real inline helpers after the last throw:
  RowBytes, SetFormat (per branch), SetGrey, Green, NewPalette. Counting seen there: void statement helpers count
  one expansion each; value helpers counted here but not in 0x4ab910/0x4abf30; identity helpers and helpers nested
  in helpers add nothing.
- Probes can rule the inline budget OUT: Screen1378::Slot3 and Car 0x453940 did not move with 1-32 probes, so their
  gaps are register allocation / frame layout, not missing expansions.
- Frame layout from scopes: Car 0x453940 had a 12-byte frame shortfall because one block (`w`, `tmp`) sat in its
  own `{ }` sharing slots with a sibling; the original's locals belong to the enclosing `if` block. Removing the
  extra braces gave the original frame (0x110 -> 0x11c) and, with two store reorders, the original size.
- StageScene::LoadEffect: the original lays out the 4/5/6 arms first and the waterfall (kind 2/3) last:
  `if (kind != 2 && kind != 3) { 4/5/6 } else { waterfall }`; VC6 still threads `kind` through the cascade where the
  original reloads it at a join.
- Open question for review: the 2026-12-06 ruling rejected a file-static `outOfMemory` pointer in 0x4abf30, but
  exact VidImage::Create uses the same static for 0x50216c and both come from one original source file.

## Iteration 86 (2026-12-08): rung 7, types and layout

- ExhaustSmoke::Emit EXACT: `2.0f * r3` (VC6 emits `fadd st,st`) instead of `r3 + r3`; the remaining `pop edi`
  slot came from that one expression upstream of every hunk earlier rungs worked on. Lesson: when the last diff is a
  scheduling slot, re-read EVERY float expression in the function for its original arithmetic form (2*x vs x+x,
  x*0.5 vs x/2), not only the ones next to the hunk.
- ViewManager 0x458150 9 -> 2: three adjacent float globals (0x508c98/9c/a0) are one struct global
  (`struct CameraOffset { float x, y, z; }`, POD because Vec3's dtor would add an atexit), read through
  `const CameraOffset& o`. Adjacent DAT_ globals always used together are worth trying as one struct.
- No gain: MeshSet::Interp (3), Stage::NearestCheckpoint (8; count/pointer layout confirmed plain), 0x4b3470 (16;
  `double ratio` reaches 12 but needs a steering constant), Tri3::Overlap (14; Tri3 still an opaque 0x34-byte struct).

## Iteration 87 (2026-12-08): rung 7 continued, no gain

- Six near misses (0x4ad1d0 21, ServiceMenu::Init 25, SkidMarks::AddSegment 20, StageGrid::Build 12,
  T_56b0b0::Play 34, RaceMode 0x48b080) took no type, layout or arithmetic-form lever; each history line lists the
  forms tried. Remaining hunks are register choice (induction start in eax vs esi; count/min in ebx/ebp) and single
  load/store slots.
- RaceMode 0x48b080: a `Player** pp` cursor do-while (inside the existing count > 0 guard), inline header x
  expressions and no `z` holder give 1427/829 (size gap 17 -> 5); a single-use `int bonus` copy reaches 757 but is
  steering in a non-exact function and was not merged.
- Triage table regenerated (98 NONMATCHING); the old one still listed functions that went exact weeks ago.

## Iteration 88 (2026-12-08): rung 8 flag sweep + rung 9 second witnesses

- Flag sweep (tools/flag_sweep.py, all 98 NONMATCHING, 10 flag sets): no flag set helps a file as a whole. The
  matrix functions in unk_4b5140.cpp look better under /Op and /Oy- only through size; whole-file /Op breaks 5 of its 6
  exact functions. One real lead: SceneSetup::FUN_004137c0 (alone in its file) under /Op or
  `#pragma optimize("p", on)` builds at the original size 2914 (ours 2892) with 1267 differing instead of 1822. Not
  merged yet: /Op forces every float assignment through memory, and float-typed locals/members in the original source
  could look the same. Next: check the original for /Op's store-reload signature across the whole function.
- tools/v100.py mis-maps partial functions: 0x414dc0 (1.00 size cut at 288 bytes), 0x44a420 (maps only the tail,
  ratio 0.52; real 1.00 start 0x446980), 0x4746b0 (real start 0x46eae0). Its "changed" class is unreliable when the
  ratio is low; find the real 1.00 start before reading a diff.
- 1.00 witnesses found nothing new to copy: NearestCheckpoint, DrawRepair, LoadTextures, CarLight::Render and
  SkidMarks::AddSegment have the differing hunks byte-identical in 1.00 (no source edit there). SkidMarks: our source
  reproduces 1.00 with `inline` on SkidMarks::Expire (1.00 inlines it, 1.01 calls it), which confirms the rest of its
  shape.
- ViewManager 0x458150: store order `lookAt[0], position[0..2], lookAt[1], lookAt[2]` gives 0 differing bytes, but
  the y/z offset adds have their fld/fadd operands swapped (4 wrong relocation targets: 6 before), so it stays
  NONMATCHING. A byte diff of 0 with swapped commutative operands is not a match (reloccheck rule).

## Iteration 89 (2026-12-08): /Op ruled out, v100.py fixed, a duplicate-local match

- Player::FUN_00491130 EXACT: a fakematch copy `int isLocal = local;` declared before the a/b/mode declarations
  changes VC6's register ranking (mode=esi, setup=ebp, a=ebx); with it one of 120 zeroing orders is exact. Earlier
  rungs had swept every order WITHOUT the copy (best 27) and measured "setup ALWAYS gets esi": the ranking itself was
  the lever, and a duplicate of a branch condition is a cheap way to move it.
- SceneSetup 0x4137c0 is NOT /Op: the original has no store-reload pairs (10 fstp / 9 fld, same as our normal
  build); /Op makes 4 / 3 and doubles the normalized insdiff (62 -> 129 lines). The 1822 -> 1267 byte "gain" came
  only from /Op landing on the original size and aligning offsets. Lesson: when a change moves the size, judge it by
  `insdiff --norm`, not by differing bytes.
- tools/v100.py now snaps 1.00 counterparts to real function starts (ret + padding, or a call target after a bare
  ret); `--selftest` checks the three known cases. Classes: same 1059 -> 1060, numbers 206 -> 235, changed
  491 -> 449, none 328 -> 341.
- ViewManager 0x458150: operand order follows HOW the offset global is reached, not how the add is written: a
  ref/pointer used twice or more loads the offset first in every add; a single use or direct `DAT.y` loads lookAt
  first. `const float offsetX = DAT.x;` + direct .y/.z gets all six operands right but 9 scheduling bytes (kept the
  0-byte / 4-wrong-target source). reorder.py cannot help here: it will not move stores through the `p` reference
  past reads through `pos`.
- SkidMarks::AddSegment: reorder.py exhausted its behaviour-preserving orders without beating the source.

## Iteration 90 (2026-12-08): register-ranking levers

- Copies and splits (rank.txt) did not repeat iteration 89's win on six register-choice near misses. VC6 copy-propagates
  a plain copy of a parameter or index away (ServiceMenu::Init, MeshSet::Interp: identical bytes); a copy only moves
  the ranking when it lives across a branch or call that the original's value also spans (Player's `isLocal`).
- T_56b0b0::Play 34 -> 16 with plain code: `Sample* sample = source->sample;` named once at the top (replacing four
  `source->sample` reads) together with the start call written `AIL_start_sample(m_voices[index].handle)`. Either alone
  is worse (343/240 for the hoist). A multi-use named local for a repeated member read is ordinary code, not steering;
  the steering bans cover single-use copies, duplicates, aliases and holders.
- RaceMode 0x48b080: `int z = 0` declared after the award block and used for the row counter and flags, plus the
  bonus copy, puts count/min in the original's ebx/ebp (743); the flags pushes still fold to `push 0`. Not merged.

## Iteration 91 (2026-12-08): size gaps; a structural fix for GameG7::StartRace

- GameG7::StartRace insdiff --norm 654 -> 88 lines (frame 0x8bc and the callee-saved register map now the
  original's): case 0 sets `state` first and then `limit` from `r != 0` in its own if/else (VC6 stops threading the
  two limit=5 jumps); case 3 reads the selection through screen accessors `SelectedClass()`/`SelectedValue()` (one
  more use of the `&screen59e4` temp flips the whole register map: without them 689 lines); the rally loop's
  savedStages/savedFirst (locals) are stored after the player loops. One-use Player setters that serialise the
  new-player stores (80 lines) were not merged. Lead: taking carClass/carValue's address serialises the same stores,
  so the original may pass those arrays somewhere by address.
- Probes ruled out the inline budget for Sky::Update (calls match; the 4 bytes come from the this/camera register swap
  in the loop prologue).
- No gain: SlotMenu::Frame (one AppendChar hunk), MenuScreen2A8 0x42a210 (byte mask, ~170 forms tried incl. bitfields),
  0x4a7d30 (FPU control word; only an asm block matched: likely hand-written in the original), T_56b0b0::Update
  (the helpful named local is single-use).

## Iteration 92 (2026-12-08): structural method — two exact, one behaviour bug fixed

- CarObject::~CarObject EXACT: `if (p) delete p;` on the two glow deletes of the first light loop. VC6 copies a
  base address (`lea eax,[esi+off]; mov ebp,eax`) when one array is accessed more often in a loop than another; the
  redundant null checks (period style, no behaviour change) tip the count. Found by deleting single accesses until the
  copy appeared or vanished — a cheap way to find what a register copy depends on.
- GameG7::StartRace EXACT (insdiff 88 -> 0): a car local before service.Run and the SaveRelay test split into two ifs
  fixed the stage-loop scratch registers; two fakematch pieces remain (case-4 `picked` local, G7_Player setters).
- GameG8::FUN_00433bc0: BEHAVIOUR FIX. The original calls FUN_00432b30 only after a victory or on the two quit paths
  (both jump to 0x4342a7); a normal exit without a victory skips it (jne 0x4342b2). Our `quit:` label ran it on every
  exit. Fixed (insdiff 374 -> 395: correct behaviour first). Lesson: read the original's exits and labels, not only
  its instruction diff; a merged label can hide a behaviour difference that still compiles to similar bytes.
- Sphere-pointer stores: in both Stage 0x417540 and ViewManager 0x456b10 the original writes the trace's sphere
  pointer through the OWNER (`V->trace.sphere`, this+0x13e4), not the trace local the neighbouring stores use. Two
  independent finds: probably an inline setter on the owner in the original. Worth checking in other trace users.
- Stage 0x417540 insdiff 462 -> 410 (phase wrap `x = x - (float)floor(x)` after `x += ...`, the loop step in the for
  header, local30 initialised at its declaration). ViewManager 0x456b10 324 -> 311 (G2_Normalize via a `len` local).
- No gain: RasteriseObject (35 lines; original places a later-declared local below an earlier one), MeshSetLoader::Load
  (needs a `self` alias).

## Iteration 93 (2026-12-08): rung 2 size gaps — one exact

- AIDriver::FUN_0049d720 EXACT: dir/nearest typed ScenePoint (the original calls ScenePoint::operator- at 0x414330;
  our PV/Vec3 subtraction gave a different copy-out and the 6-byte gap). The ScenePoint/Vec3 casts bridge two vector
  classes this decomp keeps apart; the original probably had one (operator- out of line, Length() inline). A merge of
  those classes is a readability task for later. Lesson: when calls.py names a different callee, adopt the original's
  callee type first — it can fix the code shape and the relocation target together.
- CarBody::Integrate 517 -> 523 (size exact, insdiff 98 -> 22): member reads into a local `IV t = { f.x, f.y, f.z }`
  instead of `*(IV*)&force` (the cast kept the member addresses in esi/edi), and the zero stores through the file's Z3
  helper. A by-value Scaled() helper is much worse (561 bytes); the explicit per-block form with its own `k` is the
  original's shape.
- Behaviour audit (call-target multisets of all NONMATCHING functions vs the original): no behaviour difference beyond
  the GameG8 cleanup call fixed in iteration 92; the rest are inline-vs-call splits and naming.
- No gain: sound ctor 0x4983a0 (needs ~10 more real inline expansions so the deque iterator ctor at 0x49b540 is called,
  not inlined; store-only helpers spend no budget), FUN_004ac920 (edi reload placement at the y-loop back edge),
  PtRot::Rot (original hand-written asm, parked).
- TriClosest4b 0x4b3800 insdiff 43 -> 19 (size 1469 -> 1442 of 1473: the gap now sits in leaves VC6 tail-merges
  differently). Spelling decides tail merging: two leaves merge only when their expressions are written identically
  (`e = d + d + dist + a` with and without parentheses differ), and an inverted `if (e < 0) {..} else {..}` group keeps
  its own copy of a leaf that the `if (e >= 0)` spelling shares. In VC6 codegen `e < 0` and `!(e >= 0)` take the same
  path for NaN (both test C0), so the inversion is behaviour-neutral.

## Iteration 94 (2026-12-08): the ScenePoint lever across six functions

- FUN_004b3dd0 EXACT: Vec3 params viewed as ScenePoint (the original's out-of-line operators 0x414330/0x40b0c0/0x419f00),
  t summed y,x,z as a += chain, `t = t / lengthSq` as its own statement, direction read into z,y,x locals for lengthSq.
  The old "lengthSq goes z*z first for every spelling" finding was a symptom of the Vec3 form.
- AIDriver 0x49d970 insdiff 542 -> 339: the loop advances `index` itself (the original reuses its slot) instead of a
  copy `k`; the ScenePoint retype alone was neutral. Retype also kept (byte-identical, original call targets) in
  AIDriver 0x49ffa0 and RainEffect::Update; Car::UpdateWheelContact 151 -> 147 with a branch-order swap.
- The retype fixes call targets but not shapes on its own: of six functions it made one exact. It is the first step
  whenever calls.py shows Vec3/PV operators against 0x414330/0x40b0c0/0x419f00; the structure work comes after.
- Rejected at merge: RainEffect `float thr = threshold` (size-exact 3324 but insdiff 653 -> 680: frame-temp
  coincidence), UpdateWheelContact's extra W6_Rd() read (steering accessor for a partial gain).
- ShadowUpdater::Update: the centre-transform __asm is the same hand-written x87 Xform the original has elsewhere
  (fxch/faddp st(5) schedule), not a decomp artefact; it belongs to the original-asm question, not the conversion list.

## Iteration 95 (2026-12-09): rung 2 size gaps — three size-exact, no exact

- Redundant parentheses change VC6's output. In PrintWide, `y - ((a - b) * 0.5)` keeps each arm's own `fmul 0.5`
  (no cross-jump into the shared tail), and `(w * scaleX) * sx` gives the original's fmul order where the unparenthesised
  `w * scaleX * sx` (same meaning) does not. VC6 keeps parentheses in its expression tree long enough to affect
  tail merging and operand order. Try them before reordering statements. PrintWide: 776 -> 782 (size-exact), 9 bytes
  left (frame slots of pen/baseY).
- Car::FUN_004581f0 915 -> 923 (size-exact), insdiff 112 -> 32: radius computed as double and stored after the
  per-component centre copy; sphere pointer stored through the owner (`v->query.sphere`, the third
  function after Stage 0x417540 and ViewManager 0x456b10: the owner, not the trace local, stores the sphere pointer); declarations of mn/trans/point/result and the sphere moved to where
  the original's EH/vector loads place them.
- TraceNodeSweep insdiff 153 -> 147: the final test written in the original's load order (`DAT_00581e20 >= one`), the
  den/t tests as nested ifs, and the first dot computed only when the triangle is not two-sided (as the original).
- Rejected at merge: CarEmitterC::Render's `k = 0.03f / (hasLens ? (scale = LensView(..)) : (cam = *view, scale = 1))`
  (size-exact, insdiff 150 -> 74, but steering for a partial gain; plain if/else with the same helper stays at 150;
  lead: the original keeps the lens scale on the x87 stack across the join). In 0x4581f0 an unsequenced
  `(h.z *= 0.5f) * h.z` and a duplicated Extend2 helper: the plain statement form was better.
- No gain: SpecialsMask (mask in memory vs register: only volatile reproduces it), SkySampleBilinear (pitch CSE).

## Iteration 96 (2026-12-09): rung 1 near misses — two exact

- CarBody::Integrate EXACT: `ScenePoint t(force)` (the inline copy constructor) instead of `IV t = { f.x, f.y, f.z }`.
  The copy ctor's dead x copy folds away, so x*k stays in st0 and y,z go through stack temps like the original. Also
  removes the `*(IV*)&linMom` casts (linMom/angMom are ScenePoint). The ScenePoint lever again: the original's vector
  class, used for locals too, not only for operator calls.
- ColModel::ColModel 0x41a890 EXACT: after SetTriple, access the triangle as `tris[i]` instead of through the `t` alias
  so `t` dies and its register is reused; `float* n` declared after the vertex references; `p1` before `p0`; `e2`
  declared before them; the e2/e1/X87Cross block in its own `{}` (moves the EH state store). A pointer alias that
  stays live longer than the original's keeps a register busy: end an alias's life where the original does.
- T_56b0b4::Poll 180 -> 18 (frame slots only): a `continue` instead of `break` in one switch case (the switch is the
  last statement of a do-while, so both reach the loop test) moves VC6's tail-merge anchor.
- Car::FUN_004581f0 106 -> 83: `q->mode = 0x11` before EraseAll() (independent members).
- Frame slots of x87 register variables (PrintWide, Opus, ~95 compiles): compile with /FAs to read VC6's own slot
  names per local (ws scratch `fas.sh`; tools/slotmap.py is the repo tool). VC6 assigns home slots to memory locals
  before x87 register variables, so a memory local takes a dead parameter slot the original gives the register
  variable; every source form that flips it also changes the code. Open.
- No gain: ParallelShadow::Prepare (x-term load order in four sums, push/pop placement).
- Process: try_variants.py WIPES its RT_TRY_DIR; one agent pointed it at the workspace root and lost the workspace
  (LOOP.md wording fixed: a new empty subfolder).

## Iteration 97 (2026-12-09): rung 1 structure — a behaviour bug and an insdiff fix

- tools/insdiff.py used difflib.unified_diff, whose SequenceMatcher has autojunk on: in long listings it treats
  frequent instruction lines as junk and misaligns near-identical blocks (Car 0x453940's two part blocks read 402
  lines where the real count is 78). Now SequenceMatcher(autojunk=False), like calls.py and twins.py. Counts from
  before 2026-12-09 01:00 are not comparable with later ones on long functions.
- ColBody::Collide BEHAVIOUR FIX: both list appends did `tail = t; if (head) tail->next = t;` (t->next = t, the list
  never linked past its head). The original links `if (!head) head = t; else tail->next = t; tail = t;` (its +0x14
  stores never write a register into its own node). insdiff 1202 -> 789 (size 3423 -> 3383) with the structural
  method: literal `return 0` exits, sph/pl declared after the head test (EH state 5), x87 locals before nested ifs in
  the box test, member-wise hit records, `int touch = dd <= rr`, and the old `Vec3 dead` steering local removed.
- Car::FUN_00453940 insdiff 144 -> 78 (5032 of 5036): the dir2 row stored element by element instead of through an
  `*(H_V3*)&m[8]` cast copy (the cast made VC6 recompute the address), `A.x -= t` after the A/B copies, redundant
  parentheses for fmul operand order, `w` built in place so wb lives in w.z's slot (fixes the loc/w slot swap open
  since iteration 85). The size-exact variant without the w change has 752 differing bytes / 82 lines.
- SweepQuery::Cast: ScenePoint retype + SweepSphereEdge declaration: call targets now the original's, bytes unchanged.
- Rejected at merge: GameG8 RunService (one-use helper: 393 -> 180 lines, but steering for a partial gain; StartRace
  runs a different service sequence). Lead: one more `this` use at rally-loop depth gives the original's register map.

## Iteration 98 (2026-12-09): rung 2 size gaps

- Car::ProcessContacts insdiff 426 -> 203 (2810 -> 1743 differing): dropping the `recs` pointer local for `v->rec[i]`
  and declaring the transform pointers mat, trans, centreP, in, out (all 60 orders tried; declaration order alone
  took 207 -> 199). Calls 0x4a6800/0x4b9830/0x45a7a0 are our At/Dent/ApplyWheel under other names.
- AIDriver 0x49f1f0 size-exact (534 -> 522, 305 -> 163): the original never stores a.x; ax stays a float local and
  is copied into the length temp. Typing `offset` ScenePoint adds an EH frame the original lacks: the S414Vec3 call
  is already the original's 0x414330 by address.
- U40A850Prop::Fn: ScenePoint operator* retype only (byte-identical). The do-while Size fix and the ternary corner
  updates reach the original size but read worse by line count (287 / 246 vs 202): not merged.
- No gain: WindowRain ctor (zero kept in ebp longer in the original: 3-byte vs 7-byte stores), FUN_004a2270 (two
  identical `return 0` blocks the original keeps apart; parentheses, spellings and helpers all cross-jump),
  StageSoundLoader (this/zero register swap; the Snd() getter closes the size but is steering).

## Iteration 99 (2026-12-09): rung 2 size gaps, three behaviour bugs in Stage::Stage

- Stage::Stage BEHAVIOUR FIXES, each checked in the original: the sky/sun loop walks mf2.v48 (mf2 at [ebp-0x264],
  the loop reads [ebp-0x218] = +0x4c, the v48 begin; we walked v28), the parts loop calls AddStart when
  `_strnicmp(name, "start", 5) == 0` (test eax,eax; jne skip; we had it inverted), and the mesh material slots are
  loaded twice (`mov ecx,[ecx+edx*4]; mov ecx,[ecx]`) before the three 0.25f stores (we wrote into the slot array).
  insdiff 1249 -> 750 (8649 -> 8628 bytes of 8656): a Progress(label, done, total, phase) helper used at every
  progress update (argument order computes size before ++i), StModelFile padded to 0x80, block-local `p`, unsigned
  sky-loop counter, typed material vector, Normalize helper for the light frame.
- TrackSelectMenu::Setup insdiff 72 -> 0 at the original size (2932 -> 48 differing, slot numbers only): the time
  digits as named locals `int d = t / 10 % 10; int cs = t & 1;` put t in ebp and the string in ebx as in the
  original; the old `info == rally` register steer reverted to `r == 0`. Left: the original stores the masked t into
  t's own home slot (`and ebp,1; mov [esp+0x20],ebp`): t is a memory local modified in place, needs more real uses.
- CarRain ctor insdiff 108 -> 68 (size 1065 -> 1073 of 1048): per-vertex store groups with one trailing increment
  statement. RaceMode 0x48b080: a one-use SetPoints setter gives 274 -> 96 at size, rejected as steering (lead).
- No gain: File::OpenArchiveEntry (ebx pushed at entry in the original; the matched sibling 0x4a5920 sinks it like
  ours), T_56b0b0::ReleaseSample (sample in ebp through the first loop in the original).

## Iteration 100 (2026-12-09): two exact (slot packing, push_back argument type)

- TrackSelectMenu::Setup EXACT: the last 48 bytes were slot numbers. Which variables SHARE a slot decides the frame:
  separate `type2`/`amount2` locals for the second surface swapped two packed slot groups (shifting k and full by 4);
  one `type`/`amount` pair reused for both surfaces matches. Found by listing, per slot, the instruction numbers that
  touch it on each side: now `tools/slotmap.py SRC ADDR --lines`.
- MeshTriangleCache ctor EXACT (555 -> 573): push_back of a `void*` local (vector<void*>::insert takes the argument's
  address, so the original has a void* slot), the record pointer recomputed from it per triangle, a for loop, and
  `(z + y) + x` grouping on the plane offset.
- Play3D 60 -> 16 lines: the sample file call before the `voice->sample` store. The 20-byte gap is three flag clears the
  original does as separate read-modify-writes (VC6 merges ours; only volatile splits them).
- ConvertImageFormat gap 15 -> 7: the format stored before `n = h * w` in the fmt 5/6 branches. Left: src/zero ebx/ebp swap
  (an extra zero store flips it: steering).
- Car::FUN_0045cc30 141 -> 137: ScenePoint retype, field-wise qp, rh order. Rejected: one-use Top() accessor (+8 bytes).
- No gain: AIDriver 0x49f1f0 (the original squares speed1's y/z from the stored copies, not shared with q1).

## Iteration 101 (2026-12-09): slot-packing pass, no exacts

- VC6 slot rule, confirmed on PrintWide with /FAs probes: memory locals get slots first, in order of weighted reference
  count (highest first), each taking a free dead parameter slot (the parameter's own order of preference), then a new
  slot; x87 register variables get their home last and only share. Poll: slot groups are ordered by the group's total
  count (a split `stale2` flips the two groups but adds a slot). SnowFall: the ranks decide which locals pair up;
  merging variables fixes one pair and moves another.
- tools/slotmap.py anchors on esp slots only: CarLight::Render, SnowFall and StageGrid::Build are ebp frames (read the
  `_name$ = -N` lines of the /FAs listing in build/slotmap/ instead).
- No gain: PrintWide (needs bearing > left > baseY by weight; baseY wins by two references outside the loop),
  SnowFall::InitParticles, T_56b0b4::Poll, CarLight::Render (one fadd operand-order hunk), StageGrid::Build (a
  register-only loop-2 counter fixes two hunks but loses loop 4's esi base), T_56b0b0::Play (Play3D's call-before-store
  order is wrong here: Play's original stores the sample first).

## Iteration 102 (2026-12-09): rung 2 size gaps

- StageConfigLoader::LoadConfig at the original size, 465 -> 36 differing, insdiff 159 -> 12: index the split-time
  arrays (`(&FLD(int, 0x24e4))[i]`, `(&FLD(int, 0x250c))[i]`) instead of a walking `p` pointer (the compiler's own
  pointer then reuses `this`'s register, edi holds the zero, i spills to [ebp+8] as in the original), one
  `ConfigVector3 v` per branch before its loop (EH state set once), `char buf[8]` (the original frame: buf ends below
  the rounding temp at ebp-0x28). Left: SunColor load scheduling; the FTC default operand order reacts to the number
  of one-use `q` temps in the function (steering).
- StageScene::LoadEffect 472 -> 305: the waterfall arm first (`if (kind == 2 || kind == 3) {...} else {...}`) gives the
  original's layout and EH numbering. Rejected: plain ifs for the exclusive name tests (95 lines; the original skips
  the later compares after a match) and a field-pointer pun in MatName.
- ParallelShadow::ProjectMeshes 279 -> 234 (typed ternary count, `for (i = 0; ...)`, WORD i0 + idx[k] re-reads; the
  raw-view cast reaching the size stays rejected). CityLight::Render 79 -> 66 (CarLight's near-clamp idiom, sum
  grouping, struct copy of R; single-use zz/yy copies and an rx duplicate rejected). Screen1378::Slot3 1446 -> 1394
  (text renderer in the BeginScene block, lobby counter declared first).
- No gain: RaceSession 0x493650 (three one-use temps give 123 -> 47 lines: lead only).

## Iteration 103 (2026-12-09): LoadConfig exact

- StageConfigLoader::LoadConfig EXACT (36 -> 0). SunColor: the original issues the static x load after the first
  dynamic store. Found by scanning the original for the same "store one member, then load another" shape in matched
  code: LoadCarIni (0x462350) copies with a float Copy3 helper and scales through a pointer local. The same here
  (Copy3 for both colours, `float* w = &static; w[0..2] *= k`) reproduces it. The FTC default needs the split
  `q = v; q = q * G; q = q * 1000` like its sibling cases. The match is sensitive to the function's local count.
  Lever: when a scheduling hunk resists, search matched functions for the same shape and copy their source form.
- StageScreen::Layout 261 -> 115 (4156 -> 4116 of 4128): the named loop constants K15/K48 (literals were hoisted out of
  the loop), the single exit `int ret = 1; ... return ret;`, cached `text` in two blocks.
- QueueSpeech 114 -> 79 (plain `for (; !q.empty(); q.pop_front()) {}`). A one-use pop_front helper reaches the size
  (887, 6 lines) by shifting VC6's inline budget: lead if the last two hunks fall.
- NetRace::ServiceNetwork 151 -> 124 (messages[i] indexing). Not merged: NameKey puns, one-use int temps for BYTE
  fields, a do { } while (0) around the chat block (1902/30 lines; moves the cached zero's live range).
- SceneSetup 66 -> 64 (char num[20], FlareString ctor). Lead: file-local copy types with an inline copy ctor give
  2914 = size / 38 lines, but the shared ConfigVector2/3 cannot get one (two exact functions break).
- No gain: FUN_004ab910 (the original's zero register needs one more zero store in its first throw).

## Iteration 104 (2026-12-09): vector<StageProp>::insert exact

- std::vector<StageProp>::insert EXACT (247 -> 0): the 52-byte gap was VC6 not inlining ScenePoint::operator= inside
  the inlined StageProp::operator=. StageProp's points are now PropPoint (ScenePoint + __forceinline operator=;
  fakematch-tagged, only unk_416f30.cpp sees it).
- RespBody::Respond 492 -> 366: ScenePoint friction vector, `tg = tl * invDt` kept apart from tl, dir read as one Vec3
  copy, sign arms in the original's order, cap compares written mem-vs-reg (`fp.x > cap`).
- ColModel::ColModel 380 -> 279: per-loop `{ int i; ... }` scopes put this/srcT in the original's slots; after
  SetTriple the triangle is re-read as `((ColTriRaw*)tris)[i]` (the 0x41a890 alias-lifetime lever).
- Config::ParseString 57 -> 28: loop indexes the global buffer with `pos` (separate test and char loads). Left: the
  second throw's filename temp is an out-of-line assign(s, n) in the original.
- StageGrid::FillCells 518 -> 504: loop 2 distance split into dx/dy like the other four loops. Root cause is register
  choice (original: cell in ebx, gx in memory).
- AIDriver 0x49c130 not merged (318 -> 651 lines despite a closer masked shape). Shared blocker with 0x49d970/0x49e3d0:
  VC6 folds `n.y * k` once it sees `n.y = 0`; the original keeps the multiply.

## Iteration 105 (2026-12-09): the zero-fold lever

- **Zero-component fold (AIDriver 0x49c130/0x49d970/0x49e3d0).** The original keeps products like `n.y * forward.y`
  after `n.y = 0`; ours folded them away. Cause: the original scales the whole vector after zeroing one component
  (`v.y = 0; ... v.x *= k; v.y *= k; v.z *= k;`). VC6 propagates a stored constant into later reads, but `v.y * k`
  only becomes 0 in a later fold, so the store is still `mov [v.y],0` yet later reads are no longer replaced. The
  fakematch `ScaleVec` in unk_49fee0.cpp (0x4a0420) is the same effect and can likely become this natural form.
  Also: reading a member through an inline ScenePoint::operator= is not linked to an earlier store to it.
  Results: 0x49e3d0 differing 2258 -> 1731, size 3537 -> 3569 of 3592 (merged although insdiff rose 683 -> 754: the
  three near-identical arms align one arm off; GNU listing diff 587 -> 400); 0x49c130 318 -> 292 (3881 of 3877);
  0x49d970 247 -> 245. Open: 0x49d970's `dir.y*dir.y` after its loop (nothing scales it).
- U40A850Body 0x41fc60 515 -> 296, gap 71 -> 15: ScenePoint copies scaled in place, the original's store back of
  c->v, sign arms and compares in the original's order, reciprocals x/y/z neg-first.
- U40A850Body 0x41d7d0 1100 -> 952: the original's 34 EH states (SphC empty dtor, tmp scoped in the Test block),
  parenthesised plane sums (VC6 otherwise reorders; parentheses do change VC6 code), `float* Bn` induction pointer.
- ColBody::Collide 789 -> 706, gap 40 -> 29: frame now the original's 0x178 (cp hoisted, nrm scoped). Steering lead:
  negated plane-3 d raises &ax's use count (666 lines).
- Wheel::UpdateForces 258 -> 250: `(g * slipRatio) / h`. Measure only after match.py rebuilds the object (insdiff
  reads build/obj; a stale object misled one check this iteration).
- CarObject ctor: no gain; the gap is the material loop node VC6 keeps in edi (the original reloads it per arm).

## Iteration 106 (2026-12-09): rung 3, inline-budget accessor

- T_56b0b0::T_56b0b0 (sound ctor) 143 -> 10 lines, size-exact (521 -> 515), 406 -> 100 differing: the 16 listener
  matrix stores go through an inline element accessor `At(m, r, c)`. Real inline expansions that fold to stores spend
  VC6's inline budget, so the deque's const_iterator() is called out of line as in the original (what the discarded
  size() calls only faked). Empty ctors and store-only helpers do not count toward the budget. As Matrix::operator()
  in include/sound.h it breaks LoadConfig 0x411600, SnowFall 0x474c50 and FUN_004a2440 (the same trio as iteration
  103's ConfigVector copy ctor): these three are sensitive to new inline members on shared types, keep such levers
  file-local and run the full match after any shared-header edit.
- T_56b0b0::Update 93 -> 85: sorted array indexed (`DAT_00569e74[k++]`). Lead: a by-value flag setter gives the
  original's load/or/store of changed3D, its frame and 335 differing (steering, not merged).
- unk_49fee0.cpp: FUN_004a0e60's fakematch removed (plain `lat.x *= inv; lat.y *= inv; lat.z *= inv;` is exact,
  the zero-fold form). ScaleVec keeps a narrower fakematch (y/z read into locals first; 27 plain spellings fail).
- No gain: SweepSphereEdge (prologue load order), MenuScreen2A8 0x42a210 (VC6 folds `& 0xff` in every pure spelling),
  T_56b0b4::Poll (slot ranks; per-case locals reach 12 only with a one-use copy), AIDriver 0x49ffa0.

## Iteration 107 (2026-12-09): rung 3, register-role diagnoses

- TriClosest4b 15 -> 9 lines, gap 31 -> 2 bytes: in both `s = 0` groups the leaf default `t = 1.0f` is set before the
  `-e >= c` compare (else-arm overrides), which stops VC6 merging the two groups' heads; a separate `r` for the
  squared distance (Eberly's sqrDist) puts e in the original's slot. Lead (steering, not merged): `s *= (float)inv`.
- GameG8 0x433bc0 (no change): a dead extra use of `this` at rally-loop depth flips this=edi/zero=ebx (247 -> 99
  lines); extra reads of `rally` in the state loop promote it to ebp. The original's source has a real extra `this`
  and `rally` reference there.
- Sky::Update (not merged): ScenePoint locals (the original calls the ScenePoint +/- operators) plus a one-use `fov`
  local reach 1441 = size, 363 differing; without the local the retype is worse (553, 99 lines).
- 0x4ac920 (no change): hi/lo slot order follows the compare/use order, not declarations; the residue is the four
  fistp temps ranked above the PxQ structs (the original ranks them with hi/lo) and a split edi restore in the y loop.
- No gain: CarRain ctor (cursor spill tie-break among five equal-weight cursors), AIDriver 0x49f1f0.

## Iteration 108 (2026-12-09): rung 4 readability; LoadConfig is fragile

- Readability passes (all functions stay exact): unk_411170.cpp (StageConfigLoader members named after their ini
  keys, ~279 raw FLD/F sites -> 20 ForceRange CP2o calls; RaceScene members), unk_44d260.cpp (save slots: one
  SlotPlayerRecord, CarSnapshot reuse, typed career view), unk_441370.cpp (TrackSelectMenu button texts, carClass),
  unk_464ab0.cpp (MirrorBody axes/centre), unk_42c2b0.cpp (rally/stage selectors).
- **LoadConfig 0x411600 depends on the translation unit's symbol table.** Adding one unused typedef/struct/member
  anywhere in its unit or headers flips it (~20-25% of counts match, no monotone pattern); comments and blank lines do
  not. Pure renames in a header it includes (include/unk_468c40.h via unk_411170.h) also flip it, and bisecting finds no
  single culprit name. So the effect is VC6 symbol-table hashing/ordering feeding a tie-break in its register/operand
  choices, not the declaration count alone. This contradicts the 2026-11-13/17 conclusion (declaration count and names
  "dead/ruled out") for this function. The current match keeps a fakematch split of an unknown 0x188-byte pad into six
  (include/unk_411600.h). SnowFall 0x474c50 and FUN_004a2440 are likely the same kind (they flipped together with
  LoadConfig twice). The unk_468c40.h renames (MaterialQuad diffuse/..., ModelLight, glow[8], ...) are held back
  for this reason (saved copies in the iteration-108 scratchpad, not committed).
- Consequence for NONMATCHING near misses: some may be one symbol-table perturbation from exact. A sweep that adds
  0..N dummy typedefs (scratch only) to a near miss's unit would measure this; if it matches, the result is a
  fakematch to tag, not a source fix.

## Iteration 109 (2026-12-09): rung 5 brute force, no gain

- permute.py / reorder.py / declorder.py / own try_variants lists on six size-exact near misses (MeshSet::Interp 3 B,
  NearestCheckpoint 8, PrintWide 9, CarLight::Render 11, StageGrid::Build 12, Tri3::Overlap 14; ~1300 compiles):
  nothing moved. Every residue is a register/slot/schedule choice that random source mutation and statement or
  declaration order do not reach (declorder.py only knows TRANSFORM-macro groups). Confirms [permuter needs
  structure]: brute force only finishes a function after a structural insight. Leads per function are in their notes
  (Interp: idx's normal pointer as a multi-use variable; NearestCheckpoint: how Find is called; Build: a register-only
  loop-2 counter; PrintWide: slot weights bearing > left > baseY; CarLight: quad y/z operand order).

## Iteration 110 (2026-12-09): rung 6 context, no reactors

- Symbol-table reactor test (0..30 unused typedefs at file top / after the includes, dummy structs or functions right
  before the function, ~600 compiles) on six size-exact near misses: MeshSet::Interp, NearestCheckpoint, PrintWide,
  T_56b0b4::Poll, StageGrid::Build, ServiceMenu::DrawRepair (+ ServiceMenu::Init): no count changed one byte. The
  iteration-108 effect is specific to a few functions (LoadConfig, SnowFall ctor, FUN_004a2440), not a general lever
  for near misses. Function position in the file, Find's declaration shapes (NearestCheckpoint), naked predecessors,
  inline/static/template helper forms and #pragma optimize variants (Build) also changed nothing.
- Conclusion for the near-miss set: the residues are body-level register/slot tie-breaks; next passes need structural
  hypotheses (rung 7 types/layout, rung 9 outside evidence), not context or brute force.

## Iteration 111 (2026-12-09): rung 7 types; volatile SoundSource::flags lead

- **Lead: `volatile SoundFlags flags` (SoundSource +0x5c, include/sound.h).** The original clears/sets flag groups with
  separate load/and/store sequences everywhere (Play3D, Play, Update3D, unk_49b630's setters), which is volatile
  codegen; ours already reaches for it by steering (sound.cpp Update3D's `volatile SoundFlags&` fakematch,
  unk_49b630.cpp's `*(volatile unsigned*)&flags`). Scratch test with the member volatile: Play3D 566 -> 586 = size,
  80 -> 41 differing; Play 0x4995d0 16 -> 8; Update 0x499f80 moves away (1278 -> 1327 of 1298); sound.cpp:277 and
  unk_49b630.cpp:49 stop compiling (whole-struct copies of the flags). A Miles callback thread writing the flags would
  explain a volatile member. Next: one agent owning include/sound.h and all sound files, make the copies compile
  naturally, measure every sound function, and run the full match (LoadConfig/SnowFall/0x4a2440 see sound.h).
- Car::FUN_004581f0: the hand-written vector twin replaced by the real `std::vector<int>::erase(begin(), end())`
  (identical code). Car::PhysicsStep: the original calls CarBody/PhysBody/ColBody/RespBody methods on one pointer (a
  base-class chain behind the file-local W5_Body; needs shared headers).
- std operator+ 0x408fd0 is VC6's <string> template already; its 19-byte delta is the cloned epilogue that depends on
  the preceding function (2026-12-06/08 finding). SlotMenu::Frame's last hunk is a `[ptr+len]` load order of the
  string-append family (global-cause audit's 14 swapped append sites).

## Iteration 112 (2026-12-09): volatile sound flags (Play exact), rung 9 witnesses

- **SoundSource::flags (0x5c) is a `volatile unsigned` with SOUND_CHANGED_* bits; SoundSource::playing (0x60) is
  `volatile int`.** Evidence: every flag group clear/set in the original is its own load/and|or/store (Play, Play3D,
  Update3D, the setters in unk_49b630.cpp); SetVolume 0x49b7b0 sets two bits in ONE or (0x24), so it is a word, not a
  volatile bitfield struct (that would give two RMWs); Reset writes a whole zero word; Update3D copies the word once.
  The Miles end-of-sample callbacks write `playing` on the Miles thread. Result: Play 0x4995d0 EXACT with no source
  steering; Play3D 566 -> 586 = size, 80 -> 12 differing; Update 0x499f80 1278 -> 1289 (of 1298), 523 -> 310,
  insdiff 85 -> 25. Removed steering: Update3D's `volatile SoundFlags&` and `*(volatile int*)&playing` fakematches,
  unk_49b630's six `*(volatile unsigned*)&flags` casts.
- The sound.h enum flipped LoadConfig 0x411600 (symbol-table reactor, iteration 108); a single `char pad18[0x188]`
  is exact again (no fakematch split needed now). Named/member enums also flipped it; `#define` constants flipped
  all three reactors (LoadConfig, SnowFall, 0x4a2440).
- Lesson: when steering of the same kind (volatile access) is needed in several functions on the same member, the
  member's type is the lever. Look for other members reached through repeated `*(volatile T*)&` fakematches.
- Rung 9 (1.00 witness): ReplayHeader::Load has none (replay save/load is new in 1.01). SweepSphereEdge's differing
  prologue is byte-identical in 1.00 (1.01 only moved the w.e dot product into a branch). MenuScreen2A8 0x42a210 is
  the same code in 1.00 (0x428650; size delta only the vtable disp8 -> disp32); its `mov ecx,[eax]; and ecx,0xff`
  read resists 16 more spellings. SlotMenu::Frame's AppendChar hunk is the same in 1.00 (0x449290; 1.00 inlined the
  slot-label loop, 1.01 calls RefreshSlots). Car::PhysicsStep: 1.01 edited only the drag-site torque add
  (`fld torque.x; fadd [cross]`), the downforce site keeps the 1.00 order: the two sites need different source and a
  shared inline helper cannot give both.

## Iteration 113 (2026-12-09): volatile members, round two (Play3D, QueueSpeech exact; 38 casts removed)

- **include/sound.h:** Voice::active and Voice::unk4 volatile (OnSampleEnd and PlayNextSpeech run on the Miles thread;
  every original access is a fresh load/store in source order), T_56b0b0::m_speechPriority volatile (guarded by
  m_lock, taken by PlayNextSpeech on the Miles thread; StopSpeech's clear stays before the unlock push). NOT volatile:
  Voice::owner (Play and OnSampleEnd keep it in a register), Voice::sample (volatile breaks Play and RemoveSource).
  Result: Play3D 0x499770 EXACT (12 -> 0, no steering), QueueSpeech 0x49a680 EXACT (494 -> 0: volatile priority, a
  scalar `Sample* sample` local with the SpeechItem built before push_back, and the iteration-103 one-use pop_front
  helper, now tagged fakematch), ctor 0x4983a0 100 -> 38 (plain zero loop for m_speech instead of memset). All 23
  volatile casts in sound.cpp removed (Stop/Stop3D need a `Voice* voice` local, as Update3D has: volatile blocks the
  address folding of the indexed form).
- **include/unk_481390.h / unk_4843e0.h:** RaceMode::running (base class of every race mode), NetRace::unk844
  (OnMessage writes it on the DirectPlay thread) and T_56b0b8::m_joined (DirectPlay CONNECT_COMPLETE/TERMINATE)
  volatile: 15 casts removed in unk_481390/4807d0/4856e0/4843e0/48f130/48f670/491fb0, every function byte-identical.
  For `running` no cross-thread writer was found: the evidence is that no original function caches it (13 steering
  sites in 6 files). Rejected (each breaks an exact function, so the original caches them): held, unk868/unk86c,
  unk87c, unk858; `mode`/`kind` are parameters.
- Method that worked twice: list the members reached through `*(volatile T*)&` in several exact functions, make the
  member volatile, keep it only if every user stays exact. Remaining single-site volatile casts (unk_46c2c0 forceA,
  unk_46eec0 m[12..15], unk_459890 dead, unk_479170 age) are file-local and need their own evidence.

## Iteration 114 (2026-12-09): sound ctor exact, Update size-exact; three fakematch cleanups fail

- **T_56b0b0::T_56b0b0 0x4983a0 EXACT** (fakematch split). New lever, the *call fence*: VC6 does not hoist a call's
  `mov ecx,this` above a store whose address is an inline function's result (At(), a row-pointer accessor, member
  operators); plain stores, local refs/pointers, store-only helpers and discarded inline calls do not fence it. The
  original's last accessor store is position.x. Inline budget: ~9 accessor expansions needed (7: 521 bytes); a 12-store
  helper weighs ~3, a 2-store helper 1, empty Matrix()/Vector3() ctors 0 (corrects iteration 106: store-only helpers do
  count). Look for this fence where `mov ecx,this` placement is the last difference.
- **T_56b0b0::Update 0x499f80**: 1289 -> 1298 = size, 310 -> 60 differing, insdiff 25 -> 8 lines. Distance as
  `double y = position.y, z = position.z; (float)sqrt(x*x + z*z + y*y) + 0.001f` (the "values held on the x87 stack"
  form of 2026-11-18; the (float) keeps the 4-byte 0.001 constant); InvertRigid dot products summed from the z term
  down (one-expression sums are reordered by VC6 regardless of spelling, the accumulated form fixes the order). Left:
  an early `fld m[1][2]` above the this reload, and m[3][c]-first operand order in x's first two terms.
- Fakematch cleanup (no replacement found, all kept): the tensOfMinutes dead clamp (FormatTimeDelta/FormatSessionTime:
  the original keeps minutes/10 in a register before the ones idiv; ~16 forms), unk_4ba440's `1.0f / (*p + 0)` (VC6
  keeps len in a register; a `this` alias reaches size but fdiv not fdivr), unk_414750 AddPoint's x*x double temp and
  float-cast compare (natural forms CSE the squares the original recomputes; ~35 forms).

## Iteration 115 (2026-12-09): rung 1 second pass with today's levers, no gain

- Six size-exact near misses (CarLight::Render 11, Tri3::Overlap 14, SnowFall::InitParticles 15, FUN_004b3470 16,
  SkidMarks::AddSegment 20, FUN_004ad1d0 21) re-tried with volatile members, the call fence, double/accumulated
  sums and the inline budget: none moved. Their residues are x87 commutative operand order, int load/store placement
  between x87 ops, and frame-slot numbering; none involves a member reload, a fenced call or an inline helper, so
  the iteration-112..114 levers do not reach them.
- FUN_004b3470: `double ratio` + a `static const float one` and `(float)inv` on u.x only reach 6 differing (all
  steering, not kept). The last three hunks load `u` first in u.z*ap.z, u.y*ap.y, u.x*ac.x: VC6 canonicalises every
  written order, so the lead is how `u` is produced/typed (a normalised-vector helper returning a value).

## Iteration 116 (2026-12-09): rung 2 second pass (size gaps)

- MeshSetLoader::Load 0x401cf0: insdiff 349 -> 128 lines with two natural changes: MsgError::Copy no longer pre-zeroes
  ptr/len/res before Tidy(false) (Tidy sets them; the original has no such stores), and the vertex loop is
  `for (; m > 0; m--)` like the first loop instead of `if (m > 0) do ... while (--m)`. Left: this in ebp (original
  esi), `count += n` as load/add/store, the walking pointer's base offset in the b group.
- AIDriver::FUN_0049c130: ehmap shows 8 destructible objects (nearest, A, B, C, D, flat, one shared n, Q); `flat`
  and a single `ScenePoint n` reused for n1/n2/n3 reproduce the original's EH states (insdiff 292 -> 288). Left: P
  shares n's slot in the original, and n.y*n.y stays in d1s.
- RaceMode::FUN_0048b080: 274 -> 84 lines reached only with steering (one-use SetPoints setter, one-use rank-loop
  `Player* p`, `(*pp)->` reads, `int done` declared between sx and sy); not exact, not merged. Left: header Prints
  2/3 `push ebp` flags and row-loop scratch registers.
- No gain: RasteriseObject (h memory-homed in the original, no source reason found), Car::FUN_00453940 (H_Cross must
  stay inline asm: the header documents the original's asm body; a C++ cross is 5438 bytes / 1644 lines),
  FUN_004ac920 (only the y-loop edi plumbing is left: the original merges the height copy into the loop tail).

## Iteration 117 (2026-12-09): rung 2 second pass, natural line-count gains

- Screen1378::Slot3 0x43b1d0: insdiff 1394 -> 885 (4962 bytes of 5003, was 5009). One shared FUN_00405380(msg) call for
  the two lobby-row texts (the original calls it once), `case 2:` instead of `default:` (the original tests all three
  values with sub/dec/dec), loop-local `for (int i ...)` with `text` loaded right after `big` (zero pooled in ebx, this
  in ebp as in the original), `Color white(0xffffffff)`. A one-use `int sel = (j == m_selected)` gave 878 (steering,
  not merged). Left: frame 0xa4 vs 0xb8, case 1's host branches merged by VC6, the lobby loop's ping-field pointer.
- Sky::Update 0x475eb0: size-exact (1437 -> 1441), 538 -> 256 differing: `double tx = s * prev;` (tx held on the x87
  stack across cos/sin). Left: camera/this register swap, `fst s` + ty over s's slot.
- Stage::FUN_00417540 0x417540: 380 -> 320 lines with natural changes (ov/o2 per branch, zero stores after the DIR
  copy, split lerp); int-bit copies of float fields reach 290 but are puns (not merged).
- CarEmitterC::Render 0x47b730: sum lines after the normal zero stores (1585 -> 1438 differing, 66 -> 62 lines).
  Steering variant (scale assigned inside the ?: arms with an inline LensView helper) is size-exact at 143 differing /
  16 lines; a natural spelling of "assign inside each arm" is the lead.
- ConvertImageFormat 0x4ab010: fmt0 loop body equals the original with the pointer advanced in the for-step (341 ->
  340). ColModel ctor: no gain (the second new[] size is CSE'd by ours, recomputed by the original).

## Iteration 118 (2026-12-09): rung 3 second pass (least-tried), two exact

- Config::ParseString 0x405670 EXACT: two discarded `m_entries.size()` calls before the first throw (fakematch, the
  same inline-budget ballast as Config::Validate) leave the second throw's filename temp an out-of-line assign().
  One call does nothing; two after the erase/loop give the size but not the bytes; three cut too much.
- SpecialsMask 0x4b3050 EXACT. New lever, **reference-count ranking**: VC6 ranks register candidates by source
  reference counts before it merges identical tails. Six `mask |= bit` statements made mask win ebx; the original's
  layout has five (kind 1 shares the inner-sphere `or`), so mask lives on the stack and `end` gets ebx. Fakematch
  pieces: no `end` local (loop reads m_end), `goto hit` into the shared `or`, and `k = kind - 1; if (k == 0) goto
  hit; switch (k) { case 1: }` for the original's dec/je/dec/jne. When the original spills a variable ours keeps in a
  register, count its references.
- FUN_004a2270 (WinMain setup): 461/461, 265 -> 1 differing byte, natural: the adapter loop with the count test at the
  top (`for (;;) { if (j >= count) return 0; ... j++; }`) keeps the early epilogue apart. Left: the jle for an empty
  list jumps to the miss clone, the original to the early epilogue.
- T_56b0b0::ReleaseSample 0x499340: 58 -> 21 insdiff lines, natural single exit through `Sample* result` (sample in ebp
  like the original). Steered variant (local head, Remove expanded) is size-exact at 16 lines; left: the dec temp in edi.
- No gain: File::OpenArchiveEntry (the original pushes ebx at entry, ours inside the slash block), RespBody::Respond
  (the sqrt block and loop-1 flag if/else reproduce locally but shift later hunks; induction-pointer bases differ).

## Iteration 119 (2026-12-09): rung 3 (least-tried), natural line-count gains

- StageScreen::Layout 0x421fa0: size-exact (4116 -> 4128), insdiff 115 -> 46. AppendCopy (char_traits::copy form)
  for both row appends, `Color rc; ... rc = Color(...)` (EH state 0xc as the original), case 2 colour tail as if/else
  with one SetColorObj per arm, DAT_00508c08 declared as a Color object (spinner argument without a temporary: no
  extra EH state), SetScale for the 0.75 pair. Left: avail Print wants `text` but adding a reference flips registers.
- AIDriver::FUN_0049d970: insdiff 245 -> 100, 1847 -> 1309 differing. Register ranking again: reading
  owner->unk1a7c directly for the two At() calls and storing `index` later (where the original stores it) demotes
  index from ebx, so `&seg->unk28[n]` is CSE'd into ebx as in the original.
- U40A850Body::FUN_0041fc60: insdiff 296 -> 219. Reading members through local `const float*` row pointers flips
  VC6's operand order to the original's `fld local; fmul member`; accumulated sums z, y, x.
- No gain: Mat4Local::Multiply (ebp frame, likely hand asm like its Mat4 neighbours), U40A850Prop::Fn (volatile i
  gives 214 lines, steering), Car::ProcessContacts (original loads look alias-blocked behind stores).

## Iteration 120 (2026-12-09): rung 3 + two near misses, one exact

- T_56b0b0::ReleaseSample 0x499340 EXACT: register ranking again. On top of the iteration-118 size-exact variant (head
  cached in a local, Remove expanded in place), `int refs = --sample->refs;` before `Sample* result = sample;` gives
  the decrement temp one more source reference and VC6 ranks it into edi like the original. Both pieces fakematch.
- ParallelShadow::ProjectMeshes 0x471ab0: insdiff 234 -> 201 (1126 -> 1110 differing), natural: face indexed per
  iteration, the vertex counters incremented in the original's order, EmitVertex taking the WORD index.
- AIDriver::FUN_0049e3d0: 1731 -> 1667 differing (unk48.y store after side.y as in the original); a one-use
  `following` temp re-pairs the arms (86 insdiff lines) but is steering, not merged.
- NetRace::ServiceNetwork: steered variant 1898/1898 bytes, 164 differing, 10 lines (do/while(0) around the chat
  block for the zero register, NameKey value copy, int temps for BYTE fields, messages[20]); its natural part alone
  is worse (144 vs 124 lines), so the source is unchanged.
- StageGrid::FillCells: diag sum accumulated (1 byte). WinMain setup: still 1 byte (the empty-list jle target).

## Iteration 121 (2026-12-09): rung 3 + two near misses, no exact

- NetRace::ServiceNetwork 0x4831c0: natural 124 -> 116 lines (the text struct's wide buffer is 0x100 WCHARs, which
  explains the original's 0x390 frame; message.sub stored before message.type; the host loop has its own index; one
  function-scope BufferDesc/handle shared by the three late blocks, block-local ones in the chat and name blocks:
  the original's exact slot layout). The steered variant (iteration 120 steering + these) is 1898/1898 bytes,
  22 differing, 2 insdiff lines: only the name[0] store sinks below the SendTo pushes.
- CarEmitterC::Render: steered variant 2113 bytes, 100 differing, 14 lines (pos declared inside the depth block);
  left: lens copy load rotation and the x depth term operand order. Source unchanged.
- No gain: ShadowUpdater::Update (original spills g2/g4/len/z: frame 16 bytes larger), SweepQuery::Cast (first/this/
  begin register ranking; two basins), Car::UpdateWheelContact (hit-array IV base .z in the original), CityLight::
  Render (the original CSEs -sn across the first DrawQuad and stores it twice). Dead FlareSet helper removed.

## Iteration 122 (2026-12-09): near-exact follow-up (Opus) + rung 3; one exact

- NetRace::ServiceNetwork 0x4831c0 EXACT (Opus, ~24 compiles): the last store (name[0] into the message, right after
  its load) comes from two plain memcpys: `memcpy(message.name, RandomName(8), 8)` then `memcpy(&player->unk1830,
  message.name, 8)`. The source may alias the address-taken message, so VC6 cannot sink the first store; the player
  stores reuse the registers. Remaining steering (all needed, tagged): do/while(0) chat wrapper (zero register),
  one-use peer/id locals, int temps for the BYTE message fields.
- ColBody::Collide: 706 -> 638 lines, 2927 -> 2481 differing, natural (plane-3 normal and plane-0 distance via ax/az
  member reads give VC6 more references to ax/az: &ax in edi and the entry zero in eax as the original; Record()
  helper for the six hit stores).
- No gain (history lines only): CarObject ctor (node kept in edi, the original keeps it in memory), FUN_004ab910 (the
  original's zero register is live across PoolAlloc: a zero use before the call), Car::FUN_0045cc30 (re-reading the
  spring top gives the size but reshapes the sqrt tree). U40A850Body 0x41d7d0: agent stopped at wrap-up, not merged.

## Iteration 123 (2026-12-13): rung 3 (least-tried), natural gains

- FUN_004abf30: 1900 -> 2030 bytes (orig 2034), insdiff 158 -> 120: the bits-per-pixel switch as an if/else-if chain
  (more test nodes before the throws raise VC6's inline budget, so two more std::string expansions inline like the
  original). The original's layout is still a switch (cmp/je x3, default first) plus extra test nodes that fold away:
  a switch plus six discarded `if (header[16] == 1) {}` reaches 2034 bytes / 110 differing / 62 lines (steering).
- U40A850Body::FUN_0041d7d0: 5174 -> 4782 differing, size gap -126 -> -104: cull loop 2 counts up
  (`while (i < ntris) { t = &tris[i]; i++; ... }`) and c2 is declared before c1.
- ViewManager::FUN_00458150 (bytes exact, relocation targets swapped): the offset add's operand order follows the use
  count of the offset reference; a mixed alias (x/z through a reference, y direct) cuts the swapped targets 4 -> 2
  but is steering. SnowFall::InitParticles, WindowRain ctor, ModelFile::ReadBatch: no gain (history lines).

## Iteration 124 (2026-12-13): rung 3 + one near-exact (Opus); one exact

- ViewManager::FUN_00458150 EXACT (bytes were already equal, 4 relocation targets swapped). New lever, **operand rank
  by base spelling**: for an x87 add VC6 loads first the operand whose base ranks higher: an offset reference used 2+
  times > the local reference `p` > the offset global read directly > the presets global read directly. y/z need
  `p` against the direct offset (look-at first); x needs the offset first, so x reads presets[6] directly (fakematch).
  When an fld/fadd operand order is wrong and statement order does not move it, change how each base is spelled.
- RainEffect::Update: 762 -> 474 insdiff lines (3316 -> 3278 bytes): lo/hi copied from world.m[12..14] instead of
  camera->position (fewer camera references: camera in esi, v in edi as the original), rel.z before rel.y, splash
  loop as an end pointer.
- SceneSetup::FUN_004137c0: digit stores split in the original's order (1442 -> 1438); a steered variant with
  file-local V2n/V3n copy types is size-exact at 250 differing / 40 lines.
- No gain: ServiceMenu::DrawRepair (17 bytes: int stores interleaved with the x87 chain), ParallelShadow::Prepare
  (388: plane-sum operand order), Wheel::UpdateForces (a greedy `ld` snapshot at 5 of 13 sites: steering, not merged).

## Iteration 125 (2026-12-13): near-exact pass (Opus + 5 Sonnet); one exact

- MeshSet::Interp EXACT (3 differing bytes: the idx normal loads addressed [b + idx*12], original [idx*12 + b]). The
  offset becomes the base only when the pointer is a variable used more than once; a second read folded into the
  reference's own definition (`nb[nb ? idx : idx]`, fakematch) keeps nb a variable without moving the *12 hoist order.
  Copy-propagation removes plain extra reads (`(void)nb`, `nb = nb`, two definitions).
- AIDriver::FUN_0049c130: insdiff 288 -> 234 (3881 -> 3838 bytes): unk134 through AiSpline::Set at 6 sites, unk54 via
  SetV(unk14c - unk140). One-expression d1s/d2s sums reach 224 but change the float summation order: not merged.
- CarEmitterC::Render steered variant 14 -> 10 lines (lever (i): lens.m read through `const float* L` in the helper
  fixes the lens fmul orders, the x depth term and the frame slots); left: the lens copy load rotation.
- No gain: Tri3::Overlap (14: the x-term operand order flips with unrelated temp names, so it is a remote ranking),
  Car::FUN_004581f0 (83; `volatile int mode` gives 61), ParallelShadow::Prepare (388: lever (i) did not move the
  x-term loads).

## Iteration 126 (2026-12-13): near-exact pass (2 Opus + 4 Sonnet); one exact

- CarLight::Render EXACT (11 bytes): r through a local reference used 2+ times (lever (i)) fixes the quad[0] y/z
  operand order; a ta block for quad[0].y fixes the `+= u.y` order; a **volatile store is a scheduling barrier**
  (VC6 does not move other memory stores above it), which held the quad[3].y integer copy after the quad[0].z store.
  All three are fakematch. New lever (k): an integer copy scheduled too early can be held behind a volatile store.
- SkidMarks::AddSegment steered to 10 bytes (lead saved): the linked arm is exact with an int-pun y local stored last
  and the `v[0] = v[1]` chain; the else arm needs z stored after y without a z local (a z local moves a later temp
  to eax).
- StageGrid::Build (12): `add eax,-4` occurs in the exe only at these two sites and in `Ucopy(last - M)` pushed
  arguments; every in-place copy-loop form gives `sub`. A separate loop-2 counter puts every slot right except the
  fild temps (lead saved).
- No gain: ServiceMenu::Init (25: stageNo+1 computed before the R lea), FUN_004ad1d0 (21: int load placement
  inside the centre sum), ReplayHeader::Load (27: one extra live scratch register at the loop top).

## Iteration 127 (2026-12-13): lead follow-ups + lever (k); three exact

- ServiceMenu::DrawRepair EXACT (17 bytes): lever (k), a volatile pos[0].y store between the uv[2].x and uv[1].x
  stores holds the copy behind the fst (fakematch). Also natural: the bar width as `(d * DAT_0056aea8) * 402.0f + x`;
  the old spelling matched the bytes but swapped the two fmul constants' relocation targets.
- SkidMarks::AddSegment EXACT (20 bytes, from the iteration-126 lead): int copies of a.x/a.y/a.z (fakematch). VC6
  hands eax/ecx/edx to temps in turn, so the number of such int copies before a later temp decides its register: when
  one extra local fixes a spot but shifts every later scratch register, add or remove one more int temp earlier.
- CarEmitterC::Render EXACT (from the 10-line lead). The lens copy rotation was the EH state store, not the scheduler:
  a constructor runs before its state store, so `LensMat lens(camera); lens.SetPos(...)` reproduces the copy
  schedule (natural). `pc = *pos` (operator= from a ScenePoint view) fixes the pc/f slots. Steering: the LensView
  ?: scale, the L alias, split m4/m8 products, accumulated v[2]/v[3].x sums.
- RaceMode::FUN_0048b080: the lost 84-line steered variant rebuilt, then 86 -> 12 lines with a named
  `int carIdx = (*pp)->unk2c + 0x138;` call argument (whole row loop matches); lead saved.
- No gain: Car::LoadTextures (35: the barrier moves the 1.0f load but hoists the `b` EH state store), Car 0x4581f0.

## Iteration 128 (2026-12-13): lead follow-ups with levers (k)-(m); no exact

- Tri3::Overlap steered 14 -> 4 bytes (lead saved): a volatile self-store of y between the x,y and z fabs
  declarations places `xor ecx,ecx`; a volatile read of normal[0] in the v0 dot flips its x-term. Left: the
  normal / t->v pointer load order before the first fld.
- SceneSetup::FUN_004137c0 steered 38 -> 34 lines (lead saved): V2n/V3n plus volatile stores at 0x730 (keeps the -1
  stores in source order), 0x820 and sprite b's 0x64.
- RaceMode::FUN_0048b080: the original's dead `award` argument slot holds only compiler temps and the `points`
  _itoa buffer; a `(char*)&award` buffer pun gives the original frame and sx/sy slots (lead saved), hunks (1)-(3)
  remain.
- Car::LoadTextures: the late `mov byte [ebp-4],1` is the state reset after the light sprite's `new`, not b's
  construction (ehmap); every volatile barrier at 0x1c also pulls that state store up. No non-volatile barrier found.
- No gain: ReplayHeader::Load (VC6 eliminates every extra int temp before the Read), FUN_004ad1d0 (scheduler
  placement of the A.y load; the dead centerA.x copy must stay).

## Iteration 129 (2026-12-13): six near-exact functions, levers (i)-(m); no exact

All six stayed where they were; what is left in each is now pinned down:
- FUN_004a2270 (1 byte): block layout, not scheduling: the rotated adapter loop's `jle` copies the loop-top test and
  goes wherever it exits; the original exits to the early `!found` epilogue (a cloned return block), every source
  form that merges the two returns gives one epilogue (451 bytes). Needs a synthetic study of when VC6 clones a
  multi-predecessor return block for a loop exit.
- Stage::NearestCheckpoint (8): the count after `call Find` goes to edi in the original, eax in ours; every form
  that keeps the count a variable moves `this` to ebp for the whole function.
- WrappedGlyphFont::PrintWide (9) and T_56b0b4::Poll (18): instruction streams identical, only two frame slots
  swapped (slot packing by weighted reference count); no code-neutral reference change found.
- FUN_004b3470 (16): steered 6-byte variant rebuilt (lead saved); left: u loaded before the freshly stored ap/ac
  values in the dot products.
- Car::PhysicsStep (51): `float rate = V->rate; float step = V->dt;` locals reach 32 (steering; lead saved).

## Iteration 130 (2026-12-13): leads + a frame-slot study; one exact

- Tri3::Overlap EXACT (from the 4-byte lead). New lever (n), **expression dot vs accumulated-sum dot per call site**:
  VC6 orders the x87 operands of the products differently for `a.z*b.z + a.y*b.y + a.x*b.x` and for a running
  sum `s = z; s += y; s += x`; mixing the two per call site fixes x-term orders that commuting cannot (u0 through
  DotSum, u1/u2 through Dot is the fakematch; the three plane dots through DotSum are natural). The v0 volatile
  read of the lead was what caused its last load-order hunk.
- **Frame-slot rule** (study, analysis/SLOTS.md): VC6 ranks frame locals by counted references (def 1, read 1,
  `+=` 2; no loop weighting; counted after CSE/copy-prop/DSE, before tail merging), packs from the top count down
  into the first compatible slot, offers dead parameter slots first, and lays new slots out in creation order. The
  only code-neutral way to add a reference is code duplicated in branches that VC6 merges back (`if (a || b) S;` as
  `if (a) S; else if (b) S;`). Applied to PrintWide (needs bearing > left > baseY; no code-neutral form found) and
  to Poll (3 more stale references flip the slots; a twice-written tail is the lead).
- Stage::FUN_00417540: 2345 -> 2339 bytes, insdiff 320 -> 307: the phase update through `float ph` (the original
  also keeps the sum on the FPU and passes it unrounded to floor), `r = REC(cur)` after the time store, `up[]`
  initialised in its declaration.
- Car::PhysicsStep steered lead 32 -> 25 bytes (one hunk: `this` loaded into edi earlier in the original).
- No gain: FUN_004b3470 (6-byte lead stays), MenuScreen2A8::FUN_0042a210 (the original loads the whole dword and
  masks; ours loads the byte).

## Iteration 131 (2026-12-13): slot rule and lever (n) applied; behaviour fix in Poll

- T_56b0b4::Poll: 18 -> 8 differing, frame exact. **Behaviour fix**: case 11's two arms read case 11's own `x`
  (slot 0x10 in the original; that code is byte-identical now), not an uninitialised `stale`; the earlier "bug in
  the original" reading was ours. Left: the this / player*20 reload order at both outer back edges. Slot-rule
  addition: a float read but never assigned has an empty live range and joins the most recently created slot at
  its point in the processing order.
- Car::PhysicsStep: 51 -> 34 differing: the drag copy through the existing W5_Set helper (natural) puts the
  `mov edi,[this]` hoist where the original has it. The steered variant is at 8 bytes (lead saved; left: the
  squared-length term order at both W5_LengthSq sites).
- StageGrid::Build: a shared `unsigned done` (loop-1 progress value, loop-2 counter) gives 8 bytes but is steering
  (not merged, lead saved). `add eax,-4` is VC6 shortening `lea eax,[eax-4]` when an unnamed reloaded `last` is
  copied to d first and then dies into f = value - 1; every named form gives `sub`/`lea eax,[ecx-4]`. Fild temps
  inside a loop with EH objects get a new slot instead of joining the latest compatible one.
- Car::FUN_004581f0: the lo/ax slot swap persists; M2_TRANSFORM_ADD is an __asm macro that hides lo's reads from
  the reference count; converting it to C++ is the next lead (and is asm-to-convert anyway).
- No gain: ParallelShadow::Prepare (288 lever-(n) variants, VC6 canonicalises), FUN_004b3470 (lever (n) at both
  dot sites: the load orders never move).

## Iteration 132 (2026-12-13): leads and three rung-3 functions; no exact

- T_56b0b4::Poll (8 bytes, ~300 compiles): x11 really sits in slot 0x10 (the iteration-131 behaviour fix is
  confirmed). The this / player*20 back-edge reload order follows x11's reference count and the number of calls in
  cases 1/3, not counts on `this` or the temp (a numbering-dependent tie-break is plausible).
- Car::PhysicsStep steered 8 bytes: the LengthSq term order does not follow the sum's spelling at all; the drag
  construction decides it (W5_Set drag: z,y,x; copy-init drag: x,z,y but the edi hoist is lost).
- Stage::Stage: `void* s = new StSign` (PushBack takes `void* const&`; the original passes &s) reproduces the s/body
  reloads, 1404 -> 1290 lines, but needs a cast at every use: not merged (lead saved).
- MenuScreen2A8::FUN_0042a210: a union copy masked with 0xff plus a live GetCaps pointer gives the original
  `mov ecx,[eax]; and ecx,0xff` sequence; the only way found to keep the pointer live costs one load (lead saved).
  tools/try_variants.py cannot test variants that add a helper above the target function.
- RaceSession::FUN_00493650: the first hunk is a hoisted `xor edx,edx` zero register after the m_unk34 store
  (original loads demo into ecx, zero in eax), likely shifting the scratch rotation of later hunks.
- ParallelShadow::RasteriseObject: a volatile m[12] += h (h memory-homed) gives 1372 bytes / 20 lines (lead
  saved); an extra pre-CSE read of mesh flips the mesh register to the original's.

## Iteration 133 (2026-12-13): six least-tried functions; four natural gains, no exact

- ViewManager::FUN_00456b10: 269 -> 185 insdiff lines, 1461 -> 1259 differing, 3497 -> 3491 bytes (orig 3489).
  The asm-macro operand locals follow the original's load/store order when declared in that order (lever l on
  inline-asm operands): view 7 trans, mtx, point, result; view 8 b, a, dst. G2_NormalizeZXY reads z, y, x into
  locals. The look-at block builds row2 component-wise like view 6. The agent's one-use `a = up` copy in view 6
  (-14 lines) was reverted at merge as steering.
- StageSoundLoader::LoadSoundFiles: indexing `src[i]` instead of stepping `src++` swaps this/i into the original's
  ebp/ebx (192 -> 116 lines; size 1837 -> 1841, the cloned path-dtor early return is the rest).
- TraceNodeSweep: p computed inside the `cnt != 0` block plus a scripted 360-order declaration sweep: 123 -> 111.
- RespBody::Respond: `depth > limit` and a separate `k = k + invInertia` statement: 684 -> 655. The original has
  a fourth hidden Vec3 return temp (frame 0xc larger).
- TriClosest4b: the s/t slots are swapped by web count (24 t defs vs 19 s); needs a code-neutral +1 s reference.
- CarRain::CarRain: ours hoists `new CarDrop[count]` above the member stores; the original keeps it after them.

## Iteration 134 (2026-12-13): StageScreen::Layout exact; four natural gains

- StageScreen::Layout 0x421fa0 EXACT (Opus, ~22 compiles; 2313 differing -> 0). Natural: float ia/ib copies instead
  of int puns, m_game->rankText instead of a raw offset, the avail Print through the cached `text`, KTitleX/KTitleY
  constants (the original has a second 54.0f pool entry). Steering (tagged): the `one = (1, 1)` stores written in
  both arms of the colour select, and one r4 counter shared by both row loops (lever o).
  New lever (p): a store in a loop's single tail can be hoisted out of the loop as invariant; writing it in both arms
  of a branch keeps it in the loop, and VC6 cross-jumps the identical arms back into one tail afterwards.
- CityLight::Render: FlareUV takes `const float& s` plus an explicit `ms`, caller `nsn = -sn`: 66 -> 42 lines
  (1750 -> 1759 of 1767 bytes). The by-value form reproduces the first call's `fst A; fstp B` exactly.
- ShadowUpdater::Update: f4 before f8, `unsigned i` declared above the clip scaling, asm operand locals hoisted
  before len: 314 -> 304 lines, 1714 -> 1723 of 1750 bytes.
- U40A850Body::FUN_0041fc60: `F(this, 0x240) < spd * inv` and the Bits() helper in loop 1: 402 -> 392. The -17 byte
  gap is eight missing `fxch` (VC6 head-merges the identical arm loads).
- AIDriver::FUN_0049ffa0: two Length() calls instead of `distance` give the original fcom (87 lines) but +68
  differing bytes: not merged. ParallelShadow::ProjectMeshes: no gain (zero-register `cmp ecx,ebp` open).

## Iteration 135 (2026-12-13): six natural gains, no exact

- Wheel::UpdateForces (Opus): 250 -> 179 lines, 3510 -> 3536 of 3573 bytes. Reading `load` through an inline
  accessor (now the member Wheel::Load(), all 11 reads) makes VC6 load it before the rest of each expression and
  hold it in st, as the original does (fld member early, fmul st,st(n), fstp st(0) later): evidence the original read
  it through an inlined accessor. Also `u = u * u; unk310 = 1.0f - u;` and the stiction `dir = slip` after lq.
  The agent's one-use FloatBits / BodyMass / BodyInvMass / WheelUnk26c helpers (-> 160 lines) were not merged.
- ColModel::ColModel: a/c/b and the edge ids read through the existing TR macro (tris[i]) so tris is reloaded as in
  the original, plus the edge insert as `id = next; e->id = id; ...; next++;`: 279 -> 134 lines.
- MeshSetLoader::Load: the tint stores through `int* t = (int*)tint.f` stop VC6 forwarding `frames`, so it reloads
  from this like the original: 257 -> 233 lines, 1202 -> 1210 of 1213 bytes.
- U40A850Prop::Fn: `Vec3 g(0,0,0); g.y = mass * -14.715f` plus behaviour-neutral swaps from tools/reorder.py:
  202 -> 193 lines, 2084 -> 2090 of 2098 bytes.
- ColBody::Collide: VertMask with two returns: 638 -> 623. The agent's `int* te1` (only e[1] hoisted) is steering;
  without it `pl[3].n = -ax` is worse.
- std::operator+ 0x408fd0: the 19-byte gap is epilogue cloning caused by the preceding late instance's catch handler
  (not the body); park it until that instance is understood.

## Iteration 136 (2026-12-13): Car::FUN_00453940 to original size; three more natural gains

- Car::FUN_00453940 (Opus): 5032 -> 5036 bytes (= original), 3309 -> 114 differing. The file-local H_Cross(a, b, dst)
  duplicate of the x87 cross block is replaced by the shared X87Cross(o, a, b) (include/x87_cross.h): with the output
  pointer first, VC6's right-to-left argument evaluation stores the operand pointers in the original's b, a, o order.
  Normalise sums as one expression (same order), H_Normalize1 folded into H_Normalize, trunk/hood rotation rows
  written in full (m[8] = 0 between m[6] and the m[9] read gives the original's fstp/fld/fchs reload).
  Left: the driver normalise's v0 multiply form (st(0) vs memory operand) and the part2020/2024 `A.x -= t` load slot.
- GameG8::FUN_00433bc0: `state = 4` after carClass = SelectedClass(): 470 -> 426 lines (zero lands in ebx), but
  1848 -> 1840 bytes (no longer size-exact). One extra plain `this` use at loop depth >= 2 flips this to edi.
- Car::ProcessContacts: record fields written as v->rec[i] in loop 1 and the lamp loop: 430 -> 401 lines,
  3703 -> 3708 of 3722 bytes.
- Car::FUN_0045cc30: a Spring::Top() accessor in the clamp gives the exact size (3623) but flips the sphere-radius
  sqrt tree (146 lines); Car::UpdateWheelContact: the gap is a hoisted zero register (xor ecx,ecx).
- Screen1378::Slot3: the -48 bytes are mostly case 1's merged host/not-host Print arms (original keeps them apart).

## Iteration 137 (2026-12-13): Car::FUN_00453940 exact; lever (r) on three more functions

- Car::FUN_00453940 EXACT (Opus follow-up, ~160 compiles; 114 differing -> 0). Natural: part2020/2024 build A and B
  by member copies after default construction (the copy constructor's stores held the A.x load back). Steering
  (tagged): basis normalise through an H_V3 view (x, y, z square order; every v[i] spelling gave z,y,x or y,z,x),
  and a driver-row normalise with a double inv (the original's `fld x; fmul st,st(1)`). New reactor: the function's
  x87 operand orders (e.g. `steer += noise`) flip with its local-symbol count, so keep its declarations as they are.
- Lever (r), the shared X87Cross(o, a, b) with the output first, also helped Stage::FUN_00417540 (525 -> 501 lines,
  AnimCross removed) and RainEffect::Update (474 -> 439, plus lo/hi built in their initialisers -> 433; CROSS macro
  removed). On RasteriseObject the stores already matched.
- ParallelShadow::RasteriseObject: `t = (float)half - kTwo` (h no longer feeds t) memory-homes h like the original
  without volatile: 1371 -> 1372 bytes (= original), 758 -> 38 differing. Left: the At() push/lea position and
  the mesh / clear-pointer register pair.
- AIDriver 0x49f1f0 / 0x49d970: thin pass, no change.

## Iteration 138 (2026-12-13): Car::PhysicsStep exact (steered); near-miss pass

- Car::PhysicsStep 0x45bc20 EXACT (Opus, ~420 compiles, mostly scripted sweeps; 34 -> 0). Heavy, all tagged steering:
  the lead's rate/step temps, double k, `-(down + 0.0f)`; W5_LengthSq with `(float)(double)(x*x)` first (x, z, y at the
  speed2 site without moving the EH state-4 store) and W5_LengthSqN from named squares (normalise site); six unused
  initialised int locals (lever s).
  Lever (s) measured: only INITIALISED locals count (uninitialised declarations and reference aliases do not); type
  and position do not matter; in PhysicsStep the torque-add operand order cycles with the count with period 8. The
  squared-length term order did not follow the count: it follows how each component is read (a component read
  through a pointer/reference goes first).
- ParallelShadow::RasteriseObject: CROSS() macro replaced by X87Cross (byte-neutral, no asm macro left in the body).
  Its e1/e2 frame slots need one more counted e1 reference (a probe read gives the original slots); the mesh register
  and the At() push/lea position are still open (38 bytes).
- Poll (8 bytes), FUN_004b3470 (16; lead 6), MenuScreen2A8 0x42a210 (38): no change. Poll's back-edge order did not
  move with any single added local; MenuScreen's `and ecx,0xff` needs the GetCaps pointer live past the e4 store.

## Iteration 139 (2026-12-13): TriClosest4b exact; lever (s) sweeps inert elsewhere

- TriClosest4b 0x4b3800 EXACT (Opus, ~290 compiles). Natural: Eberly's own variables (separate det, t as fT, the
  test `s + t <= det`, tmp0/tmp1 for the `d + b` / `e + b` sums that used to reuse t) give t fewer counted references,
  so s ranks first and takes the dead 0x40 parameter slot (t takes 0x44, shared with tmp0: no new frame slot);
  `float inv = (float)(1.0 / det)`; fresh locals for each out partial sum (AddOut now takes the inputs by value).
  Steering (tagged): the two `s = 0` groups differ in their e >= 0 store order, and the three `t = 1` leaves use three
  bracketings of one sum; together they reproduce the original's tail merging.
- Lever (s) sweeps (N = 1..12 initialised unused locals, several positions) changed nothing in T_56b0b4::Poll,
  AIDriver::FUN_0049f1f0, FUN_004b3470 or MenuScreen2A8::FUN_0042a210: byte-identical output for every N.

## Iteration 140 (2026-12-13): six small-gap functions; no change

- No code merged; history lines only. Findings:
  - ParallelShadow::RasteriseObject (38): the e1/e2 slot order follows the counted-reference total, not lifetime
    (e1 +1 -> original; tie -> ours; e1 +2 / e2 +1 -> original). No code-free e1 reference exists in the body (no
    branch before e1 for lever o), so it looks unreachable without new code.
  - T_56b0b0::Update (60): steered lead at 2 bytes (one-use copies of m[3][c] in InvertRigid; left: the first y term's
    operand order), saved as leads/sound_update_499f80_2bytes.cpp.
  - SweepSphereEdge (83): `float t = 0.0f;` before dd makes the first ~25 instructions exact but schedules the t store
    early; the original has an instruction-free early node that shifts the schedule while t's store stays late.
  - ServiceMenu::Init (25), FUN_004ad1d0 (21): every spelling canonicalises to the same hunk; levers s/t inert.
  - FUN_004a7d30 (55): the original computes the FPU control word in one hand-written inline-asm block (2026-12-05
    finding); waits on the asm-counting question.

## Iteration 141 (2026-12-13): five targets; no change

- No code merged; history lines only. Findings:
  - T_56b0b0::Update (60; steered lead 2): the original's `fld m[1][2]` waits for the z/y translation stores but not
    for x or the m_position loads; ours always loads it right after the rep movs. A store fence on the y store
    (lever k) gets 9 bytes; read-barrier accessors 14-24. Pointer spellings drop real dependencies (VC6 alias quirk).
  - SkySampleBilinear (181): the original re-reads m->pitch / m->height instead of CSE-ing them (volatile reads ->
    40 lines from 49): suspect an aliasing store between the reads or a real member type; lead saved.
  - Car::LoadTextures (35), SlotMenu::Frame (223 bytes, one AppendChar `ptr + len` load-order hunk = the -2 gap),
    ReplayHeader::Load (27): no change; each is one scheduling/register hunk.

## Iteration 142 (2026-12-13): SkySampleBilinear exact (natural)

- SkySampleBilinear 0x4bbb30 (was +6 bytes, 181 differing): exact with plain C++. The four texel tests read
  `m->bits[row + (col >> 3)] & (1 << (col & 7))` directly instead of through p0/p1/b0/b1 locals; with the locals VC6
  kept pitch CSE'd in a register, spilled r0 and gave r1 eax. New lever (u): one-use pointer/mask locals can keep a
  member CSE'd that the original re-reads; write the indexing inline. Side finding: VC6 drops a load CSE across the
  int64 temp stores of a `(float)unsigned` conversion. Member-type check: `volatile int height, pitch` was worse.
- History lines only: SnowFall::InitParticles (15, all frame slots), PrintWide (9, slots), Stage::NearestCheckpoint (8,
  count register = this's edi), FUN_004a2270 (1, the count<=0 guard's jump target is the early !found epilogue),
  AIDriver::FUN_0049f1f0 (163; frame layout mapped, closest shape saved as leads/aidriver_49f1f0_k2.cpp).

## Iteration 143 (2026-12-13): Sky::Update 256 -> 92 bytes (natural); larger-gap pass

- Sky::Update 0x475eb0: P/A/B now built inside the layer loop after a `continue` for dim layers, so the EH state-13
  store moves into the loop as in the original; that one change also fixed the camera=esi/this=ebx swap and the
  `mov bl,0xd` placement. `Color color; color.value = ~0` puts the store after `test eax,eax` (ctor form: 99 bytes).
  The agent's `s *= y` slot reuse was rejected: plain `float ty` gives the same 92 bytes and fewer lines (32 vs 61).
  Left: color vs s slot tie, vw/vh and point/d ties, n.y operand order, two one-instruction x87 scheduling shifts.
- ModelFile::ReadBatch: `*p++ = t[k]` stores (natural): 92 -> 69 insdiff lines. The agent's `(unsigned)nverts`
  compares were rejected: the original uses jge (signed).
- History lines only: SweepQuery::Cast (a 2053-byte basin with ~300 lines exists but loses the size match),
  WindowRain/CarRain ctors (register-ranking hunks), ParallelShadow::Prepare (lever s dead here).

## Iteration 144 (2026-12-14): File::OpenArchiveEntry exact; five natural gains

- File::OpenArchiveEntry 0x4a5430 exact: single exit plus a second `return result;` closing the probe branch
  (fakematch-tagged); an exit inside ebx's live region makes VC6 save ebx in the prologue (one shared epilogue).
- MeshSetLoader::Load: loop test re-reads `frames` each iteration (no hoisted count): 1210 -> 1213 = original,
  788 -> 54 differing. The agent's in-loop one-use `nf` was dropped (identical output).
- RaceMode::FUN_0048b080: ternary `scored`, (*pp)-> reads in the row loop, `done` declared earlier: size closed
  (1422), 829 -> 772 differing, 274 -> 185 lines. An unreported one-use Player* local was removed at merge.
- Sky::Update: `Vec2 half(w * 0.5f, h * 0.5f)` (ctor before the EH state store, lever m): 92 -> 66, 32 -> 24 lines.
  The two "one x87 instruction early" hunks have separate causes. Leads: leads/sky_frame.py (frame offsets from /FAs),
  leads/sky_update_s1_steer.cpp (s *= y steer, 14 lines; color/s slot swap left).
- Car::UpdateWheelContact: inline surfaceType read (572 -> 569). Rejected: accumulated `comp` (changes float
  association; the original computes depth + ((dist + radius) - local.y)).
- FUN_004abf30: not merged (its line gain needed `total` dropped; the original computes total; bytes 772 -> 864).

## Iteration 145 (2026-12-14): Car::FUN_0045cc30 137 -> 88 lines (natural retype)

- Car::FUN_0045cc30 0x45cc30: file-local W7_Wheel pos/local/normal and W7_Car::hitNormal retyped from float
  triples to ScenePoint, with struct copies (`ScenePoint qp(w->local)`, `w->normal = v->hitNormal[i]`): VC6 then bases
  the wheel and normal induction pointers at .z like the original; `u.y -= v->rideHeight - rr` (member reload).
  3613 -> 3614 (3623), 1152 -> 838 differing, 137 -> 88 lines. Lead: UpdateWheelContact has the same .z-base symptom
  (its W6 hitNormal is float[4][3]); try the same retype there. The iteration-122 reload clamp on top reaches 3625
  (+2, 93 lines): only the sqrt tree then differs, and it flips with unrelated edits.
- ParallelShadow::ProjectMeshes: indexed stores plus one pointer advance: 1791 -> 1787 (1788), 1110 -> 1095.
- ShadowUpdater::Update: redundant (double) casts in atan2 dropped (304 -> 300 lines).
- MeshSetLoader::Load: a biased-pointer (v + 5, v[-4..0]) form with a redundant guard reaches 33 bytes and a one-use
  append temp 12; both steering, saved as leads, not merged.
- History lines only: FUN_004ac920 (loop-head pad / src-y slot swap), CityLight::Render (the -sn temp takes the dead
  device parameter slot; the original gives it a frame slot: the whole 8-byte gap).

## Iteration 146 (2026-12-14): five natural gains (UpdateWheelContact 569 -> 235, SceneSetup size closed)

- Car::UpdateWheelContact: W6 hitNormal as ScenePoint[4] + struct copy (.z-based IV), surface id read as
  c->wheelSurface[i] (reloaded after each store like the original), W6_Pair struct copy, &tyreMat[type], one
  `contact = 0` after the inner if/else (2 zero stores give immediates; 3 make VC6 hoist xor ecx), comp/compare use
  the x87 product hFrac * t (the original's `fld st(1)`), W6_Body::Depth() (only depth read; lever q):
  1119 -> 1138 (1144), 569 -> 235, 100 -> 62 lines. Steered 1144/115 lead saved. Rejected: split local.y sum.
- SceneSetup::FUN_004137c0: size/loc copied field-wise from the config references (`ConfigVector2 size =
  { s2.values[0], s2.values[1] }`): size closed (2914), 1438 -> 250 differing. Replaces the old copy-ctor steers.
- StageScene::LoadEffect: typed ConfigVector2 field copies (de-pun): 1278 -> 1246. Rejected again: plain ifs in the
  name cascade (the original jumps to the join after a match) and the MatNameView double read (pun view).
- AIDriver::FUN_0049d970: `Vec3 vel2 = *(Vec3*)body->velocity` (file idiom): 1309 -> 1287.
- ColModel::ColModel: triOk[i] instead of a cursor: 1268 -> 1242. ConvertImageFormat: rowBytes before h (-2 bytes).

## Iteration 147 (2026-12-14): StageGrid::FillCells typed (2090 -> 1694); SceneSetup 250 -> 213

- StageGrid::FillCells 0x40f390: `ch` before `cw`, float literals instead of DAT_ constants (the original loads
  diag first), typed SceneNode reads, the five cell lists through StageIntVec::Size()/first[i] via a file-local
  CellLists view, loop 2's `Vec3Slot p` scoped to the `!= 2` arm (no EH -1 store in the else arm, as the original):
  2367 -> 2349 (2340), 2090 -> 1694 differing, 771 -> 644 lines. Left: register ranks in the list loops, frame 0x7c
  vs 0x78, else-arm c/n placement.
- SceneSetup::FUN_004137c0: 0x76c/0x74c tail stores later (plain independent stores): 250 -> 213.
- GameG8::FUN_00433bc0: `while (state < limit)` loop test at the top: 1355 -> 1297.
- FUN_004ab910: ++s in the for-increment for cases 1/2, g before b|=b>>5: 155 -> 145 lines. Every remaining hunk is the
  original's zero register (ebp) from just after PoolAlloc.
- History lines only: ViewManager::FUN_00456b10, U40A850Body::FUN_0041fc60.

## Iteration 148 (2026-12-14): Car::ProcessContacts size closed, 1692 -> 365

- Car::ProcessContacts 0x459910: file-local HitVec gets a component-wise copy ctor and operator-; HitRec::pos/dir
  become HitVec (the record cursor moves to pos.z as in the original); `HitVec d = wp - r->pos` distances, front zone
  `HitVec p` with p.y = 0 (the original's fchs is 0 - pos.y), rear zone reads body->f0a4 through the body local,
  HitWheel::Brake()/Steer() at every read (lever q): 3708 -> 3722 = original, 1692 -> 365 differing. A rear-zone k
  re-association was reverted at merge. Lead: VC6 bases a strength-reduced cursor on the second address the loop body
  references (statement order of x/y/z moves it).
- AIDriver::FUN_0049e3d0: `double width` (the original keeps width on the FPU): 3573 -> 3586 (3592), 1667 -> 1526.
  Rejected: an accumulated unk34 local (operand-order steer).
- RainEffect::Update: camera->forward reads in eyeDot (3268 -> 3274, 263 -> 259 lines). Rejected: crossing straight
  into s->axisA (drops a temp + copy the original likely has; size moved 24 bytes away).
- History only: StageGrid::Build (add eax,-4 vs sub eax,4 at GridInsert), U40A850Prop::Fn (pun drag form rejected),
  ColBody::Collide (asymmetric e1 hoist rejected).

## Iteration 149 (2026-12-14): Car::ProcessContacts 365 -> 344; RespBody::Respond size closed

- Car::ProcessContacts 0x459910: rear zone through `const HitVec& p = r->pos` (cursor based on pos.x as the
  original), wheel-2 k split at the same association, `wp` copy before the Steer() read, HitBody/HitPart::Mesh(i)
  accessors: 365 -> 344. Rejected at merge: one `mesh` variable reused for body/trunk/hood (slot sharing, 322).
- RespBody::Respond 0x41ef60: posS/negS declared after limit/c: 3295 -> 3319 = original, 2721 -> 2696.
- History only: Wheel::UpdateForces (chain folding moved size away), Stage::FUN_00417540 (~38 compiles, no gain),
  Car::UpdateWheelContact (steered lead 1144/104 at scratchpad leads/steered_UpdateWheelContact_104.cpp),
  AIDriver::FUN_0049c130 (steered lead with one-use double temps and a SetD helper, 539 -> 502 lines).

## Iteration 150 (2026-12-14): U40A850Body::FUN_0041d7d0 size gap -104 -> -5

- U40A850Body::FUN_0041d7d0 0x41d7d0: contact velocity copied as floats then scaled in place through a file-local
  `Scale(Vec3&, float)` (the original stores v and multiplies from memory), c1 puns to plain float copies, c1
  record order tri/pt/n/v like c2, typed mat/pos Transform arguments, Mask() in VertMask's two-return form with
  `c = M0; c &= M1; c &= M2` (one c slot and the original's `and` test): 5917 -> 6016 (6021), 1212 -> 923 lines.
  Lead: passing &ntris to a real call makes both cull loops count up and reload ntris like the original, so the
  original's ntris looks address-taken.
- AIDriver::FUN_0049ffa0: ownFwd/otherFwd copied field by field from Forward(): 1142 -> 1146 (1149), 90 -> 72 lines.
- StageSoundLoader::LoadSoundFiles: `NpfRec* r = recs + i` (5 uses) removes the +0x20 base bias: 985 -> 812.
- History/leads only: Car::FUN_004581f0 (one-use ExtendFirst helper rejected; 67 and a volatile 45 lead saved),
  TraceNodeSweep, std::operator+ (no compiles: emission-order effect, see history).

## Iteration 151 (2026-12-14): Stage::Stage 1404 -> 908 lines; U40A850Body::FUN_0041d7d0 4780 -> 3697

- Stage::Stage 0x40c9b0: loading loops as `for (...; i++)` with `Progress(..., i + 1, ...)` (increment-then-store
  after the call; mf1.v38 loop now identical), one shared `i++` after the parts-loop if/else chain, typed pointer
  vector views (StSignVec/StObjVec/StEntryVec, all the folded insert at 0x4bc680) so pushes go by reference from the
  value's own slot, `n < VEC(0x38).size()` top-tested loops, SceneNode::flags for lodMask, `StAiPath* path` local,
  unk0/stageCount stores; StageLightVector + its alternatename removed (VEC(0x68).PushBack): 8628 -> 8636 (8656),
  5250 -> 5199, 1404 -> 908 lines. Lead: sky loop as `for (int obj = 0; ...; obj++)` gives 4950 differing / 994 lines.
- U40A850Body::FUN_0041d7d0: plane d as accumulated x, z, y sums in all six planes (the original's grouping), `CTri*
  A = head` declared after v1: 6016 -> 6018 (6021), 4780 -> 3697, 923 -> 810 lines. Lead: the original's ntris
  behaves address-taken (a dead `if (0) Probe(&ntris)` reproduces the cull loops; 621 lines, saved as a lead).
- ShadowUpdater::Update: mesh loop walks an iterator next to `i` (begin loaded before the clip scaling as the
  original): 1109 -> 1098. Rejected: angle written back into z (slot reuse).
- History only: CarRain::CarRain, FUN_004ac920 (the +5 is one y-loop edi restore), Screen1378::Slot3.

## Iteration 152 (2026-12-14): Stage::Stage gap -20 -> -6, 908 -> 617 lines

- Stage::Stage 0x40c9b0: SetStart(StStart&, x, y, z) for the 7 start positions, StPathLate's _Tidy stores in
  res/len/ptr order, ScenePoint copies for the sign/checkpoint positions, an StMix(const int*) constructor (EH
  state store after the copies), the grid block on the typed stage.h members (vec164/vec170/vec188/unk194/unk198),
  appends through std::char_traits<char>::length/copy/assign as <xstring> does: 8636 -> 8650 (8656), 5199 -> 5131,
  908 -> 617 lines, frame 0x258 = original.
- Car::FUN_0045cc30: Erase(q->first, q->last) through q, query bounds stored in struct order: 838 -> 824.
- CarObject::CarObject: parameter copies reordered (VC6 emits a group of independent stores last-first; the
  original's f/g/c and e/d loads now match): 8636 -> 8622.
- History only: WindowRain::WindowRain, CityLight::Render, ParallelShadow::Prepare (plane-0 operand ranking lead:
  reference counts of DAT_00509500 vs c).

## Iteration 153 (2026-12-14): Stage::Stage 5131 -> 4909, frame layout identical; ColModel 1242 -> 761

- Stage::Stage 0x40c9b0: `char num[6]` (an 8-byte array is 8-aligned and left a hole; the frame layout now matches),
  objects/parts loops read the element as `SceneNode* node` with `void* p = node` as the pushed handle (the original
  keeps the node in edi across new/ctor/Show; an address-taken p is reloaded after calls), parts loop with the
  `== 1` push first and one trailing i++ (its push cross-jumps into the plain-object push as in the original):
  8650 -> 8647 (8656), 5131 -> 4909. Rejected at merge: collision-object `void* m` with casts at every use.
- ColModel::ColModel: prefix sums through remap[i] (no cur pointer), first allocation sized by the nVerts member:
  2389 -> 2380 (2386), 1242 -> 761.
- ViewManager::FUN_00456b10: zone fov clamp as one store after the if/else: 1259 -> 1252.
- U40A850Body::FUN_0041fc60: the sibling's Scale(ScenePoint&, float), `const float* ip = c->imp` (6 reads): 392 -> 377 lines.
- RaceSession::FUN_00493650: three raw fld/fistp asm blocks -> the existing FloatToInt helper (byte-identical; no
  asm left in the body). Lead: the this/view slot swap comes from the exits' extra `view = -1` references.
- History only: ConvertImageFormat.

## Iteration 154 (2026-12-14): FUN_004abf30 size closed; three agents cut off by the usage limit

- FUN_004abf30: both RLE branches read width before height, the type-9 branch reads img->stride like type 10
  (no stride local): 2030 -> 2034 = original, 772 -> 478.
- StageScene::LoadEffect: MatName as `if (!n) n = default; return n;`, river1's m[0]/m[1] stores after the tail
  stores (independent plain stores): 431 -> 412 lines, 1246 -> 1245.
- ColModel::ColModel: typed t[k].v[0..2] / tr->n[1] = 1.0f instead of raw int offsets (byte-identical).
- Stage::Stage, SweepQuery::Cast, ModelFile::ReadBatch: agents stopped at the weekly usage limit; their partial
  edits were measured and not kept (Stage size 8647 -> 8633 away from 8656; Cast 470 -> 466 only by re-associating a
  dot product without evidence; ReadBatch 626 -> 619 with a count-down loop and p[-3] reads).
- tools/vc6.sh: from inside a distrobox without Wine (the desktop app's `claude` box), hop to the host with
  distrobox-host-exec and enter rt-vc6.

## Iteration 155 (2026-12-14): ReadBatch to 1 byte of the original size; the original's own asm is kept

- Decision (2026-12-14, the user asked for the most accurate, research-useful decompilation and left the open questions
  to me): assembly the original developers wrote by hand stays assembly. Tag `// asm-kept: <evidence>` above the
  `#define` or `// FUNCTION:` marker; progress.py counts those functions as "C++ around the original's own inline
  assembly (kept)" (29), apart from "inline assembly (to convert)" (3: md5 _emit 0x47fd00, static-init stubs
  0x48f100/0x48f120). Rule written into AGENTS.md. Tagged: the 27 x87 transform/cross macros, ViewObject's cross,
  Get/SetFpuControlWord (fstcw/fldcw), Timer::GetCycles (rdtsc), the DirectInput8Create import thunk.
- outOfMemory (0x50216c): one data object, so no second file-local static in unk_4ab910.cpp (it would be a different
  object). Merging unk_4aaca0.cpp with unk_4ab910.cpp would be the accurate form only if they are one original TU;
  FUN_004ab910 changing size under the static argues against it. Left open as a lead.
- ModelFile::ReadBatch: the triangle record read into a class temp (`TriBuf`, empty ctor/dtor like TmpN). Evidence:
  the original's unwind map has a second destructible local (state 3, parent = the record temp's state 2).
  954 -> 969 bytes (original 970), 626 -> 455; the file/ntris ebx/ebp swap remains.
- SweepQuery::Cast: the x-first dot product spelling makes VC6 emit the original's z-first load order. 470 -> 466.
  Remaining: `first` weighs more than this/begin/org in the register ranking.
- AIDriver 0x49d970: u2 as one expression, 2612 -> 2616 (original 2631). The size gap is the two folded y*y terms;
  only an int pun on one path brings them back (steering).
- U40A850Body 0x41d7d0, MeshSetLoader::Load: no gain (no real address-taking source for ntris; idx/s slot tie).

## Iteration 156 (2026-12-14): five exact through the asm-kept rule

- Mat4::Mul, Mat4Local::Multiply, SceneTransform::Multiply, PtRot::Rot (unk_4b5140.cpp) and FUN_004a7d30 (winmain.cpp)
  EXACT as the original's own inline assembly (`// asm-kept:` with evidence: asm-body frame `push ecx; mov [ebp-4],ecx`,
  dec/jne row loops, fxch/faddp st(5) schedules; fstcw/fldcw). FUN_004a7d30 also needed its real return type,
  `unsigned short` (header; the original returns the 16-bit word in ax).
- Research finding: PtRot::Rot's original asm does `lea edx, mat` on its pointer parameter, so it multiplies by the
  stack words at the parameter's address, not by the matrix. The only caller (0x41bab0) pushes a pointer, so this is a
  bug in the shipped game, kept as written and documented at the function.
- Scan for more whole-body asm in the remaining NONMATCHING originals: none (the asm-body frame occurs only in these
  four); x87 st(5) blocks inside the others already use the shared helpers.
- AIDriver 0x49c130: AiSpline::SetD (t^2 held as a double over two stores), double dA, d1s/d2s summed z,y,x (the
  original's load order): 3838 -> 3850 of 3877, 3151 -> 2728. One-use widening copies (pz, qy, qz) reach 3872 but are
  steering (lead saved).
- Rejected: StageGrid::FillCells arm swap (inverts the original's block layout), TraceNodeSweep's mixed RAD/nf spelling.

## Iteration 157 (2026-12-14): MD5Transform is real C

- MD5Transform 0x47fd00 (GameSpy md5c.c): the 2250-byte `_emit` transcription replaced by the plain RFC 1321 body
  (Decode, 64 FF/GG/HH/II rounds, MD5_memset); byte-exact on the first compile. Renamed from FUN_0047fd00. The earlier
  note that the RFC body "compiled differently" no longer holds (the helpers are the real Decode / MD5_memset).
  Inline assembly left to convert: 2 compiler-generated static-init stubs (37 bytes).
- Rejected: std::operator+ 0x408fd0 made exact by a phantom template with a catch handler emitted before it (code with
  no counterpart in the game, as TH/MakeTH before); ProjectMeshes f++ cursor (reverses evidence-backed indexed f,
  second mesh index, insdiff worse; the agent's rename had also rewritten a history line, restored).
- No gain: Sky::Update (66), T_56b0b0::Update (60; steered 2-byte lead saved).

## Iteration 158 (2026-12-14): no inline assembly left to convert

- Static-init stubs 0x48f100/0x48f120 are now compiler output: the module-end guard + atexit pair of
  std::ctype<unsigned short>::id (empty dtor 0x402c90). unk_4856e0.cpp wrapped all of <string> in
  `#define private public`, which suppressed that instantiation; limiting the hack to <xstring> and including
  <string> normally brings the pair back (`typedef void Generated_...` markers, SYMBOL _$E91/_$E90).
  src/static_init_stubs.cpp is gone (contents in analysis/history/static_init_stubs.md). progress.py: inline
  assembly to convert = 0; the only asm left is the original's own (asm-kept).
- Natural gains: AIDriver 0x49ffa0 ownFwd copied x,z,y as the original (524 -> 520); Wheel::UpdateForces re-homes
  `matrix` before each asm block like the original (2853 -> 2821); LoadSoundFiles header read into a
  `struct { int magic, ver; }` (812 -> 807).
- Rejected: one-use `double zz/yy/xx` widening copies in UpdateForces (would reach 3553 / 2589; lead saved).
- No gain: FUN_004ac920 (+5 = loop-head edi restore placement).

## Iteration 159 (2026-12-14): one earlier acceptance reverted

- AIDriver 0x49c130: AiSpline::SetD (accepted in iteration 156) REVERTED. The 0x49e3d0 pass showed the original's
  spline stores there are exactly the plain Set sequence and SetD makes every site worse, so the original had one
  Set; a double twin used in one function is a context steer. 0x49c130 back to 3838 / 3153 (double dA and the z,y,x
  sums kept). Lesson: a helper twin that differs only in intermediate width needs evidence from EVERY caller.
- RespBody::Respond: q.y/q.z as one-expression sums (same grouping as the chain, original load order), arm copy
  before the force add: 2696 -> 2695, insdiff 341 -> 337 (agent count incl. headers).
- Rejected: ViewManager 0x456b10 row2 written through two spellings (matrix[9]/[10] vs row2[]).
- FUN_004ab910: allocation size read from img->width*img->height (original load order) and indexed s[x] source reads
  in cases 2/4/6/7 instead of a walking cursor: 1548 -> 1556 = original (1524 code + 32-byte switch table; the
  functions.csv size 1523 omits the table), 1304 -> 53 differing, insdiff 145 -> 8. Left: Out-of-memory string pointer
  edi/esi swap and two epilogue reload orders.
- No gain: CarRain::CarRain, AIDriver 0x49e3d0.

## Iteration 160 (2026-12-14): the image module is one TU

- src/unk_4aaca0.cpp now holds the former unk_4aaca0.cpp + unk_4ab010.cpp + unk_4ab910.cpp (0x4aaca0..0x4ac9xx).
  Evidence: the pointer variable 0x50216c ("Out of memory") is referenced only from this range, and the TU's .data
  block is one literal pool (0x50216c ptr, "Bugbear Entertainment Ltd. " for FUN_004ac730, "Out of memory",
  "Bitmap not loaded", "Trying to downsample..." used at 0x4ad02e in src/unk_4acd60.cpp: that file may belong to the
  same TU, untested). The plain merge is byte-identical; with the single `static const char* outOfMemory` everywhere
  FUN_004ab910 53 -> 51 (string-pointer edi/esi swap gone), FUN_004abf30 478 -> 474, ConvertImageFormat 335 -> 331
  lines. Resolves the outOfMemory question from iteration 85/155. Lesson: when a fix needs a file-static that another
  file already defines, test whether the files are one original TU (shared data block, references confined to the range).
- U40A850Prop::Fn: do/while under the existing guard with the bound re-read through `list->` (original's single guard
  Size call, this=esi/list=edi): 1667 -> 1657, size 2090 -> 2074 (further from 2098; the for-guard was padding).
- Rejected: WindowRain accumulator spelling of u1/v1 (steering, lever c).
- No gain: CityLight::Render, CarObject::CarObject.

## Iteration 161 (2026-12-14)

- Image TU extended: Downsample 0x4acd60 (uses the pool string 0x5021b4) and Blit 0x4ad110 moved into
  src/unk_4aaca0.cpp; FUN_004ad1d0 (OBB test called from game code, contiguity only) stays in src/unk_4acd60.cpp with
  PrintWrapped. Bytes identical.
- Natural gains: Screen1378::Slot3 C4_AppendEos written like std::string::append (Grow/Eos on len + length):
  size 4955 -> 5008 of 5003, insdiff 885 -> 787; Stage 0x417540 sph declared at first use + AnimVec(x,y,z) ctor for
  `down` (EH state order as the original): insdiff 501 -> 469; ShadowUpdater uu/vv temps folded (1098 -> 1096).
- Rejected: RaceSession first/startPending hoist (the original keeps them in each arm).
- From now on rounds are 3 Sonnet agents (~25 compiles), paced by the 5-hour usage window (user request).

## Iteration 162 (2026-12-14)

- 3 Sonnet (smaller rounds, token pacing): RainEffect::Update, ColBody::Collide, ConvertImageFormat: no gains, history
  lines only. ConvertImageFormat: the FUN_004ab910 levers (indexed reads, direct width*height) do not transfer; the
  open lead is the ebx/ebp zero/src register swap (reference-count rank).

## Iteration 163 (2026-12-14)

- SweepSphereEdge: per-field `e.x -= va.x; ...` after the member-wise copy (one spelling for the block, the
  original's per-field shape): 83 -> 77, size exact. AIDriver 0x49ffa0, LoadSoundFiles: no gains (history lines);
  LoadSoundFiles' open leads all need a new technique (single dtor tail with f/f2 in separate slots).

## Iteration 164 (2026-12-14): TU boundary audit

- Scripted scan of absolute .text references into .rdata/.data/.bss mapped to src files: 75 objects referenced only
  from 2-4 adjacent files; only mutable .data/.bss objects exclusive to a range count as evidence (literals and float
  constants are pooled). Merged: unk_4ba440 + unk_4bb260 + unk_4bb3a0 -> src/unk_4ba440.cpp (0x581de8 SegmentInfoGlobal,
  0x581e20/24/28 referenced only from 0x4bb231..0x4bb97f; now file-statics). Bytes identical (TraceNodeSweep 917).
- Font TU (model_triangle_cache 0x4a9520.. + text_renderer_name_tag + unk_4aa430 + PrintWrapped): good evidence (.bss
  text buffers 0x579bd8/0x579fd8/0x57a7d8 exclusive to 0x4a974b..0x4aa44d), but the merge needs the full-layout defines,
  under which the exact DrawNameTagWide 0x4a9b40 regresses to 34 (lineH movzx/int temp slot). Not merged; lead: re-match
  DrawNameTagWide under the full layout, then merge (saved: scratchpad leads/font_tu_merge_rejected.cpp).
- std::operator+ 0x408fd0: the string COMDATs 0x408a60..0x409670 have no catch handler and all are first called from
  config.cpp, so no TU boundary explains its cloned epilogue.
- No gain: ServiceMenu::Init.

## Iteration 165 (2026-12-14): the font module is one TU

- src/unk_4aa430.cpp now holds the whole font module: the font block of model_triangle_cache.cpp (0x4a9520 ..
  PrintWide 0x4a97f0), all of text_renderer_name_tag.cpp (removed), the old unk_4aa430.cpp and PrintWrapped (from
  unk_4acd60.cpp). Evidence: the .bss text buffers 0x579bd8/0x579fd8/0x57a7d8 are referenced only from
  0x4a974b..0x4aa44d; now file-statics. The TU needs the full-layout defines; under SPRITE_EH_LAYOUT `Sprite::unk60`
  is a SpriteColor whose operator float* moved DrawNameTagWide's movzx/int temp: writing `sprite.unk60.v[i]` keeps it
  exact. All 63 functions of the three files exact as before; PrintWide 9, FUN_004ad1d0 21 unchanged.

## Iteration 166 (2026-12-14)

- In the merged TUs: TraceNodeSweep now uses the shared Xform (the TraceXform copy was byte-identical); PrintWide's 9
  bytes are frame-slot ranks only, unaffected by the TU. No byte changes.

## Iteration 167 (2026-12-14): TU audit part 2 (interleave evidence)

- Strongest TU evidence: interleaving. When the original places one of our files' functions between another file's
  functions, both are one object file (the linker keeps an object's code together). Backed by mutable .data/.bss
  objects (stores or `_$E` initialisers) referenced only from the combined range. Tools: tools/tu/ (merge, `_$E`
  renumbering by exact bytes, comment multiset check).
- Merged, all byte-neutral (full match identical apart from `_$E` names; reloccheck 0 definite):
  - src/winmain.cpp <- winmain_preinit, winmain_helper, winmain, winmain_setup, winmain_cleanup, winmain_init. The
    preamble (extra includes, initialiser globals) sits before FUN_004a3060, not at the top: FUN_004a2440 (symbol-table
    reactor) flips with more declarations before it. Globals stay extern in rallytrophy.h for the same reason.
  - src/unk_409690.cpp <- unk_409690, unk_4097a0, unk_40a7b0, unk_40a850, unk_40b560; HudVec2 globals 0x5083d0..dc and
    the uv table 0x5082d0 are file-statics (externs removed from include/hud_layout.h).
  - src/unk_40c280.cpp <- unk_40c280, unk_40c830, unk_40c9b0, unk_40ebc0, unk_40f390, unk_410720 (the Stage module);
    the seven LoadSpan globals 0x508460..0x508494 are file-statics (include/load_progress.h); three RoundF copies -> one.
  - src/unk_404ba0.cpp <- unk_404ba0, unk_402d70, unk_403270 (replay/language arrays as real std::string arrays).
- Not merged: language.cpp into unk_404ba0 (FUN_00404d50 -> 70 differing); config.cpp shares reader-state objects
  0x507e7c/80/84 and 0x508284/88/8c with language (solid evidence, untested). Other interleave clusters seen, untested:
  41c390..41fc60 (5 files), 414fe0+415370, 416240+416260, 416f30+417540, 419f00/419f30/41a890, 4af950+4af960, input.
- No gain: MenuScreen2A8 0x42a210 (all ideas recorded).

## Iteration 168 (2026-12-14): TU audit part 3

- Merged by interleave (byte-neutral; full match identical apart from names, reloccheck 0 definite):
  unk_414fe0 <- unk_415370; unk_416240 <- unk_416260; unk_416f30 <- unk_417540; unk_41c390 <- unk_41ca70, unk_41ef60,
  unk_41fc60 (one Xform/CrossAsm each); unk_419f00 <- unk_419f30, unk_41a890 (the two ColModel ctors now carry SYMBOL
  lines); unk_4af950 <- unk_4af960; input.cpp <- input_mouse, input_static_init, input_deque (`#pragma inline_depth()`
  restored after the key queue, `_$E` anchors rebound; renum.py picked a look-alike stub once: reloccheck caught it).
- config.cpp <- language.cpp by shared mutable reader state 0x507e7c/80/84 and 0x508284/88/8c (only these two files);
  include/statement_reader.h removed. 0x507e7c/80 are file-statics; the other four stay extern in rallytrophy.h because
  removing them flips StageConfigLoader::LoadConfig (declaration-count reactor). std::operator+ unchanged (48).
- Left: unk_41d7d0 belongs to the 0x41c390 TU (enclosed by it) but its header defines CTri/Plane/CContact differently
  from unk_41ca70.h: needs one collision-type unification across unk_41ca70.h, unk_41d7d0.h, unk_418b90.h, unk_4b2530.h
  (the latter already aliases CTri). unk_4b7390.cpp: ClearKeys/0x4b73b0 belong to the input TU, the rest (Timer, strings,
  registry) is probably another TU: needs a split.

## Iteration 169 (2026-12-14): interleave scan over the whole map; collision types unified

- tools/tu/interleave_scan.py: every A..B..A run of src files in address order. After this round the only interleaves
  left are linker-placed template instances (0x414490 List<RenderDevice*>::RemoveNode, 0x4aecf0 AddTail), the folded
  empty ctor 0x490ad0 and the import thunk 0x4a4b06: not TU evidence.
- Merged / moved (byte-neutral; full match identical, reloccheck 0 definite):
  - unk_4018f0 <- unk_401cf0 (MeshSetLoader::Load between 0x401c30 and MeshSet::Interp 0x4021b0).
  - unk_41c390 <- unk_41d7d0 after unifying the collision types: CTri/CHit(ex CContact)/CPlane(ex Plane) defined once in
    include/unk_41ca70.h; unk_41d7d0.h includes it; the dead `#define CTri BodyCollisionTriangle` in unk_4b2530.h removed.
  - sound.cpp <- sound_ctor, _generated, _load_sample, _play, _play3d, _queue_speech, _release_sample, _update
    (sound_dtor.cpp stays: it needs SOUND_DEVICELIST_TWIN, a layout the other sound code cannot share).
  - file.cpp <- file_archive, file_reset; unk_481390 <- qsort_comparator (ComparePlayersTotal).
  - Splits: FUN_004a7d30 winmain.cpp -> model_triangle_cache.cpp (writes the x87 control-word globals 0x577bc0/c4 that
    only 0x4a7da0 reads; now file-statics there); TriangleCircumcircle::Calculate 0x4b4cd0 mesh_triangle_cache ->
    scene_sphere.cpp (struct now in include/scene_object.h); ClearKeys/0x4b73b0 unk_4b7390 -> input.cpp (key state).
- Next TU lead without interleave: unk_441370 + unk_445e80 (adjacent, 12 mutable objects shared by nobody else).
  Weaker: unk_4243b0/unk_458700 (4), unk_411170/unk_4303e0 (3).

## Iteration 170 (2026-12-14)

- sound.cpp <- sound_dtor.cpp (committed, then reverted in the same iteration): removing the SOUND_DEVICELIST_TWIN
  layout twin works for every sound.h user (DeviceList : std::vector<DeviceInfo> with a destructor body, an empty
  inline hook: VC6 then keeps ~vector's _Destroy out of line, 0x403130, as the original), but the extra declarations
  reach rallytrophy.h and flip SnowFall::SnowFall 0x474c50 (4 bytes, the known declaration-count reactor). Reverted.
  Retry with unk_474c50.cpp in the acceptance set (keep the declaration count reached through rallytrophy.h equal).
- unk_441370 + unk_445e80 are TWO TUs: the 12 "shared objects" are pooled string literals, and the range holds two
  ctype<wchar_t>::id initialiser pairs (one per TU). New check in tools/tu/README.md. The weaker pairs
  (unk_4243b0/unk_458700, unk_411170/unk_4303e0) are module-to-module globals, not TUs.

## Iteration 171 (2026-12-14): what the SnowFall reactor counts

- Measured with SnowFall::SnowFall 0x474c50 as the probe, adding items to include/sound.h (reached via rallytrophy.h):
  any new class/struct DEFINITION flips it (even an empty `struct ZZ {}`; two flip it like one); forward declarations
  do not; removing 1-4 prototypes or moving a struct out does not rebalance it; a template definition alone does not,
  but a new instantiation or a member function with pointer parameters reached from the header does; a hook member
  added to an existing class flips it. So the reactor tracks type/instantiation definitions, not prototype counts.
- Consequence for sound_dtor.cpp: its out-of-line `_Destroy` needs a third inline level (~T_56b0b0 -> ~DeviceList ->
  ~vector -> _Destroy) that must be a class: any such definition visible in sound.h flips SnowFall. T_56b0b0 deriving
  from std::vector<DeviceInfo> keeps SnowFall but inlines _Destroy (502 vs 524). The twin stays for now; the remaining
  route is fixing SnowFall's own sensitivity in unk_474c50.cpp.
- TU boundary map (tools/tu/boundary_map.py): 157 ctype<wchar_t>::id guard/atexit pairs in .text (25-byte guard on
  the shared guard byte 0x5826d5 + 12-byte atexit at +0x20), one per TU that includes the stream/locale headers, at the
  END of that TU's code. Many pairs have no marker in our src (e.g. 0x403160, 0x40c4f0), so a merge across them is
  invisible to match.py. Splits done (byte-neutral): unk_4b5140 | unk_4b5360 (pair 0x4b5320), unk_4b7390 |
  unk_4b7670 (pair 0x4b7640).
- CONTRADICTION to resolve next: merged files whose range contains pairs (i.e. several original TUs): unk_404ba0 (4:
  0x403160, 0x4031f0, 0x403c60, 0x404c40), config (2: 0x4053b0, 0x409640), unk_409690 (3), unk_40c280 (3, all in its
  head 0x40c280..0x40c790; the Stage body 0x40c790..0x4110c0 is pair-free and shares a segment with unk_411170,
  unk_4137c0, unk_414330, unk_414750), input (2), winmain (2: 0x4a19b0, 0x4a4a80), unk_4ba440 (4), unk_4aa430 (1:
  0x4aac20), unk_419f00 (1: 0x41b7c0). Interleave can come from COMDAT (inline/template) functions the linker places
  anywhere, so interleave of such functions is not TU evidence; the pair map is stronger. Each case needs: which
  functions are COMDAT-able (inline members, templates, compiler-generated), then split at the pairs.

## Iteration 172 (2026-12-14): the pair map resolves the iteration 167-168 merges (low addresses)

- The ctype<wchar_t>::id pairs inside four merged files show they held 5 / 2 / 4 / 4 original TUs. Cut at the pairs, every function sits
  in the segment of its address neighbours (no function-level interleave survives), so the interleave evidence of 167-168 was the old
  per-file split cutting across TUs, not TU evidence. Splits (byte-neutral; full match MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE
  FAILED 0, reloccheck 0 definite in MATCH, renum.py picks unchanged):
  - unk_404ba0 -> unk_402c90 (HashMap + std::_Destroy/_Construct instances 0x403130/0x403140, pair 0x403160), unk_403190 (zeroed table ctor,
    pair 0x4031f0), unk_403230 (loading screen + string::append 0x403ba0, pair 0x403c60), unk_403c90 (replay code + string::assign 0x404ba0,
    pair 0x404c40); the shared PathText/NetRace/TextRenderer declarations are in include/loading_replay.h (not reached via rallytrophy.h).
  - language.cpp (0x404c80..0x4053a0, pair 0x4053b0) is its own TU again and owns the two std::string arrays 0x507d00/0x507bc0 with
    their _$E stubs. The arrays must be defined AFTER the functions: defined before FUN_00404d50 they flip it (ebp/ebx, 70 differing, the
    iteration 167 finding), although the exe lays the stubs before the language code. config.cpp (0x4053e0.., pair 0x409640) starts with
    the statement reader the old language.cpp wrongly held (0x4053e0..0x4054f0), so the "reader state shared with language" evidence of
    iteration 168 was void: 0x507e7c/80 and 0x508284/88/8c are referenced only from config. The ConfigEntry constructor 0x409670 sits after
    config's pair: an inline (COMDAT) function, kept in config.cpp.
  - unk_409690 -> unk_409690 (string holders, Bink; pair 0x40a600), unk_40a640 (SceneXform, owner sync, U40A850Prop::Fn; pair 0x40b090),
    unk_40b0c0 (Vec3 operator*, the HudVec2 globals 0x5083d0..dc / uv table 0x5082d0 as file-statics, TrailQueue; pair 0x40b8a0),
    unk_40b8d0 (TimedLists + the vector<int>::insert 0x40c280 and vector<TimedEntry> _Ucopy/_Ufill/_Construct 0x40c430..0x40c4a0, template COMDATs
    of that TU that the old unk_40c280 held; pair 0x40c4c0). unk_40c280 -> unk_40b8d0 | unk_40c520 (StageLoader ctor/dtor) | unk_40c6f0
    (SampleHolder) | unk_40c790 (the Stage body 0x40c790..0x4110c0 with the LoadSpan file-statics).
- Stage-body segment 0x40c771..0x4147e0 (unk_40c790, unk_411170, unk_4137c0, unk_414330, unk_414750 head): NOT shown to be one TU. A pair only
  marks the end of a stream-including TU; pair-less TUs can share a segment. unk_40c790/unk_411170/unk_4137c0/unk_414750 share no mutable global
  and no type header; only unk_414330 ties to unk_40c790 (unk_414330.h included, DAT_004e1344 pooled literal). Left unmerged.
- Lesson: before merging by interleave or shared data, cut the candidate range with tools/tu/boundary_map.py; a pair inside the range
  means several TUs, and the shared state is then a module-to-module global.

## Iteration 172 (2026-12-14): contradictions resolved at the pair boundaries (input, winmain, unk_4ba440, font/image, 419f00)

- Rule used: cut every merged file at the ctype<wchar_t>::id pairs. The interleave that justified the merges was caused by
  linker-placed static-initialiser stubs (`_$E`, they sit at the START of their TU's range, right after the previous TU's
  pair) and COMDAT-able members (deleting destructors, inline ctors); real out-of-line functions follow their segment.
- src/winmain.cpp -> winmain_preinit.cpp (0x4a1760..0x4a19b0: the Zeroed403190/ScenePoint/ParticlePool initialisers, FUN_004a1820,
  FUN_004a18d0; pair 0x4a19b0), winmain.cpp (0x4a19f0..0x4a49b0, pair 0x4a4a80: iostream Init statics + g_displayAdapters + WinMain..),
  winmain_init.cpp (0x4a4ae0, after the empty pair 0x4a4ab0; same segment as file.cpp/import_thunks.cpp, lead: probably that TU's head).
  FUN_004a2440 (declaration-count reactor) stays exact when the TU's preamble (iostream, AdapterArray, `_$E` anchors) sits before
  FUN_004a1ad0 and the old extra includes (scene_object.h, ...) are dropped from winmain.cpp; with the preamble before
  FUN_004a3060 and FUN_004a1820/18d0 gone it flipped.
- src/input.cpp -> input_mouse.cpp (0x4b6ac0..0x4b6d60, pair 0x4b6d90) + input.cpp (keyboard, 0x4b6dc0..0x4b73f0 and the deque dtor 0x4b7490, a
  COMDAT placed after pair 0x4b7460). The `_$E` anchors at 0x4b6dc0..0x4b6e00 are the keyboard TU's.
- src/unk_4ba440.cpp -> five TUs: unk_4ba440 (ShadowObject ctors, pair 0x4ba5c0), unk_4ba5f0 (~ShadowObject + deleting dtor COMDAT,
  ViewFrustum; pair 0x4baf10), unk_4baf40 (DynamicMesh; pair 0x4bb100), unk_4bb130 (StageAnimatorBase ctor alone between pairs
  0x4bb100/0x4bb140, probably a COMDAT-like inline ctor placed there), unk_4bb170 (SegmentInfo, TraceRay, sky samplers, TraceNodeSweep;
  the 0x581de8..0x581e28 statics stay file-statics: all references are in 0x4bb231..0x4bb97f). The shared inline x87 helpers moved to
  include/unk_4ba440_x87.h (included by unk_4ba5f0 and unk_4bb170).
- src/unk_4aa430.cpp: the font TU ends at pair 0x4aac20; FUN_004aac50 (pixel-format size table) moved to unk_4aaca0.cpp (image TU, which already
  calls it). The three .bss text buffers stay file-statics of the font TU (nothing in 0x4aac50.. touches them). Still open: model_triangle_cache.cpp's
  0x4a94c0 shares the font segment 0x4a94b1..0x4aac40.
- src/unk_419f00.cpp: ColHolder/ColPtr 0x41b7f0..0x41b990 + BodyAttachRef::Update 0x41b9e0 (from unk_41b9e0.cpp) -> unk_41b7f0.cpp (pair 0x41b7c0 ends
  the ColModel TU at 0x41b730, pair 0x41b9f0 ends the new TU).
- Full match: MATCH 2024 / NONMATCHING 61 / DIFF 0; reloccheck 0 definite in MATCH. `_$E` picks: renum.py cannot pick the look-alike stubs of
  winmain_preinit (anchors 0x4a1760..0x4a1810 = E21,18,20,19,26,25,24,31,28,30,29, same as before the merge) or input (0x4b6dc0..0x4b6e00 = E21,18,20,19);
  set by hand from the group pattern.
- Not in this task: unk_404ba0, config, unk_409690, unk_40c280 (still hold several pairs).

## Iteration 173 (low) (2026-12-14): six more files cut at the ctype<wchar_t>::id pairs (0x401000..0x419be0)

- Byte-neutral splits, pure code motion (no header changed, no `_$E` anchor in any of these files). Full match MATCH 2024 / NONMATCHING 61 /
  DIFF 0 / COMPILE FAILED 0 (the 5 NONMATCHING of these files, 0x401cf0 0x414dc0 0x416260 0x417540 0x418b90, unchanged); reloccheck 0 definite in
  MATCH; tools/tu/verify.py: no comment line lost (only the duplicated one-line file headers and the new dated notes added).
  - unk_401000 -> unk_401000 (float formatter, pair 0x4010e0) | unk_4010f0 (Cipher, pair 0x401260) | unk_401270 (RecPool 0x401270..0x4018d0; segment 0x401261..0x401c00).
  - unk_4018f0 -> unk_4018f0 (RecList + vector<void*> dtor 0x401bb0; same segment 0x401261..0x401c00 as unk_401270, so probably one TU: weak merge candidate, not
    merged) | unk_401c10 (MeshSet, MeshSetLoader::Load, Interp; segment 0x401c01..0x402c80).
  - unk_414750 -> unk_414750 (Freeze 0x414750 + CpRecord deleting dtor 0x4147a0; shares segment 0x40c771..0x4147e0 with the Stage body files) | unk_4147f0 (StageDerived
    ctor/dtors, own segment, pair 0x414860: COMDAT-like members but a pair-bounded segment of their own) | unk_414870 (zone/checkpoint helpers 0x414870..0x414fb0).
  - unk_416240 -> unk_416240 (0x416240..0x416d40) | unk_416df0 (StageBase ctor/dtors, own segment 0x416de1..0x416e60) | unk_416e70 (Save/Load/mode setters; same segment
    0x416e61..0x4182d0 as unk_416f30.cpp, weak merge candidate, not merged).
  - unk_416f30 -> unk_416f30 (0x416f30..0x418270 incl. StageProp insert/_Construct/operator= instances) | unk_4182e0 (BoundsNode; same segment 0x4182d1..0x418750 as
    the TriNode part of unk_418570, weak merge candidate, not merged).
  - unk_418570 -> unk_418570 (TriNode 0x418570..0x4186e0) | unk_418760 (TriCollector/SweepQuery 0x418760..0x419be0; segment 0x418751..0x419ef0).

## Iteration 173 (high) (2026-12-14): splits at the ctype<wchar_t>::id pairs, 0x45e480 and up

- New helper tools/tu/split.py (cuts a file at the pair segments; unmarked items follow the next marked one; --move reassigns a COMDAT).
- model_triangle_cache.cpp (8 segments) -> unk_4a65c0 (MeshList, pair 0x4a6860), model_triangle_cache (ModelObject, 0x4a7d00), unk_4a7d30 (x87
  control word + FastMathTables, 0x4a7f00), unk_4a7f30 (spline, 0x4a7fa0), unk_4a7fd0 (Texture, 0x4a8530), unk_4a8560 (Sprite, 0x4a8ab0),
  unk_4a8ae0 (LoadingScreen, 0x4a9490). The Texture scalar deleting dtor 0x4a8560 and SpriteQuad dtor 0x4a94c0 are COMDATs: they sit after a
  pair but belong to the TU that emits them (Texture vtable / LoadingScreen::Draw unwind); 0x4a94c0 is not a member of the font TU.
  Lever: MeshList::Copy compiled with a cloned epilogue (236 vs 217 bytes) when it was the first function of its TU; any function before
  it fixes that, so ::Count is defined first (the original TU probably began with a linker-dropped COMDAT).
- unk_4b2530 -> unk_4b2530 (Attach + string::insert COMDAT, pair 0x4b2800), unk_4b5920 (triangle overlap, 0x4b69c0), unk_4b69f0 (message pump,
  between pairs 0x4b69c0/0x4b6a90). unk_4b3050 -> SpecialsMask stays (scene_object.cpp's segment; merge clashes on DrawContext views) | unk_4b3470
  (sweeps, 0x4b44a0). unk_4b8b10 -> + unk_4b9b20 (ChunkList, after pair 0x4b9af0, shares a segment with unk_4b9d30, not merged).
  unk_4bc680 -> vector<void*>::insert 0x4bc680 moved into mesh_triangle_cache.cpp (its TU's segment), unk_4bc8b0 (CStr), unk_4bc680 (DrawQueueX).
- Not split (COMDAT/implicit members only after a pair): unk_45e480 (0x4649f0..0x464aa0 are Car-ctor helpers), unk_464ab0 (SkidFrustum
  ctor/dtor), sound (Sample::~Sample), unk_4b83a0 (vector<int>::resize instance), unk_4aed60 (List<Texture*>::InsertAfter).
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (unchanged; unk_4b3050's two NONMATCHING functions are in unk_4b3470),
  reloccheck 0 definite in MATCH, verify.py: no comment line lost. No `_$E` anchors in the touched files.

## Iteration 174 (segments) (2026-12-14): same-segment merges with positive evidence

- Method: for every (b) segment of tools/tu/boundary_map.py, shared DAT_/FUN_ ids and includes between the files, plus a byte scan of
  orig/RallyTrophy.exe .text (every E8/E9 rel32 and absolute 4-byte reference) for the callers of each non-COMDAT function. COMDAT members prove nothing.
- Merged (2): unk_4018f0.cpp -> unk_401270.cpp (RecList is the same class as RecPool: RecList::Stop/Reset/Alloc are declared at 0x4013b0/0x401880/0x4018d0, the
  RecPool bodies; Append 0x4018f0 follows Alloc 0x4018d0 directly; segment 0x401261..0x401c00, pair 0x401c00). Source order kept (merge.py's address order
  put Push before Lerp8 and broke compilation). unk_418570.cpp -> unk_4182e0.cpp (BoundsNode 0x4182e0/0x418300/0x418430 is TriNode::Init/Free/Fit2 of
  unk_418570.h; Ctor 0x4186b0/Dtor 0x4186c0 call them; segment 0x4182d1..0x418750).
- Evidence found but merge blocked by type/helper clashes (a merge would need header or source unification, out of scope here):
  | files | evidence | blocker |
  | unk_41b9e0 + unk_41c390 | HashMap DAT_00508510 (its _$E at the TU start 0x41ba30 after pair 0x41b9f0) referenced only from the two files | `CarBody` is a different class in unk_41b9e0.h and unk_481390.h (C2011) |
  | unk_4af230 + unk_4af950 + unk_4b13c0 + unk_4b1af0 | reader helpers 0x4af230..0x4af890 (function-static results) called only from 0x4af230..0x4b2360 (all 24/15/12/.. call sites inside the segment) | `ModelFile` declared differently in unk_4af950.h/unk_4b1af0.h, `DynamicMesh` in unk_476490.h, per-file duplicate BStr/Name/Bal/Ins0 string hacks |
  | view_static_init + unk_4b7a40 | DAT_0057bda0 (_$E 0x4b7a10..0x4b7a30) referenced only from 0x4b7a11..0x4b82f6 | defined as DrawQueueX (unk_4bc680.h), declared DrawQueue (unk_4b7a40.h) |
  | unk_40c790 + unk_4137c0 | 0x4137c0 has a single caller in all of .text (inside the Stage body), FlareKeys 0x4f3000 referenced only inside it | `Stage` (stage.h) and TextureLoader (unk_4758b0.h vs unk_474c50.h) class redefinitions |
- No evidence (kept apart): unk_416e70/unk_416f30 (no shared static, helpers have external callers; only Stage members), unk_411170 (its 0x411260..0x4112e0
  helpers have callers in 0x480976.. etc. outside the segment), unk_414330 (0x414330/0x414460 have 96/72 callers: COMDAT-like Vec3 helpers; only 0x414480 DAT_004e1344 pooled literal
  shared with unk_40c790), unk_414750 (COMDAT dtor), unk_414870/unk_414fe0/unk_416240 (all entry points have callers outside the segment; shared DAT_0050143c/0056b0b0 are read-only
  literals/globals), unk_401c10/unk_4024f0 (4024f0 = string COMDAT helpers), unk_45e480/unk_464ab0/unk_4654c0, unk_4a7fd0/unk_4a8560, unk_4a8ae0/unk_4aa430 (COMDAT dtors),
  unk_490950/unk_4303e0 (0x490ad0 COMDAT), config/unk_409690, sound/sound_dtor (SnowFall reactor), file/winmain_init/import_thunks, unk_4b83a0/unk_4b8b10, unk_4b9b20/unk_4b9d30.
- op+ 0x408fd0 (iteration 174): emission-order probes and moving the ConfigEntry ctor to unk_409690 (breaks
  Config::Define: config.cpp needs the ctor inline) did not help; the remaining lead is the late COMDAT order
  (~ConfigEntry/_GConfigEntry between _Copy and op+ in ours; absent from the original's 0x408a60..0x409670 block).
- Next: type unifications that unblock evidenced merges: CarBody (unk_41b9e0.h vs unk_481390.h), ModelFile/DynamicMesh
  + duplicated BStr/Name/Bal/Ins0 helpers (0x4af230..0x4b2360 reader TU), DrawQueueX/DrawQueue (view_static_init +
  unk_4b7a40), Stage/TextureLoader (unk_40c790 + unk_4137c0).

## Iteration 175 (types A/B) (2026-12-14): two evidenced TU merges unblocked

- (A) unk_41c390.cpp -> unk_41b9e0.cpp (HashMap DAT_00508510). Putting the full `CarBody` (unk_41b9e0.h: ModelBase base, Mat4/Mat4Src/PtRot/... members) in the
  partial view's place in unk_481390.h (reached by every file through rallytrophy.h) was measured: MATCH 2024 -> 1782 / DIFF 242 (every file sees the extra
  definitions: SnowFall and LoadConfig reactors flip and the declaration count moves the rest), plus 7 compile failures from the user files (`position/axes/forward/velocity` float arrays,
  `BodyMeshList` already used by unk_45e480.cpp, `MeshList` clashing with model_triangle_cache.h). Reverted. Kept: the Stage TUs' pattern: unk_481390.h hides its partial CarBody when
  CARBODY_FULL_LAYOUT is defined, and the merged src/unk_41b9e0.cpp defines it first (so the merged TU has one CarBody, the full class). Byte-neutral: 18/18, `_$E14/16` -> `_$E15/17`.
  The partial and full view still coexist across TUs (the other users never see the full class).
- (B) unk_4137c0.cpp -> unk_40c790.cpp. The blocker was only TextureLoader (identical class in unk_4758b0.h and unk_474c50.h, the old source renamed one copy): now defined once in
  include/texture_loader.h, included by both headers at the same place (declaration count unchanged: SnowFall exact). No Stage clash: 0x4137c0 is a SceneSetup raw-offset view, not a
  second `Stage` definition, so the Stage body TU takes it with STAGE_FULL_LAYOUT defined (47/47 marked, 5 NONMATCHING as before).

## Iteration 175 (types C/D) (2026-12-14): view_static_init + unk_4b7a40 and the model-file reader TU merged

- (D) DrawQueue: one definition in include/unk_4b7a40.h (was DrawQueueX in unk_4bc680.h, declared DrawQueue in unk_4b7a40.h); QDevice of
  unk_4bc680.h is DrawDevice (slots 0x8c SetTexture, 0xb0 SetMatrix, 0xb8 SetMatrix2, 0x100/0x104 DrawItem/DrawItem2, frame at +0x24 added).
  view_static_init.cpp merged into unk_4b7a40.cpp (DAT_0057bda0 + _$E anchors renumbered: 0x4b7a10 E14, 0x4b7a20 E16, 0x4b7a30 E15).
- (C) ModelFile: one class in include/unk_4af950.h (ctor 0x4af950, readers, Attach 0x4b2530); BmfReader/BmfMaterialMethods (unk_4af960.h),
  ModelLoader (unk_4b13c0.h) and the two ModelFile views are gone; unk_4b13c0.h/unk_4b1af0.h deleted. ModelOut is SceneEntry (verts/count40/
  count44; data4c renamed polys, unsigned int*; EntryMesh is a typedef of DynamicMesh). DynamicMesh: include/dynamic_mesh.h (names of the
  unk_476490.h view, trailing fields of the unk_4ba440.h view; vertices is EffectVertex*, unk_4baf40.cpp casts to SceneVertex).
  A BmfPointerVector-typed member breaks ReadMaterialList/ctor (kept the cast), the 0x4b13c0 overload is ReadMeshChunk (match.py cannot
  resolve overloaded names).
- Helpers: Name/FName and CopyModelVector/CopyVec unified; dead Ins0/V11 dropped. BStr could NOT be unified: with _Eos out of line
  ReadBatchSmall is 961 vs 963 bytes, with it inline ReadMesh is 1330 vs 1328 -> BStr (ReadMesh) and BatchStr (batch readers) stay,
  commented in the source. Merged: unk_4af230.cpp <- unk_4af950, unk_4b13c0, unk_4b1af0.

## Iteration 176 (SnowFall): robustness attempt, no robust form found (2026-12-14)

- The 4-byte flip (probe `struct ZZReactorProbe {};` at the end of sound.h) is only the order of two reloads right after
  the vertex loop, before `operator new(n * 32)`: original `mov ebp,[esp+0x2c]` (count_ home) then `mov ebx,[esp+0x10]`
  (this home); with the probe ebx first. Same instructions, no other change.
- ~27 compiles, each tested with and without the probe. Unchanged by the probe (all match without, flip with): temp for the
  new result, `count`/`drawCount`/`count_`/no-alias-`n` as the size source, `<< 3 << 2`, `sizeof(SnowFlake)`, const/register n,
  count/drawCount stores split, `this->InitParticles()`, `if (n <= 0) return;` guard in FillSnowVerts, `while (j-- > 0)`.
  Polarity inverts (match only WITH the probe): `for (int j = n; j > 0; j--)`, `while (j != 0) { j--; ...}`, `for (j = n; j; j--)`.
  Worse in both: threshold/size before the new (22), `(WORD)n` for w (+1 byte), `m->vertices` in the helper call, size from vertexCount.
- Conclusion: the order is a tie in VC6's spill-reload sequence that depends on the declaration/type count and on the loop
  shape's counter handling, with both polarities reachable but never both states. No source form is robust. Remaining lead:
  find a loop form whose counter is not live across the reload (so no tie), or accept the tie and fix it by the header state
  (e.g. keep the declaration count reached through rallytrophy.h unchanged). Source unchanged; probe removed.

## Iteration 176 (2026-12-14, LoadConfig vs the declaration-count reactor)

- Reproduced: DAT_00507e84/00508284/88/8c removed from rallytrophy.h and made file-statics in config.cpp (nothing in
  unk_411170.cpp uses them): LoadConfig 0x411600 flips by 9 bytes, nothing else. All three hunks are the AppS tail
  (`char* d2 = t.p + t.n` before the inline memcpy): the same two loads (n, p) and `lea edi,[n+p]` but with the
  temp registers assigned differently (sites 1 and 3: original eax/edx and eax/ecx, built edx/eax and ecx/eax; site 2
  (buf): original loads p first, built n first). A pure register-pool tie, no change in operations.
- It is the symbol count alone: putting the same four `extern` lines back into unk_411170.cpp (anywhere before the
  function) restores exact. Count in unk_411170's TU vs result: 0 flip (9 B), 1 flip (9 B), 2 exact, 3 flip (3 B), 4 exact.
  Not monotone, not parity of the header: chaotic, like the iteration-108 typedef sweep.
- Source forms tried in BOTH the 0 and 1 extern states (and some only in 0): `m = n + t.n`, `n >= npos - t.n`,
  `m` as a plain init, t.n cached in a local (size 8610), `d2 = t.n + t.p` / `&t.p[t.n]` / `d2 = t.p; d2 += t.n` /
  copy straight into `t.p + t.n`, `t.n = m; t.p[m] = 0`, `char_traits::length`, no `m` local (`t.n += n`; size 8609,
  inline budget moves). None changes the 9-byte result (the ones that touch the operations change the size instead).
  `m = n + t.n` is exact in today's state too, so the operand order of the add is not what decides.
- Conclusion: no natural source form found that survives the header change; the tie is decided by the hidden
  symbol count. Best lead if this must be fixed: the two-extern state is exact, so the AppS sites would need the
  original's real shape (it differs per site: the original loads p first at the `buf` site, we never do), i.e.
  find what makes the middle append differ in the original (it appends a local char[8], maybe a `std::string(buf)`
  temporary or `operator+=(char)` path). Not tried (needs more than the budget). Header/config.cpp left as today.
- Next (iteration 177): SnowFall's loop polarity inverts with `for (int j = n; j > 0; j--)` (matches only WITH one
  extra class definition): test the single-layout sound.h DeviceList (iteration 170) together with that loop form, so
  sound_dtor.cpp can join sound.cpp honestly. LoadConfig: find why the original's middle append (local buf) loads p
  first while the two literal appends load n first.

## Iteration 177 (sound/SnowFall) (2026-12-14)

- sound_dtor.cpp merged into sound.cpp with the iteration-170 single DeviceList layout (vector<DeviceInfo> + empty
  `// fakematch:` Destroy hook; SOUND_DEVICELIST_TWIN gone). As predicted, SnowFall::SnowFall 0x474c50 flipped (4 bytes).
- Fix: the iteration-176 inverted loop polarity. FillSnowVerts `while (j--)` -> `for (int j = n; j > 0; j--)`: SnowFall
  EXACT with the DeviceList header state. One compile; no other form needed testing (the one extra class definition plus
  its instantiation flips the polarity the same way as the probe struct).

## Iteration 177 (LoadConfig, 2026-12-14): the middle append is the same source shape; no change kept

- Original EH map (tools/ehmap.py 0x411600): maxState 6, no extra state at the middle append, so no std::string(buf) temporary.
  The original's three sites are all inline AppS (strlen, npos check, Grow, rep movs, Eos); site 2 differs only in register
  assignment (p loaded first into ecx, n into edx; `lea edi,[n+p]`) with `lea esi,[ebp-0x30]` as the source. Today's build produces
  exactly that, so the "different shape" is the allocator tie, not source.
- Probed in the 4-externs-removed state (~6 compiles; intact state checked for the one that mattered): a separate helper copy
  (`t.n + t.p`) for one/two/all sites, `AppS(name, itoa(stageNumber, buf, 10))` (differs in both states), `const char* const s`,
  `const char* num = buf; AppS(name, num)`. Each flips WHICH site matches (adding a helper makes site 1 exact, `num` makes
  site 2 exact) but none gives all three: the tie follows hidden counts, not the append's shape. Source, header and config.cpp unchanged
  (unk_411170.cpp 11/11 exact in today's header state).

## Iteration 178 (CarBody) (2026-12-14): one definition reached 2023/2024; not applied (SpawnCoreC flips)

- Goal: remove CARBODY_FULL_LAYOUT (one CarBody in include/unk_41b9e0.h, unk_481390.h includes it). Worked in a scratch copy, ~33 compiles; the patch is not applied to the tree.
- Done in the patch: users typed as the full class (`vel` for velocity, `rot.m` / `&rot.m[8]` for axes/forward, `pos`, new plain members `world` (PlainMat4 0x60), `box`/`boxB`/`boxC` (IV 0xa0/0xac/0xb8)); `FUN_004204f0` moved into the full class; MeshList moved to include/mesh_list.h and used through `CarBody::Meshes()` over the list head at 0x124 (`meshHead`, `d128`). 11 source files edited (unk_48f130, 491fb0, 49b8e0, 49fee0, 46a8a0, 47c460, 4807d0, 481390, 4856e0 typed uses; unk_41b9e0.cpp, unk_474c50.cpp).
- Full result: MATCH 2022 / NONMATCHING 61 / DIFF 2 / COMPILE FAILED 0 (SnowFall flipped as predicted; `while (j--)` in FillSnowVerts restores it; LoadConfig, FUN_004a2440 and LoadSlot did NOT flip). Left: CarParticles::SpawnCoreC 0x47dc10 (4 bytes: `p->velocity += BODY_RIGHT * side` loads `fld [eax]; fadd [esi+0x1c]` where the original has the reverse; AddTo / explicit-component / temp forms give the same or change the frame; side-expression, PlainMat4 vs float[16], dead Scale/IV member removal, forward-declared MeshList: no change).
- Why not `class CarBody : public ModelObject`: the real layout (SceneNode position 0x14, local 0x20, world 0x60, boundsA 0xa0; ModelObject meshes 0x124) fits, but the original's unwind table has two more destructor states in the ctor/dtor (0x15..0x17 vs 0x13..0x15), i.e. pos and rot are CarBody's own members with destructors; `ScenePoint` for box also adds a state (hence IV).

## Iteration 178 (view switches) (2026-12-14): audit, no source change kept

| Switch | Defined by / other view | Difference | Unification cost | Codegen risk |
|---|---|---|---|---|
| SPRITE_EH_LAYOUT | 8 TUs (model_triangle_cache, unk_4a65c0/4a7d30/4a7f30/4a7fd0/4a8560/4a8ae0/4aa430); every other Sprite user (Stage, unk_46fdf0, unk_445e80, ...) sees the plain view | Plain: `float unk40[4]`.. and no base. EH: SpriteColor (empty ctor/dtor) members, `SpriteBase` empty-dtor base, extra InitDefaults/Assign decls | Every embedder of Sprite by value changes its ctor/dtor unwind states; `sprite.unk60[i]` call sites in other files; touches Stage, Car, HUD headers | HIGH: it is the 6th EH unwind state of Sprite::Sprite 0x4a8580; DrawNameTagWide (0x4aa430 TU) depends on `unk60.v[i]`; embedders' ctors/dtors change |
| RT_FILE_TYPED_LAYOUT | file.cpp only; others see opaque File (m_data) with fewer decls | Private helpers/members + FileZStream; Tell/Skip/AtEnd/Error visible only with RT_FILE_CHUNK_HELPERS (unk_4af230.cpp) | Declaration count only (members are private) | HIGH, global reactor: 4 more File decls flip FUN_004a2440 (winmain) and SnowFall 0x474c50 (NOTES.md header-count effect) |
| STAGE_FULL_LAYOUT | unk_40c790.cpp (stage.h); ~20 other TUs see partial Stage | Partial: ints + `unk08[]` blob, starts[8], unk24d8 float[2], unk1a4..1cc ints; full: 42 destructible members, starts[7], StVec3, scene at 0x1a0 hides unk1a4..unk1cc | ~10 user files rename members (unk_464ab0, unk_491fb0, unk_459230, unk_4807d0, unk_481390, unk_48f130, unk_48f670, unk_490950, unk_4856e0, winmain) and the two views' offset accessors | MED: members with dtors are used only in Stage ctor/dtor (out-of-line); inline Sprite members; adds many class defs -> declaration-count reactors (SnowFall, LoadConfig, FUN_004a2440) likely flip |
| LOADING_SCREEN_FULL_LAYOUT | the same 8 TUs that define SPRITE_EH_LAYOUT (loading_screen.h); others see opaque 0x48 bytes | Full has SpriteQuad, typed members, SpriteColor tint, Load/SetBlend decls | Only creators/destroyers of LoadingScreen outside (opaque + 3 methods) | LOW-MED: tied to SPRITE_EH_LAYOUT (tint is a SpriteColor); adds class defs = reactor risk |
| GAME_FULL_LAYOUT | unk_4303e0.cpp; winmain.cpp only sees opaque Game (m_data 0x139894, 4 methods) | Full: ~25 embedded menu screens, member order = ctor unwind map | winmain would include unk_4303e0.h (needs ~13 headers first); plus other views GameView/MenuGame | MED: winmain's `new Game()`/FUN_004a2440 neighbour; big header -> declaration count reactors |
| TEXTURE_FULL_LAYOUT | unk_45e480, unk_4aed60 and the 8 loading_screen.h TUs; others see `data[0x64]` | Full: TextureName + VidImage (both with dtors) members; only layout names | ~0 user edits (texture.h only) | TESTED (below) |
| CARBODY_FULL_LAYOUT | skipped (other agent) | | | |
| RENDER_DEVICE_TEXTURES (extra switch found) | unk_4a8ae0, 4aa430, 4a7fd0, 4a8560, 4a65c0 | RenderDevice `unk10[0x18]` vs typed textures/resourceVersion | add 2 members to everyone; no inline fn | untested |

Optional test: TEXTURE_FULL_LAYOUT defined for everyone (one `#define` in texture.h): full matcher gives MATCH 2022 / NONMATCHING 61 / DIFF 2 / FAILED 0.
SnowFall::SnowFall (0x474e75 hunk, the known reactor: the full class defs reach unk_474c50.cpp) plus one more function flipped. Restored; texture.h unchanged.
Conclusion: even the "pure partial" Texture view feeds the declaration-count reactors, so the Texture unification needs the SnowFall/LoadConfig/FUN_004a2440 ties solved first (as with DeviceList). Candidate order: Texture (cheapest) > LoadingScreen+Sprite together > Game > Stage > File (reactor itself).
- CarBody single-definition patch kept as analysis/leads/carbody_single_definition_178.patch (apply with patch -p1 from
  the repo root): full run 2022/61/DIFF 2; SnowFall restored by its `while (j--)` polarity; remaining blocker
  CarParticles::SpawnCoreC 0x47dc10 (4 bytes, `p->velocity += BODY_RIGHT * side` operand order: another tie).

## Iteration 179 (CarBody) (2026-12-14): single-definition patch finished
- Applied analysis/leads/carbody_single_definition_178.patch (-p1). Full run in that state: MATCH 2021 / DIFF 3: SnowFall 0x474c50, StageConfigLoader::LoadConfig 0x411600 (second append sites, register tie) and CarParticles::SpawnCoreC 0x47dc10.
- SnowFall: with the patch alone the `while (j--)` form flipped (3 DIFF); `for (j > 0)` was exact there, but after the mesh_list.h include below `while (j--)` is exact again and `for` flips: the loop form follows the definition count (iterations 171/176/177/178). Final state: `while (j--)`.
- LoadConfig: `class MeshList;` in unk_41b9e0.h replaced by `#include "mesh_list.h"` (the complete list class, more natural than the forward declaration) is exact; redeclaring the four parser externs or swapping the forward declarations in mesh_list.h did not matter.
- SpawnCoreC: tried (per-file, ~20 compiles) whole-Vec3 stores in this and other spawn functions, Vec3 assignment instead of copy construction, named temps: all change codegen. A no-op `p->velocity.y = p->velocity.y;` (also `p->velocity = p->velocity`, `p->position = p->position`) gives the original's `fld [esi+0x1c]; fadd [eax]`: an optimizer tie, kept as a tagged `// fakematch:` store.
- Also: `struct CarBody* body` in unk_481390.h -> `class CarBody*` (C4099 warning gone).
- Merge review (iteration 179): accepted. CarBody now has one definition (CARBODY_FULL_LAYOUT gone). Cost: a tagged
  `// fakematch:` no-op `p->velocity.y = p->velocity.y;` in CarParticles::SpawnCoreC 0x47dc10 (operand-order tie of
  `p->velocity += BODY_RIGHT * side`): open lead to replace with a natural form. Ties now settled by: SnowFall
  `while (j--)` polarity, LoadConfig via `#include "mesh_list.h"` in unk_41b9e0.h.

## Iteration 180 (Texture) (2026-12-14): TEXTURE_FULL_LAYOUT gone
- include/texture.h: the full Texture layout is unconditional (the opaque `data[0x68 - 4]` view and all `#define TEXTURE_FULL_LAYOUT` lines removed; comment lines kept).
- First full run: MATCH 2022 / DIFF 2: SnowFall 0x474c50 (loop polarity back to `for (int j = n; j > 0; j--)`, exact) and LoadConfig 0x411600 (the complete `#include "mesh_list.h"` of iteration 179 now flips it; forward `class MeshList;` in unk_41b9e0.h is exact). The forward declaration flipped SaveGame::LoadSlot 0x44d6a0 (it wants the complete class); src/unk_44d260.cpp now includes mesh_list.h itself, tagged `// fakematch:` (declaration-count tie, no code effect). The three ties follow definition counts per TU, as in iterations 171-179.
- Final: see the full run noted in the iteration-180 report (target MATCH 2024 / DIFF 0).

## Iteration 180 (SpawnCoreC) (2026-12-14): fakematch no-op kept
- Original update is mixed: x = `fld vel.x; fadd [eax]`, y/z = `fld [eax+4/8]; fadd vel.y/z`. Without the no-op only x flips (4 bytes). ~15 per-file compiles, none exact: `Vec3& vel` alias over the -=/+=/.y lines (+3 bytes, worse), `s_body->Right()` (and `Forward()`) in place of the CarBody casts, `(*(Vec3*)PBODY->rot.m)` spelled inline, r3 rand moved after the side block (253 bytes), `int kind` before `float side`, `lon` inlined (worse). Siblings use plain `+=` (B, line 625) or AddTo (A, D, E); none shows an earlier read of velocity.x. Kept `p->velocity.y = p->velocity.y; // fakematch`.
- Merge review (iteration 180): accepted. Texture has one layout (TEXTURE_FULL_LAYOUT gone). Tie settlements moved:
  SnowFall back to `for (int j = n; j > 0; j--)`, LoadConfig back to `class MeshList;` in unk_41b9e0.h, and SaveGame::LoadSlot
  0x44d6a0 needs a tagged `// fakematch:` `#include "mesh_list.h"` in unk_44d260.cpp. Open steering leads: that include and
  SpawnCoreC's no-op (original's x component loads velocity first, y/z the product first).

## Iteration 181 (RenderDevice) (2026-12-14): RENDER_DEVICE_TEXTURES gone
- include/rallytrophy.h: RenderDevice has one layout (typed `textures` 0x20 / `resourceVersion` 0x24; `unk10[0x10]` is the remaining padding to 0x20); the 8 `#define RENDER_DEVICE_TEXTURES` lines removed. No user of the old `unk10[0x18]` needed edits.
- First full run: MATCH 2023 / DIFF 1: only StageConfigLoader::LoadConfig 0x411600 (3 bytes) flipped. SnowFall, LoadSlot, FUN_004a2440, SpawnCoreC stayed exact. Settled by putting `#include "mesh_list.h"` back in include/unk_41b9e0.h (instead of the forward declaration); then the tagged fakematch include in src/unk_44d260.cpp (LoadSlot) is no longer needed and was removed (history lines kept).
- Final full run: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite in MATCH. ~4 compiles of the matcher.

## Iteration 181 (AIDriver 0x49f1f0), 2026-12-14
No gain: q1 read from va[] (533 bytes/324 differing) or from t (521/342) is worse than the baseline 522/163; source left at baseline plus one history line.

## Iteration 182 (Car::ProcessContacts)

- 0x459910: stopped early, no compiles. History holds ~300 compiles of the same family (iterations 98-149); size already equal, 344 differing. Remaining hunks (loop-2 i/ptr register swap, trunk/hood null-test and tz-load order, tail scratch rotation) are all recorded as tried. No source change besides a history line.

## Iteration 182 (Game, 2026-12-14)
- GAME_FULL_LAYOUT removal (patch kept as analysis/leads/game_single_definition_182.patch): rallytrophy.h loses the
  opaque Game; winmain.cpp includes the 14 headers unk_4303e0.cpp uses (unk_481390.h and unk_4843e0.h before
  rallytrophy.h, `#define _WIN32_DCOM` first); unk_403230.cpp declares `class Game;`. winmain (FUN_004a2440 exact),
  unk_4303e0 and unk_403230 stay exact; SnowFall and LoadSlot exact. Only LoadConfig 0x411600 flips (6 bytes, the AppS
  `lea edi,[eax+edx]` register tie). MeshList forward decl vs include and extra forward decls give 3/6/9 bytes, never 0.
- Extern lever re-measured on the Game patch (my run, 10 per-file compiles): redeclaring 0-4 of the parser externs
  already declared in rallytrophy.h in unk_411170.cpp changes nothing (forward MeshList 3 bytes, include 6 bytes for
  every count) — the iteration-176 lever only worked because those externs were NEW symbols then. A new symbol now
  would be a phantom. Game unification parked as a lead until LoadConfig's AppS tie gets a real (source-shape) fix.

## Iteration 183 (LoadConfig TU) (2026-12-14): the evidenced TU does not settle the AppS tie; no source change kept
- Evidence that unk_411170.cpp is part of the Stage body TU (unk_40c790.cpp): (1) LoadConfig uses std::string, and a TU that includes
  <string> emits a ctype<wchar_t>::id guard/atexit pair (probe: `#include <string>` alone gives the pair; with `#define private public`
  before it, as unk_411170.cpp does, the pair disappears, which is why our unk_411170.obj has none while unk_40c790/414330/414750.obj do).
  Segment 0x40c771..0x4147e0 has one pair (0x4147c0), so 40c790 and 411170 cannot be two TUs. (2) A..B..A interleave: Stage body
  0x40c790..0x4110c0, unk_411170 0x411170..0x411600, then SceneSetup 0x4137c0 (in the Stage TU since iteration 175).
  unk_414330/unk_414750 (also <string>, pairs in our objs) belong to the same TU by the same argument (COMDAT-like members at its end); they follow
  LoadConfig, so they cannot change it: not merged here.
- Preceding code matters: unk_411170.cpp with the ten RaceScene bodies 0x411170..0x411520 removed (declarations kept) flips LoadConfig
  (6 bytes, the AppS tail). So the tie follows everything compiled before it, function bodies included, not only declaration counts.
- Merged 411170 into unk_40c790.cpp before 0x4137c0 (RoundF: the TU's one forceinline copy). LoadConfig bytes differing, today's headers / Game patch:
  A `#define private public` at the TU top (as 411170 had): 6 / 6. B no hack, XS::Asg through the SndStr mirror (`t.p`, `t.r`): 3 / 6.
  C as B with the two includes at the piece positions (mid-file, as 411170 had): 3 / 6. All other 52 functions of the TU unchanged (5 NONMATCHING
  as before, SceneSetup 213). Never exact, so the merge was not kept (files restored; Game patch not applied).
- Conclusion: the right TU puts ~1600 lines of Stage code (Stage::Stage 4909 differing bytes, FillCells, LoadEffect, all NONMATCHING) before
  LoadConfig, and the tie depends on that preceding code, so the original's environment is not reproducible until those bodies are exact.
  The merge itself is evidenced (form B is the honest one: no private hack, the pair is emitted) and can be applied once the AppS tie is
  settled some other way. ~17 compiles.
- Merge review (iteration 183): the form-B merged Stage TU is kept as analysis/leads/stage_tu_with_loadconfig_183.cpp
  (evidenced TU; not applied because LoadConfig is 3 bytes off in it). Method consequence: `#define private public`
  before <string> suppresses the ctype<wchar_t>::id pair, so a file using that hack hides its TU boundary from
  boundary_map.py; see tools/tu/README.md.
  The hack is used by 3 files: config.cpp, unk_411170.cpp, unk_4856e0.cpp (next: check the other two's segments).

## Iteration 184 (private-public hack, 2026-12-14)
- src/config.cpp: the `#define private public` around rallytrophy.h is removed (VC6 accepts `&std::string::_Tidy` without it; no mirror struct needed). All 37 marked functions keep their status (1 NONMATCHING 0x408fd0 as before) and our config.obj now carries the ctype<wchar_t>::id pair. The original's pair for this TU is 0x409640/0x409660; the ConfigEntry ctor COMDAT 0x409670 follows it, like the COMDAT-like members after the Stage TU's pair, so boundary_map's `409661-40a620: config.cpp(1), unk_409690.cpp(9)` is the ctor trailing config's own pair, not a merge: unk_409690 has its own pair at 0x40a620. No merge.
- src/unk_4856e0.cpp: the hack already covers only <xstring> (iteration 158; LapString needs _Ptr/_Len/_Grow/_Eos/_Split/_Tidy); <string> is included normally, our object has the pair (0x48f100/0x48f120), so the TU boundary is not hidden. Left as is (a LapText-style mirror for LapString would be a rewrite with no TU evidence to gain).
- Method: all three hack users are now settled (unk_411170 in iteration 183, config and 4856e0 here); no other file uses it.

## Iteration 184 (Sprite/LoadingScreen) (2026-12-14): single-definition patch not exact; saved as a lead
- Patch (ws/sprite184.patch; apply with patch -p1): SPRITE_EH_LAYOUT and LOADING_SCREEN_FULL_LAYOUT removed, everyone sees the EH Sprite (SpriteColor members, SpriteBase) and the typed LoadingScreen (winmain.cpp includes loading_screen.h, placed before FUN_004a3ca0 so FUN_004a2440 stays exact). Not applied.
- Fallout: unk_46fdf0.cpp:719 needed `unk60.v` for the Quad4 cast. Embedders in plain-view TUs (Sky::SetBase, NetRace::NetRace, TrackSelectMenu::Setup, Game::FUN_00430f60) flipped through the inline `operator float*` spending the inline budget; writing `.v` at every colour access in unk_4303e0/unk_441370/unk_481390/unk_4758b0 restored the first three. The original's EH maps of these functions hold no Sprite states (ehmap 430f60/4418d0/481390; 475a70 has no EH frame), so the embedders gain nothing: Sprite objects there are only `new`ed / locals of the out-of-line ctor.
- Remaining after that (full run 2021/2024 before the winmain move, which restores FUN_004a2440): Game::FUN_00430f60 0x430f60 (built 3304 / original 3300, 350 differing: `push edi` placement, ebp/ebx swap; the budget is quantised: 1 or 2 G3_QUADM quads turned into G3_Quad calls both give 3304, 8 macro quads 3379, none 3127; unwrapping G3_Setup returns 3379) and StageConfigLoader::LoadConfig 0x411600 (3 bytes with `#include "mesh_list.h"`, 6 with the forward declaration; same AppS tie as iterations 182/183).
- ~25 compiles. Not kept.
- Merge review (iteration 184): config.cpp hack removal accepted (per-file 37/37 as before). Sprite/LoadingScreen patch
  kept as analysis/leads/sprite_loadingscreen_single_definition_184.patch (DIFF Game::FUN_00430f60 via the inline
  budget, LoadConfig 3 bytes; it also drops comment lines that a real merge must keep). Fidelity evidence AGAINST the
  EH view for everyone: the original's embedders (0x430f60, 0x4418d0, 0x481390) have no Sprite/SpriteColor unwind
  states, which a SpriteColor with a destructor would add. Next lead: find the one Sprite definition that gives
  Sprite::Sprite 0x4a8580 its sixth EH state AND no states in the embedders (e.g. the state comes from a member of
  Sprite's own ctor, not from SpriteColor's dtor).

## Iteration 185 (LapString) (2026-12-14): private-public hack kept in src/unk_4856e0.cpp
- Tried: Grow/Ptr/Eos block in FUN_00487b50 -> public `lapText.assign(buffer, length)`. VC6 expands assign inline but keeps _Grow out of line and inlines _Eos (original calls _Eos 0x402960 out of line): built 677 vs original 674, register allocation and the 0x2c-byte frame differ. With `#pragma inline_depth(1)` around the function it gets worse (635 bytes; the string ctor and PauseMenu inline differently), and that would be a steering pragma with no evidence.
- Without the hack the file fails with C2248 on _Ptr/_Len/_Eos/_Grow/_Split (VC6 does check access for calls and members, only `&std::string::_Tidy` was accepted).
- No public equivalent: the out-of-line calls to _Grow, _Eos and _Split (0x402980, 0x402960, 0x402bd0) exist only because LapString's non-inline wrappers name the private members; erase()/resize()/append(1,c) public paths inline them. Uses that would convert (c_str, size, assign, append, resize in M_TEXT) already use the public API. Remaining private uses: Ptr(), Grow, Eos, Split, EraseCall/EraseInline/ResizeCall/ResizeInline/AppendOne (_Len/_Ptr). Source unchanged apart from a history comment line; 6 compiles.

## Iteration 185 (Sprite EH) (2026-12-14): one Sprite definition found for the EH data; blocked by Game::FUN_00430f60 and LoadConfig
Original EH data (ehmap), Sprite::Sprite 0x4a8580 / Sprite(const char*) 0x4a85e0 (maxState 7) and ~Sprite 0x4a86d0 (maxState 6):
| state | member | funclet |
|---|---|---|
| 0..3 | +0x40, +0x50, +0x60, +0x70 | `add ecx,off; jmp 0x402c90` (an empty `ret` function: the shared empty dtor) |
| 4 | +0x84 (a 4-byte member, NOT a base at +0) | same |
| 5 | +0x88 | same |
| 6 | +0xa4 std::string | `jmp ~string` (ctors only; ~Sprite has states 0..5 only) |
The ctor stores only `state = 6` (byte [esp+0x14] = 6) after the string init: the empty member ctors emit no state stores, only the map entries.
- Our SpriteBase (empty-dtor base at +0) gave the sixth state at offset 0; the original's sixth state is a member at +0x84 (`unk84`, assigned from ints in unk_472c90/474c50/InitDefaults). New: `struct SpriteMode { ~SpriteMode() {} int v; }` for it (no operator=: an inline operator= reorders InitDefaults' 0x84 store, 53 bytes; use `unk84.v = x`).
- Hypotheses: (a) the extra state is a real out-of-line dtor: no, it is the same empty `ret` 0x402c90 for all six. (b) temporaries: no, funclet offsets are members. (c) POD view in embedders: no. The 184 claim "embedders have no Sprite states" was about 0x430f60/0x4418d0/0x481390, which only `new` Sprites or hold pointers (states are operator_delete / MenuLabel / vector); the real by-value embedders do have `Sprite::~Sprite` states (ehmap 0x445e80: Sprite at +0x70,+0x1a4,..,+0xd48, array ctors `push 0x4a86d0; push 8; push 0xd4`). So the EH view for everyone is consistent with the EH evidence.
- Trying it (184 patch + SpriteMode, `.v` at quad calls): full run MATCH 2022 / 2024: only LoadConfig 0x411600 (6 bytes, the AppS tie, with `#include "mesh_list.h"` and with the forward declaration) and Game::FUN_00430f60 0x430f60 (3379 vs 3300). SnowFall, LoadSlot, InitDefaults, FUN_004a2440 exact. reloccheck: 0 definite.
- 0x430f60 is not an EH issue: removing every dtor/ctor/operator from the colour and mode classes (plain `struct { float v[4]; }`) still gives 3379, while an anonymous struct for the unused members (unk50/unk70/unk88) stays exact. Only changing the type of the USED members unk40/unk60 from `float[4]` to a struct (read as `.v`, or via `operator float*`, or via `operator[]` with `SpriteColor&` parameters) moves 3300 -> 3379 (the "8 macro quads" budget); turning 1 of the 8 G3_QUADM into G3_Quad gives 3304 for every choice of line, 2 -> 3217, 3 -> 3133, 4 -> 3127 (as in 184). So the original reads those two members as arrays in that function while Sprite's ctor sees class-type members: the real member type must decay like an array but have a dtor entry; not found.
- Patch kept as ws/sprite185.patch (apply with patch -p1 over HEAD); repo restored. ~35 per-file compiles + 2 full runs.
- Merge review (iteration 185): correction to the iteration-184 review line: 0x430f60/0x4418d0/0x481390 only `new` Sprites
  or hold pointers; real by-value embedders (e.g. 0x445e80) DO have Sprite::~Sprite states, so one EH Sprite definition
  is consistent with the original. The sixth state is a member at +0x84 (SpriteMode with an empty dtor), not a base.
  Patch kept as analysis/leads/sprite_single_definition_185.patch (supersedes the 184 one). Blockers: Game::FUN_00430f60
  grows 3300 -> 3379 when unk40/unk60 become class types (inline budget), and LoadConfig's tie. LapString: the original
  calls _Grow/_Eos/_Split out of line (0x402980/0x402960/0x402bd0), which public std::string calls never do, so the
  original's LapString named those members itself: the hack stays (lead: a different <xstring> or a basic_string copy).

## Iteration 186 (Game 0x430f60) (2026-12-14): the original sets all 14 colour quads inline; no natural form is exact with class-typed colours
- Original instructions (raw disassembly + insdiff --norm): all 14 colour sites (7 sprites x unk60/unk40) are inline `mov [reg+0x60..0x6c],esi` / `[reg+0x40..0x4c],esi` with esi = 0x3f800000 loaded once; there is no call at any site (no SetColor/Quad function address exists for them). So there is no evidence for a G3_Quad call at any site; the G3_QUADM/G3_Quad mix is only inline-budget steering and stays tagged `// fakematch:`.
- Tried with the 185 patch applied (class-typed unk40/unk60), size of 0x430f60 (original 3300): inline `SpriteColor::Fill(float)` at all 14 sites 3034 (string code loses its inline expansions; register choices already near the original); 14 open-coded `.v[i] = 1.0f` statements 3610; one per-sprite inline helper (9c/98/18/60/1c/40/24) 2939 (with or without the G3_Setup wrapper); 4 open-coded + 3 Fill sprites 3379; 7 macro + 7 Quad 3304 for every choice of the converted site (7 positions measured), also with the helper taking `SpriteColor&` and with SpriteColor stripped of its conversion operators and of ctor/dtor; dropping the G3_Setup wrapper 3351 / 3444.
- The 3304 build differs from the original only in register allocation (the Sprite* temporary lands in ebx where the original has ebp, and the `push edi` sits after the first branch instead of the prologue) plus 4 bytes; the budget count (7 expansions + Setup) is right, the allocator priorities are not. No honest lever found (about 25 compiles); the 185 lead patch (8 macro + 6 Quad, 3379) remains blocked on this.
- Merge review (iteration 186): no change. Both remaining view-switch unifications (Game, Sprite/LoadingScreen) now
  wait on LoadConfig's AppS tie, which depends on the preceding Stage TU bodies (iteration 183); Sprite also on
  0x430f60's allocator (best 3304 vs 3300). Next direction: the Stage body TU's NONMATCHING functions.

## Iteration 187 (Stage TU) (2026-12-14): Stage body NONMATCHING functions re-measured; no source change kept
- Scope: the five NONMATCHING functions of src/unk_40c790.cpp (LoadConfig's evidenced TU). Today: Stage::Stage 8647/8656 (4909 differing),
  FillCells 2349/2340 (1694), Build 1716 (12), LoadEffect 2107/2128 (1245), SceneSetup 2914 (213).
- The merge angle mostly does not apply: Stage::Stage, FillCells, Build and LoadEffect were always in unk_40c790.cpp (their histories were
  measured in this TU; Build's rung-6 context probes changed no byte). Only SceneSetup moved in (iteration 175); re-measured there it is
  unchanged (213, insdiff --norm 86) and its pre-merge "no gain" forms behave the same (plain skid stores instead of SetV3: 224).
- Stage::Stage (~4 compiles, no change): the append `lea [edi+ecx]` / `mov byte [eax+ecx],0` operand-order hunks do not follow source
  order (`len + m` vs `m + len` in either string flavour: identical code); NameOf through a `const char*` field keeps the throw-site CSE of
  [p+0x118] across StageLog; StQuery `: mode(0x11)` does not move the 0x13e8 store before the state-44 store.
- SceneSetup's remaining hunks are mostly frame slots (rings [esp+0x38] in the original vs ours 0x48; new-temp/glowSize/size 0x3c vs 0x38;
  num 0x5c vs 0x4c) plus store scheduling; not context-driven.
- Consequence for LoadConfig: none of the preceding bodies became exact, so the stage_tu_with_loadconfig_183 lead stays parked. ~8 compiles.

## Iteration 187 (reloccheck consistency) - 2026-12-14

The 40 `[consistency]` findings in MATCH functions, classified; all functions stay exact (relocation targets only).
- send_auth 0x47f860 (gcdkeyc.c): real source/ordering error. MSVC's C front end orders the two calls of `rand() ^ current_time()` by declaration, whatever the operand order in the source (measured both spellings, int/unsigned prototype and temporaries: no effect). Declaring `current_time` ahead of `<stdlib.h>` makes the build call rand first like the original. Fixed.
- Sky::Sky 0x4758f0: real error (chain direction). Chained zero/one stores run right to left, so the original's first store is the highest index of each group; written `m[1] = m[2] = m[3]`, etc. Fixed.
- GameScreen1E9C::BuildRects 0x42d710: real error. Right edges are `w + x` (fld x; fadd w), step*3 / step*4 and x+200 read the pooled float literals 3.0/4.0/200.0 (0x4e13dc/0x4e164c/0x4e1648) instead of our named statics (the compiler orders two static operands itself; a literal on the right keeps the original's fld step; fmul const). H4c_back/H4c_three/H4c_four are now unused. Fixed.
- GameScreen24FC::BuildRects 0x42f360: real error. Title rect bottom is `PITCH + top` (was TOP + top), back rect bottom `PITCH + BACKY`, column rect right edge `COLX + 430.0f` (was PITCH). Fixed.
- ReplayMenu::BuildRects 0x44c320 / Slot3 0x44cfb0 and SlotMenu::BuildRects 0x44fad0 / Slot3 0x450be0: real error, same operand order as above (`TITLEW + LEFT`, `SLOTW + COLX`, `LEFT + 200.0f`) and the Slot3 title x is its own 54.0 constant (FA1_TITLEX / A_TITLEX at 0x4e19a8 / 0x4e19dc), not the named LEFT constant (a pooled literal on the right made the compiler load DAT_0056aea8 first). Fixed (FA1_BACKW / A_BACKW now unused).
- CarEmitterB::SpawnCore4 0x47aa00: real error (static initialiser order inv1 before inv2). Also the scale is the pooled literal 256.0 applied after the static reciprocal; SpawnCore2/3/5 had the same `[consistency: no majority]` pattern and got the same literal. Fixed.
- Empty string `""` at 0x4e1344 vs 0x5070b0 (Car::LoadCarIni, LoadTiresIni, Car::FUN_00465e90): class (a), not fixable by naming. The three sites are `std::runtime_error`'s inlined `exception("")` (the pooled literal, 0x5070b0 = DAT_005070b0), while our hand-written c_str() fallbacks `""` model std::string::_Nullstr's function-local static (0x4e1344). One symbol `??_C@_00A@?$AA@` serves both. Tried: unk_45e480.cpp's seven `""` sites through a `static const char` helper keeps every function as exact and removes that TU's literal sites, but the finding stays because the symbol->address majority is global; a real fix switches every hand-written c_str/`""` site in all TUs to a shared static helper (shared header). Left as a lead; FUN_00457b10 (unk_4563e0.cpp) uses both objects in one function.
- Merge review (iteration 187): reloc-consistency fixes accepted (37 of 40; the 3 left are std::runtime_error's
  exception("") vs our std::string empty-string static sharing one literal symbol: lead). Review cleanup: the
  definitions left unused by the literal rewrites (H4c_back/three/four, FA1_BACKW, A_BACKW, C2/F4/F5_k256) are removed,
  each named in a comment line with its value and original address; the four files stay as exact as before.

## Iteration 188 (data aliases) - 2026-12-14

reloccheck findings 144 -> 133 (0 definite); MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 unchanged.
- g_shadowPlanes/_s_planes (0x509500) and g_proj/_s_verts (0x5096f8): real double naming. The header declared `extern g_shadowPlanes` / `g_proj` for the functions while the TU defined file statics `s_planes` / `s_verts` for the same memory. Now one definition each under the extern name in unk_46fdf0.cpp (ShadowPlane got ClipPlane's empty ctor/dtor, ClipPlane is a typedef of it). Both findings gone, all functions as exact as before.
- g_shadowVertexBase/g_shadowVertexCount (0x5096cc): not a wrong mapping. The original uses 0x5096c0 (Base: Prepare zeroes it first, EmitVertex reads it as the new index) and 0x5096cc (Count: incremented first, read by Prepare as mesh->vertexCount, WORD load at 0x471335). Names and header addresses are right; the finding is a consistency artifact of the NONMATCHING ProjectMeshes/Prepare pairing (our counter groups schedule differently, runs pair Base with Count). Left; it ends with those two functions.
- Vtable aliases 0x4e1384 (ConfigEntry/NamedBase/NamedHolder), 0x4e1fb4 (ShadowInterface/StageAnimator/StageAnimatorBase), 0x4e2c78 (six error classes), 0x4e4328 (their __TI2): harmless. Each group is classes of identical shape (virtual dtor only, or virtual dtor + one pure slot; std::string/ErrStr members), so their scalar deleting dtors are byte-identical and the linker's /OPT:ICF folds the dtors and then the vtables and throw infos (the same folding as 0x48e660). Our slot lists are identical per group; no class differs. Left as three-name duplicates (headers outside this iteration's scope; the three ShadowInterface/StageAnimator/StageAnimatorBase are very likely one original class).
- The `""` lead: solved by spelling. The original's hand-style c_str() fallbacks are std::string::c_str()'s `_Nullstr()` (a function-local `static const char`, 0x4e1344), a different object from the pooled literal "" (0x5070b0) that std::exception("") stores. New include/nullstr.h `NullStr::Get()` (one function-local static, one symbol across TUs) replaces `ptr ? ptr : ""` in every hand-written c_str / fallback in the non-menu TUs and headers (stage.h, loading_replay.h, unk_4137c0.h, unk_465e90.h, unk_4666a0.h plus 28 sources). All functions stay exact; the five `""` findings (LoadCarIni, LoadTiresIni, FUN_00465e90, FUN_00457b10, Stage::Stage/MeshSetLoader::Load) are gone. The alias line on Config::ParseString (0x4e1344: `??_C@_00A` + the real std::string _Nullstr statics) remains: it is one object, listed because config.cpp still has the real std statics under their own names; harmless.
- Lead for the menu-screen files (not touched: unk_42c2b0:215, unk_44ea60:145, unk_441370:435, unk_43d770 `== ""`/AssignB("")): their c_str fallbacks still say `""`; switch them to NullStr::Get() when that work merges.

## Iteration 188 (menu constants) - 2026-12-14

Float-constant `[alias]` / `[consistency: no majority]` findings of the menu-screen files; every function stays as exact as before (relocation targets only). Rule used: an address in .rdata (0x4e1000..0x4f1000) is a pooled `__real@` literal, so several files' statics there are one literal; an address in .data (0x4f2000+) is a real global.
- Literals written as such (definition left as a comment line with value and address): 10.0 (0x4e1330, A_/FA1_BACKMARGIN, H4c_margin, H4D_FITPAD, NR_Margin), 20.0 (0x4e1654, A_/FA1_MARGIN, H4c_trim), 430.0 (0x4e169c), 420.0 (0x4e16a0), 8.0 (0x4e1644, A1_Up, H4c_gap), 73.0 / 64.0 (0x4e165c / 0x4e1658, H4D_TIMEOFS / DATEOFS: literal on the right keeps `fld COLTIME; fadd lit`, which also ends the COLTIME/COLDATE no-majority split), SME_ROWPAD 16.0 and SME_COLW 400.0 (0x4e15c4), C4_SEP ": " / C4_SPACE " " (pooled string literals 0x4f75c8 / 0x4f2e40; Slot3 stays NONMATCHING with the same 3088 differing bytes).
- Same-file duplicates merged into one static: H4c_mid -> H4b_valueX (0x4e1608; as a literal `300.0f * s` flips the original's `fld const; fmul s` order, and 300.0f - 8.0f would fold), NS_X/Y/Step -> NR_ (0x4e170c/1704/1708), A1_RowY/RowStep/LabelX -> A3_TOP/PITCH/X and A4_ARROW_X -> A3_ARROWX (0x4e17d8/17dc/17ec/17f4), TF_SLIDE -> TSE_SLIDE_MS (0x4e18b0), RAND_SCALE -> kInv32767 (0x4e22b4).
- ServiceMenu::Frame: SME_ROWY / SME_COLX are the .data globals SMD_TUNEY / SMD_TUNEX (0x4f9fa0 / 0x4f9f9c): one definition.
- Merge review (iteration 188): both accepted. The three menu-file c_str fallbacks (unk_42c2b0, unk_441370, unk_44ea60)
  also use NullStr::Get() now, so no `ptr ? ptr : ""` spelling of std::string's _Nullstr is left (files as exact as
  before). Open lead: ShadowInterface/StageAnimator/StageAnimatorBase are probably one original class (identical
  vtables folded at 0x4e1fb4); unifying them touches shared headers.

## Iteration 189 (shadow relocs/class) - 2026-12-14

- unk_46fdf0.cpp reloccheck (71 `[NONMATCHING ...]` findings, all ParallelShadow::Prepare / ProjectMeshes / RasteriseObject): all pairing noise, none a wrong reference. RasteriseObject (14): the built and original target multisets are identical (same matrix 0x509600 elements, read in a different order: pure permutation). Prepare (55): the same permutation of 0x509640/0x509680 matrix elements and g_shadowSphere (0x5096e8..f0) fields, plus six unpaired residues at the run edges, again the same objects; ProjectMeshes (2) and the Base/Count alias are the already documented iteration 188 artifact. They end with those functions' match; no source change.
- ShadowInterface / StageAnimator / StageAnimatorBase are ONE class: new include/stage_animator.h (StageAnimator: virtual dtor, pure Update, float stamp at +4). Evidence: the three had the same vtable 0x4e1fb4 (the base's own vtable: its only user is the constructor 0x4bb130, which stores the vptr and -1 at +4); that constructor was StageAnimatorBase, the vtable's slots were ShadowInterface's, and the derived classes TexScroller (0x4764c0) and WaterAnimator (0x46fa80) already used StageAnimator; no other users of the three names existed. (VC6 release builds here carry no RTTI type descriptors for them; checked by use, not RTTI.) ShadowInterface/StageAnimatorBase and their comment lines stay in unk_46fdf0.h / unk_4ba440.h / unk_476490.h as notes pointing to the shared header; the fakematch throwaway derived class in unk_46fdf0.cpp keeps its `ShadowInterfaceImpl` name. The stamp is written with `*(int*)&stamp = -1` (the same bit pattern the water animator reads back as an int).

## Iteration 189 (NONMATCHING relocs) - 2026-12-14

reloccheck NONMATCHING findings of 9 files (36) classified; 3 real errors fixed, rest pairing/scheduling noise (functions all as close as before).
- Real, fixed: Stage::Stage 0x40c9b0 (0x130 = DAT_005012f8 * 1.42 literal, not the static: original loads the .data global first), StageScene::LoadEffect 0x410720 (the lake effect loads data/global/effects/lake.ini, not water.ini: wrong string), Stage::FUN_00417540 0x417540 (10.0 * literal -2.0, was two statics).
- Noise (same instruction both streams, only the stream position of the reload shifted): ShadowUpdater::Update (the six q.m scale stores match the original's e88/be8 alternation exactly; the built run is offset by 12 bytes, periodic code), Screen1378::Slot3 (the 585/450/210 hoisted row constants, ": " vs " " pushes, 142/54 Print args are the same set; the device-pointer reload sits earlier), RaceMode::FUN_0048b080 (the title static at 0x5653b0 is read in the original, our Vec2 static is that object; list loop loads in a different register order), StageGrid::FillCells (100.0/25.0 loops pair one loop off), StageScene::LoadEffect Fx2UV block, WindowRain ctor (0.75 vs 0.0624 pairing across the u/v accumulator).
- Scheduling, not wrong objects: U40A850Prop::Fn Shared stores (the compiler emits sphere first whatever the source order; writing minX first: 189 -> 193 insdiff lines, reverted), Wheel::UpdateForces limLon (original computes fabs(slip*DAT_00509418) before peakLon*9.81; `(limLon = peakLon * 9.81f)` inside the compare gave 178 -> 183 insdiff lines, reverted).
- Merge review (iteration 189): both accepted. Notable: StageScene::LoadEffect's lake effect loads lake.ini, not
  water.ini (a behavioural error the byte match could not see: only the pushed string address differs). The now-unused
  extern declarations of DAT_004e13cc / DAT_004e13fc are dropped (both files as before). Open type question: the
  StageAnimator slot at +4 is written as int -1 by the base ctor and as int by WaterAnimator, but as a float clock time
  by TexScroller; whichever type it gets, one pun remains (today: float, punned in the ctor and WaterAnimator).

## Iteration 190 (relocset) - 2026-12-14

New tools/relocset.py: order-insensitive relocation-target multiset per function (built vs original), the NONMATCHING counterpart of reloccheck.py (which skips the 997 unpaired fields there). reloccheck.py's survey is now a function (`survey()`) both tools share; its output is unchanged (105 findings, 0 definite). Seeded check: putting water.ini back into StageScene::LoadEffect makes relocset print the pair `ours only 'data/global/effects/water.ini'` / `original only 0x4f5140 'data/global/effects/lake.ini'`.
Rules: strings/floats compared by bytes against an unclaimed original target; symbols with no learned address absorb one original-only leftover; targets inside the function and jump-table slots are dropped on both sides; the `__except_list` fs:[0] operand is dropped. Caveat: a data symbol used only by NONMATCHING functions gets its address from its own (shifted) pairing, so it can be learned wrong (g_shadowVertexBase/Count below).
Before: `--all` 2 MATCH + 7 NONMATCHING functions differ (of 61 NONMATCHING, 7). After the one source fix: 1 MATCH (the asm-kept import thunk, no reloc in `_emit` bytes) + the same 7.

| Function | Difference | Verdict |
|---|---|---|
| MenuManager::BuildRects 0x43d1b0 (MATCH) | built had the raw pointer `(const char*)0x4f8efc` (no relocation), original relocates to the string | real: now the literal "data/menu/optionsmenu.ini"; still MATCH |
| FUN_004a4b06 0x4a4b06 (MATCH) | original jump through the import slot 0x4e100c, our `_emit` bytes have no relocation | expected (asm-kept linker thunk) |
| ColBody::Collide 0x41ca70 | original has 3 CPMask::Mask call sites, ours 2 | expected: VertMask inline expansion merged (documented mask-loop tail merge) |
| Screen1378::Slot3 0x43b1d0 | original one more FUN_00405380 call and one more DAT_0056b0ac reload | expected: case-arm tails merged by VC6 (iteration 117/136 notes); same string ids |
| CarObject ctor 0x45e480 | original calls 0x403ba0 (std::string append(s, n)) once more; ours-only ShadowObject ctor is a name collision of two classes called ShadowObject (the TU-local one is 0x4ba5a0) | expected inline-expansion difference (+ tool artifact of the shared symbol name) |
| ParallelShadow::Prepare / ProjectMeshes | g_shadowVertexBase/Count resolve to 0x5096cc in the learned map, original 0x5096c0 | artifact (iteration 188): names and addresses in the source are right |
| AIDriver::FUN_0049c130 | ours loads DAT_004e134c (0.0) twice, original shares the zero in st(0) | expected (documented in the function's notes) |
| FUN_004abf30 | ours calls `_Eos` twice, original inlines it | expected (documented inline-site hunt, iterations 85/123) |

No wrong string, constant, global or callee is left in the 61 NONMATCHING functions.
- Merge review (iteration 190): accepted. No raw absolute-address casts are left in src (grep for `*)0x4xxxxx/0x5xxxxx`:
  0 hits). relocset.py joins the per-iteration checks (`python3 -I tools/relocset.py --quiet`: 7 of 61 NONMATCHING
  functions differ, all explained above).

## Iteration 191 (Stage raw offsets)

2026-12-14: all 157 `AT(T, off)` uses in src/unk_40c790.cpp are typed member accesses; the three AT macros are gone (ATP, the Sprite-internal accessor, stays: 32 uses on the two new Sprites).
- Stage ctor: plain members (texCache, modelCache, list98/listac/listc0, vec1c, vec188, unk194/198, cells19c, sky, obj6b0, sprites 0x6b4/0x788/0x908 fields by Sprite member, sprite9dc/9e0, unk9e8, unka00/a04/arra08, unk130c, unk1364, aiPath, owned13a4, query13c8.unk24/unk28, unk24d0, sounds24d4).
- stage.h: the BYTE pad85c blob is now waterfallLoaded 0x85c, waterfallTex[2] 0x860, river1Loaded 0x868, river1Tex[2] 0x86c, river2Loaded 0x874, river2Tex[2] 0x878, lakeLoaded 0x880, lakeFrames[0x20] 0x884, lakeTex 0x904 (offsets checked by StageOffsetCheck); unk9e4 (int) became Texture* carEnvTex.
- LoadEffect and SceneSetup::FUN_004137c0 run on the whole Stage: `Stage& st = *(Stage*)this`.
- Type conflicts (cast at the use, not guessed): obj18 SVirtual* vs void* from the model; sky SSky* vs Sky*; obj6b0 SVirtual* vs WeatherEffect* (Rain/Snow); aiPath SAiPath* vs StAiPath*; cells19c StageLoader* vs StCell*; vec1c (StVec3 floats) is copied/zeroed with integer moves (Bits() int view); name StString vs TmpString.
- Scene bytes 0x1b8..0x22c (inside StageScene, whose EH-derived layout puts vecA/vecB over the 0x1d0 position/0x1dc ints) get a view struct StSceneState in the cpp (Live(scene)); the three floats at 0x1b8 are read raw (SceneVec3): any struct view of them makes VC6 share this+0x1a0 and SceneSetup goes 213 -> 982 differing bytes. StTexCache+0x14 (0xe8) is written through IV (unk_40c9b0.h not editable here).
- Exact counts unchanged: Stage::Stage 4909, FillCells 1694, Build 12, LoadEffect 1245, SceneSetup 213.

## Iteration 191 (raw offsets) - 2026-12-14

Raw-offset member access replaced by typed members (all exact/NONMATCHING counts unchanged):
- unk_45e480.cpp: Car::ResetControls / Car::FUN_00464800 now go through CarObject members (new members in unk_45e480.h: unk1338.., unk1354[8], unk1bcac[4], EmptyInts8 unk1bcbc, unk1f114.., CarSlot12 slot12[8], unk1f2b0[9]). 38 of 39 CAR_AT uses gone. Left: SetObjectField (vector at +0x1bcd4 is vector<MaterialSprite*> in CarObject but its elements are objects with an int at +4; type conflict, CAR_AT kept for it).
- unk_403c90.cpp: ReplayFiles got real members (label, unk20..unk34, date, driver, otherPlayers, flags, empty); H6Player/H6Car/H6Snapshot views typed. 23 of 24 H6AT uses gone. Left: `rec.d = H6AT(float, p, 0x1a20)`: the member form copies with mov, the original loads it with fld (match breaks, 202 bytes).
- unk_414fe0.cpp (16 AT) and unk_416240.cpp (13 AT): all gone; members added to StageSounds (unk_414fe0.h) and StageSoundLoader (unk_416260.h).
- unk_4af230.cpp: Sprite members (unk10.., unk40/50/60/70 float[4], unk80, unk9c, unkb4.., name, texture) replace WORD(); FLOAT macro kept for two uses of Sprite+0x80 (int member in Sprite, float in use: conflict).
- unk_4856e0.cpp: SOUND_AT kept (2 uses). GameView members for the sound objects (moveSound/selectSound at +0x139224/+0x139294, which lie inside sounds[0]) match the three users, but any added declaration in unk_481390.h flips the StageConfigLoader::LoadConfig (0x411600) reactor (6-9 differing bytes); the same happened for a Car::unk1080 member, so unk_481390.h is untouched.
- unk_41b9e0.cpp: casts on RespBody/U40A850Body/Car/stage replaced (RespBody::pos is a Vec3, vel, force, torque, force2, torque2, centre, inertia; RespCar view (limit at +0x1080) in unk_41ef60.h; ImpStage bounce/grip/surfaceActive tables; U40A850Body contacts/contactCount/inertia). Left raw in FUN_0041fc60: the F()/SP()/V() accesses to mat/hit*/maxImpact/centre/force2/torque2/invMass and `F(st, 0x1080)`: typing any of them moves the differing-byte count (1549 -> 1536..1550) or breaks 0x41d7d0 (FL invMass); ImpStage::speedThreshold exists but is unused for that reason.
- Merge review (iteration 191): both accepted (about 259 of 272 raw-offset uses typed; byte-neutral). Type-conflict
  leads recorded above (Stage obj18/sky/obj6b0/aiPath/cells19c/name, StageScene's EH layout over 0x1d0, Sprite::unk80
  int vs float, CarObject::vec1bcd4 element type, GameView::sounds[0] +0x139294 needs unk_481390.h which flips LoadConfig).

## Iteration 192 (Car raw offsets) - 2026-12-15

CF(T, off) in src/unk_45e480.cpp: 170 uses -> 15 left (macro kept). All typed through CarObject members (include/unk_45e480.h):
- car.ini region 0x10dc..0x1338 now has the CarIniView names (steeringSpeeds .. wiper2Pivot, float/RawVec3/int only: no destructor members), plus skipInput 0x1334. unk1c730 (0x1c730, 0x1c734, unk1c73c[4], unk1c74c[4]), tractionMask 0x1ec4 (|= 2 front, |= 1 rear), unk1ec8/ecc, unk1eb4 (int), unk1f158/unk1350 (BYTE), unk1ffc, unk200c, unk2020/2024, unk2048, unk2074/78/7c, unk20a8 split out of byte blobs; every offset is pinned by typedef checks at the end of the header.
- blk14e8 is now CarStageRef (empty ctor/dtor, `stage` at +0x14 = Car+0x14fc); spring[4] is `EmptyBlock<0x34>` specialised with named fields (springConst/bump/rebound/rest/suspMin/suspMax/dampMode/dampRate; typedef CarSpring). A separate struct type for it gave other ctor/dtor symbols (+4 differing bytes), so the specialisation keeps the EmptyBlock<52> symbol.
- Float members read as ints (copies the original does with mov): `*(int*)&bodyParam` (BodyObject arg, typing as float converts with ftol: +7 bytes), tireMass, ffFrictionOffset/CenteringOffset (wheel[i].unk278/320/324), alphaA/alphaB (lampA/lampOpacity), frontBumperLength/rearBumperLength (damper mode).
- Type conflicts: lamp0.on (CarLamp int) holds a pointer (`*(int*)(lamp0.on + 0x60) = v14`); LightRec::unkc/unk10 receive `(int)ms` and `*(int*)ms`.
Constructor stays NONMATCHING 13661 bytes / 8622 differing (exact baseline). Typing every use gives 8638: VC6 reschedules the Set2f bump/rebound sources (typed 8629, or 8624 per line) and the damper pairs 0/2/3 (8623 each); with them raw (destination `&spring[k].bump` typed) the count is 8622. Left raw: those 8 + 6 CF() reads (lines ~821-837) and `CF(BYTE, 0x130 + i * 0x330)` in ~CarObject (Wheel +0x108 lies in the unk4c blob of unk_46c2c0.h, a header outside this TU's own files; naming it there would type the use).
Search method: tools are fast (3 s per file compile), so hunk-level revert enumeration found the neutral set (g1+g4 raw hits 8622).

## Iteration 192 (Stage-area raw macros) - 2026-12-15

- unk_409690.cpp: BinkVideo::BinkVideo goes through BinkVideoLayout (new members format 0x00, height 0x08, srcWidth/srcHeight 0x20/0x24 filled by BinkGetSummary); the Sprite loop uses Sprite::unk9c/unk98/unk60. F() macro gone. Lever: a local `self` pointer made the jump after `height == 0xf0` thread (2 differing bytes); the view must be taken from `this` each time (`vid()` macro, undefined after the ctor). All 9 functions MATCH.
- unk_416f30.cpp: PropStage::Load uses typed members (new in unk_416f30.h: stageCount 0x04, name 0x08, list98 0x98 / texCache 0xd4 blobs passed to ModelBlob, f13a0, animal 0x13a4); AT_ gone. Stage::FUN_00417540: AnimStageView (local struct: speedA..limScale 0x234..0x248, cur/ms/active, pos/vec1384/dir, AnimWord w139c/w13a0 int-or-float, animal, recs (V24), trace, mode/histCount/histCursor/hist[64]) replaces every F(); the F macro is gone. Side effect: still NONMATCHING but closer (2339 -> 2334 bytes, 1861 -> 1802 differing, insdiff --norm 269 -> 225 lines); the original already read these as members of one object.
- unk_40c790.cpp: StTexCache::unk14 (unk_40c9b0.h; d[0x20] kept at 0x20 bytes) replaces IV(&texCache,0x14); StCell x/y/z; StMeshMats vertCount/triCount; sky-model node id/position via SceneNode; material list and mesh materials via Sprite (unk98/unk14, unk40 bits); all 26 ATP uses on the two Sprites (sprite9dc, b) typed (Sprite members; the int stores into float members go through Bits()). Counts unchanged: Stage::Stage 4909, FillCells 1694, Build 12, LoadEffect 1245, SceneSetup 213.
- Left raw (reason): IV(node,0x124)/0x128..0x130/0x11c and IV(p,0x130) (light/sign/part kinds of different SceneNode subclasses sharing offsets: no single type), IV(p,0xc)&0x80 (SceneNode::flags is a byte; the int test would be a byte test), FV(p,0xa4/0xb0) and FV(c,..)/FV(obj,..) in FillCells (StageLoader/GridCell float views: iteration 147 found typed lists lose the inner-loop strength reduction), IV(m->tree,0x24) (StColTree opaque), IV(p,0x118) throw (name, reloads in the original), IV on DAT_0056b0c8+0x3680 (Net stage table), ATP(sky,int,0xf60..0xf68) (SSky vs Sky conflict), SceneVec3 (0x1b8 floats, SceneSetup 213 -> 982 if typed), VEC/VECP/VECT (pointer vectors at fixed offsets: Stage members exist for some (objs28 etc.) but the typed-vector views are the levers that gave the current counts).
- Not tried for lack of compile budget: IV(p,4)==1 as SceneNode::type in the two collision loops.
- Merge review (iteration 192): both accepted. A rewritten history line in unk_416f30.cpp (iteration 161, macro
  spelling updated) was restored verbatim. Type leads: CarObject floats copied by plain mov (bodyParam, tireMass,
  ffFrictionOffset, ffCenteringOffset, alphaA/B, bumper lengths) are read as `*(int*)&member` — their real type may be
  int or the copies whole-struct; BinkVideo's layout is reached by a `vid()` cast macro (a local pointer moved one jump):
  the layout belongs in BinkVideo itself. Wheel+0x108 (car dtor) needs include/unk_46c2c0.h (shared): left raw.

## Iteration 193 (Car types) - 2026-12-15

Question: are the mov-copied CarObject floats really int? No: LoadCarIni reads bodyParam (CarBody mass, 0x41bab0 takes float mass), tireMass, ffFrictionOffset/CenteringOffset, alphaA/B, frontBumperLength, rearBumperLength with config.GetFloat, and arithmetic uses fld (invTireMass = 1/tireMass, alpha * 256 through FloatToInt), so all stay float.
- Fixed typed (constructor stays 8622 / 13661): wheel[i].unk278/320/324 = tireMass/ffFrictionOffset/ffCenteringOffset are plain float copies (VC6 emits the mov pair here, the pun was never needed); BodyObject(part, float mass, ..) takes bodyParam as float (the old +7 ftol came from the int parameter, not the float member). Local BodyObject declaration only; the 0x41bab0 ctor symbol is not emitted from this TU.
- Kept pun, comment added: lampA/lampB/lampOpacity int copies of alphaA/alphaB (float locals: 8759, norm worse; direct alphaA stores likewise); SetSpringDamp mode int from frontBumperLength/rearBumperLength (float mode by value 8751, by reference 8732). Not a struct copy: the rate half of the same pair is fld/fstp.
- CF() count 15 -> 12: the three damper int reads now typed (`*(int*)&frontBumperLength` etc.); the rate reads CF(float, 0x11b4/0x1278) stay raw: typing them alone gives 8629, the int reads alone are neutral. Bump/rebound pairs typed through frontBump[]/frontRebound[]/rearBump[]/rearRebound[]: 8634 (VC6 schedules them differently; SetSpringC with frontConst[] is fine, so not a typing issue of the arrays themselves; cause unknown). Wheel +0x108 in ~CarObject still needs unk_46c2c0.h.
- Acceptance: match MATCH 2024 / NONMATCHING 61, reloccheck 0 definite (105), relocset 7. ~20 compiles.

## Iteration 193 (Stage types) - 2026-12-15

Stage member type conflicts of iterations 191/192 resolved with the real classes (include/stage.h, src/unk_40c790.cpp); all counts unchanged (Stage::Stage 4909, FillCells 1694, Build 12, LoadEffect 1245, SceneSetup 213, 42 functions MATCH exact otherwise):
- obj18 is `SceneNode*` (the sky-model node; deleted through its virtual destructor), cells19c `StCell*` (forward-declared in stage.h; the cast to StageLoader* is gone), sky `Sky*` (the three direction stores at 0xf60..0xf68 are now `Bits(sky->direction.x/y/z)`; ATP on the sky is gone), obj6b0 `WeatherEffect*` (new RainEffect / new SnowFall assigned without cast), aiPath `AiPath*` (real class of unk_481390.h; `new AiPath` replaces StAiPath, whose declaration in unk_40c9b0.h is now unused). Forward declarations suffice: no new include, so the rallytrophy.h-level reactors are untouched.
- Not changed: name stays StString. `struct StString : TmpString` (the base destructor does the Tidy, removing the `*(TmpString*)&st.name` cast) changes the EH states: Stage::Stage 4909 -> 6505 differing bytes. Reverted. The two `*(TmpString*)` casts (name, path) remain.
- Stand-ins SSky and SAiPath are now unused in stage.h (kept as comment-carrying declarations); SVirtual still types objs28/38/134/144.
- Merge review (iteration 193): both accepted. The stand-ins left unused (SSky, SAiPath in stage.h; StAiPath in
  unk_40c9b0.h) are now comment lines naming their addresses and replacements.

## Iteration 194 (names: Car/CarInput/Player) - 2026-12-15

Member functions named by address got names from their strings, fields, callers and the range docs. Renames only (declaration, definition, calls, the SYMBOL marker of SetSuspensionPreset and the /alternatename of GetAiPath); comment lines are unchanged. Left as FUN_ for thin evidence: Player 0x491350/0x4913e0/0x491410/0x491430/0x491450 (reset/save-restore of unk1a50..unk1a68, direction unknown), CarInput 0x458a50 (button28 has no reader), 0x458a90 (DAT_0050130c has no reader), 0x458ad0 (replay restart), Car 0x469630 (shadow casters plus environment map, no single role).

| class | address | name | evidence |
|---|---|---|---|
| CarInput | 0x458b30 | Update | FFB decay of +0x68, drives the four ForceEffects every 100 ms, calls the gear-shift path (range doc 0x458b30) |
| CarInput | 0x4588d0 | StopEffects | SetParameters(0,0,0) on the four effects, feedback and timers cleared |
| CarInput | 0x458940 | ClearOneShots | zeroes button28/cameraButton/resetButton; called every frame before Update |
| CarInput | 0x4589b0 / 0x4589d0 | SetSteerLeft / SetSteerRight | Poll cases 6/7 (action names 0xa9/0xad), steerLeft/steerRight; DigitalSteering calls both |
| CarInput | 0x4589f0 / 0x458a10 | SetThrottleDigital / SetBrakeDigital | Poll cases 4/5, throttleDigital/brakeDigital, mirror the analog SetThrottle/SetBrake |
| CarInput | 0x458a30 | SetHandbrake | Poll case 8, handbrakeDigital read by Update |
| CarInput | 0x458a40 | SetReverse | Poll case 15, button24 read only by ShiftGears: shifts to gear -1 below speed^2 100 |
| CarInput | 0x458a60 | RequestCameraChange | cameraButton consumed by the race loop: cycles DAT_00501328 over the six camera presets |
| CarInput | 0x458ab0 | RequestReset | resetButton consumed by the race loop: Slot13 reset if the car is nearly still |
| CarInput | 0x458a70 / 0x458aa0 | ToggleMirror / ToggleGauges | flip DAT_00501308 (read by the rear-view mirror code) / DAT_00501310 (read by DrawGauges) |
| CarInput | 0x458ac0 | StepFollowedPlayer | adds +-1 to `step`, which the race loop adds to m_followed |
| CarInput | 0x4590d0 / 0x4591c0 | ShiftGears / ApplyGearRequests | auto gear choice with 1.4 s up/down timers (human) / replay ShiftBy(step)+ShiftTo(gearRequest) |
| Player | 0x490fb0 | SetName | strcpy into name; callers pass profile/record names |
| Player | 0x491110 | SetRetired | sets flagged/flagTime (-60000 when cleared); callers pass retire=1 with the race time |
| Player | 0x491130 | CreateCar | new AIDriver + new Car(setup, ...) stored in car, car->player = this |
| Player | 0x4912a0 / 0x491370 | ResetRaceState / ResetStageTimes | lock, clear sample rings and car state, flagTime=-60000 / clear split table (60000 steps) |
| Player | 0x491df0 / 0x491e10 | UpdateAI / GetAiPath | forwards to AIDriver::FUN_0049c020 / returns car->sub->aiPath |
| Player | 0x491f70 | GetStageTime | (&stageTimes)[unk1a50]; results table sorts and formats players by it |
| Player | 0x491620 / 0x491490 | QueueSample / HandleMessage | queues a type-0 sample into the pending ring / one network message, returns its length (existing comments) |
| Player | 0x4916a0 / 0x491950 | ApplyReceivedSamples / InterpolateInput | takes the received samples over and steps the car to `time` / interpolates the two samples around t into the car inputs |
| Player | 0x491e20 | SimulateStageTimes | per-split times of an AI opponent from the skill table with rand() error (existing comment) |
| Car | 0x4670c0 / 0x4672c0 / 0x467440 | StartSounds / StopSounds / UpdateSounds | range-4666a0.md: Play+AddSource loops / Stop+RemoveSource / per-frame pitch and volume |
| Car | 0x464530 | AttachStage | stores the stage, light level, skid textures, wetness and emitter textures |
| Car | 0x464800 | ResetState | zeroes skid marks, history rings, messages (messageTime -60000); called from Player::ResetRaceState |
| Car | 0x4654f0 / 0x465530 / 0x465550 | SetReplayMode / LoadReplay / SaveReplay | range-4649f0.md (recorder.Start / Load / Save) |
| Car | 0x4658a0 / 0x465d80 | SetState / SetState2 | apply a CarState / CarState2 packet (GetState/GetState2 are their existing counterparts) |
| Car | 0x452b20 | UpdatePointVelocities | body->FUN_004204f0 (point velocity) of four body points into point0..3 |
| Car | 0x452eb0 | UpdateSpringPoints | body-frame accelerations of the spring points and the two SpringFollower updates (range doc) |
| Car | 0x453940 / 0x454d10 | UpdateVisuals / UpdateDriverTilt | wipers, flaps, driver, lamps (own comment) / tilt of driver parts from the acceleration (header comment) |
| Car | 0x46bc90 / 0x46be50 | SaveSnapshot / RestoreSnapshot | copy setup, damage, wheels, lamps, meshes into snapshot[slot] / back via the five setters |
| Car | 0x4590b0 | ShiftToSelectedGear | drive.ShiftTo(drive.SelectGear()) |
| Car | 0x4581f0 / 0x458590 / 0x458690 | CollectNearbyGeometry / CollideWithCar / ApplyCarCollisions | stage->Collect over the body's box sphere / box test of two cars counts hits / applies counted hits to the body |
| Car | 0x4697c0 / 0x4699d0 / 0x469a00 | UpdateLighting / UpdateShadowTarget / RenderShadow | ambient colour into part nodes / shadowTarget.Update / shadow->Render |
| Car | 0x469e20 / 0x469ea0 | ClearPartPositions / UpdateSurfaceMix | range doc / per-wheel dust-surface mix weights accumulated and normalised |
| Car | 0x46a200 / 0x46a850 | DrawGauges / FlushMessageQueue | gauge needle textures (DAT_00501310) / queue.Flush(time) |
| Car | 0x4688f0 / 0x468980 | RespawnAtCheckpoint / RespawnAtIndex | range-46a8a0 doc: checkpoint +-delta / Checkpoint idx, both call PlaceAt |
| Car | 0x468720 / 0x4689b0 | DetectStuck / UpdateCheckpoints | stuckState/stuckTime thresholds then RaceMode::Slot13 / checkpoint plane test, passed++, player times |
| Car | 0x468bd0 / 0x468c00 | EnableTyreTracks / DisableTyreTracks | tracks=1 + trail Expire / tracks=0 |
| Car | 0x464c10 / 0x464ef0 | SetupMirrorCamera / DrawMirror | rear-view mirror camera / second scene pass (range doc F1) |
| Car | 0x468c40 / 0x468c70 / 0x4693a0 / 0x4695c0 | ReloadTextures / BuildVisibleParts / SetMaterialMode / SetBodyAlpha | texture Upload+Reload / hide bits on parts / live vs saved materials / alpha fade*0.75 |
| Car | 0x45a850 / 0x45a890 | RepairAll / RepairBody | range doc and header comment |
| Car | 0x45b2c0 / 0x45b390 / 0x45b900 | BeginFrame / EndFrame / Update | timing setup, accumulator zeroing / acceleration, emitters / step (range docs) |
| Car | 0x45cc30 / 0x45da60 | PlaceAt / SetBrake | places at a StartPosition then 100 PhysicsStep(0.01) settle steps / brake = forceBrake ? 1 : a |
| Car | 0x465e90 / 0x466500 / 0x466520 / 0x466590 / 0x466610 | LoadTyreDynamics / SetGearingPreset / SetSuspensionPreset / SetBalancePreset / SetSteeringPreset | tire<N>dynamics.ini load (data/global/dynamics) and the four preset setters, value[0..4] (range-4649f0.md) |

## Iteration 194 (names: RaceMode/Game/AI/RaceScene/StageSounds/GameView/G9_Game) - 2026-12-15

Member functions named by address now carry names from their bodies, callers and strings. Code, declarations and
calls only; comment lines (history quoting the old FUN_ names) are unchanged. Left as FUN_ for thin evidence:
RaceScene 0x411170 (visible-set pass, role unclear), 0x411460 (one virtual hook call), StageSounds 0x4161c0-0x416220
(index accessors with no caller), RaceMode 0x486f80 (message id 0x118 unknown), 0x48cca0 (message screen, trigger
unclear), G9_Game 0x434dd0/0x434df0 (menu entries not identified), AIDriver 0x49c100, 0x49d060, 0x49d720, 0x49d950,
0x49d970, 0x49e3d0, 0x49f1f0, 0x49f400, 0x4a0420, 0x4a0e60, 0x4a1050.

| Address | Name | Evidence |
|---|---|---|
| RaceScene 0x411260 / 0x4112a0 / 0x4112e0 | SyncElements / SetRace / StepElements | loops over elems calling Sync() then Finish(); Set58(race, this); Fn(step) |
| 0x411320 | ReloadModels | modelRoot.Reload + modelTextures.Upload; caller RaceMode reload after device restore |
| 0x411350 / 0x411490 | RenderSky / UpdateSky | far plane 3000, renders sky object then sky->Render; sky->Update(dt) |
| 0x4114c0 / 0x411520 | CollectNearPoint / CollectInSphere | grid cell items added to the collector when near the point / inside the sphere |
| StageSounds 0x416010 / 0x416050 / 0x4160c0 | PlayAll / StopAll / UpdateAmbient | Play/Stop of ambientTrack and all point sources; ambient timer with random min/max time and volume |
| GameView 0x452380 / 0x452470 | UnlockCarsForRank / UnlockCarsForRankEach | MarkCarUnlocked(car) by finishing rank (1/2/3 vs 1/3/6 per difficulty DAT_0050132c); callers: single local player vs loop over local players |
| RaceMode 0x48f500 | ResetFlaggedPlayers | flagged 5 s, no car contact: player->FUN_00491110(0,0) |
| 0x486130 / 0x486200 / 0x486650 | AttachStage / StopRecorders / ReloadModels | Car::FUN_00464530(stage) per car; Car recorder mode 0 (Stop); stage and car model reload with the device |
| 0x48e720 / 0x48e770 / 0x48e7b0 | StartSounds / StopSounds / UpdateSounds | per car: sources Play / Stop / Car::UpdateSounds(dt); callers at race start, end, draw |
| 0x48e4c0 | DrawCursor | MouseCursor.tga quad at the mouse point |
| 0x48e840 / 0x48e9b0 / 0x48eb20 / 0x48ecf0 / 0x48ee00 | DrawSliderLeft / DrawSliderRight / DrawSliderBar / DrawSlider / AdjustVolume | glyph cells and bar scaled by n (0..100) composed by 0x48ecf0; 0x48ee00 clamps 0..100 with a sound |
| 0x487200 / 0x4873b0 | DrawBars / DrawBarsLeft | m_bars (onscreenbars.tga) / m_barsLeft quads |
| 0x488420 | UpdateSplit | 3 s split tracker, SplitDelta against fastest other player |
| 0x4877a0 / 0x487b50 / 0x487920 | DrawRaceTime / DrawLapCounter / DrawDistance | "%i%i:%i%i:%i%i" time; "N/M" lap text; km or miles text |
| 0x487560 / 0x488690 / 0x4880f0 | DrawStandings / DrawPlayerStatus / DrawPosition | rank, name, time table; name + status strings; "N/6" |
| 0x487080 / 0x487e00 / 0x488880 | DrawCarMessage / DrawLapTimes / DrawNameTags | message ids 0x172-0x179 from Car state; record, run, last lap, best lap rows; tags over other cars |
| 0x4890e0 | WaitingScreen | status line (waiting for players / start), returns ready |
| 0x4899a0 / 0x48b080 / 0x48b620 / 0x48c7e0 | RallySummary / PointsScreen / ReplayBar / AwardsScreen | state 3 summary; points per rank (DAT_004ff054) + qsort; seven buttons with TAB toggle; text chosen by the awards flags |
| 0x489300 / 0x48d7f0 | InGameMenu / OptionsMenu | resume/options/restart/quit entries; four volume sliders + back |
| Game 0x4309b0 / 0x4309d0 | SaveHighscores / Run | records save of highscores.hs; game.ini load, front-end loop, cleanup (called from WinMain) |
| 0x430eb0 / 0x430f60 / 0x431c50 / 0x431f40 | DeleteTextRenderers / BuildFrontEnd / ReleaseFrontEnd / CreateUiResources | five TextRenderers freed; ImageMainMenu.tga, line sprites, labels; releases screens; MenuItems/pacenotes/Flags/surebox sprites |
| 0x432e10 / 0x434300 / 0x434e00 | RunMainMenu / RunNetworkGame / LoadMainMenuLayout | returns chosen entry 0..6; loading0.tga + net.StartSession; data/extras/mainmenu.ini rectangles |
| 0x435430 / 0x4355a0 | DrawCursor / DrawMainLine | cursor quad of sprite1390d8; 512x32 strip of linemain |
| GameView 0x432a00 / 0x432b30 | GetMenuItems / SwitchMusic | returns menuItems; OpenStream of music set with crossfade |
| G9_Game 0x434a50 / 0x434ba0 | RunReplays / RunDemo | ReplayMenu Run + RunAttract; data/replay/demo.ini ghost race |
| AIDriver 0x49ba70 / 0x49bf50 / 0x49bfa0 / 0x49c020 | Reset / ClearTick / UpdateForward / Update | clears state like Init; per-tick accumulators; flat normalised forward; per-tick driver (called by Player) |
| 0x49c130 | UpdatePathTarget | target point and lateral offset along the path |
| 0x49d480 / 0x49d4b0 / 0x49d510 / 0x49d560 | SetCarSteering / SetCarPedals / SteerToAxis / FindNearestSegment | write Car steer/throttle/brake; steer / wheel angle clamped -1..1; nearest AI segment index |
| 0x49f1e0 / 0x49f560 / 0x49f790 / 0x49f7d0 | UpdateStuck / UpdateStuckState / SetSkill / UpdateWander | stuck state 1..4 timers; skill[3] from DAT_00500d78 by difficulty; random wander of the 0x124-0x130 factors |
| 0x49fee0 / 0x49ffa0 / 0x4a1390 | CheckObstacles / ScanObstacles / BuildObstacleCorners | speed gate then scan; fills obstacles[]; eight world-space box corners |

Verification: see the commit message for the matcher, reloccheck and relocset results.
- Merge review (iteration 194): both accepted (about 147 member functions named; 34 left FUN_ with reasons). Least
  certain names, to recheck when better evidence turns up: RaceMode::InGameMenu/PointsScreen/AwardsScreen,
  AIDriver::UpdatePathTarget, GameView::UnlockCarsForRankEach, Car::UpdateSpringPoints/SetMaterialMode,
  CarInput::SetReverse/ToggleMirror.

## Iteration 195 (names: free functions A) - 2026-12-15

Free functions (and a few members of that range) named by address got names from their strings, callers and library identity. Renames only (declarations, definitions, calls, the four SYMBOL markers of nonport.cpp); comment lines unchanged. The rename map is tools-free: `ren195A.py` (code parts only, skips comment lines and `extern "C"` lines). Left as FUN_: 0x4a17b0 (single RET, no caller), 0x490ad0 (folded empty constructor), 0x4327d0 (extern "C" with SYMBOL and /alternatename, a rename would need the marker and pragma changed; role: front-end release).

| address | name | evidence |
|---|---|---|
| 0x402c90 | DebugLogStub | empty; called with printf formats ("other exception %s", "file error: %s %s"); the 1.00 logger 0x470cf0 compiled out |
| 0x403140 | ConstructPointer | VC6 std::_Construct for pointer elements |
| 0x404d50 | LoadLanguageList | reads data/language/language.ini: NumLanguages, LanguageName/Initials/Id NN |
| 0x405090 / 0x4052f0 | LoadLanguageTexts / FreeLanguageTexts | data/language/language_<name>.txt lines into the 0x1a3-entry table / frees them |
| 0x405330 / 0x405350 / 0x405360 / 0x4053a0 | GetLanguageName / GetLanguageCount / GetLanguageInitials / GetLanguageId | return the arrays filled by 0x404d50; used by the setup dialog combo |
| 0x405380 / 0x405390 | GetText / GetLanguage | text-table lookup (range docs call it GetText), current language index |
| 0x4053e0 / 0x405410 / 0x405440 / 0x4054f0 | IsSeparator / SkipComment / ReadStatement / ReadWord | the ';' statement reader: separators ' ' \t \n \r , { }, '#' skips the line |
| 0x4203e0 | CrossProduct | the cross-product expression, used for torque = force x arm |
| 0x42a210 | MenuScreen2A8::ApplyDetailSettings | caps bit, render state, draw distance from the detail settings |
| 0x4263f0 | AddCreditLine | flushes the parsed credits line into the credit-line vector |
| 0x435b60 | Game::DrawMenuFrame | rows of the menu strip plus a cap strip (body comment) |
| 0x437220 | Game::ConfirmDialog | confirmation dialog, -1 while open (twin 0x437770) |
| 0x439080 | GetDefaultPoint | copies the shared default HudPoint DAT_00579bd0 |
| 0x450a70 | DrawCaret | the definition was already SlotMenu::DrawCaret; the NameMenuGame caret declaration follows |
| 0x456820 | ViewManager::UpdateFollowCamera | eases the smoothed eye/look offsets towards the preset, places the camera at the car |
| 0x457b10 | LoadCameraPresets | loads data/settings/camera.txt |
| 0x480740 / 0x480750 / 0x480770 / 0x480780 | current_time / SocketStartUp / SocketShutDown / goastrdup | GameSpy nonport.c: GetTickCount, WSAStartup(0x101), WSACleanup, malloc+strcpy; gcdkeyc.c already calls these names |
| 0x487b30 | FormatHudText | vsprintf into the HUD text buffer DAT_0056541c drawn by the distance/time code |
| 0x48e800 | RaceMode::GetTyreDynamicsId | DAT_004ff068[rally*10+stage], passed to Car::LoadTyreDynamics |
| 0x490820 | RecordTable::Save | writes data/highscores/highscores.hs, enciphered, when dirty |
| 0x495640 | TraceAxisGuid | empty release build of a debug trace of an axis GUID |
| 0x4a1820 | GetProductKey | decodes the stored key string, used for the GameSpy challenge response |
| 0x4a18d0 | LimitFrameRate | QueryPerformanceCounter + Sleep frame limiter |
| 0x4a1ad0 | StoreInstallPath | module directory written to the registry as HDPath |
| 0x4a3060 / 0x4a3170 | FillDisplayModeCombo / FillRefreshAndAntialiasCombos | setup dialog combo boxes 0x3e9 / 0x3f4,0x3f5 |
| 0x4a3390 | OpenWindowAndCreateSubsystems | OpenWindow, shaders, input, sound, game |
| 0x4a3930 / 0x4a3a00 | LoadShaderFile / ShutdownSubsystems | loads data/shaders/*.sha into memory / frees files and deletes the subsystems |
| 0x485a50 | CompareByStageTime | was CompareByFUN_00491f70 (Player::GetStageTime) |

Verification: match.py MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7. Script note: the comment-line skip must not treat `*(` code lines as comments (first pass missed one).

## Iteration 195 (names: free functions B) - 2026-12-15

Free functions named by address in 0x4a3b10..0x4c0d01 got names from their strings, bodies and callers (rename map: ren195B.py; code, declarations, calls and the SYMBOL marker of 0x4a7d30 only; comment lines unchanged). Left as FUN_ (thin evidence or by rule): 0x4a4ae0 (declared void, called by Startup, defined as SoundStaticInitializer; role of the call unclear), 0x4a4b06 (asm-kept import thunk), 0x4aabd0 / 0x4aabf0 / 0x4aac00 (compiler-generated static init and atexit destructor of the glyph-font globals), 0x4a95d0 (extern "C" fastcall destructor of WrappedGlyphFont), 0x4b78f0 and 0x4bc120 (members), and the already-named ones that only remain in `// original:` comments (0x4a4b10, 0x4a4bd0, 0x4a4e60.. file.cpp methods, 0x4b6ac0.. input, 0x4b2830.. SceneNode, 0x4b4530.. sphere, 0x4b8e50.. view).

| Address | Name | Evidence |
|---|---|---|
| 0x4a3b10 / 0x4a3e40 / 0x4a3fe0 | PlayBugbearLogo / PlayJoWooDLogo / PlayIntroVideo | BinkVideo of data/video/bugbear.bik, jowood.bik, intro.bik with the same skip loop |
| 0x4a3ca0 | RunGameFlow | Game object, network branch, the three videos, loading screen, game, options save; one caller in WinMain |
| 0x4a4170 / 0x4a4250 / 0x4a42e0 / 0x4a43b0 | ValidateProductKey / PromptProductKey / StoreProductKey / ProductKeyDlgProc | "XXXX-XXXX-XXXX-XXXX" hex check; DialogBoxParam 0x69 loop; obfuscated key blob with accepted bit; dialog edit 0x3f9 |
| 0x4a4440 / 0x4a45c0 | LoadSettingsFile / SaveSettingsFile | data/device.cfg, 0x98-byte Settings with magic, defaults when invalid |
| 0x4a4660 / 0x4a4870 | LoadProgressFile / SaveProgressFile | data/options.cfg, Progress block (current or older 0x1bc layout), key re-check |
| 0x4a49b0 | AutoDetectDetail | detail level 0-4 from renderer caps and video memory |
| 0x4a4cb0 / 0x4a5920 | FreeArchiveCaches / ArchiveHasEntry | deletes every FileArchiveCache; dir.bzf next to the path holds the leaf name |
| 0x4a5ec0 / 0x4a6050 | FileReadByte / FileExists | File::Read(1) fastcall helper; existence test (same name unk_403c90.cpp already used) |
| 0x4a7d30 / 0x4a7da0 | SaveFpuControlWord / GetFpuControlWord | forces 64-bit precision, saves the first word; 0x4a7da0 is the GetFpuControlWord in the same TU (header return type fixed to unsigned short) |
| 0x4aac50 / 0x4ac730 | PixelFormatBytes / SaveImageTga | format 0..7 to bytes per pixel; 18-byte TGA header with "Bugbear Entertainment Ltd." id, writes 24 or 32 bit |
| 0x4af230..0x4af730 | ReadModelInt / Byte / String / Float / Vector / Matrix / NamedValue / SkipModelChunkRest / ReadModelPart | File::Read of 4, 1, NUL-terminated string, 4 (float), 12, 64, value+name, remaining chunk bytes, full part record |
| 0x4af890 | ModelPartFlagsFromName | leading "_" or three digits to a flag mask (bits of n) |
| 0x4b2c30 | UpdateSceneWorldTransforms | walks the hierarchy: world = local with position, times parent world, or the view basis |
| 0x4b69f0 | PumpMessages | PeekMessage/Translate/Dispatch, WM_QUIT (0x12) clears the running flag |
| 0x4b6c10 | MouseHookProc | WH_MOUSE hook: cursor position, button down/up flags |
| 0x4b73b0 | SetKeyRepeatEnabled | stores DAT_0057bc58, which lets the keyboard hook accept auto-repeat key-downs |
| 0x4b7670 / 0x4b76c0 / 0x4b7710 / 0x4b7730 | AnsiToWide / WideToAnsi / CopyAnsiToWide / CopyWideToAnsi | MultiByteToWideChar / WideCharToMultiByte with len-1 termination; the Copy variants are null-checked wrappers |
| 0x4b7750 | SetRegistryString | RegSetValueExA REG_SZ, E_FAIL on error |
| 0x4c0d01 | atexit | CRT atexit: callers register static destructors |
- Merge review (iteration 195): both accepted (101 free functions named; files both agents touched merged by applying
  ren195B.py on top of A's version, counts checked per file). The rallytrophy.h declaration of 0x4a7da0 now has the
  definition's return type (unsigned short GetFpuControlWord); reactors stayed exact.

## Iteration 196 (Stage/41b9e0 raw macros) - 2026-12-15

IV/FV/VECP and the offset form of VEC/VECT are gone from src/unk_40c790.cpp, F/SP/V from src/unk_41b9e0.cpp (no header outside stage.h touched).
- Stage pointer-vector members got names from their use and VEC(member) views them (the shared 0x4bc680 insert is unchanged): objs28 -> sceneObjs (stage objects and lights), objs38 -> blockObjs (model-1 track blocks: Place/Prepare/Refresh, grid entries), ptrs48 -> colObjs48, ints58 -> colBlocks (collision model objects), ints68 -> preloadObjs (list given to modelCache.Preload), ints78 -> partObjs (type-3 parts), owners88 -> signs (holds StSign, dtor type kept), objs134 -> gridEntries, attach154 -> colModels. Renamed in stage.h (declarations) and unk_40c790.cpp only; offsets unchanged.
- StCell (cpp) got entries (+0x60, StEntryVec) and colModels (+0x80, StPtrVecIns) with an offsetof/sizeof check; FillCells' c->x/c->z read through StCell.
- SceneNode already types type/flags/position/boundsA/name: IV(p,4), IV(p,0xc)&0x80, NameOf (name.ptr), boundsA.a.y/b.y (sign extent) and name.length (IV(p,0x11c): the "start" name length 5/7) use it. StNodeKind : SceneNode adds kind 0x124 (1 sun light, 2 city light), colB/colA/param130 0x128..0x130. StNetRaces (GameView race table, 0x5e8 per race, stage first), StColTreeStats (+0x24), StGridCircle/StGridPoint30 (FillCells list 2/3 objects) are cpp-local views; lists 4 objects are SceneNode.
- unk_41b9e0.cpp FUN_0041fc60: all 25 uses go through U40A850Body (pos, mat, invMass, force2, torque2, centre, maxImpact, hitPos/hitImpulse/hitNormal) and ImpStage::speedThreshold; offsets pinned by ImpOffsetCheck. `this->pos` is spelled out (local Vec3 pos shadows the member).
- Counts: 40c790 Stage::Stage 4909 -> 4907, FillCells 1694 -> 1693 (typed reads, byte-neutral otherwise; the other three and the 42 MATCH unchanged); 41b9e0 FUN_0041fc60 1549 -> 1538 differing (1842 -> 1840 bytes), the other three unchanged; 18/18 and 42/42 marked functions as before. Not bisected which edit gave the small drops (budget).
- Left: nothing raw in either file except the `(BYTE*)p + 0x14/0x20/0xb8/0x124` pointer casts of Stage's ctor (not macros).

## Iteration 196 (names: remaining members) - 2026-12-15

Member functions still named by address got names from strings, ini keys, sprite files and callers (rename map: ren196.py; code, declarations and calls only, comment lines unchanged; the two `extern "C"` free-function views FUN_00485400 / FUN_00434dd0 / FUN_00434df0 keep their address names). Classes renamed with a dated comment at the declaration: T_56b0b8 -> NetSession (DirectPlay peer + lobby session, host/join, settings message), T_56b980 -> RenderPluginLoader (loads device/bbdx8.dll, BeGetDevices). Skipped (the file is edited by another agent): Stage 0x414fb0 (checkpoint by index, proposed GetCheckpoint), Stage 0x416ec0 / 0x416ef0, RaceScene 0x411170 / 0x411460 (declared in stage.h), CarBody 0x41bed0, PhysBody 0x41c390 (unk_41b9e0.cpp). Still FUN_ for thin evidence: CarInput 0x458a50 (button28 has no reader), 0x458a90 (DAT_0050130c no reader), RaceMode 0x486f80 (message 0x118 unknown), AIDriver 0x49d970 / 0x49d060 etc. (not in this list).

| address | name | evidence |
|---|---|---|
| ViewManager 0x456660 / 0x4566e0 / 0x456780 / 0x4569e0 | SetTarget / PlaceCamera / SelectView / UpdateZone | header comments; sets car+stage; places eye/look from the preset, resets smoothing; view 0..8 or -1 auto; zone scan after >5 frames |
| Game 0x430cf0 | CreateTextRenderers | five GameFont objects (CounterFont, mpFont16/20/32, mpfont32ariel); pair of DeleteTextRenderers |
| Game 0x435710 / 0x435880 / 0x4359f0 | DrawQuitLine / DrawSelectLine / DrawLongLine | 256x32 / 512x32 / 1024x16 strips of sprites loaded from linequit.tga / lineselect.tga / linelong.tga |
| Game 0x435ca0 | DrawMenuFrameLong | DrawMenuFrame twin with the linelong strip |
| Game 0x435de0 / 0x435f50 | DrawLineBox / DrawLineLoadSave | 512x512 / 512x128 quads of linebox.tga / lineloadsave.tga |
| Game 0x436ed0 / 0x437040 | DrawConfirmBackground / DrawMainMenu | surebox.tga at (256,320)-(768,448); video, title, seven labels, frame, cursor (own comments) |
| G14_Game 0x4368a0 | ConfirmExit | yes/no dialog (texts 0x21-0x23) raised by Esc (DAT_0057ba43) and by the main menu's last entry before leaving |
| G9_Game 0x434dd0 / 0x434df0 | RunOptionsMenu / RunHighscores | MenuManager::Run (RaceOptionsMenu, detail settings, SoundMenu embedded) / GameScreen1E9C::Run (highscorebox.tga, DrawRanking); front-end entries 2 and 3 |
| MenuGame 0x432a40 | RenderVideo | video->Render(device) |
| MenuManager 0x43cb50 | ApplyDetailSettings | forwards to MenuScreen2A8::ApplyDetailSettings |
| MenuScreen 0x438d00 | DeleteItemRects | destroys every UIRect in m_items |
| NetRace 0x482010 / 0x482510 / 0x482bf0 / 0x484100 | BuildStandings / CloseLobbyAndSendGrid / FlagAuthFailure / DrawPingIcons | own comment; host clears m_connected then SendGrid(1) before SendState(3); sets unk182c=15 from the gcd_authenticate_user failure callback; DrawEntry per entry with 2-ping |
| NetSession 0x4853d0 / 0x485400 / 0x485610 | IsLobbied / HostSendSettings / ResendSettings | returns m_lobbied; host: SetApplicationDesc + settings message (type 2); same message when unk10 was flagged |
| Sound system 0x4989c0 | OpenOutput | AIL_open_digital_driver + 3D provider fallback, "No Sound" |
| RenderPluginLoader 0x4bbf60 / 0x4bbff0 / 0x4bc120 | LoadPlugin / SelectDevice / UnloadPlugins | LoadLibrary + "BeGetDevices"; keep one plugin's device; FreeLibrary of all |
| RecordTable 0x48ffd0 / 0x490010 | GetRecordSkip3 / GetRecord | index ((group*11+2 + list [+3]) * 23 + class) * 10 + rank; the first returns the list offset by 3 (stages 4+) |
| StageSounds 0x4150b0 | AddSplit | checkpoint placement object (digits in the name) -> 0x48-byte checkpoint record; StStageRaw already calls it AddSplit |
| StageSounds 0x4161c0 / 0x4161e0 / 0x416200 / 0x416220 | GetRollSound / GetGroundSound / GetSlideSound / GetBrakeSound | surface slot i (0..15) of the arrays loaded from the Roll / Ground / Slide / Brake ini keys |
| Player 0x491350 | ClearRetired | flagged = 0, flagTime = -60000, car material mode 0 (counterpart of SetRetired) |
| Player 0x4913e0 | ResetRallyProgress | stage index, place, unk1a28 cleared + ResetStageTimes; called per player at rally start |
| Player 0x491410 / 0x491450 / 0x491430 | ClearChampionship / SaveChampionship / RestoreChampionship | clears rank/points pair (unk1a54, unk1a60) and its backup (unk1a68, unk1a64); copies pair to backup at rally start; copies back on retry |
| CarInput 0x458ad0 | UpdateDemo | called instead of Update in demo/replay: step = 0, gearRequest = -10, effects restarted |
| CarObject 0x455ec0 / 0x4560a0 | LoadWipers / LoadRainDrops | loads wipers.bmf / rain_drop.bmf of the car directory (own comments) |
| Car 0x469630 | DrawCar | called per car by RaceMode::DrawCars: shadow casters prepared, then the car is drawn if visible |
| AIDriver 0x49c100 / 0x49d950 / 0x49f400 | ComputeSteer / ProportionalSteer / UpdateTractionLimits | value passed to SetCarSteering; (skill+tuning) * error * gain; wheel slip values give unkb4 (throttle cut) and unkb8 (brake relief) used by SetCarPedals |

Verification: match.py MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck, relocset as recorded in the report.
- Merge review (iteration 196): both accepted, no file overlap. Stage/41b9e0 raw-offset macros gone (Stage::Stage
  4909 -> 4907, FillCells 1694 -> 1693, FUN_0041fc60 1549 -> 1538). About 50 members named; T_56b0b8 -> NetSession,
  T_56b980 -> RenderPluginLoader. Least certain: Game::RunOptionsMenu/ConfirmExit, AIDriver::ProportionalSteer,
  RecordTable::GetRecordSkip3, Car::DrawCar, CarInput::UpdateDemo. Open: Stage 0x414fb0/0x416ec0/0x416ef0, RaceScene
  0x411170/0x411460, CarBody 0x41bed0, PhysBody 0x41c390 were skipped (files owned by the other agent this round).

## Iteration 197 (Stage/Car leftovers) - 2026-12-15

- Names: CarBody 0x41bed0 -> UpdateInertia (inertia = rot with rows scaled by scaleInv, times rot transposed; called from the ctor and only there; declaration, definition, call in src/unk_41b9e0.cpp / include/unk_41b9e0.h). The other six were NOT renamed because they have call sites or declarations outside this agent's files: Stage 0x414fb0 (src/unk_4807d0.cpp, include/unk_481390.h; proposed GetCheckpoint), Stage 0x416ec0 / 0x416ef0 (src/unk_48f130.cpp, src/unk_48f670.cpp, src/unk_416e70.cpp, include/unk_481390.h), RaceScene 0x411170 / 0x411460 (src/unk_491fb0.cpp, src/unk_464ab0.cpp, src/unk_459230.cpp, src/unk_411170.cpp, include/unk_411170.h, include/unk_481390.h), PhysBody 0x41c390 (src/unk_4654f0.cpp).
- Raw casts: unk_40c790.cpp Stage::Stage/FillCells `(BYTE*)p + 0x14/0x20/0xb8/0x124` and the `e->d[1] + 0xb8` / `o + 0xb8` forms are SceneNode::position / local / boundsA.c and a file-local `StModelNode : SceneNode { StMeshList meshes; }` (+0x124); byte-neutral (Stage::Stage 4907, FillCells 1693 as before). unk_45ad10.cpp: the five emitter `Update` casts are typed W4_CarView members (spray, smokeB, dust, debris, exhaust), PlaceAt's `world + 0x10` is SceneTransform::m[4] (the up row), Stage+0xa00 is a file-local W4_StageLength view (unk_481390.h's Stage does not declare it and is not editable here); all counts unchanged. unk_45e480.cpp: CarLightPart::intensity (+0x130) replaces five raw stores in SetLightIntensity; the two name assigns go through `&((SceneNode*)p)->name`.
- Left raw: LOADER (StageScene+0xd4, member in unk_40c830.h), PlaceAt `(W7_Block*)this + s + 0x5a` (array at Car+0x1680 not a view member), modelCache `Game + 0x139424` (Game::models in unk_4303e0.h, not included here), wheel+0x108 in ~CarObject (needs unk_46c2c0.h), `***(int***)(mesh + 0x34)` glow sprite store, ShadowView name assign, the tyre cursor anchor, and the CF() reads documented in iterations 192/193.

## Iteration 197 (raw casts elsewhere) - 2026-12-15

Raw-offset accesses outside the excluded files replaced by existing members or file-local views with offsetof / array checks (no header touched). Done:
- MenuGame::rankText (0x1390bc, already declared in unk_450ee0.h) instead of the cast in unk_43a390 (Screen1378::Slot3), unk_44ea60 (SlotMenu::DrawField), unk_445e80, unk_42e930 (GameScreen24FC::DrawField).
- Game+0x2dcc / +0x2dd0 views: SlotMenuGameView (C_Profile / SlotStore union, unk_44ea60), SaveMenuGameView (SaveGame*, unk_42e930), ReplayMenuGameView (ReplayStore*, unk_44b930); ServiceGameView (SlotMenu at +0x2008, unk_445e80).
- Game+0x1393e4 / +0x139404 textures (RaceGameView, unk_490950), +0x13948c TorqueMultiplier (CarGameView, unk_46a8a0), +0x139488 paceNotes (HudGameView, unk_40b0c0), +0x3aec StageTable and +0x3680 StageRecord (unk_4856e0 line ~2700 and STAGES).
- unk_46fdf0 ParallelShadow ctor: the vertex-clear loop uses EffectVertex members (color, u2, v2, normal) with an index loop; still exact.
- unk_4741a0 SkidMarks: `this + 0x90` is `seg - 1` (the ring cursor starts one segment before seg[0]); exact. The per-vertex store block through `mark` stays raw: typed seg[i].v[j] members compile to 660 bytes against 696.
Left raw (not touched): unk_445e80 SMF_Rally table at Game+0x39a4 (the form keeps the offset out of the lea; a view member folds it), the +0x367c / +0x3680 / +0x3aec casts in unk_4856e0 (lines ~1704-1850) and unk_491fb0 (0x3680, 0x1393e4 / 0x139404 / 0x139424, 0x2dcc / 0x2dd0, stage + 0xd4 / 0x1c4), unk_4243b0 (this + 0x120 / 0x168), unk_416f30, unk_409690, unk_452530 (this + 0x1390c0 / 0x1390c4 = Game text renderers), unk_452b20 / unk_4666a0 (Drivetrain at this + 0xdb8), unk_403c90 (GhostTrack / GhostLog accessors), unk_4af230 FLOAT(), unk_4856e0 SOUND_AT, unk_416240 Read at r + 0x14 / 0x20, unk_4b2530 / unk_4ae4b0 / unk_4aa430 / unk_414fe0 / unk_420490 / unk_43d770 (budget).
Header-level conflicts: Game (unk_4303e0.h) declares save as GameSave* and replayStore as GameReplays* (untyped data[] bodies), while unk_44ea60.h / unk_44d260.h / unk_44b930.h see the same pointers as SlotStore / C_Profile / SaveGame / ReplayStore; GameView (unk_481390.h) has no members at 0x2008, 0x2dcc, 0x3680, 0x3aec (BYTE unk0[0x3aec] + stageTable), 0x139488, 0x13948c, 0x1393e4; MenuGame (unk_450ee0.h) names 0x1390c4 `text` where Game calls it smallText (0x1390c8 is Game::text) and has no member for +0x2008 / +0x2dcc / +0x2dd0. A shared Game view in one header would remove all the file-local views.
- Merge review (iteration 197): both accepted, no overlap. The per-file Game views (SlotMenuGameView, SaveMenuGameView,
  ReplayMenuGameView, ServiceGameView, RaceGameView, CarGameView, HudGameView, StageTableGameView/StageRecordGameView)
  are interim: next step is one Game layout in the header (GameView in unk_481390.h has BYTE gaps at +0x2008, +0x2dcc,
  +0x2dd0, +0x3680, +0x3aec, +0x1393e4, +0x139488; MenuGame calls +0x1390c4 `text` where Game calls it smallText) so
  the views can go. Renames still open: Stage 0x414fb0/0x416ec0/0x416ef0, RaceScene 0x411170/0x411460, PhysBody 0x41c390.

## Iteration 198 (Game layout) - 2026-12-15

- Reachability: GameView (include/unk_481390.h), MenuGame (include/unk_450ee0.h) and Game (include/unk_4303e0.h, GAME_FULL_LAYOUT) are not reachable from include/rallytrophy.h, but unk_481390.h is included by nearly every TU, and these two headers feed the declaration-count reactors.
- Done in include/unk_450ee0.h (MenuGame): `slotMenu` bytes at 0x2008 + `GetSlotMenu()` (SlotMenu is defined after this header, so raw storage plus a typed accessor), `SaveGame* save` (0x2dcc), `ReplayStore* replayStore` (0x2dd0), forward declarations. Removed the file-local views SaveMenuGameView (unk_42e930), ReplayMenuGameView (unk_44b930), ServiceGameView (unk_445e80), SlotMenuGameView (unk_44ea60: ProfileOf / SlotStore now cast MenuGame::save). All four files keep their counts (44ea60 12/1, 42e930 10/0, 44b930 12/0, 445e80 21/1).
- NOT done, reverted (reactor): any member added to GameView in unk_481390.h flips StageConfigLoader::LoadConfig 0x411600 (6-9 bytes; tried: front members alone, tail members alone, accessors dropped, GameSound size kept, 1-4 unused externs in unk_411170.cpp: 9/3/6/9 bytes, none exact; same chaotic symbol-count behaviour as iteration 176). So RaceGameView, CarGameView, HudGameView, StageTableGameView / StageRecordGameView, NameMenuGame and the unk_491fb0 / unk_4856e0 Game-field casts stay as in iteration 197. Prepared layout for when the LoadConfig tie is solved: slotMenu 0x2008, `SaveGame* save` 0x2dcc, `ReplayStore* replayStore` 0x2dd0, textures1/2 BYTE[0x20] at 0x1393e4/0x139404, models BYTE[0x3c] 0x139424, paceNotes 0x139488, torqueMultiplier 0x13948c, `GetStageTable()` (0x3aec), and `sounds[4]` with GameSound shrunk to 0x70 (it is 0x150 now, which puts `sounds[1]` at 0x139374; RaceMode::AdjustVolume 0x48ee00 is exact only because of that and would need sounds[3], the limit sound at +0x139374, once the size is fixed: the real call is the limit sound).
- Also reverted: MenuGame `union { text; smallText; }` + named 0x1390c0 / 0x1390c8 members flipped SaveGame::LoadSlot 0x44d6a0 (1220 bytes). Evidence for the naming stays: the Game ctor (0x430cf0) creates 0x1390c4 from fonts/mpFont32 (Game::smallText) and 0x1390c8 from fonts/mpfont32ariel (Game::text); the menu screens' `m_game->text` reads 0x1390c4, i.e. it is smallText. A comment at MenuGame::text records this.
- Pointer-type conflict: the 0x2dcc object is one 0x614-byte heap object seen as GameSave (Game), SaveGame (unk_44d260.h, the real class: SlotRecord header + career body), SlotStore (unk_44ea60.h methods) and C_Profile (cpp-local, derives Player); 0x2dd0 is GameReplays (Game) / ReplayStore (unk_44b930.h, real) / ObjB / ProfileList. MenuGame uses SaveGame* / ReplayStore*; Game::save / replayStore in unk_4303e0.h stay GameSave* / GameReplays* (ctor/dtor fold with them).

## Iteration 198 (single raw casts) - 2026-12-15

Done (all per-file counts unchanged, no header touched): unk_452b20 H_Car gets `Drivetrain drive` at 0xdb8 (partial H_Drive struct removed); unk_4666a0 CarDriveView (CarSoundView has no member at 0xdb8); unk_4243b0 `net` (header member at 0x168; Reset's `int arg` is stored as `(NetRace*)arg`, header type conflict: arg is really a NetRace*) and MenuScreen8DCValueView at 0x120 (inside the header's six[] label array, role unknown); unk_416f30 `player->car` and `SV->recs`; unk_403c90 CarBody gets log/track members (offsetof checked); unk_4af230 FLOAT() gone: the float at 0x80 is `unk80` (header declares int, used as float power*100: conflict); unk_416240 NpfRec pointA/pointB at 0x14/0x20; unk_4b2530 `parts`/`objects` members of ModelFile; unk_4aa430 `&sprite`; unk_414fe0 StageSoundTables (roll/ground/slide/brake, 0x2c entries) view; unk_420490 / unk_43d770 ProfileNamesView at DAT_00501300+0x38 (two file-local copies, no shared header allowed this round); unk_409690 `device->textures`.
Left raw: unk_403c90 H6AT(float, p, 0x1a20) (member and *(float*)&p->unk1a20 forms lose the fld: now tagged `// fakematch:`), unk_4ae4b0 Mesh +0x28/+0x30 (MeshBufferSlots form -> DIFF, 2/3 match), unk_416f30 line ~232 parts walk (`mesh + 0x30`, volatile +4 steer; untyped model blob). Game-layout offsets: none in these files.
- Merge review (iteration 198): both accepted. MenuGame gained slotMenu/save/replayStore; four file-local Game views
  gone. GameView (unk_481390.h) members are blocked by the LoadConfig 0x411600 declaration-count tie, same blocker as
  the Game/Sprite unifications. Lead: GameSound is declared 0x150 bytes but the sources are 0x70 apart, so
  RaceMode::AdjustVolume 0x48ee00 matches by coincidence (sounds[1] lands on the limit sound at 0x139374); fixing
  the size should make it sounds[3]. Header type conflicts from the single-casts agent (MenuScreen8DC::Reset int arg
  that is a NetRace*, Sprite::unk80 int used as float, CarSoundView gap at 0xdb8, StageSounds gap hiding four sound
  tables, ModelFile::parts element type) wait for a header round. ProfileNamesView is duplicated in unk_420490 and
  unk_43d770 until a header owns it.

## Iteration 199 (LoadConfig tie) - 2026-12-15

- **Mechanism: StageConfigLoader::LoadConfig 0x411600's tie is a function of the number of symbols declared before it, modulo 64.**
  Probe (unk_411170.cpp alone, iteration-198 GameView header, ~110 single-file compiles): k unused `typedef int T<k>;` lines before the
  function. The three AppS tails (orig insdiff lines 1871 "data/stagetimes", 1909 buf, 1948 ".ini") each flip independently between the two
  register assignments of the `t.n` / `t.p` loads (all 8 combinations occur). The pattern over k = 0..72 has period exactly 64 (k = 64..72
  repeats k = 0..8), and it is the same with the lines at the file top (before every include) or right before the function, and with
  `extern int` lines instead of typedefs. 17 of 64 residues are exact (26 %, the "20-25 %" of iteration 108). Not the cause: unused `/D`
  macros on the command line (1-6 of them, any length: no change), identifier spelling/length (GameSound::FUN_0049b730 -> Play,
  torqueMultiplier -> a 30-character name: no change). So VC6's c2 breaks the tie through something keyed by symbol number mod 64 (a
  64-bucket table), not by names, heap addresses or source shape; this explains the "chaotic, non-monotone" counts of iterations 108/176/182
  and why preceding function bodies matter (iteration 183: their symbols count). Block-scope typedefs inside LoadConfig act differently
  (k = 2 no change, 5 and 7 flip all three); not pursued.
- Symbol weights measured against the table: file-scope typedef / extern / new forward class declaration 1; redeclaration 0 (iteration 182's
  redeclared externs); empty struct 8; each data member +1; a member function prototype with one parameter +2; an inline accessor ~4. The
  weights predicted every header variant below before compiling it.
- Not the same mechanism: SaveGame::LoadSlot 0x44d6a0 does not move for 0..66 typedefs before it, but flips (1220-1277 bytes, the ebp
  reload placement; 2063 vs 2053 bytes) when GameView embeds SoundSource members (array or named), as with the iteration-198 MenuGame union.
  SnowFall 0x474c50 flipped with that header too.
- Done (include/unk_481390.h): GameView gets the iteration-198 layout (slotMenu bytes + GetSlotMenu(), `SaveGame* save`, `ReplayStore*
  replayStore`, GetStageTable(), textures1/2, models, paceNotes, torqueMultiplier) plus `Sprite* flags` at 0x1390f8 (Game, MenuGame and
  unk_42c2b0's H4a_Game have it) and the four sounds by Game's names (soundMove/soundSelect/soundBack/soundLimit, GameSound at its real
  0x70 bytes). The redundant `class Sprite;` (defined above) is dropped. Symbol offset from the iteration-198 header: +2 (flags) +3 (four
  members instead of one array) = residue 5, exact; LoadSlot and SnowFall stay exact. GameSound stays a view of SoundSource (dated
  comment): SoundSource members would cost LoadSlot. src/unk_4856e0.cpp: AdjustVolume uses soundLimit/soundMove (sounds[1] at the old
  0x150 stride was the limit sound), SOUND_AT macro gone (soundSelect / soundMove).
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0; reloccheck 0 definite (105); relocset 7.
- Consequence: any later declaration change before LoadConfig in its TU has ~74 % odds to flip it. Before such a change, count its symbol
  delta: an offset of a multiple of 64 is neutral, and the exact residues relative to today's state are {0, 3, 4, 5, 23, 24, 26, 29, 30,
  34, 36, 37, 38, 41, 43, 45, 54} (mod 64). Settle with a natural, evidenced member/declaration whose weight lands in that set, and say so
  in a dated comment. Smallest experiment to settle LoadSlot's separate effect: GameView with one `SoundSource` member vs one 0x70-byte
  POD member of the same offset in unk_44d260.cpp alone, then the same with SoundSource's ctor/dtor declarations removed (EH "can throw"
  knowledge vs type layout).
- Not done: the file-local views RaceGameView (unk_490950), HudGameView (unk_40b0c0), CarGameView (unk_46a8a0), StageTableGameView /
  StageRecordGameView / NameMenuGame (unk_4856e0) can now use GameView members (none of those TUs holds LoadConfig).

## Iteration 199 (names: last members) - 2026-12-15

Renamed by script (/tmp/.../scratchpad/ren199.py: code part of lines only, comments and history untouched; 51 code lines in src/ and include/, including include/unk_481390.h, include/stage.h, include/unk_411170.h, include/unk_41c390.h, include/unk_4654f0.h). No `// SYMBOL:` marker existed for these members. Verification: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (one full run, reactors unchanged); reloccheck 0 definite (105); relocset 7; no comment line changed.

| Address | Name | Evidence |
|---|---|---|
| Stage 0x414fb0 | GetCheckpoint | returns `&table.items[index]` when 0 <= index < table.count, else 0; callers (respawn, progress interpolation) take `->position` / `->distance` of the result |
| Stage 0x416ec0 | LoadSaveBlock | reads the word at +0x13f0 and 0x80 words at +0x13f8: exact inverse of S10Stage::Save 0x416e70; called from the race reset with m_data (saved block) |
| Stage 0x416ef0 | SetReplayMode | stores the mode at +0x13ec (1 also clears histCount, 1 and 2 clear histCursor); ReplayRace::Reset passes 2 and GhostRace::Reset passes (mode != 0) + 1, right after Car::SetReplayMode with the same value |
| RaceScene 0x411170 | CollectVisible | Visit(Cell(view+5), ctx), adds the handle value to the draw context, Refresh when flagged; called with (view, DrawContext) right after ctx->ClearViews() and before drawing; also by the photo/replay cameras |
| RaceScene 0x411460 | UpdateWeather | forwards `hook->v4(device, view, ctx, this, dt)`; hook is the weather effect at +0x6b0 and slot 1 is SnowFall::Update (0x4751b0, ret 0x14, 5 args), per analysis/range-4741a0.md (0x411484 `call [edx+4]`); drawn in the scene pass with dtSec |
| PhysBody 0x41c390 | UpdateDerived | quaternion -> matrix m, world position + rotated offset (v224), Refresh, derived velocity vectors (v1cc, v1d8); called after SetState and after the airborne restore, before UpdateStep 0x41c540 |

Not renamed (no new evidence): CarInput 0x458a50 (one-shot button28, bound to action 14, no reader found) and 0x458a90 (toggles DAT_0050130c, no reader outside the file; action 17), RaceMode 0x486f80 (message id 0x118 text not identified).

## Iteration 199 (header type conflicts) - 2026-12-15

None of the changed headers (unk_43c590.h, unk_4666a0.h, unk_414fe0.h, unk_4af950.h, new profile_names.h) is reachable from rallytrophy.h, unk_481390.h, unk_4843e0.h, unk_450ee0.h or unk_4303e0.h (include-chain check), so the declaration-count reactors are not involved. Per-file counts of the 19 files that include them (unk_40c790 5 NONMATCHING, 4303e0 1, 43a390 1, 4563e0 1, 45e480 2, 4af230 1; total MATCH 299 / NONMATCHING 11) are unchanged after the round.
- MenuScreen8DC::Reset now takes `NetRace* net` (unk_43c590.h, unk_4243b0.cpp); no callers existed.
- CarSoundView (unk_4666a0.h): `Drivetrain drive` at 0xdb8 plus a BYTE gap 0xfa0..0xff4; the header now includes unk_46a8a0.h (needed by unk_40c790.cpp, which includes unk_4666a0.h without it). CarDriveView in unk_4666a0.cpp is gone (offsetof check kept).
- StageSounds (unk_414fe0.h): StageSoundSlot and roll/ground/slide/brake[16] at 0x1608/0x18c8/0x1b88/0x1e48 are members; the StageSoundTables view in unk_414fe0.cpp is gone.
- ModelFile::parts (unk_4af950.h) is `std::vector<EntryMesh*>` (the real element type). Tried `MeshVec parts`: its implicit ctor is out of line, so ModelFile::ModelFile (0x4af950) lost the inline vector zero-init (1232 vs 1227 bytes), and a plain `parts.Ins(...)` in Attach shifted scheduling (430 vs 434 bytes). Attach keeps `(MeshVec*)&parts` to reach the out-of-line Ins.
- ProfileNamesView moved to include/profile_names.h, shared by unk_420490.cpp and unk_43d770.cpp. No existing class header owns DAT_00501300 (it is an int[0x41] extern in rallytrophy.h, which cannot be touched).
- Merge review (iteration 199): all three accepted. The LoadConfig 0x411600 tie is a symbol count modulo 64 (17 of 64
  residues exact); the GameView member set that keeps it exact is tagged `fakematch:` at the iteration-199 comment in
  unk_481390.h (the members are real; only the choice of set is steered by the residue). Next: the remaining per-file
  Game views (RaceGameView, HudGameView, CarGameView, StageTableGameView/StageRecordGameView, NameMenuGame) can use
  GameView members; their member comments move with them as dated lines. The Game/Sprite single-definition leads
  (182/185) can be retried with the residue table. SaveGame::LoadSlot 0x44d6a0 has a separate sensitivity
  (SoundSource members in GameView), not a count.

## Iteration 200 (Game/Sprite single definition) - 2026-12-15

- **Game landed.** rallytrophy.h loses the opaque `Game` (`#ifndef GAME_FULL_LAYOUT`; its comment line kept, the member comments
  kept as a dated line); unk_4303e0.cpp no longer defines GAME_FULL_LAYOUT (line kept commented, dated); winmain.cpp includes the
  14 headers unk_4303e0.cpp uses (`#define _WIN32_DCOM` first, as the 182 patch); unk_403230.cpp forward-declares `class Game;`.
  The 182 patch's unk_41b9e0.h hunk (mesh_list.h -> forward declaration) was not needed and is not applied.
- Measured: removing the opaque Game is -15 symbols in every TU that includes rallytrophy.h. LoadConfig 0x411600's residue becomes
  49 of the iteration-199 table (typedef probes k = 0,1,4,8,12,13,16,17 not exact, k = 20 exact: only r = 49 fits). Unlike iteration
  182, SnowFall 0x474c50 and SaveGame::LoadSlot 0x44d6a0 flipped too; both follow the same mod-64 count in their own TUs (+15 and +79
  typedefs at the file top restore both). Of LoadConfig's 17 exact offsets, all but +5 and -4 (SnowFall) / +5 (LoadSlot) are exact for
  the other two as well, so the three reactors share most of their exact residues. FUN_004a2440 stays exact with the 14 includes at the
  top of winmain.cpp. Full run with only the Game change: 2021/2024 (those three DIFF).
- Settled in include/unk_481390.h (GameView) with 15 real Game members in two contiguous blocks: menuItems..sureBox at 0x1390d4
  (GameView::GetMenuItems returns menuItems) and fadeState..defaultMusicVolume at 0x13920c (GameView::SwitchMusic uses them), net
  residue 0; tagged `fakematch:` (dated) at the iteration-199 comment. Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0;
  reloccheck 0 definite (105); relocset 7. Names copied from include/unk_4303e0.h.
- **Sprite not landed.** The 185 patch applies over the Game state except the winmain hunk (re-placed by hand before RunGameFlow
  0x4a3ca0). Result: SnowFall and LoadSlot exact; LoadConfig 0x411600 flips (3/6 bytes), FUN_004a2440 flips (3099 bytes, 1973
  differing), and Game::BuildFrontEnd 0x430f60 is 3379 vs 3300 as in iterations 185/186. BuildFrontEnd does not follow the count
  (k = 1, 2, 7 typedefs: always 3379), so it stays the inline-budget blocker of iteration 186 and no residue choice can land Sprite.
  LoadConfig's change under the Sprite patch is not a pure count shift: the probes k = 0,1,2,4,5,7,16,32,52 leave no consistent
  residue (k = 7 should be exact for both remaining candidates and is not), likely because SpriteColor/SpriteMode bring destructors
  (EH knowledge, as LoadSlot's SoundSource effect of iteration 199). Patch not applied; analysis/leads/sprite_single_definition_185.patch
  still applies (winmain hunk by hand). ~50 single-file compiles, 3 full runs.

## Iteration 200 (Game views to GameView) - 2026-12-15

- RaceGameView (unk_490950, textures1/2), HudGameView (unk_40b0c0, paceNotes), CarGameView (unk_46a8a0, torqueMultiplier; the offsetof assert now names GameView), StageTableGameView (unk_4856e0, STAGES is GetStageTable()) are gone; their member lines stay as dated comment blocks where the views were. The raw `(char*)DAT_0056b0c8 + 0x3aec` StageTable casts (unk_4856e0, five sites) use GetStageTable().
- NameMenuGame::profiles is now `(ProfileList*)DAT_0056b0c8->replayStore` (GameView::replayStore, 0x2dd0).
- Kept (GameView has no member): NameMenuGame::caret (0x2008, CaretDrawer view of the SlotMenu; SlotMenu is not included in unk_4856e0 and its DrawCaret takes Color); StageRecordGameView records[] at 0x3680 and the raw `+0x367c` / `+0x3680` StageRecord casts (0x367c + stage * 0x5e8 differs from 0x3680 + (stage - 1) * 0x5e8 in codegen; GameView only has bytes unk2dd4 there). Next step needs a header slot: `StageRecord records[]` at 0x3680 in GameView (StageRecord is defined in unk_4856e0.cpp, 0x5e8 bytes).
- No header edited. Per-file counts unchanged (unk_490950 31/31, unk_40b0c0 13/13, unk_46a8a0 23/23, unk_4856e0 123 marked, 1 NONMATCHING: PointsScreen 0x48b080). Full results below.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; no `//` comment line lost (sorted diff against the original files).
- Merge review (iteration 200): both accepted. Game has one definition (the opaque rallytrophy.h Game is gone);
  LoadConfig, SnowFall and SaveGame::LoadSlot all follow a mod-64 symbol count in their own TUs, and residue 0 is
  restored with 15 real Game members in GameView (tagged fakematch:). Sprite stays parked: Game::BuildFrontEnd
  0x430f60 (3379 vs 3300) does not follow the count. Open question: NameMenuGame reads its profile list through
  GameView::replayStore (0x2dd0), which iteration 198 named the replay store; one of the two names is wrong — check
  what 0x2dd0's constructor builds. Next header step: StageRecord records[] at 0x3680 in GameView.

## Iteration 201 (field names: unk_481390.h) - 2026-12-15

- 71 placeholder members of include/unk_481390.h renamed (AIDriver 13, Car 14, Player 17, SampleBuffer 7, RaceMode 3, NetRace 12, AiNode 2, AiSegment 3) and all uses in src/ (code parts only; no comment line touched). No member added, removed, reordered or retyped. Left as offset names: Stage (stage.h has the full layout; names belong there), Sprite (render-state pairs, role unclear), DrawContext 0x174..0x190, MirrorView rows, Player 0x20/0x24/0x4c/0x50/0x1830/0x1834, AIDriver steering/avoidance floats (0x24, 0x98..0xb8, 0x110, 0x124..0x130), RaceMode 0x28/0x2c/0x44/0x54/0x238..0x24c, AiSegment 0x8/0x14/0x48.., and the BYTE padding arrays.
- Method: renamed in the header by class range, compiled all 175 sources (compile only), turned each C2039/C2065 into a rename of that line / enclosing function, repeated until clean. Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; the multiset of `//` comment text per file is identical to iteration 200 (checked against the original files).
- **0x2dd0 settled.** The Game constructor (0x430cf0, src/unk_4303e0.cpp: `replayStore = new GameReplays`) builds a 0x70-byte object whose methods are 0x404100 SaveReplay, 0x4042c0 SaveChamp, 0x404590 Write, 0x404930 Load (include/unk_404100.h: ReplayFiles; ReplayStore in unk_44b930.h is the same object). NameMenuGame's `ProfileList` calls 0x404930 (Load(index, slot), the replay-header read) and 0x404100: it is a replay-file view, not a profile list. `GameView::replayStore` is therefore the right name; `ProfileList` in src/unk_4856e0.cpp is the misnomer (a later iteration may rename that file-local class to ReplayFiles/ReplayStore; no type change needed, only the cast `(ProfileList*)DAT_0056b0c8->replayStore` becomes `(ReplayStore*)` or `->replayStore` directly with the Load methods).

| class | offset | name | evidence |
|---|---|---|---|
| AIDriver | 0x28 | segmentPos | `unk28 = t * len0 / total`, `(1 - unk28) * a->width + b->width * unk28` (UpdatePathTarget); the 0x2c comment in the header was misplaced |
| AIDriver | 0x18 / 0x1c | leftEdgeDist / rightEdgeDist | header comments (FUN_0049c130), signs flipped together |
| AIDriver | 0x34 | steerOffset | header comment, used in ComputeSteer `(unk110 - unk34)` |
| AIDriver | 0x7c / 0x80 | pathOffset / pathWidth | spline of node offsets (`Spline(a->offset, seg->offsetControl0, ...)`), interpolated width blended with unk88 |
| AIDriver | 0x104 / 0x118 | scanIndex / lastDt | `listeners[unk104]` in the opponent scan; dt stored by Update |
| AIDriver | 0x158 / 0x15c / 0x160 | stuckState / stuckTime / stuckCooldown | UpdateStuckState: `unkNNN = 1..4; unk15c += dt` |
| AIDriver | 0x180 / 0x554 | curSegment / obstacleCount | `unk180 = seg` (At(index)); `unk554 = 0` then `unk554++` per accepted obstacle |
| Car | 0x18 / 0x1c | steerRange / steerRange2 | SetSteeringPreset view in include/unk_465e90.h; AI divides by their mean |
| Car | 0xf80, 0x1338, 0x1340, 0x134c, 0x1350 | handbrake, throttle, clutch, steer, steerSet | views in include/unk_4654f0.h / unk_4666a0.h / unk_469630.h |
| Car | 0xff4 | viewOffset | unk_4666a0.h (x offset of the cockpit view); 0xff8..0x1008 stay (copied to DAT_00508d94..) |
| Car | 0x1bef4 | replayEndTime | `m_time < car->unk1bef4` hides the ghost; demo ends at `m_time + dt >= unk1bef4` |
| Car | 0x1c907 | finished | read by the session loop: `timer = 0x1388; phase = 1` |
| Car | 0x1c908 / 0x1c90c / 0x1f120 / 0x1f140 | messageId / messageTime / checkpoint / distanceDriven | unk_45e480.h and unk_468720.h views, header comments |
| Player | 0x2c | carModel | `unk2c = GetInt("CarModelNovice"...)` then `new Car(setup, unk2c, ...)`; MarkCarUnlocked(p->unk2c) |
| Player | 0x34 / 0x40 | isHost / roundState | header comments |
| Player | 0x181c / 0x1820 | hostClockOffset / reportedClockOffset | NetRace::SendUpdate clock offset message |
| Player | 0x1839 / 0x1884 | chatText / splitTimes | `strcpy(player->unk1839, data + 6)`; `MsgStage(stage - 1, unk1884[stage], ...)` |
| Player | 0x1a14 / 0x1a18 / 0x1a1c | bestLapTime / splitsPassed / laps | comments; `int laps = player->unk1a1c` (0x4807d0), `= DAT_00501468` |
| Player | 0x1a28 / 0x1a50 / 0x1a5c / 0x1a60 | results / resultCount / place / rank | SaveGame record (src/unk_44d260.cpp: results, resultCount, place, rank) |
| Player | 0x1a70 / 0x1a74 | assignedStartSlot / startSlotAssigned | `startSlot = unk1a70; unk1a74 = 0` (reset), set by the host message |
| Player | 0x1a7c | segmentIndex | range-49b630.md: current road segment index, `path->At(index)` |
| SampleBuffer | 0xb88..0xba0, 0x1724..0x1768 | lastFixTime, lastFix, pendingCount, newestFix, timeTo, timeFrom, interpolating | header comments |
| NetRace | 0x868 / 0x86c / 0x874 | lastStateSend / lastExtendedSend / lastClockSend | `now - unk868 > 100`, `> 1000`, `m_time - unk874 > 2000` send intervals |
| NetRace | 0x870 / 0x878 / 0x87c / 0x880 | syncAdjust / startStamp / startPending / lastSentStage | HCMD 4 SYNC value stepped down by dt; HCMD 2 start time (`unk878 = now + offset; unk87c = 1`); `stage != unk880` then MsgStage |
| NetRace | 0x8d0 / 0x8d4 / 0x8d8 | frameDeltaCount / frameDeltaPos / frameDeltas | ring of 8 dt values (`unk8d8[unk8d4] = dt; unk8d4 = (unk8d4 + 1) & 7`), their mean enters the clock offset |
| NetRace | 0x844 / 0x8c0 | hostState / removeQueue | header comment; vector drained by RemovePlayer then cleared |
| RaceMode | 0x79c / 0x82c / 0x828 | resultsFinal / entryCount / standingsSplit | header comments; `unk828 != local->splitsPassed` rebuilds the standings |
| AiNode | 0x24 / 0x2c | width / offset | read from the .ai file; default 4.25; both are cubic-Bezier end values of the path |
| AiSegment | 0x28[2], 0x40, 0x44 | control, offsetControl0, offsetControl1 | `Spline(a, control[0], control[1], b)` and `Spline(a->offset, offsetControl0, offsetControl1, b->offset)` |

## Iteration 201 (field names: car headers) - 2026-12-15

Renames only (no member added, removed, reordered or retyped) in include/unk_46c2c0.h (Wheel, 20 members), include/unk_45e480.h (CarObject, 28) and include/unk_469630.h (cubeMap, 1); 49 members. Uses renamed in unk_46c2c0.cpp, unk_45e480.cpp (ctor, Reset, ResetControls, LoadCarIni wheel loop), unk_469630.cpp; the CarObject typedef offset checks follow. Uses of the same offsets through the other-header `Car` (unk_481390.h: unk_490950.cpp, unk_491fb0.cpp, unk_49b8e0.cpp, unk_4807d0.cpp, unk_4856e0.cpp, unk_481390.cpp), the DriveWheel view of unk_46a8a0.h and the RaceCar/ContactView/LightsCar views keep their own names (other headers). Not named (no clear role or the other views disagree): Wheel unk8/unk27c/unk2a0/unk30c/unk310/unk314, CarObject unk111c, unk1c730/34, unk1c73c/74c (hit flags / damage / wear: three vocabularies), unk1f2ac/unk1f2b0, unk1f2fc (mediumVolume vs softVolume), unk200c/2020/2024, unkfe8 (a Vec3 spanning CarIniView wheelDisplacement + wheelAligningLimits), LightRec/CarEventQueue/ModelMaterial placeholders, all BYTE filler blobs.

| class | offset | name | evidence |
|---|---|---|---|
| Wheel | 0x264 | tireRadius | LoadCarIni stores tireRadius; SelectGear divides by it |
| Wheel | 0x268 | rollRadius | copy of 0x264 in UpdateForces; wheelSpeed = spin * it |
| Wheel | 0x26c, 0x274 | invRadius, invInertia | LoadCarIni: 1/radius, 1/frontTireMomentOfInertia (rear for wheels 2/3) |
| Wheel | 0x278 | tireMass | LoadCarIni copies CarObject::tireMass (iteration 193) |
| Wheel | 0x294 | combinedSlip | sqrt(latSlip^2 + slipRatioN^2), UpdateForces |
| Wheel | 0x2e4 | gripForce | Load * surface grip; IntegrateSpin friction torque limit |
| Wheel | 0x2e8, 0x2ec | latRelaxRate, lonRelaxRate | 1/(r*pi) and 10x that; relaxation rate of the lateral / longitudinal slip states |
| Wheel | 0x2f0, 0x2f4, 0x2f8 | lastLonVel, latSlipState, lonSlipState | previous lonVel (sign flip test), relaxed slip tangent / slip ratio (clamped +-10) |
| Wheel | 0x2fc, 0x304, 0x308 | slipAngle, lonSlipSpeed, latSlipSpeed | atan(slip tangent); copies of slipA / slipB (wheelSpeed - lonVel, latVel) |
| Wheel | 0x318, 0x31c, 0x320, 0x324 | invFfFrictionLoad, invFfCenteringLoad, ffFrictionOffset, ffCenteringOffset | LoadCarIni: 1/FFFrictionNominalLoad, 1/FFCenteringNominalLoad, FFFrictionOffset, FFCenteringOffset |
| Wheel | 0x328 | friction | surface friction written by the state loader (other view names it friction / f328) |
| CarObject | 0x1338, 0x133c, 0x1340 | throttle, brake, handbrake | ResetControls; replay/AI sample lines (throttle, brake, handbrake); LightsCar reads 0x133c > 0 as braking |
| CarObject | 0x1344, 0x134c, 0x1350 | steerDigital, steerAnalog, analog | SetCarSteering stores the axis at 0x134c and sets 0x1350 = 1 (analog input in use) |
| CarObject | 0x1354, 0x1374, 0x1378 | steerHist[8], steerIndex, steerCount | cleared by Reset; steering history ring (other views steerHist/steerRing) |
| CarObject | 0x1eb4 | cockpit | set to 1 by the constructor; Car::SetCockpit(int cockpit) |
| CarObject | 0x1ec8, 0x1ecc | metersKmh, metersMph | LoadModels loads OverlayMetersKmh.tga / OverlayMetersMph.tga into them |
| CarObject | 0x1ffc | rainy | LoadModels stores the stage's wet flag (`v->rainy = wet`); the wiper code tests it |
| CarObject | 0x2048, 0x20a8 | driver, noise | driver part and the steering shake noise of Car::FUN_00453940 |
| CarObject | 0x2074..0x207c | colourA/B/C | coloured parts read by Car::UpdateLighting (unk_469630.cpp, ColourPart) |
| CarObject | 0x1bcac | mix[4] | normalised surface weights (unk_469630.h), cleared by Reset |
| CarObject | 0x1be94, 0x1be98 | lightsLit, lightsBraking | light textures; UpdateLights picks 0x1be98 when braking |
| CarObject | 0x1f114, 0x1f120, 0x1f13c, 0x1f144 | contactCount, checkpoint, speedSq, passed | RaceCar view names (unk_468720.h): tyre contacts, stage checkpoint index (lap = checkpoint - 3), squared speed, checkpoints passed |
| CarObject | 0x1f148, 0x1f158 | raceTime, tracks | `ms + raceTime` in the checkpoint timer; BYTE tyre tracks enabled (DisableTyreTracks clears it) |
| CarObject | 0x1f2ec | hardVolume | both other views name it so (hard impact sound volume) |
| Car (unk_469630.h) | 0x1bce4 | cubeMap | LoadModels stores the environment cube map; Car::DrawCar tests it before Draw459270 |

Acceptance: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7. Uses in other-header classes were first renamed by script and reverted where the compiler said `is not a member of 'Car'` / 'DriveWheel' (3 full runs).

## Iteration 201 (field names: other headers) - 2026-12-15

29 placeholder members renamed in stage.h, unk_468720.h, unk_45de90.h, unk_459890.h, unk_4654f0.h, unk_47c460.h, unk_4666a0.h (renames only; MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0, reloccheck 0 definite (105), relocset 7). The other ~140 `unkXXX` in those headers are padding arrays (`BYTE unkXXX[..]`) or scalars with no read (only a constructor store), and keep their offset names; unk_464ab0.h has no safe name (the Stage 0x1a4..0x1cc block is copied to the draw context whose members are also unnamed).

| Class | Offset | Name | Evidence |
|---|---|---|---|
| Stage (stage.h) | 0x000 | trackNumber | ctor `unk0 = a` -> data/tracks/track<a>/; SimulateStageTimes indexes the AI table with it |
| Stage | 0x130c | sectionCount | StageSounds view comment "splits per section"; Player::Read uses it as the modulus of unk1a18 |
| Stage | 0x194 / 0x198 | gridCols / gridRows | ctor: (vec170.x-vec164.x)/cell width -> 0x194, z -> 0x198; cells = rows*cols, index r*cols+c; StageScene has cols/rows at the same offsets |
| Stage | 0x1364 | loadingLabel | ctor stores arg c; every use is cast to LoadingLabel* (SetText, Progress) |
| Stage | 0x24cc / 0x24d0 | signCount / pointCount | 0x24cc counts the 0x2c-byte records of signs24c8 (unk_416240.cpp header comment); 0x24d0 is StageSounds::pointCount (count of sounds24d4) |
| Stage | 0xa04 | checkpointCount | race code adds it to (checkpoint - 3) when the index goes negative and wraps current == count-1 (other Stage view, unk_481390.h, still says unka04) |
| Stage | 0x24e4 / 0x250c | aiBaseTimes / aiTimeSpread | Player::SimulateStageTimes: t = rand * spread[i] * error + base[i] + spread[i]*rest, 10 splits |
| Car (RaceCar) | 0x142c | airborne | unk_45ad10.cpp view names it the result of the last collision query; UpdateStuck: no wheel contact and 0 -> state 1 |
| Car | 0x1f114 | contactCount | unk_459890.cpp view: count of the 0x28-byte damage contact queue; DisableTyreTracks clears it |
| Car | 0x1f148 | clock | unk_45ad10.cpp view; UpdateCheckpoints adds it to the ms before rounding the split time |
| Car | 0x1f2bc | respawnCount | incremented by RespawnAtCheckpoint only |
| Car (LightsCar) | 0xf8c | gear | -1 = reverse (UpdateLights) |
| Car | 0x133c | brakeInput | ResetControls clears it with the other pedal inputs; > 0 lights the brake lamps |
| Car | 0x1be90 / 0x1be94 / 0x1be98 | sprite1be90 / idleValue / brakingValue | Car view names 0x1be90 sprite1be90; UpdateLights stores 0x1be98 when braking, 0x1be94 otherwise through it |
| Car (CarDamageView) | 0x1c730 / 0x1c734 | hitA / hitB | the in-file view (unk_459890.cpp) names them; set to 1 by strong contacts, cleared by RepairBody |
| StateBody | 0x14c..0x158 | rot0..rot3 | the CarBody member at 0x14c is a Mat4Src built from the rotation (0x4b5140); the state packet copies it before position and velocity |
| ParticleCar | 0x264 | radius | Wheel::unk264 is the wheel radius in the other views; the emitter subtracts it from position.y |
| SoundRange | 0x04 | rateDivisor | pitch = rate * rpm / range.unk4 (header comment) |
| SurfaceZone | 0x18 / 0x24 | y0 / dirY | pairs with x0,z0 and dirX,dirZ; the dot product with d uses dirX, dirY, dirZ |
- Merge review (iteration 201): all three accepted (149 members named), no file overlap. At merge the second Stage
  view in unk_481390.h took stage.h's names for 0x0/0xa04/0x130c/0x24e4/0x250c (trackNumber, checkpointCount,
  sectionCount, aiBaseTimes, aiTimeSpread) with their uses in unk_4807d0/481390/4856e0/490950. 0x2dd0 settled:
  GameView::replayStore is right (Game ctor: new GameReplays); NameMenuGame's ProfileList in unk_4856e0.cpp is the
  misnomer (it calls ReplayFiles 0x404930/0x404100). Car-view names in unk_481390.h and DriveWheel (unk_46a8a0.h)
  still differ from CarObject/Wheel's new names for the same offsets: next round should unify vocabularies.

## Iteration 202 (car-view vocabulary) - 2026-12-15

One name per offset across the views of the car object (renames only, no member added, removed, reordered or retyped; declaration counts of unk_481390.h unchanged). Method: table offset -> names from the `// 0x...` comments of CarObject, Wheel, Car, DriveCar/DriveWheel, CarSetupView, CarStateView/StateWheel/CarReplayView, CarSoundView/SoundWheel, LightsCar, RaceCar, CarDamageView/DmgWheel; best-evidenced name chosen; uses renamed from compiler errors (code part of the line only). MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; the `//` comment text of every file is unchanged (one dated comment line added in unk_4654f0.h).

- **Handbrake / clutch swap.** Car+0xf80 lies inside Drivetrain (0xdb8 + 0x1c8 = Drivetrain::clutch), so the views that called it `handbrake` were wrong; Car+0x1340 is the handbrake pedal (ResetControls, the input smoothing in unk_458700.cpp, the brake-light level in unk_452b20.cpp). Car and CarStateView now name 0x1340 handbrake and 0xf80 clutch (uses swapped in unk_401270, unk_4654f0, unk_490950). The packet fields keep their names (packet clutch = 0x1340, packet handbrake = 0xf80); comment added in unk_4654f0.h.
- Car (unk_481390.h): steer/steerSet -> steerAnalog/analog, sub -> stage (CarSub is the Stage seen through the car), unk142c -> airborne, unk1f13c -> speedSq.
- CarStateView (unk_4654f0.h): steer/steerSet -> steerAnalog/analog, steerRing/steerHead -> steerHist/steerIndex, rideA/rideB -> tireWidth/tireRadius, tyre -> tyreSurface, surface -> wheelSurface, wear -> wheelDamage; CarReplayView mode -> replayMode; StateWheel pos -> position, wearA -> brakeDamage, wearC -> steer (accessors GetWearA/GetWearC keep their names); the local StateControls/StateDrive overlays follow.
- CarSetupView (unk_465e90.h): wheel -> spring, drive -> drivetrain, steerBase/steerBase2 -> tireTurnAngleIn/Out, balanceLevel -> brakeBalance, surface -> tyreSurface. CarSoundView (unk_4666a0.h): drive -> drivetrain, state -> replayMode. SoundWheel: contact -> active, v64/v68/v6c/v70 -> slipAngle/value/lonSlipSpeed/latSlipSpeed.
- LightsCar (unk_45de90.h): brakeInput -> brake, idleValue/brakingValue -> lightsLit/lightsBraking (the loader stores the two light textures there), position -> lightPos. RaceCar: clock -> raceTime. CarDamageView: tabA..tabF -> frontConst, frontBump, frontRebound, rearConst, rearBump, rearRebound; DmgWheel brake -> brakeDamage. ContactView (unk_459890.cpp, local): mediumCount/mediumPos/mediumVolume -> softCount/softPos/softVolume (samples are soft_crash1/2).
- DriveWheel (unk_46a8a0.h): unk264/unk270 -> tireRadius/inertia. Wheel (unk_46c2c0.h): unk2a0 -> brakeDamage, share -> driveShare.
- CarObject (unk_45e480.h): tyreMat -> tyreSurface (30 TyreSurface records, 0x40 each, Wheel::surface points into it), history -> contacts (256 damage contact records, contactCount at 0x1f114), unk1c730/34 -> hitA/hitB, unk1c73c -> wheelDamage, unk142c -> airborne, slot12 -> crashSlot, unk1f2ac -> crashHead, vec1f2d4/e0/f0 -> windowPos/hardPos/softPos, unk1f2fc -> softVolume, vec1f300 -> lightPos.
- `ProfileList` in src/unk_4856e0.cpp is now `ReplayFilesView` (a file-local view of ReplayFiles, include/unk_404100.h; its methods FUN_00404100/FUN_00404930 are SaveReplay / Load); the local variable `profiles` is `files`.

Conflicts left (names differ, evidence unclear or different granularity): Car+0x1f2bc respawnCount (RaceCar, incremented by RespawnAtCheckpoint) vs flagB (CarSoundView, sound code tests and clears it); Car+0x1f2c8 `broken` (LightsCar) vs `light` (CarSoundView), same meaning; ContactView lastPos / breaks / hardHits vs CarSoundView windowPos / window / flagA (probably the same); 0x1c74c..0x1c758 DriveCar damage[3]+shiftLimit vs CarDamageView zone0..3 vs StateView wearEngine[4] vs CarObject unk1c74c[4]; CarObject unk1c73c/unk1c738 noFrontLight (BYTE blob in CarObject); Wheel 0x2a4 steer (angle) vs DmgWheel steer (damage), same field; springTable/damperTable (CarSetupView) vs frontRest..rearRebound split (CarObject); CarSetupView::balance 0x14 (CarObject has unk14); vec1464 vs StateView query; 0x1bcf0 lamp[4] / lightFrontLeft.. / glow arrays vs LightsCar rec[12] / glow0..; CarSoundView slot / crash / layer arrays vs CarObject slotSound0.. / crashSound0.. / engineLayer; StateView rpm 0xf88 (Drivetrain::engineSpeed); Car unk0..unk10 vs setup. Not touched (other headers / views): unk_469630.h, unk_468c40.h, unk_464ab0.h, unk_459230.h and the file-local views in unk_452b20.cpp, unk_458700.cpp, unk_45ad10.cpp, unk_4581f0.cpp, which still use their own names (for example H_Car/IC_Car handbrake, W-views steer).

## Iteration 202 (field names: small headers) - 2026-12-15

31 placeholder members renamed in the 15 listed headers (the rest are BYTE/char padding arrays, or have no evidence and keep their offset names: EffectBase +8 `unk8` in five effect classes, Mesh +0x18/+0x24, ShadowTarget +0x18/+0x1c, ShadowFace +0x0c, ShadowAxes +0x0c, SnapLight +0x14, CacheMesh +0x10..+0x18, ReplayFiles +0x28/+0x30/+0x34/+0x6c..0x6e, StageScreen +0x238/+0x244/+0x248, ServiceMenu none left, U40A850Prop +0x60, the vtable-like `unk0` ints). Names only; no member added, removed, retyped or moved.

| Class | Offset | Name | Evidence |
|---|---|---|---|
| ReplayFiles | 0x20 | carClass | Write stores `player->unk2c` (the car class); ReplayRecord names it textIndex (car-class text id) |
| ReplayFiles | 0x24 | rally | stores race+0x28; ReplayRecord +0x24 `rally` (text 0xb4 + value, Game rally table index) |
| ReplayFiles | 0x2c | difficulty | stores DAT_0050132c, the difficulty class (range-450ee0.md, UnlockCarsForRank) |
| CarSnapshot / CarSnapView | 0x44 / 0x1c758 | shiftLimit | Car+0x1c758 is the fourth wear float: DriveCar `shiftLimit` (compared with 0.9 by ShiftBy), CarObject wearEngine[3] "shift limit" |
| SceneObject, WindowRain | 0x14/0x18/0x1c | posX/posY/posZ | scene_object.h has `ScenePoint position` at +0x14; Init copies the three dwords, CarRain stores them in bodyPos (int-typed copies kept) |
| S6View | 0x124/0x128/0x12c | nearPlane/farPlane/fov | same offsets in Camera (view_object.h, unk_47c460.h); RenderSky overrides 0x128 with 3000.0 around the sky draw |
| EnvBody | 0xac/0xb0/0xb4 | boxBx/boxBy/boxBz | CarBody `IV boxB` at 0xac (y at 0xb0); EnvBody's `mat[0x24]` read is the same 0xb0 |
| CacheMesh | 0x04/0x08 | vertices/indices | layout is Mesh's (material, vertices, indices, vertexCount, primitiveCount); never read in this TU |
| SunModel | 0xbc | centreY | between centreX 0xb8 and centreZ 0xc0 |
| ServiceMenu | 0x24 | stageRow | hit rows 6.. of the stage list (page 0), wraps at stageCount |
| ServiceMenu | 0x28 / 0x2c | tuneRow / repairRow | index `tune[]` (0..4, CanTune) and `repair[]` (0..6, CanRepair) |
| ServiceMenu | 0x30 | player | Run argument 2 (player index), indexes the player-name table |
| ServiceMenu | 0x1198 / 0x119c | tuneRectFirst / rowRectFirst | first rect index passed to HitTest for the tune selectors / row list |
| StageScreen | 0x124 | carSel[2] | [0] selected car (AdjustValue 0..count-1), [1] number listed |
| StageScreen | 0x22c | pairIndex | AdjustValue 0..1 on page 1 and subscript of `pair[2]` in DrawSpinner/DrawSelector |
| StageScreen | 0x230 / 0x234 | carBookNo / carNo | created from data/menu/carbook_no.tga and car_no.tga |
| SkidMarks | 0x144 | fullWidth | set to tireWidth; `width` (0x148) = tireWidth * 0.5 |
- Merge review (iteration 202): both accepted; eleven files touched by both merged three-way without conflicts.
  Research finding: Car+0xf80 is Drivetrain::clutch and Car+0x1340 the handbrake pedal (two views had them crossed);
  the network packet fields keep their own (crossed) names, noted in unk_4654f0.h. Vocabulary conflicts left are
  listed in the car-view section above.

## Iteration 203 (UI primitive copies)

2026-12-15. New shared header include/hud_prims.h (HudPointOut, HudRectNew, WarpPoint, PinnedString); no existing
include/ class had the needed shape (HudPoint has an inline copy constructor, HitPoint has no destructor, UIRect has an
inline constructor), so the byte-identical file-local copies were merged into one class each.
- Replaced: *_Point (A3 B3 G4 G10 H1c H2c H3c H4c H5f M4) -> HudPointOut; *_Rect (same files) -> HudRectNew;
  *_WarpPoint (A4 H2b H5b G13 G14) -> WarpPoint; *_String (B3 G10 H1c H3c) -> PinnedString. Their alternatename pragmas
  moved into the header. Per-file match counts unchanged in all nine files (unk_43d770, 4266c0, 43c590, 4295c0, 43f9e0,
  42c2b0, 42e930, 427600, 4303e0). Comment lines inside the removed classes stay behind the dated pointer lines.
- Kept: H3a_Point/H3a_Rect (POD point, no EH frame, corner setters only), G15_Point and G16_WarpPoint (constructor takes
  (y, x), argument order steers the x87 stack), H2c_Corner/H2c_UIRect/H2c_Items/H2c_Vector and H4c_Vec/W3_Vec (partial
  views with out-of-line members, different from the real UIRect/vector), the four *_RectVector (each pins different
  call/inline boundaries: B3 inlines Destroy, H1c/G10 call Ucopy/Destroy, H3c differs again), M4_String (Assign inline),
  H2c_String (assign(s, n) 0x404ba0 out of line), H4b_String and G16_String (own inline budgets), the *_Str views
  (A4 G4 G14 G15 H4a H5d: each expands std::string::assign differently).

## Iteration 203 (Game/session copies) - 2026-12-15

- **Replaced** (per-file counts unchanged: unk_42c2b0 12/12, unk_43a390 11/11 + 1 NONMATCHING, unk_43c590 11/11, unk_45ad10 12/12 + 2 NONMATCHING, unk_4303e0 50/50 + 1 NONMATCHING): H4a_Rally/H4a_Game (Game::flags, trackSelect.rally[i].numExpert/numArcade) and H4b_Game (Game::DrawMenuFrameLong) in unk_42c2b0.cpp, with the 11 headers of unk_4303e0.cpp added before unk_4303e0.h; Z6_Game (Game::ConfirmExit) and Z6_MenuView (Game::menu) in unk_43a390.cpp; M2_Screen2/M2_Screen5 (MenuScreen2A8::Run / MenuScreenA48::Run) in unk_43c590.cpp; W4_Player (Player; its state at 0x40 is roundState) in unk_45ad10.cpp; G14_Game (Game::ConfirmExit defined as the real member; text is Game::smallText at 0x1390c4, Update/DrawCursor/Play go through MenuGame) in unk_4303e0.cpp. Old class text kept as dated comment blocks.
- **Kept**: H2b_Game (Game has no 0x437e20 member), Z6_GameData (0x5b08 index/table lies in GameScreen59E4 padding), M2_Screen4 (MenuScreen8DC has no Run), C_Game (0x436250 not in Game), SME_Game (including unk_4303e0.h in unk_445e80.cpp conflicts with the file's own DAT_00501338 / FloatToInt declarations), GameG7/GameG8/G9_Game (their methods StartRace, FUN_00433bc0, RunReplays, RunDemo ... are not declared in Game: header edit), G7_RaceMode/G9_NetRace (GetTyreDynamicsId never reads this), G7_SlotStore (SaveRelay takes ints, real one char), G7_Session/G8_Session/G9_Session/G9_EmptyObject (RaceSession lacks the empty 0x48e660), G9_Input (unk_495640.h must not be included outside its TU), G7_Screen* (placeholders with Run members the real screens lack), G8_Opponent/H4a_Str (not Game classes), G5_Releaseable.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; no `//` comment line lost. ~17 compiles.

## Iteration 203 (car/physics copies) - 2026-12-15

Replaced (MATCH and exact NONMATCHING output unchanged per file, src/unk_4581f0.cpp 4 / 1, src/unk_45ad10.cpp 12 / 2):
- unk_4581f0.cpp: M2_Sphere -> QuerySphere (unk_472c90.h; includes 47c460/47b4c0/474c50/472c90 added).
- unk_45ad10.cpp: W7_Sphere -> SceneSphere (scene_object.h); W3_Wheel -> Wheel (unk_46c2c0.h: row0/row1/row2 = axle/up/forward, damage = steer at 0x2a4); W7_Drive -> Drivetrain, W7_Follower -> SpringFollower (unk_46d720.h), W7_Skid -> SkidMarks (unk_4741a0.h), W7_Queue -> TrailQueue (unk_40b560.h). The old text of the four W7 blobs is kept as a comment block.

Kept (reason):
- Plain vectors/matrices W3_Vec, W4_Vec3, W5_Mat, F2_V, F2_Rot, G2_P3, QueryPoint-like uses: they are deliberately ctor/dtor-free (Vec3 has an empty destructor, which adds EH frames); no shared plain float triple exists, and one would be a new shared-header type. G2_Matrix / G2_Sphere carry empty ctor/dtor that the original emits (sound.h Matrix has only a dtor).
- G1_PtrVec, G1_IntVec: inline vector::reserve expansion with local helpers; no real equivalent.
- W6_Stage / W7_Stage / M2_Stage / G1_Stage / G2_Grid: real Stage (stage.h) has StVec2 vec2s[20] at 0x38c, not pair[30]/grip tables; lacks surfaceType[80] at 0x24c, Collect, FindZone.
- W7_Wheel: real Wheel has position[3]/float members; the file's UpdateWheelContact-style NONMATCHING function depends on pos/local being ScenePoint (iteration 145 lever), so a swap would flip the sqrt tree.
- Not attempted (compile budget; need per-member checks against Wheel/CarObject): W4_Wheel, W6_Wheel, the W3..W7 car/body views, G2_Body/Car/Zone/View, F2_CarView/BodyView/Part. Query/Trace views (M2_Query, G2_Trace, W7_Query) need the box + sphere pointer that CarTrace/ViewTrace lack (no new members this round). U40A850*/U40A7B0* are already the shared headers' own types.
- Merge review (iteration 203): all three accepted; four files touched by two agents merged three-way (one include
  conflict in unk_42c2b0.cpp resolved by keeping both include sets). include/hud_prims.h gathers the per-file UI
  copies; its names (HudPointOut, HudRectNew, PinnedString) are provisional: they describe how each differs from
  HudPoint/UIRect/std::string (out-of-line copy ctor, out-of-line _Grow), and the alternatename pragmas are the
  copies' existing COMDAT-fold aliases. Lead: Game::ConfirmExit calls Update/DrawCursor/Play through
  (MenuGame*)this; those belong to Game once its header declares them (with residue planning for the reactors).
- Merge note (iteration 203): the car agent had rewritten `M2_Sphere sphere` to `QuerySphere sphere` inside the iteration-95 history line in unk_4581f0.cpp; restored verbatim.

## Iteration 204 (Game methods) - 2026-12-15

- **Declared on Game** (include/unk_4303e0.h, address comments): StartRace 0x433220, FUN_00433bc0, RunReplays 0x434a50, RunDemo 0x434ba0, RunOptionsMenu 0x434dd0, RunHighscores 0x434df0, FUN_00436250 (question/Yes/No dialog of the profile screen), FUN_00437e20 (FUN_00437cc0 cells down a column); GameScreen59E4 gets `Run(MenuGame*, int player, NetRace*)` 0x421e30, `selected` 0x124, `entries[32]` (carClass, value) 0x12c, `value` 0x22c and the SelectedClass/SelectedValue accessors (the three placeholder views G7_Screen59E4, CareerData and StageData described the same screen).
- **Copy classes removed** (old text kept as dated comment blocks): GameG7, G7_Screen11A4/24FC/2DD4/59E4, GameG8, Screen11A4/24FC/2DD4, CareerData, G8_Session, G9_Game (its accessors), Screen1E9C, StageData, SoundObject20/3C, G9_Session, G9_EmptyObject, GameObj (unk_4303e0.cpp); H2b_Game (unk_427600.cpp); C_Game (unk_44ea60.cpp); SME_Game and the local SMI_Name / FloatToInt (unk_445e80.cpp). StartRace, FUN_00433bc0, RunNetworkGame, RunReplays, RunDemo, RunOptionsMenu, RunHighscores are real Game members using the real screens (replays, screen1e9c, menu, lobby, playerName, screen59e4); Game::Run calls them directly instead of the extern fastcall FUN_xxxx(this) stubs. ConfirmExit and FUN_00436250 use soundMove/soundSelect.Play() and Game::DrawCursor instead of MenuGame::Play/DrawCursor casts. unk_427600.cpp, unk_44ea60.cpp and unk_445e80.cpp include the 10-14 module headers and unk_4303e0.h (as unk_42c2b0.cpp does); the SME collision was the file's own DAT_00501338 view (now unk_43d770.h's char[6][30]) and its own FloatToInt (unk_479170.h's is the same helper).
- **Kept as views** (why): `(MenuGame*)this)->Update()` in ConfirmExit/FUN_00436250 (0x432c00 is MenuGame::Update, called by every menu screen through m_game; a Game member would be a phantom); `((GameView*)this)->SwitchMusic/ShowCountryVideo` and the free `FUN_00432aa0/00432b00/004327d0` (defined as GameView members / SYMBOL-tagged fastcall stubs); G7_VideoCaller::PlayVictoryVideo (the original passes the Game in ecx to the free PlayVictoryVideo() of unk_452530.cpp; one view replaces the two PlayVictoryVideo/PlayVictory ones); G7_Session (one RaceSession view with the empty 0x48e660, replaces G8/G9_Session); G7_RaceMode/G9_NetRace (GetTyreDynamicsId never reads this), G7_SlotStore (cast of Game::save), G9_Input, G7_Player, Z6_GameData, M2_Screen4.
- **Reactors**: only winmain.cpp includes unk_4303e0.h of the four (unk_411170.cpp, unk_44d260.cpp and unk_474c50.cpp do not reach it). FUN_004a2440 stays exact after +8 member prototypes and the GameScreen59E4 members, so no residue settling or fakematch was needed (weights are not predictable enough to claim a residue: re-check winmain.cpp after any further Game header change). FUN_00433bc0 stays NONMATCHING with identical numbers (1844 vs 1848 bytes, 1297 differing); SlotMenu::Frame 3384/223 and ServiceMenu::Init 2806/25 unchanged.
- Per-file (MATCH marked / NONMATCHING), before and after: unk_4303e0.cpp 50/50 + 1; unk_427600.cpp 11/11; unk_44ea60.cpp 12/12 + 1; unk_445e80.cpp 21/21 + 1; winmain.cpp 28/28 + 1; unk_411170.cpp 11/11; unk_44d260.cpp 9/9; unk_474c50.cpp 6/6 + 1.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; no `//` comment line lost (multiset comparison against the main repo files). ~19 compiles plus one full run.

## Iteration 204 (car view copies) - 2026-12-15

Replaced in src/unk_45ad10.cpp (MATCH 12, NONMATCHING 2 unchanged: UpdateWheelContact 1138 built / 235 differing, PlaceAt 3614 / 824; unk_4563e0.cpp 21/1 and unk_452b20.cpp 12/0 untouched):
- W3_Camera, W4_Camera -> ViewManager (Attach = UpdateZone, Update = UpdateFollowCamera, Tick = FUN_00456b10); W4_Recorder -> RecPool (unk_401000.h, 0x2c bytes, the view's pad after it dropped); W4_Wheel -> Wheel; W3_Body -> CarBody (pointer only, no member of it was read); W7_Emitter/W7_EmitterN -> WheelSpray, CarEmitterB, CarParticles, CarEmitterC, ExhaustSmoke (slot 9 is Effect::Clear; the ExhaustSmoke tail is a BYTE pad); W7_Block -> RawMatrix (CarObject::tyreSurface). Old texts kept as comment blocks.

Kept, with exactly what the real class lacks (input for a header round; sizes in bytes, all at the stated offset):
- W3_Spring / W6_Spring / W7_Spring (CarSpring = EmptyBlock<0x34> specialisation, unk_45e480.h): float anchor[3] at 0x00; float compress at 0x24 (W3 `value`, W7 `lower`); float vel at 0x28 (W7 `lowerRate`); the 0x2c word is `int dampMode` there but W6 reads it as float `limit` (int compare); W7 names 0x1c/0x20 top/rest, CarSpring has suspMin/suspMax.
- W3_CarView / W4_CarView / W5_Car / W6_Car / W7_Car (CarObject): body is PolyObject*, not CarBody* (casts needed); float lockLeft/lockRight at 0x18/0x1c and void* camera/ViewManager* at 0x20 (unk14 pad); brake 0x133c int (views: float), steerDigital 0x1344 int (float), steerPeak float at 0x1348, steerAnalog 0x134c int (float), steerHist[8] int (float); dt/invDt floats at 0x137c/0x1380; accel/prevVel/vel plain Vec3 at 0x1384/0x1390/0x139c (CarObject ctrl0..2 are Vec3 with ctor/dtor, views use ctor-free vectors); timer floats 0x1414/0x1418/0x141c; applied int at 0x14f8 and stage pointer type at 0x14fc (CarStageRef.stage is int); aero Vec3 0x1050, downPoint Vec3 0x105c, stepA/stepB floats 0x1068/0x106c, dragPoint Vec3 0x1070, dragScale float 0x107c; savedMat RawMatrix-like plain float[16] at 0x14a8; damage float at 0x1c74c (CarObject int); maxStrength float at 0x1c910; dtMs int / dtSec float / prevClock int at 0x1f14c/0x1f150/0x1f154; ring/clock fields 0x1f124..0x1f138; z1f15c 0x1f15c; queue 0x1f160 is TrailQueue in the view (CarEventQueue in CarObject).
- W4_Shadow (ShadowCaster, unk_46fdf0.h): position is Vec3 with ctor, the view writes it from a ctor-free W4_Vec3 (`Set`); CarObject::shadow is PolyObject*.
- W4_Body / W5_Body / W7_Body (CarBody): CarBody has ScenePoint/Mat4 (EH-frame types) where the views use ctor-free vectors and float[16]; W5_Body also needs UpdateDerived 0x41c390, FUN_0041ca70 (collide, int(void*,int)), FUN_0041ef60 (void(void*,void*,int)) declared on CarBody and `int in14c[4]` at 0x14c (Mat4Src); W7_Body needs `float margin` at 0xc4 and `float f230` at 0x230 (CarBody has BYTE unkc4 / DWORD d230).
- W6_Wheel / W7_Wheel (Wheel): plain `float pos[3]` at 0x124 (Wheel has Vec3 vec124 with empty dtor), plain `float normal[3]` at 0x2b4 (Vec3 there), `int params[2]` / `float grip0, grip1` at 0x2c0 (Vec3 params), `void*` / BYTE* surface at 0x2b0 (TyreSurface*), W7 `ScenePoint pos/local/normal` at 0x14/0x124/0x2b4 (iteration 145 lever), int z27c..z28c clears over floats extraTorque..slipB, `compress` at 0x260 is Wheel::radius, brakeTorque 0x280 is extraTorque. A swap changes the EH state count of UpdateWheelContact, so none was tried.
- W6_Pair / W7_Pair / W6_Stage / W7_Stage: Stage keeps StVec2 vec2s[20] at 0x38c (see iteration 203); no pair/surfaceType/grip tables.
- W6_Query / W7_Query / G2_Trace (CarTrace/ViewTrace): need Trace 0x418b90, Surface 0x419be0, Erase 0x484380 methods plus box floats at 0x14..0x28 and `SceneSphere*`/`G2_Sphere*` at 0x2c (CarTrace/ViewTrace have only vector + limit).
- G2_Body (CarBody): float size at 0xc4 (BYTE unkc4 there); matrix index access over Mat4 (float m[16]) ok. G2_Car (Car, unk_481390.h): Vec3 vec20b8 at 0x20b8. G2_Zone (ZoneInfo, unk_414750.h): float fov at 0x12c, int flag130 at 0x130 (ZoneInfo has radius 0x128 then pad), 4x4 `matrix[16]` view of axisA/B/C. G2_View (ViewManager): float pos[3] at 0x14 and matrix[16] at 0x20 are Vec3/pad pieces (unk20/unk30/unk40/m0..m3) there; a G2_P3 copy of pos/savedPos is a plain struct copy; Vec3 target/camPos at 0x1f0/0x1fc are named eye/look (reversed, see the header note); `G2_Zone* zone` and `G2_Car* car`/`G2_Grid* stage` are void*/Car*/Stage*.
- F2_Part (ModelObject): float pos[3] at 0x14 and float matrix[16] at 0x20 (ModelFilePart has them, ModelObject does not). F2_CarView (CarObject): F2_V lamp1 at 0x1024 (inside unk1050-ward pad), body is PolyObject* (F2_BodyView = CarBody rot at 0x20 but CarBody is Mat4), F2_V is ctor-free where CarObject has Vec3. F2_BodyView -> CarBody once the car's body is CarBody*.
- Merge review (iteration 204): both accepted, no overlap. Game declares its front-end methods (StartRace, RunReplays,
  RunDemo, RunOptionsMenu, RunHighscores, 0x433bc0, 0x436250, 0x437e20); six file-local Game copies gone; winmain.cpp's
  reactor stayed exact without a residue choice. Car-view copies: about a dozen replaced; the per-member list of what
  the shared car headers lack (CarSpring compress/vel/anchor, CarObject lockLeft/lockRight/camera/dt fields/aero block,
  int-vs-float control inputs, plain-vector vs Vec3 members) is the input for a car-header round. Type question to
  settle there: CarObject brake/steerDigital/steerAnalog/steerHist are int in CarObject but float in the W3..W7 views.

## Iteration 205 (CarObject header) - 2026-12-15

Types settled from the matched views (fld/fstp = float; the all-zero stores of Reset/PlaceAt/ResetControls compile the same for int and float, so they decide nothing):
- CarObject brake 0x133c, steerDigital 0x1344, steerAnalog 0x134c, steerHist[8] 0x1354 are float (UpdateSteering, EndFrame, SetupBrakes read them with fld/fmul/fabs); steerPeak float at 0x1348 is new; damage 0x1c74c..0x1c758 is four floats (damageBody, damageZone2, damageZone3, damageZone1; the constructor clears them in the old order 3,1,0,2); maxStrength 0x1c910 float. The 0x2c word of CarSpring is one union: `float limit` (read by the suspension code) / `int limitBits` (the constructor copies the bumper length through an int register, the bump-stop test compares the bits).
- New members (BYTE gaps filled): CarSpring anchor[3] 0x00, compress 0x24, vel 0x28 (the constructor's `(float*)spring[i].unk0` pivot copy became `spring[i].anchor`); lockLeft/lockRight 0x18/0x1c, ViewManager* camera 0x20, brakeFrontShare 0x14 (SetupBrakes' brakeBalance; named apart from RawVec3 brakeBalance 0x1108); aero/downPoint/dragPoint (RawVec3, no EH state), stepA/stepB, dragScale 0x1050..0x107c; dt/invDt 0x137c/0x1380; timer[3] 0x1414; unk1420/1424/1428; CarStageRef = savedPos[3], unk14f4, applied, `Stage* stage`; EmptyBlock<0x10> specialisation (saved[4], like CarSpring); lastLoad[4] 0x1e34; unk1f118/1f11c; ring[4]/ringIndex/ringMonotonic 0x1f124..0x1f138; dtMs/dtSec/prevClock 0x1f14c..0x1f154; unk1f15c; ring16[16]/unk1f248 0x1f208; mix0/mix1/unk20a0/unk20a4 0x2098. CarObject::body stays `PolyObject*` (the constructor passes it as PolyObject* in 20+ places); the four methods UpdateSteering 0x45ad40, ApplySuspensionForces 0x45c400, SetupBrakes 0x45cb80 and SetBrake 0x45da60 are declared.
- Replaced in src/unk_45ad10.cpp (now includes unk_45e480.h right after rallytrophy.h: it must precede unk_46c2c0.h because of the NameString rename): W3_CarView and W3_Spring (UpdateSteering, SetBrake; names follow CarObject: tuning = setup[2], steerInput = steerDigital, steer = steerAnalog, steerLocked = analog, toeBase/In/Out = frontCamberAngle/TravelUp/TravelDown, camber* = rear*, frontRef/In/Out = frontStatic/InvStatic/InvTravel, forceBrake = skipInput), W5_Car and W5_Mat (PhysicsStep: body cast to the W5_Body view once, mat14a8 = RawMatrix, rate = invDt, drive = drivetrain, driveType = tractionMask, damage = damageBody), W6_Spring (ApplySuspensionForces and SetupBrakes use CarObject/CarSpring/Wheel directly: active/up/load, extraTorque; W6_Car keeps CarSpring spring[4] for UpdateWheelContact), W7_Spring (W7_Car keeps CarSpring spring[4]: top/rest/lower/lowerRate = suspMin/suspMax/compress/vel). Old texts kept as dated comment blocks. unk_45ad10.cpp stays MATCH 12 / NONMATCHING 2 with identical numbers (UpdateWheelContact 1138 built / 235 differing, PlaceAt 3614 / 824).
- Not replaced, and exactly why:
  - W4_CarView (BeginFrame/EndFrame/Update): accel/prevVel/vel at 0x1384/0x1390/0x139c are ctor-free W4_Vec3 with Set/SetBits/operator-/-=/*= in the functions; CarObject has Vec3 ctrl0..2 (EH members). Also body (W4_Body, ctor-free vectors), shadow (W4_Shadow), player/recorder pointers differ.
  - W6_Car (UpdateWheelContact, NONMATCHING): W6_Wheel has plain float pos[3]/normal[3]/params, W6_Stage/W6_Body/W6_Query views.
  - W7_Car (PlaceAt, NONMATCHING): a full CarObject swap compiles but moves 3614 / 824 to 3640-3661 / 2593-3121 (probe: the store groups of ctrl0/ctrl7..11/vec20ac/vec20b8 as Vec3 members, written `.x = .y = .z = 0`, are scheduled differently from the float[3] arrays, VC6 splits the zero-register groups; local pointers for wheel/stage add frame slots, inline helpers do not). Not kept. Needs the plain-vector members first.
  - Other EH-frame type differences stay as listed in iteration 204 (Vec3 vs ctor-free vectors, ScenePoint wheel pos/local, TrailQueue vs CarEventQueue: PlaceAt would call TrailQueue::Clear through a cast).
  - Name conflict noted: CarObject names 0x10f8/0x10fc tireWidth/tireRadius (car.ini order); the W6/W7 views read 0x10f8 * 0.45 as the wheel radius and pass 0x10fc to the ray cast.
- Reactors: only winmain.cpp's FUN_004a2440 flipped (3099 bytes, 1973 differing); LoadConfig, LoadSlot and SnowFall stayed exact. Probe (unused typedefs before FUN_004a2440, scratch copy): exact for k = 6..12 and k >= 14, not for k = 0..5 and 13 after the member changes. Landed with four real declarations of the car methods above (net 6 symbols: SetBrake/UpdateSteering with one parameter, SetupBrakes/ApplySuspensionForces without), tagged `fakematch:` (dated) in include/unk_45e480.h.
- Per-file (MATCH / NONMATCHING), before and after, all unchanged: unk_45e480.cpp 22/2, unk_45ad10.cpp 12/2, unk_403c90.cpp 7/1, unk_459890.cpp 16/1, unk_43a390.cpp 11/1, unk_42c2b0.cpp 12/0, unk_452b20.cpp 12/0, unk_4303e0.cpp 50/1, unk_427600.cpp 11/0, unk_44ea60.cpp 12/1, unk_445e80.cpp 21/1, unk_411170.cpp 11/0, unk_44d260.cpp 9/0, unk_474c50.cpp 6/1, winmain.cpp 28/1 (include/unk_45e480.h itself has no functions: 0/0). Exact NONMATCHING counts unchanged.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7. Comment check against the main repo: the only differences are three indented comment lines inside commented-out class bodies (W3_CarView::Toe/Camber, W6_Spring::Force), kept as `//     // ...` inside the dated blocks. About 30 compiles plus single-file probes and one full run.

## Iteration 205 (residue fix) - 2026-12-15

- The four CarObject declarations (UpdateSteering, ApplySuspensionForces, SetupBrakes, SetBrake) were phantoms: those functions are defined as Car:: methods in src/unk_45ad10.cpp. Withdrawn from include/unk_45e480.h (comment lines kept, dated withdrawal line added). Without them FUN_004a2440 0x4a2440 flips again (winmain.cpp 27/28).
- Every CarObject:: definition in src/ (constructor, destructor, ResetMessage, LoadWipers, LoadRainDrops) is already declared, so the residue came from real members instead: the BYTE gaps that the car.ini view (CarIniView in src/unk_45e480.cpp) names. unkff4 -> RawVec3 interiorLoc 0xff4, bumperLoc 0x1000, hoodLoc 0x100c, driverLoc 0x1018, coDriverLoc 0x1024; unk1080 -> damageSpeedMin/Max; unk1ed8 -> overlayRpmLocation/SpeedLocation/GearLocation float[2], overlayRpmSize/SpeedSize RawVec3, rest unk1f08[0x10]. Net +10 symbols (needs +6..+12), exact on the first probe; tagged `fakematch:` (dated) in the header. No layout change (the gaps keep their sizes).
- Comment lines: the three indented lines `// Front toe`, `// Rear camber`, `// Spring force of the record` in src/unk_45ad10.cpp are original again (inside the commented-out blocks, no re-prefixed copy).

## Iteration 205 (Game-field casts) - 2026-12-15

- src/unk_491fb0.cpp (13/13 + 1 NONMATCHING FUN_00493650 5688/3496, unchanged): Game+0x2dcc/+0x2dd0 go through GameView::save / replayStore (`((ReplayFiles*)replayStore)->SaveChamp()`, `((SlotStore*)save)->SaveStats()`; ObjB/ObjC views removed, unk_450ee0.h / unk_44ea60.h / unk_404100.h included); stage +0x1c4 is `&stage->unk1c4`; the 0x3680 StageProgress array and the 0x1393e4/0x139404/0x139424 load tasks are file-local views (GameProgressView, GameCacheView).
- src/unk_4856e0.cpp (123/123 + 1 NONMATCHING PointsScreen 1422/772, unchanged): the +0x367c/+0x3680 char casts are StageRecordBaseView / StageRecordGameView member accesses.
- Not possible without header work (header input): GameView::textures1/textures2/models are BYTE arrays (Game has CarTextureCache/CarModelCache, but including unk_4303e0.h in unk_491fb0.cpp collides: FloatToInt redefinition, ModelObject class redefinition); CarTextureCache lacks Count/Step (LoadTask) and CarModelCache lacks Reload; Stage has no member at 0xd4 (BYTE pad unk08); GameView::unk2dd4 should declare StageRecord records[] at 0x3680 and the 0x367c view's int (the last int of the previous record); NameMenuGame::caret needs GameView::slotMenu as SlotMenu, but unk_4856e0.cpp has its own MenuGame class that conflicts with unk_450ee0.h.
- Merge review (iteration 205): both accepted after one correction. The first CarObject pass restored FUN_004a2440 by
  declaring four Car:: methods (UpdateSteering, ApplySuspensionForces, SetupBrakes, SetBrake) on CarObject — phantom
  declarations, withdrawn; the residue now comes from ten real members CarIniView names (camera locations, damage
  speeds, overlay locations), tagged fakematch:. Header leads from the Game-field pass: one class for the replay store
  (ReplayFiles in unk_404100.h vs ReplayStore in unk_44b930.h vs GameReplays), the file-local MenuGame in
  unk_4856e0.cpp vs unk_450ee0.h, GameView StageRecord records[] at 0x3680, Stage +0xd4 member, CarTextureCache
  Count/Step and CarModelCache Reload. Car and CarObject are two classes for one object (the Car:: physics methods
  live on Car in unk_481390.h): their unification is the next large car step.

## Iteration 206 (replay store, MenuGame, StageRecord) - 2026-12-15

- **One replay store class.** Evidence: the Game constructor `new`s a 0x70-byte object whose methods are defined in src/unk_403c90.cpp: 0x404100 SaveReplay, 0x4042c0 SaveChamp, 0x404590 Write (which uses the object itself as the scratch header: `memset(this, 0, 0x70)`), 0x4047c0 WriteState, 0x404930 Load(index, record) and 0x403ca0 Load(index) (the "ReplayHeader::Load" of include/unk_403270.h: its `this` was the same store, it reads the replay into the race). 0x403c90 (the first function of the TU, `mov eax, ecx; ret`, folded with LoadScreen::Self) is the empty constructor, 0x48e660 the empty destructor. ReplayMenu embeds eight 0x70-byte rows with no constructor loop, so the row is a plain record, not the store. Result in include/unk_404100.h: `struct ReplayRecord` (the 0x70-byte file header, fields named as ReplayFiles had them; `value` was unk28; the menu's name/textIndex/when/text/flagD/flagE are label/carClass/date/driver/unk6d/unk6e) and `class ReplayFiles : public ReplayRecord` (ctor, dtor, the six methods, `bool Load(int)` / `char Load(int, ReplayRecord*)` with `// SYMBOL:` selectors because match.py cannot pick between the overloads). Gone: GameReplays (4303e0.h), ReplayStore and ReplayRecord (44b930.h), ReplayHeader (403270.h), ReplayFilesView (4856e0.cpp); Game::replayStore, GameView::replayStore and MenuGame::replayStore are `ReplayFiles*`; the three raw casts and the `raw[0x..]` header reads of Load became members. `DAT_0056b0c8->replayStore->SaveChamp()` / `Load(...)` without casts.
- **NameSlot kept (reactor).** RaceMode::m_slots (NameSlot, include/unk_481390.h) is the same 0x70 record; making it a ReplayRecord needs unk_404100.h included from unk_481390.h, which moved LoadConfig 0x411600 and SnowFall 0x474c50 in opposite directions: LoadConfig's exact residues (typedefs added after the include, mod 64) are {1, 3, 12, 22, 25, 26, 27, 31, 32, 35, 39, 41, 49, 60, 63}, SnowFall's are k = 12..32 (not 33..39, not 0..11), so both hold only for k in {19, 22, 23, 24, 28, 29, 32}: about 20 synthetic symbols, not an honest residue. Kept NameSlot; the two calls cast `(ReplayRecord*)&m_slots[i]`. A later header round can retire it together with a residue plan. (Layout assertions `typedef char Assert...[offsetof(...)...]` do not weigh 1 each: one offsetof assertion behaves as k = 1, two as 2 not exact, exact at 1, 4, 9, 13 assertions.)
- **Save object (0x2dcc).** GameSave is gone: Game::save is `SaveGame*` (include/unk_44d260.h, SlotRecord header + career body, 0x614 bytes) with `SaveGame()` 0x403c90 / `~SaveGame()` 0x48e660 declared (empty, folded); unk_4303e0.h includes unk_44d260.h. All four reactors stayed exact. Not done: SlotStore (unk_44ea60.h; LoadRelay/SaveRelay/SaveStats/GetSlotInfo are defined on SlotStore in unk_44ea60.cpp/unk_44d260.cpp) and the cpp-local C_Profile view are still separate views of the same object: unifying them means moving those definitions onto SaveGame and touching the LoadSlot TU (include/unk_44d260.h is its header), left for a round that plans that residue.
- **MenuGame / UIRect (src/unk_4856e0.cpp).** The file-local `class MenuGame` is gone; the file includes include/unk_450ee0.h (which declares the same UIRect as the file's second local copy: that one is gone too). ConfirmDialog 0x437220 is `GameView::ConfirmDialog` (already declared there; one cast fewer), FUN_00437770 is declared on the header's MenuGame (Game defines it; MenuGame already carried the other Game methods the menu screens call). unk_450ee0.h reaches 44d260.cpp and winmain.cpp; both reactors stayed exact.
- **StageRecord.** A `StageRecord records[N]` member in GameView is not possible: the records are 0x5e8 bytes each from +0x3680, which is inside Game::menu (MenuManager, 0x2df4..0x3aec) and then Game::trackSelect (0x3aec..0x59e4); the table overlaps the Game's own embedded menus (the SMF_Rally view at +0x39a4 reads into the same bytes at record offset 0x324), so it is not a member array of one class and the layout is not settled. Instead one shared include/stage_record.h holds StageRecord, StageRecordGameView (0x3680) and StageRecordBaseView (0x367c); the copies in unk_4856e0.cpp and unk_491fb0.cpp (StageProgress, GameProgressView) are gone. Lead: find which Game members really own bytes 0x3680.. (a rally/stage table inside MenuManager or the track-select screen) before typing it.
- Per-file MATCH / NONMATCHING, before = after: winmain 28/1, unk_4856e0 123/1, unk_491fb0 13/1, unk_403c90 7/1, unk_403230 9/0, unk_44b930 12/0, unk_4303e0 50/1, unk_44ea60 12/1, unk_427600 11/0, unk_43a390 11/1, unk_445e80 21/1, unk_42c2b0 12/0, unk_411170 11/0, unk_44d260 9/0, unk_474c50 6/1. Reactors LoadConfig, LoadSlot, SnowFall, FUN_004a2440 all exact, no residue declarations added. Comment check against the main repo: no `//` line missing.
- Merge review (iteration 206): accepted. Replay store is one class (ReplayFiles, unk_404100.h); GameSave -> SaveGame;
  the file-local MenuGame in unk_4856e0.cpp is gone. Its MenuGame::FUN_00437770 declaration (now in unk_450ee0.h) was
  already a stand-in (body is Game::FUN_00437770); marked in the header, to be called through Game once unk_4856e0.cpp
  can include unk_4303e0.h. StageRecord at Game+0x3680 overlaps Game::menu/trackSelect, so it stays a shared view
  (include/stage_record.h) until the owner of those bytes is found. Car/CarObject: analysis/leads/car_unification_206.md
  (Opus plan): one Car class changes no codegen where it compiles (all four reactors stayed exact, although the
  iteration-199 weights predicted a LoadConfig flip — plan each step with a full run, not a predicted residue); the
  blockers are header collisions (FloatToInt copies, RawVec3 twice, two ModelObject classes, the NameString #define
  hack, CrossProduct declared twice). Seven ordered steps there.

## Iteration 207 (Car plan step 1), 2026-12-15

Count-neutral part of the old Car vocabulary (analysis/leads/car_unification_206.md, step 1), in include/unk_481390.h:
steerRange/steerRange2 -> lockLeft/lockRight (src/unk_49b8e0.cpp 664), unk1f138 -> ringMonotonic (unk_481390.cpp 276,
unk_491fb0.cpp 573), steerAnalog int -> float (unk_49b8e0.cpp 641 `car->steerAnalog = value`, unk_490950.cpp 715
`= v4`), viewOffset/unkff8/unkffc/unk1000/unk1004/unk1008 int -> float (six members kept), DAT_00508d94..9c and
db4..dbc `extern float` (unk_491fb0.cpp 21-22). No member added or removed, so the declaration count is unchanged.
Per-file status before and after identical: unk_49b8e0 24/24 (4 NM), unk_490950 31/31, unk_491fb0 13/13 (1 NM),
unk_481390 53/53, reactors unk_411170 11/11, unk_44d260 9/9, unk_474c50 6/6 (1 NM), winmain 28/28 (1 NM).
Full run MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7.
Not touched (own file-local views with their own names, not the old Car): unk_465e90.h steerRange, unk_4666a0.h
viewOffset, unk_458700.h steerAnalog.

## Iteration 207 (Car plan step 3, header hygiene) (2026-12-15)

Steps 3a-3e of analysis/leads/car_unification_206.md; 3f (ModelObject) not started. All measured per file first
(22 touched TUs: 343 MATCH / 10 NONMATCHING before and after, identical per-function lines incl. the NONMATCHING
numbers), then a full run: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105);
relocset 7. No reactor TU (unk_411170, 44d260, 474c50, winmain) was edited; they only see the headers, and none of
the changed headers changed a count there (all four stay exact).
- 3a include/float_to_int.h holds FloatToInt; unk_479170.h and model_triangle_cache.h include it; the 18 identical
  copies (unk_414fe0, 425d80, 458700, 459890, 4654f0, 464ab0, 4666a0, 46d830, 46e880, 46eec0, 46fa80, 46fdf0, 47b4c0,
  477370, 47c460, 478020, 4758b0, 4807d0) are replaced by the include at the same place, old comment line kept. Not
  merged (different names): TSB_FloatToInt (unk_441370.cpp) and TrailFloatToInt (unk_40b0c0.cpp).
- 3b include/raw_vec3.h holds RawVec3; unk_469630.h and unk_4666a0.h include it.
- 3c unk_458700.cpp: the order requirement is that unk_495640.h (the full T_56b0b4) precedes rallytrophy.h, whose
  opaque T_56b0b4 view collides otherwise. It now includes unk_45e480.h after unk_495640.h (28/28 exact) with a comment.
- 3d the Wheel header's types are WheelNameString / WheelTyreSurface (unk_46c2c0.h, unk_46c2c0.cpp, ObjectName in
  unk_45e480.cpp); the `#define NameString` / `#define TyreSurface` pair is gone from unk_45e480.h. (unk_465e90.h's
  TyreSurface and unk_4666a0.h's NameString are different types and keep their names.)
- 3e include/cross_product.h declares `Vec3 CrossProduct(const Vec3&, const Vec3&)` (0x4203e0) once; unk_46c2c0.h,
  unk_459230.h and unk_41b9e0.cpp (two local copies) include it; the EnvVec pointer-returning overload is gone. Draw459270
  0x459270 needed a shape change: `(m.SetIdentity(), CrossProduct)(up, fwd)` with a by-value result into `const Vec3&`
  or `Vec3` costs a copy (+36 bytes, +0xc frame); taking the address of the returned temporary keeps the original call
  (1516 bytes, 1 byte off: the unwind state of the result local), exact with the old `Vec3 tmp` kept as an unread local,
  tagged `// fakematch:` (unread local = the result slot's state). W3_Vec's own CrossProduct view in unk_45ad10.cpp stays
  (a different parameter type, an overload, no collision).
- Superseded declaration lines whose trailing comments had to stay verbatim sit in `#if 0` blocks with a dated line.
- Merge review (iteration 207): both accepted, no overlap. Car plan steps 1 and 3a-3e done (3f ModelObject open).
  Lead: Draw459270 0x459270 now spells `&(m.SetIdentity(), CrossProduct)(up, fwd)` (address of a returned temporary, a
  VC6 extension) plus a tagged unread `Vec3 tmp`, to keep one CrossProduct declaration; look for a natural spelling
  (e.g. a named Vec3 result in the right scope) when the file is next visited. Next Car-plan steps: 2, 3f, 4, 5.

## Iteration 208 (Car plan steps 2 and 3f) (2026-12-15)

Steps 2 and 3f of analysis/leads/car_unification_206.md. Per-file status before (and after, identical, incl. the
NONMATCHING numbers ctor 13661 / 8622 and LoadTextures 2926 / 35): unk_45e480 22/22 (2 NM), winmain 28/28 (1 NM),
unk_411170 11/11, unk_44d260 9/9, unk_474c50 6/6 (1 NM), unk_452b20 12/12, unk_45ad10 12/12 (2 NM), unk_4856e0 123/123
(1 NM), unk_490950 31/31, unk_491fb0 13/13 (1 NM), model_triangle_cache 12/12, unk_4a65c0/4a7d30/4a7f30/4a7fd0/4a8560/
4a8ae0/4aa430 (all exact before; covered by the full run). No reactor flipped (no residue needed): the count changes of
this step did not move FUN_004a2440, LoadConfig, LoadSlot or SnowFall.
- Step 2 (include/unk_45e480.h, src/unk_45e480.cpp): `CarBody* body` (ctor `body = (CarBody*)bo`, GlowObject's parent
  parameter CarBody*; the header includes unk_41b9e0.h for the complete CarBody, so `delete body` stays the virtual
  call), `Player* player`, `RecPool recorder` (unk_401000.h; CarRecorder stand-in disabled in `#if 0`), `BYTE finished`
  at 0x1c907 and `float distanceDriven` at 0x1f140 split out of the padding. The four phantoms (Reset, SetVectorValue,
  FUN_00455070, SetCockpit) were verified not defined as CarObject:: (the functions are Car::ResetState 0x464800,
  Car::SetObjectField 0x464940, Car::LoadDriver 0x455070, Car::SetCockpitView 0x4691e0); the declarations are in `#if 0`
  blocks and the ctor calls `((Car*)this)->LoadDriver / SetCockpitView(0) / ResetState()` (until the switch, step 5,
  makes them plain member calls). SetVectorValue has no call site.
- Step 3f: one ModelObject. include/model_triangle_cache.h is the declaration (same ctor 0x4a6910, vtable 0x4e2930,
  0x12c bytes, mesh list +0x124, triangle cache +0x128); unk_45e480.h includes it and keeps the EffectBase-based stand-in
  in `#if 0`. The ctor's `new ModelObject(part)` takes the part as `(const ModelObject*)part` (a model-file part is the
  object the ctor copies; ModelFilePart stays the car-side view), `o->FUN_004a6d30()` is `RebuildTriangleCache()`.
  The ModelObject_size_check (0x12c) still holds.
- include/unk_46a8a0.h: `struct CarBody*` -> `class CarBody*` (C4099 gone), old line kept in a comment.
Full run MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7.
Next Car-plan steps: 4 (include unk_45e480.h in the 28 user TUs: unk_45e480.h is now include-safe against ModelObject,
FloatToInt, RawVec3, NameString, CrossProduct collisions), 5 (the switch).
- Merge review (iteration 208): accepted. The CarObject ctor calls Car::LoadDriver/SetCockpitView/ResetState through
  ((Car*)this) until step 5 makes Car one class; the 13 `new ModelObject((const ModelObject*)part)` casts are the same
  kind of interim (ModelFilePart is the car-side view). Next Car-plan steps: 4 (include unk_45e480.h in the 28 Car-user
  TUs) and 5 (the switch).

## Iteration 209 (Car plan step 4) (2026-12-15)

Step 4 of analysis/leads/car_unification_206.md: `#include "unk_45e480.h"` in the 28 Car-user TUs that lacked it, placed
immediately before the file's `#include "unk_481390.h"` (unk_458700.cpp already had it from step 3c). Files: unk_401270,
41b9e0, 44d260, 4563e0, 4581f0, 45dac0, 45de90, 465e90, 468720, 468c40, 46bb90, 481390, 48f130, 48f670, 49b8e0, 49fee0,
459890, 464ab0, 4654f0, 4666a0, 4807d0, 491fb0, 4856e0, 490950, 469630, 46c2c0, 459230 (+ 458700). The 12 files that
collided before step 3 compile cleanly now: no duplicate local definition was left to remove, no include-order fix needed.
Per-file `match.py` results before/after identical (function lines, byte counts, NONMATCHING numbers); only warning
line numbers shift by one. Exception by design: unk_41b9e0.cpp static-init symbols renumber, `// SYMBOL: _$E15` ->
`_$E19` (not the plan's _$E20: _$E19 is the init stub calling the HashMap ctor 0x402ca0, _$E20 the dtor stub), `_$E17` -> `_$E21` (function bytes unchanged, 18/18 + 4 NM; old lines' text kept in dated lines after them).
The reactor TU unk_44d260 (LoadSlot 0x44d6a0) stayed exact (9/9). No file reverted, none left out.
Full run MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite (with _$E20 on 0x41ba30 it was 1 definite: reloccheck pairs by marker and saw the dtor call); relocset 7.
The two old SYMBOL lines are the only `//` lines changed (rewritten in place, quoted in the dated lines after them).
- Merge review (iteration 209): accepted. All 28 Car-user TUs include unk_45e480.h with identical per-file results;
  only the two _$E SYMBOL markers in unk_41b9e0.cpp changed (_$E19/_$E21; the plan's _$E20 was the dtor stub). Next:
  step 5, the switch (unk_481390.h keeps `class Car;`, CarObject becomes Car).

## Iteration 210 (Car plan step 5, one Car class) (2026-12-15)

Step 5 of analysis/leads/car_unification_206.md: Car is one class, include/unk_45e480.h (the former CarObject: complete
layout, ctor/dtor, every Car method). include/unk_481390.h keeps `class Car;`; its old partial Car body sits in an `#if 0`
block under a dated pointer line (CarSetup/CarSub/CarWheel stay until step 6).
- Methods: the old Car's 93 declarations were checked against src/: all but FUN_0048e660 (already declared on CarObject,
  called by the ctor and five call sites) and the PlaceAt(const Vec3&, IdentityMatrix*) overload (a call-site spelling of
  0x45cc30, src/unk_491fb0.cpp 304) are defined as Car::. The 16 already on CarObject stay; the other 74 lines were copied
  verbatim (with their work-group comments) into the class under a dated line. Old ctor/dtor declarations dropped.
- Renames: CarObject -> Car (class, CAR_OFFSET / Car_*_check typedefs, unk_45e480.cpp ctor/dtor/ResetMessage, unk_452b20.cpp
  LoadWipers/LoadRainDrops); `CarObject* x = (CarObject*)this` -> `Car* x = this` (unk_45e480.cpp 3, unk_45ad10.cpp 4);
  PhysicsStep's `#define V ((CarObject*)this)` is gone (`this->`, dated line). SYMBOLs `??0Car@@QAE@PAVCarTextureCache@@HHHHHI@Z`
  / `??1Car@@QAE@XZ` (old text in dated lines; both MATCH / NONMATCHING found in the built object). The ctor's three interim
  `((Car*)this)->LoadDriver / SetCockpitView(0) / ResetState()` are plain calls (trailing history kept and extended).
- Old member uses (section 1 list): unk0..unk10 -> setup[0..4] (unk_445e80, unk_481390), setup.value[] -> setup[]
  (unk_46bb90, unk_4856e0), contact -> blk14e8.applied (unk_481390, unk_48f130), replayEndTime -> recorder.lastTime
  (unk_481390, unk_4856e0 x2, unk_491fb0), viewOffset..unk1008 -> interiorLoc/bumperLoc.x/y/z and unk100c -> &hoodLoc
  (unk_491fb0 x2), wheels -> wheel (Wheel*, unk_49b8e0; CarWheel now unused), stage -> ((CarSub*)blk14e8.stage) (unk_49b8e0
  surface, unk_490950 aiPath), clutch -> drivetrain.clutch (unk_490950). `new Car` (unk_490950 Player::CreateCar): the local
  `setup` is `CarTextureCache*`, the two GameView reads cast (GameView keeps BYTE textures1/2).
- Reactors: the switch alone flipped FUN_004a2440 0x4a2440 (winmain, 3099 / 1973) and SaveGame::LoadSlot 0x44d6a0
  (unk_44d260, 2059 vs 2053 / 1220); LoadConfig and SnowFall stayed exact. Unused-typedef probes at the file top: winmain
  exact for k = 14..16 (not 0..13), LoadSlot for k = 6..16 (not 0..5). Settled in include/unk_45e480.h with +14 real
  members from the car views (tagged `fakematch:`, dated): contactTimer/effectsTimer/tracksTimer 0x1414 (was float timer[3];
  Car::Update counts them down in 0.02 s steps for ProcessContacts / EmitEffects / UpdateTyreTracks), overlayRpmMax,
  overlaySpeedMax, interiorRpmMax, interiorSpeedMax 0x1f08 (was BYTE unk1f08[0x10]; CarIniView), the nine words 0x1f2b0
  (was int unk1f2b0[9]: respawn/hit/place speech times, respawnCount, hardHits, windowBreaks, lightBreaks, hardCount,
  softCount; CarSoundView, CarDamageView, the respawn and light views; ResetState writes them in the old order) and
  CarSlot12 id/aux/timeout (CarSoundView's CrashSlot). Measured +12 first (winmain exact at +2..+4 more), then +14: both exact.
- Lead: CarSlot12 is CrashSlot (include/unk_4666a0.h); using CrashSlot directly is -3 symbols for the reactors. CarModelCache
  is ModelCacheState (include/unk_4ade80.h: ctor 0x4ade40, dtor 0x4ade80, Release 0x4ae0e0, Reload 0x4ae1f0); CarEventQueue
  is TrailQueue (include/unk_40b560.h: push 0x40b580, 0x40b600; unk90 = time[4], unka0 = used[4], unka4 = head).
- Merge review (iteration 210): accepted. Car is one class (CarObject renamed; unk_481390.h keeps `class Car;`). The
  switch flipped FUN_004a2440 and SaveGame::LoadSlot (not predicted by the planning probe); 14 real members named from
  the car views restore both (tagged fakematch:). Leads: two declarations carried over from the old Car are not defined
  as Car:: — FUN_0048e660 (0x48e660 is the shared empty destructor) and the PlaceAt(const Vec3&, IdentityMatrix*)
  overload that unk_491fb0.cpp uses to call 0x45cc30 — give those calls their real targets. Duplicate types: CarSlot12 =
  CrashSlot, CarModelCache = ModelCacheState, CarEventQueue = TrailQueue. Interim cast ((CarSub*)blk14e8.stage). Next:
  plan steps 6 (CarWheel/CarSub/CarSetup clean-ups) and 7 (file-local views to members).

## Iteration 211 (Car plan step 6) (2026-12-15)

Step 6 of analysis/leads/car_unification_206.md plus the iteration-210 merge-review leads. Baseline per-file status (identical after):
unk_491fb0 13/13 (1 NM, FUN_00493650 5688 / 3496), unk_45e480 22/22 (2 NM, ctor 13661 / 8622, LoadTextures 2926 / 35), unk_45ad10 12/12
(2 NM, UpdateWheelContact 1138 / 235, PlaceAt 3614 / 824), unk_49b8e0 24/24, unk_490950 31/31, unk_481390 53/53, unk_48f130, and the reactors
winmain 28/28, unk_411170 11/11, unk_44d260 9/9, unk_474c50 6/6 (220/220 marked, 11 NM over the 11 files).
- (a) PlaceAt: src/unk_491fb0.cpp's call is `car->PlaceAt((StartPosition*)&Vec3(0.0f, 5.0f, 3.0f), &world)`, the real declaration
  `Car::PlaceAt(StartPosition*, void*)` (0x45cc30, unk_45ad10.cpp). A StartPosition local (any declaration place, any store order) or a
  named Vec3 local builds FUN_00493650 at 5696-5700 bytes (NONMATCHING numbers change); the temporary keeps 5688 / 3496, so it stays
  (a temporary Vec3 reinterpreted as the 12-byte StartPosition, same layout). The overload declaration itself is NOT withdrawn: with it gone
  (-1 declaration) FUN_004a2440 flips; unused typedefs in the header need >= 6 (members from padding split with the views' names:
  noFrontLight, wiperPhase, unk1e00, unk1bca8, 1..4 of them, were not enough; BYTE splits k = 7..10 were exact but are no real set).
  The declaration stays with a dated line saying so; nothing calls it.
- (a) FUN_0048e660: it is an empty method called as `car->FUN_0048e660()` (this = car) from six Car-side call sites and the constructor;
  it has no real name or owner other than "the empty function the linker folds into 0x48e660" (RaceMode::Lock holds the marker; the same
  body also stands for ~SaveGame, ~RaceSession, ...). Car::FUN_0048e660 is now defined (empty, unmarked) at the end of src/unk_45e480.cpp, so
  the declaration is no phantom; a free function cannot replace it (the calls pass ecx = car). A per-class cast to RaceMode::Lock would be a view.
- (b) CarSlot12 = CrashSlot: layouts agree (three ints), but the type swap (-4 symbols: the struct tag and id/aux/timeout) flips FUN_004a2440
  and SaveGame::LoadSlot; with the swap, header typedef probes (immediately before `class Car`) were exact for winmain at k >= 16 (15 not) and
  LoadSlot at k >= 8; members split from padding (k = 7..10 exact, 14/18 not for winmain once noFrontLight stood) show the weights are not
  1 per symbol. No real set of that size exists in the views (noFrontLight, wiperPhase, unk1e00, unk1bca8 are all that name padding), so the
  swap was reverted; a dated line sits after CarSlot12. NOT done. CarEventQueue = TrailQueue: tried `TrailQueue queue` in place: the ctor
  becomes 13646 / 9754 and the destructor (exact) drifts (unwind state 0x4d -> 0x4c, 2211 vs 2276 bytes): the original's queue has element
  types with empty ctor/dtor (QueueId / QueueEntry arrays, EH funclet 0x4649f0) which TrailQueue (plain DWORD/float arrays) lacks. It needs
  TrailQueue's members retyped inside its exact TU (unk_40b0c0.cpp) and the reactor header unk_411170.h: left. CarModelCache = ModelCacheState:
  not started (three declarations: unk_45e480.h, unk_4ade40.h with the ctor 0x4ade40 definition in unk_4ade40.cpp, and ModelCacheState in
  unk_4ade80.h, which includes unk_45e480.h; Game::models and ModelCacheUpload also use the car-side class): needs the ModelCacheState
  declaration moved ahead of the Car header and ctor 0x4ade40 rewritten over List/vector members; left.
- (c) blk14e8 -> stageRef (CarStageRef: the stage pointer the car drives on, with the contact bookkeeping around it; 12 code lines in
  unk_48f130, unk_45e480, unk_45ad10, unk_49b8e0, unk_490950, unk_481390 and the header; count-neutral). CarWheel and CarSub stay: unk_468720.h
  (`struct CarWheel wheels[4]`) and unk_468720.cpp (`((CarSub*)v->stage)->surface[s]`) still use them and belong to this round's view agents.
  CarSub::surface at 0x33c is not a free Stage member: stage.h puts StageScene (0x1a0 bytes) at 0x1a0, so 0x33c is StageScene::cells (scene
  + 0x19c, the cell array pointer); the read `surface[s]` indexes from that pointer slot, which needs its own evidence before it gets a name
  in stage.h. `int setup[5]` stays: CarSetup is the type of the replay position fixes (lastFix / newestFix) and CarSetupView; a CarSetup member
  would rewrite the `setup[i]` uses in unk_46bb90.cpp (view agent) and unk_481390.cpp / unk_4856e0.cpp for no gain.
Net change: unk_491fb0.cpp call, unk_45e480.cpp (Car::FUN_0048e660), the blk14e8 rename, comment lines in unk_45e480.h.

## Iteration 211 (Car plan step 7, views A) (2026-12-15)

Easy views of analysis/leads/car_unification_206.md step 7, one TU at a time (per-file match.py results identical before and after:
every function MATCH or NONMATCHING with the same byte counts); full run MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0.
- Done: SunCar (src/unk_45dac0.cpp: `body->world.m` / `&body->boxC.x`, the view kept under a dated pointer line in `#if 0`).
  Partly: IC_Car (src/unk_458700.cpp: Car::ShiftToSelectedGear, CarInput::ShiftGears (`body->vel`), ApplyGearRequests use Car members),
  CarSetupView (src/unk_465e90.cpp: SetGearingPreset, SetBalancePreset, SetSteeringPreset), RaceCar (src/unk_468720.cpp: RespawnAtIndex,
  EnableTyreTracks, DisableTyreTracks).
- Left, with the missing/different Car member (type questions; each view's header or source has a dated comment):
  - LightsCar: LightRec is `CarLight* light, BYTE flag, int mesh, int unkc` (view: LightSprite*, dead, float* target, int* out); Car+0x1c738 is padding; glows are ModelObject*.
  - MirrorCar: CarBody boxC/axisZ/m2 are IV / Mat4 floats where the code uses Vec3 (`Vec3 eye = centre`, out-of-line `-axisZ`); MirrorCar::CanSee 0x464ea0 is a method Car does not declare.
  - IC_Car (CarInput::Update): spring[0..1] +0xc/+0x18/+0x24/+0x2c/+0x30 floats (Car+0xcf4..0xd4c) lie in the opaque CarSpring (EmptyBlock<0x34>).
  - M2_Car: body+0x234 is the opaque `BodyAttach* attach` (view: M2_Box lo/hi), CarBody lacks FUN_0041d7d0 / FUN_0041fc60, Car+0x1464 is CarTrace (view: M2_Query with box/sphere/mode).
  - EnvCar: Car+0x1bce4 is `PolyObject* obj1bce4` (virtual dtor only; view EnvTarget has cursor at +0x50), Car+0x1428 is still `int unk1428` (draw counter).
  - CarSetupView (LoadTyreDynamics, SetSuspensionPreset): Car+0x1500/0x1680 are RawMatrix[] (view: TyreSurface 0x40-byte records), the suspension rate is in the opaque CarSpring (+0x18), springTable/damperTable (0x1138/0x11fc, 16 floats) overlay frontRest[5]/rearRest[5]; also used by unk_45e480.cpp.
  - RaceCar (DetectStuck, RespawnAtCheckpoint, UpdateCheckpoints): stuckState/stuckTime are `int unk1f118/unk1f11c` (time is float), speedSq is int (read as float), CarBody::pos is ScenePoint where Stage::NearestCheckpoint takes Vec3*, RaceStage/RacePlayer fields (Stage+0xa0c checkpoints, Player+0x1884..0x1a50) are missing from Stage/Player.
  - CarModelView: 0xfa0/0xfa4 CarModelCache/CarTextureCache lack Reload/Upload, 0xfac/0xfd4 are CarList objects (view: node heads), parts are ModelObject*/PolyObject*/plain ints (0x200c, 0x2020, 0x2024, 0x2048) where the view reads flags at +0xc.
- No header included by the reactors was changed except comment lines (unk_45de90.h, unk_464ab0.h, unk_459230.h, unk_465e90.h, unk_468720.h, unk_468c40.h are not reactor includes); reactor TUs exact in the full run.

## Iteration 211 (Car plan step 7, views B) (2026-12-15)

Step 7, the easy views of unk_46bb90 / unk_469630 / unk_4666a0 / unk_4654f0 / unk_459890. Result: none dropped, no source file
touched (so no per-file or full run was needed; state stays MATCH 2024 / NONMATCHING 61). Each view was mapped to Car by offset
(include/unk_45e480.h); every one needs a Car member that is still padding/EmptyBlock/void* or has another type than the view
(a type question for the owner of unk_45e480.h, not a cast), or a member of CarBody / Stage / RecPool that does not exist.
Views left, with the blocking member (offset, evidence):
- CarDamageView (unk_459890.h; ApplyWheel, RepairBody, RebuildLights, Reset*, Get*Damage): `int wheelDamage[4]` 0x1c73c is float
  (GetWheelDamage sums and clamps it as float, ApplyWheel multiplies by 0.45f/0.96f; unk_4654f0 GetState2/SetState2 scale it as float);
  `latch[0..6]` 0x1c900 (ResetZone1..3 / ResetBrakeDamage / ResetWheelDamage / ResetSteeringDamage / RepairBody write one byte each) is
  still `BYTE unk1c900[7]` (latch[7] is `finished`); spring[4] 0xce8 is CarSpring = EmptyBlock<0x34> (view reads a/b/c at +0xc/+0x10/+0x14);
  LightRec 0x1bd40.. has `int mesh / int unkc` where the view has `int* target` at +0x0c and `int value` at +0x10; `void* marker` 0x1bd30
  (view: object with state at +0x38); glow[8] 0x1be9c is ModelObject* (view: sprite with SetParent 0x4b2b30, name at +0x14);
  hoodCrash / trunkCrash are ModelObject* (view: DmgBody, mesh list at +0x124, which CarBody has as meshHead 0x124 of another type).
- ContactView (src/unk_459890.cpp; ProcessContacts NM): same wheelDamage float, same LightRec / marker / lamp types, `EmptyBlock<0x28>
  contacts[0x100]` 0x1c914 (view HitRec: strength, two HitVec, three factors), CarSpring pos at +0x00 (HitSpring), hitMin/hitMax =
  damageSpeedMin/Max (exist), hardHits..softVolume exist (iteration 210). Left as is; the NM numbers are the guard when the types land.
- CarSnapView (unk_46bb90.h; also used by unk_44d260.cpp 274/412/532/591): `void* marker` 0x1bd30 (mode at +0x38), `ModelObject* glow[8]`
  (view: SnapEffect Show 0x4b2b90 / SetParent 0x4b2b30), LightRec fields as above (target/off/on at +0x0c/+0x10/+0x18), ModelObject
  hoodCrash/trunkCrash mesh Save 0x4b99c0 / Restore 0x4b9a60 (meshes.At(0) of SnapMeshList). Exist already: damage floats
  (damageBody/Zone2/Zone3/Zone1 0x1c74c..0x1c758; the view calls 0x1c758 shiftLimit), hitA/hitB, wheel angles (Wheel brakeDamage 0x2a0 /
  steer 0x2a4), lamp0..3 .state, snapshot[3]; `wheelDamage` here is the int `values[4]` 0x1c73c (a copy, int in the snapshot: same type
  question as above).
- CarGaugeView (DrawGauges 0x46a200, FlushMessageQueue 0x46a850): `EmptyBlock<8> dashPos` 0x1ed0 is two floats x, y (the dashboard origin
  scales every quad); everything else exists (metersKmh/metersMph 0x1ec8/0x1ecc, overlay*Location / *Size, overlayRpmMax/SpeedMax, raceTime,
  queue = CarEventQueue::Flush, drivetrain, body->vel is CarBody::vel). Needs `struct DashPos { DashPos(){} ~DashPos(){} float x, y; }`
  (keeps EH state 0x1d).
- CarMixView (0x469e20, 0x469ea0): `int mix[4]` 0x1bcac is float (normalised weights); `vector<MaterialSprite*> vec1bcc4` is the view's
  vector<PartSub*> (PartSub.v RawVec4 at +0x88); stage dust/scale at Stage +0x51c/+0x69c and light at +0x1e8 are not Stage members
  (stage.h has aiPath 0x1368 only); wheel active/slipA/slipB are Wheel active 0x298 / lonSlipSpeed 0x304 / 0x308 (exist).
- CarRenderView (0x469630-0x4699ff, CanSee 0x464ea0, Draw459270 0x459270): `int colourA/B/C` 0x2074.. are ColourPart* (SetColour 0x4021b0,
  scene at +0x0c); `CarList<MaterialSprite*> materials` 0xfac is the view's MaterialNode* chain (data at +8: ambient 0x40, diffuse 0x70);
  `int unk1420/unk1424` are the view's timerA/timerB; shadowTyre[4] 0x1f1c / obj1ff0 are RenderCaster (pos 0x14, matrices 0x20/0x60);
  Stage light/dust (above); CarBody vs RenderBody (Centre 0xb8, Radius 0xc4); `kind` 0x1bce8 = shadowMode, `obj1bce4` = cubeMap.
- EmitCar (EmitEffects 0x469a20, UpdateTyreTracks 0x46a000): CarBody has no sprayLevel / sprayOrigin / sprayDir at 0x268/0x26c/0x278
  (unk_41b9e0.h stops at `DWORD d268`); Stage has no trackMark/dust/smoke tables at 0x56c/0x5bc/0x60c; `slot` 0x1ec0 is the view's
  `detail` (effect detail 0..2; the car.ini/ctor name `slot` is arg f: name conflict to settle); `hitPoint[4]` 0x1e54 is the view's
  wheelAxis (same Vec3 array, name conflict); exhaust is ExhaustSmoke + exhaustTail (exists).
- CarSoundView (unk_4666a0): slot[5] stride 0x74 (SoundSource 0x70 + SurfaceSound*) is ten separate members slotSound0..4 / slotSurface0..4
  (loops and InitSlot(v, k, ...) need an array of one struct), crash[3] is crashSound0..2, layer[8] is engineLayer[4] + exhaustLayer[4]
  (contiguous, but two members), `lastZone` 0x1f15c is `int unk1f15c`, queue CarMessageQueue vs CarEventQueue, ring[16] SurfaceZone* vs
  `int ring16[16]`, `ringHead` 0x1f248 vs `int unk1f248`, SoundBody/SoundWheel/SoundStage vs CarBody/Wheel/Stage, `viewOffset` 0xff4 is
  interiorLoc.x (float, exists). The array-of-struct question (SoundSlot) is the main one; the named members stay for the EH states.
- CarReplayView (SetReplayMode / LoadReplay / SaveReplay): `RecPool recorder` has Start/Stop but no Save 0x401920 / Load 0x401a40 (they are
  RecList:: in unk_401270.cpp / unk_4018f0.h, which has the same methods as the view's ReplayRecorder; RecPool and RecList are one object,
  the 0x2c-byte recorder). Needs RecPool and RecList unified in include/unk_401000.h (a header change with a declaration-count effect on every
  TU that includes unk_45e480.h: reactors).
- CarStateView (unk_4654f0.h; also unk_401270.cpp 161 RecPool::Push): wheelDamage float (above); `CarSpring spring[4]` fields length/travel/load
  (+0x08/+0x0c/+0x10); CarBody has the rot words (+0x14c.. as Mat4Src src14c), vel (linMom 0x19c..) but StateBody reads them as ints; stage
  tyre[]/normal/friction at Stage +0x24c/+0x38c/+0x47c (Stage has vec2s at 0x38c only); `Controls()` / `Drive()` overlays (fakematch) sit at
  throttle 0x1338 and 0xf7c (the Car+0xf7c start of the handbrake block is unknown); `damage` 0x209c mix1, `damageOut` 0x20a0 unk20a0,
  `damageSet` 0x20a4 unk20a4 (ints/floats unnamed).
Leads for the owner of include/unk_45e480.h (cheapest first): wheelDamage int -> float (unblocks CarDamageView, ContactView and the
GetState2/SetState2 half of CarStateView), `latch` bytes at 0x1c900 (seven named BYTEs: bodyRepaired.. per ResetZone1..3 etc.), `float mix[4]`
0x1bcac, DashPos x/y (CarGaugeView), LightRec fields (`int* target` 0x0c, `int off`, `int on`), CarLamp/marker (`SceneObjectRef* marker` with a
state int at +0x38), glow as the sprite type, SoundSlot arrays; on the other classes: CarBody 0x268.. spray block, Stage 0x1e8/0x51c/0x56c/0x69c
tables, RecPool::Save / Load.
- Merge review (iteration 211): step 6 partly accepted — stageRef rename, the empty Car::FUN_0048e660 (folded into
  0x48e660; callers pass the car in ecx) and the documented duplicate-type measurements. The PlaceAt part was NOT
  taken: the step-6 agent's call `car->PlaceAt((StartPosition*)&Vec3(0.0f,5.0f,3.0f), &world)` (a cast from a Vec3
  temporary to an unrelated type) plus keeping the overload declared with no caller only for the winmain residue is
  worse than the previous state, so src/unk_491fb0.cpp and the overload stay as at iteration 210 (the overload is a
  known phantom with one caller; lead: settle whether 0x45cc30's first parameter is a Vec3 or StartPosition). Views:
  SunCar gone, IC_Car/CarSetupView/RaceCar partly on Car members; the rest wait on Car member types. Next header round
  (one agent), from both view sections: wheelDamage float, latch bytes 0x1c900, float mix[4], DashPos 0x1ed0,
  stuck timers/speedSq float, CarSpring layout, LightRec/marker/glow types, SoundSlot arrays; each measured against the
  four reactors, residues from real members only.

## Iteration 212 (Car member types for the views) (2026-12-15)

Cheapest-first member types of include/unk_45e480.h from the iteration-211 lists. Per-file match.py results identical before/after for
unk_45e480, unk_4654f0, unk_459890 (ProcessContacts NM 3722 bytes / 344 differing), winmain, unk_411170, unk_44d260, unk_474c50 (checked after
every header change); unk_469630, unk_468720, unk_458700 all marked functions match.
- Landed: (1) `float wheelDamage[4]` (0x1c73c); unk_4654f0 GetState2/SetState2 and unk_459890 (GetWheelDamage, ResetWheelDamage, the
  apply loop of ApplyWheel, GetState) read it as a Car member. In ProcessContacts the `v->wheelDamage[w]` spelling stays: as a Car
  member it moves the NM from 344 to 350 differing bytes. (2) `BYTE damageLatch[7]` (0x1c900; finished is the eighth latch byte): ResetZone1..3,
  ResetBrakeDamage, ResetWheelDamage, ResetSteeringDamage, RepairAll (`finished = 0`), RepairBody use the members. (3) `float mix[4]`
  (0x1bcac; the view's uses in unk_469630.cpp stay `v->mix`, they sit beside Stage fields that do not exist). (4) dashPos: the
  EmptyBlock<8> instantiation gets an explicit specialization with `x, y` (anonymous struct in a union with `xy[2]`), like CarSpring. Plain
  `float x, y` flipped FUN_004a2440 (jumps 2 bytes short: register tie), `float xy[2]` and the union are exact; the union is kept.
  CarGaugeView is gone: Car::DrawGauges and FlushMessageQueue (unk_469630.cpp) use dashPos, overlay*Location/Size, overlay*Max, metersKmh/Mph,
  drivetrain, raceTime and queue; CarGaugeView / CarQueue sit in `#if 0` in unk_469630.h. (5) `int stuckState`, `float stuckTime` (0x1f118 /
  0x1f11c) and `float speedSq` (0x1f13c): RespawnAtCheckpoint reads speedSq as a member. DetectStuck stays on RaceCar: with the stuck members spelled
  on Car it builds 497 bytes (463 original). (6) CarSpring is already the named EmptyBlock<0x34> specialization (springConst, rest, compress, limit,
  dampRate); IC_Car is gone: CarInput::Update reads spring[0..1], wheel[0..3].steer / unk310 / unk314 and maxStrength (Wheel fields exist; the
  two unk31x are unnamed in Wheel) - IC_Car / IC_Body in `#if 0` in unk_458700.cpp.
- Views dropped: CarGaugeView, IC_Car (+ IC_Body, CarQueue). Not dropped, one reason each:
  CarDamageView/ContactView (unk_459890): LightRec fields (`int* target`/`int off`/`int on` at 0x0c/0x10/0x18), `void* marker` 0x1bd30,
  `glow[8]` / hoodCrash / trunkCrash types (7) and the `contacts` HitRec: no evidence-backed type change attempted in the budget.
  CarMixView / CarRenderView / EmitCar: Stage tables (0x1e8, 0x51c, 0x56c.., 0x69c) are not Stage members. CarStateView, CarSnapView:
  marker/glow/LightRec (7) and Stage tyre tables. RaceCar: DetectStuck (above), RespawnAtCheckpoint / UpdateCheckpoints (RaceStage/RacePlayer
  fields, ScenePoint vs Vec3). CarSoundView (8): SoundSlot array-of-struct not started (ten separate members slotSound0..4 / slotSurface0..4
  need one struct per slot and the EH state numbers follow the member names).
- Not done: (7) LightRec / marker / glow types and (8) SoundSlot: budget spent (about 45 compiles); next owner starts with LightRec.
- Reactors: none flipped except the dashPos probe above (reverted to the union spelling before the full run).
- Merge review (iteration 212): accepted; the dashPos union got a dated fakematch: line at the merge (plain float x, y
  flips FUN_004a2440, so the union is a declaration shape chosen for the reactor). Left for the next typing round:
  LightRec/marker 0x1bd30/glow types, the SoundSlot arrays, Stage/CarBody members for CarMixView/CarRenderView/EmitCar,
  RaceCar's DetectStuck (member spelling builds 497 vs 463 bytes).

## Iteration 213 (Car light/glow/sound types) (2026-12-15)

Items (7) LightRec / marker / glow and (8) SoundSlot of iteration 212. Per-file match.py status recorded before and compared after the item
(unk_45e480, 45de90, 459890, 46bb90, 4666a0, 44d260, 4654f0, 469630 and the reactors winmain, unk_411170, 44d260, 474c50): identical (ctor 13661 /
8622, LoadTextures 2926 / 35, ProcessContacts 3722 / 344, every other marked function MATCH); reactors exact after the item, no residue needed.
- Landed (7): LightRec = `CarLight* light, BYTE broken (was flag), float* mesh, Texture** target, Texture* off, int unk14, Texture* on`.
  Evidence: UpdateLights 0x45de90 compares `*mesh > 0.3`; RebuildLights 0x45a980 / AttachLights 0x4646c0 store `mesh->Find(&light->name)` where the
  view's `name` at +0x14 is SceneNode::position and MeshModel::Find 0x4b9790 is `float* Find(const float*)` (include/unk_4b8b10.h); the constructor
  stores the glow material at +0x0c and its first dword (the Sprite's `texture`) at +0x10 (now `.target = &ms->texture; .off = ms->texture`);
  the snapshot restore and RebuildLights write `*target = on` / `off`. `on` is never set (0). `void* marker` is `MaterialSprite* marker`: the
  "windows" material (`marker = m` in LoadTextures, `m` is the file's MatView over the MaterialSprite; the line is `(MaterialSprite*)m`:
  `it.Data()` instead builds 13664 / 8776); its +0x38 (state/mode, Sprite::unk38) and +0x88 (colour, Sprite::unk88) are read by the views.
  glow[] stays `ModelObject*`: the constructor 0x4a6ac0 is the glow-copy overload of ModelObject (include/model_triangle_cache.h); the
  constructor's `(ModelObject*)go` casts come from the file-local GlowObject stand-in (CarBody*/MaterialSprite* arguments) and are left.
  Uses converted: SetLightIntensity (`light->scale`, CarLight 0x130 = the view's `intensity`) and RepairBody (damageBody, `body->Meshes().At(0)->Repair()`,
  trunkCrash/hoodCrash `meshes.At(0)->Repair()`, lamp0..3, marker->unk38, hitA/hitB, damageLatch[0]) read Car members; both MATCH.
- Views not dropped: LightsCar (UpdateLights), CarDamageView/ContactView (RebuildLights, ProcessContacts), CarSnapView. Remaining blocker
  for all four: the light sprite calls. `Show 0x4b2b90` is SceneNode::Detach and `SetParent 0x4b2b30` SceneNode::AttachTo (src/scene_object.cpp), the
  flags byte at +0x0c and `position` at +0x14 are SceneNode fields; CarLight derives from EffectBase (empty) with CullSphere bounds / right..position
  at 0xb8 / 0x60..0x90, so it needs `CarLight : SceneNode` with bounds/position rewritten over SceneNode's boundsA / world (exact TU unk_46e880.cpp, ctor
  EH and the Render operand order; unk_46e880.h is a reactor include) before the views can call `light->Detach()` and flag members. A second blocker
  for AttachLights/RebuildLights: AttachTo takes a SceneNode* and Car::body is CarBody* (ModelBase, not a SceneNode). CarLamp.target/off/on are the same
  Texture slot (the constructor writes `lamp1.target = (int*)ms`): retype to Texture** / Texture* is the cheap next step. UpdateLights also needs
  `int noFrontLight` at 0x1c738 (still padding in Car) and the gear/brake/lightPos/broken members (not checked).
- (8) SoundSlot: NOT done, with evidence. Probe (reverted): `struct { SoundSource sound; SurfaceSound* surface; }` as five separate members is
  byte-neutral (dtor 2276 exact, ctor 13661 / 8622), but `slotArr[5]` of that struct builds the destructor DIFF (2222 vs 2276 bytes, 831 differing) and
  the constructor 13616 / 9901: an array is one EH state, the original has one state per SoundSource (0x3b..0x42), so the five slots are five separate
  members (like crashSound0..2, and engineLayer[4] / exhaustLayer[4] being two states, not layer[8]). The view's slot[k] / crash[k] / layer[i + 4] indexing
  has no Car spelling; CarSoundView stays (the named members stay for the EH states). A per-slot struct type would only rename the members.
- Merge review (iteration 213): accepted. LightRec and marker typed from their creation sites; the SoundSlot answer is
  a finding (one EH state per SoundSource, 0x3b..0x42, so separate members are the original layout). Next for the
  views: CarLight : SceneNode (CarLight's exact file unk_46e880.cpp and reactor-reaching unk_46e880.h; own round),
  CarLamp target/off/on as Texture**/Texture*, noFrontLight at 0x1c738.

## Iteration 214 (CarLight as SceneNode) (2026-12-15)

Baseline per-file status recorded from a full non-quiet run before the edits (ctor 13661 / 8622, LoadTextures 2926 / 35, ProcessContacts 3722 / 344,
FUN_004a2270 1 differing byte, SnowFall::InitParticles 15; every other marked function MATCH); the four reactors (winmain, unk_411170, unk_44d260,
unk_474c50) compared line by line after items 2 and 3 together: identical, no residue needed.
- (1) CarLight : SceneNode: evidence holds (EffectBase's ctor 0x4b2830 is SceneNode::SceneNode; unk4/unk8 = type/id, right/up/forward/position = rows of
  `world` at 0x60, `bounds` 0xb8..0xcc = boundsA.c / d / e / flags). A probe was built (kept at
  scratchpad/carlight_try, not applied): CarLight's own members removed, `SceneNode::Slot5(void*, void*)` renamed `Render(RenderDevice*, Camera*)`
  (CarLight::Render overrides slot 5), `SceneBounds::SetOriginSphere(r)` / `Enable()` inline members (`c = ScenePoint(0, 0, 0)`, not three float stores: the
  three stores sink the z store behind the vptr store and the ctor is 56 bytes off), accessors over `world.m[0/4/8/12]`. Result: ctor, dtor, SetSize,
  scalar deleting dtor exact; CarLight::Render DIFF 6 bytes: the x term of `Dot(-v, Forward())` loads `[eax]` (the -v temporary) before `[esi+0x80]`
  where the original loads forward.x first. Tried (all identical 6 bytes): `*(Vec3*)(world.m + 8)`, const accessor, ScenePoint& accessor with a ScenePoint
  Dot parameter, swapped Dot arguments, swapped operands in the body, a local for the reference, a raw `(BYTE*)this + 0x80` accessor (not a spelling
  issue of the address); `float bx = b.x` local in Dot makes it worse (1126 bytes, fxch). Reverted: CarLight stays on EffectBase, so the views'
  Show / SetParent calls (SceneNode::Detach / AttachTo) keep the raw views (LightSprite, CarLightPart, SnapEffect, SnapLight). CarBody is not a
  SceneNode (it derives ModelBase, whose pos / rot / world / box fields only mirror the SceneNode layout), so AttachLights / RebuildLights would still
  need `AttachTo(SceneNode*)` with a CarBody*: listed, not cast.
- (2) Landed: CarLamp is `Texture** target, Texture* off, Texture* on` (constructor: `lampN.target = &ms->texture; lampN.off = ms->texture`; the ".on" use is
  `Texture::alphaBoost` at +0x60, was `*(int*)(lamp0.on + 0x60)`); SnapLamp in include/unk_46bb90.h is the third copy and keeps its int fields (CarSnapView).
- (3) Landed: `int noFrontLight` at Car+0x1c738 (split from unk1c738[4]); written by UpdateLights, cleared by RebuildLights. Views' copies became padding.
- UpdateLights (0x45de90) now reads Car members: body (CarBody::pos / rot / box / boxB), noFrontLight, lightBreaks, lightPos, brake, drivetrain.gear;
  LightsBody is gone and LightsCar keeps the light records, sprite1be90 / lightsLit / lightsBraking (the first dword written is Sprite's texture: int vs
  Texture*, not retyped) and the glows (LightSprite::Show). RebuildLights writes `noFrontLight`; the three `((CarSnapView*)car)->snapshot[2]` uses and the
  `CarSnapView* car` local in src/unk_44d260.cpp are `Car::snapshot[n]` (SaveGame code, LoadSlot MATCH).
- Views left: LightsCar (Show, sprite1be90), CarDamageView / ContactView (SetParent / Show on DmgSprite, ProcessContacts members), CarSnapView
  (SnapLamp / SnapLight / SnapEffect / SnapObject parts). Next: the Render x-term tie in CarLight : SceneNode (a different lever than Forward()'s spelling).
- Merge review (iteration 214): accepted (CarLamp texture types, noFrontLight, UpdateLights and the LoadSlot snapshot
  on Car members). The reverted CarLight : SceneNode probe is kept in analysis/leads/carlight_scenenode_214/ (only
  CarLight::Render 6 bytes off, a Dot operand load order) — a good target for a focused round.

## Iteration 215 (CarLight : SceneNode) (2026-12-15)

- Landed the iteration-214 probe (analysis/leads/carlight_scenenode_214/) with one fix: CarLight::Render reads the light's position through
  the real `SceneTransform::translation()` (`world.translation().x/.y/.z` in the prologue and in the depth term), the form ModelObject::Draw
  0x4a73d0 (src/model_triangle_cache.cpp) uses for its camera offset. Render is exact (1124 bytes). Finding: the Dot x-term order
  (`fld [esi+0x80]; fmul [eax]`) never depended on Forward()'s spelling; it follows the spelling of the position reads elsewhere in the
  function: `world.m[12..14]`, `Position().x`, or a raw `(BYTE*)this + 0x60` accessor all flip it (6 bytes), and so does the raw accessor in the
  old EffectBase layout, while the member array `position[i]` (old) and `translation()` (new) do not. Not a symbol-count tie: 10 typedef
  counts (1..47) before the function left the 6 bytes unchanged.
- `SceneBounds::Enable()` of the probe is dropped: the ctor's `boundsA.flags |= 1` written plainly is exact. That also settled SnowFall
  0x474c50: with Enable() it flipped (4 bytes, ebx/ebp reload order; exact for +8, +24, +48, +56, +60, +62, +63 typedefs, not 0, +2, +4, +6,
  +40), without it exact. LoadConfig 0x411600, SaveGame::LoadSlot 0x44d6a0 and FUN_004a2440 stayed exact in both. No residue declarations
  added, nothing tagged (the plain form is also the simpler source).
- Car::UpdateLights 0x45de90 (exact): reads Car::lightFrontLeft/Right/Rear/Brake/Reverse (LightRec: broken, mesh, target, on) and Car::glow
  (ModelObject*), calls SceneNode::Detach (the view's Show 0x4b2b90) and sets SceneNode::flags on the brake/reverse CarLights. LightSprite,
  LightsRec and the previous LightsCar are disabled blocks in include/unk_45de90.h; LightsCar keeps only `int* sprite1be90` (Car's is a
  Sprite*, written as an int through its first dword).
- Not converted (types do not allow): RebuildLights 0x45a980 (include/unk_459890.h DmgSprite/DmgLight) and Car::RestoreSnapshot 0x46be50
  (include/unk_46bb90.h SnapEffect/SnapLight) call SetParent = SceneNode::AttachTo 0x4b2b30 with Car::body, a CarBody (ModelBase, not a
  SceneNode); RestoreSnapshot uses Detach and AttachTo on the same pointer. AttachLights (src/unk_45e480.cpp CarLightsView) is the same case.
  Listed, not cast; dated lines in both headers.
- Per-function status before = after (full non-quiet runs; only SceneNode::Slot5 0x4b3000 is now named SceneNode::Render). Full: MATCH 2024 /
  NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; every `//` line of the main repo's versions of the
  eight changed files present verbatim. Files: src/unk_46e880.cpp, include/unk_46e880.h, src/scene_object.cpp, include/scene_object.h,
  src/unk_45de90.cpp, include/unk_45de90.h, include/unk_459890.h, include/unk_46bb90.h. ~45 single-file compiles, 2 full runs.

## Iteration 215 (W4/W6/W7 car views) (2026-12-15)

Last part of step 7 of analysis/leads/car_unification_206.md, src/unk_45ad10.cpp only (no header touched). Baseline recorded first:
UpdateWheelContact 1138 / 235, PlaceAt 3614 / 824, every other marked function MATCH (12/12, 2 NM). About 36 single-file compiles.
- W4_CarView: gone for BeginFrame 0x45b2c0, EndFrame 0x45b390 and Update 0x45b900 (all three exact, each first or second compile). They read Car
  members (raceTime = clock, dtSec 0x1f150 = the view's dtClock, dt 0x137c, tracks = noVisual, damageLatch[0..6] + finished, ctrl0/1/2 =
  accel / prevVel / vel, contactTimer / effectsTimer / tracksTimer, checkpoint = stageSlice, distanceDriven = stageDistance, ring*, stageRef.stage).
  Helpers (inline-helper lever, `__forceinline` free functions, no Vec3 temporaries): `W4_Zero(ScenePoint&)` (z, y, x), `W4_CopyBits(Vec3&, const
  ScenePoint&)` (int copies), `W4_Set`, `W4_Scale(Vec3&, float)`, and `W4_SubBits(Car*)` for `ctrl2 = body->vel - ctrl2` through the out-of-line
  0x414330 into a ctor-free W4_Vec3 (the helper takes the Car: with `CarBody*` or `ScenePoint&` parameters the body pointer loads one instruction
  early; the casts ScenePoint/Vec3 -> W4_Vec3 are the documented bridge between the vector types, not steering). W4_Body is the real CarBody (old text
  in `#if 0`). Left as a (now 2-member) view: `W4_CarView { int unk1bca8 }` at Car+0x1bca8 (padding BYTE unk1bca8[4] in unk_45e480.h: a header
  member, the "no tracks this step" flag); the shadow caster at Car+0x1f18 (`PolyObject* shadow` has only a virtual dtor, view W4_Shadow has pos at
  +0x14) and `W4_StageLength` (Stage has no member at 0xa00); EndFrame's `W4_Vec3 t` copy of shadowPos (a plain RawVec3 copy loads x first; the
  original's W4_Vec3 copy loads y first) stays a ctor-free local.
- W6_Car: half. UpdateWheelContact stays 1138 bytes / 235 differing (1144 original); W6_Car and W6_Wheel are gone (old text in `#if 0`), the function
  reads Car members for everything that is not part of the induction pointers (tireWidth 0x10f8, tireRadius 0x10fc, tireMass, invTireMass, dt, invDt,
  body->rot / pos, vec1464, stageRef.stage, tyreSurface, hitNormal / hitDepth / hitPoint, wheelSurface). Why not more: (1) full conversion to
  `Wheel* w` / `CarSpring* sp` (vec124.y, spring members, index or pointer stepped): 1132-1138 bytes / 561-571 differing, the base registers of the
  loop move (original: ebx = &spring[i].vel, esi = &wheel[i].vec124.z); the float* walk (`r[-2]`, `wp[-1]`) is what fixes them, so it stays (untyped
  offsets; the typed spelling is the same function with worse bytes). (2) `w->normal = hitNormal[i]` as a Vec3 copy: 1135 / 277; the ScenePoint copy
  (cast of the Vec3 member) gives 1138 / 235. (3) Needs headers: CarBody::d230 is DWORD (float depth: W6_Body::Depth() kept), the query at 0x1464 is
  CarTrace (the 0x418b90 / 0x419be0 query class is W6_Query), Stage tables 0x24c / 0x38c / 0x47c, Wheel::params (Vec3) written as two ints
  (W6_Pair), Wheel::surface is WheelTyreSurface* but tyreSurface is RawMatrix[].
- W7_Car: partly (PlaceAt 3614 bytes, differing 824 -> 773, better). The 60-line preamble of clears uses Car members (maxStrength, stuckState,
  stuckTime, contactCount, unk1420.., ring, spray..exhaust Clear, mix0/1, unk20a0/4, unk1f15c, queue, ring16, ctrl0 / ctrl7..11 / vec20ac / vec20b8 through
  `W7_Zero(Vec3&)` (`__forceinline`, `v.x = v.y = v.z = 0`: the lever that made the Vec3 member groups schedule like float[3]), skipInput..steerAnalog,
  drivetrain, followers, steerHist / steerIndex / steerCount, wheel Reset); the middle uses spring[], skid[], frontStatic / rearStatic[setup[2]],
  tireWidth / tireRadius, hitPoint / hitDepth, lastLoad, wheelSurface, tyreSurface (`(BYTE*)&tyreSurface[s]` replaced the `(RawMatrix*)this + s +
  0x5a` arithmetic, same bytes), dt / invDt = 0.01 / 100. The view shrank to wheel (W7_Wheel: pos / local / normal as ScenePoint, the iteration-145
  lever), body (W7_Body: rotation rows / margin 0xc4 / d230 as floats), query (CarTrace), stage tables and hitNormal (ScenePoint); the full old view is
  in `#if 0`. Left, with reason: those five, plus `((TrailQueue*)&queue)->Clear()` (Car::queue is CarEventQueue, which has no Clear; 0x40b560 is
  TrailQueue::Clear: the known CarEventQueue = TrailQueue type question of iteration 211(b)).
- Header leads from this round: `int unk1bca8` at 0x1bca8; `CarBody::d230` float depth and `margin` at 0xc4; `Car::shadow` typed with pos; `CarTrace`
  (0x1430 / 0x1464) as the SweepQuery / TriCollector class with Cast / ContactList / Erase; `Wheel::position` / `vec124` as ScenePoint (lever) and
  Wheel::radius at 0x260 (the contact depth the view called compress / distance); CarEventQueue::Clear.
- Merge review (iteration 215): both accepted. CarLight : SceneNode landed (Render's fix: the light position read as
  world.translation(), the class's own accessor, as ModelObject::Draw does; a finding about read spelling steering a
  later load order, not a count tie). unk_45ad10: W4_SubBits casts to W4_Vec3, the file's existing ctor-free Vec3
  stand-in (iteration-145 lever), not a new type. PlaceAt 824 -> 773 differing. Header leads gathered from both
  sections for the next header round: unk1bca8 int at 0x1bca8, CarBody d230 float depth and margin 0xc4, typed
  Car::shadow, CarTrace as the sweep query, Wheel vec124/position as ScenePoint, CarEventQueue::Clear (= TrailQueue
  question), CarBody vs SceneNode for AttachTo (RebuildLights, RestoreSnapshot, AttachLights).

## Iteration 216 (Car/CarBody header types) (2026-12-16)

Baseline per-file status recorded first (nine files: unk_45ad10 12/12 with 2 NM, unk_45e480 22/22 with 2 NM, unk_41b9e0, unk_459890, unk_46bb90,
winmain, unk_411170, unk_44d260, unk_474c50); UpdateWheelContact 1138 / 235, PlaceAt 3614 / 773 before. About 60 single-file compiles, 2 full runs.
- (1) Landed: `int noTracks` at Car+0x1bca8 (include/unk_45e480.h; the BYTE padding stays in an `#if 0` line). BeginFrame / Update / EndFrame read it;
  W4_CarView is gone (its old text in `#if 0`, the three `W4_CarView* v` locals removed). All three exact as before.
- (2) Half: `CarBody::d230` is `float depth` (the ctor writes `depth = 0`; ctor / dtor / Integrate etc. exact). UpdateWheelContact reads it as
  `W6_Depth(body)` (a file-local `__forceinline` free accessor, lever q of iteration 146: the plain `body->depth` read is 1136 bytes / 684 differing)
  and PlaceAt's base height as `W6_Depth(this->body)` (same bytes, W7_Body::f230 gone); W6_Body (only `depth`) is gone, ApplySuspensionForces
  takes the WheelBody view directly. A `float Depth() const` member on CarBody moved LoadConfig 0x411600 and SnowFall 0x474c50 (+1 member
  symbol alone moved LoadConfig; probes of 1..6 typedefs after CarBody: LoadConfig exact at 3 and 5, SnowFall not), so the accessor is the free
  helper and the header only swaps DWORD for float (symbol delta 0). Not landed: `float margin` at 0xc4. Read through CarBody
  (`this->body->margin`) PlaceAt becomes 3617 bytes / 2287 differing (an extra reload of the body pointer), so W7_Body keeps `margin`; with it
  typed on CarBody LoadConfig flips. The 0xc4 float is boundsA's radius (SceneBounds `d`; ShadowCaster's partial view calls it radius).
- (3) Not landed: Car::shadow typed. The real class is `ShadowCaster : ShadowObject : SceneNode` (include/unk_4ba440.h, ctor 0x4ba5a0, 0x178
  bytes, pos = SceneNode::position at 0x14, f174 = the stage wetness StageShadow reads), but include/unk_46fdf0.h defines a different, partial
  `class ShadowCaster` (the generic casting object ParallelShadow::SetCaster takes) and unk_481390.h includes it, so unk_45e480.h cannot include
  unk_4ba440.h; the car constructor's local `ShadowObject : PolyObject` (src/unk_45e480.cpp, ctor 0x4ba5a0) is a third stand-in. Needs the
  unk_46fdf0.h class renamed or replaced by SceneNode (its meshList at 0x124 is ShadowObject::kind there), then ctor / EndFrame / AttachStage /
  unk_469630 views move to the real members. Left for a round that owns unk_46fdf0.
- (4) Landed in part: CarTrace (Car::vec1430 / vec1464) has the sweep box and sphere as members (minX..maxZ at 0x14, `SceneSphere* sphere` at
  0x2c) and its vector is `IntVector` (include/unk_481390.h; same std::vector<int>, with the out-of-line `Erase` 0x484380 the original calls;
  src/unk_45e480.cpp's `vec1430.v.erase(...)` stays exact). PlaceAt uses `CarTrace* q = &vec1430`, `q->v.Erase(q->v.begin(), q->v.end())`,
  `q->limit = 0x11`, `vec1430.sphere = &sphere` (written through the car: the original addresses it from the car, q->sphere is 3 bytes off), the
  box stores, and `Collect(CarTrace*, ...)`; W7_Query and the query member of W7_Car are gone (old text in `#if 0`). PlaceAt 773 -> 749 differing
  (3614 bytes). The sweep calls (0x418b90 / 0x419be0) still go through the file-local W6_Query method holder (`((W6_Query*)q)->Trace / Surface`):
  they are defined on SweepQuery (include/unk_418b90.h, unk_418760.cpp) and TriCollector (unk_418570.h), two classes for the one 0x34-byte object
  (hits vector, head, mn / mx, limit); CarTrace = TriCollector with Cast moved onto it needs unk_418760.cpp (NM 0x418b90) and vector<Tri*> instead
  of vector<int>: a round of its own.
- (5) Half: `Wheel::vec124` is ScenePoint (Wheel ctor / dtor / UpdateForces and Car ctor unchanged; the float* walk `&wheel[0].vec124.z` reads on).
  `Wheel::position` as ScenePoint breaks Wheel::Wheel (2 bytes: the extra dtor-bearing member moves the EH state numbers; the base is a
  SceneNode whose position the real class would inherit), reverted; `Wheel::normal` stays Vec3 (CrossProduct takes Vec3). So W7_Wheel keeps pos /
  normal as ScenePoint and the `local` there stays with them (one view; mixing Wheel and the view in one function is not a simplification).
- (6) Not done (budget): CarEventQueue = TrailQueue needs TrailQueue's colour / quad members retyped with the empty-ctor element types inside
  src/unk_40b0c0.cpp (exact) and the reactor header; iteration 211 found the plain swap breaks ctor 13646 / 9754 and dtor state 0x4d -> 0x4c.
  `((TrailQueue*)&queue)->Clear()` stays.
- (7) Answer: CarBody is a SceneNode by evidence, through ModelObject. ModelBase's "base initialiser 0x4a6890" and "destructor body 0x4a6cb0"
  are ModelObject::ModelObject() / ~ModelObject() (include/model_triangle_cache.h; TireObject and BmfObject name the same addresses), and
  ModelObject : SceneNode (ctor 0x4b2830). CarBody's members 0x14 / 0x20 / 0x60 / 0xa0..0xc4 are SceneNode::position / local / world /
  boundsA, 0x124 is ModelObject's mesh list (meshHead) and 0x128 its triangle cache (d128), 0x12c = CarBody's mass (ModelObject is 0x12c bytes).
  Type not changed: `class CarBody : public ModelObject` would drop pos, rot, world, box, boxB, boxC, the unkc4 gap, meshHead, d128 and ModelBase
  and rewrite every exact CarBody function (the plain PlainMat4 / IV members exist to avoid the EH states SceneNode's ScenePoint / SceneTransform
  carry; the base constructor already runs them). Then AttachTo(SceneNode*) callers (RebuildLights, RestoreSnapshot, AttachLights) take
  `Car::body` without casts. Next round: ModelObject base for CarBody with the ctor / dtor EH check and the reactor residue plan.
- Reactors: FUN_004a2440, LoadSlot exact throughout; LoadConfig and SnowFall flipped with the first form of item 2 (Depth() member + margin) and are exact
  with the final form: no residue declarations, nothing tagged.

## Iteration 216 (position-read lever on NONMATCHING) (2026-12-15)

Tested the iteration-215 finding (reading a node's translation through `SceneTransform::translation()` fixed CarLight::Render's operand-load
order) on the NONMATCHING functions of the 19 listed files. Triage first (triage table + insdiff + source): almost none read a scene node's
translation row with a load-order diff. Excluded with reason: ParallelShadow::Prepare 0x470940 and RasteriseObject 0x4721b0 (the rows are
ViewMat globals, not SceneTransform; their remaining hunks are fld/fmul tie-breaks and spill order), ShadowUpdater::Update 0x4b9d30 (ShadowBody
matB/pos are raw float arrays, needs a header), Sky::Update 0x475eb0 (Camera::eyePosition is a Vec3 member, no matrix row), CarRain::CarRain
0x46d830 (structural, 25-byte size gap; the m[12..14] are zero stores), CityLight::Render 0x46f360 (EffectBase.position is a Point3 at 0x90 in
the header; hunks are inv scaling and stores), the menu/screen functions (GetPosition() is the mouse, not a node).
Tried (3 single-file compiles):
- TraceNodeSweep 0x4bb3a0 (TraceNode : SceneNode, its translation dot products "load w[14] first" per the old note): `n->world.translation()`
  for w[12..14], with and without a ScenePoint& local: 1645 -> 1672 bytes, 917 -> 1373 differing. Worse, reverted.
- RainEffect::Update 0x473470: local `RainMatrix world` -> SceneTransform, 12 reads via translation(): bytes and differing unchanged (3274 / 2835),
  insdiff --norm 431 -> 436 lines. Reverted.
Result: the lever does not generalise. It worked in CarLight::Render because the whole function is a SceneNode member whose other reads were
also of the node's row; the remaining NONMATCHING functions' diffs are register allocation, spill order and fld/fmul tie-breaks that do not
depend on the spelling of the translation read. Only the two dated lines above were added to sources; no function changed status.
- Merge review (iteration 216): both accepted. The translation() lever does not generalize (no candidates; two tries
  worse). W6_Depth is a plain inline read of the real CarBody::depth used in the two NONMATCHING functions to hold
  their numbers (plain body->depth: UpdateWheelContact 235 -> 684 differing); when either function nears exact, try the
  plain member read first. Next header rounds: CarBody : ModelObject (evidence in this section; removes the AttachTo
  casts), the two ShadowCaster classes (unk_4ba440.h vs unk_46fdf0.h), SweepQuery/TriCollector as one class.

## Iteration 217 (CarBody : ModelObject) (2026-12-15)

Baseline per-file status recorded first (full non-quiet run: MATCH 2024 / NONMATCHING 61; UpdateWheelContact 1138 / 235, PlaceAt 3614 / 749).
- Landed: `class CarBody : public ModelObject` (include/unk_41b9e0.h). ModelObject moved to the new include/model_object.h (included by
  unk_41b9e0.h where ModelBase stood, and by include/model_triangle_cache.h, whose old text is in `#if 0`); ModelBase is retired (`#if 0`).
  CarBody's own pos / rot / world / box / boxB / boxC / unkc4 / meshHead / d128 are gone (`#if 0`): users read SceneNode::position / local /
  world / boundsA.a / .b / .c and ModelObject::meshes; CopyMeshTransform is ModelObject::UpdateBoundsFromMesh (0x4a6dc0), Meshes() is `meshes`.
- Finding (EH map, tools/ehmap.py 0x41bab0): the ctor's unwind states are 0 = ModelObject, 1..16 = 0x134 .. 0x224, 17 = 0x244, 18/19 =
  0x250 / 0x25c, 20/21 = 0x26c / 0x278 (new 0x284). The old layout matched the ctor's state numbers only by count: its own ScenePoint pos
  and Mat4 rot stood in for the two members at 0x26c / 0x278 (match.py does not compare unwind tables). With the real base the ctor first
  came out 2 states low (ebx 0x13 vs 0x15); fixed by the evidenced layout: `DWORD d240` (0x240, cleared by Reset and PlaceAt), `DV3 d244`
  (was `d240` / `d24c`) and `ScenePoint g26c, g278`. Ctor 663 bytes exact, dtor / Reset / UpdateInertia / Integrate / Damp exact.
- Mat4 is SceneTransform: CarBody::rot is SceneNode::local, and Mat4::Mul 0x4b5490 sits in the matrix TU (src/unk_4b5360.cpp) next to
  SceneTransform::Multiply 0x4b55e0. Mul is declared on SceneTransform (scene_object.h), Mat4Src::Init 0x4b5140 and PtRot::Rot 0x4b5850 take
  `const SceneTransform*`, CarBody::inertia and UpdateInertia's `t` are SceneTransform; Mat4 is in `#if 0`. All exact.
- AttachTo: RebuildLights 0x45a980, SaveSnapshot 0x46bc90 / RestoreSnapshot 0x46be50 and AttachLights 0x4646c0 read the Car's LightRec
  lights (lightFrontLeft/Right, lightRear, lightBrake, lightReverse: CarLight*, broken, mesh = MeshNode::Find(&light->position.x), target,
  off / on) and glow[] (ModelObject*), and call SceneNode::AttachTo(body) / Detach() directly. AttachLights, Save/RestoreSnapshot exact at
  once. RebuildLights with plain `body` keeps the pointer in ebx across the calls (410 / 421 bytes); the original re-reads it for each call
  (the old view's `bodyV` volatile union member): kept exact with `CarBody* volatile& attachBody = body;`, tagged `// fakematch:`.
  Retired views (`#if 0`): DmgMesh / DmgMeshList / DmgBody / DmgSprite / DmgLight and CarDamageView's body / hoodCrash / trunkCrash /
  lights / glow (include/unk_459890.h); SnapEffect / SnapLight and CarSnapView's light / light2 / glow (include/unk_46bb90.h);
  CarLightPart / CarLightRec / CarLightsView / MeshOwner / BodyMeshList / LightBody (src/unk_45e480.cpp).
- Reactors: FUN_004a2440, LoadConfig 0x411600, SaveGame::LoadSlot 0x44d6a0 and SnowFall 0x474c50 exact after every stage (header layout, Mat4 =
  SceneTransform, the three AttachTo conversions and the view retirements). Retiring the now unused PlainMat4 (-9 symbols in every TU) flipped
  LoadConfig (6 bytes, the iteration-199 tie): PlainMat4 stays, tagged `// fakematch:` in include/unk_41b9e0.h. No residue declarations added.
- unk_45ad10.cpp: UpdateWheelContact 1138 / 235 and PlaceAt 3614 / 749 unchanged (the W6/W7 body views are untouched; its CarBody reads now use
  position / local, `d240 = 0`). Every other CarBody user TU per-function identical (two old lines whose code changed kept in `#if 0`).
- Left: PlaceAt's W7_Body margin is boundsA.d (0xc4) now reachable through the body (iteration 216: the direct read costs an extra body reload);
  the other CarBody stand-ins (CarBodyV, StBody, BodyObject, MirrorCar views, PhysBody/U40A850Body) are separate rounds.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (one rename: SceneTransform::Mul 0x4b5490); reloccheck 0 definite (105); relocset 7;
  every `//` line of the main repo's versions of the changed files present verbatim. ~45 single-file compiles, 3 full runs.
- Merge review (iteration 217): accepted. CarBody : ModelObject, ModelBase retired, Mat4 = SceneTransform; the ctor's
  EH map gave CarBody's real tail (d240/d244/g26c/g278) — the old layout matched the state count only (match.py does
  not compare unwind tables; worth a tool check). Steering kept, both tagged: RebuildLights' volatile body reference
  (the original re-reads body per call) and the unused PlainMat4 kept for LoadConfig's residue — lead: replace it with
  a real evidence-backed residue. Next: other CarBody stand-ins (CarBodyV, StBody, BodyObject, MirrorCar, PhysBody/
  U40A850Body), ShadowCaster classes, SweepQuery/TriCollector.

## Iteration 218 (CarBody stand-ins) (2026-12-15)

Baseline per-function status recorded first (full non-quiet run: MATCH 2024 / NONMATCHING 61; FUN_0041d7d0 6018 / 3697, FUN_0041fc60 1840 / 1538); results identical after.
- Retired (old text in `#if 0`), each by offset evidence against CarBody : ModelObject : SceneNode:
  - PhysBody (include/unk_41c390.h): UpdateDerived 0x41c390, FUN_0041c540, SetCollision / 2 / 3 0x41c920 / 0x41c990 / 0x41ca00 are CarBody members now (pos = position, m =
    local.m, a/b/c = up, v224 = centre, v19c/v1a8/v1cc/v1d8 = linMom/angMom/vel/angVel, basis = inertia.m, t130 = invMass). All exact, the bodies in plain ScenePoint terms.
    `id230` is depth (0x230 float): the collision part's dword at 0xa4 is SceneNode::boundsA.a.y, so SetCollision* store `part->boundsA.a.y`. CollisionPart is retired with it.
  - Quat: Mat4Src (0x14c, int v[4], Init 0x4b5140) and PhysBody's Quat (ToMatrix 0x4b5240) are the body's orientation quaternion: one `Quat` (x/y/z/w, empty dtor) in unk_41b9e0.h;
    Quat::Init is the old Mat4Src::Init.
  - BodyAttach / CollisionModel at 0x234: the member is `ColHolder* attach` (ctors 0x41b7f0 / 0x41b8c0, dtor 0x41b990 = ~ColPtr, include/unk_419f00.h); BodyAttach itself stays
    for BodyAttachRef (its Update 0x41b530 belongs to ColModel, unk_419f00.h). ColOwner (pad[0x124] + meshes) is ModelObject: ColHolder takes `ModelObject*`
    (SYMBOL lines of unk_41b7f0.cpp have dated successors). CollisionModel (unk_41c390.h) retired.
  - StBody (unk_40c9b0.h) and BodyObject / BodyView (unk_45e480.cpp): `new CarBody(...)`, ctor now `(const ModelObject* proto, float mass, const RawVec3* scale, const RawVec3* up)`
    (was `const CarBody*` / `const DWORD*`; proto's first mesh is inserted, so it is the model part). Callers cast the part (void* / ModelFilePart*) to ModelObject and the sign
    extent (float[3] / boundsA.c) to RawVec3 (plain float triples).
  - U40A850Body (unk_40a850.h): FUN_0041d7d0 / FUN_0041fc60 are CarBody members (the prop's body is built by the same ctor 0x41bab0); box = attach (lo / hi at 0x04 / 0x10:
    one `(U40A850Box*)` / `(float*)` cast of the ColHolder remains, whose f[] is untyped ints), contacts = elems (one `(ImpContact*)` cast: BodyElem is opaque, ImpContact / CHit /
    RespContact are its views), contactCount = d23c, maxImpact = d240 (float), hitPos / hitImpulse / hitNormal = d244 / g250 / g25c (ScenePoint, were DV3 / ScenePoint).
    CarBody gained FUN_0041ca70 / FUN_0041ef60 declarations (defined as ColBody::Collide / RespBody::Respond, still separate views). The prop code (unk_40a640.cpp) uses
    local.m / position / vel / angVel / force and Integrate / Damp.
  - CarBodyV (unk_481390.h) and CarBodyVelocity (unk_49b8e0.cpp): users read car->body->position / vel directly; the AI code's Vec3 operations go through one `AsVec3(ScenePoint&)`
    in unk_49b8e0.cpp (Vec3 and ScenePoint are one class in the original: operators 0x419f00 / 0x414330 / 0x40b0c0 are shared; unifying them is a separate round).
  - MirrorBody (unk_464ab0.h, the MirrorCar body view): axes = local.m rows 0 / 1 / 2, m0 / m1 / m2 = world.m rows (0x60 / 0x70 / 0x80), unka4 = world.m[17], eyeBlendY / frontZ =
    boundsA.b.y / .z, centre = boundsA.c; negated rows go through AsVec3 (unk_464ab0.cpp). MirrorCar itself stays (CanSee 0x464ea0 has no Car declaration).
- Not retired: other views of the same body remain (ColBody / RespBody in unk_41ca70.h / unk_41ef60.h, StateBody, W7_Body / W5_Body / W4 views in unk_45ad10.cpp, SnapObject, TrackBody,
  EnvBody, LightsBody ...): outside the list of this round; each maps by offset the same way.
- Reactors (FUN_004a2440, LoadConfig 0x411600, LoadSlot 0x44d6a0, SnowFall 0x474c50) exact after every stage. Retiring PlainMat4 (unused) again flips LoadConfig (3 bytes) and SnowFall
  (4 bytes), so it stays, tagged `// fakematch:` (iteration 217 text); no residue declarations added.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every `//` line of the main repo's versions of the changed files present verbatim (python check).

## Iteration 218 (tools/ehcheck.py)

- match.py compares code bytes only; the C++ EH tables (FuncInfo: unwind map, try blocks, catch handlers) and the `__unwindfunclet$`
  cleanup code (in `.text$x`) are outside it. `tools/ehcheck.py [--quiet] [FILE | 0xADDR ...]` compares them for every MATCH function:
  original FuncInfo (found like ehmap.py, bounded by the function size) against the object's (`push offset __ehhandler$` reloc ->
  `mov eax, __ehfuncinfo$` reloc -> unwind map / try-block map / handler array, all through section relocations). Compared: maxState and
  try-block count, parent state per state, cleanup present/absent, each cleanup funclet instruction by instruction up to its first
  ret/jmp (opcode + operand bytes = the `this` offset / `[ebp-X]` slot, call/jmp targets resolved as in reloccheck: function markers,
  address-embedding names, else learned symbol -> address majority = [consistency] suspect), try ranges, and per catch adjectives /
  type name / object displacement / handler offset. Whole-tree runs write analysis/eh-findings.txt. Exit 1 on a definite finding.
- Whole build (MATCH 2024, 0 DIFF): 502 MATCH functions with an EH frame, 477 identical, 25 functions with definite findings (61 funclet
  mismatches, 2 maxState mismatches, 2 truncated lists), 1 suspect ([consistency] SceneEntry::~SceneEntry MeshVec dtor).
  Tool artefacts removed while writing it: `push -1; push` matched in the next function's bytes for tiny functions (search is bounded by
  the function size now).
- Verified by hand (ehmap.py vs `objdump -dr` of the .obj's .text$x): Sprite ctors 0x4a8580 / 0x4a85e0 and ~Sprite 0x4a86d0 (original
  destroys members at 0x40,0x50,0x60,0x70,0x84,0x88,0xa4; built has a base `~SpriteBase` at 0 and no 0x84 member: same state count, wrong
  layout); BoundsNode::~BoundsNode 0x418300 (original state 1 destroys the object at this+0xc, built an empty-base temp `lea ecx,[ebp-4]`
  ~NodeTag0); Config::Validate 0x4079c0 (maxState 12 vs 11: the original's list has one more MenuLabel/logic_error cleanup state).
- Reading hints: the original's empty destructors all jump to 0x402c90 (DebugLogStub, the folded `ret`); `target differs` with a `??1CStr`
  stand-in in unk_409690.cpp is a local class sharing a name with the real CStr (orig 0x430720, marker 0x4bc8b0). Other flagged functions:
  Stage / StageSceneOut dtors, SampleHolder, U40A7B0Owner / U40B480 dtors, ColHolder / ColPtr, WrappedGlyphFont, DrawContext (+0x178 vs
  +0x180 member), BinkVideo ctor, TriCollector::Closest, Car::Draw459270 / EmitEffects, SnowFall::Update, MenuScreen8DC / 2A8 Frame,
  Game::CreateTextRenderers (maxState 11 vs 5).
- Merge review (iteration 218): both accepted. tools/ehcheck.py compares C++ EH data (unwind map, funclets, try
  blocks) of MATCH functions with the original; analysis/eh-findings.txt (re-run on the merged tree) lists the
  definite mismatches — a new rung-0-style queue (wrong member layout/destruction order in "exact" functions), to be
  worked like reloccheck findings. CarBody stand-ins: six retired; the remaining Vec3 <-> ScenePoint casts (one
  helper per file) reflect that Vec3 and ScenePoint are one class in the original — lead: unify them.

## Iteration 219 (EH findings A) (2026-12-15)

- Sprite (include/unk_481390.h; ctors 0x4a8580 / 0x4a85e0, ~Sprite 0x4a86d0): the original's sixth unwind state is a member at 0x84 (`SpriteFlag`, int with an empty dtor,
  EH layout only), not a `SpriteBase` base at 0. `class Sprite : public SpriteBase` is gone (old text kept in a dated line; SpriteBase stays declared, unused). `unk84 = -1` in
  InitDefaults is spelled `unk84.v = -1` (an operator= member moved the store before the 0x10 stores).
- WrappedGlyphFont (0x4a9520 / 0x4a95d0): no GlyphFont base in the original (its state 0 destroys the atlas Sprite at 0x48 directly; an explicit or __forceinline inline
  ~GlyphFont still calls out of line). GlyphFont is merged into WrappedGlyphFont (only ever instantiated as such); GetWidth / GetWidthW / Measure / Load are its members now.
- DrawContext (0x4b7a40): destroyed members are at 0x174 (`DrawWord`), 0x178 (`DrawParams`: three floats + mode dword, the fog arguments of Slot90) and 0x188; DrawScalar retired
  (`#if 0`).
- SceneEntry::~SceneEntry (0x4b89f0): ehcheck shows no finding for src/unk_4b83a0.cpp on this tree (the [consistency] suspect was not reproduced per file).

## Iteration 219 (EH findings B)

- 2026-12-15, rung 0b (tools/ehcheck.py findings): fixed by the original's unwind data (all exact before and after):
  U40A7B0Owner dtor 0x40a7b0 (states 0/1 destroy this+0 / this+0xc: pos / mat are ScenePoint / SceneTransform, the target's too),
  U40B480 dtor 0x40b480 (empty-dtor members at +0x14 / +0x20: ScenePoint), SampleHolder dtor 0x40c700 (SampleDt is 8 bytes: members at
  +4..+0x24, StSample is 0x2c), BoundsNode dtor 0x418300 (no NodeTag base / local: min / max are ScenePoint at +0 / +0xc; ScenePoint got an
  `operator[](int)` for the axis-indexed reads), ColHolder ctors 0x41b7f0 / 0x41b8c0 and dtor 0x41b990 (one class: p at +0, a ColBox member at +4
  whose inline ctor clears the flag; ColPtr as a base is gone, the dtor is ColHolder's).
- Left (dated notes at the functions): Config::Validate 0x4079c0 (original has state 11, parent 0, no cleanup, no state store seen
  in the body), TriCollector::Closest 0x4193a0 (original's state 4 object is at ebp-0xc, the built `unused` at -0x28; moving res / unused, an
  empty-class stand-in at -0x20: still not -0xc), ColModel ctor 0x41a890 (original's state 8 destroys the object at -0x30 (the V3D e2 slot) while the
  code's e1 is at -0x3c; making e2 the ScenePoint moves the state store before the first Sub and loses the match), BinkVideo ctor 0x4097a0 (ehcheck
  reports no finding; the stand-in CStr's funclet target is the string destructor 0x430720, the real CStr 0x4bc8b0 is a char* wrapper, so the real one does
  not agree with the evidence).
- Reactor: the header changes (unk_40a7b0.h now includes scene_object.h) flipped LoadConfig 0x411600 (6 bytes). Probing typedefs on top showed the exact residue at +6 symbols; landed with real typed members instead of pads: U40A7B0Target `int unk04, unk08, unk0c; short unk10, unk12` (was `char pad[0x10]`), U40A7B0Owner `short unk4c, unk4e` (was `char pad1[4]`), ScenePoint::operator[] (non-const, used by BoundsNode min/max); tagged `fakematch:` in include/unk_40a7b0.h (the members are real, only the split into words is steered). SaveGame::LoadSlot and SnowFall unchanged.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7; ehcheck 502 with EH, 484 identical, 18 functions with definite findings (was 25).

## Iteration 219 (EH findings C) (2026-12-15)

Rung 0b, the seven files of this batch (tools/ehcheck.py per file: 0 definite findings afterwards, code bytes unchanged, per-function match results identical).
- MenuScreen8DC::Frame 0x424960 / MenuScreen2A8::Frame 0x42a330: the two loop locals swap (`LoopCol0 col` declared before `LoopSclQ sc`: the original's states 16 / 17 sit at the 4-byte then the 8-byte slot).
- Car::EmitEffects 0x469a20: `Vec3 vel2` is declared before `vel` (states 1 / 2 = vel2 / vel) and `vel` is copy-constructed from body->vel (the state store comes after the three component copies, as in the original); `origin` before `dir` in the spray block.
- SnowFall::Update 0x4751b0: `Vec3 qa, qb, qc, qd` (was qa, qc, qb, qd). SnowFall 0x474c50 (same TU) stays exact.
- Car::Draw459270 0x459270: the original's unwind map has no pad / tmp: states 2 / 3 are the face's `fwd` / `up` (Vec3, EnvVec was a trivial stand-in) constructed after Slot24, then m (4) and b (5). pad / tmp (the iteration 207 fakematch, the "unread tmp") are gone (kept in `#if 0`); the CrossProduct call takes `up, fwd` directly (no EnvVec casts).
- Stage::~Stage 0x40ebc0 / StageSceneOut dtor 0x40eb80: the unwind map names ten empty-destructor members at 0x08, 0x0c, 0x18, 0x24, 0x30, 0x3c, 0x48, 0x50, 0x58, 0x68 of the scene object (Stage + 0x1a0; the loaders' StSceneState view agrees: placement at 0x30, the light colours at 0x3c, flareRect at 0x58, flarePath string at 0x7c) plus the std::string at 0x7c. The old StageScene put one-byte SceneDt members at 0x1e..0x27 (only the count was right) and carried the methods 0x410380 / 0x410720 / 0x410f70 / 0x411080 / 0x4110c0, whose `this` is the whole Stage (vecA / vecB = Stage 0x28 / 0x38, which also overlapped the 0x24 / 0x30 members). Split: StageScene (include/unk_40c830.h) is the real member (SceneDt4 / 12 / 8 / 16 / 20 sized by the gaps, SceneObj7c, pad to 0x1a0) and the methods moved to StageView, a view of the Stage (lead: give sceneObjs / blockObjs ModelObject elements and make them Stage methods). The old class is kept in `#if 0`.
- Game::CreateTextRenderers 0x430cf0 (maxState 11 vs 5): left. The original's table has states 5..10 with no cleanup and no state store in the code; only phantom declarations would reproduce six dead states. Dated note at the function.
- Reactors FUN_004a2440, LoadConfig 0x411600, LoadSlot 0x44d6a0, SnowFall 0x474c50: see the full-run line below.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; ehcheck 484 identical / 18 definite functions (25 before; none left in this batch except CreateTextRenderers' maxState); reactors exact; Stage::Stage 4907, FillCells 1693, Build 12, LoadEffect 1245, SceneSetup 213 unchanged; every `//` line of the main repo's versions of the changed files present verbatim. ~34 single-file compiles, 1 full run.
- Merge review (iteration 219): all three accepted; EH-definite functions 25 -> 5 (7 findings; list in the regenerated
  analysis/eh-findings.txt). Draw459270's unread `Vec3 tmp` fakematch is gone (the EH map gave its real locals). The
  unk_40a7b0.h residue (int/short words in place of pads, tagged) is still needed in the merged tree: with the pads
  back LoadConfig 0x411600 fails (probe at merge) — the widths are not evidenced; replace with a real residue when one
  is found. Leads: StageView (the five Stage-`this` methods moved off StageScene) should become real Stage methods with
  typed sceneObjs/blockObjs; Config::Validate state 11, TriCollector::Closest, ColModel ctor, Game::CreateTextRenderers.

## Iteration 220 (EH structure of NONMATCHING functions) (2026-12-15)

- tools/ehcheck.py `--nonmatching` checks the NONMATCHING functions (bodies differ, so only the EH structure: maxState, try-block count, parent tree, per-state cleanup presence, funclet code / call target with the frame displacement masked, disp8 / disp32 forms equal). Frame offsets and the relative slot order of the destroyed objects are `[frame]` / `[order]` hints only; nothing here is a build failure (exit 0). Result in analysis/eh-nonmatching.txt: 51 NONMATCHING functions with EH; before the changes below 24 same structure / 5 differ (ColBody::Collide, ModelFile::ReadBatch, ColModel ctor 0x419f30, ConvertImageFormat 0x4ab010, RainEffect::Update only by the hint cap) / 22 hints only; after: 24 same / 3 differ (ReadBatch, and the two CStr stand-in cases) / 24 hints only.
- ColBody::Collide 0x41ca70 (kept): the original has a Vec3-sized local (state 8, empty dtor) between pt and the six `bp[k] * axis` temporaries (states 9..14 are children of it); we had 18 states, the original 19. `Vec3 pp = pos;` after pt, the six plane points add `pp`: EH structure equal, size 3381 -> 3421 of 3423, differing bytes 2482 -> 2407. (The 2026-12-09 `Vec3 dead;` removal was right to drop a phantom, but the state is real: a copy of pos is the natural reader.)
- TraceNodeSweep 0x4bb3a0 (kept): state 0 of the original is the 0x38-byte SegmentInfo `loc` (lowest frame slot, -0xec), not a one-byte guard. The `TraceGuard g` stand-in is retired for `TraceSeg loc` (SegmentInfo with empty ctor / dtor, local to the file; the header keeps locals plain, lead: the header's SegmentInfo could take the empty ctor / dtor if other locals agree). Slot order now equals the original's; bytes unchanged (1645 / 917 differing).
- ModelFile::ReadBatch 0x4b1af0 (not kept): original has 13 states (same map as the exact ReadBatchSmall), ours 14: TriBuf's dtor is an extra state. Without ~TriBuf the structure equals the original's but the differing bytes go 455 -> 601, so TriBuf stays; lead: another carrier for the store-kills-load behaviour.
- Not worked (hints only): Stage::FUN_00417540 (frame 0x90 vs 0x9c, slots reordered), AIDriver::UpdatePathTarget 0x49c130 (slot order of states 4..7), Car::UpdateWheelContact 0x45c700 (orig slots of states 0..3 overlap, so some of the four locals are 4 / 8 bytes; ours are four Vec3, `unused` has no reader), ColModel ctor 0x419f30 and ConvertImageFormat 0x4ab010 (the local `CStr` stand-in is the std::string dtor 0x430720; ehcheck flags `target differs` because the marker for ??1CStr is the real CStr 0x4bc8b0: benign).
- Is EH data a lever for NONMATCHING work? Yes, for state count / parent tree / which local is destroyed in which order and what kind of object it is (it gave two real findings out of ~5 candidates, 3 of 51 functions still differ); no for register allocation and slot sharing: the `[frame]` hints are noise except as a coarse slot order. Run `--nonmatching` on a function before spending compiles on it.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7; ehcheck 5 definite functions (unchanged, the MATCH list). ~12 single-file compiles, 2 full runs (one to build build/obj in the fresh workspace).

## Iteration 220 (StageView to Stage) (2026-12-15)

- The five methods iteration 219 moved onto the StageView stand-in are Stage members now (include/stage.h; StageView retired, kept in `#if 0` in include/unk_40c830.h). Evidence for `this` = the whole Stage:
  the original's callers are Stage::Stage (ScanEffects at 0x40e6a2, the cell lookup at 0x40dfd2 ...), StageGrid::Build, and CollectVisible 0x411170, which calls the cell lookup and then 0x410f70 with the cell.
- Names (from evidence only): `CellIndex` was a misnomer, 0x411080 returns the cell pointer (cells + (z * cols + x) * 0xb0) and every other module's declaration calls it `Cell`: now `StCell* Stage::Cell(float*)`
  (the `(StCell*)` casts at its three call sites are gone). `CollectHandles(StCell* cell, GrowArray*)`: the SceneStage stand-in was the cell (TimedLists at 0xc), StCell's `BYTE d[0x54]` is a real `TimedLists lists` (0x50) + 4 pad;
  the signs loop reads Stage::signs (SOwner40A7B0 stand-in got `pad[0x50]; int handle` = U40A7B0Owner::m_target). `CellCoords` / `ScanEffects` / `LoadEffect` names kept (behaviour-evident, no better evidence). The cell origin/size fields are Stage::vec164 (x, z) / vec188 (x, z), gridCols/gridRows, cells19c.
- sceneObjs is `StPtrVecOut<SceneNode>` (type tag at +4, lights and model parts), blockObjs `StPtrVecOut<ModelObject>` (mf1.v38 parts; ScanEffects reads `meshes.At(0)` -> MeshNode::chunks). ScanEffects reads the type-1 sceneObjs through ModelObject (tag downcast).
  The Stage::Stage block loop now calls the real members `TintVertices(placement)` (0x4a7b80, was StSceneObj::Place), `SetFlag04(1)` (slot 7, was StVirt::Prepare), `RebuildTriangleCache()` (0x4a6d30, was StSceneObj2::Refresh) and `->id = 1`: Stage::Stage 4907 -> 4904 differing (8647 -> 8646 bytes).
  SceneVec / SceneMesh / SceneMeshes / SceneHolder / SceneHandleOwner / SceneHandleVec / SceneStage are unused stand-ins now (`#if 0`, kept); StStageRaw::Cell / ScanEffects likewise.
- Left: LoadEffect takes the MeshChunk as `int*` words (ScanEffects casts `(int*)chunk`; the material and the animator slot at chunk+0x14 are raw words, MeshMaterial is not laid out to 0xbc), and `(WaterOwner*)this` (WaterOwner is a stand-in for the Stage in include/unk_46fa80.h; needs WaterAnimator to take the Stage). Other modules still declare 0x411080 / 0x410f70 as RaceScene::Cell / Visit (include/unk_411170.h), S10/GridCell Cell, CpStage... (the same function; not touched: headers owned by other agents).
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 (0 definite); relocset 7; ehcheck 5 definite functions; Stage::Stage 4904 (was 4907), FillCells 1693, Build 12, LoadEffect 1245, SceneSetup 213; reactors FUN_004a2440 / LoadConfig / LoadSlot / SnowFall exact (stage.h and unk_40c830.h are only included by src/unk_40c790.cpp, so they cannot move). Every `//` line of the main repo's versions of the four changed files is present verbatim. ~8 single-file compiles, 1 full run.
- Merge review (iteration 220): both accepted. EH structure is a lever for NONMATCHING work on state count, parent
  tree and destruction order (ColBody::Collide 3381 -> 3421 of 3423 bytes, 2482 -> 2407 differing), not for registers;
  `ehcheck.py --nonmatching` (analysis/eh-nonmatching.txt) belongs in a NONMATCHING agent's first look. Stage: five
  Stage methods real. Leads: unk_411170.h and other headers still declare 0x411080/0x410f70 under other class names
  (unk_411170.h reaches LoadConfig — measure); MeshMaterial to 0xbc bytes; (WaterOwner*)this Stage pun in
  unk_46fa80.h; ModelFile::ReadBatch's extra TriBuf state.

## Iteration 221 (per-file Stage views) (2026-12-15)

- Per-file status before (`match.py <file>`): unk_416240 4/4 (LoadSoundFiles NONMATCHING 1838/1822, 807), unk_416df0 3/3, unk_416e70 3/3, unk_403c90 7/7 (ReplayFiles::Load 27), unk_414870 4/4 (NearestCheckpoint 478/8), unk_40c790 42/42 (Stage::Stage 4904, FillCells 1693, Build 12, LoadEffect 1245, SceneSetup 213), unk_411170 11/11, unk_416f30 6/6, unk_4182e0 9/9, winmain / unk_44d260 / unk_474c50 reactors exact. After: identical per function (the table above), reactors unchanged.
- Done: the S10Stage view (include/unk_416240.h) is retired; its object is the Stage. `Stage::SoundForRoll` (0x416240, returns `StSample*` = `&samples2108[i]`), `Stage::FindZone` (0x416980) and `Stage::Save` (0x416e70) are real members (include/stage.h, defined in src/unk_416240.cpp / unk_416e70.cpp which now include stage.h first); S10Cell / S10CellSub / S10Sound / S10Stage are in `#if 0`.
  Evidence for FindZone: the original's `add ecx,0xc` after the 0x411080 call is `&Cell(p)->lists` (the TimedLists at cell + 0xc); its zone vector is `lists->e` (cell + 0x4c; `std::vector<int>`, the zones are cast `(S10Zone*)`) and the guard word at 0x24cc is `signCount`. `Cell(p)->lists.e` straight (no TimedLists* local) is 186 bytes / 161 differing: the local pointer is the original's shape.
  StCell (with StPtrVecIns / StEntryVec) moved from src/unk_40c790.cpp to include/stage.h (old lines kept in `#if 0` there); `StQuery` lost `unk24 / unk28` (kept in `#if 0`): the three words 0x13ec / 0x13f0 / 0x13f4 and the 0x200-byte block at 0x13f8 are real Stage members `replayMode`, `saveHead`, `saveHead2`, `saveBlock[0x80]` (Stage::Stage zeroes replayMode / saveHead as before, stage layout unchanged). `Stage::LoadSaveBlock` / `SetReplayMode` use them instead of `(int*)this` offsets (still exact).
  src/unk_403c90.cpp (RaceMode mirror `H6Race::stage`) cannot include stage.h (unk_481390.h clashes with its local mirrors): a one-method `class Stage { void Save(File*); }` declaration of the real method, tagged.
- unk_40c9b0.h:87 (`StStageRaw::Cell`) was already in `#if 0` (iteration 220). The other StStageRaw methods are views of other classes (StageConfigLoader::LoadConfig, StageGrid::Build / FillCells, SceneSetup::FUN_004137c0, ...), none defined as Stage::; the `(StStageRaw*)this` casts in Stage::Stage stay.
- Not done (reverted, status recorded):
  - unk_414870.cpp `CpStage::Find` / `NearestCheckpoint`: with stage.h, `Cell(&position->x)->lists`, real `checkpointCount` / `arra08` and an inline clamp NearestCheckpoint goes 478/8 -> 480/273 (the CpTable sub-object with Clamp is the lever recorded in its history; `lists->d` is `vector<int>`, so Checkpoint* needs casts, and `arra08` is `StE48*`). Lead: a real checkpoint-table sub-object in Stage (count + items, Clamp) with `Checkpoint*` items, then `lists->d` readers with a typed accessor.
  - unk_40fcc0.h `StageGrid::Cell` (Build / FillCells defined as StageGrid:: in unk_40c790.cpp): Build is the Stage's, but its `nodes` vector (0x134) is `std::vector<SVirtual*>` in Stage because ~Stage deletes them through the virtual destructor, while Build reads `->node` (+4) of them; `objs` (0x68) is `StVecD<int>`. Lead: one real class {vptr, node} (GridNodeRef / GridRef 0x416df0 / StGridEntry look like the same 8-byte object) for gridEntries, then `preloadObjs` as `std::vector<SceneNode*>`; Build 12 bytes and FillCells 1693 must be re-measured then.
  - unk_411170.h `RaceScene::Cell / Visit`: RaceScene is a Stage view with 11 methods (CollectVisible, SyncElements ... CollectInSphere); Stage::CollectNearPoint over `lists->c` (vector<int>, no volatile Item) is exact (93 bytes) but Stage::CollectInSphere is 213 bytes / 10 differing (6 with d.y copied before d.z; `std::vector<int>&` or `std::vector<int>* in` forms 139 and flip LoadConfig 9 bytes), and with CollectNearPoint alone moved LoadConfig flips 9 bytes (stage.h in this TU shifts the symbol count; with both moved it stayed exact). CollectVisible needs ViewManager (undefined class), DrawContext::roots (DrawArray) in place of S6Ctx : GrowArray, and `Refresh()` = TrackOwner::AddPoint 0x4149d0 (another view of the Stage). Whole file reverted.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (see the run recorded below).
- Final: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7; ehcheck 5 definite functions. Reactors FUN_004a2440 / LoadConfig / LoadSlot / SnowFall exact (unk_411170.cpp unchanged). ~35 single-file compiles, 1 full run.

## Iteration 221 (tools/phantoms.py) (2026-12-15)

- New audit `python3 -I tools/phantoms.py [--quiet] [--no-objs] [--no-write]` (writes analysis/phantom-findings.txt, exit 1 on definite findings). A phantom is a member function declared on a class the original does not define it on (a per-file "view" struct naming another class's function). Two evidence sources, method in the tool's docstring:
  (a) text: member declarations/inline definitions directly inside struct/class bodies of include/ and src/ (brace tracking, `#if 0` and comments skipped) whose `//` comment names an address (`0x411080`, `FUN_00411080`, `original: FUN_...`), compared with the FUNCTION/NONMATCHING marker + definition name at that address (match.py's mapping). Other class = definite; same class, other name, or the address only mentioned in free text = suspect.
  (b) objects: reloccheck.survey() consistency-resolved call targets `?Name@Class@@` that no built object defines and whose address is a marker defined under another mangled name = definite (the symbol could never link; `/alternatename` pragma aliases are suspect: they link by design but stay phantoms). Reported at the declaration of Class::Name when found, else at the call site.
- First run (MATCH 2024 / NONMATCHING 61): 874 definite (text 800, objects 74), 63 suspect (text 38, objects 25, the alternatename aliases), 27 undefined call targets unclassifiable (address not a marker). 234 of the definite findings are views of `basic_string` (Tidy/Grow/Eos/Assign on C_String, CStr, PinnedString, ... stand-ins, 0x402700/0x402980/0x402960/0x4024f0), 31 of `vector`, then SceneNode 23, DwordVec 19, RaceScene 17, MenuScreen 17, ScenePoint 16, RaceMode 16. Top files by definite findings: include/unk_481390.h 52, src/unk_452b20.cpp 42, src/unk_441370.cpp 34, include/unk_40c9b0.h 31, include/stage.h 29, src/unk_4303e0.cpp 28, src/unk_40c790.cpp 25, src/unk_45e480.cpp 20.
- Verified by hand (3): include/unk_411170.h:102 `S6Cell* Cell(float*) // original: FUN_00411080` is declared on the RaceScene view, while 0x411080 is `StCell* Stage::Cell(float*)` (src/unk_40c790.cpp:1638 marker); include/unk_481390.h:1600 `virtual ~MirrorView()` is an undefined symbol `??1MirrorView@@UAE@XZ` (called from ViewManager::~ViewManager) and 0x4b78e0 is `ViewObject::~ViewObject` (src/view_object.cpp:22), so MirrorView needs ViewObject as base or the call has to go through it; include/hud_prims.h:14 `HudPointOut(const HudPointOut&) // 0x424300` is defined as `Pair::Assign` (marker 0x424300), HudPointOut is a view of Pair.
- Caveats: the `basic_string` and `vector` rows are the old string/vector stand-ins (strings of layout-compatible structs); retiring them needs the real `std::string` (or a shared `CStr`) in that file, not a rename. A definite finding with a free function as "real" (`Fun_00424320`, `Noop403130`, `DebugLogStub`) is a folded or unnamed original: name it before moving anything. Declarations without an address comment are only reachable through (b).
- How to work the list: per file, through the real class. Take one header/source from phantom-findings.txt, include the real class's header, replace the view's `this` with the real type (or derive/hold it) and delete the phantom declaration; do not add the method to the view and do not rename the view's copy. One header per agent (shared headers re-settle reactor ties, see iteration 220). After each file: match.py --quiet, reloccheck.py, phantoms.py: the finding count in that file must drop to 0 and the global count must not rise. Start with the single-address clusters: 0x411080/0x410f70 (RaceScene, StageGrid, S10Stage, CpStage -> Stage), the std::string rows, ScenePoint/ViewMat/DwordVec stand-ins.
- Merge review (iteration 221): both accepted. tools/phantoms.py is rung 0c of LOOP.md (phantom declarations: a
  method declared on a class it is not defined on; analysis/phantom-findings.txt, re-run on the merged tree). Work it
  per file through the real class; the count must never rise. Biggest group: the per-file std::string stand-ins.
  Stage views: S10Stage retired; interim forms noted as leads — unk_403c90.cpp's one-method `class Stage` (include
  stage.h there when possible) and FindZone's cast of the cell's lists.e (vector<int>) to S10Zone* (type the element).

## Iteration 222 (phantoms: unk_452b20) (2026-12-15)

- src/unk_452b20.cpp, rung 0c: 42 definite findings, std::string stand-ins skipped (LoadDriverStr 6, LDStd 6, J_Path 5, J_Path2 4 = 21 left for the string agent). Retired through the real class (old text kept in `#if 0` blocks with dated pointer lines): H_Wiper / H_Emitter / H_Rain (Car members are `MeshSet*` (Interp 0x4021b0), `WindowRain*` (Update 0x476fa0), `CarRain*` (Update 0x46e2d0); unk_4018f0.h included), LoadDriverPoly / LoadDriverPart / LoadDriverModelFile (PolyObject / ModelFilePart / ModelFile of unk_45e480.h: ctor and dtor 0x4af950 / 0x4afe20), LoadDriverObject::SetParent and J_Node::SetParent (`SceneNode::AttachTo` 0x4b2b30; LoadDriverObject now derives from ModelObject, J_Node is a `SceneNode*`, the old `pivot` is `position`), H_Matrix::FromAxisAngle / Multiply (H_Matrix derives from RawMatrix, include/unk_46c2c0.h; the two call sites now pass `fwd` / `up` by reference).
- Not fixable without a header change (left, with the change they need):
  - LoadDriverObject::LoadDriverObject 0x4a6910 (ModelObject's ctor takes a ModelObject*; ModelFile::parts is `vector<ModelFilePart*>`: type it `ModelObject*` or let the ctor take the part).
  - LoadDriverMeshSet ctor + Load, J_WiperSet ctor + Load (0x401c10, 0x401cf0): MeshSetLoader::Load takes `MSModelFile*` (unk_401cf0.h), a second view of ModelFile; it must take `ModelFile*`, and Car::set1ff8 / set2080.. must be `MeshSetLoader`/`MeshSet` (they are `OwnedSet*`).
  - J_Effect::SetParent (WindowRain, CarRain are EffectBase stand-ins, not SceneNode; they need SceneNode as base).
  - H_Matrix::Concat 0x4b55e0 (SceneTransform::Multiply; RawMatrix and SceneTransform are one matrix class in the original: move FromAxisAngle 0x4b5760 and Multiply(a, b) 0x4b5540 onto SceneTransform), H_Part::Show / SetParent (0x4b2b90 Detach, 0x4b2b30 AttachTo: H_Part is a ModelObject, whose `local` has no FromAxisAngle yet; Car::obj2018.. are `ModelObject*`, unk2020 / unk2024 / driver are `int`).
  - H_Vec::operator- 0x414330: tried `typedef ScenePoint H_Vec` (+ ScenePoint dir2): UpdateVisuals DIFF (copy constructor stores floats where the original copies dwords, 5024 vs 5036 bytes), so reverted; needs a ScenePoint whose copy is the dword copy (or operator- returning a plain struct).
  - F_Body / G_Body FUN_004204f0 (BodyAxis::PointVel 0x4204f0; the object is CarBody, whose own FUN_004204f0 declaration in include/unk_41b9e0.h is the same phantom): G_Body as CarBody (position, local.m, boundsA.a.z / b.z, vel) gives UpdateSpringPoints 2689 vs 2693 bytes: the original copies `Vec3 v(body->velocity)` with the Vec3 copy constructor (EH state 0 then 2); CarBody::vel is a ScenePoint, so there is no Vec3 copy to make. Needs CarBody::vel as Vec3 (or Vec3 / ScenePoint unified). F_Body not tried (hidden-pointer spelling of the call).
- Per-function results unchanged (12 / 12 MATCH), ehcheck unchanged (0 definite).

## Iteration 222 (phantoms: unk_441370) (2026-12-15)

- src/unk_441370.cpp, rung 0c. Per-function results identical before/after (match.py src/unk_441370.cpp 25/25, ehcheck 0 definite).
- Done: `TSG_Font` is now `struct TSG_Font : TextRenderer` (only the wrap fields added; the old standalone layout is kept as `TSG_Font_Old` in `#if 0`), so `Print` (0x4a97a0) is the real `TextRenderer::Print`. The six `TSG_RectVector::PushBack` adds in BuildRects are `m_items.push_back(rect)` on the real `std::vector<UIRect*>` (0x4bc680); `Insert / InsertOne / PushBack` and the Insert /alternatename pragma are in `#if 0`.
- Left (reason):
  - `TF_Text::SetColor` (0x4243b0) and `TSG_Font::SetColor`: `TextRenderer::SetColor(ColorArg)` adds the ColorArg copy temporary's EH state (DrawDetails 1184/1176 DIFF, DrawDescription 218/210 DIFF); the original passes a Color / a plain dword. Needs a `TextRenderer::SetColor(Color)` and/or `SetColor(DWORD)` overload in include/unk_481390.h (and the wrap fields wrap/wrapY/wrapW in TextRenderer to drop TSG_Font).
  - `TSG_Point` copy constructor (0x424300 = `Pair::Assign`, include/unk_420490.h) and `TSG_Rect` ctor (0x4390a0 = `A_Rect::A_Rect`, no real header class; hud_prims.h has the HudRectNew view): need a real A_Rect / HudPoint-copy class in a header.
  - `TSG_RectVector::SizeCall / Ucopy / Ufill / Destroy / Construct` (PushBackExpanded, the last rect add pins the original's inline expansion; push_back there is 1704/1700 DIFF): protected `std::vector` helpers, 0x414460 / 0x424320 / 0x424350 / 0x403130 / 0x403140.
  - `TSE_View::DrawRallyV(TSE_RallyInfo)` (real TrackSelectMenu::DrawRally 0x445870): needs RallyInfo's seven string arrays to copy through the out-of-line string copy constructor (0x408a80); a header change to RallyInfo (include/unk_441370.h).
  - `TSE_Str16` copy ctor / dtor (0x408a80 / 0x430720) and `TSE_StrCp` / `TSG_String` Tidy / Grow / Eos / Assign: std::string stand-ins (skipped, another agent).
  - include/unk_441370.h:80-81 (`TrackSelectMenu::FUN_00438c40`, `DeleteItemRects`, real MenuScreen methods): header.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7; ehcheck 5 definite functions; phantoms 871 definite (873 before), src/unk_441370.cpp 34 -> 32 (21 are std::string rows). Every `//` line of the main repo's version present verbatim. ~12 single-file compiles, 1 full run.

## Iteration 222 (std::string stand-ins) (2026-12-15)

Question: can the ~250 definite phantom rows that are per-file std::string stand-ins (Tidy/Grow/Eos/Assign/Append
declared for basic_string::_Tidy 0x402700, _Grow 0x402980, _Eos 0x402960, assign 0x4024f0/0x404ba0, append 0x403ba0)
become the real `std::string` with identical bytes? Answer: not as a sweep. Details, table and recipe:
analysis/leads/string_standins_222.md.
- Why they exist: the out-of-line members are real instances (src/unk_4024f0.cpp explicit instantiation + SYMBOL markers;
  0x403ba0, 0x404ba0, 0x408a80/0x408d10/0x408de0/0x408ef0, 0x414550, 0x4b26f0 by marker/address-of). Each caller's
  inline-vs-call choice per site is VC6's inline budget (2026-11-12 section); the stand-ins pin each site's choice by
  hand (declared-only member = forced call, linked by /alternatename; hand expansion = forced inline). No pragma forces it.
- Measured, real std::string in place of the stand-in (12 contexts, ~40 single-file compiles): exact in 2.
  Wheel::Wheel 0x46c2c0 `Name() = "tire null obj"` (kept) and std::string::_Freeze 0x414750 (FreezeStringData::Freeze
  -> SYMBOL marker on the instance from `template class std::basic_string<char>;`; `template void ...::_Freeze();` alone
  emits nothing; kept). Not exact: the four PinnedString menu loaders 0x4270c0/0x42aee0/0x434e00/0x440890 (single cause
  in all four: ours expands _Eos, the original calls 0x402960; real push_back in 0x4270c0 does not change it), SkidMarks
  0x4741a0 (632 vs 696), DrawContext 0x4b7a40 (473 vs 393), SceneNode ctor/CopyFrom (314 vs 358 / 457 vs 257),
  InitSounds 0x4666a0 (2465 vs 2361: ours expands the first four temporaries' ~string, original calls _Tidy),
  RaceSession::Run 0x4921d0 (3213 vs 3171), and in NONMATCHING Car::Car (13661 -> 13864) and Stage::Stage (8646 -> 8847).
- Direction: in 9 of the 10 mismatches ours EXPANDS more than the original (exception: SkidMarks, first function of its
  TU). By the budget model the original spent more expansions after each site (real vector/insert, inline helpers where
  we have hand twins and macros) or had a smaller budget: PinnedString menus need one more, InitSounds four.
- Recipe: (1) a stand-in that defines an out-of-line basic_string member -> SYMBOL marker on the real instance;
  (2) a single literal assignment in a function with budget to spare -> plain std::string, try it; (3) everything else
  is per-function budget work (make the rest of the function real first), not a header sweep. Stage::Stage's throw
  message is `std::string(first, last)` (iterator-range ctor with the format literal and the object name), thrown as
  std::logic_error: semantics settled, bytes wait for its budget. 0x414480 is basic_string::_Nullstr under a free name.
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0; reloccheck 0 definite (105); relocset 7; ehcheck 5 definite
  functions; phantoms 873 -> 872 definite (FreezeStringData::Copy gone; StMsg::Freeze now resolves to
  basic_string::_Freeze; unclassifiable 27 -> 26). Reactors (FUN_004a2440, LoadConfig, LoadSlot, SnowFall) exact:
  unk_46c2c0.h reaches winmain.cpp and unk_44d260.cpp, Name()'s return type change is weight-neutral. ~40 compiles + 1 full run.
- Merge review (iteration 222): all three accepted. Finding: the std::string stand-ins (254 phantom rows) are inline-
  budget steering (VC6 decides call vs inline per function; real std::string inlines more than the original in 9 of 10
  trials) — so they are fakematch devices, and convert only per function once the rest of the function is real
  (recipe: analysis/leads/string_standins_222.md). Lead: tag the string stand-in classes `// fakematch:` with a pointer
  to the recipe (comment-only sweep). Recurring blockers seen from three sides this round: Vec3 vs ScenePoint (copy
  ctor copies floats vs dwords) and RawMatrix vs SceneTransform — one class each in the original; worth a focused round.
  TSG_Font (unk_441370.cpp) is a thin TextRenderer subclass for the wrap fields until they move onto TextRenderer.

## Iteration 223 (Vec3 and ScenePoint) (2026-12-15)

- Evidence: one class. Vec3 (unk_481390.h) and ScenePoint (scene_object.h) are both 12-byte x / y / z with the same ctor,
  copy-ctor text and empty dtor; the out-of-line operators 0x419f00 / 0x414330 / 0x40b0c0 are defined on ScenePoint
  and called by Vec3 users (phantoms.py: Vec3's declarations of them are phantoms); 0x4203b0 / 0x4203e0 / 0x420430
  are Vec3's. EH cannot separate them (every empty-dtor funclet jumps to the one folded `ret`).
- Probe `typedef Vec3 ScenePoint;` (include/vec3.h: old Vec3 + ScenePoint's user-written operator= + operator[]): full
  run 1964 MATCH, 4 COMPILE FAILED (duplicate Vec3/ScenePoint overload bridges; fine once they are in `#if 0`), and
  apart from them only six tie functions DIFF: FUN_004a2440, LoadConfig 0x411600, LoadSlot 0x44d6a0, SnowFall
  0x474c50, ModelObject::CheckTriangles 0x4a7920, Car::SunFactor 0x45dac0. Every other function is byte-identical.
- operator=: an implicit operator= breaks ModelObject 0x4a6dc0 / 0x4a6ac0 / 0x4a75a0, so the original class has
  ScenePoint's field-wise operator=; Vec3 users are indifferent to it.
- Residues (file-top typedef scans): the four reactors share the shifts {14, 15, 18, 22, 24, 43, 48, 50}; SunFactor and
  CheckTriangles are exact at none of the shifts that keep SnowFall and LoadConfig exact, so a header-only residue
  cannot settle all six. Not landed; plan, tables and probe in analysis/leads/vec3_scenepoint_223.md
  (+ vec3_scenepoint_223.patch.probe). No source file changed this round.
- ~200 single-file compiles (mostly scripted residue scans, over budget), 2 full runs (probe, baseline refresh).

## Iteration 223 (string stand-ins tagged) (2026-12-15)

Comment-only sweep: 97 std::string stand-in classes/structs (rows of analysis/phantom-findings.txt with a real
`basic_string::` target, plus `/alternatename` pragmas naming basic_string symbols) got a two-line
`// 2026-12-15 (iteration 223): fakematch: std::string stand-in ...` tag directly above the definition (54 files, none
inside `#if 0`). The tag points at analysis/leads/string_standins_222.md. Verified: the files minus `//` lines are
byte-identical to the pre-sweep sources.
- Merge review (iteration 223): Vec3/ScenePoint: evidence says one class; `typedef Vec3 ScenePoint` is byte-identical
  everywhere except six symbol-count-tie functions (the four reactors plus two new ones: Car::SunFactor 0x45dac0 and
  ModelObject::CheckTriangles 0x4a7920). Plan and probe patch: analysis/leads/vec3_scenepoint_223.md(.patch.probe) —
  next: a header shift for the four reactors from real Vec3 declarations, then per-file fixes for the two new ones.
  97 std::string stand-in classes tagged fakematch (comment-only, verified at merge).

## Iteration 224 (Vec3 = ScenePoint) (2026-12-15)

Landed the iteration-223 plan: include/vec3.h holds the one vector class, `typedef Vec3 ScenePoint;` in scene_object.h (old struct
and old Vec3 class in `#if 0`), SYMBOL successors for 0x419f00 / 0x414330 / 0x40b0c0, the alternatename pragmas name Vec3's
symbols, the four duplicate overload bridges (Scale unk_41b9e0, Set x3 unk_472c90, SetV / CopyXZ unk_49b8e0, Pod3::operator+=
unk_4b3470) in `#if 0`.
- PtRot retired (include/unk_41b9e0.h): 0x4b5850 is `Vec3 Vec3::operator*(const SceneTransform& m) const` (src/unk_4b5360.cpp,
  asm-kept body unchanged; a reference parameter is why the original's asm says `lea edx, mat`), CarBody::up is a Vec3, the
  CarBody ctor writes `position + up * local`, unk_46c2c0.cpp's `up * RotMatrix` view became `* (const SceneTransform&)`.
  Removes the Vec3::operator*(RotMatrix) phantom and the PtRot suspect row; all users byte-identical (ctor 0x41bab0 EH identical).
- `Vec3 operator*(float k, const Vec3& v)` (0x420430) declared once in vec3.h; the five header copies (unk_46c2c0.h, unk_4758b0.h,
  unk_46fdf0.h, unk_41ca70.h, unk_4b3050.h's ScenePoint spelling) are in `#if 0`. CrossProduct stays in cross_product.h.
- Residue (symbol count mod 64; weights measured: free prototype = 1 + params, k*v and CrossProduct 3 each, FUN_004b3dd0 ~5,
  model_triangle_cache.h's AsVec3 ~4, an inline 1-parameter member ~4, PtRot ~-(17..20)). The six tie functions split into an
  "A" group (LoadConfig, SnowFall: TUs without unk_45e480.h / unk_46c2c0.h) and a "B" group (FUN_004a2440, LoadSlot, SunFactor:
  TUs with them); moving a declaration B already had into vec3.h shifts only A. Final: PtRot merge (all TUs) puts B exact,
  the k*v move (+3, A only) puts A exact; tagged `fakematch:` in vec3.h. Measured dead ends (probe-relative shifts): FUN_004a2440
  DIFF at 0-5, 7-11, 46, 60; B exact at 14, 15, 18, 22, 24, 43, 48, 50 (FUN_004a2440 also 17); A exact set is the 13 of
  iteration 223 (complete). FUN_004b3dd0 / CrossProduct / an inline operator*=(float) in vec3.h and AsVec3 removal each tried,
  none settles both groups on its own (details: analysis/leads/vec3_scenepoint_223.md, iteration-224 lines).
- ModelObject::CheckTriangles 0x4a7920: exact with the plain `MeshNode* mesh = meshes.At(i);` before the j loop: the old
  `j = (mesh = At(i), 0)` fakematch is retired (kept in `#if 0`). Its AsVec3 calls are gone; the header's AsVec3 helper is now
  unused but kept as residue (`fakematch:` tag: removing it moves the B group by ~4).
- Car::SunFactor 0x45dac0: no file-local declaration shift found (k = 1..5 typedefs DIFF; the real SunMesh/SunMeshV merge, kept,
  is neutral; grouped declarations / hits++ first no). Held by a field-wise `hit` copy (the user-written operator= inline call
  flips the edx/ebx reload order), tagged `fakematch:`.
- Identity conversions (byte-identical): AsVec3(ScenePoint&) in unk_49b8e0.cpp and unk_464ab0.cpp, SP() in unk_472c90.cpp,
  AsVec3 in model_triangle_cache.cpp. Not done (budget): the remaining `(Vec3*)&` / `(ScenePoint*)` casts, FUN_004b3dd0's
  ScenePoint casts (unk_4b3470.cpp), `Vec3 v(body->vel)` forms; W4_Vec3 is not a pure duplicate (no dtor, SetBits / Zero).
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 7; ehcheck 5 definite
  functions (findings only renamed ScenePoint -> Vec3); phantoms 861 -> 857 definite (no new row; rows now name Vec3).
  NONMATCHING drift (tie noise): better ColBody::Collide 2407 -> 2393, Respond 2695 -> 2692; worse Sky::Update 66 -> 786
  (1443 bytes), SweepQuery::Cast 466 -> 1626 (2050), ViewManager::FUN_00456b10 1252 -> 2074, Wheel::UpdateForces 2821 -> 2870,
  ParallelShadow::Prepare 388 -> 404, FUN_0041fc60 1538 -> 1539.
- ~90 single-file compiles (scans included), 2 full runs.
- Merge review (iteration 224): accepted. Vec3 = ScenePoint (include/vec3.h), PtRot retired (0x4b5850 is
  Vec3::operator*(const SceneTransform&)), phantoms 861 -> 857, CheckTriangles' old fakematch retired. Steering kept,
  tagged: the reactor residue in vec3.h (real declarations moved there), SunFactor's field-wise hit copy, the unused
  AsVec3 helper in model_triangle_cache.h. Symbol-count drift in NONMATCHING functions (sources unchanged): Sky::Update
  66 -> 786 and SweepQuery::Cast 466 -> 1626 differing (also ViewManager::FUN_00456b10 1252 -> 2074, Wheel::UpdateForces
  2821 -> 2870, ParallelShadow::Prepare 388 -> 404; ColBody::Collide 2407 -> 2393 better) — these functions are
  count-sensitive, so their old near-miss numbers were partly the count; when working them, scan the count first (as for
  the reactors). Remaining identity casts (Vec3*)&/(ScenePoint*), FUN_004b3dd0, `Vec3 v(body->vel)`: next round.

## Iteration 225 (count-sensitive near misses) (2026-12-15)

Sky::Update 0x475eb0 (786 differing since iteration 224, was 66) and SweepQuery::Cast 0x418b90 (1626, was 466): scanned k = 0..63
unused `typedef int ScanT<k>;` lines at the top of their TUs (src/unk_4758b0.cpp, src/unk_418760.cpp; 128 compiles) and k = 1, 9, 17, 33, 50
just before each function (10 compiles). Table: every k gives the same number (Sky::Update 786 at all 64 k, Cast 1626 at all 64 k; all other
functions in the TUs unchanged, DIFF 0). Minimum = the starting value, so no k is better; there is no tie to ride and nothing was landed.
Conclusion: these two are not symbol-count sensitive (unlike LoadConfig, iteration 199). The iteration-224 drift is structural: Cast's old
basin needed the Vec3/ScenePoint split (iteration 121 note: sm/sph.c as ScenePoint = 2050 bytes, 1626 differing, the exact number we now see);
with one class Vec3 = ScenePoint the 466 build is not reachable by the old spelling. Likewise Sky::Update's 66-byte state relied on the
ScenePoint-typed point/q/r/d (iteration 107) producing separate symbols/temps. Next lever is a structural one (a distinct non-Vec3 type
for those locals with the original's operator symbols), not a declaration count.
Remaining diff (insdiff --norm): Sky::Update 88 lines: Length sum order/x87 stack residence of z, s*prev slot swap, tx/ty slot swap, cos/sin store
order; Cast 435 lines: callee-saved rotation (this=edi instead of esi, first/begin shuffle), `xor ebp,ebp` first init position, sm sum schedule.
Dated lines added under both `// NONMATCHING:` notes. ~140 single-file compiles, 1 full run.

## Iteration 225 (Vec3 identity casts) (2026-12-15)

- Removed the casts between Vec3 and ScenePoint now that `typedef Vec3 ScenePoint;` makes them identities (`*(Vec3*)&a->position`,
  `(Vec3*)&dir`, `((Vec3*)&dir)->Length()`, `(const ScenePoint&)v`, `*(Vec3*)&(expr)` on an operator result, FUN_004b3dd0's
  P/S/D/O references now bind `*point` / `*start` / `*dir` / `*out` directly). Every touched file: identical per-function match.py output.
  Lines changed per file: unk_40a640 5, unk_41b9e0 18, unk_458700 1, unk_45ad10 7, unk_464ab0 1 (AsVec3), unk_46eec0 2, unk_46fdf0 10,
  unk_47c460 3, unk_4856e0 5, unk_49b8e0 11, unk_49fee0 9 (SP(), Length() calls, `&dir` arguments), unk_4b3470 1 block (4 casts).
  No change needed (every cast there is on a float array / float member): scene_object, unk_419f00, unk_4563e0, unk_46d830,
  unk_4b3050, unk_4b8b10, unk_469630, unk_4ba5f0.
- Left on purpose (a cast between different types): unk_40c790 (StVec3 members vec164/170/17c/188 and float bounds[]), unk_4af230 (Vector3
  record fields, float local.m), unk_4807d0 (Pos3 `position`), unk_49b8e0 (Vec3Slot `control[]` / `unkc8` / `unkd4`, `(Vec3*)seg->a` float
  arrays), unk_47c460 (BODY_RIGHT / BODY_FORWARD views of local.m floats), unk_45ad10 (float `world` / wp[] / `b->torque` arrays), unk_46fdf0
  (`*(ScenePoint*)fwd`, camera float arrays, g_shadowVertexOut), unk_41b9e0 (`v1cc`, `c->n`, `ct->pt` float arrays).

## Iteration 225 (phantoms: unk_4303e0, unk_45e480, unk_420490) (2026-12-15)

- Rung 0c on the three TUs (header rows and std::string rows skipped). Per-function results identical before/after in all three
  (match.py 50/50 with Game::CreateTextRenderers' EH finding as before, 22/22 with 2 NONMATCHING incl. Car::Car and LoadTextures, 22/22;
  ehcheck unchanged), no exact function flipped.
- Done: src/unk_420490.cpp `CarTex` -> the real `Texture` (texture.h: ctor 0x4a8030, `Upload(RenderDevice*)` 0x4a8350; `Bind((int)dev)` calls are
  `Upload(DAT_0056b0ac)`), old struct in `#if 0`. src/unk_4303e0.cpp `G9_Input` -> `T_56b0b4` (include/unk_495640.h first, like src/unk_495640.cpp;
  `DAT_0056b0b4->Refresh() / Unacquire()` 0x497010 / 0x497060). src/unk_45e480.cpp `TexView` retired: MatView::texture is a `Texture*`
  (`alphaBoost` +0x60, `EnableAlpha()` 0x4a82b0).
- Left, with the change each needs:
  - unk_420490.cpp: C_Point copy ctor / C_Rect ctor (0x424300 Pair::Assign, 0x4390a0 A_Rect: a real HudPoint-copy and A_Rect class in a header, as in
    iteration 222's TSG_Point / TSG_Rect); LLVec::SizeCall and C_RectVector::Insert / SizeCall / Ucopy / Ufill / Destroy / Construct
    (protected std::vector helpers 0x414460 / 0x424320 / 0x424350 / 0x403130 / 0x403140, 0x4bc680); StagePathText / C_String Tidy / Grow / Eos / Append (std::string stand-ins).
  - unk_4303e0.cpp: G4/G14/G15/G16 string rows (stand-ins); G6_RectLookup::Get (0x4242f0 is PtrArray::At, a vector<UIRect*> stand-in: needs the
    real accessor on std::vector or `rects` as PtrArray); G7_RaceMode / G9_NetRace::GetTyreDynamicsId (0x48e800) and G7_VideoCaller::PlayVictoryVideo
    (0x452530): free functions the original calls with a dead ecx, so they have no class yet (name the owner first); G7_SlotStore::LoadRelay / SaveRelay
    (real SlotStore, unk_44ea60.h; Game::save is `SaveGame*` in unk_4303e0.h: the member must be `SlotStore*`; SaveRelay also takes `char` args);
    G7_Session::FUN_0048e660 (RaceMode::Lock 0x48e660 is the folded empty body; RaceSession's dtor is the same address, no honest class call);
    G10_Point / G10_Rect / G10_RectVector (as unk_420490); GameFont (ctor 0x4a9520 is WrappedGlyphFont, unk_4acd60.h, which must derive TextRenderer
    first: `bigText` etc. are TextRenderer*).
  - unk_45e480.cpp: EffectView::SetParent (SceneNode::AttachTo 0x4b2b30: ModelObject / Wheel / SkidMarks / the emitters here derive the EffectBase stand-in, and
    unk_45e480.h's ModelObject is a second class beside model_object.h's, so SceneNode is not reachable); MeshView::Link (MeshModel::SetDeformSource: SnapMesh is a
    view of MeshModel, unk_46bb90.h); ShadowObject ctor (ShadowCaster 0x4ba5a0, name clash with unk_4ba440.h) ; ReflectionObject ctor / Create
    (ParallelShadow, unk_46fdf0.h: `Create` takes a `ShadowEngine*` where the Car passes the RenderDevice, and Car::reflection is `PolyObject*`);
    GlowObject ctor (ModelObject 0x4a6ac0, same two-ModelObject conflict); StageWiring::Func414360 (Holder6b0, no header class); PtrVec / PtrVectorOps
    (vector helpers as above); CarString / CtorPathString rows (std::string stand-ins).
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 7; ehcheck 5 definite functions; phantoms 857 -> 852 definite (no new row). Every `//` line of the main repo's versions present verbatim. ~8 single-file compiles, 1 full run.
- Merge review (iteration 225): all three accepted (the identity-cast sweep diff read at merge: casts only, identical
  per-file results). Correction to the iteration-224 merge review: Sky::Update and SweepQuery::Cast are NOT
  symbol-count sensitive (k = 0..63 scan, flat); their 66 -> 786 / 466 -> 1626 drift is structural — the old numbers
  depended on Vec3 and ScenePoint being separate types (Cast's 1626 is iteration 121's "sm/sph as ScenePoint"). Lead:
  the original may have used a distinct operator form for those locals (e.g. the out-of-line ScenePoint operators vs
  inline Vec3 ones); test an operator-level split, not a type split, in those two functions. Phantoms 857 -> 852.
  Header leads from the phantom section: real HudPoint-copy/A_Rect classes, the protected std::vector helpers, the
  second ModelObject in unk_45e480.h, ShadowCaster vs unk_4ba440.h, SlotStore vs SaveGame for Game::save.

## Iteration 226 (Sky/SweepQuery operator forms) (2026-12-15)

Sky::Update 0x475eb0 (786 differing) and SweepQuery::Cast 0x418b90 (1626): the operator-form lever does not apply, and the drift has one cause.
- Call targets: calls.py gives the original's call sequence in both (Sky: 0x419f00 +, 0x414330 - x2, 0x420430 k * v; Cast: 0x40b0c0 x3,
  0x419f00, SweepSphereEdge x3). Every vector operator the original calls out of line is already called out of line; none is inline.
- Cause: Vec3's user-written operator= (iteration 223 took it from ScenePoint). Header probe (vec3.h without operator=, restored after
  each compile): Sky::Update 66 bytes, Cast 466 (2054 bytes) exactly, i.e. the pre-224 builds. Other functions of the two TUs under that
  probe: TriCollector::Closest / Contact / ContactList 0x4193a0 / 0x419770 / 0x419be0 DIFF (their `P.c = *(ScenePoint*)pos`, `lo / hi =`,
  `res = cp` copies); spelled member-wise (`P.c.x = pos[0]; ...`, `res.x = cp.x; ...`) they are exact under both operator= forms.
- Class-level, not site-level: with every Vec3 assignment in unk_418760.cpp spelled member-wise (a private-operator= probe shows no other
  use in the TU) Cast stays at 1626 with the user operator= declared, and `sph.c.x = sm.x; ...` is byte-identical to `sph.c = sm`.
  Locally the original copies sph.c like the user operator= (fst / fstp floats; the implicit one copies through eax): 466 was the better
  register basin of the class without a user operator=, not the original's local form. In Sky the `r = q + sc * d` copy is the same
  dword copy under both; what moves is the Length sum order and the point/d, tx/ty slot ties. A void-returning operator=: no change.
- The other side: ModelObject (model_triangle_cache.cpp) needs the user operator=. Probe without it: UpdateBoundsFromMesh 0x4a6dc0 and the
  ctor 0x4a6ac0 are exact again once SceneBounds::operator= copies a / b / c member-wise, but SetBaked 0x4a75a0 stays 885 vs 887 even with
  its four Vec3 copies member-wise: the original re-reads boundsA.c through a pointer after storing it (`boundsA.a = boundsA.c` through
  references, i.e. an inline function call), which member-wise copies CSE away. CheckTriangles 0x4a7920 4 bytes (tie). SunFactor exact.
- So one vector class with one operator= cannot hold all of them: Sky::Update / Cast want a class without a user operator=, SetBaked wants
  one. Note that the iteration-223 argument for one class (the same out-of-line operators serve Vec3 and ScenePoint users) is weak: the
  binary folds identical COMDATs (RaceMode::Lock = RaceSession's dtor 0x48e660, the shared empty-dtor `ret`), so separate, identical
  Vec3::operator+ and ScenePoint::operator+ would also end at one address.
- Header options (not done, headers out of scope this round): (a) Vec3 without operator= (implicit), SceneBounds::operator= member-wise,
  TriCollector's copies member-wise (neutral now, verified), and a form for SetBaked still to find; also re-settle the vec3.h residue (an
  inline member is ~4 in the symbol count: the four reactors) and drop SunFactor's field-wise fakematch (iteration 223: exact with the
  implicit operator=). (b) Two classes again (ScenePoint with the user operator=, Vec3 without; identical out-of-line operators folded),
  which is the pre-224 state but contradicts the iteration-224 rule against a second vector type.
- Source: no code change kept (only dated attempt lines under both NONMATCHING notes). ~23 single-file compiles, 1 full run.

## Iteration 226 (ModelObject and ShadowCaster duplicates) (2026-12-15)

- ModelObject: include/unk_45e480.h no longer has a second class (iteration 208 left the old EffectBase stand-in in `#if 0`); what was left were the
  `GlowObject : EffectBase` stand-in and the `EffectView::SetParent` casts in src/unk_45e480.cpp. GlowObject is gone: the four rear/brake/reverse glow
  objects are `new ModelObject(body, (MeshMaterial*)ms, size)` (the glow-copy overload 0x4a6ac0; `MeshMaterial` is the Sprite of the model's material list,
  the cast is the one model_triangle_cache.cpp already documents; CarBody is a ModelObject so `body` binds directly), `glow[k] = go` needs no cast, the mesh is
  `go->meshes.At(0)` and the attach is `go->AttachTo(body)` (SceneNode 0x4b2b30). indicatorRpm/Speed, trunkCrash, hoodCrash, wipers attach with `AttachTo(body)` too.
  EffectView stays for the EffectBase-derived Wheel / SkidMarks / emitters (their base is the EffectBase stand-in, not SceneNode: a separate change, CarLight note NOTES 215).
- ShadowCaster: the partial `ShadowCaster` of include/unk_46fdf0.h (type 0x04, flags 0x0c, position 0x14, world 0x60, centre 0xb8, radius 0xc4, mesh list 0x124, face table
  0x128) was never a light caster: it is a ModelObject (SceneNode + MeshList + MeshTriangleCache; centre/radius are boundsA.c / boundsA.d, `casters[4]` are the Car's
  shadow-tyre / body objects, ParallelShadow::SetCaster takes `RenderCaster*` views of them). include/unk_46fdf0.h is only included by src/unk_46fdf0.cpp (not by
  unk_481390.h), so the other reactors never saw it. Replaced by ModelObject; ShadowMesh -> MeshChunk (material->kind1c = ShadowMeshInfo::type, count, triangleCount,
  lightState 0x24 = unk24), ShadowMeshNode -> MeshNode (chunks), ShadowMeshList -> MeshList, ShadowFaceTable / ShadowFace -> MeshTriangleCache::records / TriangleRecord
  (declared in model_triangle_cache.h now; `records` is `std::vector<TriangleRecord*>`, was `float*`), the input vertex ShadowVertex -> SceneVertex (ShadowVertex stays as the
  projected output vertex), ShadowDevice::DrawMesh takes a MeshChunk*. Old classes in `#if 0`. ShadowMeshNodeRaw (RasteriseObject's raw view) stays.
- The real light caster `ShadowCaster : ShadowObject : SceneNode` (include/unk_4ba440.h) is now the Car's: the local `ShadowObject : PolyObject` and `ShadowView` stand-ins of
  src/unk_45e480.cpp are `#if 0`; the constructor's stores go through SceneNode::id (the car-bit mask, was ShadowView::bits at 0x08), position, local, boundsA.d, name and
  ShadowObject::q128 / f158..f174; `Car::shadow` is `ShadowCaster*` (unk_45e480.h includes unk_4ba440.h; old line in `#if 0`). The name store keeps the ObjectName view of
  the SceneName (string stand-in) and the matrix stores a RawMatrix reference of `local` (RawMatrix = SceneTransform, a separate duplicate, not touched).
- ProjectMeshes (0x471ab0, NONMATCHING): 1787 bytes / 1095 differing -> 1792 / 1059 after the type change; the first spelling (`table->records[i][j]`, one `f`) was 1807 / 1141. The
  `cp` / `faces` order is the lever (see the dated line above the function). Prepare 404, RasteriseObject 38 unchanged.
- Reactors (winmain FUN_004a2440, LoadConfig, SaveGame::LoadSlot, SnowFall, Car::SunFactor, ModelObject::CheckTriangles) measured after each header step: all identical to the
  starting state (FUN_004a2270 1 diff byte, SnowFall::InitParticles 15, the rest exact). Affected TUs (58 files include a changed header): per-function output identical except ProjectMeshes.
- Left: EffectBase vs SceneNode for Wheel / SkidMarks / emitters (EffectView::SetParent); MeshView::Link; ReflectionObject (ParallelShadow::Create takes the RenderDevice);
  src/mesh_triangle_cache.cpp's TU-local TriangleRecord / MeshTriangleCache duplicate; RawMatrix vs SceneTransform; the MaterialSprite* -> MeshMaterial* cast at the glow
  construction sites (MeshMaterial and Sprite are one class: unify when the SYMBOL name of 0x4a6ac0 can change).
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6 (was 7: the ProjectMeshes improvement); ehcheck 5 definite functions; phantoms 852 -> 848 definite (no new row). Every `//` line of the main repo's versions present verbatim. ~45 single-file compiles, 2 full runs.

## Iteration 226 (phantoms: unk_40c790, unk_403c90, unk_44ea60) (2026-12-15)

- Rung 0c on the three TUs (std::string stand-in rows skipped: StPath / StPathLate / StErrStr / StPathFull, ReplayPath, H6Str, C_Str, SMD_Str). Per-function results identical before/after (match.py 42/42 with the same 5 NONMATCHING and the same byte counts, incl. Stage::Stage 8646 / 4904; 7/7 with Load 1117 / 27; 12/12), ehcheck unchanged (0 definite); no exact function flipped.
- Done: src/unk_40c790.cpp `ModelObj::Refresh` (0x4a6d30) is `((ModelObject*)o)->RebuildTriangleCache()` (include/model_object.h; view in `#if 0`); `StSignVec::Ins` / `StObjVec::Ins` (0x4bc680) retired: the typed views are `typedef std::vector<StSign*> StSignVec` / `<StSceneObj*> StObjVec` and the five pushes are `push_back` (the real vector insert instance, same bytes; old structs in `#if 0`). src/unk_403c90.cpp `GhostTrack` (+ `Reset`) retired: it was `CarSnapshot` (include/unk_46bb90.h, `Clear()` 0x46bbc0; fields `size[3]` / `buffer[3]`), `CarBody::track` is a `CarSnapshot`, `ReplayFile::ReadArray` takes `BYTE*&`.
- Left, with the header change each needs:
  - src/unk_403c90.cpp ReplayFile (ctor/dtor/Read/Close 0x4a4e00 / 0x4a4d90 / 0x4a5e00 / 0x4a5d00 are `File`, rallytrophy.h): include/loading_replay.h `NetRace::FUN_0048f600(class ReplayFile*)` must take `File*` (and `FUN_00485f60(class ReplayCar*)` the `Player*`); ReadInt / ReadArray become free forceinline helpers (inline-budget sites, test per function).
  - ReplayCar (Player: ctor 0x4909b0 / 0x490b90, SetName 0x490fb0, CreateCar 0x491130) and CarBody::RestoreSnapshot (real Car, include/unk_45e480.h): this TU cannot include unk_481390.h because include/loading_replay.h declares its own NetRace / TextRenderer; loading_replay.h must include unk_481390.h (real NetRace / TextRenderer) instead. Then CarBody is Car (log = `recorder` RecPool, track = `snapshot[2]`), ReplayCar is Player (`body` = `car`).
  - GhostLog::Read (0x401b00 = RecList::ReadFrom(RecFile*)): needs RecFile to be File (include/unk_4018f0.h: RecFile is a second File view) so the replay file can be passed without a cast.
  - src/unk_40c790.cpp: `StSample::~StSample` / `StCell::~StCell` (include/stage.h; 0x40c700 = SampleHolder dtor, 0x40c5e0 = StageLoader dtor, include/unk_40c280.h): the folded dtors of two unrelated classes; the Stage members must be typed `SampleHolder` / the element type of `new StCell[]` named by the dtor owner. The Stage members signs / partObjs are `StVecD<..>` in stage.h (typed `std::vector<StSign*>` / `<StSceneObj*>` there, the VECT casts go). `StPathFull::NullStr` (0x414480 free function, string stand-in row).
  - src/unk_44ea60.cpp `A_Point` copy ctor (0x424300 = Pair::Assign, include/unk_420490.h; floats here, dwords there) and `A_Rect` ctor (0x4390a0): a real HudPoint-copy and A_Rect class in a header (same as iterations 222 / 225). include/unk_44ea60.h: `HitPoint::HitPoint` (Pair::Assign), `SlotMenu::Release` (RaceOptionsMenu::Release 0x43ff80), `SlotMenu::HitTest` (MenuScreen::HitTest 0x438f90: SlotMenu must derive MenuScreen).
- Merge review (iteration 226): all three accepted. Key finding (Opus section): the Sky::Update/SweepQuery::Cast drift
  is caused by Vec3's user-written operator= (class-level: its mere declaration moves their register ties; without it
  they are back at exactly 66 / 466), while ModelObject's SetBaked/ctor/UpdateBoundsFromMesh need it. And iteration
  223's one-class evidence is weak: this binary folds identical functions (shared out-of-line operator addresses do not
  prove one class). Hypothesis to test next: two classes in the original — an engine point class with the hand-written
  operator= (scene/model code, 0x4a.. - 0x4bc..) and a game Vec3 without it; check which TUs need which form, and
  whether the split follows the engine/game boundary, before changing anything. ShadowCaster: the unk_46fdf0.h
  "ShadowCaster" was a ModelObject; the real ShadowCaster is the Car's; ProjectMeshes 1095 -> 1059; relocset 7 -> 6.

## Iteration 227 (one or two vector classes) (2026-12-15)

- Question (iteration-226 merge review): an engine point class with the user operator= and a game Vec3 without it? Answer: one class;
  nothing landed. Tables and probes: analysis/leads/vec3_two_classes_227.md.
- Switch pass: vec3.h with the user operator= replaced by a same-shape unused member (count-neutral; same results as plain removal on
  the key TUs), every TU that includes vec3.h (146) compiled once, per-function objcmp against the iteration-226 objects. 123 TUs
  identical. 33 exact functions in 16 TUs need the user operator= (15 game-range 0x40a7f0 .. 0x49d720: TriCollector, CarBody, BoundsNode,
  PropStage, ColModel, CarLight, CityLight, AIDriver; 18 engine-range: ModelObject, ModelFile, SceneNode, SceneSphere, MeshModel), plus
  CheckTriangles' 4-byte tie. No exact function needs its absence. NONMATCHING: 11 worse without it, 5 better (Stage::Stage,
  SweepQuery::Cast 1626 -> 466, ViewManager::FUN_00456b10 2074 -> 1252, Wheel::UpdateForces, Sky::Update 786 -> 66).
- No boundary: the five sit among game-range functions that need the operator=, Cast shares its TU and its sphere-record copy with
  TriCollector (needs it). At Cast's one vector copy (`sph.c = sm`, 0x418ca2 .. 0x418cde) the original keeps x on the x87 stack and
  copies y / z through eax / edx: the user-operator= form (VC6 probe); the 466 build copies x through eax, so that basin is locally wrong.
  A file-local second class (no operator=) for Sky::Update's locals gives 66, for Cast's locals + SphY::c gives 466 (rest exact), i.e. a
  two-class layout would be a type chosen for a register basin, contradicted by Cast's copy. EH: 110 callers of the out-of-line vector
  operators, every vector funclet jumps to the folded empty-dtor `ret`; no second destructor; no strings / RTTI.
- Recommendation: keep Vec3 with the user operator=; Sky::Update 786 / Cast 1626 are the honest baselines, work them structurally.
- 146 scripted TU compiles (the switch pass, in place of the full run) + 13 single-file compiles; no full match run; no source change.

## Iteration 227 (Pair, A_Rect, File, MenuScreen) (2026-12-15)

- Pair / A_Rect: new include/hud_pair.h. `Pair` (floats x / y, 0x424300 = Pair::Assign in src/unk_420490.cpp, now `*this = *o`; copy ctors and the HudPoint
  conversion are linker aliases of it) and `A_Rect` (0x4390a0, src/unk_439080.cpp, `A_Rect(Pair, HudPoint)`, layout of UIRect). Replaced: HudPointOut / HudRectNew
  (hud_prims.h), C_ / TSG_ / FA1_ / SMD_ / LL_ / NR_ / A_ points and rects in 9 TUs, the per-header HitPoint (six headers + src/unk_437ea0.cpp: `HitTest(Pair, ...)`).
  Old classes and alias pragmas are in `#if 0`. Not touched (other agent): src/unk_450ee0.cpp's own C_Point / C_Rect. UIRect's inline ctor (unk_450ee0.h) remains a phantom row.
- File: ReplayFile and RecFile are `File` (rallytrophy.h); ReadInt / ReadArray are free __forceinline helpers in src/unk_403c90.cpp (Load stays 1117 / 27);
  NetRace::FUN_0048f600(File*), RecList::WriteTo / ReadFrom(File*); GhostLog is `RecList` (CarBody::log); the `(RecFile*)f` cast is gone.
- MenuScreen: SlotMenu::HitTest removed (MenuScreen::HitTest). The same removal on ServiceMenu / ReplayMenu / PlayerNameMenu / Screen1378 flips FUN_004a2440
  (any one of them with SlotMenu's: declaration-count effect, winmain.cpp includes the headers), so those four stay, with dated notes. SlotMenu::Release is not RaceOptionsMenu's:
  separate ctor / vtable, 0x43ff80 is the folded copy shared by all screens; the row stays.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 / 0 definite; relocset 6; ehcheck 5 definite functions; phantoms 844 -> 814. Every `//` line present. ~12 single-file compiles, 4 full/sets runs.
## Iteration 227 (phantoms: unk_4af230, unk_450ee0, unk_416f30) (2026-12-15)

- Rung 0c on the three TUs (std::string stand-in rows skipped: BmfDirString / BStr / BatchStr / PStr / InsStr, C_String; protected std::vector helper rows skipped: C_RectVector, BlkVec::SizeCall). Per-function results identical before/after (match.py 9/9; 26/26 with ModelFile::ReadBatch 969 / 455 as before; 6/6 with Stage::FUN_00417540 2334 / 1802 as before); ehcheck unchanged (0 definite in all three); no exact function flipped.
- Done: src/unk_450ee0.cpp `C_Point` / `C_Rect` retired for the shared HudPointOut / HudRectNew of include/hud_prims.h (same 0x424300 / 0x4390a0 pins; old structs in `#if 0`). src/unk_4af230.cpp `NegSrc` (unused, 0x4203b0 is the real Vec3::operator-() in unk_481390.h) retired. src/unk_416f30.cpp `StageCheckpointLookup::Nearest` is `((Stage*)this)->NearestCheckpoint(&mid, 0)` (unk_481390.h) and `MeshContainer::At` is `((MeshList*)...)->At(0)` (include/mesh_list.h); old structs in `#if 0`.
- Left, with the change each needs:
  - hud_prims.h HudPointOut::HudPointOut (Pair::Assign) / HudRectNew (A_Rect 0x4390a0): a real HudPoint-copy class and A_Rect in a header (as iterations 222 / 225 / 226); the rest of the rows are in include/unk_450ee0.h (UIRect::UIRect/~UIRect, MenuGame::Draw*, HitPoint, SoundMenu::Release/Slot3), not touched here.
  - unk_416f30.cpp: AnimalObj ctor / Init (MeshSet 0x401c10 / MeshSetLoader::Load 0x401cf0 take `MSModelFile*`, a second ModelFile view in unk_401cf0.h: that must be ModelFile; PropStage::animal in unk_416f30.h must become MeshSetLoader*, and `a->model + 0x124` is the owner's MeshList); ModelBlob ctor / dtor (real ModelFile, unk_4af950.h: PropStage::texCache / list98 must be typed BmfTextures / List<Sprite*>); AnimDir::Scale (Vec3::operator*(float) 0x40b0c0: needs AVec / AnimVec replaced by Vec3, which is the Vec3 operator= question of iteration 226); PropStage itself is a view of Stage (this-casts remain: the header must make Load / Reset / NearSphere Stage members).
  - unk_4af230.cpp: ModelReadMatrix (suspect: 0x490ad0 is the folded empty ctor shared by many classes, not a class call), PStr / BStr etc. std::string stand-ins.
- Merge review (iteration 227): w1 (one vector class) and w2 (Pair/A_Rect/File/MenuScreen) accepted. Vec3 stays one class
  with the user-written operator= (analysis/leads/vec3_two_classes_227.md): 33 exact functions across game and engine need it,
  none needs it absent, SweepQuery::Cast's own copy is in operator= form; Sky::Update 786 / SweepQuery::Cast 1626 are the
  honest baselines. w3: unk_450ee0.cpp and unk_4af230.cpp accepted (unk_450ee0's rects repointed at merge from the retired
  HudPointOut/HudRectNew to Pair/A_Rect, 9/9 exact); unk_416f30.cpp REJECTED — `(MeshList*)(a->model + 0x124)` is a raw
  offset and `((Stage*)this)` from the PropStage view is a cast that dodges the type question; the honest fix is the header
  change w3 listed (PropStage's methods as Stage members, model typed). The three kept MenuScreen::HitTest phantom
  declarations (unk_43a390.h, unk_44b930.h, unk_43d770.h, + Screen1378's) are now tagged fakematch: they hold FUN_004a2440;
  replacing them with a real-declaration residue is an open lead. Also open: the `(UIRect*)new A_Rect(...)` casts (UIRect vs
  A_Rect are likely one class).

## Iteration 228 (near misses) (2026-12-15)

- Rung 1 on the three nearest misses; none went exact, no source change besides one dated attempt line under each `// NONMATCHING:` note. ~42 single-file compiles, 1 full run.
- Stage::NearestCheckpoint 0x414dc0 (478/8): type finding only. The cell's checkpoint list is `TimedLists::d` (include/unk_40b560.h): the Find call is Stage::Cell 0x411080
  (StCell*), the original's `add ecx,0xc` is `&cell->lists`, d is at lists+0x30 (TimedLists::PushD 0x40c0d0 fills it with ints). Written on the real types (stage.h first,
  `&Cell(&position->x)->lists`, checkpointCount) it is the same 8 bytes: the guard count (edi in the original, `this` reused) still lands in eax. CpSection/CpCell can become
  StCell/TimedLists when someone retires the CpStage view (needs a Checkpoint-typed arra08 in stage.h and a home for the clamp; a plain clamp costs 273).
- StageGrid::Build 0x40fcc0 (1716/12): a separate register-only loop-2 counter (the original has no home store for it) fixes both fild slots and the push-ecx order; what is
  left then is a register tie in loops 3/4 (`mov esi,[records2c]; mov eax,[iv]; add eax,esi` in loop 4 vs the folded add) that flips with which variable loops 3/4 use
  (q + i: both loops swapped; q + k: loop 4 only, 1714). Element types (Checkpoint for 0xa08, an NpfRec-shaped record for 0x24c8) and operand order do not move it.
  StageGrid itself is a Stage view (count48/records48 = checkpointCount/arra08, records2c/count2c = the .npf records).
- ReplayFiles::Load 0x403ca0 (1117/27): the 2026-12-04 probe (one global load/store plus `float d` = everything else exact) only works at the loop top or between `race` and
  `cars` (after Read(this) 58 insns, after the loop 34, at the File open 62-65): a liveness tie at the loop entry, not a temp count. Inline accessors for race/cars,
  record-read helpers, a named record struct, and class-level ReplayCar edits (declared dtor, Player(int) ctor, class operator new) all leave 27 / 38.

## Iteration 228 (PropStage, ModelFile views) (2026-12-15)

- PropStage retired (include/unk_416f30.h, class in `#if 0`): `Stage::Load` 0x416f30, `Stage::Reset` 0x417430, `Stage::NearSphere` 0x417e60 are Stage members (declared in stage.h's full Stage; NOT in the partial Stage of unk_481390.h: the three
  declarations there flip LoadConfig 0x411600 (6 bytes, probe: exact again at +6 typedefs; no other TU calls them), tagged in stage.h). src/unk_416f30.cpp includes stage.h first. The Load/Reset/NearSphere bodies use real members:
  `NearestCheckpoint(&mid, 0)` (no `((Stage*)this)` / StageCheckpointLookup), `recs13a8` = `std::vector<StageProp>` (the props; Stage::~Stage stays exact with it: the StRecord24 stand-in was not needed), `ptrs13b8` = new `StPtrVec<void>` (std::vector<void*> base with the same
  out-of-line ~vector 0x401bb0 as StPtrVecOut; ~Stage exact), `vec1378` = ScenePoint (was StVec3), `owned13a4` = `MeshSet*` (was SOwnedSet: its destructor 0x401c30 is MeshSet's). The animal's mesh list is reached by name: `a->owner->meshes.At(0)` (MeshSet::owner is a
  `ModelObject*` now, was `struct Owner { virtual ~Owner(); }*`), `a->owner->id = 0x7f` (SceneNode::id at +8), `mesh->chunks[i]->material->flags98 |= 4` (MeshMaterial gets `flags98` at 0x98 from its pad); the raw `a->model + 0x124` offset, the `(MeshContainer*)` cast, the
  volatile double-deref loop and AnimalObj / ModelBlob / PropVirt / PropObjVec / MeshContainer / StageCheckpointLookup / LoadCheckpoint stand-ins are gone (`#if 0`). Not renamed: owned13a4 (src/unk_40c790.cpp uses it and is another agent's file).
- MeshSetLoader was a phantom: 0x401cf0 is `MeshSet::Load(ModelFile*)` (the object is the plain MeshSet of ctor 0x401c10; a derived class would have its own ctor, and `new MeshSetLoader` loses the ctor's `mov edi,eax` result use: 5 hunk bytes). `MSModelFile` (second ModelFile view in unk_401cf0.h) is `ModelFile`
  (`class ModelFile;` forward in unk_401cf0.h, src/unk_401c10.cpp includes unk_4af950.h). unk_4018f0.h's `MeshVec` (3 floats) clashed with unk_4b83a0.h's MeshVec (vector<EntryMesh*>): renamed MeshPoint. `AnimalPart::SetColour` (unk_417540.h) was MeshSet::Interp 0x4021b0: `AnimStageView::animal` is a MeshSet*.
  MeshSet::Load stays NONMATCHING 1211 / 816 as before. Left in it: `(MSPart*)file->parts[k]` (ModelFile::parts is vector<EntryMesh*>, the real element is ModelObject; Attach 0x4b2530 reaches parts through `(MeshVec*)&parts`, see iteration 199) and the MSPart / MSMeshes / MSSubList / MSSub views: lead, retype parts as ModelObject* and
  rewrite Load on ModelObject / MeshNode / MeshChunk (MSPart = ModelObject: ctor 0x4a6910, name 0x118, meshes 0x124).
- ModelBlob is `ModelFile`; texCache is one class: `TextureCacheState` (new include/texture_cache.h, moved from unk_4aed60.h; `StTexCache` typedef in unk_40c9b0.h, ModelFile takes `TextureCacheState*`, BmfTextures class retired in unk_4af960.h; the word at 0x14 is a union `deferred` / `unk14` because
  src/unk_40c790.cpp sets `texCache.unk14`). BLOCKED, not done: `Stage::list98` as `List<Sprite*>`. Typing it (List<T> with head / tail / freeList / count / freeCount aliases and RemoveNodeDelete 0x4144e0, probe, reverted) gives ~Stage 1974 bytes vs 1975, 232 differing: the member's inlined
  ~List (RemoveAll) is not the StList loop of src/unk_40c790.cpp:991 (another agent's file). So Load passes `(List<Sprite*>*)&list98` to the ModelFile constructor: a documented StList stand-in cast, the one remaining cast of that kind (tagged in the source); retire it with the ~Stage loop. CarTextureCache (unk_45e480.h) is still a third view of
  TextureCacheState, and unk_45e480.h's `class ModelFile` / ModelFilePart / StModelFile (unk_40c9b0.h) are further views of ModelFile / ModelObject: not touched (their TUs build the Car and Stage constructors).
- fakematch: `PropPoint() {}` is `__forceinline` in unk_416f30.h (dated comment): with the full Stage in the TU VC6 otherwise calls PropPoint::PropPoint() out of line for StageProp::b in Load (1287 bytes / 674 differing); no natural spelling found. `Reserve(ptrs13b8, 256)` keeps the old forceinline helper (member `.reserve(256)` directly is 23 bytes bigger).
- Reactors: LoadConfig flipped once (the three declarations in the partial Stage; removed, see above); winmain FUN_004a2440, LoadSlot, SnowFall, SunFactor, CheckTriangles unchanged. No residue declarations added.
- Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 / 0 definite; relocset 6; ehcheck 5 definite functions (EH per file unchanged); phantoms 811 -> 799 (the removed rows: PropStage's three methods, AnimalPart::SetColour, MeshSetLoader::Load, StTexCache / BmfTextures methods now real TextureCacheState; no new finding). Stage::FUN_00417540 2334 / 1802, ModelFile::ReadBatch 969 / 455, Stage::Stage 8646 / 4904 as before.

## Iteration 228 (phantoms: unk_45ad10, unk_4856e0, unk_4b8b10) (2026-12-15)

- Rung 0c on the three TUs (std::string rows skipped: LapString::Split / AppendFill, LapText::Tidy / Grow / Eos / Append, DefStr::Tidy / AssignCall / Grow / Eos; protected std::vector helper rows skipped: ChunkVec::Insert / Ucopy / Ufill / Destroy / SizeCall). Per-function results identical before/after (match.py 12/12 with UpdateWheelContact 1138 / 235 and PlaceAt 3614 / 749 as before; 123/123 with PointsScreen NONMATCHING as before; 14/14 untouched); ehcheck unchanged (0 definite in all three).
- Done: src/unk_45ad10.cpp `W5_Body` retired (old text in `#if 0`): PhysicsStep works on the real `CarBody* b = this->body` (position / local.m / vel / force / torque / centre / src14c; Integrate 0x41c010, FUN_0041c540, UpdateDerived 0x41c390, Damp 0x41c220, FUN_0041ca70 / FUN_0041ef60), exact first try; W5_Dot takes a `const float*` row. Remaining puns in PhysicsStep, all from header types: `((int*)&b->src14c)[i]` (Car::blk1498.saved is int[4], Quat is float: saved must be float or a Quat) and `*(RawMatrix*)b->local.m` (RawMatrix vs SceneTransform: one matrix class). `W7_Wheel::Reset` (unused declaration; PlaceAt resets the real Car::wheel[i]) retired. src/unk_4856e0.cpp `CaretDrawer` / `NameMenuGame` retired: `DAT_0056b0c8->GetSlotMenu()->DrawCaret(.., rowColor)` (SlotMenu::DrawCaret 0x450a70, include/unk_44ea60.h now included), 123/123 same.
- Reverted (would change bytes): `W7_Body::ClearForces` -> `this->body->Reset()` (CarBody::Reset 0x41be00): PlaceAt 3614 -> 3589 bytes / 749 -> 2488 differing, so the call must keep the local `body` (W7_Body view) loaded earlier; `W4_Vec3::operator-` -> real `Vec3::operator-`: Car::Update 795 -> 800 bytes, the Vec3 result adds an EH frame (the original's temporary is ctor-free); `RfDir::Scale` -> `Vec3::operator*(float)` in MeshModel::Refresh: 479 -> 557 bytes, same EH frame (original has none).
- Left, with the change each needs:
  - unk_45ad10.cpp W6_Query::Trace / Surface (SweepQuery::Cast 0x418b90, TriCollector::ContactList 0x419be0): Car::vec1464 / vec1430 are `CarTrace` (unk_45e480.h, a third view of the TriCollector layout); CarTrace must be TriCollector (or derive from it, with Cast as a member: SweepQuery is a second view of the same layout) so the five calls need no `(W6_Query*)` cast. W7_Stage::Collect (0x4114c0 is RaceScene::CollectNearPoint, unk_411170.h; Car::stageRef.stage is `Stage*`): Stage needs the member (or Stage / RaceScene one class). CarBody::FUN_0041ca70 / FUN_0041ef60 in unk_41b9e0.h are themselves declarations of ColBody::Collide / RespBody::Respond (comments say so): the owning class names ColBody / RespBody must become CarBody members.
  - unk_4856e0.cpp MouseView::GetPosition / SetPosition and MouseHud (0x4243c0 free function GetMousePosition, 0x4b6d00): T_56b0c0 (rallytrophy.h) needs `HudPoint* GetPosition()` / `void SetPosition(Vec2*)` (MouseInput in unk_481390.h is a third view); then every `(MouseInput*)DAT_0056b0c0` / `(MouseView*)` / `(MouseHud*)` cast goes.
  - unk_4b8b10.cpp: nothing changeable here (RfDir::Scale needs a ctor-free Vec3 result; vector / string rows skipped above).
- Merge review (iteration 228): all three accepted (diffs scanned for raw offsets and view-to-real `this` casts: none).
  PropStage retired honestly (Load/Reset/NearSphere are Stage members in stage.h, MeshSet::owner is ModelObject*), MSModelFile and
  ModelBlob are ModelFile, one TextureCacheState (include/texture_cache.h), PhysicsStep on the real CarBody; phantoms 811 -> 791.
  Steering kept, tagged: `(List<Sprite*>*)&list98` in Stage::Load (retire with Stage::list98 typed and ~Stage's loop in
  unk_40c790.cpp — next round), `__forceinline PropPoint() {}`. Near misses unchanged (NearestCheckpoint 8, StageGrid::Build 12,
  ReplayFiles::Load 27); their real-type leads (TimedLists::d for checkpoints, StageGrid as a Stage view) are recorded. New lead
  from w3: the real Vec3 operator- / operator*(float) at call sites where the original has NO EH frame give an extra EH frame —
  check whether the original's Vec3 dtor is trivial (no user-declared dtor) while the out-of-line operators stay; that would be
  a class-level change measured like iteration 227's operator= switch.

## Iteration 229 (Vec3 destructor) (2026-12-15)

- Question (iteration-228 merge review): is the original's `~Vec3() {}` real, given that the real operators in Car::Update (W4_Vec3) and
  MeshModel::Refresh (RfDir) gave an extra EH frame? Answer: yes, the destructor is real; nothing landed. Tables and probes:
  analysis/leads/vec3_dtor_229.md.
- Switch pass: vec3.h with `~Vec3() {}` replaced by a same-shape unused member, all 148 TUs that include vec3.h compiled once, per-function
  objcmp against the iteration-228 objects. 88 TUs identical; 146 exact functions in 60 TUs need the destructor (130 structural: EH frames,
  unwind states, return-value flag, atexit thunks; 16 same-length: state numbers, one `+=` operand order, the LoadConfig / SceneNode count
  reactors); 32 NONMATCHING get worse, none better (Sky::Update 786 -> 1044, SweepQuery::Cast 1626 -> 1839). No exact function needs it absent.
- Original-side evidence: the out-of-line operators (0x419f00, 0x414330, 0x40b0c0, 0x4203b0, 0x420430, 0x4203e0, 0x4b5850) carry the
  return-value flag (`push ecx; mov [esp], 0`), which VC6 emits only for a class with a destructor (10 / 7 bytes shorter without it); all 349
  Vec3-destructor unwind states of the 96 exact EH functions exist in the original (343 `lea ecx; jmp 0x402c90`, 6 `eh vector destructor
  iterator` with element size 12 and destructor 0x402c90); the static Vec3-typed globals are atexit-registered.
- The contradiction is the form, not the class: a temporary consumed in its own full expression with no call in range gets no state (Car::Update with
  `ctrl2 = body->vel - ctrl2;` in its body is exact with today's header); a temporary inside a `__forceinline` helper (W4_SubBits: 800 bytes) or a
  named local live across a call (Refresh `Vec3 s`: 529) keeps a frame. Refresh written on Vec3 (`position = posA * iw; position += posB * w;` ...,
  no RfDir / RfPod / volatile) is 479 = 479 bytes, 8 differing (first `+=` fadd operand order), no frame.
- Recommendation: keep the destructor (and operator=). Retire the 3-float POD stand-ins per site with in-body temporaries: W4_Vec3::operator- now
  (measured exact), RfDir with the order fix; the other 16 phantom rows naming a Vec3 operator (UV3, AnimDir, V3Diff x2, V3D, P3, PVm, H_Vec,
  SubThis, MulThis, V3Sub, S414Vec3, TrkVec, FrVec, PV, PS) each need a probe; unk_49fee0's SubPod note (EH map exact only with a plain result) is
  the site to check for a call inside the temporary's range.
- 148 scripted TU compiles + 15 single-TU probes; no full match run; no source change; src/ and include/ identical to the main repo.

## Iteration 229 (Stage views) (2026-12-15)

- ~45 single-file compiles, 1 full run. Result: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 / 0 definite; relocset 6; ehcheck 5 definite functions; phantoms 791 -> 788 (rows gone: StSample::~StSample, StCell::StCell, StCell::~StCell; StPtrVecIns::Ins / StEntryVec::Ins moved to include/unk_40c280.h, same two rows; no new finding). Stage::Stage 8646 / 4904, FillCells 2349 / 1693, StageGrid::Build 1716 / 12, LoadEffect, SceneSetup::FUN_004137c0, FUN_00417540 unchanged. No reactor flipped (the full run covers FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles); no residue declarations added.
- Done: `StSample` is `SampleHolder` (include/unk_40c280.h; Stage::samples*, Stage::SoundForRoll, src/unk_416240.cpp; old struct in `#if 0`). `StCell` is `StageLoader` (include/unk_40c280.h): the cell's origin is its `StageHead` base (x, y, z; the empty ~StageHead is the EH state 0 as before), `lists` is the `TimedLists` member (was `StageVecs5 base`, same ctor/dtor 0x40b8d0 / 0x40b930), `entries` / `colModels` are the vectors at 0x60 / 0x80 (StEntryVec / StPtrVecIns moved with them: the out-of-line insert 0x4bc680). StageLoader::StageLoader / ~StageLoader still MATCH. `new StageLoader[cells]` in Stage::Stage and Stage::Cell / CollectHandles / FillCells use it; old struct in `#if 0` (stage.h, src/unk_40c790.cpp). Stage::Stage unchanged (8646 / 4904).
- BLOCKED, `Stage::list98` as `List<Sprite*>` (the tagged `(List<Sprite*>*)&list98` cast in Stage::Load stays). Probes: (a) `List<Sprite*> list98` + loop on m_head + RemoveNodeDelete member: ~Stage 1974 bytes (the original's list dtor is NOT RemoveAll: it calls the out-of-line RemoveNode 0x414490 per head node, then frees the recycled nodes through a Node scalar deleting destructor call, `push 1; call 0x49ada0`, where List<T> frees them with inline `operator delete`); (b) an explicit `template<> List<Sprite*>::~List()` with the RemoveNode loop: 1977 bytes, `ebp` saved earlier (inlining changes), not exact; a Node() constructor added to List<T>::Node: no change; (c) `ObjectList<Sprite*> list98` (include/sound.h: out-of-line RemoveNode, Node() ctor) makes ~Stage EXACT (1975 bytes) with the `while (list98.m_head) list98.RemoveNodeDelete(...)` loop (RemoveNodeDelete declared on the class, 0x4144e0). But ModelFile (include/unk_4af950.h) takes `List<Sprite*>*`, and moving its materials to `ObjectList<Sprite*>*` breaks ModelFile::ReadMaterial 0x4b0180 (1478 bytes, 384 differing vs 1626; with `materials->AddTail(result)` 1418 / 474): the Node() constructor adds the new-expression's EH frame and the inline budget shifts, while the original's inline `new Node` has no ctor. So the original has one list with a ctor-free Node (ModelFile) and a dtor shaped like ObjectList's (Stage): neither List<T> nor ObjectList<T>. Lead: a common list template with ctor-free Node and the RemoveNode-loop dtor (CarList in unk_45e480.h and S414List 0x4144e0 are more views of it); then list98 / listac / listc0 become that type, StModelFile the real ModelFile and the three casts go. Not attempted here: unk_4af230.cpp, sound.h and rallytrophy.h's List are shared with matched TUs.
- Left as views, with the change each needs: `signs` / `partObjs` as real `std::vector<StSign*>` / `<StSceneObj*>`: probe (partObjs only) ~Stage 1956 bytes vs 1975, the original's vector dtor calls `_Destroy` out of line (0x403130, StVecD::Destroy); the VECT casts stay until the vector's `_Destroy` can be out of line on a real vector (a class-level change: the pointer `_Destroy` overload is inline in our STL). `StModelFile` (see list98). `StModelCache` = ModelCacheState (include/unk_4ade80.h) / CarModelCache (unk_45e480.h) / unk_4ade40.h's CarModelCache: three views of 0x4ade40 / 0x4ade80, ModelCacheState has no constructor declaration and Preload takes a by-value vector<ModelObject*>; needs unk_4ade40.cpp. `StColModel` is `ColHolder` (include/unk_419f00.h, ctor 0x41b7f0): the 0x41b9e0 `Update` is `BodyAttachRef::Update` (src/unk_41b7f0.cpp), `ColHolder::p` is the `tree` (`p->BuildTree(0x10)` = StColTree::Build 0x41b730); needs `ColHolder::Update` and BodyAttachRef retired in CarBody's header (not mine this round); `SBodyAttach` (vector<SBodyAttach*> colModels at 0x154) is ColHolder for the same reason.
- Step 3 (StageGrid into Stage members) not attempted (budget): StageGrid::Build / FillCells touch Stage's raw tail (checkpointCount at 0xa04, arra08 at 0xa08, the .npf records at 0x24c8) and CellLists / GridCell views; the cell type is now StageLoader, so the first part (`cells` as `StageLoader*`, `BYTE* cells` + `* 0xb0` arithmetic) is a plain retype once StageGrid becomes a Stage member set.

## Iteration 229 (phantoms: unk_4563e0, unk_427600, unk_4581f0) (2026-12-15)

- Rung 0c on the three TUs. Per-function results identical before/after (match.py: 21/21 with FUN_00456b10 NONMATCHING as before; 11/11; 4/4 with CollectNearbyGeometry NONMATCHING as before); ehcheck unchanged (0 definite in all three).
- Done: src/unk_4563e0.cpp `G1_Car` / `G1_Body` retired (old text in `#if 0`): SetTarget / PlaceCamera / SelectView / UpdateFollowCamera / UpdateZone use `target->SetCockpitView(..)` (Car::SetCockpitView 0x4691e0) and `CarBody* body = target->body` (position is SceneNode::position); exact first try. src/unk_427600.cpp `H2c_UIRect` now derives from the real UIRect (include/unk_450ee0.h), so GetTopLeft / GetBottomRight 0x4243d0 / 0x4243f0 are the real members (view fields and the two getter declarations in `#if 0`). src/unk_4581f0.cpp ApplyCarCollisions: `CarBody* body = this->body; body->FUN_0041fc60(this, v->stage); body->Integrate();` (M2_Body's two declarations in `#if 0`).
- Skipped (as instructed): H2c_String::Tidy / Assign (std::string stand-in), H2c_Vector::insert (protected vector helper).
- Left, with the change each needs (headers not edited):
  - unk_427600.h GameScreen11A4::Slot3 (0x4414c0, empty shared function): remove the declaration and the vtable slot must come from a shared empty-slot definition (TrackSelectMenu::Slot3 is the only definition), a header decision for MenuScreen's vtable.
  - unk_427600.cpp H2c_UIRect::SetTopLeft / SetBottomRight (0x4295c0 / 0x4295d0, defined as H3a_Rect in src/unk_4295c0.cpp): UIRect (unk_450ee0.h) needs `SetTopLeft(Corner)` / `SetBottomRight(Corner)` taking a by-value corner with copy ctor and empty dtor (H2c_Corner); then H2c_UIRect goes. H2c_Items::Get (0x4242f0, PtrArray::At, a std::vector operator[] view; items is std::vector<UIRect*>): left with the vector helpers, it needs vector<UIRect*>::operator[] out of line.
  - unk_4563e0.cpp G1_Stage::FindZone (0x414870 is ZoneStage::FindZone, unk_414750.h; ViewManager::stage is Stage*, zone / prevZone are void*): Stage needs `FindZone(const float*)` returning ZoneInfo* and ViewManager::zone / prevZone typed ZoneInfo* (G1_Zone's +0x130 value is a field of it). G2_Grid::CollectNear (RaceScene::CollectInSphere 0x411520) and the same for M2_Stage::Collect in unk_4581f0.cpp (RaceScene::CollectNearPoint 0x4114c0): Stage needs both members (Stage / RaceScene one class, or Stage derived). G2_Trace::Erase / Cast (PlayerVector::Erase 0x484380, SweepQuery::Cast 0x418b90): ViewManager::buffer is ViewTrace (a view of the TriCollector / CarTrace layout, +0x14 box, +0x2c sphere, +0x30 limit); it must be the TriCollector / SweepQuery class like Car::vec1464 (same lead as iteration 228's W6_Query). G2_Matrix::Concat (SceneTransform::Multiply 0x4b55e0): MirrorView's view matrix (unk20..unk90, the camera matrix at +0x20) must be a `SceneTransform` member; FUN_00456b10 reaches it through the G2_View `this` view (`#define V ((G2_View*)this)`), so it also needs the camera-step view retyped onto ViewManager.
  - unk_4581f0.cpp M2_Body::FUN_0041d7d0 (CarBody::FUN_0041d7d0 exists): CollideWithCar and CollectNearbyGeometry read the box at body+0x234 as M2_Box (lo / hi), but CarBody has it as an opaque BodyAttach*; the header must give that member the box type (lo / hi at +4 / +0x10), then M2_Body and M2_Car's body go; likewise M2_Query -> CarTrace (min/max, sphere pointer, mode) and hits / applied / stage -> Car::stageRef members.
- Merge review (iteration 229): all three accepted (diffs scanned for raw offsets / view-to-real casts: none). Vec3 keeps its
  user-declared empty dtor (analysis/leads/vec3_dtor_229.md: the original's out-of-line operators carry the return-value flag, all
  349 Vec3 dtor unwind states exist in the original). The EH-frame difference at stand-in sites is the temporary's placement: an
  in-body full-expression temporary with no call while alive gets no state; a __forceinline helper or a named local does. Next:
  retire the 3-float stand-ins (W4_Vec3::operator- is measured exact in-body; RfDir/RfPod need the `+=` fadd order; ~16 more
  phantom rows to probe one by one; SubPod in unk_49fee0 first). StSample = SampleHolder, StCell = StageLoader landed;
  Stage::list98 blocked (the original's list = constructor-free Node + ObjectList-shaped dtor: one shared template lead).

## Iteration 230 (Vec3 stand-ins A) (2026-12-15)

- Files: src/unk_45ad10.cpp, unk_49fee0.cpp, unk_4b8b10.cpp, unk_416f30.cpp, unk_41b9e0.cpp. ~25 single-file compiles, 1 full run. Old text of every retired stand-in is in `#if 0` under a dated line.
- unk_45ad10: Car::Update writes `ctrl2 = body->vel - ctrl2;` in its body; W4_SubBits and W4_Vec3::operator- retired (exact, ehcheck identical). W4_Vec3 stays for its other uses (Zero / Set / SetBits / `-=` / EndFrame's `t`, W4_Shadow::pos).
- unk_49fee0: SubThis/SubPod and MulThis/MulPod retired. FUN_004a0420: `Vec3 rs = (const Vec3&)obstacles[i].unk0 - car->body->position;` and `dir = (const Vec3&)unkd4 * (const SceneTransform&)rot;` (Vec3Slot / RotMatrix are the header stand-ins of Vec3 / SceneTransform, the casts bridge them until the headers retire them; the Vec3 operator* takes a SceneTransform). SubPod question answered: in the loop no call happens while `rs` is alive (only p's empty ctor before it, then plain float code), and even as a named loop-local Vec3 the function stays exact with an identical EH map; the 2026-11-04 note ("exact because Sub returns a plain struct") described an earlier state of ScanObstacles, which uses the Vec3 operators itself today and is unaffected. The `up` Vec3 + `rot.Set` (RawMatrix::FromAxisAngle 0x4b5760) stand-in RotMatrix stays: needs include/ (SceneTransform has no FromAxisAngle; RawMatrix does).
- unk_4b8b10: RfDir/RfPod kept. In-body Vec3 form is 479 = 479 with 8 differing (the first `+=` emits `fld [eax]; fadd [ecx]`, original `fld [ecx]; fadd [eax]`). Not found: SceneVertex* local (477 / 345), `Vec3&` local (480), dirty store moved (8 / 54), iw inline, `* d->weight` (468 / 416), `position = position + t` (534). Dated line in the source lists them.
- unk_416f30: AnimDir retired: FUN_00417540 `(Vec3&)a += (const Vec3&)DIR * k;` (Vec3 is the real class; AVec / AnimVec remain the member stand-ins). Unchanged NONMATCHING (2334 / 1802). Retiring AVec itself (Length sum order, operator*= as `k * x`) not attempted.
- unk_41b9e0: PV / PVm were unused declarations; retired (no function changed).

## Iteration 230 (Vec3 stand-ins B) (2026-12-15)

- ~35 single-file compiles, 1 full run: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 / 0 definite; relocset 6; ehcheck 4 definite functions (was 5: ColModel 0x41a890 state 8 resolved); phantoms 783 -> 776 definite. Seven files, src only.
- Retired (old lines kept in `#if 0` under dated pointer lines): V3Diff (unk_4182e0: declared, never used; unk_418760: TriCollector::Contact / ContactList now `s += *(Vec3*)pos - cp;`, exact, the `tmp` locals gone; SweepQuery::Cast still 2050/2054, 1626 differing); V3D / DV3 (unk_419f00: both sites write `X87Cross(n, &((const Vec3&)(p1 - p0)).x, &((const Vec3&)(p2 - p0)).x);`: the right argument runs first and lives across the second operator call, which is state 8 of 0x41a890 at the e2 slot; the left temporary has no state; exact, and the iteration-219 ehcheck finding is gone; 0x419f30 NONMATCHING unchanged 2380/2386, 761); H_Vec::operator- (unk_452b20: the two A / B / dir2 groups in Car::UpdateVisuals are Vec3, dir2 a Vec3 local; all 12 exact first try, ehcheck 6/6); V3D tmp / V3Sub (unk_4b9d30: `Vec3 r = *(Vec3*)&w - *(Vec3*)cam->pos;` needs `#include "vec3.h"`; ShadowUpdater::Update stays NONMATCHING, 1723 bytes as before, differing 1096 -> 945); TrkVec (unk_414870: `Vec3 pos(*(Vec3*)&body->m[12]); Vec3 d = pos - *(Vec3*)p[i].pos;` exact; the three-float constructor gives fld/fstp, 32 bytes off; Stage::NearestCheckpoint still 478/8); FrVec::operator- (unk_4ba5f0: TestSphereMargin uses `Vec3 pt(b->c)` and Vec3 dv, exact; `Vec3 pt(x, y, z)` is 19 bytes off; FrVec stays for its other uses, without the operator).
- Rule confirmed: a Vec3 result handed on as `&((const Vec3&)(a - b)).x` is an in-body temporary (no state unless another call runs while it lives), and Vec3 copy-construction from a Vec3 view copies as ints (mov) like the original, where the (x, y, z) constructor copies through the x87.

## Iteration 230 (one list template) (2026-12-15)

- Question (iteration 229): one template shape for List<T> / ObjectList<T> that makes ~Stage exact with Stage::list98 (and listac /
  listc0) as List<Sprite*> and keeps every other list user. Answer: none found; nothing landed (src/ and include/ identical to the
  main repo). Measurements and the call-target table: analysis/leads/list_template_230.md. ~60 single-TU compiles, no full run.
- Evidence: AddTail 0x4aecf0 is exact (no EH frame) as an inline member with `Node() { next = prev = 0; data = 0; }` + `~Node() {}`;
  RemoveNode is never an inline candidate in the original (RemoveSource 0x499ec0 expands Find twice but calls 0x414490); the
  destructor's unlink is an inline candidate (0x49ad30, ~RenderPluginLoader 0x4bbe20, ~Car expand it; ~Stage / ~T_56b0b0 call the
  folded copy 0x414490). 0x4144e0 is List<Sprite*>::RemoveNodeDelete (Sprite dtor 0x4a86d0, inline unlink).
- Best shape (H6b: inline AddTail / Find / Remove, Node ctor + dtor, dtor `while (m_head) Remove(m_head)`, RemoveNode and
  RemoveNodeDelete declared only): sound.cpp 48/48 with ObjectList retired (~T_56b0b0, RemoveSource, 0x49ad30, 0x49ada0), unk_4bbdf0
  7/7, Car TU unchanged; but ~Stage 1977 / 1975 (list98's free loop expands `delete node` where the original calls ??_G 0x49ada0),
  Reload 0x4ae1f0 847 / 699 (both AddTail calls expand), ReadMaterial needs raw operator new in its in-place expansion, and
  FUN_004a2440 flips (declaration count). Nine destructor variants for ~Stage (helpers, nesting, type split) give 1977 / 1971 /
  2004 / 2044 / 2052, never the original's "inline, inline, out of line" free loops.
- Lead: both remaining misses are inline-budget outcomes in functions full of declared-only stand-ins (non-candidates where the
  original has refused candidates); make ~Stage's vectors real (iteration-229 `_Destroy` lead) and Reload's PopHead / CacheBatch
  views real first, then re-measure H6b. The tagged `(List<Sprite*>*)&list98` cast in Stage::Load stays.
- Merge review (iteration 230): w1 and w2 accepted; w3 (list template) landed only its lead (analysis/leads/list_template_230.md:
  best shape H6b misses ~Stage by 2 and ModelCacheState::Reload; both look like inline-budget effects of declared-only stand-ins
  nearby — make ~Stage's vectors real and Reload's PopHeadB/PopHeadC/CacheBatch stand-ins real first). The stand-in retirement
  leaves casts at the use sites where the MEMBER is still untyped: `(const Vec3&)obstacles[i].unk0`, `(const Vec3&)unkd4`,
  `(const SceneTransform&)rot` (unk_49fee0), `(const Vec3&)DIR` (unk_416f30, AVec/AnimVec), `*(Vec3*)pos`/`p[i].pos`/
  `&body->m[12]`/`cam->pos`/`&w` (unk_418760, unk_414870, unk_4b9d30). Accepted: each is now a pointer to a member that should be
  typed Vec3 — next header round: retype those members (Vec3Slot, AVec/AnimVec, float pos[3] fields, RotMatrix -> SceneTransform
  with FromAxisAngle) and drop the casts. The `(obj + 0xb4)` / `(cam + 12)` raw offsets predate this round. ehcheck 5 -> 4
  (0x41a890 state 8 fixed by the in-body cross-product temporaries). RfDir/RfPod stay (8 bytes, one fadd order).

## Iteration 231 (Vec3 members typed) (2026-12-15)

- Files: include/unk_481390.h, unk_46c2c0.h, unk_4b9d30.h, unk_414750.h, unk_418570.h; src/unk_49fee0.cpp, unk_49b8e0.cpp, unk_4b5360.cpp, unk_4b9d30.cpp, unk_414870.cpp, unk_418760.cpp, unk_416f30.cpp (dated pointer lines only). ~45 single-file compiles, 2 full runs (baseline + final).
- Landed (every changed TU keeps its per-function results; reactors FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles measured after each header step, all exact):
  - Obstacle::unk0 and AIDriver::unkd4 are `Vec3` members (unk_481390.h includes vec3.h before Obstacle; the later include is the same guarded file). Casts dropped in unk_49fee0.cpp (`obstacles[i].unk0 - ..`, `Vec3 axis(unkd4)`, `unkd4 * rot`, `ob->unk0 - own->position`) and unk_49b8e0.cpp (`SetV(unkd4, ..)`, `unkd4.y = 0`, `position + unkd4`). The other Vec3Slot members stay (Spline member, no Vec3 copy semantics yet).
  - RotMatrix retired (old text in `#if 0`): 0x4b5760 is RawMatrix::FromAxisAngle (same address as the rotation set), so AIDriver::FUN_004a0420 has `RawMatrix rot; rot.FromAxisAngle(up, ..)` and `unkd4 * rot`. RawMatrix now derives from SceneTransform (which owns the floats), so no cast reaches Vec3::operator*(const SceneTransform&). Making RawMatrix a typedef of SceneTransform (the full merge, FromAxisAngle / FromEuler / SetIdentity / Multiply moved onto SceneTransform) flips FUN_004a2440, LoadSlot, SnowFall and LoadConfig at once (symbol count of the merged types, only that header pair flips them); not kept, the base-class form leaves all six reactors exact. The merge needs a residue plan (analysis/NOTES.md iteration 199 table).
  - ShadowBody::pos is a `Vec3` (unk_4b9d30.h now includes vec3.h); V3E (w, av) retired to Vec3; `Vec3 r = w - cam->pos;`, `&body->pos.x`, `cam->pos.x/.z/.y`. ShadowUpdater::Update unchanged (NONMATCHING 1723 / 945 differing).
  - TrackBody::m is a SceneTransform (`Vec3 pos(body->m.translation());`, `memcpy(&tp, &o->body->m, 0x40)`); AddPoint exact as before.
  - TriCollector::Contact / ContactList take `Vec3* pos` (no callers in src; declaration in unk_418570.h): all `*(ScenePoint*)pos` / `*(Vec3*)pos` casts gone, `TriClosest4b(&pos->x, ..)`. Only those two functions edited in unk_418760.cpp (not Closest).
- Not landed, with what moved:
  - AVec / AnimVec (unk_416f30.cpp): `struct AVec : Vec3` (members pos / vec1384 / dir as Vec3, `-=` / `+=` from Vec3, only `*=` and the Length sum order kept) drops the `(const Vec3&)DIR` casts but FUN_00417540 goes 2334 -> 2339 bytes, 1802 -> 1829 differing (suspected: Vec3's user operator= against AVec's implicit int copy; not isolated). Reverted, dated line at AVec. The record casts `*(AVec*)&r[3]` need E24 typed as Vec3 members first.
  - TrackPoint::pos as Vec3 (or TrackPoint as SceneTransform + distance + index): drops `*(Vec3*)p[i].pos` (AddPoint stays exact) but Stage::NearestCheckpoint 0x414dc0 (static `def` TrackPoint) goes 478 -> 488 bytes, 8 -> 251 differing: a member with a constructor changes the static initialisation; the original's TrackPoint has plain floats. Reverted, dated line in unk_414750.h. The cast `*(Vec3*)p[i].pos` stays at that one site.
- Results: full run MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0, per-function lines identical to the iteration-230 baseline; reloccheck 105 / 0 definite; relocset 6; ehcheck 4 definite; phantoms 771 -> 770 (RotMatrix). Every `//` line of the previous versions of the changed files is present. Still cast at their use sites because the member needs a constructor-free or int-copying type: `(const Vec3&)DIR` (AVec), `*(Vec3*)p[i].pos` (TrackPoint), the record views `*(AVec*)&r[3]`.

## Iteration 231 (EH definite) (2026-12-15)

Rung 0b, the four EH-definite functions left after iteration 230 (src only; dated lines at each function).
- BinkVideo::BinkVideo 0x4097a0 (unk_409690.cpp): states 0/16/19 jump to 0x430720, the out-of-line std::string destructor (folded; its
  marker is ??1MenuLabel). The local stand-in was named `CStr`, so its funclet symbol ??1CStr resolved to the real CStr 0x4bc8b0 (a char*
  wrapper). Renamed VidString, destructor declared out of line (alternatename to the basic_string dtor): exact, ehcheck identical. The real
  `throw std::logic_error(std::string(...))` is 2300 vs 2203 bytes (first string expands _Eos, the original calls 0x402960), not kept.
- TriCollector::Closest 0x4193a0 (unk_418760.cpp): the state-4 local has no reader, so VC6 gives it a frame slot by symbol-table order:
  the slot depends on the variable's NAME, bytes do not (unused/tmp/c -0x28, a/best -0x20, zz/hitPt -0x48, n/normal -0x50, ...; `p` and
  `hit3` give -0xc, the original's). Renamed `p` (fakematch-tagged, old line in `#if 0`). Block scope / reference-bound temporary / other
  sizes move the slot elsewhere (-0x7c, -0x50, -0x20, -0x2c). General: an unreferenced destructible local's [ebp-X] in the unwind map is
  name-steered; try names before layout.
- Config::Validate 0x4079c0 (state 11, parent 0, no cleanup) and Game::CreateTextRenderers 0x430cf0 (states 5..10, parent -1, no cleanup):
  the only no-cleanup unwind entries outside try blocks in the whole binary. Cause (scratch compiles, not kept): an EH construct in code
  VC6 removes as dead (`if (0) { g = new T(1); }`, a `new` after a `return`, a dead call with a std::string temporary) leaves one entry with
  the enclosing state as parent, no action and no state store. Probe: an `if (0)` block with six `new WrappedGlyphFont(...)` after the
  `if (!bigText)` block makes CreateTextRenderers EH-identical with all bytes exact. Not landed in either function: the dead statements'
  text is unknown (only five font pointers, no other font name in the exe) and invented dead code is not source. In Validate the dead
  construct likely also spent the inline budget the two `m_entries.size()` fakematch calls stand in for (dead code does move the budget:
  the size() pair moved after the throw gives 705 bytes); `return 0;`, `push_back(0)` after the throw make no state.
- CreateTextRenderers: GameFont retired for the real WrappedGlyphFont (include/unk_4acd60.h now included by unk_4303e0.cpp; 50/50 with
  FUN_00433bc0 1844/1297 as before); its phantom ctor row is gone (offsets the new VidString::~VidString std::string row). Header lead:
  Game's five font members (include/unk_4303e0.h, bigText .. text at 0x1390b8..0x1390c8) are WrappedGlyphFont*; TextRenderer
  (include/unk_481390.h) is a view of it (GetWidth 0x4aa430, Print 0x4a97a0, Printf 0x4a9740, DrawNameTag 0x4a9b00, color at 0x120).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6; ehcheck
  500 identical / 2 definite (was 4: Validate and CreateTextRenderers left, cause recorded); phantoms 771 definite (unchanged). Every `//`
  line of the main repo's versions of the four files present verbatim. ~45 single-file compiles + scratch compiles, 1 full run.
- Merge review (iteration 231): both accepted. Tags added at merge: `RawMatrix : SceneTransform` (unk_46c2c0.h) is steering — the
  two are one class; the typedef flips four reactors — and VidString (unk_409690.cpp) is a std::string stand-in; both now carry
  fakematch: lines. TriCollector::Closest's local renamed `p` for its frame slot (tagged by w2). Research finding (w2): Config::Validate
  and Game::CreateTextRenderers hold the binary's only no-cleanup unwind entries outside try blocks; VC6 makes exactly those from EH
  constructs in code it removes as dead (`if (0) { new T(...); }`), so the original source had dead code there. Not landed: the
  dead statements' text is unknown, and invented dead code is not source. Next header job: Game's five font members as
  WrappedGlyphFont* (TextRenderer in unk_481390.h is a view of it).

## Iteration 232 (real reactor residues) (2026-12-15)

- Files: include/unk_43a390.h, unk_44b930.h, unk_43d770.h, unk_445e80.h, unk_439170.h, unk_43f9e0.h, unk_43c590.h, unk_441370.h,
  scene_object.h, unk_46c2c0.h, unk_41b9e0.h, unk_40a7b0.h; src/unk_439170.cpp, unk_441370.cpp, unk_445e80.cpp (FUN_00438c40 calls are
  AdjustValue), unk_4b5360.cpp, unk_452b20.cpp, unk_45e480.cpp, unk_45ad10.cpp (RawMatrix users). ~100 single-file compiles (k-probes in a
  scratch copy, never kept), 2 full runs (baseline + final).
- Weight model confirmed: a member function prototype is 1 + its parameter count (HitTest(Pair, int, int) = 4: removing the four HitTest
  lines needs +16 typedefs to come back). FUN_004a2440's exact offsets from the iteration-231 state: {0..6, 8}; 7 and 48..63 are not exact
  (9..47 not probed).
- (1) The MenuScreen-method phantoms of the screen headers winmain.cpp includes are gone (in `#if 0` under dated lines): HitTest x4
  (Screen1378, ReplayMenu, PlayerNameMenu, ServiceMenu), DeleteItemRects x6 (+ RaceOptionsMenu, MenuManager, TrackSelectMenu), AdjustValue /
  FUN_00438c40 x4 (PlayerNameMenu, ServiceMenu, MenuScreenA48, TrackSelectMenu), DrawIconCell (PlayerNameMenu), DrawSelector
  (TrackSelectMenu). Weight 16 + 6 + 20 + 9 + 10 = 61, i.e. +3 mod 64: FUN_004a2440 exact as predicted, no residue declaration needed. All
  302 functions of the 15 TUs that include those headers identical. Calls now resolve to MenuScreen (same addresses).
- (2) RawMatrix is `typedef SceneTransform RawMatrix;` (unk_46c2c0.h; the derived struct in `#if 0`). SceneTransform (scene_object.h) declares
  SetIdentity (inline, RawMatrix's store order; Identity() keeps its own), FromAxisAngle 0x4b5760, FromEuler 0x4b5670 and Multiply(a, b)
  0x4b5540 (next to Multiply(other) 0x4b55e0); src/unk_4b5360.cpp defines SceneTransform::FromEuler / FromAxisAngle (exact). 0x4b5540 stays
  defined as Mat4Local::Multiply (unk_4b9d30.h; Mat4Local and ViewMat are further views of this matrix, a follow-up), so the RawMatrix::Multiply
  phantom row now reads SceneTransform::Multiply. Users: unk_452b20.cpp H_Matrix retired (SceneTransform members/locals, Concat -> Multiply(&x):
  the H_Matrix::Concat phantom is gone); casts dropped in unk_45e480.cpp (`RawMatrix& lm = so->local;`) and unk_45ad10.cpp (`mat14a8 =
  b->local;`, `b->local = mat14a8;`). All functions of those TUs identical.
- (3) PlainMat4 (unk_41b9e0.h, unused) retired. With (2): FUN_004a2440, LoadSlot, SnowFall, SunFactor and CheckTriangles exact; only
  LoadConfig flips (6 bytes). The merge alone flips FUN_004a2440, LoadSlot, SnowFall and LoadConfig (as iteration 231).
- LoadConfig: k-probe on that state, k = 0..12: exact only at +6. Against the iteration-199 table this fits one residue only (48), so its
  exact offsets from there are +6, +16, +19..+21, ... and -3, -5, -7, -10, -11, -12, -14, ... The iteration-219 word split in unk_40a7b0.h
  (U40A7B0Target `int unk04, unk08, unk0c; short unk10, unk12` for `char pad[0x10]`, U40A7B0Owner `short unk4c, unk4e` for `pad1`; no reader,
  chosen for the count) is withdrawn: -5, exact as predicted. The pads are back (old lines kept under dated comments).
- Net: no residue declaration was added. The four iteration-227 HitTest phantoms, RawMatrix's derived shape, PlainMat4 and the word split are
  all gone; the old fakematch lines stay with dated "resolved" lines below them. The configuration is exact as a whole: any later declaration
  change before a reactor still needs its count (table above, NOTES 199).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0, every per-function line identical to the iteration-231 baseline
  (only the two renamed SceneTransform rows); reloccheck 105 findings, 0 definite; relocset 6; ehcheck output identical (2 definite:
  Validate, CreateTextRenderers); phantoms 770 -> 753 definite (-16 screen rows, H_Matrix::Concat; the RawMatrix::Multiply row is now the
  SceneTransform::Multiply row, the only changed text). Every `//` line of the main repo's versions of the changed files is present.
- Left: Mat4Local (unk_4b9d30.h) and ViewMat (unk_47b4c0.h) as SceneTransform (0x4b5540 / 0x472c90 rows); the iteration-224 residues in
  vec3.h (k * v placement) and model_triangle_cache.h (AsVec3) and the iteration-199/200/205/210 member sets are still count choices.

## Iteration 232 (least-tried), 2026-12-15
Rung 3 count of dated attempt lines under each `// NONMATCHING:` note (excluding the reserved files): fewest were
`?SweepSphereEdge@@YADPAM0M0000@Z` 0x4b4090 (src/unk_4b3470.cpp, 8) and `RespBody::Respond` 0x41ef60
(src/unk_41b9e0.cpp, 9). Both were already heavily probed (hundreds of compiles; the dated-line count undercounts).
Budget used: 4 compiles, no gain, both still NONMATCHING (77 and 2692 differing bytes). Tried: SweepSphereEdge e/w subtracts
interleaved after both copies (1037 bytes) and constructor forms (1028); Respond hidden-return Vec3 kept as a by-value copy
or copied before the adds (3329/3339 bytes, both worse). Next count candidates: 0x4a97f0/0x433bc0 etc. at 11 lines.
Note for the counter: attempts per note are better counted by "compiles" than dated lines.
- Merge review (iteration 232): both accepted. w1 retired the bad residues without adding any: all MenuScreen-method phantoms in
  winmain.cpp's screen headers (weight 61 = +3 mod 64, FUN_004a2440 stays exact), RawMatrix = SceneTransform (typedef), PlainMat4,
  and the unk_40a7b0.h word split (back to `char pad`, LoadConfig exact at -5). Note: LoadConfig's tie now rests on the plain pad
  form — the neutral spelling of unknown bytes, not a chosen residue; a future real typing of those words must re-settle it.
  Weight model confirmed: a member-function prototype adds 1 + its parameter count. Open: Mat4Local (0x4b5540) and ViewMat as
  SceneTransform; the older count choices in vec3.h / model_triangle_cache.h / GameView / Car member sets. w2: the dated-attempt-line
  count undercounts effort (SweepSphereEdge: 8 lines, ~330 compiles) — rung 3 should weigh notes' compile counts, not line counts.

## Iteration 233 (query class, fonts, matrices) (2026-12-15)

- Files: include/unk_418570.h, unk_418b90.h, unk_41ca70.h, unk_45e480.h, unk_481390.h, unk_411170.h, unk_4654f0.h, unk_472c90.h,
  scene_object.h, unk_47b4c0.h, unk_46eec0.h, unk_46fdf0.h; src/unk_418760.cpp, unk_41b9e0.cpp, unk_45e480.cpp, unk_45ad10.cpp,
  unk_4563e0.cpp, unk_4581f0.cpp, unk_4654f0.cpp, unk_411170.cpp, unk_416f30.cpp, unk_472c90.cpp, unk_47b4c0.cpp, unk_46fdf0.cpp,
  unk_46eec0.cpp. ~78 single-file compiles (k-probes included, never kept), 2 full runs (baseline + final). Old text in `#if 0` under dated lines.
- (1) One sweep / collision query class, TriCollector (include/unk_418570.h, 0x34 bytes: hits, head, mn / mx, `SceneSphere* sphere` at 0x2c,
  limit at 0x30, inline ctor `limit = 0x11`). Evidence: Cast 0x418b90 and ContactList 0x419be0 are called on Car+0x1430 / +0x1464 and on
  ViewManager+0x220; Walk / Gather / Closest / Contact / ContactList / Cast all read the same fields; Car ctor and ViewManager ctor both
  store 0x11 at +0x30 after the vector. Retired views: SweepQuery (Cast is TriCollector::Cast, the `((TriCollector*)this)` cast gone),
  CarTrace (Car::vec1430 / vec1464), ViewTrace (ViewManager::buffer), W6_Query (5 casts in unk_45ad10.cpp now `vec1464.Cast` /
  `q->ContactList`), G2_Trace (FUN_00456b10), S6Collector (unk_411170.h; its Add 0x418a70 is Gather, S6Item's first word is `TriMesh* mesh`),
  StateQuery (unk_4654f0.h; FUN_00419770 is Contact, its `(float*)&world` cast gone), M2_Query (unk_4581f0.cpp). Tri and CTri are one
  triangle record (Tri has CTri's c / r / n / d / e fields; ColBody::Collide's `(CTri**)q->hits.begin()` casts gone). The vector is
  TriVector (std::vector<Tri*> with out-of-line Erase / Reserve, defined at the end of unk_418760.cpp like IntVector's); Rain's own
  TriVector (unk_472c90.h, vector<CollTri*>) renamed CollTriVector. QuerySphere (unk_472c90.h) is SceneSphere (same members).
  - FUN_00456b10 (NONMATCHING): member-wise `trace->mn[i] = lo.x` stores went 2074 -> 2498 differing; the inline helper
    G2_CopyCorner(float*, const Vec3&) gives the Vec3-copy form back: 2068 (better than 2074). G2_Sphere derives SceneSphere and keeps its
    empty ctor / dtor (the original local's EH state; SceneSphere itself has none in this decomp: a lead for the sphere class).
  - ViewManager ctor: the real `buffer.hits.reserve(0x400)` is 329 bytes vs 355 (VC6 inlines _Construct); the G1_IntVec expansion view
    stays (`((G1_IntVec*)&buffer.hits)->Reserve(0x400)`, the cast it had before).
  - SweepQuery::Cast 1626, Closest / Contact / ContactList, Walk, Gather, PlaceAt 749, ColBody::Collide, Rain::Update unchanged.
- (3) ViewMat (unk_47b4c0.h) and LightView (unk_46eec0.h) are SceneTransform: SceneTransform::SetInverseOf 0x472c90 (src/unk_472c90.cpp),
  ViewMat::Multiply(float*, ViewMat&) calls are SceneTransform::Multiply(a, b) (`&obj->world`, `&DAT_00509640`), LightView::Concat is
  Multiply(&tmp); LensMat / TmpLV / ShadowMat derive SceneTransform; the DAT_ externs and the RenderCaster members are SceneTransform.
  ViewMat::Transform had no caller. Not done: Mat4Local (unk_4b9d30.h) and TraceMat (unk_4bb170.cpp): their SetInverseOf take raw float*
  (ShadowBody::matB, `nf + 0x18`, and `a = &av.x` in ShadowUpdater::Update reads 16 floats from a Vec3 local); 0x4b5540 stays defined as
  Mat4Local::Multiply. Needs ShadowBody::matB typed SceneTransform and the axes matrix of ShadowUpdater::Update as a real local.
- (2) Fonts: not done. Game's members as WrappedGlyphFont* need TextRenderer (unk_481390.h) = WrappedGlyphFont first: ~190 uses of
  lineHeight / SetColorObj / SetColor(ColorArg) 0x4243b0 / SetScale in 6 TUs, DrawNameTag's other signature (ViewPoint*, Player* vs
  Camera*, const char*), color DWORD vs GlyphColor (dtor), loading_replay.h's own TextRenderer copy and TSG_Font / CaptionFont.
- Reactors (k-probes with `typedef int` lines at the file top, scratch only): after the TriCollector headers FUN_004a2440 and LoadConfig
  flipped (LoadSlot, SnowFall, SunFactor, CheckTriangles exact). LoadConfig: exact at +2 / +4 after the S6Collector retirement; FUN_004a2440
  exact at +5 / +6. Settled by real changes only: the ViewMat retirement (unk_47b4c0.h, which winmain / LoadSlot / SunFactor include, plus
  SetInverseOf on SceneTransform, weight 2, in every reactor) made FUN_004a2440 exact and kept the other four, and LoadConfig came back
  exact at the S6Collector-only state (+2 from SetInverseOf, as its probe predicted). A tried S6Pos -> S414Sphere retirement (unk_414330.h
  include) was exact before the SetInverseOf step and off after it, reverted (S6Pos stays; its Near is S414Sphere::Contains 0x414370).
  The configuration is exact as a whole; any later declaration change before a reactor still needs its count.
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; the only per-function change is FUN_00456b10 2074 -> 2068;
  reloccheck 105 findings, 0 definite; relocset 6; ehcheck 500 identical / 2 definite (Validate, CreateTextRenderers, as before);
  phantoms 753 -> 744 definite (SweepQuery-Cast / CarTrace::Reserve / G2_Trace x2 / W6_Query x2 / S6Collector / LightView::Concat /
  ViewMat::Multiply rows gone; three rows only renamed their real class), no new finding. Every `//` line of the main repo's versions
  of the changed files is present.
- Leads: AnimTrace / AnimalTrace (unk_416f30.cpp, unk_417540.h, Stage+0x13b8) is the same query class but its AnimSphere (x, y, z, r) is
  not SceneSphere: needs the one sphere class (SceneSphere, G2_Sphere with ctor / dtor, AnimSphere, S6Pos / S414Sphere). Rain's
  TrackQuery (unk_472c90.h) is TriCollector too (its note: a derived vector type adds EH states to the Rain dtor; check before merging).
  HitVec (Walk) and G1_IntVec (ViewManager ctor) are inline-expansion views of TriVector. ColTri (unk_419f00.h, with dtor) is Tri.
- Merge review (iteration 233): accepted. One query class TriCollector (unk_418570.h) retires eight views and their casts;
  ViewMat/LightView are SceneTransform; reactors settled by these real retirements, no count-only declarations; phantoms 753 -> 744.
  Noted: G2_CopyCorner is an inline helper in a NONMATCHING function (FUN_00456b10 2074 -> 2068) — plain code, recorded as a lever
  use, not steering in an exact function. Fonts (TextRenderer = WrappedGlyphFont, ~190 uses in 6 files) deferred — next header round.
  The `((RaceScene*)this)->CollectInSphere(...)` view cast in Stage::FUN_00417540 (unk_416f30.cpp) predates this round (only the
  collector type changed); it goes when Stage and RaceScene become one class (lead since iteration 228).

## Iteration 234 (Stage = RaceScene) (2026-12-15)

- Evidence that the views are the Stage (ctor 0x40c9b0, layout include/stage.h): every RaceScene offset is a Stage member (0x18 obj18,
  0x88 signs, 0xd4 texCache, 0xf4 modelCache, 0x6ac sky, 0x6b0 the weather effect, 0x9e8 / 0x1374 / 0x13a4 zeroed by Stage::Stage /
  Stage::Reset), and the callers (unk_464ab0, unk_459230, unk_491fb0, the RaceMode files) already called them as Stage:: (the phantom
  rows "declared Stage::X, real RaceScene::X"). TrackOwner (0x9ec obj, 0x9f0 points), ZoneStage (0x7c/0x80 = the vector at 0x78, filled
  with the type-3 camera parts of model 1 in Stage::Stage), StageResetLoader (raw 4/8/0xa00/0xa04/0xa08), SceneSetup (`*(Stage*)this`)
  and StageSoundLoader (0x4/0x8/0x24c8..0x24d4) read only Stage offsets; their callers are Stage::Stage or Stage methods.
- Done (all Stage members, declared in include/stage.h):
  - src/unk_411170.cpp: CollectVisible / SyncElements / SetRace / StepElements / ReloadModels / RenderSky / UpdateWeather / UpdateSky /
    CollectNearPoint / CollectInSphere are Stage:: with the signatures the partial Stage of unk_481390.h already declared
    (ViewManager*, DrawContext*, RaceDeviceSlots*, RaceMode*). RaceScene and its member views (S6Sky = Sky, S6Device = RaceDeviceSlots,
    S6Object = SceneNode, S6Hook = WeatherEffect, S6View = ViewManager, S6Handle = MeshSet, S6Ctx = DrawContext, S6Pos/S6Sphere =
    S414Sphere, S6Elem = U40A850Prop, S6Cell = StageLoader) are in `#if 0` (include/unk_411170.h). Visit = CollectHandles, Cell = Stage::Cell,
    Finish = Stage::Reset, Refresh = Stage::AddPoint. stage.h is included first there.
  - Stage::signs is `StVecD<U40A7B0Owner*>` (SOwner40A7B0 retired; CollectHandles reads m_target).
  - Stage::AddPoint 0x4149d0 (was TrackOwner::AddPoint, src/unk_414870.cpp, stage.h first): 0x9e8 trackRecording, 0x9ec trackObj,
    0x9f0 trackPoints = `TrackPointVec : StRecVec<TrackPoint>` (the StRecord48 stand-in is TrackPoint; its Destroy 0x4147a0 and the
    insert 0x416a40 moved with it: the same two phantom rows, renamed). TrackVec / TrackOwner in `#if 0`.
  - Stage::FindCameraZone 0x414870 (was ZoneStage::FindZone; Stage::FindZone 0x416980 is the sound zone, so a new name):
    Stage::cameraZones (was partObjs, `StVecD<ZoneInfo*>`); ZoneInfo gets `value` at 0x130. ViewManager::UpdateZone calls
    `stage->FindCameraZone(&position.x)` (G1_Zone / G1_Stage retired, src/unk_4563e0.cpp includes stage.h first, unk_4843e0.h before it).
    ViewManager::zone / prevZone are `ZoneInfo*` (include/unk_481390.h; the void* lines kept in `#if 0`).
  - Stage::LoadReset 0x414b20 (StageResetLoader retired; ResetRec = StE48; raw offsets gone), Stage::LoadSoundFiles 0x416260
    (StageSoundLoader of unk_416260.h retired; NpfRec moved to stage.h and Stage::npfRecs / npfCount replace StSign2c signs24c8 /
    signCount; sounds24d4 is SoundSource*), Stage::InitEnvironment 0x4137c0 (was SceneSetup::FUN_004137c0 with `Stage& st = *(Stage*)this`;
    "init environment" is the log line before its call; the local `sky` shadows the member, so the two member uses are `this->sky`).
    Stage::Stage calls LoadReset / LoadSoundFiles / InitEnvironment / Load / Reset directly: StStageRaw::F414b20 / F416260 / SetTextures /
    LoadAnimals / Finish in `#if 0` (include/unk_40c9b0.h).
  - View casts removed: `((RaceScene*)this)->CollectInSphere` (Stage::FUN_00417540), `((G1_Stage*)stage)->FindZone`, G2_Grid (G2_View::stage
    is Stage*), M2_Stage (M2_Car::stage is Stage*, src/unk_4581f0.cpp includes stage.h first).
- Interim casts, tagged in the source: the sphere parameter is S414Sphere* (Contains 0x414370 is its method); M2 / G2 pass SceneSphere /
  G2_Sphere and FUN_00417540 its AnimSphere through `(S414Sphere*)` (lead: one sphere class: SceneSphere + Contains(const float*, float)
  0x414370, then the casts go); CollectVisible passes the DrawContext as CollectHandles' GrowArray view; Sky / WeatherEffect /
  SceneNode::Render take the device and view under their view names (SkyDevice / RenderDevice, Camera); ReloadModels reaches
  ModelCacheState::Reload through the ModelRoot stand-in (StModelCache is the ModelCacheState stand-in); CollectNearPoint / CollectInSphere
  read the cell's lists.c through S6Inner (its volatile Item() keeps 0x411520 exact; std::vector<S6Item*> costs 3 insns, history file).
- fakematch (exact function): Stage::RenderSky reads near / far / fov through three file-static float-returning helpers: the original's
  fld/fstp argument pushes come from accessors (the retired S6View's Get124/128/12c); with plain member reads 239 vs 258 bytes. Delete them
  when MirrorView gets real accessors (unk_481390.h: a reactor header).
- Reactors: LoadConfig 0x411600 flipped with stage.h in its TU; probed (k typedefs, not kept): exact residues relative to the state then =
  {2, 12, 15, 16, 17, 35, 36, 38, 41, 42, 46, 48, 49, 50, 53, 55, 57} (the iteration-199 table shifted by 52). Settled by real retirements
  only: S6Cell (-3), StStageRaw::LoadAnimals / Finish (-2), Stage::LoadReset with StStageRaw::F414b20 and StageResetLoader gone (-2) = -7.
  The later steps (InitEnvironment, LoadSoundFiles, ViewManager zone types) kept it exact. FUN_004a2440, LoadSlot, SnowFall, SunFactor,
  CheckTriangles unchanged after the unk_481390.h zone change (measured). No residue declarations.
- Per-function results identical in every touched TU (Stage::Stage 8646/4904, StageGrid::Build 1716/12, FillCells 2349/1693,
  NearestCheckpoint 478/8, FUN_00417540 2334/1802, FUN_00456b10 2068, InitEnvironment 213, LoadSoundFiles 807, CollectNearbyGeometry 83).
- Leads (not done): StageGrid (count48/records48 = checkpointCount/arra08, records2c/count2c = npfRecs/npfCount, objs/nodes/allRefs
  = preloadObjs/gridEntries/objs144: the vector types must keep ~Stage's dtor code, Build/FillCells re-measured); StageSounds (unk_414fe0.h:
  0x15f8/0x15fc/0x1600/0x24d0/0x24d4, the four SampleHolder tables): StSound88's sample word is at 0x70 where AmbientSound has SoundSource,
  check that layout first, then PlayAll / StopAll / UpdateAmbient become real (their partial-Stage rows go); StageConfigLoader::LoadConfig
  (its fields at Stage 0x1a0..0x6ac / 0x23c8.. overlap stage.h's StageScene / vec2s / e10 / names23c8: merge the layouts) and W7_Stage
  (the same config fields + Collect); U40A850Stage (U40A850Query is a TriCollector view) and TrackGrid (WeatherEffect::Update's int
  parameters are DrawContext* / Stage*); TrackObj / TrackBody are Car / CarBody views; the cell item list (TimedLists::c as S6Item*).
- Merge review (iteration 234): accepted. RaceScene, ZoneStage, StageResetLoader, StageSoundLoader, SceneSetup, G1/G2/M2 stage views are
  Stage (members in stage.h); `((RaceScene*)this)` cast and zone views gone; LoadConfig re-settled by real retirements only (-7);
  phantoms 744 -> 715. New steering (tagged, exact function): RenderSky's three file-static float accessors (real fix: MirrorView
  accessors in a reactor header). Remaining tagged casts are lead items (one sphere class with Contains 0x414370; DrawContext as
  GrowArray; SkyDevice/RenderDevice/Camera view names; ModelRoot; S6Inner volatile Item()).

## Iteration 235 (one font class) (2026-12-15)

- Files: include/glyph_font.h (new), unk_481390.h, unk_4acd60.h, unk_4303e0.h, unk_450ee0.h, unk_43c590.h; src/unk_4aa430.cpp, unk_4243b0.cpp,
  unk_4303e0.cpp, unk_4856e0.cpp, unk_441370.cpp, unk_445e80.cpp, unk_452530.cpp, unk_420490.cpp, unk_491fb0.cpp, unk_464ab0.cpp and the
  font users renamed (unk_425d80, 4266c0, 427600, 4295c0, 42c2b0, 42e930, 437ea0, 439170, 43a390, 43c590, 43d770, 43f9e0, 44b930,
  44ea60, 450ee0, 481390). ~140 single-file compiles (k-probes included, never kept), 2 full runs. Old text in `#if 0` under dated lines.
- Evidence: TextRenderer (unk_481390.h) declared the font's own code (GetWidth 0x4aa430, Print 0x4a97a0, Printf 0x4a9740, DrawNameTag
  0x4a9b00), its fields are the font's (scaleX / scaleY 0x1c / 0x20, lineHeight 0x2c = the lineH Load 0x4aa9c0 reads, colour 0x120), and
  Game::CreateTextRenderers 0x430cf0 stores `new WrappedGlyphFont` into the five members.
- Done:
  - include/glyph_font.h: GlyphColor, GlyphTail, WrappedGlyphFont (moved from unk_4acd60.h), included by unk_481390.h where TextRenderer
    was. From TextRenderer: SetScaleX / SetScale / SetColorObj inlines and SetColor 0x4243b0; lineH is lineHeight (font TU follows);
    `unknown138[0x10]` is `float wrapLineHeight` (0x138) + unknown13c. Every TextRenderer* (Game / GameView / MenuGame members, the
    MenuScreen Draw* parameters, LoadingLabel::font, locals) is WrappedGlyphFont*. GameView's `BYTE unk1390c0[4]` is `text1390c0`.
  - CreateTextRenderers: the five `(TextRenderer*)` casts gone (ehcheck finding unchanged: maxState 11 vs 5). DeleteTextRenderers is
    `delete bigText;` x5 (was `FUN_004a95d0(p); ::operator delete(p);` through a void*), exact; the FUN_004a9520 / FUN_004a95d0 externs retired.
  - SetColor 0x4243b0 (`mov [ecx+0x120], arg; ret 4`): most callers build the argument in place (`mov [esp+x],esp`, e.g. 0x48cd8a: the
    ColorArg copy-constructor form); TrackSelectMenu::DrawDetails / DrawDescription push the plain colour word. Two overloads with one body,
    folded by the linker: SetColor(ColorArg) and SetColor(DWORD); the DWORD one replaces the TF_Text / TSG_Font declarations. The two calls
    with an integer literal (unk_420490 0xff740000, unk_445e80 0xffd14a4f) now write `ColorArg(..)` (the DWORD overload would win). 0x4243b0
    itself was MenuScreen8DC::SetValue120 (no caller, raw-offset view MenuScreen8DCValueView): it is WrappedGlyphFont::SetColor in
    src/unk_4243b0.cpp (the TU whose copy the linker kept); the SetValue120 declaration (unk_43c590.h) in `#if 0`, winmain exact.
  - GlyphColor: its inline operator= (returning a reference or void) moved stores in Game::FUN_00436250 (one xor), RaceMode::NameMenu
    (ebx/ebp swap, not count-driven: k = 1..3 unchanged) and TrackSelectMenu::Run; with it removed every font colour store is
    `->color.value = x` (what the DWORD member compiled to), SetColorObj stores `color.value = c.value`. operator unsigned stays: the font
    TU reads through it (PrintWide 0x4a97f0: 9 differing with it, 35 with `color.value`).
  - DrawNameTag is the font's (device, Camera*, Vec3Slot*, const char* name, scale): RaceMode::DrawNameTags takes `Camera*` and passes
    `tagged[i]->name` (Player::name at 0); its two callers' `(ViewPoint*)` casts are `(Camera*)` (same count; lead below).
  - Views retired: CaptionFont (unk_452530.cpp; `*(CaptionFont**)((char*)this + 0x1390c4 / 0x1390c0)` are GameView::smallText /
    text1390c0), WrapTextView (unk_445e80.cpp, its static_cast gone), the SMH_FONT2 raw-offset macro (MenuGame::rankText), TSG_Font and
    TF_Text (unk_441370.cpp, casts gone). shadow / shadowX / shadowY and wrap / wrapY / wrapW were wrapping 0x130 / wrapWidth 0x134 (the
    width PrintWrapped 0x4aa690 reads; callers store width * sx) / wrapLineHeight 0x138 (callers store lineHeight * sy).
- Reactors: after the header step LoadConfig 0x411600 flipped (FUN_004a2440, LoadSlot, SnowFall, SunFactor, CheckTriangles exact).
  k-probes on unk_411170.cpp: exact at k = 1 and 10, off at 2..6; with the iteration-234 table that is a shift of -1, exact deltas
  {+1, +10, +20, +23..+25, -1, -3, -6, -7, -8, -10, -14, -15, -18, -20, -21}. Settled by leaving out WrappedGlyphFont's explicit padding
  `char unknown131[3]` (-1, layout unchanged), tagged `fakematch:` in glyph_font.h: all six exact. The SetValue120 retirement later kept
  FUN_004a2440 exact.
- Result (full run): per-function results identical to the baseline in all 2085 functions (MATCH 2024 / NONMATCHING 61 / DIFF 0 /
  COMPILE FAILED 0; the only change is the name at 0x4243b0); reloccheck 105 findings, 0 definite; relocset 6; ehcheck 500 identical /
  2 definite (Validate, CreateTextRenderers, as before); phantoms 715 -> 706 definite (TextRenderer GetWidth / Print / Printf /
  DrawNameTag / SetColor, TF_Text / TSG_Font SetColor, CaptionFont GetWidth / Print gone), no new finding. Every `//` line of the main
  repo's versions of the changed files is present.
- Not done (leads):
  - include/loading_replay.h's TextRenderer copy (phantom row: Print 0x4a97a0) and `(TextRenderer*)font` in src/unk_403230.cpp
    (LoadScreen::font is `void*` in unk_403270.h). Those TUs cannot include unk_481390.h (NetRace / CarBody redefinitions), and glyph_font.h
    needs Sprite (by value at 0x48) and Color / ColorArg from unk_481390.h. Step: give Sprite (+ SpriteColor / SpriteFlag) and Color /
    ColorArg headers of their own, included by unk_481390.h at the same places (count-neutral), then loading_replay.h includes
    glyph_font.h and LoadScreen::font is WrappedGlyphFont*. LoadingLabel (unk_481390.h, 5 definite rows) is LoadScreen.
  - GlyphColor is Color (empty dtor 0x402c90); Color has no operator unsigned (PrintWide) and its DWORD ctor turns `color = x` into a temporary.
  - ViewPoint / Camera / MirrorView / ViewManager are one camera class (DrawNameTags' callers cast a ViewManager / MirrorView).
  - Game's font names (bigText = CounterFont, text1390bc = mpFont16, text1390c0 = mpfont20, smallText = mpFont32, text = mpfont32ariel)
    differ from the views' (GameView / MenuGame call 0x1390bc rankText and MenuGame calls 0x1390c4 text).
- Merge review (iteration 235): accepted. TextRenderer = WrappedGlyphFont (include/glyph_font.h), Game fonts typed, CaptionFont /
  WrapTextView / SMH_FONT2 (raw offset) / TSG_Font / TF_Text retired, 0x4243b0 is WrappedGlyphFont::SetColor; phantoms 715 -> 706.
  Count choice (tagged): the font's explicit `char unknown131[3]` padding left implicit for LoadConfig. Next: loading_replay.h's
  TextRenderer copy (split Sprite and Color/ColorArg into own headers first), LoadingLabel = LoadScreen, GlyphColor = Color, one
  camera class (ViewPoint/Camera/MirrorView/ViewManager).

## Iteration 236 (camera classes) (2026-12-15)

- One camera class: the former ViewObject (SceneNode type 3, ctor 0x4b77b0, dtor 0x4b78e0, vtable 0x4e29c8, 0x1cc bytes; created by
  ModelFile::ReadCamera) is `class Camera : public SceneNode` in include/view_object.h (old class kept in `#if 0`). Fields: nearPlane
  0x124, farPlane 0x128, fov 0x12c, autoFov 0x130, hasPrevious 0x134, previousPosition 0x138, previous 0x144, basis 0x184, frameTime
  0x1c4, flag 0x1c8; UpdateBasis 0x4b78f0; inline Right / Up / Forward (world rows) and NearPlane / FarPlane / Fov.
  - `class ViewManager : public Camera` (unk_481390.h; its `BYTE local` is localPlayer, it hid SceneNode::local). Retired views (all in
    `#if 0` under dated mapping lines): ViewPoint, MirrorView (ctor + 6 slots), CameraName (SceneName: Assign/Grow/Eos moved there),
    RaceCamera, ViewManager::FUN_004b78f0 (= UpdateBasis), unk_47c460.h's Camera field view, ZoneInfo (unk_414750.h: camera zones are
    Cameras: radius = farPlane, value = autoFov, always = flag; Stage::cameraZones is StVecD<Camera*>, FindCameraZone returns Camera*),
    EnvCamera / LightViewEnv / EnvBuf (unk_459230.h; LightViewEnv::Concat = SceneTransform::Multiply), G2_Zone / G2_Matrix (Concat) /
    G2_View / G3CameraView (unk_4563e0.cpp), VirtualObject (unk_491fb0.cpp). Stage::CollectVisible / RenderSky / UpdateWeather /
    UpdateSky and DrawSetup / DrawSetupExcept / DrawNameTags / DrawContext::Slot1 take Camera*. s_view (unk_464ab0.cpp) and the light
    view in unk_459230.cpp are Cameras (all `(ViewManager*)` / `(ViewPoint*)` casts gone).
  - Stage::RenderSky: the three file-static float accessors (fakematch) are retired: `view->Fov()`, `view->NearPlane()`,
    `view->FarPlane()` (real inline getters) give the same fld/fstp; MATCH.
  - Renderers (14 files): nearBits / right / up / forward / eyePosition / hasLens / lensPos / lensRot / lensW / lensScale / boxMin /
    boxMax / radius are the Camera's names (nearPlane read as int where it was compared as bits, Right()/Up()/Forward(),
    world.translation(), hasPrevious, previousPosition, previous.m, frameTime, boundsA.a/.b/.d).
- Measurements (not count-driven unless said):
  - CarRain::Render 0x46e430 / CityLight::Render: exact only when the axes are read as direct Vec3 members at 0x60 / 0x70 of the cast
    struct. Inline accessors, cast float pointers, a nested rows struct and accessor helpers all give 4 bytes (k = 1..12 unchanged).
    Kept as the interim view CameraAxes (include/view_object.h, tagged uses). Lead: SceneNode::world with Vec3 rows.
  - FUN_00456b10: an inline StepCar accessor gives 2068 -> 2108; the cast stays a macro (STEP_CAR). FUN_004578c0: exact only with the
    alias `ViewManager* v = this;` (5 bytes otherwise, k = 1..6 unchanged); tagged fakematch.
- Reactors: after the header steps LoadConfig 0x411600 (6 bytes, the AppS-tail register pair) and SnowFall 0x474c50 (4 bytes) flipped
  (FUN_004a2440, LoadSlot, SunFactor, CheckTriangles exact). k-probes on unk_411170.cpp (before the settle): exact at +1..+3, off at
  +4..+8, 10, 12, 14, 16, 17 (the iteration-199 residue table fits no shift of these probes). Settled:
  - LoadConfig: StageConfigLoader's pad6ac split into the two real Stage words it covers (`Sky* sky` 0x6ac, `WeatherEffect* weather`
    0x6b0; +2), tagged fakematch in include/unk_411600.h (only unk_411170.cpp includes it).
  - SnowFall: FillSnowVerts' loop back to `int j = n; while (j--)` (the iteration 177-180 tie); exact. (Moving the file's float
    constants below the destructor did not help: 4 bytes.)
- Result (full run): per-function results identical to the baseline in all 2085 functions (MATCH 2024 / NONMATCHING 61 / DIFF 0 /
  COMPILE FAILED 0); reloccheck 105 findings, 0 definite; relocset 6; ehcheck 500 identical / 2 definite (as before); phantoms 706 ->
  695 definite. Three rows are re-keyed, not new phantoms: CameraName::Grow / Eos are now SceneName::Grow / Eos (the same basic_string
  _Grow / _Eos, the camera's name is its SceneName), and StVecD<ZoneInfo*>::Destroy is StVecD<Camera*>::Destroy. Every `//` line of the
  main repo's versions of the changed files is present.
- Not done (leads):
  - SceneName::Assign could be `name = "Car camera"` (SceneName::operator=), retiring Grow / Eos; a declaration-count change in 47 TUs.
  - CameraAxes: SceneNode::world rows as Vec3 members. G2_Car / G2_Body / G3CameraCar car views (STEP_CAR). UpdateBasis' raw offsets
    (view_object.cpp); ViewMatrix = SceneTransform. scene_object.cpp's SceneViewBasis view (SceneNode::Slot1 takes the camera).
  - Device views: SkyDevice / RenderDevice / RaceDeviceSlots are one renderer (casts at Sky / WeatherEffect / SceneNode::Render calls).
  - EffectBase = SceneNode (8 phantom rows). ViewManager's eye / look names may be swapped semantically.
- Merge review (iteration 236): accepted. One Camera : SceneNode class (view_object.h), ViewManager : Camera; ~15 camera views
  retired (ViewPoint, MirrorView, CameraName, RaceCamera, ZoneInfo = Camera, EnvCamera, G2_Zone/Matrix/View, G3CameraView,
  VirtualObject); RenderSky's accessor fakematch retired; phantoms 706 -> 695 (3 rows only renamed: CameraName -> SceneName
  Grow/Eos, StVecD<Camera*>::Destroy). Steering kept, tagged: Stage pad 0x6ac split into sky/weather (LoadConfig), SnowFall
  `int j = n; while (j--)`, FUN_004578c0's `ViewManager* v = this;` (replaces the old G2_View cast of this), interim CameraAxes view
  in CarRain/CityLight::Render. Leads: SceneName::Assign + 47-TU recount, CameraAxes onto SceneNode::world, G2_Car/G3CameraCar,
  UpdateBasis raw offsets, ViewMatrix = SceneTransform, one renderer class (SkyDevice/RenderDevice/RaceDeviceSlots),
  EffectBase = SceneNode.

## Iteration 237 (SceneNode, RaceMode, StageSounds, MeshList) - 2026-12-15

- SceneNode views retired:
  - Effect, Wheel, SkidMarks, CarRain and ParallelShadow derive SceneNode. The emitters use boundsA.a/b/c/d/flags and id. ExhaustSmoke's
    centre stores go through `float* q = &boundsA.c.x` because three member stores were 6 bytes off.
  - Wheel's TireObject is `ModelObject tire` (0x134). Its Axle/Up/Forward accessors are local.m rows. Car::UpdateSteering keeps direct
    local.m indexing because the accessors moved its scheduling by 194 bytes.
  - CarBodyObject::bounds is SceneBounds. CarModelView's ModelPart/ModelEffect views became SceneNode with AttachTo/Detach, and
    ModelFile::Attach calls SceneNode::AttachTo.
  - unk_469630's views are retired: SceneObject and RenderBody are SceneNode and CarBody (the shadow update passes boundsA.c / boundsA.d), and
    RenderMesh/RenderMeshList/RenderMeshOwner are MeshModel/MeshList/ModelObject.
  - In the Stage ctor, StShow is SceneNode::Detach and StModelNode is ModelObject.
- MeshList and MeshModel:
  - SnapMesh/SnapMeshList (unk_46bb90) are MeshModel::Save/Load on MeshList::At; the snapshot buffers are float*, and ReadArray and LoadSlot
    are typed to match.
  - MeshView::Link is MeshModel::SetDeformSource. ModelFilePart::FirstMesh returns MeshNode*.
  - In unk_459890, DentMesh/DentMeshList are MeshModel::Push on MeshList.
  - StMeshList is MeshList.
- StageSounds is the Stage:
  - Its methods are Stage members (AddStart, AddSplit, PlayAll/StopAll/UpdateAmbient, Get{Roll,Ground,Slide,Brake}Sound).
  - StE48 is PlaceRec/PlaceVec (in stage.h).
  - The 0x70 layout fits: AmbientSound = SoundSource (0x70) + `Sample* eventSample` at 0x70 (the sample ~Stage releases) + timer/min/max.
    StSoundSrc is SoundSource (Stage::ambientTrack).
- RaceMode (15 rows) is not a view. RaceMode::Lock 0x48e660 and IsJoined 0x4890c0 are linker-folded empty functions that many vtables share.
  The rows are a tool limitation (identical-code folding), so nothing was changed.
- EffectBase moved to include/effect_base.h. Only WindowRain and CityLight still derive it; the same rows now carry the new file name.
- Reactors: after the steps, FUN_004a2440 (1973 bytes) and LoadConfig 0x411600 (3 bytes) were off.
  - FUN_004a2440 k-probes: off at 0..4 and 54..60, exact at 8..48. It settled when EffectBase left unk_47c460.h.
  - LoadConfig k-probes: exact at +1, +5, +7, -2 and -3. It settled by retiring the unused StSceneObj2 phantom (include/unk_40c9b0.h, tagged).
  - LoadSlot, SnowFall, SunFactor and CheckTriangles stayed exact.
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105, 0 definite; relocset 6; ehcheck 500
  identical / 2 definite (unchanged).
  - Phantoms 695 -> 666 definite.
  - No new rows: the 4 SoundStage rows now name Stage::Get*Sound, and the EffectBase rows only moved file.
  - Every `//` line of the main repo's versions is present.
- Leads:
  - WindowRain and CityLight onto SceneNode would retire EffectBase (9 definite + 2 suspect). Both have hard-won int copies or fakematches in
    Init/ctor. The SceneObject view is shared with CarRain::Init. vf6 and SceneNode::Draw have different signatures.
  - SoundStage (unk_4666a0.h) as Stage needs the Get*Sound methods on the partial Stage of unk_481390.h.
  - H_Part Show/SetParent and J_Effect::SetParent (unk_452b20): the emitter there is a WindowRain.
  - PlaceObj (unk_414fe0.h) is a SceneNode view (position 0x14, name 0x114).
  - Remaining MeshList views: SunMeshList (a reactor TU), CacheMeshList, BmfMeshes, TraceMeshOwner, MSMeshes.
- Merge review (iteration 237): accepted. Effect/Wheel/SkidMarks/CarRain/ParallelShadow derive SceneNode (EffectBase moved to
  effect_base.h, left only for WindowRain/CityLight), StageSounds = Stage, AmbientSound = SoundSource + eventSample, MeshList views
  retired; reactors settled by real moves/retirements (StSceneObj2 retired for LoadConfig); phantoms 695 -> 666. Tag added at merge:
  ExhaustSmoke ctor's pointer store (unk_478020.cpp) is a byte-matching spelling. Tool limitation: RaceMode's 15 rows are linker-folded
  empty functions (0x48e660, 0x4890c0) shared by many vtables — phantoms.py should treat addresses with several class symbols as
  folded (not definite); fix the tool before counting those.

## Iteration 238 (loading screen, colour, Sprite/Color headers) (2026-12-15)

- Files: include/color.h, sprite.h, load_screen.h (new), unk_481390.h, loading_replay.h, unk_403270.h, glyph_font.h, unk_40fcc0.h;
  src/unk_403230.cpp, unk_4aa430.cpp, unk_491fb0.cpp, unk_40c790.cpp. ~40 single-file compiles, 2 full runs (baseline + final). Old text
  in `#if 0` under dated lines.
- Done:
  - Header split: Color / ColorArg moved to include/color.h, Sprite (+ texture.h include, SpriteColor / SpriteBase / SpriteFlag) to
    include/sprite.h; unk_481390.h includes both where the text was (token stream unchanged, every TU's declarations the same).
  - loading_replay.h includes color.h, sprite.h and glyph_font.h; its TextRenderer copy is retired. LoadScreen::font is
    WrappedGlyphFont* and LoadScreen::Draw writes `tr->color.value` etc. without the `(TextRenderer*)font` cast. The
    local `WrappedGlyphFont* tr = font;` stays, tagged fakematch: `font->` directly is 7 bytes off (the text-pointer load moves after
    sx / sy). Col403 is Color (`white.value`), exact.
  - GlyphColor is Color: glyph_font.h's `Color color;` at 0x120; Color gets GlyphColor's `operator unsigned() const` (the font's quads
    read the colour through it; PrintWide stays at 9 differing bytes). DrawNameTagWide reads `color.r / g / b` instead of the
    `(const BYTE*)&color` cast (exact).
  - LoadingLabel is LoadScreen: the class moved from unk_403270.h to include/load_screen.h (forward declarations of SpriteA / SpriteB /
    WrappedGlyphFont), included by unk_403270.h where it was and by unk_481390.h in place of LoadingLabel. SetValue = Init 0x4033f0,
    SetProgress = Draw 0x403890, x / y / size = offset / scale / mode. RaceSession::Run / RunAttract and the stage loader
    (unk_40c790.cpp, unk_40fcc0.h's `label`) use the LoadScreen names.
- Reactors: all six (FUN_004a2440, LoadConfig 0x411600, LoadSlot 0x44d6a0, SnowFall 0x474c50, SunFactor 0x45dac0, CheckTriangles 0x4a7920)
  stayed exact after every step; no count settle needed.
- Not landed (measured, reverted): SceneName::Assign as `view->name = "Car camera";` (SceneName::operator=, std::string's assign), with
  Assign / Grow / Eos retired from scene_object.h. RaceSession::Run goes to 1620 differing bytes and RunAttract to 751, because VC6 expands
  _Eos inline in std::string's assign, while the original calls _Eos 0x402960 out of line. This is a codegen difference, not a count
  effect (calls.py: the 0x3cb `call _Eos` is missing). The stand-in stays.
- Result (full run): per-function results identical to the baseline in all 2085 functions (MATCH 2024 / NONMATCHING 61 / DIFF 0 /
  COMPILE FAILED 0). reloccheck 105 findings, 0 definite. relocset 6. ehcheck 500 identical / 2 definite (unchanged).
  - Phantoms 666 -> 660 definite: TextRenderer::Print plus the five LoadingLabel rows. No new finding; the other diffs are line
    shifts only.
  - Every `//` line of the main repo's versions of the changed files is present (the moved blocks are in color.h / sprite.h /
    load_screen.h).
- Leads:
  - SpriteA (unk_403270.h) is Sprite (ctor 0x4a8580 / dtor 0x4a86d0) and Res403 is Texture (0x4a8030, Upload 0x4a8350): 4 definite
    rows. This needs names for Sprite's fields: unk18 / unk1c blend, unk20 / unk24 wrap, unk40 / unk60 colours, unk9c flags. Those
    fields are used in unk_4aa430 / unk_481390 / unk_4856e0.
  - SpriteB is LoadingScreen (include/loading_screen.h, which cannot be included in the loading TU).
  - Stage::loadingLabel (stage.h, int at 0x1364) could be LoadScreen*. That would remove the five `(LoadScreen*)loadingLabel` casts in
    unk_40c790.cpp and `(int)label` in CreateStage, but adds a forward declaration to every stage.h TU, so measure the reactors.
  - Pt403 (unk_403230.cpp) is Vec2 (2 definite rows), which is in unk_481390.h.

## Iteration 238 (phantoms.py folded detection) (2026-12-15)

- Problem (iteration 237 merge review): RaceMode's 15 definite rows pointed at linker-folded empty functions (0x48e660 x14, 0x4890c0 x1)
  that many classes' vtables share; a declaration whose "real" address is a folded body does not show the declaring class is wrong.
- Rule (tools/phantoms.py `folded_addresses`): a row that would be `definite` becomes `folded` when its address is a folded body: the
  markers at it define functions of two or more distinct classes (never fires in the current tree), or the original body in
  build/v100.json is at most 6 bytes (`ret`, `xor eax,eax; ret`, `mov eax,1; ret n`). Suspect rows are not touched. Folded rows keep
  every field and gain `; folded address: ...` in the reason; they form their own section ("# folded") of analysis/phantom-findings.txt,
  after the suspect rows; the summary line ends with `, N folded`; exit status still counts definite only.
- Before/after (same objects, one full match run: MATCH 2024 / NONMATCHING 61 / DIFF 0): 666 definite (text 610, objects 56) -> 595
  definite (text 558, objects 37) + 71 folded; suspect unchanged (60). Diff of the findings: exactly the 71 rows left definite, each now
  `[folded]` and otherwise identical. Addresses: 0x48e660 14, 0x403130 17, 0x402c90 9, 0x4414c0 8, 0x490ad0 7, 0x402aa0 6, 0x4243c0 3,
  0x4031e0 2, 0x403c90 2, 0x4890c0 1, 0x414480 1, 0x4af1b0 1.
- Caveat: the size rule is by body size, so small real template members (basic_string::max_size 0x402aa0, vector Destroy 0x403130) fold
  as well; they are shared constant/empty bodies in the original too. Larger shared bodies (0x4013b0, 8 bytes) stay definite.
- Merge review (iteration 238): both accepted. w1: color.h / sprite.h / load_screen.h split out at the old include positions (token
  stream unchanged), loading_replay.h's TextRenderer copy retired, GlyphColor = Color, LoadingLabel = LoadScreen; no reactor moved;
  steering kept, tagged: `WrappedGlyphFont* tr = font;` in unk_403230.cpp (was the TextRenderer cast local). SceneName::Assign reverted:
  VC6 inlines _Eos in std::string assign where the original calls 0x402960 — codegen, not count. w2: phantoms.py now classifies rows
  whose real address is a <= 6-byte shared stub (or carries several classes' markers) as `folded`, own section and count. Accepted
  as is: a shared empty/tiny body cannot say which class owns a declaration, so folded is the honest label even for the
  string/vector stand-in rows it catches (those stay tracked as tagged stand-ins). Rung 0c now counts definite only.

## Iteration 239 (phantoms: top five files) (2026-12-15)

- Files: include/model_cache.h, mesh_set.h (new), sprite.h, unk_45e480.h, unk_40c9b0.h, unk_4018f0.h, unk_4ade80.h, unk_4ade40.h, unk_4ae4b0.h,
  unk_4b8b10.h, unk_419f00.h, unk_41b9e0.h, unk_44d260.h, unk_44ea60.h, unk_411600.h; src/unk_4ade40.cpp, unk_4ae4b0.cpp, unk_45e480.cpp,
  unk_452b20.cpp, unk_40c790.cpp, unk_411170.cpp, unk_41b7f0.cpp, unk_44d260.cpp, unk_44ea60.cpp, unk_491fb0.cpp, unk_4303e0.cpp, unk_474c50.cpp.
  ~165 single-file compiles (k-probes in scratch copies / restored headers, never kept), 2 full runs. Old text in `#if 0` under dated lines.
- Done (all real classes; per-function results identical, only renamed symbols differ):
  - ModelCacheState is one class (include/model_cache.h, moved from unk_4ade80.h, which includes it at the old place): its constructor
    0x4ade40 (was CarModelCache::CarModelCache over the raw-field view unk_4ade40.h with a volatile store and two uninitialised chars) is
    now `ModelCacheState::ModelCacheState() { device = 0; grouped = 0; }` with the inline List / vector member constructors: exact first
    try. CarModelCache (Car) and StModelCache (Stage) are typedefs of it (Car's flag0 = grouped; Release takes ModelObject*, the Stage passes
    blockObjs.first[n] and (ModelObject*)obj18, Preload a vector<ModelObject*>; Stage::ReloadModels calls modelCache.Reload, the ModelRoot cast
    is gone). ModelCacheUpload (unk_4ae4b0.h) derives ModelCacheState (vertices / indices for &b1c / &b2c); unk_4ade40.h is disabled.
    Note: model_cache.h must be included after the first code line of unk_45e480.h (next to the typedef): included among the header's
    leading #includes, every Car TU hits VC6's C1001 (msc1.cpp 1794) at the first template, the /YX precompiled-header region limit.
  - CarTextureCache is TextureCacheState (typedef, texture_cache.h included by unk_45e480.h; ModelFile's ctor takes TextureCacheState*).
  - OwnedSet / J_WiperSet / LoadDriverMeshSet are MeshSet (moved to include/mesh_set.h, included by unk_4018f0.h at its old place and by
    unk_45e480.h): Car::set1ff8 / set2080..set2094 are MeshSet*, LoadWipers uses wipers->owner (was the view's node).
  - MeshHandleList is ChunkList (Car::meshes, AddFlagged); ChunkList declares the shared 22-byte vector constructor 0x405580 (Config::Config's
    body; the row is re-keyed, see below).
  - MaterialSprite::Assign is Sprite::Assign: sprite.h declares Assign for every TU (it was under SPRITE_EH_LAYOUT).
  - StSceneObj::Place is ModelObject::TintVertices; the type-3 parts are Cameras (`part->autoFov = 1`, StObjVec = vector<Camera*>).
  - StColModel / StColTree are ColHolder / ColModel (unk_40c790.cpp includes unk_419f00.h; `m->p->pad24` for the StColTreeStats view).
    0x41b9e0 is ColHolder::Update (frees the model's local arrays, ColModel::FreeVerts 0x41b530); BodyAttachRef and BodyAttach
    (unk_41b9e0.h, unused since iteration 218) are retired.
  - SlotStore (a data-less view of SaveGame) is retired: LoadRelay / SaveRelay / SaveStats / GetSlotInfo are SaveGame members; the callers
    (Game::StartRace, the career end in unk_491fb0.cpp, SlotMenu::RefreshSlots) call `save->...` directly; G7_SlotStore gone. SaveRelay is
    `(int level, bool advance)`: (char, char) changes StartRace's argument pushes (1883 bytes), (int, int) changes SaveRelay's body (493 bytes);
    int + bool is exact on both sides.
- Reactors (measured after each step): the Sprite::Assign step flipped SnowFall 0x474c50; typedef k-probes (after the includes, at the end of
  the last header, and before the includes) do not move it: it is the iteration 177-180 / 236 register tie, settled the known way:
  FillSnowVerts back to `for (int j = n; j > 0; j--)` (tagged fakematch, dated). The ColHolder / BodyAttach step flipped FUN_004a2440
  (k-probes on unk_41b9e0.h: off at +1..+16 and -1, exact at -2, -6, +20, +40) and LoadConfig 0x411600 (exact at +1 and -1 only, off at 0,
  +2..+5, -2..-4). Settled: winmain by the SlotStore retirement (exact after it); LoadConfig by typing the Stage's first word in
  StageConfigLoader's pad (unk_411600.h `SceneNode* obj18; char pad1c[0x184];`, +1, tagged fakematch like iteration 236's sky / weather).
  Tried and not kept: SOwnedSet retirement in stage.h (-2: LoadConfig 9 bytes), retiring GameView::FUN_00432b00 (unk_491fb0.cpp calls it).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0, every per-function line identical to the baseline except seven
  renames (ColHolder::Update, SaveGame::LoadRelay / SaveRelay / SaveStats / GetSlotInfo, ModelCacheState::ModelCacheState, the Car ctor's
  SYMBOL with TextureCacheState); reloccheck 105 findings, 0 definite; relocset 6; ehcheck 500 identical / 2 definite (unchanged); phantoms
  589 -> 562 definite (-30 rows; three re-keyed, not new: ChunkList::ChunkList 0x405580 is the old MeshHandleList::MeshHandleList row, and
  ModelCacheState::BuildVertices / BuildIndices moved file with the class). Per file: unk_40c9b0.h 18 -> 10, unk_45e480.h 16 -> 5,
  unk_452b20.cpp -4 (J_WiperSet, LoadDriverMeshSet), unk_4303e0.cpp -2 (G7_SlotStore), unk_41b9e0.h -2, unk_4ade40.h -1. Every `//` line
  of the main repo's versions of the changed files is present (the one exception is the Car ctor's renamed SYMBOL line, kept as a dated line).
- Not done (leads):
  - unk_441370.cpp (6 non-string rows): untouched (budget). TSE_View::DrawRallyV needs RallyInfo's string arrays copied out of line; the
    TSG_RectVector helpers are the protected std::vector helpers (as unk_4303e0.cpp's G10_RectVector and G6_RectLookup).
  - unk_4303e0.cpp: GetTyreDynamicsId 0x48e800 sits between RaceMode methods (0x48e7b0, 0x48e820) and is called with the RaceMode in ecx
    (ret 8): it is `int RaceMode::GetTyreDynamicsId(int rally, int stage)` (unk_481390.h: all six reactors). PlayVictoryVideo 0x452530 is
    called with the Game in ecx: a Game member defined in unk_452530.cpp (+1 in unk_4303e0.h for winmain). G5_endFrame 0x432b00 likewise
    (GameView::FUN_00432b00 is called from unk_491fb0.cpp).
  - ModelCacheState::BuildVertices / BuildIndices are ModelCacheUpload::UploadVertices / UploadIndices (vector<void*>* vs vector<Mesh*>*):
    define them as ModelCacheState members and retire ModelCacheUpload.
  - unk_45e480.h: CarList (AddTail / RemoveNode) vs List (its inline dtor differs: the Car destructor); CarEventQueue = TrailQueue + the
    U40B4E0 constructor 0x40b4e0 (one class with QueueId / QueueEntry-like element arrays: the Car's EH states depend on them).
  - unk_40c9b0.h: StCityLight (CityLight's ctor takes the LightSource / TextureLoader views of SceneNode / TextureCacheState), StGridEntry
    (StageDerived 0x4147f0), StSign (SceneXform ctor 0x40a680 + U40A7B0Owner::Sync: two classes for one object), StModelFile (ModelFile, its
    materials lists), StStageRaw (LoadConfig / StageGrid / LoadSounds as Stage members, net 0 for LoadConfig). stage.h: SBodyAttach is
    ColHolder, SOwnedSet unused (both move LoadConfig: re-settle together).
  - unk_452b20.cpp: H_Part -> ModelObject (position / local / boundsA.a.z / b.z, Show = Detach, SetParent = AttachTo with H_Body -> CarBody),
    J_Effect -> WindowRain (needs SceneNode base), LoadDriverObject (ModelFilePart is a ModelObject view).
- Merge review (iteration 239): accepted. One ModelCacheState (model_cache.h; ctor 0x4ade40 natural, exact first try), CarTextureCache
  = TextureCacheState, MeshSet (mesh_set.h) for OwnedSet/J_WiperSet/LoadDriverMeshSet, MeshHandleList = ChunkList, StColModel/StColTree
  = ColHolder/ColModel, SlotStore's methods are SaveGame's (SaveRelay(int, bool)); phantoms 589 -> 562. Steering kept, tagged:
  SnowFall's FillSnowVerts loop spelling (the iteration 177-180/236 tie, now `for (int j = n; j > 0; j--)`), LoadConfig settled by
  typing StageConfigLoader's first padding word (SceneNode* obj18). Build quirk: model_cache.h after unk_45e480.h's first code line
  (VC6 C1001 /YX limit otherwise).

## Iteration 240 (phantom leads) (2026-12-15)

- Files: include/unk_481390.h, unk_4303e0.h, unk_452530.h, model_cache.h, unk_4ae4b0.h, unk_414750.h, unk_40fcc0.h, unk_40c280.h, unk_40c9b0.h,
  unk_40a7b0.h, unk_409690.h, unk_411600.h, unk_415370.h, stage.h; src/unk_4856e0.cpp, unk_4303e0.cpp, unk_452530.cpp, unk_4ae4b0.cpp, unk_4ade80.cpp,
  unk_452b20.cpp, unk_4147f0.cpp, unk_416df0.cpp, unk_40c790.cpp, unk_40a640.cpp, unk_414fe0.cpp. ~80 single-file compiles (10 of them LoadConfig
  k-probes on a restored copy), 2 full runs (baseline, final). Old text in `#if 0` under dated lines.
- Done (all real classes; every function's bytes kept, renames only):
  - RaceMode::GetTyreDynamicsId 0x48e800 (was the free `int __stdcall GetTyreDynamicsId(int, int)`; G7_RaceMode / G9_NetRace retired, the callers
    use race / net directly). Game::StopMusic 0x432b00 (was `void __fastcall G5_endFrame(GameView*)` with `((Game*)self)->` and the extern "C"
    FUN_00432b00 stand-in; Game's own callers call StopMusic()). Game::PlayVictoryVideo 0x452530 (was the free PlayVictoryVideo(); G7_VideoCaller
    retired; unk_452530.cpp includes unk_4303e0.h with its prerequisite headers). GameView::FUN_00432b00 stays (unk_491fb0.cpp calls it through
    DAT_0056b0c8): its row now names Game::StopMusic (rename only).
  - ModelCacheState::UploadVertices / UploadIndices 0x4ae4b0 / 0x4ae910 (were BuildVertices / BuildIndices declared on ModelCacheState and
    defined on the ModelCacheUpload view; the view is retired). They take `std::vector<void*>*` (Reload's batch of cache entries); the bodies
    read each entry as `(Mesh*)`.
  - unk_452b20.cpp: H_Part is ModelObject (pos / matrix / boxMin / boxMax = position / local / boundsA.a.z / boundsA.b.z, Show = Detach,
    SetParent = AttachTo) and H_Body is CarBody (m = local.m, vel) in Car::UpdateVisuals's H_Car view and H_Slot; H_AddPos takes ScenePoint*.
    Exact first try (the function reacts to its local-symbol count; no local changed).
  - StageBase is {vptr, SceneNode* node} (was `int pad[0x10]`, a 0x44-byte class for an 8-byte object): GridRef (unk_40fcc0.h, ctor 0x416df0)
    is StageBase, StGridEntry (unk_40c9b0.h, ctor 0x4147f0) is StageDerived; StEntryVec / GridRefVec hold them. The Stage constructor news
    `StageDerived(blockObjs.first[n])` and reads `e->node` (was `(SceneNode*)e->d[1]`): Stage::Stage 0x40c9b0 (NONMATCHING) 4904 -> 4880
    differing bytes, 8646 -> 8644 bytes (orig 8656), insdiff --norm 478 -> 434 lines.
  - StSign / SceneXform are U40A7B0Owner (one 0x68-byte class: ctor 0x40a680, dtor 0x40a7b0, Sync 0x40a7f0, Set58 0x40a830; the ctor's inline
    helpers take ScenePoint / SceneTransform, exact first try), and U40A7B0Target is the CarBody (m_target; Sync writes position / local and
    calls CarBody::Reset 0x41be00). The word at 0x4c is `float unk4c` (1.45 for the stage's signs and checkpoints).
  - StStageRaw::F415370 is Stage::LoadSounds 0x415370 (was StageSoundLoader::LoadSounds, a data-less view; the body keeps its FLD offsets).
- Reactors (measured after each step): only the StSign / U40A7B0Target step flipped LoadConfig 0x411600 (3 bytes). k-probes (typedefs at the
  file top): exact at +5, +8, +10, off at +1..+4, +6, +7, +9. Settled with +5 real declarations: four more Stage words typed in
  StageConfigLoader's pad (unk_411600.h: unk130 0x130, gridCols 0x194, gridRows 0x198, cells19c 0x19c, plus the split pad; tagged fakematch,
  dated, like iterations 236 / 239). The other steps kept all six reactors exact (winmain FUN_004a2440, LoadConfig, SaveGame::LoadSlot,
  SnowFall, Car::SunFactor, ModelObject::CheckTriangles).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline except the
  renames above and Stage::Stage (better); reloccheck 105 findings, 0 definite (finding set unchanged); relocset 6; ehcheck 500 identical / 2
  definite (unchanged); phantoms 562 -> 549 definite (-13; no new row, one rename-only row: GameView::FUN_00432b00 -> Game::StopMusic). Every
  `//` line of the main repo's versions of the changed files is present in the tree.
- Not done (leads):
  - J_Effect -> WindowRain: WindowRain derives EffectBase; making it a SceneNode needs Init's int copies (posX/Y/Z, MeshBounds words) over
    SceneNode's float members and a slot-6 signature (EffectBase vf6(RenderDevice*, Camera*, int) vs SceneNode::Draw(DrawDevice*, void*,
    DrawQueue*)) unified first. CarRain (already a SceneNode) could AttachTo directly, but the row stays until WindowRain moves.
  - LoadDriverObject: needs ModelFile::parts (unk_45e480.h) as ModelObject* (ModelFilePart is a ModelObject view; FirstMesh 0x4649b0 would
    become a ModelObject member: model_object.h, the CheckTriangles reactor).
  - unk_40c9b0.h: StModelFile (blocked on the Stage's StList materials, iteration 229), StCityLight (CityLight's ctor reads LightSource /
    TextureLoader views with a volatile fakematch), StStageRaw::LoadConfig / Build / Fill (definitions on the StageConfigLoader / StageGrid
    views, whose members differ in type from the Stage's at the same offsets; LoadConfig is the reactor itself).
  - unk_441370.cpp DrawRallyV: untouched (RallyInfo's by-value copy with the out-of-line string copy, the std::string stand-in topic).
  - stage.h SOwner40A7B0 is unused (retiring it moves LoadConfig: re-settle with it).
- Merge review (iteration 240): accepted. RaceMode::GetTyreDynamicsId, Game::PlayVictoryVideo, Game::StopMusic (was G5_endFrame),
  ModelCacheUpload retired, H_Part = ModelObject, StageBase/StageDerived/U40A7B0Owner/CarBody for the unk_40c9b0.h views,
  Stage::LoadSounds; Stage::Stage 4904 -> 4880; phantoms 562 -> 549. Steering kept, tagged: LoadConfig settled by +5 real Stage words
  typed in StageConfigLoader's pad (unk_411600.h).
  The `((GameView*)this)->SwitchMusic(0, 0)` view cast in Game (unk_4303e0.cpp) predates this round; GameView is a view of Game (lead).

## Iteration 241 (GameView = Game) (2026-12-15)

- Files: include/unk_481390.h, unk_4303e0.h, unk_450ee0.h, unk_411600.h, unk_452380.h, unk_452530.h, unk_441370.h (comment only); src/unk_4303e0.cpp,
  unk_452380.cpp, unk_452530.cpp, unk_491fb0.cpp, unk_4856e0.cpp, unk_490950.cpp, unk_48f670.cpp, unk_481390.cpp, unk_40b0c0.cpp, unk_46a8a0.cpp,
  unk_44d260.cpp, unk_42c2b0.cpp, unk_43d770.cpp, unk_437ea0.cpp, unk_441370.cpp, unk_425d80.cpp, unk_427600.cpp, unk_43a390.cpp, unk_44ea60.cpp,
  unk_40c790.cpp, unk_403230.cpp (comment), unk_474c50.cpp. ~50 single-file compiles (k-probes on a restored copy, never kept), 2 full runs
  (baseline, final). Old text in `#if 0` / dated `was` lines.
- Evidence: GameView (unk_481390.h) had Game's layout (every member at Game's offset; DAT_0056b0c8 is set by the Game ctor to `this`), and its
  methods were Game code (GetMenuItems 0x432a00 reads Game::menuItems, SwitchMusic 0x432b30 Game's music fields, FUN_00432b00 = Game::StopMusic,
  ConfirmDialog / SaveHighscores / FUN_004360c0 already declared on Game).
- Done:
  - GameView (and its StageTable view) in `#if 0` in unk_481390.h; the header now has `class Game;` + `extern Game* DAT_0056b0c8;`. Game declares
    GetMenuItems 0x432a00, StartMusic 0x432aa0 (was the free `__fastcall G5_beginFrame(GameView*)` with the extern "C" FUN_00432aa0 stand-in),
    SwitchMusic 0x432b30, Update 0x432c00, UnlockCarsForRank / UnlockCarsForRankEach 0x452380 / 0x452470, ShowCountryVideo 0x4526e0; their
    definitions are Game:: (bodies use members, the `Game* g = (Game*)this;` aliases gone). Game::text1390bc is rankText (the name both views use).
  - 0x432c00 is defined as Game::Update (was MenuGame::Update with `Game* g = (Game*)this;`); Game's own calls drop `((GameView*)this)->` /
    `((MenuGame*)this)->`. MenuGame::Update stays declared on the view (18 m_game callers).
  - All 13 `((GameView*)this)->` casts in unk_4303e0.cpp gone; `DAT_0056b0c8 = this;`. GetStageTable() / StageTable is Game::trackSelect
    (FUN_00443620 / FUN_00443580 = TrackSelectMenu::GetStageCount / GetRallyCount: unk_4856e0.cpp, unk_44d260.cpp), GetSlotMenu() is
    Game::slots (DrawCaret), GameSound::FUN_0049b730 calls are SoundSource::Play, textures1 / textures2 are the typed caches (unk_490950.cpp:
    `&DAT_0056b0c8->textures1`, its `(CarTextureCache*)` casts gone), offsetof(Game, torqueMultiplier) (unk_46a8a0.cpp).
  - TUs that read Game members include unk_4303e0.h and its prerequisite headers (all compiled first try except two local clashes: unk_4856e0.cpp's
    `extern char DAT_0057ba35` vs unk_43a390.h's unsigned char (local line retired), unk_40b0c0.cpp needed unk_4843e0.h before rallytrophy.h).
    unk_44d260.cpp includes them after SaveGame::LoadSlot (its first Game read is in 0x44deb0).
  - m_game (MenuGame*) sites: `m_game->rankText` (MenuGame has it); records / GetMenuItems / SwitchMusic go through `((Game*)m_game)`, tagged
    interim view casts (unk_42c2b0, unk_43d770, unk_437ea0, unk_441370 TD_Records, unk_425d80): they go when MenuGame is Game.
  - In TUs that include unk_4303e0.h, `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame` and `((Game*)DAT_0056b0c8)->` are `DAT_0056b0c8->`; unk_4856e0.cpp
    calls Game::FUN_00437770, and MenuGame::FUN_00437770 (its only caller gone; the iteration 206 lead) is in `#if 0`.
  - Not done: unk_403230.cpp keeps its one-method GameView (FUN_00432c00): it cannot include unk_481390.h: include/loading_replay.h's own NetRace
    copy (with `session`, read in that TU) is a C2011 redefinition (probed: the only 2 errors). GameCacheView (unk_491fb0.cpp), StageRecordGameView
    (stage_record.h), FB1_GameView (unk_44d260.cpp), SMF_STR / GaugeTextures / SfxRec / Z6_GameData / C4_Icon raw views of DAT_0056b0c8 are other views.
- Reactors (measured after the steps): winmain FUN_004a2440, SaveGame::LoadSlot, Car::SunFactor, ModelObject::CheckTriangles stayed exact.
  LoadConfig 0x411600 (6 bytes) and SnowFall 0x474c50 (4 bytes) flipped with the unk_481390.h change.
  - LoadConfig k-probes (typedefs at the top of unk_411600.h): exact at +2, +3, +6, off at +1, +4, +5, +7, +8. Settled with two real Stage words
    typed at the end of StageConfigLoader's pad24b8 (pointCount 0x24d0, sounds24d4 0x24d4; +2), tagged fakematch like iterations 236 / 239 / 240.
    Tried: SOwnedSet retirement in stage.h alone (6 bytes), and with four typed words (npfRecs..sounds24d4, 9 bytes): reverted.
  - SnowFall: the iteration 177-180 / 236 / 239 tie: FillSnowVerts back to `int j = n; while (j--)` (tagged fakematch, dated).
  - The later MenuGame::FUN_00437770 retirement kept winmain and LoadSlot exact.
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline except seven
  renames (Game::GetMenuItems, StartMusic, SwitchMusic, Update, UnlockCarsForRank, UnlockCarsForRankEach, ShowCountryVideo); reloccheck 105
  findings, 0 definite (finding set unchanged); relocset 6; ehcheck 500 identical / 2 definite (unchanged); phantoms 549 -> 544 definite (the five
  GameView rows of unk_481390.h and MenuGame::FUN_00437770 gone). Re-keyed, not new: the 0x432c00 rows: GameView::FUN_00432c00 (unk_403230.cpp)
  now names real Game::Update, and the view declaration MenuGame::Update (unk_450ee0.h) is the row the GameView::FUN_00432c00 row of
  unk_481390.h was (the definition moved to the real class). Every `//` line of the main repo's versions of the changed files is present.
- Leads: MenuGame = Game (37 files; removes the `((Game*)m_game)` interim casts and the MenuGame rows; Game's prerequisites make it a header
  round); loading_replay.h's NetRace copy (then unk_403230.cpp's GameView goes); GameCacheView (LoadTask view of the texture caches) and the raw
  DAT_0056b0c8 offset views listed above; GameSound (MenuGame::Play) is SoundSource.
- Merge review (iteration 241): accepted. GameView retired into Game (13 casts gone, 7 Game methods named); phantoms 549 -> 544.
  Judgement accepted: 0x432c00 is defined as Game::Update; the MenuGame::Update declaration on the view stays (18 callers) and
  replaces an equivalent phantom row — it goes with MenuGame = Game (next), as do the five tagged `((Game*)m_game)` interim casts.
  Steering kept, tagged: LoadConfig +2 typed Stage words in StageConfigLoader's pad; SnowFall's loop spelling (the recurring tie).
- 2026-12-15 (after iteration 241, user direction): the user's goal is 100% byte-exact as the base for a cross-platform Rust
  rewrite. The loop now aims directly at the 61 NONMATCHING functions: type/structure work in their own TUs and classes (real types
  move codegen — Vec3 operator=, Stage types), size-cause functions first (35 of 61; most likely to hide logic differences), one or
  two Opus agents per round each owning one or two functions. Global phantom/stand-in cleanup only where it serves those functions.
  tools/patch_exe.py (hooks our compiled copies into a runnable exe) is the later functional check — never launched visibly.

## Iteration 242 (ProjectMeshes, ReadBatch) (2026-12-15)

- **Real vertex types fixed ReadBatch's register swap.** ModelFile::ReadBatch 0x4b1af0: 969 / 970 bytes, 455 differing -> 970 / 970, 86.
  The batch readers now allocate `new EffectVertex[n]` (include/unk_47c460.h; same 0x2c-byte vertex with empty ctor/dtor, relocset clean),
  read each vertex record into a typed record temp (EffectVertex for BATCH, a new 0x24-byte Batch2Vertex for BATCH2: the EH state 2 the
  original has) and copy fields (`v[i].position = rec.position; ... v[i].u2 = rec.u;`), and read the triangle record into a plain
  function-scope `unsigned short tri[4]`. BmfVertex, TriBuf and TmpN are in `#if 0` (dated). The long-standing file=ebx / ntris=ebp swap
  (all earlier notes) came from the raw `unsigned int* q/r` dword views: the typed copy gives the original's registers with no steering.
- **TriBuf was not needed.** A function-scope `unsigned short tri[4]` keeps the loads after the `*p++` stores like the original (only a
  block-scope array lets VC6 CSE them: 954 bytes), and has no EH state: ehcheck --nonmatching now reports the same structure (13 states).
  Iteration 220's "601, worse" for a dtor-less TriBuf was the swap alone (insdiff showed no other difference).
- ReadBatchSmall 0x4b1ec0 stays exact in the same typed form, and its volatile stores, `a` copy, TmpN<9> and word-5 cursor are gone. One
  steering line is left, tagged `// fakematch:`: a named colour `DWORD c = rec.color | 0xff000000;` (without it, 86 bytes differ - the
  same scratch-rotation hunk as ReadBatch's).
- **Scratch rotation lever (observed):** a value held in a named local (or an inline helper's parameter) is register-allocated outside the
  eax/ecx/edx rotation, so the NEXT temp reuses eax; the same value as an expression temp advances the rotation by one. In ReadBatch the
  original's u load after the colour store gets eax (the named-colour behaviour), but in Big a named colour also flips file/ntris back
  (969 / 601, the swap only) while in Small it does not. Big and Small are now the same source except the record type and Read sizes,
  so the deciding difference is still unknown. Not a tie mechanism: 0..60 file-scope / 1..13 block-scope typedefs, renames of file /
  ntris / i, record and Read sizes, and Small-before-Big order all leave the registers unchanged; an extra live `ReadModelInt(file)` does too
  (not a close weight call). With the named colour, indexed tri stores (`idx[i * 3 + k]`) keep file=ebx but strength-reduce to one pointer
  (447). Remaining in ReadBatch: that rotation hunk and its follow-ons (loop 2, tail, string block register names).
- ParallelShadow::ProjectMeshes 0x471ab0: no change kept (~5 compiles). From the original listing: after the kind1c test it stores
  table->records[i] to a slot before the count / triangleCount loads; i lives in ebp (homed in a slot) and that ebp is also the zero for
  both At(i) calls and the `begin == 0` arm. Hoisting `faces = table->records[i]` there: 1789 / 1111 / insdiff 230 (was 1792 / 1059 / 224);
  with `for (; i < count;)` 1779 / 1141 / 240. Lead: the zero-in-ebp is the i variable kept live from `unsigned i = 0` through the At()
  calls; what makes VC6 give i (not obj) the callee-saved register is still open.

## Iteration 242 (SlotMenu::Frame, ScanObstacles) - 2026-12-15

- **SlotMenu::Frame 0x44ed90: 3384 -> 3386 B (original size), 223 -> 1 differing byte.** The AppendChar hunk (the -2 gap of ~10
  rounds) was the inline depth/shape of the std::string stand-in, not the expression: C_Str::AppendChar is now the header's two
  levels, `operator+=(c) { append(1, c); }` -> `AppendN(unsigned count, char ch)` with `0 < count &&` and the count in the memset
  (either one as a literal 1: back to 3384 B), and _Eos as an inline helper through `char_traits::assign(ptr[len = n], char(0))`
  (EosInline; the plain `ptr[len = n] = 0` leaves the movsx after the len load, 9 B). Lever for other stand-ins: model an
  expanded std::string member with the header's own nesting and parameters; a hand-flattened body schedules differently.
  Left: the _Eos store `mov [edi+ecx],0` (n base, ptr index) builds as `[ecx+edi]`. Every count-parameter form gives ptr base, the
  literal-1 forms and the Erase sites give n base. Not a symbol-count tie (0-8, 12..60 typedefs before Frame; 1-8 unused locals:
  no flip); ~30 Eos/append spellings listed at the function. Real `text += c` inlines _Grow (3448 B).
- **AIDriver::ScanObstacles 0x49ffa0: 520 -> 511 differing bytes (1146 vs 1149 B).** Types: the bodies are the real CarBody
  (position, `vel` Vec3 at 0x1cc, forward = local.m[8..10]) instead of the AiBody view (bytes identical). `obstacleCount = 0`
  before the ownCar/own loads fixes the first hunk. The dead `unk0.y` copy and the original's ob base +8 come with
  `ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;` (or `obstacles[i].unk0 = ...`), but VC6 then merges the two `valid = 0`
  exits (1138-1139 B) in every exit spelling tried; the open question for the size gap is what keeps those two blocks apart.
  Left also: call-arg scratch registers of the Vec3 operator calls, the lea [ebp+0x1cc] CSE in the own-speed dot product, fcom.
- **Header change for the next round (include/unk_481390.h, not done: include/ was owned by another agent):**
  `void BuildObstacleCorners(Obstacle* ob, CarBody* src);` (src->boxMin/boxMax are CarBody's bounds at 0xa0/0xac (SceneNode::boundsA
  fields), src->matrix is local.m); then the last `(AiBody*)ocb` cast in ScanObstacles and the AiBody view (with its Forward()
  method) can go. Measure BuildObstacleCorners 0x4a1390 (exact today) and ScanObstacles after it.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite (unchanged); phantoms 544 definite (unchanged). Only src/unk_44ea60.cpp and src/unk_49fee0.cpp
  changed; every `//` line of their main-repo versions is present. ~140 single-file compiles.
- Merge review (iteration 242, first round aimed at the 61): both accepted. SlotMenu::Frame 223 -> 1 differing byte at the original
  size (the std::string stand-in shaped like VC6's own AppendChar -> AppendN(1, ch) nesting; last byte is the _Eos store's base/index
  order). ModelFile::ReadBatch 455 -> 86 at the original size (typed EffectVertex records fixed the file/ntris register swap; EH now
  matches); ReadBatchSmall stays exact with less steering (one tagged named colour). ScanObstacles 520 -> 511 on the real CarBody.
  ProjectMeshes unchanged (1059). Next header step from w2: declare BuildObstacleCorners(Obstacle*, CarBody*) to retire AiBody.

## Iteration 243 (SlotMenu::Frame, ScanObstacles) - 2026-12-15

- **AiBody's users are gone; the struct stays for the count.** include/unk_481390.h declares `BuildObstacleCorners(Obstacle* ob, class
  CarBody* src)`; src/unk_49fee0.cpp reads the real CarBody everywhere (CheckObstacles `body->vel`, ScanObstacles without the
  `(AiBody*)ocb` cast, FUN_004a0e60 `vel.z / vel.x`, FUN_004a1050 and BuildObstacleCorners `boundsA.a` (min) / `boundsA.b` (max) at
  0xa0 / 0xac, `local.m`, `position`). All six exact functions of the file stay exact (BuildObstacleCorners 0x4a1390 286 B);
  ScanObstacles unchanged (1146 / 1149 B, 511). The parameter change alone is neutral for the six reactors.
- **Removing the AiBody struct is about -21/-22 symbols** before the reactors: FUN_004a2440 (winmain.cpp, 1973 differing) and
  StageConfigLoader::LoadConfig 0x411600 (9 differing) flip; SnowFall, LoadSlot, SunFactor, CheckTriangles stay exact. Typedef probes
  after the removed struct: k = 21 and 22 restore all six, k = 23 flips LoadConfig and SnowFall::SnowFall 0x474c50 (4 B). No natural
  21/22-weight real declaration was found for this header (the views it still holds - OverlayImage = LoadingScreen, SessionObject =
  VidImage, LoadTask = TextureCacheState - are removals, and retiring them touches unk_4303e0/unk_4856e0/unk_445e80/unk_452530). So
  AiBody stays defined but unused, tagged `fakematch:` (dated) in the header; retire it together with one of those view retirements
  (combined delta -64) or with a real +21/22 set.
- **SlotMenu::Frame 0x44ed90 (still 1 byte, the _Eos `[edi+ecx]` vs `[ecx+edi]`).** The stand-in already has VC6's <xstring> shape
  (checked against toolchain/vc98/include/xstring: `operator+=(_E)` -> `append(1, _C)` -> `_Eos(_N)` = `_Tr::assign(_Ptr[_Len = _N],
  _E(0))`). The real std::string does not give the n base either: `labels[m_selected].text += c` plus 8 trailing inline calls (probe)
  calls _Grow like the original and stores `[ecx+edi]`. Standalone probes (/O2 /Oa /G6 /GX): the operand order of `ptr + len` (fill)
  and `ptr + n` (_Eos) is decided per function, not per site: in a loop that appends a char, a std::string local with two `c_str()`
  calls before the loop flips BOTH stores to len/n base; a local with only a destructor, a char buffer or the string alone does not.
  In the original Frame only the _Eos store is n base (the fill keeps ptr base), so it is not that switch alone. No change from:
  plain `ptr[len = n] = 0` in EosInline (9 B), ResizeB as the header's `resize(n)` -> `resize(n, char())` with `erase(pos, m = npos)`
  parameters, 1-16 nested inline calls in an unused local at the top of Frame. Lead: what per-function state orders commutative
  address operands (the c_str() probe is the only flip found; compare it with the original's other std::string expansions in Frame).
- **AIDriver::ScanObstacles 0x49ffa0: 511 unchanged.** The u3 form (`ob->unk0 = ocb->position; obstacles[i].unk0.y = 0;`) gives
  1139 B / 505 with the exits merged; with it the six unk4c store orders, the y = 0 store after `side = 0` and one combined condition
  (1138 B, one exit) change nothing. The original's two exits differ only by register (ob loaded into ecx at exit 1, right after the
  `cmp [edi+0x164],ecx` with ecx = 1, and eax at exit 2), so the merge is a register tie of the u3 build, not a source-shape question.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 544 definite. Changed: include/unk_481390.h (parameter type + dated fakematch comment on
  AiBody), src/unk_49fee0.cpp (CarBody reads, dated lines), src/unk_44ea60.cpp (dated line only). ~95 single-file and probe compiles.

## Iteration 243 (FUN_00417540, FUN_00456b10) - 2026-12-15

- **Stage::FUN_00417540 0x417540: 2334 -> 2338 B (orig 2332), 1802 -> 1548 differing; every frame slot now the original's.**
  The 12-byte frame surplus (0x9c vs 0x90) was three 4-byte float locals (player x / z, record z) that cannot reuse a 12-byte
  slot (a local reuses a dead slot only at >= half its size, "Stack slot sharing" above): read as 12-byte AVec copies `pp` / `q`,
  member-wise, they land in n2's and down's slots as in the original (pp.x / pp.z at -0x18 / -0x10, q.z at -0x58) and VC6 drops the
  dead member stores itself (the original's lone x / z or z copies). Lever: **a float local at a 12-byte object's member offset in
  the original is a member of a dead-member-eliminated struct copy, not a scalar.**
  Then: dv as `AnimVec dv(body->position)` (a converting ctor: the state store after the copy, x forwarded into the subtract),
  `lo = POS; hi = POS; lo.x -= ..; rad = ..` (block exact, Erase args as the original), `a = POS; b = POS;` before both y adds
  (the forwarded a.y, b.y reloaded: VC6 forwards a copied member into the next x87 op only when no other copy intervenes),
  `SV->trace.sphere = &sph` through this, the f4 <= fade arm first, AVec::Length as one sqrt expression, a 1023.0f literal (a
  named DAT keeps the constant first: fld const; fmul member), and the frontNormal / backNormal / ray names (n1 / n2 / down tie in
  weight; the name decides, iteration 70's rule: 2 of ~14 name triples tried gave the original's order). int puns of POS / dv / sph
  are gone; obj is the ModelObject (boundsA.a.z / b.z, local.m rows, position). Not kept: moving `dir.y = 0` after the subtract
  (same bytes as written before, but our build then really zeroes y; the original's store sits between the y load and the
  y store, probably (inference) the original source zeroed it after and /Oa reordered it against the pointer accesses: behaviour of the binary is
  y = r4 - r1, kept as written). Left: DIR / ov copies store x direct before the `lea` (the original materialises the pointer
  first; every reference / pointer / helper form fuses the copy into the subtract), ph `fst ph; fst member` order, POS += r0
  operand order (VC6 normalises every spelling), register choices (scan loop, mode-2 path, ms in ebx).
  Header lead (not done, include/ owned elsewhere): Car is incomplete in unk_416f30.cpp: including include/unk_45e480.h there
  clashes (C2011 NetSession from unk_4843e0.h, ModelFile from unk_4af950.h, both also defined in unk_45e480.h's include chain).
  Once those duplicate class definitions are unified, `int car` / `*(CarBody**)(car + 0x24)` become `player->car->body`.
- **ViewManager::FUN_00456b10 0x456b10: 3485 -> 3491 B (orig 3489), 2068 -> 865 differing, insdiff --norm 319 -> 238.**
  `TriCollector* trace = &buffer;` declared at the Erase with the Erase arguments read through it: VC6 folds the arguments to
  [this+0x224 / 0x228] (the original's edi-based loads) and the late `lea` gives trace esi and the look pointer ebx, the cam/trace
  register swap open since 2026-11-13. (Declaring trace early and assigning it there: no effect; Erase args via `buffer.`: no swap
  fix.) The `cam` alias of look is dropped (identical bytes). Left: zoneFov fld/fstp, lo/hi loads hoisted into the radius sqrt,
  view 6 / look-at row2 x87 forwarding, x-held inv in the normalises, `this` slot rank (-0x10 vs -0x1c).
- Merge review (iteration 243): both accepted. FUN_00456b10 2068 -> 865 (trace pointer at the Erase call fixes the cam/trace
  register swap open since 2026-11-13); FUN_00417540 1802 -> 1548 with the original's 0x90 frame (new lever: a float at a 12-byte
  object's member offset is a member of a struct copy, not a scalar). Name tie noted: frontNormal/backNormal/ray were chosen among
  descriptive names because VC6 breaks the slot-order tie by name — documented at the site; tag it `// fakematch:` if the function goes
  exact. AiBody stays defined but unused (tagged residue): removing it is -21/-22 symbols and flips FUN_004a2440 and LoadConfig; retire it
  together with OverlayImage/SessionObject/LoadTask (combined about -64) or with a real +21/22 set. All AI code reads the real CarBody.
  Behaviour kept honest: dir.y = 0 was not moved (moving it changes what the build computes). Next header lead: unify the duplicate
  NetSession/ModelFile definitions so unk_416f30.cpp can include unk_45e480.h (Car typed, raw +0x24 body offset goes).

## Iteration 244 (duplicate classes, FUN_00417540) (2026-12-15)

- **NetSession: one definition (include/unk_4843e0.h).** rallytrophy.h's opaque copy (`#ifndef UNK_4843E0_H`) is in `#if 0` under a dated
  line and replaced by `class NetSession;`. Every TU that uses NetSession already included unk_4843e0.h, so unk_4843e0.h may now come after
  rallytrophy.h (the C2011 that kept src/unk_416f30.cpp from including unk_45e480.h). Tried first: `#include "unk_4843e0.h"` in its place
  (LoadConfig 3 bytes off, not exact either). Reactor: only LoadConfig 0x411600 flipped (6 bytes); k-probes (typedefs before unk_411600.h):
  exact at +5, +8, off at +1..+4, +6, +7. Settled with four real Stage members typed in StageConfigLoader's pad6b4 (waterfallLoaded,
  waterfallTex[2], river1Loaded, river1Tex[2] at 0x85c..0x874, names from include/stage.h; +4 members +1 pad = +5), tagged `fakematch:` (dated).
- **ModelFile: one definition (include/unk_4af950.h).** unk_45e480.h's Car-side copy is in `#if 0` (dated) with `class ModelFile;`; the
  members follow the users: `parts` is `std::vector<ModelFilePart*>` (the car, MeshSet::Load and the stage read the root nodes as model
  parts; was `std::vector<EntryMesh*>`, which only served Attach's `(MeshVec*)&parts` cast, still there), `blocks` `std::vector<void*>`,
  `objects` `std::vector<SceneNode*>` (Attach attaches them as SceneNodes; Car, LoadDriver and Stage::Load delete them through the virtual
  destructor, as PolyObject* did; was `void*`). src/unk_45e480.cpp and src/unk_452b20.cpp include unk_4af950.h; the constructor's material
  list is the loader's `List<Sprite*>*`, so the seven car call sites pass `(List<Sprite*>*)&materials`, tagged interim view casts (Car::materials
  is CarList<MaterialSprite*>, same layout and AddTail 0x4aecf0: goes when CarList is List; LoadDriver read the LoadDriverView's BYTE[4] copy
  before, now Car's own member). Both TUs byte-identical; no reactor moved (winmain, LoadSlot, SunFactor exact).
- **NetRace: loading_replay.h's copy retired** (`#if 0`, dated): session is RaceMode::m_localPlayer, unk28 / unk2c RaceMode's, FUN_00485f60
  RaceMode::AddPlayer, FUN_0048f600 ReplayRace::Load. src/unk_403230.cpp includes unk_481390.h (`*(int*)(session + 0x17ec) = v` is
  `m_localPlayer->unk17ec = v`) and, with Game's prerequisite headers, unk_4303e0.h: its one-method GameView is in `#if 0` and LoadScreen::Draw
  calls `DAT_0056b0c8->Update()` (Game::Update 0x432c00). All 9 functions exact. Not done: src/unk_403c90.cpp cannot include unk_481390.h
  yet (probe: C2011 CarBody and Stage: its CarBody view is Car (recorder 0x1bed0, snapshot[1] 0x1c874), ReplayCar is Player, and a one-method
  Stage stub), so the loading_replay.h lines moved verbatim into that TU as its local view (dated), until those three views go.
- **Car typed in unk_416f30.cpp.** The TU includes unk_45e480.h; Stage::FUN_00417540's `car` is `Car*` and both body reads are `car->body`
  (the `*(CarBody**)(car + 0x24)` offsets are gone, bytes identical; Stage::Load / Reset / NearSphere and the vector instances stay exact).
- **Stage::FUN_00417540 0x417540: 1548 -> 1547 differing (2338 vs 2332 B), insdiff --norm 431 -> 426.** w139c / w13a0 are floats (the
  AnimWord int/float union is in `#if 0`): one POS += operand order (y) became the original's. Byte-identical pun removals: dir.y = 0.0f,
  `SV->cur = idx`, REC(i) as a typed index. The commutative fadd operand order of POS += r0 moves with unrelated type changes (union -> float
  fixed y; float copies of pos from r[3..5] flip it back) but not with 1-5 block-scope typedefs or 0..hundreds of file-scope symbols (the
  unk_45e480.h include left the function byte-identical): an internal tie, not the mod-64 count. Other tries (no effect / worse) listed at
  the function. The ph block (`fstp ph; int copy to w13a0; fld ph` instead of `fst ph; fst w13a0`) is the +6-byte size gap; all three
  spellings (compound, ph local + store, chained) compile identically.
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline run except
  FUN_00417540 (1548 -> 1547); reloccheck 105 findings, 0 definite (finding file unchanged); relocset 6; ehcheck 500 identical / 2 definite
  (unchanged); phantoms 544 -> 543 definite (GameView::FUN_00432c00 of unk_403230.cpp gone; no new row). Every `//` line of the main repo's
  versions of the 11 changed files is present. ~110 single-file compiles, 2 full runs (baseline, final).
- Leads: unk_403c90.cpp's CarBody (= Car), ReplayCar (= Player) and Stage stub views, then its NetRace copy goes; ModelFilePart is ModelObject
  (bits = id 0x08, pivot = position 0x14, matrix = local 0x20, name 0x114, meshes 0x124; FirstMesh 0x4649b0) and CarList is List: with both,
  ModelFile::parts can be the real node type and the car-site casts go.

## Iteration 244 (ApplyDetailSettings, FUN_0041d7d0) - 2026-12-15

- **CarBody::FUN_0041d7d0 0x41d7d0: both cull loops now count up like the original, from a natural loop shape.** Written as
  `i = 0; if (ntris > 0) do { ...; i++; } while (i < ntris);`, VC6 keeps the up-counting `inc ecx; cmp ecx,reg; jl` loop
  with ntris spilled and reloaded each pass, instruction for instruction as the original (iteration 151 found only a dead
  `&ntris` escape for this). `for` and `while` forms are reversed to count-down loops; the do-while is needed in BOTH loops
  (loop 1 as `for` reverses again even with loop 2 as do-while). Lever: **a count-up loop whose bound the original reloads from a
  stack slot is a guarded do-while, not an escaped bound.** insdiff raw lines 955 -> 789, --norm 810 -> 812, size 6018 = before;
  differing bytes 3697 -> 4948 are positional (main-loop entry +3 instead of -9 against the original), judge by lines.
- **Frame-top finding (same function).** The original's slots f1 -0x1c, this -0x20, hit -0x2c, A -0x30, bt -0x34, hits -0x38,
  head+gen -0x3c appear as soon as the cull's mask variable `c` stops sharing gen's slot: then head (5 refs) joins gen instead
  of hits and every top slot is the original's except an f2/this swap (probes: one-expression mask test, single-exit Mask,
  `c = M0 & M1`). Ours c counts 5+ (its store is sunk into both arms of the inline Mask and `and [c],ecx` counts 2); the
  original's c is stored once after a join in eax (`and ecx,0x3f; mov eax,ecx` in the else arm), 4 refs. Every Mask/caller
  spelling tried that changes the join costs more in the mask code (raw 823-899), so none is kept. Lead: the source form of
  that eax join (an inline whose return temp is not coalesced with c).
- **MenuScreen2A8::ApplyDetailSettings 0x42a210: unchanged (161 / 38).** New data point: a local `DWORD* caps` plus a
  union {DWORD; 3-bit bitfield} with `u.w = *caps & 0xff` reproduces the original's register choice and schedule (value in
  ecx, `xor eax,eax` after the [6] load); only the `and ecx,0xff` is folded (159 B, one hunk). Adding a bitfield-struct copy
  keeps the `and` but moves the value to eax (163). An 8-byte caps struct copy loads the dword but folds the mask and adds a
  frame (`sub esp,8`). Header lead: none (GetCaps' DWORD* type is not the issue; the struct-copy forms need a frame).
- ~45 single-file compiles.
- Merge review (iteration 244): both accepted. One definition each for NetSession (unk_4843e0.h), ModelFile (unk_4af950.h) and
  NetRace (unk_481390.h; one dated local copy left in unk_403c90.cpp until its CarBody/ReplayCar/Stage views go); FUN_00417540 on the
  real Car (raw +0x24 gone), 1548 -> 1547; unk_403230.cpp's GameView retired; phantoms 544 -> 543. Steering kept, tagged: LoadConfig
  +5 real Stage members in StageConfigLoader's pad6b4. Interim, tagged: seven `(List<Sprite*>*)&materials` car-site casts — next
  round makes CarList = List so they go. FUN_0041d7d0: do-while cull loops accepted although differing bytes rose 3697 -> 4948 — the
  loops now count up with the original's instructions (raw aligned lines 955 -> 789); the byte rise is the main-loop entry shifting
  12 bytes; behaviour identical. The w1 agent reported one read-only `git status` in its workspace (no effect).

## Iteration 245 (CarList, ModelFilePart, AiBody) (2026-12-15)

- **CarList = List: refuted by the destructor, reverted (no change kept).** Tried: Car::materials/materials2/materials3 as `List<Sprite*>`
  (the seven `(List<Sprite*>*)&materials` casts gone), `List<T>::Node::Next()` / `Data()` declared in rallytrophy.h (0x464990 / 0x4649a0 as
  `?Next@Node@?$List@PAVSprite@@@@QAEPAU12@XZ` / `?Data@...`), MaterialIter on List<Sprite*>::Node. The Node declarations are neutral for all six
  reactors, the Car ctor (8622) and unk_452b20.cpp are byte-identical; but ~Car 0x461a40 goes 2276 -> 2285 B / 373 differing: the three member
  destructors expand List's `RemoveAll()` loop, which reloads m_head after the node stores (`mov eax,[edi]`), where the original keeps the next
  node in a register (`cmp ecx,ebx; mov eax,ecx`), exactly CarList's `head`-local loop. With List's destructor written in CarList's form ~Car is
  exact but the four other List destructor expansions flip: List<SoundSource*>::~List 0x49ad30 (101 / 102 B, 80), ModelCacheState::~ 0x4ade80
  (203 / 205, 94), TextureCacheState::~ 0x4aee20 (150 / 151, 90), ~RenderPluginLoader 0x4bbe20 (319 / 320, 174): they reload m_head as the
  original does. So the original has two list destructors (with ~Stage's out-of-line RemoveNode 0x414490 loop a third shape, iteration 230):
  CarList is a template of its own (with the Next/Data accessors), not List. `delete node->data` in ~Car (the compiler's ??_GSprite for
  0x462330) is inlined by our VC6 (2315 B / 1124) where the original calls 0x462330: MaterialSprite::ScalarDelete stays. Lead: the loader's
  list parameter (ModelFile 0x4af950, inline AddTail only) may be the CarList template (Stage::list98 is the third shape): retyping
  ModelFile::materials / the ctor parameter to CarList<Sprite*> would drop the car casts; needs CarList in a shared header (reactor count) and
  the car lists as CarList<Sprite*> (then ~Car's ScalarDelete needs the MaterialSprite view or the real ??_G call, see above).
- **ModelFilePart is ModelObject (landed).** include/unk_45e480.h's ModelFilePart is in `#if 0` (dated); ModelFile::parts is
  `std::vector<ModelObject*>` (include/unk_4af950.h); `MeshNode* ModelObject::FirstMesh()` 0x4649b0 is declared on ModelObject
  (include/model_object.h) and defined as such in src/unk_45e480.cpp. Car ctor: bits -> id, pivot -> position.x/y/z, matrix -> local,
  name -> name.ptr; every `(const ModelObject*)part`, `(ModelObject*)part` and `((ModelFilePart*)body)->FirstMesh()` cast is gone (13661 / 8622
  unchanged). src/unk_452b20.cpp: LoadDriverObject (a ModelObject view, ctor 0x4a6910) retired: `new ModelObject(part)`, LoadDriverView's
  four driver members are ModelObject* (LoadDriver exact). Reactor: only LoadConfig 0x411600 flipped (6 B, the +1 FirstMesh declaration).
- **AiBody, LoadTask, SessionObject retired from include/unk_481390.h (landed; OverlayImage not: its users include src/unk_4303e0.cpp, owned
  by another agent this round).** LoadTask is TextureCacheState (unk_491fb0.cpp: the task locals, and Game::textures1 / textures2 directly:
  the GameCacheView / ObjA views are in `#if 0`, `DAT_0056b0c8->models.Reload(...)` is ModelCacheState::Reload 0x4ae1f0); SessionObject is
  VidImage (GrabFrame, RaceSession::m_unk28, the F12 screenshot `new VidImage(frame, 0)`); 0x4ac730 is `int VidImage::Save(const char*)`
  (src/unk_4aaca0.cpp: the fastcall SaveImageTga(ImgW5*, int, name) with the unused edx was this thiscall member; same bytes; the old body is in
  `#if 0`, its unk_4ab910.h prototype too). Reactors after both steps: LoadConfig (9 B) and SnowFall::SnowFall 0x474c50 (4 B) flipped;
  FUN_004a2440, LoadSlot, SunFactor, CheckTriangles stayed exact.
- **Settled with the known levers (tagged, dated):** SnowFall: FillSnowVerts' loop is `for (int j = n; j > 0; j--)` again (the iteration
  177-241 tie). LoadConfig: four more real Stage members typed in StageConfigLoader's pad874 (river2Loaded, river2Tex[2], lakeLoaded,
  lakeFrames[0x20] at 0x874..0x904, include/stage.h), +4 declarations; k-probes (typedefs before unk_411600.h) after the retirements: exact
  at +2, +4, off at +1, +3, +5, +6 (+2 alone had settled the ModelFilePart step).
- Not done: OverlayImage = LoadingScreen (needs three renames in src/unk_4303e0.cpp: lines with `new OverlayImage` x2 and
  `OverlayImage* renderer = ((Game*)this)->background;`, plus unk_4303e0.h / unk_445e80.h member types and unk_4856e0 / unk_445e80 /
  unk_452530 users; re-measure LoadConfig / SnowFall / FUN_004a2440 after it); unk_403c90.cpp's CarBody / ReplayCar / Stage views (budget;
  ReplayFiles::Load 0x403ca0 is an inline-budget-sensitive 27-byte near miss, include unk_481390.h there only with a measured plan).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline run (sizes and
  differing bytes); reloccheck 105 findings, 0 definite (finding file unchanged); relocset 6; ehcheck 500 identical / 2 definite (unchanged);
  phantoms 543 -> 538 definite (LoadDriverObject ctor, LoadTask::Step, SessionObject ctor / dtor / Save gone; no new row). Every `//` line of
  the main repo's versions of the changed files is present. Changed: include/unk_45e480.h, unk_4af950.h, model_object.h, unk_481390.h,
  unk_4aaca0.h, unk_4ab910.h, unk_411600.h; src/unk_45e480.cpp, unk_452b20.cpp, unk_491fb0.cpp, unk_4aaca0.cpp, unk_474c50.cpp.
  ~78 single-file compiles, 2 full runs (baseline, final).

## Iteration 245 (FUN_00433bc0, Slot3) - 2026-12-15

- **Screen1378::Slot3 0x43b1d0: frame 0xa4 -> 0xb4 (orig 0xb8) from `char buf[32]`.** The original's itoa buffer starts at
  bottom+0x98 (`lea ecx,[esp+0xac]` with one push in flight) and the 16 bytes above it (0xa8..0xb8) are never addressed anywhere
  in the function: one 32-byte buffer, not 16 + a phantom. EH states 1-3 (white, uv, pos) now sit at the original's frame offsets;
  bytes unchanged (5008 / 3088). Lever (as iteration 70 said for slots): **an unaddressed hole at the top of the original frame is an
  array that is bigger than ours; read the `lea` of the buffer and check whether anything addresses the bytes above it.**
- **Slot3 button loop in the house idiom** (`int selected = (j == m_selected); Color col; if (selected) ... else ...`, the form of the
  exact menus in unk_43c590 / unk_43f9e0 / unk_4266c0 / unk_43d770 / unk_427600 / unk_4295c0): the sel/col block is now the
  original's (xor / sete / cmp eax,ebx / state-5 store). 5008 -> 5015 B, insdiff --norm changed lines 787 -> 778, differing
  3088 -> 3101 (positional). The iteration-117 "one-use sel temp" rejection does not apply: it is the corpus's own form.
- **Slot3, what is left is one allocation decision.** The last 4 frame bytes are slot sharing: the original's lobby `Color col` has
  its own slot (bottom+0x50) and hh shares rowTop's (0x30); ours col shares rowTop and hh shares colD (0x34), because ours hoists
  colD into ebx through the lobby loop where the original keeps big in ebx (loaded once after Unlock, through the loop and the
  session rows). Probes: without the trailing `big->SetScale` big gets a loop register (its function-long live range is what
  loses); with colD inlined, ebx takes the pooled 0xffffffff, not big. In the rows the original spills the append text (length
  esi, total ebp, big ebx); the <xstring>-shaped two-level append (`append(s)` -> `append(s, n)` with `_Grow(_N = _Len + _M)`,
  `_Eos(_N)`) gives the original's instruction shape but total takes ebx and big is spilled (4955 B / 885 / 2805, = the 12-13 form).
- **Game::FUN_00433bc0 0x433bc0: state loop back to `for (;;) { switch ...; if (state >= limit) break; }` on control-flow
  evidence.** The original's case 0 success path jumps straight to the switch dispatch (`jmp 0x433c20`), past the loop test; a
  `continue` in `while (state < limit)` jumps to the test (VC6 does not thread 1 < limit; our while build shows it), so only a
  loop whose top is the switch has the original's edge. This undoes iteration 147's metric gain (1844 -> 1840 B, 1297 -> 1355
  differing, insdiff --norm 421 -> 426 lines); register map unchanged.
- **FUN_00433bc0 lead: the loop skeleton is reachable.** With all three case-3 accesses through `GameScreen59E4* cars =
  &screen59e4;` (probe, not kept) the build has the original's whole state-loop skeleton: entry `jmp` over a back-edge
  `xor zero,zero`, `push 0; push 0` immediates in case 3, case 1's stage store not tail-merged, and the exact size 1848; but
  SelectedValue is then read as [cars+0x22c] where the original reads [this+0x5c10], and with only Run/SelectedClass through the
  pointer VC6 folds it back (identical bytes). So in the original the &screen59e4 CSE temp takes ebx in case 3 because esi (state)
  is not free there, and the pooled zero is evicted and re-zeroed on the back edge. No source form found that keeps state live
  across that call (`state++` folds: VC6 knows state == 3 inside the case). Register names of limit/rally are not a tie (five
  renames, identical bytes); limit's scope, index-expression spellings, and defaulted Run arguments (header prototype in a scratch
  copy) change nothing.
- Header lead (not done, include/ owned elsewhere): GameScreen59E4 in include/unk_4303e0.h is a view of StageScreen
  (include/unk_420490.h; same ctor 0x4205e0, dtor 0x420730, 0x421e30 = StageScreen::Start, `selected` = carSel[0], entries = list,
  value = pairIndex 0x22c). calls.py names the case-3 target StageScreen::Start. Start ends `call 0x421fa0; pop esi; pop ebp;
  ret 0xc`, i.e. `return Layout();` (int, -1 on back), while src/unk_420490.cpp defines it void: fix that return type, then
  case 3 can call the real `screen59e4.Start(...)` and the view goes.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 543 definite. Changed: src/unk_43a390.cpp (buf[32], button-loop idiom, dated line),
  src/unk_4303e0.cpp (for(;;) state loop, dated line). Every `//` line of the main repo's versions is present. ~75 single-file
  compiles (one with a scratch header prototype, reverted), 1 full run.
- Merge review (iteration 245): both accepted. CarList = List disproved (the original has two list templates: List's RemoveAll
  reloads m_head, CarList keeps the next node in a register; unifying breaks ~Car or four List destructors) — the seven tagged
  `(List<Sprite*>*)&materials` casts stay until the loader's parameter takes the CarList template. ModelFilePart = ModelObject
  (Car ctor casts gone, LoadDriverObject retired); AiBody, LoadTask (= TextureCacheState) and SessionObject (= VidImage, Save 0x4ac730)
  retired; phantoms 543 -> 538. Steering kept, tagged: LoadConfig +4 real Stage members in pad874; SnowFall loop spelling (known tie).
  Slot3 (buf[32] from the frame evidence; sibling-menu button idiom) and FUN_00433bc0 (for(;;) loop: the original's case-0 path jumps
  to the dispatch past the test) accepted although differing bytes rose — both are evidence-backed structure with fewer differing
  instructions in Slot3. Next: StageScreen::Start returns int (tail call to Layout) so FUN_00433bc0 case 3 calls the real Start and
  GameScreen59E4 retires; OverlayImage needs unk_4303e0.cpp renames. Both agents reported an attempted read-only git command (one denied).
  The two `(TextureCacheState*)((char*)stage + 0xd4)` lines in unk_491fb0.cpp predate this round (were LoadTask*); Stage::texCache (0x0d4) is that member — lead: `&stage->texCache`.

## Iteration 246 (StageScreen::Start, CarList loader, texCache) (2026-12-16)

- **StageScreen::Start 0x421e30 returns int (landed).** Its tail is `call 0x421fa0; pop esi; pop ebp; ret 0xc`: `return Layout();`. The
  prototype is `int Start(MenuGame* game, int index, NetRace* race)` (was `void Start(DWORD game, int a, int b)`, kept in `#if 0`); the members
  it stores are `int player` (0x238, was unk238: Layout prints "%s %i: %s" with it) and `NetRace* net` (0x248, was `int unk248`: Layout's
  `((NetRace*)unk248)->ServiceNetwork()` cast is gone). src/unk_420490.cpp: all 22 functions exact, bytes unchanged.
- **GameScreen59E4 retired (landed): Game::screen59e4 is StageScreen.** include/unk_4303e0.h includes unk_420490.h; the view is in `#if 0`
  (dated). Run -> Start, numCars -> count (0x23c), SelectedClass / SelectedValue -> two inline StageScreen accessors `SelectedCar()`
  (`list[carSel[0]].car`) and `SelectedPair()` (`pairIndex`). Game::StartRace 0x433220 needs the accessors: with direct member access it
  goes 2456 -> 2444 B (DIFF; `this` takes edi instead of esi). Game::FUN_00433bc0 0x433bc0 case 3 uses direct member access
  (`screen59e4.list[screen59e4.carSel[0]].car`, `screen59e4.pairIndex`): **1840 -> 1848 B (the original size), 1355 -> 1091 differing,
  insdiff --norm changed lines 208 -> 159 (raw 406 -> 329)**; with the accessors there it stays 1840 / 1355. This is the iteration-245
  probe's size honestly (no `&screen59e4` pointer temp), but not its skeleton: the entry `jmp` over the back-edge `xor ebx,ebx` is still
  missing, the pooled zero is ebp (orig ebx) and limit stays in a register where the original stores it. Lead: the register map of the
  state loop now (zero/limit/rally), not the case-3 calls. No reactor moved (the 22 includers of unk_4303e0.h and the six reactors
  identical, although unk_420490.h adds ~100 declarations to them).
- **OverlayImage = LoadingScreen (landed).** include/unk_481390.h's OverlayImage is in `#if 0` (dated); RaceMode::m_image,
  Game::background (unk_4303e0.h) and the repair screen's overlay (unk_445e80.h) are LoadingScreen*; `new LoadingScreen(...)` and
  `SetBlend` (0x4a9280, was SetGrid) in src/unk_4303e0.cpp (3 sites), unk_445e80.cpp, unk_452530.cpp, unk_4856e0.cpp; rallytrophy.h's opaque
  LoadingScreen declares `void SetBlend(int source, int dest); // 0x4a9280`. Reactors: LoadConfig 0x411600 (9 B) and SnowFall 0x474c50 (4 B)
  flipped (net -11 declarations in their TUs). Settled, tagged and dated: SnowFall: FillSnowVerts' loop is `int j = n; while (j--)` again (the
  iteration 177-245 tie); LoadConfig: k-probes (typedefs at the top of unk_411600.h) exact at +3, off at +1, +2, +4; three more real Stage
  members typed in StageConfigLoader: lakeTex 0x904 (pad904 -> pad908) and npfRecs / npfCount 0x24c8 / 0x24cc (pad24b8[0x18] -> [0x10]).
- **CarList loader (landed): the seven `(List<Sprite*>*)&materials` casts are gone.** CarList moved verbatim (with its comment) to the new
  include/car_list.h (unk_45e480.h includes it where it stood; unk_4af950.h includes it). ModelFile's constructor parameter and member
  `materials` are `CarList<Sprite*>*` (the loader's ReadMaterial makes `new Sprite`; its four inline add-tail / scan node types in
  src/unk_4af230.cpp are CarList<Sprite*>::Node); Car::materials / materials2 / materials3 are `CarList<Sprite*>`, vec1bcc4 / vec1bcd4
  `std::vector<Sprite*>`, and src/unk_45e480.cpp's MaterialIter, PtrVec, ConstructPtr, PtrVectorOps, the ctor's material locals, the copy
  loop and the Node accessors (0x464990 / 0x4649a0, SYMBOLs now `?Next@Node@?$CarList@PAVSprite@@@@...` / `?Data@...PAVSprite@@XZ`) take Sprite.
  The stage passes `(CarList<Sprite*>*)&list98` (its StList stand-in cast, was `(List<Sprite*>*)`). MaterialSprite stays only for ~Car's
  three `static_cast<MaterialSprite*>(node->data)->ScalarDelete(1)` (the original calls the compiler's ??_GSprite 0x462330 out of line;
  our VC6 inlines `delete node->data`), tagged fakematch. Every function of unk_4af230 / unk_45e480 / unk_452b20 / unk_416f30 byte-identical.
  Reactor: winmain's FUN_004a2440 flipped (1973 B) — not by a plain count: undoing any one of (header guard, list member types, vector
  types) alone does not restore it; typedef k-probes right after the car_list.h include: exact at +1, +2, +3. Settled by moving the Car TU's
  node typedef into the header (`typedef CarList<Sprite*>::Node CarMaterialNode;`, tagged fakematch; named CarMaterialNode because
  src/unk_469630.cpp has its own MaterialNode view of the node — the first full run failed to compile that TU with the name MaterialNode).
  LoadSlot, SunFactor, LoadConfig, SnowFall, CheckTriangles exact. Lead: unk_469630.cpp's MaterialNode / MaterialData view is
  CarList<Sprite*>::Node / Sprite (Car+0xfac); retiring it lets the typedef return to the .cpp only if the count is re-settled.
- **texCache (not done).** unk_491fb0.cpp's `stage` is the compact Stage of unk_481390.h (no STAGE_FULL_LAYOUT), which cannot hold a
  TextureCacheState at 0xd4: texture_cache.h needs rallytrophy.h's List, included after unk_481390.h; adding the member to the compact Stage
  would also touch 108 TUs. Including stage.h in unk_491fb0.cpp means renaming its 0x1a4..0x1cc / 0x24d8 reads into StageScene / vec24d8
  members of other types (the context copies are int moves). Both `(TextureCacheState*)((char*)stage + 0xd4)` lines stay. Lead: give the
  compact Stage the texture cache once its users include texture_cache.h first, or move unk_491fb0.cpp to the full Stage.
- Result (full run + the failed TU and the 41 other unk_45e480.h includers recompiled after the typedef rename): MATCH 2024 / NONMATCHING 61 /
  DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline run except FUN_00433bc0 (1840 / 1355 -> 1848 / 1091) and the two
  renamed CarList Node accessor SYMBOLs; reloccheck 105 findings, 0 definite (finding file unchanged); relocset 6; ehcheck 500 identical / 2
  definite (unchanged); phantoms 538 -> 531 definite (GameScreen59E4 ctor / dtor / Run and OverlayImage ctor / dtor / SetGrid / Draw gone; the
  two CarList AddTail / RemoveNode rows moved from unk_45e480.h to car_list.h, no new row). Every `//` line of the main repo's versions of the
  changed files is present (moved CarList lines in car_list.h). Changed: include/car_list.h (new), unk_420490.h, unk_4303e0.h, unk_481390.h,
  rallytrophy.h, unk_445e80.h, unk_411600.h, unk_45e480.h, unk_4af950.h; src/unk_420490.cpp, unk_4303e0.cpp, unk_474c50.cpp, unk_452530.cpp,
  unk_4856e0.cpp, unk_445e80.cpp, unk_4af230.cpp, unk_416f30.cpp, unk_45e480.cpp, unk_452b20.cpp. ~130 single-file compiles, 2 full runs.

## Iteration 246 (ApplyDetailSettings, ProjectMeshes) (2026-12-16)

- **MenuScreen2A8::ApplyDetailSettings 0x42a210: unchanged (161 / 38).** Caps type audit: GetCaps() is `DWORD*` and the two other readers
  (OpenWindowAndCreateSubsystems `[1] & 8`, AutoDetectDetail `caps & 2`, `caps & 4`) use plain DWORD tests, so there is no evidence
  of a struct or BYTE member; a byte member would load `mov cl,[eax]`, not dword load + `and ecx,0xff`. No new spelling beyond the
  recorded ~40 (iteration 244 union form remains the closest: original register and schedule, mask folded, 159 B).
- **ParallelShadow::ProjectMeshes 0x471ab0: unchanged (1792 / 1059 / insdiff 222).** Head listing re-read: ebp is a shared zero
  (`xor ebp,ebp`, pushed for both At() calls, `cmp ecx,ebp` for begin, count store, `cmp [count],ebp`, i slot store), obj edi, list
  esi. A zero variable only stays a register when it IS the loop's i (zero out-ranks obj: i esi / obj ebx); a separate `z = 0` is
  constant-propagated. Comparing begin against the zero variable (`begin() == (MeshChunk**)i ? i : size`) reproduces the original's
  je/jmp arm order but folds the zero (1788 / 1085 / 222). ~9 single-file compiles; nothing kept.
- Merge review (iteration 246, first round after the weekly-pacing pause): both accepted. StageScreen::Start returns int (tail
  call to Layout), GameScreen59E4 retired, FUN_00433bc0 at the original size 1848 with 1355 -> 1091 differing; CarList moved to
  car_list.h and the loader typed CarList<Sprite*> (the seven interim casts gone); OverlayImage = LoadingScreen retired; phantoms
  538 -> 531. Steering kept, tagged: SnowFall loop spelling; LoadConfig +3 real Stage members; the CarMaterialNode typedef placement
  (winmain FUN_004a2440); StageScreen's SelectedCar/SelectedPair inline accessors (tagged at merge: StartRace exact needs them).
  texCache not done (unk_491fb0.cpp sees the compact Stage). The w1 agent's final full run was stitched (one TU recompiled after a
  typedef rename); the merge's full run below is the authority. ApplyDetailSettings: caps is a plain DWORD everywhere — the kept
  `and 0xff` is not a header type; ProjectMeshes: the shared-zero register only appears when the zero is the loop's own i.

## Iteration 247 (unk_491fb0 Stage, unk_403c90 views) (2026-12-16)

- **unk_491fb0.cpp sees the one Stage (landed).** The TU includes stage.h first (STAGE_FULL_LAYOUT); both `(TextureCacheState*)((char*)stage
  + 0xd4)` lines are `&stage->texCache`, `FUN_004701b0(&stage->unk1c4)` is `&stage->scene.ambientColor`, the speech thresholds are
  `StVec3* limits = &m_stage->vec24d8` (limits->x / ->y), and RaceSession::FUN_00493650's draw-context copies read Stage::scene members.
  StageScene (include/unk_40c830.h) is named after StageConfigLoader's ini keys at the same Stage offsets: pad0[8] -> flareAlphaScale 0x1a0 +
  fogMode 0x1a4, m08 -> fogColor (SceneDt4's member is the packed colour int, was float), m0c -> fog (near, far, density), m18 ->
  skidMarkColor, m24 -> ambientColor (old lines in `#if 0`). The compact DrawContext of unk_481390.h types 0x178..0x180 / 0x188..0x190 as
  float (copies, still integer moves: byte-identical, as iteration 153 measured). All 13 functions identical (FUN_00493650 5688 / 3496).
  The compact Stage of unk_481390.h is NOT retired: 17 other TUs still use it (unk_464ab0 / unk_459230 through their MirrorStage view too).
- Reactor: only LoadConfig 0x411600 flipped (6 B; +1 symbol from pad0 -> two members). k-probes (typedefs at the top of unk_411600.h): exact at
  +2, +3, +4, off at +1, +5, +6, +7. Settled with +3 real Stage members typed in StageConfigLoader (pad908 -> pad908 / carEnvTex 0x9e4 /
  trackRecording 0x9e8 / pad9ec), tagged `fakematch:` (dated).
- **RecList = RecPool (landed).** include/unk_4018f0.h's RecList (and RecNode) is in `#if 0`: Stop / Reset / Alloc were RecPool's, Append
  0x4018f0 is RecPool::Insert, and Save 0x401920 / WriteTo 0x4019e0 / Load 0x401a40 / ReadFrom 0x401b00 are declared on RecPool
  (include/unk_401000.h) and defined as such in src/unk_401270.cpp (old bodies in `#if 0` under the markers, SYMBOL lines added; RecNode =
  RecSlot, extra = lastTime). All five byte-identical. No reactor moved (winmain, LoadSlot, SunFactor see the +8 declarations).
- **unk_403c90.cpp on the real classes (landed).** The TU includes stage.h (Stage::Save, unk_481390.h) and unk_45e480.h (Car); the local
  NetRace copy, ReplayCar, the CarBody view and the one-method Stage stub are in `#if 0` (dated). ReplayFiles::Load 0x403ca0: `new Player(1, 0)`
  / `new Player((int)"dummy")` (as SaveGame passes its ini path), SetName (0x490fb0), CreateCar (0x491130), RaceMode::AddPlayer, players'
  splitTimes[j + 1] (0x1888) / results / resultCount / bestLapTime (0x1a14) / startSlot, `static_cast<ReplayRace*>(race)->Load(f)` with `race` a
  RaceMode*; CarRecord::setup is `char name[0x20]`; H6Car::recorder is RecPool. **Inline budget:** with direct member access (`car->car`,
  `&body->snapshot[2]`, `body->recorder`) Load goes 1117 / 27 -> 1155 / 708 (the three view accessors were inline sites the original spends);
  three TU-local inline helpers PlayerCar / ReplaySnapshot / Recorder restore 1117 / 27 exactly. Other 6 functions exact.
- Not done: the H6Race / H6Player / H6Car / H6Snapshot views and `DAT_00501450_` of the Write / WriteState group (exact functions, WriteState
  has the raw-offset fakematch for the fld copy); ReplayRecorder (include/unk_4654f0.h) still re-declares RecPool's Start/Stop/Save/Load.
  Task 3 (`(Game*)this` in src/unk_4303e0.cpp): the four casts are in MenuGame::GetScale / UpdateVideo / RenderVideo / DrawVideo (0x4329e0..
  0x432a60), declared on the MenuGame view of include/unk_450ee0.h; moving them to Game needs the ~40 call sites in 16 menu TUs that call them
  through MenuGame* (MenuScreen::Setup(MenuGame*)) to see Game: not done (budget).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every per-function line identical to the baseline full run except
  the five RecList -> RecPool SYMBOL renames; reloccheck 105 findings, 0 definite (finding file unchanged); relocset 6; ehcheck 500 identical /
  2 definite (unchanged); phantoms 531 -> 522 definite (RecPool::Insert, RecList::Stop / Reset / Alloc, CarBody::RestoreSnapshot, ReplayCar x4
  gone; the two ReplayRecorder::Save / Load rows now name RecPool as the real class; no new row). Every `//` line of the main repo's versions of
  the changed files is present. Changed: include/unk_40c830.h, unk_411600.h, unk_481390.h, unk_401000.h, unk_4018f0.h, loading_replay.h (comment);
  src/unk_491fb0.cpp, unk_403c90.cpp, unk_401270.cpp. ~62 single-file compiles, 2 full runs (baseline, final).

## Iteration 247 (ReadBatch) (2026-12-16)

- ModelFile::ReadBatch 0x4b1af0 stays 970 / 970, 86 differing; no source change kept (~30 single-file compiles, all recorded at the function).
- The remaining hunk is an allocation-phase one: the six position/normal copies use eax, ecx, edx, eax, ecx, edx; the original's colour or-temp
  uses eax and the next load (u) uses eax again, then ecx, edx, eax. Ours advances the rotation by one for the or temp (u = ecx). Only a named
  colour local stops that, and with it file / the loop counter swap ebx / ebp (the swap is the whole remaining diff, insdiff --norm 42 lines).
- Forms that neither fix the rotation nor flip the swap: in-place `|=`, comma / block statement joins, reference views of the colour, the record
  or the destination, declaration orders. Forms that keep the swap flipped with a named colour: const, `c |= `, chained assignment, extra `ntris`
  copy, `ntris > i`, Read size literal, 4 declaration orders. Lead left: the colour as a 4-byte struct field of the record and vertex (needs a
  header type), or any change that gives `file` more weight than the loop counter when a named colour exists.
- Merge review (iteration 247): both accepted. unk_491fb0.cpp on the real Stage (texCache, scene.ambientColor, vec24d8; StageScene
  members named after StageConfigLoader's ini keys); unk_403c90.cpp on the real headers (local NetRace, ReplayCar = Player, CarBody
  view = Car, Stage stub retired) with RecList = RecPool (Save/WriteTo/Load/ReadFrom on RecPool, Append = Insert); phantoms 531 -> 522.
  Steering kept, tagged: LoadConfig +3 real Stage members (carEnvTex, trackRecording). ReplayFiles::Load's three TU-local inline
  helpers stand in for the retired views' accessors (dated note added at merge; tag them if Load goes exact). ReadBatch unchanged (86):
  the rotation comes from the colour `or` temp; the open lead is the colour as a 4-byte struct field (header). Next header lead:
  MenuGame's GetScale/UpdateVideo/RenderVideo/DrawVideo (0x4329e0..0x432a60) are Game methods (~40 call sites in 16 menu TUs).

## Iteration 248 (MenuGame video methods, ReadBatch colour) (2026-12-16)

- **MenuGame = Game (landed).** include/unk_450ee0.h's MenuGame view is in `#if 0` (dated) and the name is `typedef Game MenuGame;` (the
  ~100 `MenuGame*` signatures and their commented lines stay as they are; the mangled names become `PAVGame@@`, no SYMBOL line names
  MenuGame). Evidence: GetScale / UpdateVideo / RenderVideo / DrawVideo (0x4329e0..0x432a60) read only Game members (scale, unk139890,
  video, background), and every member of the view sat at Game's offset (slots 0x2008, save 0x2dcc, replayStore 0x2dd0, rankText
  0x1390bc, text 0x1390c4 = Game::smallText, flags 0x1390f8, the four SoundSource members 0x70 apart from 0x139224); Update / DrawLineBox /
  DrawLineLoadSave / DrawMenuFrame / DrawCursor were already Game's.
  - Game (include/unk_4303e0.h) declares GetScale / UpdateVideo / RenderVideo / DrawVideo and an inline `Play(int index)` =
    `(&soundMove)[index].Play()` (was MenuGame::Play through the GameSound view at a raw +0x139224 offset). src/unk_4303e0.cpp defines
    the four as Game:: (the `Game* g = (Game*)this;` / `((Game*)this)->` casts gone; DrawVideo's MenuGame form kept in `#if 0`); Game's
    own `(MenuGame*)this` arguments (40) are `this`, DrawMainMenu calls GetScale / UpdateVideo / RenderVideo / DrawVideo / DrawMenuFrame
    directly (its `MenuGame* game = (MenuGame*)this;` alias gone).
  - The 10 menu TUs that read the game's members without Game (unk_4266c0, 4243b0, 43c590, 43f9e0, 420490, 4295c0, 439170, 44b930,
    450ee0, 42e930) include unk_4303e0.h with its prerequisite chain (the unk_445e80.cpp list) after their own headers: all compiled
    first try except unk_420490.cpp's local `extern DWORD ... DAT_005014e0[]` vs unk_43a390.h's `int[]` (local name dropped, dated).
  - The 20 `game->text` / `m_game->text` reads (0x1390c4) are `->smallText` (Game::text is 0x1390c8); `m_game->GetSlotMenu()` is
    `m_game->slots`; the ten `((MenuGame*)DAT_0056b0c8)->DrawMenuFrame` are `DAT_0056b0c8->`; the iteration-241 interim casts
    `((Game*)m_game)` / `((Game*)game)` are gone (unk_437ea0 x3, unk_43d770, unk_425d80, unk_441370 TD_Records, unk_42c2b0 x6, unk_43a390
    x3, unk_44ea60 x2, unk_445e80 x2; the commented lines kept in `#if 0` or dated).
  - Bytes: all 679 functions of the 33 unk_450ee0.h includers identical to the baseline full run (4 SYMBOL renames MenuGame:: -> Game::
    for 0x4329e0 / 0x432a10 / 0x432a40 / 0x432a60). Reactors: winmain FUN_004a2440 and SaveGame::LoadSlot (the two reactor TUs that include
    the changed headers) exact with no settling; LoadConfig, SnowFall, SunFactor, CheckTriangles TUs do not include them.
  - Phantoms: the five MenuGame rows (Update, DrawLineBox, DrawLineLoadSave, DrawMenuFrame, DrawCursor) gone; text rows 490 -> 485,
    object rows 32 -> 32; M2_Screen4::Run (unk_43c590.cpp) re-keyed (`PAVMenuGame@@` -> `PAVGame@@`), not new.
  - Left: GameSound (include/unk_481390.h, the 0x70-byte SoundSource view) has no user now; retiring it touches unk_481390.h (108 TUs,
    LoadConfig's tie). The MenuGame typedef could become plain `Game` in a rename round (the commented signature lines need `#if 0` copies).
- **ReadBatch colour type (no change kept, ~12 single-file probes).** Other EffectVertex users write the colour whole (`v->color =
  color.value`) and its alpha byte alone (`((BYTE*)&v[0].color)[3]` unk_47b4c0.cpp, `((BYTE*)&s->v[k].color)[3]` unk_4741a0.cpp), so a
  union of DWORD and b/g/r/a bytes fits. Probed in unk_4af230.cpp with that union in EffectVertex (and Batch2Vertex): `.value | 0xff000000`
  970 / 86 (unchanged); union-typed named local 969 / 601 (same as the DWORD named colour: rotation right, file / counter ebx / ebp swapped);
  union only in EffectVertex with the named colour 601; byte alpha store 969 / 498; struct copy + `|=` 978 / 504; `register` file or c: 601.
  ReadBatchSmall exact in every probe. The original Big and Small listings are identical except the ebx <-> ebp swap (file / the loop
  counter, and the throw path's string length), so the colour's type is not the tie: the deciding difference between the two functions is
  outside the colour statement. Not landed: the union would touch 16 EffectVertex TUs (SnowFall's among them) for no byte gain.

## Iteration 248 (FUN_00417540 ph block) - 2026-12-16

- **Stage::FUN_00417540 0x417540: 2338 -> 2332 B (= original), 1547 -> 1478 differing, insdiff --norm 241 -> 227.** The ph block is the
  original's `fst ph; fst member; fstp qword; call floor; fsubr ph`. Lever: the original keeps the unrounded sum on the x87 stack for the floor
  argument, so the sum must be CSE'd across the member store. `float step = (f5*phaseScale*rate)/speedA; float ph = w13a0 + step; w13a0 += step;
  w13a0 = ph - floor(w13a0);` gives it (the second sum becomes the first; floor(w13a0) reads the stack). Any form with ph stored once and the
  member copied from it (`w = ph`, `w = ph = ..`, `float*`, casts) emits `fstp ph; int copy; fld ph`; `ph = w + e; w = ph - floor(ph)` (228) has no
  pre-floor member store; `w += e; ph = w` (229) stores the member before ph. Tagged `// fakematch:` (redundant second sum, same value).
- POS += r0 operand order: scalar statement spellings all 233 (worse); DIR / ov copies untouched. Full run: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0.
  ~35 single-file compiles, 1 full run.
- Merge review (iteration 248): w1 accepted — MenuGame = Game (`typedef Game MenuGame;`, the view in `#if 0`), GetScale/UpdateVideo/
  RenderVideo/DrawVideo defined on Game, every `((Game*)this)`/`((Game*)m_game)` interim cast gone, phantoms 522 -> 517. Lead: Game's
  inline `Play(index)` indexes `(&soundMove)[index]` across neighbouring members — type the real sound array so it reads `sounds[index]`.
  ReadBatch colour: the vertex colour is a DWORD/byte union (alpha written alone elsewhere) but no form moves the ebx/ebp swap; not
  landed. w2 code NOT merged: FUN_00417540 reaches the original size (2332, 1547 -> 1478) only with a redundant second sum tagged
  fakematch — steering is allowed only in exact functions, so only its attempt lines were merged; the form is recorded as the size lead.

## Iteration 249 (FUN_004a2270, StageGrid::Build) - 2026-12-16

- **FUN_004a2270 0x4a2270 (WinMain setup): still 461/461, 1 byte.** New evidence from the matched corpus (build/idiom/corpus.json, scan for
  conditional jumps that go back to an epilogue block): the original's layout (inline early epilogue E, the adapter loop's rotated guard `jle`
  back into E, the loop bottom falling into a clone of E) is the same block shape as HashMap::Find 0x402e40 (shared `hits--; return 0` tail after
  an outer loop; the inner loop sits in an `if ... break` and its guard jumps back to the tail, its bottom gets a tail copy) and
  T_56b0b4::SetForceGain 0x497a90 (if/else with the loop in the else arm: VC6 lays out then arm, join, else arm; the else loop's exits jump back to
  the join). Probe (behaviour-changing, not kept): `if (!found) { DAT_0056b984 = 0; } else { for (j...) { ... return found != 0; } } return 0;`
  reproduces the original layout exactly apart from the 10-byte store (471 B). So the source is most likely an if/else (or equivalent) whose then
  arm reaches block layout but emits no bytes. Every then arm tried is dropped before layout (451): `{}`, `;`, `(void)0`, `found = false`, `i = 0`,
  `it = begin()`, a self-assignment of a global; `return 0` in the then arm merges with the join (451, with or without a trailing return).
  Result-variable forms: `if (!found) result = 0; else { result = 0; for {match: result = found != 0; break;} } return result;` 468 B (E inline,
  bottom clone, but the else zero is hoisted into eax and the guard goes to the final join); `int result = 0` before the if 460, at function top
  451 (constant-propagated); a loop-top `{ result = 0; break; }` gives today's 1-byte layout. Also no gain: search-then-`if (j < count)` (459),
  goto into the then arm, goto past an after-loop `result = 0`, `for(;;)` / `while (found)` wrappers with break, `return found && helper()`
  (forceinline, 464), `if (found) { found = false; for ... } return found != 0;` (441, one exit), objbase `GUID operator==` for the memcmp (same byte
  plus a moved `mov edi,0`). Lead: find a then-arm statement that survives to layout and emits nothing, or a way to keep the else zero out of eax.
- **StageGrid::Build 0x40fcc0: still 12 at 1716 (same four hunks).** Kept, neutral: plain `for` loops for loops 1 and 2 and `int i` / `int k` without
  the `(int)` casts (same bytes as the while(1)/break + inner block + trailing `i++` form; old body in `#if 0`). The natural four-loop form (own
  loop-2 counter `j`) is the iteration-228 q variant (371); loop-variable names change no byte here (unlike iteration 243's slot ties); the TU's
  own `Progress()` inline for both draws 817 / 471; f / cell at body top no change. Stage-member conversion not attempted: Build's members are
  typed differently in Stage (preloadObjs StVecD<int>, loadingLabel int, gridEntries/objs144 vector<SVirtual*>), and a Build declaration in
  stage.h shifts LoadConfig's symbol count (unk_411170.cpp includes stage.h): needs a retyping pass plus a reactor balance.
- Changed: src/winmain.cpp (dated attempt lines only), src/unk_40c790.cpp (Build loop cleanup + dated lines), analysis/NOTES.md. ~90 single-file
  compiles.

## Iteration 249 (Poll, FUN_004b3470) (2026-12-16)

- T_56b0b4::Poll (8 bytes) and FUN_004b3470 (16 bytes): no change, ~22 compiles. Both stay NONMATCHING at the original size. New attempts are dated lines at each function.
- Poll: the two reloads at the outer back edge restore eax = the hoisted player*20 temp and edx = this; the original loads the temp first. Loop-test spellings, a vector alias, an index local and `player--` either change the code (size or 600+ bytes) or leave the order as it is.
- FUN_004b3470: the four hunks are one effect, a commutative operand order opposite to ours (inv left in u.x, q left of ratio, u left of ap/ac in both dots); the order does not follow the written spelling. The `(inv = ...)` form fixes hunk 1 but moves later register loads (66 bytes).
- Merge review (iteration 249, near misses at the original size): no function went exact; attempt lines and the StageGrid::Build
  loop readability change (identical bytes) merged. Leads: FUN_004a2270's guard target needs a then-arm that survives until block
  layout but emits no bytes (shape of HashMap::Find 0x402e40 and SetForceGain 0x497a90); FUN_004b3470's four hunks are one commutative
  operand-order effect that does not follow the spelling — check the Vec3 operator/Length declarations it uses (member vs free, by
  value vs const&), a header question; Poll's back-edge reload order did not move with nine spellings.

## Iteration 250 (FUN_004b3470 vector declarations, Game sounds) (2026-12-17)

- FUN_004b3470 0x4b3470: no change kept, still 902/902 B, 16 differing (~105 single-file compiles; dated lines at the function).
  - The vector type is already the original's: calls.py pairs every call (Vec3::operator*(float) 0x40b0c0 x2, k * v 0x420430 x4,
    Vec3::operator+ x2, Vec3::operator- x2), so only the inline Length/Dot spellings are open.
  - Not a symbol-count reactor: 1..63 file-scope typedefs before it, 1..17 dead float locals / dead inline calls at the top, nested
    identity wrappers on Length(ab), and moving the function to the top of its TU (0x4b3470 is the segment's first function): all 16.
    Also 16: Vec3::Length() members, `u = ab; u.x *= inv`, named len, float* Dot3 x,y,z (z,y,x: 392), sqrt(SquaredLength()).
  - New lever: an EXPLICIT `(double)` conversion inside a length (`(float)sqrt((double)(sum))`, or sqrtf(), which is the same
    inline) gives different IL from the implicit float->double conversion and flips commutative ties. At Length(ab) the two
    dot-product hunks take the original order (71 B: the u.x hunk stays, the late va.y/va.z copy registers and the epilogue schedule
    flip); also at Length(f) the q * ratio hunk is right too (78 B; left: u.x hunk + the late block). Explicit casts at ab, ab+f, ab+ac,
    ab+den+ratio, ab+f+ac, all five: 71-91; none restores the late block. Lead for the next pass: search the other spellings (explicit
    casts, sqrtf) for one that also keeps the late block, starting from ab+f (2 of 4 ties right, no steering).
- Game::Play(int) (include/unk_4303e0.h): kept as `(&soundMove)[index].Play()`, dated comment at the line. `SoundSource sounds[4]`
  contradicts Game::Game's unwind map: the four sounds have their own states 16..19 (SoundSource::~SoundSource at
  0x139224/0x139294/0x139304/0x139374), while the real arrays labels[7] and sfx[32] are one state each through the eh vector
  destructor iterator. The callers do index: Play(0) sites compile to `mov eax,game; lea ecx,[eax+0x139224]` and Play(1..3) to
  `mov ecx,game; add ecx,K` (GameScreen2DD4::Frame 0x4267a0). Direct `m_game->soundMove.Play()` calls (unk_4266c0, unk_420490) give
  `add` at the 0 sites and a switch over the four members gives `lea` at the 1..3 sites (both DIFF, reverted). So the original helper
  indexed from the first of four separate members, as ours does. No header declaration changed: reactors untouched.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (105); relocset 6; ehcheck 2 definite;
  phantoms 517 definite. Changed files: comments only (src/unk_4b3470.cpp, include/unk_4303e0.h) plus this section.

## Iteration 250 (NearestCheckpoint, FUN_004ad1d0) (2026-12-17)

- Stage::NearestCheckpoint 0x414dc0 (478/8) and FUN_004ad1d0 (3131/21): both still NONMATCHING; only a handful of new compiles, since 100s of
  variants are already recorded. NearestCheckpoint: the only diff is the guard count in eax (orig edi, loaded before `mov ecx,eax`); count as the
  loop index declared before the guard: same 8. FUN_004ad1d0: the centre init without the centerA.x copy (x stored last, or sx first) loses the
  12-byte x slot (3110/3119 bytes, ~2200 differing), so the x copy must stay; no new lever. Dated lines at both functions.

## Iteration 250 (ServiceMenu::Init, RasteriseObject)
- RasteriseObject 0x4721b0: 38 -> 29 differing bytes (still 1372/1372), insdiff --norm 22 -> 4 lines. Lever: read the node through the typed `MeshNode` (`node->chunks.size()`, `node->chunks[i]`) instead of the hand raw view `ShadowMeshNodeRaw` (include/unk_46fdf0.h; now unused by src, header left alone this iteration). The raw view had been rejected in earlier rungs only as a pun; swapping it out flipped the mesh edx / clear-pointer esi register map to the original's. Remaining: `push 0` / `lea ecx` of the At() call sit before the m12 fld instead of after the m12 store. Lever (k) (volatile m12 store) now leaves only lea vs `fadd [h]` order (2 lines); not kept (steering in a NONMATCHING function). Typed `chunks.size()` is the one that works: the ternary in the loop (51) and a count local (1395) do not.
- ServiceMenu::Init 0x4470a0: 25 unchanged. New leads: the original keeps the IV in the stageNo home slot; stageNo = first / pointer-walked names: 1759 / 1795 bytes worse.
- Merge review (iteration 250, after the 2026-12-16/17 stall): all three accepted. RasteriseObject 38 -> 29 on the typed MeshNode
  (ShadowMeshNodeRaw now unused — retire it in the next header round); the volatile m12 store that would leave a 2-line diff was
  rightly not kept (steering in a NONMATCHING function). FUN_004b3470: vector types confirmed by calls.py; new no-steering lever —
  an explicit `(double)` cast inside Length(ab) and Length(f) fixes 2 of the 4 operand-order ties (78 B); start there. Game::Play's
  `(&soundMove)[index]` is the original's form (EH states 16..19 per member rule out an array; Play(0)/Play(1..3) sites compile to
  lea/add), evidence recorded at the line. NearestCheckpoint, FUN_004ad1d0, ServiceMenu::Init unchanged.

## Iteration 251 (FUN_004b3470, ShadowMeshNodeRaw, FUN_004a2270) (2026-12-17)

- FUN_004b3470 0x4b3470: no change kept, still 902/902 B, 16 differing (~95 single-file compiles; dated line at the function).
  - **Correction to iteration 250:** the explicit `(double)` cast inside a length does NOT fix the dot-product ties. Use raw
    `insdiff.py` (no `--norm`) for operand-order work: `--norm` masks `[esp+N]`, so a swapped load order of two stack operands
    (`fld [a]; fmul [b]` vs `fld [b]; fmul [a]`) normalises to identical lines. With the cast at ab, f, ac or ab+f the two dot hunks are
    still there (71-78 B); all 32 cast subsets over the five lengths: 16 (den only) or 59-91.
  - Other honest helper forms, all worse or equal: uniform sqrtf 904/379, `Sqrt(double)` helper or double local 904/383, double
    products 917/721, double-returning Dot 16, double Length 893/267, Vec3::X()/Y()/Z() accessors 199-677 (16 in the normalise only),
    inline dot sums 71/78, C-style top declarations 882/735; float declaration placement (inv/q/ratio at the top, ratio before r) and
    1..12 block-scope typedefs inside the function: 16 (not a count reactor at block scope either).
  - New observation: the original orients x terms opposite to y/z terms (dot1 loads ap.x first but u.y/u.z first; dot2 u.x first but
    ac.y first; u.x = `fld st(0); fmul ab.x` but u.y/u.z load ab first); ours is uniform. New lever: how u's components are stored.
    `u[0] = ab[0] * inv; u[1] = ...; u[2] = ...;` (Vec3::operator[]) flips u's orientation in later products: 12 B (left: u.x hunk, dot1
    x term, q * ratio). u.x as a member store with u[1]/u[2] indexed fixes dot1 completely but flips the dot2 x term (12). Once u is
    indexed the written Dot argument order matters (14). Not kept (reschedule-only spelling in a NONMATCHING function). Reading: VC6
    orders a commutative pair by when each operand's node was first created (newer first in our builds), so the original needs u.x's
    node created between ac.x and ap.x and u.y/u.z after ap.y/ap.z. Lead: find the original statement shapes that create those nodes
    in that order (ap/ac copy forms, where u is first read).
- include/unk_46fdf0.h: ShadowMeshNodeRaw retired (`#if 0`, dated): no users since RasteriseObject reads the typed MeshNode (iteration
  250). The header is included only by src/unk_46fdf0.cpp (unk_481390.h only names it in a comment), so none of the listed reactors sees
  it; unk_46fdf0.cpp per-function results identical (66 marked, Prepare 404, ProjectMeshes 1792/1788 1059, RasteriseObject 29). No other
  raw view in the header is unused (every DAT_/g_ extern has a reader or writer; ClipPlane is a typedef alias with no users, left).
- FUN_004a2270 0x4a2270: no change, 461/461, 1 byte (2 compiles). HashMap::Find 0x402e40's layout comes from an outer loop whose natural
  fall-through exit is the shared tail and an `if (match) { inner loop; break; }` whose inner guard jumps back into that tail; here the tail
  is the fall-through of the `found` test. `if (!found) return found;` and the miss as `return found = false;`: same 1 byte.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (one full run); reloccheck 0 definite (105); relocset 6; ehcheck 2 definite; phantoms 517 definite. Changed: include/unk_46fdf0.h (struct under `#if 0` + dated lines), comments in src/unk_4b3470.cpp and src/winmain.cpp, this section.

## Iteration 251 (2026-12-17): ReplayFiles::Load, Car::LoadTextures (rung 1, 4 compiles, no exact)

- ReplayFiles::Load: 0x1d4 is the car record Read size ({int hdr; CarRecord}), not a separate allocation; the first hunk is the
  known late `mov esi,eax` (copy sunk to the call, lea on ecx). rec/j before car: 27 (same); if/else with `!= 0` first: 54.
- Car::LoadTextures: light sprite unka0 before color60[0]: 2923/1012; blend.src before the texture store: 2926/74. Unchanged at 35.
- Both functions have 600+/1000+ recorded compiles; further single-store/arm reorders are exhausted. Source: only dated comment lines added.
- Merge review (iteration 251): both accepted (comment lines plus the ShadowMeshNodeRaw retirement). Correction to the iteration
  250 merge review: the `(double)` cast lead for FUN_004b3470 was an artefact of `insdiff --norm`, which masks [esp+N] and hides
  swapped stack loads — judge operand-order work with raw insdiff. FUN_004b3470's real lead: the original orders x terms opposite
  to y/z; component stores through Vec3::operator[] reach 12 (not kept: reschedule-only spelling in a NONMATCHING function).
  ReplayFiles::Load and Car::LoadTextures: no single-store reorder left (~600 and ~1000 recorded compiles); they need structure.
  Loop note: three Sonnet rounds on near misses at the original size (249-251) moved nothing; the gains came from types/structure.

## Iteration 252 (Stage::InitEnvironment) (2026-12-17)

- **Stage::InitEnvironment 0x4137c0: 213 -> 183 differing (2914 / 2914), raw insdiff 94 -> 34 lines, frame layout now the original's.**
  Two real source fixes, no steering:
  - `char num[4]` at function scope (was `char num[20]` in its own `{ }`). The original has a 4-byte slot of its own for the itoa buffer
    ([esp+0x5c] at the call, between the msg/loc group and `layer`). With num in the msg/loc group the CarBodyEnv temporary (EH state 15)
    went to the layer group and the 4-byte rings group landed above the 16-byte statement-temporary group; both follow from num alone.
  - `FlareString layer(path)` through a FlareString copy constructor (include/unk_4137c0.h: copies the source's allocator byte, Tidy(false),
    assign(s, 0, npos) = std::string(const string&)). The original reads layer's allocator byte from [esp+0x28] = path, not from the
    default-argument temporary at [esp+0x13]; the `(TmpString*)&path` cast at the call site is gone (the stand-in view moved into the
    stand-in's constructor). The header is included only by src/unk_40c790.cpp; all 42 marked functions of that TU keep their results
    (StageGrid::Build 12, Stage::Stage 4880, FillCells 1693, LoadEffect 1245).
  - ehcheck --nonmatching: InitEnvironment now "same structure" with no [frame] hints (was 8 frame hints and one [order] hint).
- **Slot-group probes (this function).** Locals are packed into slot groups and the groups are laid out heaviest first, where the
  weight behaves like the group's reference count over its size: num[4] in its own block joins the rings / exception-temp group,
  whose weight (8 refs / 4 bytes) then beats env (2896 B, frame order changes everywhere); num[8] joins the same group (227);
  num[8] or num[20] at function scope gives 2905 B. Removing the glowSize local (2 refs, code changes) also flips the rings and
  statement-temporary groups, so those two were a near tie that num's group membership decided. Renaming rings / glowSize / size
  changes nothing (not a name tie). Reading: when a block-local buffer gives a frame with the right size but swapped groups, try the
  real buffer size at function scope (cf. 0x495a60's function-scope `number`).
- Left (all scheduling, unchanged by the frame fix): skid sprite fstp 968/96c/970 right after the flds in ours (the original
  interleaves them with the 974/978/984/97c int stores and schedules `mov esi,2` and env's `push ebx; lea ecx` later), sprite9dc's
  `push 0xd4` above its unk70 stores in the original, b->texture stored before the first fstp in the original, and the tail -1 stores
  (76c/840) plus env's ptr test after the 714..720 stores in the original. Ours always hoists the x87 chain and register-freeing
  stores; tried without gain: a 4-float setter with the w = 0 store, typed scene.skidMarkColor (955: shares this+0x1a0 with the
  Live(scene) view), plain sprite9dc stores (183 / 199), a reference helper for b->texture, the tail in the original's emitted order
  (220), chained `= -1` / `= 0xb` stores (220-232).

## Iteration 252 (ProcessContacts, FUN_0049f1f0) (2026-12-17)

- AIDriver::FUN_0049f1f0 0x49f1f0: 522 / 522, 163 differing, unchanged (~85 compiles). Kept, typing only (same bytes):
  `Vec3 offset = theirs->body->position - mine->body->position;` (the real Vec3::operator- 0x414330 instead of the S414Vec3::Sub cast;
  no EH state because no call happens while the named Vec3 is alive, as in CheckObstacles' `Vec3 v(body->vel)`) and
  `const Vec3& va = me->car->body->vel` instead of a float* view. Frame reading: a is a memory struct at [0x30..0x38] with a.x never
  written (POD a + `Len(a)` by value gives exactly that layout, 496 B), but speed1's y / z operands are scalar temps at [0x14] / [0x10]
  (z below y, so not a struct): y forwarded from the vel.y fld (fst a.y; fstp tY), z reloaded from a.z, x*x the only CSE shared with q1.
  So the by-value copy is materialised and not copy-propagated; every natural form tried propagates it (y*y / z*z CSE'd with q1, 471-499 B):
  real Vec3 a/b copies with Length / SquaredLength (a fully on the FPU, no homes), Vec3(ax, ay, az).Length() temporaries, Len(a) by value
  with five body spellings, Len3 scalar params, accessor reads (X()/Y()/Z(): no effect), Sq(const&) for q1, a component-wise copy ctor
  (the forceinline by-value helper is then called out of line), Vec3 b (525 with the t hack). Open: what keeps the param copy alive.
- Car::ProcessContacts 0x459910: 3722 / 3722, 344 differing, unchanged (~16 compiles). First hunk mapped: the original's [ebp-0x14] holds
  the v spill (live to the hood loop) plus the wheel-1 d2, the a/b clamp temps and the lamp-loop s; ours puts v at -0x30, below the
  trunk/hood pm slot (ours -0x1c, original -0x24) and the wheel-1 r2. Not a name tie: renaming v (6 names) or the wheel-1 d2 / r2 (6 pairs),
  `ContactView* const v` and a `ContactView&` reference all give 344. Float stores for inv2.m[12] / m[13] grow the function (3734 B);
  SceneTransform in place of PartMatrix is byte-identical (a later typing step can retire PartMatrix once HitPart's matrix is typed).
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0 (one full run); reloccheck 0 definite (105); relocset 6; ehcheck 2 definite;
  phantoms 517 definite. Changed: src/unk_49b8e0.cpp (offset / va typing + dated lines), src/unk_459890.cpp (dated line), this section.
  Every `//` line of the main-repo versions of both files is present.
- Merge review (iteration 252, first structural round after the near-miss rounds): both accepted. Stage::InitEnvironment 213 -> 183
  with the original's frame (num[4] at function scope; FlareString copy-constructed from path — the pre-existing TmpString cast moved
  into the stand-in's constructor, dated); 4 scheduling hunks left. FUN_0049f1f0: real Vec3::operator- and a typed `const Vec3& va`
  (same bytes); the original keeps a by-value POD copy that natural forms let VC6 propagate away. ProcessContacts: slot tie is not a
  name tie; PartMatrix = SceneTransform gives identical bytes (retire it with HitPart's matrix). Slot-group finding: VC6 packs locals
  into slot groups laid out heaviest first (references / size) — array size and scope of a buffer move whole groups.

## Iteration 253 (RespBody::Respond) (2026-12-17)

RespBody::Respond 0x41ef60 (src/unk_41b9e0.cpp), rung 3, ~100 compiles: 3319 -> 3313 bytes (orig 3319), 2692 -> 1764
differing bytes, raw insdiff 975 -> 365 lines. Still NONMATCHING; CarBody::FUN_0041d7d0 unchanged at 4948.
- Behaviour fix: the friction step subtracts v * dot(v, n); the old body passed ct->n as `this` to 0x40b0c0, the original
  passes &ct->v (lea ecx,[edi-0x4] at 0x41f4af).
- Biggest lever: posS/negS built with the 3-float Vec3 constructor (2649 -> 1764): EH states and slot groups line up.
  `ct->active` in loop 1 now gives the original prologue (zero in edx, ebx = record, edi = record + 0x20) once the other
  loop-1 temps were gone; `v += FUN_004204f0(ct->pt)` replaces the int-pun temps of the flag arm.
- Float literal 9.81f (not the extern DAT_004e1440) puts the constant second: `fld grip; fmul K`, `fld mass; fmul K`.
  1.0f/0.0f cannot be literals (VC6 emits fld1/fldz), the other constants stay externs.
- RespContact pt/n/v/imp/dir typed as Vec3 (only this TU includes include/unk_41ef60.h; same bytes, no casts).
- Finding: a never-stored named Vec3 (state 17, orig -0x130) gets an offset past the frame that moves 4 bytes per named
  scalar declared before it, and commutative operand order flips with the set of named locals (symbol-set tie-breaks):
  adding/removing a named local moves unrelated hunks, so judge every local removal on the whole function.
- Open: posS/negS zero stores z,y,x after the car compare (ours x,y,z before it), sign-sum arms `fld acc; fadd tmp`
  (ours hoists the tmp), loop 2/3 IV bases (orig +0x28/+0x44, ours +0x38/+0x48), F/arm scheduling.

## Iteration 253 (MeshSet::Load, Slot3) (2026-12-17)

- **MeshSet::Load 0x401cf0: 1211 / 816 -> 1213 / 6 differing (size exact, raw insdiff 2 hunks / 6 lines).** Natural changes only:
  - The 816 was a regression from iteration 188's NullStr change: `if (name == 0) name = NullStr::Get();` (the inline accessor in an if
    arm reshuffles the whole allocation; with `""` it was still 54). The c_str() ternary `p->name.ptr ? p->name.ptr : NullStr::Get()` keeps
    the _Nullstr target and gives back the iteration-144 state (54). **Lever: spell NullStr fallbacks as the c_str() ternary, not as an if.**
    (Check the other iteration-188 `if (x == 0) x = NullStr::Get();` sites in NONMATCHING functions.)
  - Retyped on the real classes: ModelObject (copy ctor 0x4a6910, position, name, meshes), MeshNode::chunks, MeshChunk::vertices / count,
    SceneVertex::position / normal (`e->dst = &v->position.x`, no cast). The MSPart / MSMeshes / MSSubList / MSSub / MSVert views of
    include/unk_401cf0.h are no longer used by Load (MSMeshes / MSSubList still serve src/unk_4ade80.cpp's CacheMeshList).
  - Vertex loop: `CopyPoint(d->a[idx], vp->position); CopyPoint(d->b[idx], vp->normal);` with a file-local
    `__forceinline void CopyPoint(MeshPoint& p, const Vec3& v)` (component copy, the shape of Vec3::operator=). The inlined reference is what
    gives the original's two induction pointers (ebx = vp, ecx = &vp->normal.z): 54 -> 27 with no biased pointer or redundant guard
    (iteration 145's steering is not needed).
  - MsgStr's copies as `std::char_traits<char>::copy(ptr + len, s, m)` (the <xstring> form): its parameter is exactly the `char* d` temp
    iteration 145 found as steering: 27 -> 6. Same lever as StageScreen::Layout's AppendCopy (iteration 119).
  - Header lead (include/ owned elsewhere, probe measured): MeshPoint and MV are Vec3 (same empty ctor / dtor; 0x402c90 is ~Vec3). With
    MeshElem::a / b typed Vec3*, `d->a[idx] = vp->position; d->b[idx] = vp->normal;` gives the same 6 bytes (probe through a cast); then
    CopyPoint and the `(MeshPoint*)new MV[frames]` casts go (`new Vec3[frames]`). tint as a Vec3 copy is worse (12-15: the original stores
    x, z, owner, y), so the `int* t` stores stay.
  - Left (2 hunks): the `new ModelObject(file->parts[0])` argument is loaded into ecx (original edx; front(), *begin(), begin()[0], split
    declaration, `if ((frames = ...) != 0)`, a const ModelFile* parameter (header probe): identical), and the reload order at the subs-loop
    latch (ours idx before i; a separate inner index in any scope 9, idx / i declaration orders and scopes identical).
- **Screen1378::Slot3 0x43b1d0: 5015 / 3101 -> 5017 / 3097, insdiff --norm 778 -> 757.** Kept: uv stores in the original's order
  (uv[0], uv[2], uv[1], uv[3]) and the pos corners as chained assignments (`pos[0].x = pos[3].x = x0; ...`): the original stores the inner
  target first and uses fst/fstp pairs; with both the uv / pos / DrawQuad block is the original's instruction stream. Frame map (orig vs ours,
  bottom-relative) is in the function's dated line; the 4 missing frame bytes are the lobby col's own slot (orig 0x50), which follows from
  ebx = big in the lobby loop and rows (ours colD in the loop, the row totals in the rows). Measured, not kept: per-arm
  `const char* state = GetText(0x130 / 0x12f)` (the original's push imm / jmp / shared GetText call before the 1.0 pushes; the lobby loop
  then matches except ebx, but the button loop takes j into ebx and loses the pooled zero: 5034 / 3378 / --norm 790); SetColorObj title
  colour (5021 / 3005 / 804); <xstring> two-level append on this base (4962 / 2804 / 876); no trailing SetScale (5025 / 3443).
- Lead (other agents' files, not measured): the same if-form NullStr fallback sits in NONMATCHING Stage::InitEnvironment 0x4137c0
  (src/unk_40c790.cpp `pp` / `lp` lines near 1839 / 1869) and the Car constructor 0x45e480 (src/unk_45e480.cpp `name` near 630): try the
  c_str() ternary there.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 517 definite. Changed: src/unk_401c10.cpp, src/unk_43a390.cpp (dated lines), this section.
  Every `//` line of the main repo's versions of both files is present. ~85 single-file compiles (two with a scratch header prototype,
  reverted), 1 full run.
- Merge review (iteration 253, structural): both accepted. MeshSet::Load 816 -> 6 at the original size (the iteration-188
  `if (name == 0)` fallback was the regression — the c_str() ternary is the original; real ModelObject/MeshNode/MeshChunk/SceneVertex
  types; <xstring>'s char_traits::copy form; a file-local __forceinline CopyPoint shaped like Vec3::operator= — goes when MeshPoint/MV
  become Vec3 in the header). RespBody::Respond 2692 -> 1764 with the original 0x10c frame (Vec3 posS/negS via the 3-float ctor,
  whole-Vec3 stores, RespContact members typed Vec3) and a BEHAVIOUR FIX: the friction step subtracts v*dot(v,n) on &ct->v (the old
  code passed ct->n as `this`; the original's `lea ecx,[edi-0x4]` before 0x40b0c0 shows v). Slot3 3101 -> 3097 with its frame mapped.
  Leads: the same if-form NullStr fallback in Stage::InitEnvironment (pp/lp) and the Car ctor — try the ternary; MeshPoint/MV = Vec3.

## Iteration 254 (MeshPoint = Vec3, MeshSet::Load, NullStr ternary) (2026-12-17)

- **MeshPoint / MV retired: they are Vec3.** include/mesh_set.h: `MeshElem { float* dst; Vec3* a; Vec3* b; }`, `Vec3 tint` (old struct in
  `#if 0`); include/unk_401cf0.h: MV in `#if 0`. src/unk_401c10.cpp: MeshSet::Load allocates `new Vec3[frames]` and copies with
  `d->a[idx] = vp->position; d->b[idx] = vp->normal;` (Vec3::operator=); the file-local __forceinline CopyPoint and the
  `(MeshPoint*)new MV[...]` casts are in `#if 0`. MeshSet::Interp reads `.x / .y / .z` (was `.f[0..2]`; exact, the fakematch `nb` alias
  kept with Vec3). MeshSet::Load stays 1213 / 1213, 6 differing (same two hunks).
- **MSPart retired** (include/unk_401cf0.h, `#if 0`): an unused view of ModelObject whose `MSPart(void*)` was a definite phantom of
  ModelObject's copy ctor 0x4a6910 (phantoms definite 517 -> 516; the MeshPoint::~MeshPoint suspect row is gone too, 59 -> 58).
- **Reactor.** MeshPoint's removal alone (mesh_set.h, all 67 TUs that include it) kept FUN_004a2440, LoadSlot and SunFactor exact;
  LoadConfig 0x411600 (the only reactor TU with unk_401cf0.h) flipped (6 differing). k-probes in unk_401cf0.h: with MSPart kept exact
  at +2, +5, +7, +9 (off at +1, +3, +4, +6, +8, +10..+16); with MSPart retired exact at +6 only (off at +1..+5, +7..+12). Settled with
  real declarations: four more Stage members typed in StageConfigLoader (include/unk_411600.h: unka00 0xa00, checkpointCount 0xa04,
  arra08 0xa08, sectionCount 0x130c; the pad split into three; +6), tagged `fakematch:` with the probe line, as iterations 236-247 did.
  SnowFall / CheckTriangles unaffected.
- MeshSet::Load's 2 hunks (~16 compiles, nothing kept): `new ModelObject(file->parts[0])` loads the element into ecx (original edx):
  a non-const copy-ctor parameter and a `const ModelObject&` overload with `*file->parts[0]` (header probes) identical; 1..8 / 12 / 16
  typedefs before the function leave 6 (not a symbol-count tie). Subs-loop latch: ours reloads idx, i, s; the original i, idx, s.
  `for (int m = ...)`, a while form of the subs loop: 6; a separate `unsigned j` index: 9 (idx / s slots swap, reloads s, idx, j).
- **NullStr fallbacks** (lead from iteration 253): the original's form differs per site, judge each by bytes.
  - Stage::InitEnvironment 0x4137c0: the ring-layer name as `layer.c_str()` (the ternary; was a one-use `lp` with an if-form fallback):
    identical bytes, kept (183). The error-path `pp` stays default-first (`pp = NullStr::Get(); if (path.ptr) pp = path.ptr;`): ternary
    186, `path.c_str()` in the MissingText2 call 1939 / 2902 B.
  - Car::Car 0x45e480 (NONMATCHING 13661 / 13705, 8622 — not exact): ternary 8622 but the _Nullstr store moves after the test
    (raw insdiff +6 lines); the original stores _Nullstr to [ebp+0x10] before the je, i.e. the kept default-first form. Not changed.
  - Reading: VC6 emits `p ? p : NullStr::Get()` as test / jne / default store, and the default-first statement form as store / test /
    overwrite; MeshSet::Load's original is the former, InitEnvironment's pp and the Car ctor's name the latter. The `if (x == 0) x = Get();`
    form of iteration 188 is neither.
- PartMatrix = SceneTransform: PartMatrix and HitPart are both file-local in src/unk_459890.cpp (the other agent's file); no header
  side exists, so not done. Lead stays: replace PartMatrix with SceneTransform (identical bytes, iteration 252) and type HitPart::matrix
  as SceneTransform* there.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 516 definite, no new row; analysis/eh-nonmatching.txt untouched. The 23 TUs with NONMATCHING
  functions that include mesh_set.h, plus the six reactor TUs, compared function by function before / after: identical. Changed:
  include/mesh_set.h, include/unk_401cf0.h, include/unk_411600.h, src/unk_401c10.cpp, src/unk_40c790.cpp, src/unk_45e480.cpp (dated lines),
  analysis/phantom-findings.txt (regenerated), this section. Every `//` line of the main repo's versions of the changed files is present.
  ~65 single-file compiles (28 of them k-probes) + two 28-file comparison runs, 1 full run.

## Iteration 254 (FUN_0041d7d0, ProcessContacts) (2026-12-17)

- **CarBody::FUN_0041d7d0 0x41d7d0: frame top now the original's; raw insdiff -/+ lines 1278 -> 762** (--norm 454 unchanged: --norm masks
  stack offsets, so it cannot see slot fixes; size 6018 -> 6023 of 6021, differing bytes 4948 -> 5249, both positional: the moved slots change
  disp8/disp32 encodings). Two natural changes, same behaviour:
  - Cull mask as an AND accumulator from all ones: `unsigned int c = ~0u; c &= M0; c &= M1; c &= M2;`. The constant folds away, but c is no
    longer the plain copy of M0's inline return, so its first store comes after the Mask join (the original's single `mov [ebp-0x4c]`) instead
    of being sunk into both arms; c counts 4 references like the original (was 5). Then head (5) shares gen's slot instead of hits', hits'
    group drops from 19 to 14 references, and f1 -0x1c, hit -0x2c, A -0x30, bt -0x34, hits -0x38, head+gen -0x3c, c -0x4c, i -0x50 are the
    original's (only f2/this stay swapped). Generic reading: **an accumulator that starts from its identity element keeps the first inline
    result in a register and stores it once; `c = Inline(); c &= ...` sinks the store into each return of the inline.**
  - RECORD velocity sums as `va.x = v1.x + va.x` (component form): VC6 loads the right operand of `a = b + a` first, giving the original's
    `fld va; fadd v1` in all 36 sums; `va += v1` (operator+=, `x += o.x`) loads v1 first. Same idiom as AddWorldForce's `fa->x = f.x + fa->x`.
  - Not changeable by operand order: the plane d products (`p.z * N.z` gives identical code; VC6 canonicalises the operands, so the plane
    fld order is scheduling).
  - Left: f2/this slot swap (final counts 19 / 18, creation order differs), the Mask join register (ours ecx, original eax: the original keeps
    the inline's return temp apart from `m`), `and [c],ecx` vs the original's load/and/store, cull registers (other/t in ebx/esi, original
    esi/ebx; t biased +4), a0/a1/a2 and the six dv Vec3 slots in the main loop, tm in a register (original memory).
- **Car::ProcessContacts 0x459910: no kept change (3722 / 344).** Slot model measured with code-changing probes (/FAs frame symbols):
  locals are packed by counted references, highest first, each into the **newest** compatible slot (FUN_0041d7d0's head/c/gen grouping fits
  the same rule). b (7 refs: def, `+=` 2, clamp 3, final read) outranks the v/this spill (5: entry store + 4 reloads around the trunk/hood
  rep movs), so b opens a slot first and v joins it. The original's v shares the a / wheel-1 d2 / lamp-s slot, so there v was ranked before b:
  b at 4 or 5 refs (tie won by v) or v at 7 refs (a third PartMatrix block) reproduces the original's v at -0x14 and lo at -0x20; b at 6, a at
  4 or b at 9 do not. The final instructions of both functions give v 5 and b 7, so the original's v had two more counted references that
  are gone from the final code (reloads merged by cross-jumping?). No natural form found (16 tried, listed at the function); Clamp01(float&)
  on b gives the original's fld/fstp def of b and the original's d2/r2 groups, but 3720 bytes.
- Full run (one): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6; ehcheck 2 definite;
  phantoms 517 definite. Changed: src/unk_41b9e0.cpp (FUN_0041d7d0 + dated line), src/unk_459890.cpp (dated line), this section. Every `//` line
  of the main repo's versions of both files is present. ~95 single-file compiles (each measurement also built a /FAs listing).
- Merge review (iteration 254): both accepted. MeshPoint/MV = Vec3 (CopyPoint and casts retired), MSPart retired (phantoms
  517 -> 516); LoadConfig re-settled with +6 real Stage members (tagged); MeshSet::Load still 6 (ModelObject argument register and the
  subs-loop latch reload order; not a count tie). The Car ctor 0x45e480 is NONMATCHING (8622 differing) and its stored-then-overwritten
  _Nullstr is the original form. FUN_0041d7d0: cull mask `c = ~0u; c &= ...` (stored once after the join) and component-form velocity
  sums put most top-of-frame slots at the original offsets — raw insdiff 1278 -> 762; differing bytes 4948 -> 5249 rise only from
  shifted slot-offset encodings (judge by instructions, as in iteration 244). ProcessContacts: the slot rule pinned down (counted
  references, highest first, newest fitting slot); the original's v must have had two more counted references than its final code shows.

## Iteration 255 (FUN_00456b10, ScanObstacles) (2026-12-17)

- **ViewManager::FUN_00456b10 0x456b10: 865 -> 861 differing (3491 / 3489), raw insdiff 298 -> 290.** The first hunk ([ebx+0x18] vs
  [ebx+0x1c]) was not a member offset: Camera is typed right; it was the previousPosition store order. Stored x, y, z (was x, z, y since
  2026-10-30, when z-before-y helped an older body) the scheduler loads pos.y early and stores z first, as the original. G2_PassFloat
  retired for the real accessor `zone->Fov()` (identical bytes; old helper in `#if 0`).
- **Frame finding (this slot, not fixed).** /FAs with the ebp frame: ours keeps `this` alone at -0x10 because view 6's and the look-at's
  row0 (copies of the local.m CSE, i.e. of matrix) share matrix's slot -0x20, which is live from the prologue, so no slot holds only
  late-defined locals for the this home. The original has {view 6 row0, look-at row2} at -0x1c that the this home joins, look-at row0 with
  pos (-0x30), and the row2 z temps in matrix's slot (-0x20). Probe: view 6 `float* row0 = row1 - 4;` (not a copy of the CSE) moves view 6 row0
  to the original's -0x1c (848 / raw 262) but this stays at -0x10 (unnatural, not kept). Every spelling equal to this+0x20 is CSE'd back to
  the matrix copy; removing this reads does not move it (not count-marginal). Lead: find the source shape in which row0 is not a copy of
  the matrix value (or the matrix value is not a named / CSE web reaching view 6), then recheck the this home.
- **AIDriver::ScanObstacles 0x49ffa0: unchanged (1146 / 1149, 511).** `lea eax,[edi+0x1b0]` vs 0x1ac is the ob induction pointer's base
  field (&unk0.z vs &unk0.y), the known dead-unk0.y-copy hunk, not a typing error (Obstacle / obstacles 0x1a8 and valid +0x14 agree at every
  exit). The call-argument scratch registers after the `diff` operator- call are rotated one step against the original although all code
  before is identical: one int temp more or less in the original's IL there. Dead-copy forms (reference `Vec3& p = ob->unk0`) again merge
  the two valid = 0 exits (1138 / 515).
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6; ehcheck
  500 identical / 2 definite; phantoms 516 definite, no new row; analysis/*.txt identical to main. Changed: src/unk_4563e0.cpp, src/unk_49fee0.cpp
  (dated lines), this section; no header touched, so no reactor moved. Every `//` line of the main repo's versions of both files is present.
  ~45 single-file compiles, 1 full run.

## Iteration 255 (FUN_00417540, FUN_00433bc0) (2026-12-17)

- **Stage::FUN_00417540 0x417540: 2338 -> 2332 B (= original), 1547 -> 1480 differing, raw insdiff 307 -> 293 lines, 156 -> 148 insns.**
  The honest form of the ph block is `w13a0 -= floorf(w13a0);` (<math.h>'s float floor). In VC6's math.h, C++ `floor(float)` is an inline
  overload that calls the inline `floorf(float)` (`(float)floor((double)_X)`): two inline parameter levels, and the outer one spills the sum
  (`fstp ph; int copy to the member; fld ph`, +6 bytes). `floorf` directly is one level: the sum stays on the x87 stack, `fst ph; fst member;
  fstp qword; call floor; fsubr ph` exactly as the original. Iteration 248's redundant-second-sum fakematch is not needed. Lever (generic):
  **`(float)floor(f)` on a float picks the inline floor(float) overload; when the original passes an unrounded st0 straight to floor, try
  `floorf(f)` (or `floor((double)f)` / the other math.h float overloads) before reshaping the expression.** (`floor((double)w)` gives the old
  spill; other math.h float overloads sqrtf / fabsf / ... have the same two-level shape — check NONMATCHING functions with float temps
  spilled around a libm call; inference, not measured.)
  Also kept: `(frontNormal.y + backNormal.y)` (fld backNormal.y; fadd frontNormal.y as the original, -2 insns) and the ov normalise as
  `*ov *= 1 / ov->Length()` (identical bytes; the original's fld z / y / x reloads are AVec::Length, the same normalise as DIR's).
  Measured, not kept: POS += in scalar spellings (2344 B), AVec::operator+= as `x = v.x + x` (identical), ov / o2 as AnimVec*, `up` after
  `active = 1` (155 insns), DIR through an `AnimVec&` (copy fuses, 2303-2312 B), reorder.py on the DIR block and tail (one lo.z / hi.y swap:
  147 insns but 1583 B). Reading of the DIR block: the original loads local30 first and stores ms before pos.y, so eax is free for
  `lea eax,[esi+0x1390]` before the first dir store (the copy goes through the pointer, not fused); ours keeps local30 in eax until later and
  stores dir.x through [esi+0x1390]. Left: that schedule, the edi = 1 CSE (original immediates), a one-register rotation in the ms update
  and lo/hi int copies, the scan-loop base+off CSE, POS += x / y operand order, the ov copy's extra `mov edx,eax` and fst z.
- **Game::FUN_00433bc0 0x433bc0: no byte change (1848 / 1091, 165 insns).** Kept: case 4 `rally = trackSelect.curRally + 1` (one-use temp
  gone, identical). Lead: `carClass = screen59e4.SelectedCar();` (StageScreen's inline accessor) gives the original's case-3 shape exactly
  (one `lea reg,[this+0x59e4]` for the Start call and the carSel / list reads, pairIndex read through this, zero pool in ebx) — the
  iteration-245 "cars" probe without its wrong pairIndex base — but then limit takes edi, this ebp and rally stays in memory (1840 B, 1355,
  204 insns). On that form limit renames (4), limit declared first and SelectedPair() are identical: not a tie; limit outweighs rally by
  count. The original ranks zero (ebx) > state (esi) > this (edi) > rally (ebp) > limit (memory) in the state loop; find what gives rally
  more (or limit fewer) counted references there, then take SelectedCar().
- Header lead: none needed this round (no include/ change prototyped).
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 516 definite (analysis/phantom-findings.txt regenerated: line numbers of unk_4303e0.cpp
  rows shift, no row added or removed); analysis/eh-nonmatching.txt untouched. Changed: src/unk_416f30.cpp, src/unk_4303e0.cpp (old lines in
  dated `#if 0`, dated attempt lines at both functions), this section. Every `//` line of the main repo's versions of both files is present.
  ~110 single-file compiles (try_variants / reorder.py), 1 full run.
- Merge review (iteration 255): both accepted, no headers touched. FUN_00417540 reaches the original size honestly (2338 -> 2332,
  1547 -> 1480): `x -= floorf(x)` — VC6 math.h's C++ `floor(float)` is an inline overload over the inline floorf, and the extra
  inline parameter level spills the argument (+6 bytes); iteration 248's rejected redundant-sum steering is not needed. General lever:
  check other float floor/ceil/fabs/sqrt overload calls in NONMATCHING functions. FUN_00456b10 865 -> 861 (previousPosition stored
  x,y,z; G2_PassFloat retired for zone->Fov()). FUN_00433bc0 and ScanObstacles unchanged; their first hunks are a register ranking
  (limit above rally) and the recorded dead unk0.y copy, not type errors. Rule slip: the w2 agent ran one `git status` in its workspace
  (no output, no effect) — repeat the no-git rule in briefs.

## Iteration 256 (math-level sweep) (2026-12-17)

Sweep of the math calls in NONMATCHING functions (not unk_41b9e0.cpp): `(float)sqrt/fabs/sin/cos/pow(..)` against the f-forms
(`sqrtf` / `fabsf` / `sinf` / `cosf` / `powf`), which are one inline level. In the toolchain's math.h the C++ overloads (`sqrt(float)` ...)
sit under `#ifndef _MSC_EXTENSIONS`; the f-forms are the inline `(float)f((double)x)` wrappers. About 70 single-file compiles; "differing" is
the match.py differing-byte count. Kept entries are in the source with the old line in a dated `#if 0` block.

| Function (file) | Site / form | Result |
|---|---|---|
| Sky::Update 0x475eb0 (unk_4758b0) | `fabsf(n.z)` -> `(float)fabs(n.z)` | 1443 -> 1441 B (= original), 786 -> 79 differing: kept |
| same | `cosf(ang)`, then `sinf(ang)` | 79 -> 62 -> 57: kept |
| same | `sqrtf` at the len site; `powf` at the pow site | 802 (worse); no change |
| Wheel::UpdateForces 0x46c790 (unk_46c2c0) | seven `sqrtf` -> `(float)sqrt` (iteration 43 had sqrtf) | 2870 -> 2845, 3532 -> 3536 B (orig 3573): kept; the eleven fabs sites -> `fabsf`: no change |
| ShadowUpdater::Update 0x4b9d30 | `sqrtf` -> `(float)sqrt` at the d[] normalise | 945 -> 942: kept; sqrtf at the first site 947 |
| CityLight::Render 0x46f360 (unk_46eec0) | `cosf` at the cos site | 1208 -> 1204: kept; sinf alone 1204, both 1207; powf no change |
| U40A850Prop::Fn 0x40a850 | `sqrtf(rq)` | 1657 -> 1656: kept; invLen site no change |
| AIDriver::FUN_0049d970 | `sqrtf` at the two lateral/sideways lengths | 1319 -> 1318: kept; 880/931 neutral; the shared AiVec3 helpers (1005/1006) worsen FUN_0049e3d0 (1526 -> 2332) |
| AIDriver::UpdatePathTarget 0x49c130 | `sqrtf` at all sites | 3153 -> 3159: not kept |
| T_56b0b0::Update 0x499f80 (sound.cpp) | `sqrtf` at both / 918 / 890 | 60 -> 65 / 65 / no change: not kept |
| ViewManager::FUN_00456b10 | `sqrtf`; `fabsf` | 861 -> 863 both: not kept |
| Car::PlaceAt 0x45cc30 | `sqrtf` | 749 -> 754: not kept |
| ParallelShadow::Prepare 0x470940 | `fabsf` at the four sites / the two `(float)fabs` / the two compares | 404 -> 719 / 756 / 759: not kept |
| Stage ctor/FillCells, TriCollector::Cast, ColModel ctor, RainEffect::Update, FUN_004b3470, SweepSphereEdge, T_56b0b4::Poll, Car::UpdateWheelContact, FUN_004ad1d0 (24 fabs), TraceNodeSweep, ProcessContacts | the f-form of every site | no change (identical bytes) |

Lessons: `fabsf(x)` is worse than `(float)fabs(x)` for a float where the original keeps the value on the x87 stack (Sky::Update: -700
bytes of difference), and `cosf` / `sinf` with a float angle helped Sky::Update and CityLight::Render, so the f-form is a per-site
question, not a global one. Iteration 43's sqrtf choices were wrong for Wheel::UpdateForces and ShadowUpdater::Update today.
Untouched by this sweep: floor sites (445e80 tried before, worse), `double`-valued sqrt/fabs sites (unrounded results are deliberate).

## Iteration 256 (RespBody::Respond) (2026-12-17)

- **RespBody::Respond 0x41ef60: 3313 -> 3318 bytes (orig 3319), raw insdiff -/+ lines 363 -> 325, --norm 209 -> 205; differing bytes
  1764 -> 1882** (positional: the size is closer and later slots/jumps shift). Still NONMATCHING; CarBody::FUN_0041d7d0 unchanged (raw 762).
  Same values everywhere; old lines in dated `#if 0` blocks.
  - **Loop-2 induction base now the original's ct+0x28** (was +0x38): `Vec3 a` copied per component (not the copy ctor) and the friction
    step reading v through `const Vec3& cv = ct->v`. Alone each gives 0x44 / 0x2c; together 0x28.
  - Loop 3: `m.x = m.x * d.x` (the original's `fld d; fmul m`), and `m.z = m2 * d.z; Scale(m, ct->f);` with the file-local Scale: ct->f is
    loaded once and kept on the x87 stack across the m stores (`fld f; fld st0; fmul m.x; ...; fmul st,st(1); fstp m.z; fstp st0`), the
    original's block exactly. A `float f = ct->f` local gets a memory home instead (381-393).
- **IV-base lever (generic, measured in a 10-line testbed, 0.5 s per compile with tools/vc6.sh cl):** VC6's strength-reduced record pointer
  is the last component of the first copy-constructed Vec3 whose reference argument is a field of the record (`Vec3 a = ct->imp` ->
  &imp.z; then `V b = ct->v` -> v.z if it comes first). Component copies (`a.x = ct->imp.x; ...`) make no candidate. In big functions
  other address uses shift it (Respond's loop 3 stays dir.y, its first copy is dir), so check the base after each copy change. A
  `lea reg,[rec+K]` base mismatch adds a raw-diff line for every field access in the loop.
- Ties: k typedefs (1..8) before the function or unused locals do nothing here; dead-initialised locals move +-4 lines. `float work =
  grip[..]; ... work = work * w0;` gives 307 only by flipping commutative orders in loop 2 (friction dot, depth, q), its own hunk unchanged:
  a tie effect, not kept. `float grip = ...` (one-use temp; it does give the original's grip-first load) 300, not kept.
- Left: posS/negS zero store order, loop-1 store schedule, loop-2 a copy / vel copy schedules, sqrt `fcom; fst`, fp sums (`fld fp; fadd fv`
  in the original; canonicalised in every spelling), bounce/F/arm/l schedules, depth `imp.x * n.x` operand order, hitImpulse/hitPos
  schedule, work's grip load and d.z*m.z order, AddWorldForce force add order. Full list at the function.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
  ehcheck 500 identical / 2 definite; phantoms 516 definite; analysis/*.txt identical to main. Changed: src/unk_41b9e0.cpp only (no header,
  so no reactor moved), this section. Every `//` line of the main repo's version is present. ~105 single-file compiles + ~45 probe compiles
  (base / tie probes) + testbed compiles, 1 full run.
- Merge review (iteration 256): both accepted, no headers touched. Math-level sweep: Sky::Update 786 -> 57 at the original size
  (`(float)fabs` instead of iteration 43's fabsf, then cosf/sinf) — the iteration-43 f-wrapper sweep had regressed it; small gains in
  five more (Wheel::UpdateForces 2870 -> 2845, ShadowUpdater 945 -> 942, CityLight::Render 1208 -> 1204, U40A850Prop 1657 -> 1656,
  FUN_0049d970 1319 -> 1318). Correction to iteration 255: this math.h has no C++ float overloads (they are under #ifndef
  _MSC_EXTENSIONS); f-form vs (float)f((double)x) is a per-site question. RespBody::Respond 3313 -> 3318 B (orig 3319), raw insdiff
  363 -> 325, differing 1764 -> 1882 (positional); lever: VC6 bases a loop's record pointer on the last component of the first
  copy-constructed Vec3 whose argument is a record field — component copies do not count. Rule slips: the Sonnet agent ran one
  `git status` (workspace is not a repo; no effect).

## Iteration 257 (Wheel::UpdateForces) (2026-12-17)

- **Wheel::UpdateForces 0x46c790 (src/unk_46c2c0.cpp): 3536 -> 3553 bytes (orig 3573), 2845 -> 2280 differing, raw insdiff -/+ lines
  577 -> 512, --norm 129 -> 108; frame 0xf0 -> 0xe4 (the original's).** Still NONMATCHING. Same values everywhere (old lines in dated
  `#if 0` blocks); no header touched, so no reactor moved.
  - **Frame: arm belongs to an add-force-at-point helper.** `WheelAddForceAt(body, F, contact)` (file-local, the shape of
    W5_AddForceAt in unk_45ad10.cpp and AddWorldForce in unk_41b9e0.cpp: `Vec3 arm; force += f; arm = p - centre; torque += f x arm`).
    With arm as the helper's local, VC6 packs it into the -0xcc group with the FUN_004204f0/CrossProduct return temporaries and the
    stiction tmp, and r / axis / operator- temp land at the original's -0xe4 / -0xd8 / -0xf0 (all five Vec3 slots and the 0xe4 frame
    now as the original). A bare `{ Vec3 arm; ... }` block gives the same bytes; F inside the block too gives 0xd8 (F then shares r's
    slot: the original's F is function-level).
  - **FloatBits at both float-bit tests.** `FloatBits(Load()) > *(const int*)&kMinLoad` and `FloatBits(spin) & 0x80000000` (by-value
    helper, the one unk_4b5920.cpp has): the parameter home store plus register copy (`mov edx,[m]; mov ecx,edx; mov [ebp-0x24],edx`)
    is the original's at both sites; the spin site is now exact including its [ebp-0x44] home. FloatBits(rest) is worse (rest is a
    stored local in the original).
  - **Stiction normalise as an inline `Normalize(Vec3&)` returning the length:** fixes the dir.y/dir.z `fld m; fmul st,st(1)` form and
    the late `fstp st(0)` of inv (a Scale(v, k) helper or a DivideBy(v, len) helper does not); costs the slip.z `fst` (fstp/fld).
  - **`contact` declared after localPos** (`Vec3 lat, lon;` ... `Vec3 localPos(position); Vec3 contact;`): ehcheck --nonmatching had
    states 2/3 in swapped slots; the original constructs localPos (state 2, -0xc0) before contact (state 3, -0x98). Same bytes; the
    one EH hint left is state 0 (lat at -0x2c, orig -0x30: the small-slot tie below).
- **Evidence, not kept:**
  - The original's three asm blocks have their own pointer homes (block 1 matrix/trans/point/result at -0x34/-0x24/-0x14/-0x20,
    blocks 2/3 both at -0x20/-0x34/-0x24, sharing slots with float locals such as peakLat at -0x34): per-call homes (X87XformT for the
    contact point plus a WheelRotate helper around WHEEL_XFORM, or scoped macro locals - identical bytes) give 3565 B / 1861 differing
    with the same --norm 108, but the small-slot groups then tie differently (frame 0xe8, latStick at -0x21) and raw rises to 748.
    The slot-group weights here are not plain references / size (the -0x34 group, 13 refs, sits below the lat Vec3).
  - Lon length: `(double)lon.z * lon.z + (double)lon.y * lon.y + lon.x * lon.x < 0.0001f` (sqrt on float products) reproduces the
    original's [z,y,z] x87 stack, the x*x CSE temp at [ebp-0x14] and the recomputed sqrt sum exactly (3554 B, 1786 differing), but
    VC6 then compares with a QWORD constant; the original's is `fcomp DWORD [0x4e1ee0]`. VC6 testbed: a double compare never uses an
    m32 operand (float literal -> __real@8; static/extern const float or a global -> fld + fcompp); float-typed spellings ((float)
    casts, float or double Sq() helpers, `(t = ...) < k`, per-product casts) pop the conversion temps before the compare or merge
    the products. Open.
  - fabs(lonVel): VC6 testbed CSEs every spelling (fabsf, (float)fabs, double fabs, named local, inline Div/AbsF helpers, with the
    address-taken xor test) to one fabs; the original computes it three times (blend, slip-ratio division, lat blend) and lets the
    first die at the lat relax. Open; it also drives the lat-relax `fst` hold and the u-block schedule.
  - 0x4e1edc 0.01 / 0x4e1ee0 0.0001 / 0x4e1ee4 0.001 are this TU's named constants in first-use order (0.0001 also exists as the
    TU's literal 0x4e1f24, 0.001 as the shared literal 0x4e1398); relocset matches by value, so nothing changes until the lon block
    is solved.
- No gain: limLon assigned inside the compare (fcompp form), bool declaration order (latStick/lonStick bytes stay swapped: a slot
  tie), SpinMomentum(this) getter for the final torque product (worse), sqrtf at the len site, WheelRotate parameter orders.

## Iteration 257 (Sky::Update) (2026-12-17)

- **Sky::Update 0x475eb0: 57 -> 33 differing bytes at the original size (1441), raw insdiff 62 -> 14 lines.** Still NONMATCHING.
  Changed: src/unk_4758b0.cpp only (old lines in dated `#if 0` blocks). ~100 single-file compiles (incl. /FAs frame probes), 1 full run.
  - **File-local `Normalize(Vec3&)`** (__forceinline, the same len / inv / three products) for the projected n: through the reference
    the n.y product loads n.y first (`fld n.y; fmul inv`), the original's order; inline, every spelling gave `fld inv; fmul n.y`
    (57 -> 55). A Vec3::Normalize member in include/vec3.h would be the header form (not tried: header out of scope).
  - **Variable reuse sets the loop frame**: the y half-extent written into `v` (`v = y * s`; v is dead after FloatToInt), like the
    existing prev -> x-scale reuse. With one name, v / s / extent share world's slot, y takes dt's, cs h's and color camera's, all as in
    the original (55 -> 41, raw 58 -> 30). Reusing s instead (`s = y * s`, `s *= y`, iteration 143/157's steer) puts s's group in
    camera's slot and color in world's (54). Splitting y in two (y0 / y) or the extent inlined twice: much worse (199 / 426).
  - **Name-keyed frame ties**: point/d and vw/vh are equal-weight locals whose order VC6 breaks by the names (not by declaration
    order or placement, not by unused typedefs in the function or at file scope: 1-3 and 1/5/17/32 tried). point -> sun (also p)
    gives the original's slots (pos, zz/dir for d: no); vw/vh -> wide/high does (vw/vh, width/height, viewW/viewH, viewportW/H,
    screenW/H, portW/H, cx/cy, w0/h0, vpw/vph, sw/sh: no). 41 -> 37 -> 33. The other locals' names (q/r/d/sc/n/P/A/B/quad/clip,
    Normalize's) change nothing. Lesson: when two equal-weight frame locals are swapped, try a few natural renames first.
  - Probes (code-changing, /FAs): +1 read of point or d lifts it above quad (weights look like references per byte); extra ProbeF(y)
    reads outside or inside the loop do not move y into camera's slot monotonically (2 in-loop reads do, 6 do not): the param-slot
    competition is not a plain reference count.
  - No gain / worse: one-use temps inlined (hit 699, px/py 529, ar 551, sc 1026, len in Normalize 966; the original keeps each on the
    x87 stack or in memory, so they are real variables), point as a temporary 1099, `const Vec3& d = r - q` (breaks _$E28),
    `Color color(0xffffffff)` 60, `color.a <= 2` test (same), `(float)vh`, quad declared after `last` 582, direct-init r / d,
    `Vec2 A; Vec2 B;` (same).
  - Left (3 hunks): (1) the (r - q).Length() sum order: header-level, without Vec3's user-written operator= (include/vec3.h) it is the
    original's (33 -> 27; probe in a scratch copy, see iteration 226 for the other users of that operator=); (2) the state-6 store one
    `lea` late after `Vec3 r = q + direction` and (3) the quad[1].y store scheduled after the next call's leas (the original stores it
    at once; quad[0]/[2] are delayed in both): scheduling, untouched by names, declarations and the header probe.
  - Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 105 findings, 0 definite; relocset 6;
    ehcheck 500 identical / 2 definite; phantoms 516 definite; analysis/*.txt identical to main. Every `//` line of the main repo's
    version of the file is present. Header lead (for the include/ owner): drop Vec3's user-written operator= (Sky::Update 33 -> 27 here;
    iteration 226 lists what else that needs: SceneBounds / TriCollector member-wise copies, a form for SetBaked, the vec3.h residue).
- Merge review (iteration 257): Wheel::UpdateForces accepted: 3536 -> 3553 B (orig 3573), 2845 -> 2280, raw 577 -> 512, frame now
  0xe4 as the original (force/torque through a file-local WheelAddForceAt shaped like W5_AddForceAt / AddWorldForce, so `arm` is a
  helper local; FloatBits at the load and spin tests; contact declared after localPos per ehcheck; stiction Normalize helper — same
  values, threshold kept). Sky::Update accepted IN PART: the file-local Normalize(Vec3&) and the renames point -> sun, vw/vh ->
  wide/high (name-keyed equal-weight slot ties) are merged; the `v = y * s` reuse (v given a second meaning only for the frame,
  55 -> 41 in the agent's sequence) was NOT merged — a variable reused for a second meaning only for bytes is steering, as iteration
  143's `s *= y`; allowed only once the function goes exact. Merged state measured 57 -> 47 (with the reuse: 33). Leads: Vec3 without
  its user-written operator= gives Sky::Update 27 (header change; iteration 226 lists the other users); UpdateForces' three asm blocks
  with per-call pointer homes (3565 B / 1861 but raw 748), lon-length compare constant DWORD vs QWORD, fabs(lonVel) computed three times.

## Iteration 258 (CarRain, WindowRain) (2026-12-17)

- **CarRain::CarRain 0x46d830: 431 -> 341 differing bytes (1073 vs 1048), raw insdiff 131 -> 127 lines.** Real-class changes only:
  - CarMatrix (include/unk_46d830.h) is SceneTransform: the same empty ctor/dtor (one unwind state per member) and its Multiply is
    SceneTransform::Multiply 0x4b55e0 (phantom row `CarMatrix::Multiply` gone). Old struct kept in `#if 0`.
  - The hood/trunk resets are `ResetPart(SceneTransform& t, Vec3& p) { t.SetIdentity(); p.x = p.y = p.z = 0; }` (static forceinline,
    the existing SceneTransform::SetIdentity) instead of hand-chained member stores. The vptr store is first again (as in the original)
    and the 1.0 / zero order inside each matrix (m[0], m[15], m[10], m[5]; m[2], m[1]; m[3], m[7], m[6], m[4]; ...) comes out of the
    scheduler by itself; it no longer depends on the chain spelling (the SetIdentity body and a hand-written body give identical bytes).
- **Scheduling finding (stores through an inlined reference vs direct member stores).** Through a reference parameter of an inlined
  helper, VC6 ranks the helper's stores ahead of the function's direct `this->member` stores whatever their source order (helper
  before or after the member block: same bytes), issues the offset-0 store of each referenced object first (m[0], p.x), and pulls
  offsets 4/8 (m[1], m[2], p.y, p.z) into the latency slots of the next `lea`s. A direct member call (`savedTrunk.SetIdentity()`)
  or two helper calls back to back emit plain reversed-chain order instead (406 / 423). A `Vec3(0,0,0)` assignment (inline
  operator= by reference) acts like the helper. Use: when a constructor's member stores come out in a "sorted" order no chain
  spelling explains and the vptr store sinks, try routing the group through an inline function taking the member by reference.
- CarRain residue: trunkPos.x is hoisted behind the trunk 1.0 stores and trunkPos z/y take the slots between the new-size leas that
  the original gives hood m[2]/m[1]; i.e. the original's position stores are not in the early (reference) stream while both
  matrices' are. Tried: position chains direct (after push), assign/chain mixes (368-376), helper param order, position first in
  the helper, hood-first orders, member-initialiser positions (904). Loop unchanged (spill/RMW-increment shape): FillRainVerts helper
  neutral; SnowFall's per-store increments 1065 / 333 / 156 lines; u2/v2 zeroed in a pass after the four vertices 1059 / 329 / 135
  (u2/v2 stay spilled but VC6 does not hoist them, so the original's head-of-loop u2/v2 pairs are source order, not scheduling);
  that pass before the vertices makes u/v the spilled cursors instead (355 / 172).
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 0 definite (104); relocset 6; ehcheck 2 definite; phantoms 516 -> 515
  definite. Changed: include/unk_46d830.h, src/unk_46d830.cpp, src/unk_4766d0.cpp (dated line), this section.
- WindowRain::WindowRain 0x4766d0: unchanged (934 / 924, 338). Uniform per-vertex order normal, u2, v2, colour, u, v: 911 / 334 /
  125 lines (under size, not kept); the vertex-0 colour store after vertex 1's normal/u2/v2 is an x87-latency fill.

## Iteration 258 (RainEffect::Update, UpdatePathTarget) (2026-12-17)

- RainEffect::Update 0x473470 (src/unk_472c90.cpp, ~60 compiles): 3274 -> 3304 B (orig 3324), 2835 -> 2747 differing, raw insdiff
  763 -> 726, --norm 259 -> 256. EH tables already match (maxState 28); triage's "0,0" EH difference is the two bool BYTE stores.
  - BEHAVIOUR FIX: the original's splash loop is `for (j = 0; j < splashDrawCount; j++)` with `s++` at the end of the body; its
    `!found` jump goes to j++ (0x474115) past the s++ (0x47410c), so `continue` keeps the same splash. Ours advanced s every pass.
  - Kept, each read off the original: r = 0 before the loop and &query.tris after CollectNear; a file-local SetProjection inline
    (vf51's three float param homes, the original's 9 instructions; the same inline as src/unk_464ab0.cpp's); eyeDot through fwd;
    rel computed and adjusted x, y, z; `const ScenePoint& n = tri->normal` ([ebp-0x128] home); Normalize(Vec3&) helper (exact
    normalise schedule).
  - Header lead (include owner): SetProjection is defined twice (unk_464ab0.cpp, unk_472c90.cpp); one inline in a header shared by
    both would be the original's shape.
  - Evidence, not kept: lo/hi as copies of camera->position reproduce the original's 45-instruction setup exactly (3338 B) but flip
    camera/vertex esi/edi in the drop part (2774, raw 840); no tie lever found (renames, orders, helpers, whole copies). Left: `this`
    spilled at entry to [ebp-0x124] with tri in ebx in the pick block (ours keeps this in ebx and spills tri; only 0x488880 shares
    the `mov reg,ecx; mov [ebp-x],reg` entry), the A/B scale operand order, slot layout.
- AIDriver::UpdatePathTarget 0x49c130 (src/unk_49b8e0.cpp, ~18 compiles): 3838 -> 3826 B (orig 3877), 3153 -> 3167 differing,
  raw 933 -> 925, --norm 221 -> 227. Kept: d1/d2 as NLEN(n), the original's (z*z + x*x) + y*y tree (value unchanged, n.y is 0;
  the iteration-156 remark that the original loads the y term second does not match the listing); AddV(n, unk140) so unk140 is
  read through ebx ([ebx+4], [ebx+8]) as in the original. Not kept: dropping `n.y *= il1` (the original's missing y*il is VC6
  folding 0*il with the store kept; without it 0*w folds as well, 3806 / 3139 / raw 722 but the y store and multiply vanish);
  ScaleV(n, w) in any form (identical: the original's k home at [esp+0x10] does not appear); unk134 stores through a cast
  pointer (identical). Left: w held on the FPU across the il normalise, la/lb fxch+fdiv, unk134 stores through the Spline
  `this` (ecx), P/Q tail (segment 34, -13 instructions). Other functions in the file unchanged: 0x49d970 1318, 0x49e3d0 1526,
  0x49f1f0 163.
- Merge review (iteration 258): both accepted. CarRain 431 -> 341 (CarMatrix retired: it is the real SceneTransform; phantoms
  516 -> 515; ResetPart helper; finding: stores through an inlined helper's reference parameter issue ahead of direct this->member
  stores). RainEffect::Update 2835 -> 2747, 3274 -> 3304 B, and a BEHAVIOUR FIX: the splash loop's `continue` keeps the same splash
  (s++ at the end of the body; the original's !found path jumps past it). UpdatePathTarget accepted on the listing evidence (NLEN
  order, AddV reading unk140 through ebx; raw 933 -> 925) although differing bytes rose 3153 -> 3167 and size went 3838 -> 3826.
  Header lead: SetProjection is now defined in unk_464ab0.cpp and unk_472c90.cpp — one shared inline in a header is the original's shape.

## Iteration 259 (LoadSoundFiles, SetProjection) (2026-12-17)

- **Stage::LoadSoundFiles 0x416260 (src/unk_416240.cpp, ~45 compiles): 1838 -> 1822 B (the original's size), 807 -> 10 differing,
  raw insdiff 224 -> 20 lines.** Still NONMATCHING. Same behaviour (previous body: commit a150de8).
  - **Scope lever: an enclosing block keeps two big locals apart.** Sibling blocks share slots, so `if (Exists) { File f; }` then
    `if (Exists) { File f2; }` gives one 0x4078 slot; f2 at function scope after `if (!Exists) return;` keeps two slots but clones the
    path destructor at the return (+30 B). The original has both: two slots and the missing-.spf exit jumping straight into the one
    path-dtor tail (whose epilogue VC6 then duplicates after the inline dtor's two arms). Both phases inside one
    `do { ... } while (0)` with `break` give exactly that, because f2's scope (the do block) encloses phase 1's block. Toy check
    (VC6 testbed): sibling ifs, nested ifs, else, for, `goto` over a `{ File f2; }` block all share; only the enclosing block
    (do/while + break, or equivalently a goto out of it) keeps 0x8004 vs 0x4004. Wrapping only phase 2 shares (the older tries).
  - **Buffer size from the slot map:** the original's small slots are $T/tmp 0x20, count/i 0x24, num 0x28, magic 0x2c, ver 0x30,
    count2 0x34, idx 0x38, this 0x3c: num has exactly 4 bytes. One function-scope `char num[4]` for both _itoa calls (and separate
    magic/ver ints) reproduces the frame; char[8] at function scope makes it 4 bytes larger, char[8] per block shares tmp's slot.
    This reverses the 2026-11-01 num[8] ruling of this function on the 0x487b50 precedent (buffer[4], "keep the bug"): the
    original overflows for stage numbers >= 1000 (stages are single digits). Flagged for the merge review; without it the
    function stays at 1819 B / ~830 differing.
  - **`std::char_traits<char>::copy` in string stand-ins, not memcpy:** xstring's _Tr::copy puts the rep-movs count copy in eax as
    the original (AppendA: 809 -> 267; AppendS: -> 10 and its 2-byte register swap gone). Same finding as iteration 39 (RunAttract).
  - Left (10 B): at all five append copies the original loads path.ptr before path.len (lea base = len), ours len before ptr (base
    = ptr). Not the expression (`len + ptr`, `&ptr[len]`, `ptr + size()` identical), not the stand-in (a real `std::string +=` at the
    .spf site gives the same len-first order; SndPath as a class template, xstring's two-level append and `if (m > 0)` forms
    identical), not a symbol-count tie (1..12 typedefs before SndPath: no change). Both orders occur in the original (Slot3 0x43ba03
    len-first, 0x43ba6c ptr-first, both real-string code), so it is context; LoadReset 0x414c23 (exact, real string) is ptr-first.
- **SetProjection (fov, aspect 1, near, far through RenderDevice::vf51) is one inline in include/rallytrophy.h** after RenderDevice;
  the copies in src/unk_464ab0.cpp (on the RaceDeviceSlots view, SetClear) and src/unk_472c90.cpp are in dated `#if 0` blocks, and the
  mirror's three calls pass DAT_0056b0ac (a RenderDevice*) instead of `(RaceDeviceSlots*)DAT_0056b0ac`. Both TUs identical per function
  (RainEffect::Update 3304 / 2747). Reactors: the inline alone flipped LoadConfig 0x411600 (3 B), FUN_004a2440 (1973 B) and SnowFall
  0x474c50 (4 B); typedef probe after it: LoadConfig exact at +5, +8, +10 (not 1-4, 6, 7, 9), the other five reactors exact at +5 and
  +8. Settled with +5 real symbols: RenderDevice::vf23(float) / vf24(int) / vf41(int, float, float), the signatures the
  RaceDeviceSlots view calls at the same slots (Slot23(1.0f), Slot24(2), Slot41(5, 0.04f, 0.49f)); tagged fakematch (residue) in the
  header, old lines in `#if 0`. All six reactors exact.
- Full: MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; every NONMATCHING listing identical to main except LoadSoundFiles;
  reloccheck 0 definite (104); relocset 6 of 61; ehcheck 2 definite; phantoms 515 definite (no new row).

## Iteration 259 (PlaceAt, ShadowUpdater::Update) (2026-12-17)

- **ShadowUpdater::Update 0x4b9d30 (src/unk_4b9d30.cpp): raw insdiff -/+ lines 463 -> 366, --norm 171 -> 94, frame 0x218 -> 0x224 (the
  original's), EH structure now the original's (ehcheck --nonmatching: frame hints only; maxState 10 -> 9); 1723 -> 1704 B (orig 1750),
  differing 942 -> 1195 (positional: every slot below w is still shifted).** Still NONMATCHING. ~75 compiles.
  - **BEHAVIOUR FIX.** `av` (Vec3, EH state 5), `up` / `u`, `d` and the c0..c2 camera-position copy are the four rows of ONE Mat4Local
    `axes` (side, up, view direction, eye: the original's -0x4c..-0x10 block, state 5 = its destructor). invAxes.SetInverseOf (0x472c90 =
    SceneTransform::SetInverseOf, a 4x4 transpose at stride 4) was given &av.x and read unrelated stack floats as rows 1-2; and
    invAxes.m[13] / m[14] paired up/d's z with the camera's y (`u[2] * c1 + u[1] * c2`). Now proper dots in the original's term order
    (m[12] x, z, y; m[13] / m[14] y, z, x). The second X87Cross writes into the up row itself (the original's -0x3c; the up vector
    re-orthogonalised, not a second variable).
  - Also from the listing: Mat4Local declaration order axes, invAxes, clip, q (ehmap: state 6 is the SetInverseOf target at -0x1b0,
    7 = clip, 8 = q; bytes identical, EH map now right); `Set3(float*, const Vec3&)` copies the operator- temporary into the dir row (no
    named Vec3: the original has no EH state for it; ours had state 9) and the camera position into the eye row (one &cam->pos base:
    `add edi,0x14; push edi` and [edi]/[edi+8]/[edi+4] as the original); the centre transform through X87XformT (the original's
    param homes -0x58/-0x50 are shared with X87Cross's, so it was an inline function; the four one-use mA/mT/mO/mP pointers are gone);
    the `a` alias of av dropped (norm 124 -> 96 alone); x and z normalised in place before atan2 (the original spills len and divides
    from memory: `fstp len; fdiv len; fld z; fdiv len`).
  - **Frame tie (name-keyed):** invBody/invProd (both 64 B, 4 refs each) swap slots with the names only (toBody/toProd or swapped names
    flip them; invRel/relInv/prodInv/bodyInv/invProduct/worldToBody... do not). invCam/invAxes do not react to renames.
  - Left: the operator- temporary sits at the frame bottom (orig -0x60 next to `this`, sharing a 16-byte pool with the inline-param homes
    -0x58/-0x50 and len; header probe without ~Vec3 does not move it), so all slots below w are 0x10-0x1c off; ang in a frame slot (orig
    cam's arg slot +0xc with z and f4; f8 at +8); z int copy hoisted into the invProd block; X87Cross homes stored before the operator-
    call; dir normalise holds dir.z twice (fstp st(2) core; double z/y forms 102-136 norm, not kept); loop g2/g4 spills; Dot3 x-term
    operand ties.
  - Header lead (include owner): Mat4Local (include/unk_4b9d30.h) is SceneTransform (SetInverseOf 0x472c90 and Multiply 0x4b5540 are
    SceneTransform members; empty ctor/dtor, 64 bytes): a retype would retire a view.
- **Car::PlaceAt 0x45cc30 (src/unk_45ad10.cpp): 749 -> 745 differing (3614 B, orig 3623), raw 86 -> 76.** The asm operand homes declared
  in the original's store order (loop 1 point, matrix, result; final loop's TRANSFORM_ADD point before result). ~30 compiles.
  - **Size lever (header, not kept):** the spring clamp as a member accessor read twice — `if (f > w->local.y - spring[i].MinLength())
    f = w->local.y - spring[i].MinLength();` with `float MinLength() const { return suspMin; }` on EmptyBlock<0x34>
    (include/unk_45e480.h; prototyped in a scratch copy, restored): **3623 B = original, 143 differing, raw 54, --norm 50**, the other
    functions of the file unchanged. VC6 CSEs every plain spelling (re-read, ternary, swapped compare: 3612-3614); an inline accessor
    read is not CSE'd, giving the original's `fld top; fld ly; fsub st,st(1) ... fld top; fld ly; fsub st,st(1)` reload. The
    iteration-122/136/152 obstacle (the sqrt tree flipping with the reload) is gone since the iteration-215 Car-member rewrite. The
    file-local W6_Rd(&spring[i].suspMin) gives the same 143 (it is the read UpdateWheelContact already uses for the same field and the
    same clamp), but is a steering read in a NONMATCHING function, so not kept. With the header accessor UpdateWheelContact's
    W6_Rd(&r[-3]) reads could become the same member call.
  - Left at 143 (scheduling only): trans[1]/[2] zero stores around the pos.x fstp, query limit store after Erase (as 0x4581f0), `dir *= k`
    push/fmul interleave in loops 1-2, b's home store after the fwd.y fsub, qp copy int loads, settle-loop `fld st(0); fmul dir.x`.
- Car::UpdateWheelContact 0x45c700: not attempted (budget); unchanged 1138 / 235.
- Result (one full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6;
  ehcheck 2 definite; phantoms 515 definite; analysis/*.txt identical to main (phantom-findings.txt regenerated with only a stale
  line number in src/unk_49b8e0.cpp, restored). Changed: src/unk_4b9d30.cpp, src/unk_45ad10.cpp (no header), this section. Every `//`
  line of the main repo's versions of both files is present. ~105 single-file compiles + 1 full run.
- Merge review (iteration 259): both accepted. LoadSoundFiles 807 -> 10 at the original size (one do { } while (0) around both
  phases; char_traits::copy in the SndPath stand-in; `char num[4]` accepted: the original's frame leaves exactly 4 bytes, the overflow
  for stage numbers >= 1000 is the original's and is documented at the declaration for the port — same ruling as 0x487b50 and
  iteration 252's InitEnvironment). SetProjection is one inline in rallytrophy.h; reactors settled with real vf23/vf24/vf41
  parameters (tagged). ShadowUpdater::Update: BEHAVIOUR FIX — av/up/d/eye are the four rows of one Mat4Local `axes` (SetInverseOf
  read rows 1-2 from unrelated stack floats; invAxes m[13]/m[14] paired wrong components); frame and EH states now the original's;
  differing 942 -> 1195 is positional (raw 463 -> 366). The in-place x/z normalise before atan2 keeps the same meaning (direction,
  scaled) — not iteration 151's angle-into-z reuse. PlaceAt 749 -> 745. LEADS for the next header owner: EmptyBlock<0x34>::MinLength()
  accessor (include/unk_45e480.h) gives PlaceAt 3623 B (original size) / 143 differing; Mat4Local = SceneTransform.

## Iteration 260 (PlaceAt accessor, Mat4Local) (2026-12-17)

- **Car::PlaceAt 0x45cc30 (src/unk_45ad10.cpp): 3614 -> 3623 B (the original's size), 745 -> 143 differing, raw insdiff -/+ lines 76 -> 54.**
  Still NONMATCHING. `float MinLength() const { return suspMin; }` on EmptyBlock<0x34> (CarSpring, include/unk_45e480.h) and the clamp
  `if (f > w->local.y - spring[i].MinLength()) f = w->local.y - spring[i].MinLength();` (old lines in `#if 0`): the inline accessor read is
  not CSE'd, giving the original's two `fld top; fld ly; fsub st,st(1)` reads. Reactors: none moved (winmain, SaveGame::LoadSlot,
  Car::SunFactor exact after the header step; the other three reactors' TUs do not include unk_45e480.h; full run clean), so no settling.
  No gain on top (~12 compiles): sphere/limit store orders (143-162), `vec1430.limit` / `q->sphere` (3626 / 3620), qp copy before len (159),
  settle-loop `dir.x = k * dir.x` (143, commuted) / `(k = -len)` (167), a/b declaration orders (143), `body->right.x = 1.0f` (3607).
  Left (scheduling only): trans[1]/[2] zero stores around the pos.x fstp, the limit store sunk below the mn/mx copies, `dir *= k`
  push/fmul interleave in loops 1-2, b's home store, qp int loads, settle-loop `fld st(0); fmul dir.x`.
- **Car::UpdateWheelContact 0x45c700:** its four W6_Rd(&r[-3]) reads as `spring[i].MinLength()` build 1158 B / 919 differing (the i * 0x34
  index replaces the r walk's [r-0xc]); not kept (1138 / 235). No other W6_Rd read of suspMin exists.
- **Mat4Local retired (include/unk_4b9d30.h, old struct in `#if 0`): it is SceneTransform.** ShadowBody::matA / matB are SceneTransforms
  (old float[16] lines in `#if 0`; unk_4b9d30.h now includes scene_object.h); ShadowUpdater::Update's eight matrix locals are SceneTransform,
  SetInverseOf takes the source matrix (body->matB, cam->matB, prod, axes) and Multiply its operands by pointer (&body->matB, &invCam /
  &invAxes). 0x4b5540 is defined as `SceneTransform::Multiply(const SceneTransform* a, const SceneTransform* b)` in src/unk_4b5360.cpp (same
  asm body; `// SYMBOL:` lines pick the two Multiply overloads 0x4b5540 / 0x4b55e0; old definition line in `#if 0` above the marker block,
  since a `#if 0` inside the block would be taken as the definition). ShadowUpdater::Update unchanged (1704 B, 1195 differing, raw 366);
  the four TUs including unk_4b9d30.h (unk_4ae4b0, unk_4b5140, unk_4b5360, unk_4b9d30) identical per function. scene_object.h only got a
  dated comment line. Phantoms 515 -> 513 definite (the Mat4Local::SetInverseOf and SceneTransform::Multiply rows gone, no new row).
- Result (full run): MATCH 2024 / NONMATCHING 61 / DIFF 0 / COMPILE FAILED 0; per-function listing identical to the baseline except
  PlaceAt (745 -> 143) and the two Multiply names; reloccheck 104 findings, 0 definite; relocset 6; ehcheck 2 definite; phantoms 513
  definite (analysis/phantom-findings.txt regenerated whole: the two rows gone and line-number shifts in scene_object.h / unk_45e480.h).
  Changed: include/unk_45e480.h, include/unk_4b9d30.h, include/scene_object.h, src/unk_45ad10.cpp, src/unk_4b9d30.cpp,
  src/unk_4b5360.cpp, analysis/phantom-findings.txt, this section. ~30 single-file compiles + 2 full runs (baseline, final).
- Lead: ShadowBody (pos 0x14, matA 0x20, matB 0x60) has RenderCaster's layout (include/unk_469630.h) and SceneNode's local/world
  matrices at the same offsets; a retype to the real class would retire another view.

## Iteration 260 (LoadSoundFiles, ConvertImageFormat) (2026-12-17)

- **Stage::LoadSoundFiles 0x416260 (src/unk_416240.cpp): EXACT (1822 B; was 10 differing).** The last 10 bytes were the ptr/len load
  order at the five expanded append copies (`lea edi,[len+ptr]`, ptr loaded first). Fix: SndPath's destructor is <xstring>'s
  `~basic_string() {_Tidy(true); }` with _Tidy's body expanded (TidyIn, plus xstring's _Refcnt) instead of
  `((std::string*)this)->~basic_string()`. Same code (the out-of-line ??1SndPath is byte-identical to 0x430720, the original's funclet
  target); the cast is gone. Old line in a dated `#if 0` at the struct; attempt history moved to analysis/history/unk_416240.md.
  - **Lever: an expanded append's base/index order follows the function's inline STRUCTURE, not just which members expand.** Toy
    probes (two `+=` sites with _Grow/_Eos calls): the real std::string gives [ptr+len] at both, the stand-in [len+ptr]; adding one
    inline level to the stand-in's destructor (the cast call of the real dtor vs the _Tidy body) flips it; symbol-count typedef
    sweeps (0..34 before the class or the function) do not. Whether a later site expands _Eos inline also flips earlier sites
    (NOTES iteration 28's "which other members expand"). So for a stand-in with a swapped copy order, check its ctor/dtor inline
    depth against <xstring> first (`_Tidy(), assign(...)`, `~basic_string() {_Tidy(true);}`).
  - Measured, not used: the plain std::string body (the three 1.00 DEBUG_LOG lines restored, SfxRec as a std::string member) gets the
    original's order at all five copies, but needs ~5 trailing inline calls for the call pattern (append(s,n) out of line twice, _Eos
    inline in the loop: only partly, the loop's += then calls _Eos) and brings back the old ebx/ebp swap and missing `this` spill
    (1798 B, 1277 differing).
- **ConvertImageFormat 0x4ab010 (src/unk_4aaca0.cpp): still 2282 / 1241 (orig 2302), insdiff --norm 331. BEHAVIOUR FIX:** the AStr/CStr
  string-temporary stand-ins had empty destructors, so the throw's unwind funclets never freed the "Out of memory" string; they now
  are std::string's (`TidyIn(true)`, same pattern as SndPath; the out-of-line ??1CStr is byte-identical to 0x430720). Bytes of every
  function in the file unchanged (FUN_004ab910 51, FUN_004abf30 474, FUN_004ac920 886); ehcheck --nonmatching: the state-12 funclet
  finding is gone (2 same structure, 0 hints).
  - The EH "state sequence" difference of the brief is not an unwind-order difference (ehmap: same map, 7 throw sites x string temp +
    logic_error): it is the zero register. The original stores the first site's state 0 from ebx/bl; ours has zero in ebp (no byte
    form, so an immediate), and at the fmt3/fmt6/fmt0 sites ours loads the state constant into the free ebx (`mov ebx,4/8/0xc`).
  - Measured: destructors declared out of line and aliased to the basic_string dtor (VidString style) 2287/1254 and the exception
    objects' slots move (an empty inline dtor counts in the inline budget); the AStr ctor as xstring's `_Tidy(), assign(s)` with an
    inline _Tidy body is NOT expanded (call with `push 0`) and that fixes the src/zero swap (ebp = src, ebx = zero) at 2289/1597; with
    __forceinline the swap comes back (2287/1254). Identical: comma-form zero stores, char_traits::length / nested AssignS,
    char_traits::copy in CStr. fmt10 `row = img->pixels` after the memset 2355/1688 (inline-budget boundary, as before).
- Result (one full run): MATCH 2025 / NONMATCHING 60 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 60;
  ehcheck 2 definite (unchanged); phantoms 515 definite (phantom-findings.txt regenerated: only SndPath line numbers moved). Changed:
  src/unk_416240.cpp, src/unk_4aaca0.cpp, analysis/history/unk_416240.md, this section (no header). Every `//` line of the main repo's
  versions of both files is present (LoadSoundFiles' history in analysis/history; its NONMATCHING marker is now FUNCTION).
  ~35 workspace compiles + ~45 toy probes + 1 full run.
- Merge review (iteration 260): both accepted. Stage::LoadSoundFiles EXACT (2025): SndPath's destructor in <xstring>'s own shape
  (`_Tidy(true)` inline) instead of calling the real destructor through a cast — the extra inline level had flipped the ptr/len load
  order at all five appends; the cast between unrelated types is gone; history moved verbatim to analysis/history/unk_416240.md.
  ConvertImageFormat: BEHAVIOUR FIX — the AStr/CStr stand-ins had empty destructors, so the "Out of memory" temporary leaked on
  unwind; the EH-sequence difference is the zero register (ebx vs ebp), not a different unwind order. Car::PlaceAt at the original
  size, 745 -> 143 (EmptyBlock<0x34>::MinLength accessor; no reactor moved). Mat4Local retired for SceneTransform (phantoms 515 ->
  513). Lead: ShadowBody has SceneNode's layout (position 0x14, local 0x20, world 0x60) — retype to retire another view.

## Iteration 261 (string stand-in destructors, ShadowBody) (2026-12-17)

- **Shared <xstring>-shaped stand-in part: include/xstring_rep.h `XStringRep`** (allocator, ptr, len, res; xstring's _Refcnt as
  `Refcnt` and _Tidy expanded as `TidyIn(bool)`; ctor `XStringRep(const std::allocator<char>&)`). A stand-in derives from it and its
  destructor is `~X() { TidyIn(true); }` = <xstring>'s `~basic_string() {_Tidy(true); }`, not the real destructor called through a
  cast to std::string (iteration 260's lever). Each stand-in keeps its own out-of-line members (Tidy 0x402700, Assign, Grow, ...).
  Per stand-in (single-file compiles of every including TU, per-function listing compared with the baseline):
  - converted, every function identical: PropPath (src/unk_416f30.cpp: Stage::Load exact; Stage::FUN_00417540 2332 B / 1480, raw
    insdiff identical: it has no string, the append lever has nothing to act on), LoadSoundsPath (src/unk_414fe0.cpp, 11/11),
    DefStr (src/unk_4b8b10.cpp, 14/14, ehcheck 2 identical), ModelRecordString (include/unk_4af230.h; fields were size/capacity;
    all 8 TUs through unk_4af960.h identical, including the other agent's src/unk_4af230.cpp), ModelUploadCreateMessage
    (include/unk_4ae4b0.h; no function uses it), and the iteration-260 copies SndPath (src/unk_416240.cpp, LoadSoundFiles still
    exact) and AStr / CStr (src/unk_4aaca0.cpp: 2282/1241, 51, 474, 886 unchanged) now share the base instead of their own copies.
  - **BEHAVIOUR FIX: CStr in src/unk_419f00.cpp had an empty destructor** (the iteration-260 pattern): the "missing collision model"
    temporary of ColModel::ColModel 0x419f30's throw was never freed. Now `~CStr() { TidyIn(true); }`; bytes unchanged (2380 / 761);
    ehcheck --nonmatching: the state-0 funclet finding (orig jmp 0x430720, built ??1CStr) is gone (??1CStr is now the std::string
    destructor's body). The scan over every struct with a std::allocator<char> member found no other owning stand-in with an empty
    or missing destructor (SkStr, C4_LineLayout, FlareStringBase and the `int alloc` / `BYTE alloc[4]` structs are views of real strings).
  - not converted: BmfTag (include/unk_4af960.h): with TidyIn ModelFile::ModelFile 0x4af950 (other agent's TU) 0 -> 87 differing (the
    original calls _Tidy(true) for the tag and expands the BmfString's; ours the reverse); as `BmfTag : ModelRecordString` 1235 B / 535
    and ModelFile::ReadMesh 1334 B / 423. NameStr (src/unk_411170.cpp, not in the brief, same cast destructor): LoadConfig 0x411600
    0 -> 6 (reactor); the include alone is exact, the base with the cast destructor also 6, so it is the symbol count; typedef probe
    k = 0..8 before LoadConfig: 6, 9, 9, 6, 9, exact, 6, 6, exact; no evidenced declaration of weight 5 / 8 found, reverted with a
    dated note. BmfDirString (src/unk_4af230.cpp) is the other agent's file: not touched.
  - Not swept: the ~20 stand-ins whose destructor already is xstring-shaped with their own copy (`Free(true)` / `Tidy(true)` /
    the _Tidy body written in the destructor: PinnedString, SceneName, PathString, StrT, TS_Str, H4D_Str, ...): sharing XStringRep
    there is dedup only and several reach the reactors (scene_object.h's SceneName reaches all six).
- **ShadowBody retired: it is SceneNode** (include/unk_4b9d30.h, old struct in `#if 0`): ShadowUpdater::Update(SceneNode* body,
  SceneNode* cam, ...), matB = world, matA = local, pos = position (ScenePoint, so `w` is a ScenePoint, Set3 takes one and
  `w - cam->position` is ScenePoint::operator-, the same 0x414330). ShadowUpdater::Update unchanged (1704 B, 1195 differing, raw insdiff
  366 identical); unk_4ae4b0 / unk_4b5140 / unk_4b5360 identical. Phantoms unchanged (ShadowBody had no methods).
  - Lead: CarShadowTarget (include/unk_469630.h, Car+0x20f0) is a ShadowUpdater (phantom row CarShadowTarget::Update -> 0x4b9d30);
    retiring it needs Car::UpdateShadowTarget's `int a` (the camera) typed as SceneNode* through UpdateLighting and the Car
    prototypes in unk_45e480.h / unk_481390.h (the latter reaches the reactors); not done.
- Reactors: no header step reached them (xstring_rep.h is included only by the converted TUs; unk_4af230.h / unk_4af960.h /
  unk_4ae4b0.h / unk_4b9d30.h reach none of the six reactor TUs); NameStr's flip above was measured and reverted.
- Result (one full run): MATCH 2025 / NONMATCHING 60 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6;
  ehcheck 2 definite; phantoms 513 definite (analysis/phantom-findings.txt regenerated whole: only line numbers moved in the converted
  files). Changed: include/xstring_rep.h (new), include/unk_4af230.h, include/unk_4af960.h (note only), include/unk_4ae4b0.h,
  include/unk_4b9d30.h, src/unk_416f30.cpp, src/unk_416240.cpp, src/unk_414fe0.cpp, src/unk_4b8b10.cpp, src/unk_4aaca0.cpp,
  src/unk_419f00.cpp, src/unk_411170.cpp (note only), src/unk_4b9d30.cpp, analysis/phantom-findings.txt, this section. Every `//` line of
  the main repo's versions of the changed files is present. ~50 single-file compiles + 1 full run.

## Iteration 261 (ReadBatch, PlaceAt) (2026-12-17)

- **ModelFile::ReadBatch 0x4b1af0 (src/unk_4af230.cpp): EXACT (970 B; was 86 differing).** Two changes together: the throw's message is a
  real `std::string("BMF batch chunk failed ...")` temporary (was `*(std::string*)&BatchStr(...)`, a cast between unrelated types), and the
  named colour `DWORD c = rec.color | 0xff000000;` that ReadBatchSmall already has (tagged `// fakematch:` the same way). Measured: real
  string alone 970 / 86 (the rotation hunk), named colour with BatchStr 969 / 601 (file / ntris ebx / ebp swap), both 970 / 0. So the
  long-standing "deciding difference between Big and Small outside the colour statement" (iterations 242-248) is the message string: the
  original ReadBatch builds a real std::string there, ReadBatchSmall the stand-in shape (with std::string in Small: 964 / 963 B, 599,
  the swap appears there instead). Same family as iteration 260's lever: the inline structure of the string construction decides a
  register tie elsewhere in the function. Old lines in dated `#if 0`; attempt history moved verbatim to analysis/history/unk_4b1af0.md.
  ehcheck: the file's 12 EH functions identical.
- **String stand-in destructors in <xstring>'s shape (same file, bytes unchanged):** BmfDirString (`((std::string*)this)->~basic_string()`
  cast, the brief's target), BStr and BatchStr (`Tidy(true)` out of line) now have `~X() { TidyIn(true); }` with _Tidy's body expanded
  (Refcnt / TidyIn, as SndPath in src/unk_416240.cpp). The out-of-line ??1BmfDirString / ??1BStr / ??1BatchStr are byte-identical to the
  original's 0x430720 (objcmp; BStr / BatchStr were `push 1; call _Tidy` bodies before). Every function of the file kept its bytes
  (ModelFile::ModelFile, ReadMesh, ReadBatchSmall included); the BmfDirString change alone left ReadBatch at 86.
- **Car::PlaceAt 0x45cc30 (src/unk_45ad10.cpp): no change kept (3623 / 143, raw insdiff 54), ~14 compiles + 4 VC6 toy probes.** No effect or
  worse: W4_Scale(dir, k) helper in the settle loop (143) or loops 1-2 (2014: k no longer stored), k before the dir copy (926), per-component
  `*= -len` (258), limit store before Erase (208), `TriCollector& q`, q through a cast view, the world copy as a SceneTransform assignment
  (all 143, identical). Toy probes of the post-Erase block (q = &member, sphere through this, mn/mx locals): every spelling and five store
  orders put the immediate limit store last, as ours; stores through q and this reorder freely (no alias barrier), so the original's early
  limit store has another cause.
- **Car::UpdateWheelContact 0x45c700: no change kept (1138 / 235), ~4 compiles.** Lead: the pair copy through a pointer (`const W6_Pair* pr =
  &st->pair[...]; ... = *pr;`, one-use, not kept) gives the original's `lea eax,[eax+ecx*8+0x38c]; mov eax,[eax+4]` (1141 B, 239): 3 of
  the 6-byte gap; the rest is the wheelSurface walk pointer reloaded from its slot in the surface block. Frame: the original puts pNew in
  t's slot (-0x24) and vNew at -0x20, ours the reverse (a 4:4 count tie); operand/compare spellings and `pNew += prev` do not move it.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 59;
  ehcheck 2 definite (503 MATCH functions with EH, ReadBatch now among the identical); phantoms 513 definite (analysis/phantom-findings.txt
  and eh-findings.txt regenerated whole: line-number shifts in src/unk_4af230.cpp and the EH counts only). Changed: src/unk_4af230.cpp,
  src/unk_45ad10.cpp (attempt lines only), analysis/history/unk_4b1af0.md, analysis/phantom-findings.txt, analysis/eh-findings.txt, this
  section (no header). Every `//` line of the main repo's versions of both files is present (ReadBatch's marker and notes in
  analysis/history/unk_4b1af0.md). ~45 single-file compiles + ~4 toy probes + 1 full run.
- Merge review (iteration 261): both accepted. ModelFile::ReadBatch EXACT (2026): the throw's message is a real std::string
  temporary (was `*(std::string*)&BatchStr(...)`, a cast between unrelated types) plus ReadBatchSmall's named colour (tagged
  fakematch; allowed as the function is exact) — the Big/Small difference iterations 242-248 could not find was the message string.
  New include/xstring_rep.h: one XStringRep base (<xstring>'s _Tidy inline) shared by SndPath, AStr/CStr, PropPath, LoadSoundsPath,
  DefStr, ModelRecordString, ModelUploadCreateMessage (same bytes everywhere); BmfDirString/BStr/BatchStr in unk_4af230.cpp got the
  same shape in parallel (fold them onto XStringRep next). BEHAVIOUR FIX: ColModel's CStr had an empty destructor (the "missing
  collision model" throw leaked its string). ShadowBody retired: it is SceneNode (same bytes). Not converted: BmfTag (ModelFile ctor
  0 -> 87), NameStr (LoadConfig reactor flips 0 -> 6). Lead: CarShadowTarget (Car+0x20f0) is a ShadowUpdater.

## Iteration 262 (real string messages) (2026-12-17)

Task: replace the cast-built strings `*(std::string*)&X` with real std::string (or the real class) where every result stays
identical or improves (lever: ModelFile::ReadBatch, iteration 261). ~70 single-file compiles + 2 full runs.

| Site | Function | Change | Result |
|---|---|---|---|
| src/unk_40c790.cpp:1846 | Stage::InitEnvironment 0x4137c0 (NONMATCHING 183) | real message string / whole function on std::string | not kept (1971 / 2068 / 2388 / 2063; see below); stays 183 |
| src/unk_4af230.cpp:319 | ModelFile::ModelFile 0x4af950 | `ModelNamedValue tag(*chunk); if (tag.name != "MAIN")` (was BmfTag through a cast) | kept, exact |
| src/unk_4af230.cpp:600 | ModelFile::ReadMesh 0x4b0e90 | same, `"MODEL"` | kept, exact |
| src/unk_4af230.cpp:602 | ReadMesh | `std::string message(...)` (was BStr through a cast) | not kept: 1282 B / 395 (orig 1328) |
| src/unk_4af230.cpp:724/745 | ReadCamera 0x4b18b0 / ReadCamera2 0x4b19b0 | ModelPartRecord::name as std::string | not kept: ReadModelPart 487 B / 211 (orig 303), ModelPartRecord ctor 22 / 19 |
| src/unk_4af230.cpp:857 | ReadBatchSmall 0x4b1ec0 | `std::string(...)` temporary | not kept: 964 B / 599 (as in 261) |
| src/unk_4af230.cpp:891 | ReadPolylist 0x4b2330 | `std::string msg(...)` (was PStr through a cast); PStr retired | kept, exact |
| src/unk_4af230.cpp (ModelFile ctor) | ModelFile::ModelFile | `std::string directory(dir)` + `append(1, '/')` (no BmfDirString / Str() cast) | not kept: 1219 B / 587 |
| src/unk_4ae4b0.cpp:40 | ModelCacheState::UploadVertices 0x4ae4b0 | `std::string("failed to create vertexbuffer")` (was AStr through a cast); AStr retired; first Bal group 5 -> 1 (tagged fakematch) | kept, exact (Bal 1-4 exact, 0: 1077 / 851, 5: 1113 / 829) |
| src/unk_4b8b10.cpp:300/304 | MeshModel::SetDeformSource 0x4b91c0 | both messages `std::string(...)` temporaries (were DefStr through casts, the second DefStr's hand-expanded ctor); DefStr retired | kept, exact (BudgetId still needed: without it 918 / 618) |
| src/unk_414870.cpp:192 | Stage::LoadReset 0x414b20 | Stage::name as std::string (include/stage.h) | not kept: Stage::~Stage 0x40ebc0 2001 B / 237 (orig 1975) |
| src/unk_416240.cpp:171/203 | Stage::LoadSoundFiles 0x416260 | `SndPath path(name)` / `path.Assign(name, 0, npos)`: SndPath takes the StString (PropPath's iteration-228 form) | kept, exact (casts of name and of the allocator gone) |
| src/unk_420490.cpp:411/527 | StageScreen::LoadCars 0x420db0 / RefreshUnits 0x423b90 | StageEntry's ten strings are std::string (include/unk_420490.h), fields assigned directly (S() cast macro gone) | kept, all 22 functions exact (StageEntry ctor 0x421a80 / dtor 0x421b80 included) |
| src/unk_420490.cpp (Layout) | StageScreen::Layout 0x421fa0 | `entry->s1.c_str()`, `std::string* v, u` (the `(OutStr*)&entry->c` cast gone) | kept, exact |
| src/unk_420490.cpp:737 | Layout | `std::string s` with `+=` | not kept: 4100 B / 2614 (orig 4128) |

- **Stage::InitEnvironment (inline budget measured, not fixed).** The real message string calls assign(s, n) where the
  original expands it around _Grow / _Eos calls (with the function cut after the throw it expands, _Eos too). The whole function
  on real std::string gives the original's call list except the throw's assign / logic_error copy, the `path = "..."` assign and the
  late `env += ...` appends (ours calls, original expands): 2489 B / 2068. With the SetI / SetF / Bits sprite helpers as plain stores
  everything expands (3361 / 2388); with Sprite's SpriteColor members (inline operator float*) 2581 / 2063. A Bal(1) x K probe
  (measurement only) needs K ~ 20 at the end for the original's calls through the throw and the ring loop (2910 / 802). So the
  original spends ~20 more inline expansions after the throw than our real-string form: find its real accessors (sprite colour
  members, scene fields) first; then the FlareString stand-ins can go.
- Unused now but kept: OutStr / FullStr (include/unk_420490.h): retiring them flips the reactor FUN_004a2440 (src/winmain.cpp,
  0 -> 1973: symbol count). BmfTag (include/unk_4af960.h, reaches no reactor) is retired; BStr / BatchStr / BmfDirString
  (src/unk_4af230.cpp) now derive from XStringRep (same bytes). The xstring_rep.h include of src/unk_4b8b10.cpp is in `#if 0`
  (DefStr was its only user).
- Reactors: unk_420490.h reaches all six (member retype only: all exact); stage.h unchanged; unk_4af960.h reaches none.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0 (no function changed state); reloccheck 104 findings,
  0 definite; relocset 6 of 59; ehcheck 2 definite (503 MATCH functions with EH, 501 identical; eh-findings.txt unchanged); phantoms
  513 -> 508 definite (PStr::AssignCall and DefStr's four rows gone, no new row; AStr::Tidy's suspect row gone;
  analysis/phantom-findings.txt regenerated whole). Changed: include/unk_420490.h, include/unk_4af960.h, src/unk_40c790.cpp (notes
  only), src/unk_414870.cpp (note only), src/unk_416240.cpp, src/unk_420490.cpp, src/unk_4ae4b0.cpp, src/unk_4af230.cpp,
  src/unk_4b8b10.cpp, analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed files
  is present. ~70 single-file compiles + 1 full run.

## Iteration 262 (ConvertImageFormat, ColModel) (2026-12-17)

- **ColModel::ColModel 0x419f30 (src/unk_419f00.cpp): 761 -> 645 differing (2380 -> 2381 B, orig 2386), raw insdiff 278 lines.** Still
  NONMATCHING. The plane distance is written as the exact sibling 0x41a890 writes it, `tris[i].d = PlaneD(VP(&verts[a]), tris[i].n);`
  (old q-chain lines in a dated `#if 0`): the original flds the vertex before the normal (the PlaneD operand order). Same 645 with `TR.d =`,
  `VP(verts + a)`, `VP(a + verts)`, `n.Dot(...)`. Worse: q through `tr->n[k]` (1042) / plus `tr->d` (800), PlaneD on the `pa` pointer (1025),
  the sibling's centre copy `*(ScenePoint*)&centers[i] = *(ScenePoint*)tris[i].c` (828, 2378 B), from `((SceneSphere*)tr)->center` (1014).
  - ReadBatch lever (real string message) does NOT transfer: `throw std::logic_error(std::string("missing collision model"))` gives
    2580 / 942 (the logic_error copy expands fully inline; the original calls assign(str,0,npos)); with 10-16 trailing discarded inline
    calls (probe only, not kept) 2382 / 762, the copy's assign a call but the temp's _Eos still inline (original: _Eos call). CStr/ErrStr kept.
  - Left: the size gap is the first EDGE (the original reloads `hi` inside the search loop and `next` at the found-path join: jmp + 3-byte
    reload), `add esi,0x18` before the first Sub, fsub/int-copy scheduling in the filter blocks, the triOk store, [a*16+verts] base/index.
- **ConvertImageFormat 0x4ab010 (src/unk_4aaca0.cpp): no change kept (2282 / 1241, raw insdiff 415).** The real `std::string(outOfMemory)`
  message makes it worse at every site subset (all 7: 2482/1816; sites 1-6: 2516/1844; site 1: 2317/1665; fmt0: 2241/1270), and the
  src/zero ebx/ebp swap stays in all of them. calls.py shows why: the original's sites 1-6 are inline _Tidy (three zero stores) + an
  out-of-line assign(s,n), fmt0 inline _Tidy + inline assign (_Grow/_Eos calls) — exactly the AStr/CStr shapes; a real std::string site in
  this function compiles to the reverse (_Tidy CALL + inline assign) as soon as two or more sites are real, and 4 or 10 trailing discarded
  inline calls (probe) do not move it. So the stand-ins stay, and in this function they are the right model of the original's shape.
  - Not a symbol-count tie: 1-20 file-scope typedefs before the function and 1-9 block-scope typedefs at its top all give 1241.
  - The OR-term order of the fmt5/fmt6 pixel packs is VC6's own (4 and 6 source orders, identical output); ours has fmt6 as
    (>>12, >>8, >>4, >>16) where the original keeps (>>16, >>12, >>8, >>4).
  - Lead (quality, measured, not kept): the function is the real member `void VidImage::Convert(int)` (declared at 0x4ab010 in
    include/unk_4aaca0.h; thiscall, so no dummy `edx` parameter; `fun_004ab910(this)`; data/pitch/bits/bpp; CvtTwin aliased to
    `?Convert@VidImage@@QAEXH@Z`). Registers identical (swap stays); only fmt5's OR order flips, 1243 (+2). It would retire the
    VidImage::Convert phantom row; worth taking once the fmt5 tie is understood. Also identical: `int fmt`, a counted `for (i = 0; i < n; i++)`
    loop in fmt1.
- FUN_004ab910 (51), FUN_004abf30 (474), FUN_004ac920 (886) and every exact function of both files unchanged.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 59;
  ehcheck 2 definite; phantoms 513 definite (phantom-findings.txt / eh-findings.txt rewritten with identical content). Changed:
  src/unk_419f00.cpp, src/unk_4aaca0.cpp (attempt line only), this section. Every `//` line of the main repo's versions of both files is
  present. ~85 single-file compiles (most through try_variants) + 1 full run.
- Merge review (iteration 262): both accepted; no state changes. Casts between unrelated types removed in exact code with identical
  bytes: real std::string messages in UploadVertices / SetDeformSource / ReadPolylist; BmfTag, PStr, AStr (unk_4ae4b0), DefStr retired;
  StageEntry's ten strings are real std::string members; SndPath takes the StString; BStr/BatchStr/BmfDirString on XStringRep;
  phantoms 513 -> 508. UploadVertices' tagged ballast group shrank 5 -> 1 (less steering, still tagged). ColModel 761 -> 645 (PlaneD
  as the exact sibling 0x41a890 writes it). The real-string lever does NOT carry to ConvertImageFormat (the original builds its
  messages exactly as AStr/CStr: inline _Tidy + out-of-line assign; the stand-ins are the right model) nor to ColModel/InitEnvironment
  (inline budget). Lead: Stage::InitEnvironment's original spends ~20 more inline expansions after the throw than ours — find the
  real sprite-colour / scene accessors, then FlareString can become a real string.

## Iteration 263 (InitEnvironment accessors, CarShadowTarget) (2026-12-18)

- **Stage::InitEnvironment 0x4137c0 (src/unk_40c790.cpp): 183 -> 63 differing (2914 / 2914), raw insdiff 88 -> 72 lines, call list
  unchanged.** Still NONMATCHING. The sprite blocks are written the way the engine's matched code writes sprites: each colour
  through an inline four-float setter (`SetColor4(float* c, r, g, b, a)`, the shape of Sprite::InitDefaults' SetColor in
  src/unk_4a8560.cpp and ParallelShadow::Create's SetColour in src/unk_46fdf0.cpp), the int fields as plain stores, per sprite
  texture -> ints (0x98, 0x9c, 0x18, 0x1c) -> colours (-> 0x24); the two glow sprites 0x6b4 / 0x788 get one identical sequence
  (colour 0x60, 0xb8 = -1, 0x18, 0x1c, 0x98, colour 0x70, 0x9c, 0x3c). The 26 SetI / SetF sites, SetV3 and the search-derived
  store orders are gone (helpers in a dated `#if 0`; old sprite lines: pointer line to commit 0795377). Fixed by it: env's
  `push ebx; lea ecx` placement, particles a (sprite9dc) whole block, the glow tail store order; no steering added.
  - **Inline budget is not a count of top-level calls but behaves like inlined size:** the setters with the old SetI sites kept
    (or forceinline) give 2875 B / 2012 (the throw's logic_error string copy becomes an out-of-line copy-ctor call); replacing
    the six `Bits` sky->direction copies with one Vec3::operator= did not restore it; the full setter form (fewer, larger
    expansions than the SetI form) lands back on the original's call list. So the SetI / SetF helpers were also spending budget.
  - Not kept: the skid colour from a typed scene member (`scene.skidMarkColor.x`: 947, 2912 B) or an StSceneState `float[3]` view
    (1013): VC6 then copies x with integer moves (mov edx), the original flds all three, so the raw SceneVec3 read stays; skid as
    `unk60[3] = 0` + SetV3 (70-107); other skid orders (63-174), particles b orders incl. texture / `sprite9e0 = b` positions
    (63-83), glow orders (63-99), the glow sequence through an inline `InitGlow(Sprite&)` (2920 B / 275, budget).
  - Left (63, scheduling only): skid fstp 968/96c/970 one int store apart (original two, 974 first); particles b's 0x6c (w) store
    above 0x98 / 0x9c (original after 0x1c); glow constants 0xb / 1 in ecx / edx (original edx / ecx, 0xb loaded before the
    0x724 stores). Same TU unchanged: Stage::Stage 4880, FillCells 1693, StageGrid::Build 12, LoadEffect 1245, every exact function still exact.
  - The real-string conversion (iteration 262 lead) was not retried on top: with the budget now spent by 12 setters instead of
    ~36 helper calls, the real std::string form is the next measurement (calls.py against the original's list).
- **CarShadowTarget (Task 2): not done (budget).** Scope measured: the camera `int a` of Car::UpdateShadowTarget comes from
  Car::UpdateLighting(int a, int b) (include/unk_45e480.h:510, include/unk_481390.h:202), called only by RaceMode::DrawShadows /
  DrawShadowsExcept (src/unk_4856e0.cpp, virtual slots 20 / 23 in include/unk_481390.h:1108/1114) as `UpdateLighting(b, a)`, whose
  callers pass pointers cast to int: src/unk_491fb0.cpp:580 `DrawShadows((int)ctx, (int)v)` and src/unk_464ab0.cpp:230
  `DrawShadowsExcept((int)&s_context, (int)&s_view, ...)`. Typing the chain therefore touches 4 sources, unk_481390.h (all six
  reactors) and unk_45e480.h; the ShadowUpdater member is 16 bytes (std::vector), so CarRenderView's `unk20f1` pad becomes
  `unk2100`. Next: retype bottom-up (s_view / v -> SceneNode*), one header step at a time with the reactor check.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 59;
  ehcheck 2 definite (503 / 501 identical); phantoms 508 definite, no new row (analysis/*.txt unchanged). Changed: src/unk_40c790.cpp, this section. Every `//` line of the main repo's
  version of src/unk_40c790.cpp is present. ~95 single-file compiles + 1 full run.

## Iteration 263 (TraceNodeSweep, CityLight::Render) (2026-12-18)

- **TraceNodeSweep 0x4bb3a0 (src/unk_4bb170.cpp): 917 -> 745 differing (1645 -> 1630 B, orig 1635), raw insdiff -/+ lines 301 -> 172,
  --norm 107 -> 77.** Still NONMATCHING; same values everywhere (previous body: commit 0795377). The 10 extra bytes were the double load of
  (*list)[i] (tv and p = tv + 24 bytes) and the IV arithmetic VC6 built from it. Levers, in order of effect:
  - Typed triangle records: `TraceTri { float normal[3]; float plane; float centre[3]; float radius; }` (0x20 B, file-local for now),
    one pointer `rec` stepped by `rec++`, and ef = w - rec->centre through `Sub3(&ef.x, &w.x, rec->centre)`. The IV-base lever of
    iteration 256 holds for a pointer argument too: VC6 bases the strength-reduced record pointer on &centre[2] (+0x18, edi), the
    original's, and keeps rec itself in its slot for the normal.x reads and the PointInTri argument. With plain field reads only (no
    Sub3 of a record field) VC6 keeps one IV at rec+0 (1605 B / 1304); with ef by the 3-float ctor the base moves (559 lines).
  - With that, `for (unsigned i = 0; ...)` puts the i = 0 store at the loop head and i in [ebp-0x10] (the old note's "early i store").
  - Commutative order of squared sums: with float-array members (GV3 v[3]) VC6 emits z*z before x*x in every spelling; with Vec3 named
    members, `y*y + (z*z + x*x)` emits the original x, z, y. Inline in the compare (`... <= r * r`) it also gives the original
    `fld r; fmul r; fcompp; test ah,1` (no fxch, no fcomp st(1) + fstp). GV3 retired (`#if 0`).
  - Retyping one local (df GV3 -> Vec3) flipped the operand order of two unrelated product sites in the loop: the commutative
    tie-break depends on the function's locals, so check every product site after a declaration change.
  - `continue` at the den test gives the original's inline den-fail pop (`fstp st(0); jmp` near: the last 3 bytes of the size gap) but
    rotates the cnt / verts and q / w / ef slot groups (760 / 232); not kept. Lead: find what keeps those slot weights with a continue.
  - Header lead (prototyped, identical bytes, include/ not touched): TraceTri in include/unk_4bb3a0.h and `std::vector<TraceTri*>* triData`
    retires the `(TraceTri*)(*list)[i]` cast.
- **CityLight::Render 0x46f360 (src/unk_46eec0.cpp): 1204 differing unchanged (1759 / 1767 B), raw 156 -> 152, --norm 54 -> 50**: the
  one-use `ls` folded into inv's sqrt (old lines in `#if 0`) flips the flare corner loop's += operand tie to the original's. Size-gap
  reading: the 8 missing bytes are exactly two keep-and-pop sites (normalise y/z and R.x): the original multiplies memory-first
  (`fld mem; fmul st,st(1)` ... `fstp st(0)`), ours puts the x87 operand first and consumes it at its last use: the same commutative
  tie as the remaining ls / Dot / depth orders. ScaleVec(d, inv), `*=`, declaration moves: no change.
- Compiles: ~80 (TraceNodeSweep) + ~17 (CityLight) + 1 header probe + 1 full run.
- Merge review (iteration 263): both accepted. Stage::InitEnvironment 183 -> 63 and far more readable: every sprite colour through
  one inline four-float setter (the shape Sprite::InitDefaults and ParallelShadow::Create use), int fields as plain stores; 26
  SetI/SetF sites and the search-derived store orders retired. Finding: VC6's inline budget is spent by inlined SIZE (forceinline
  helpers count), not call count. TraceNodeSweep 917 -> 745, 1645 -> 1630 B (orig 1635): typed TraceTri records walked by one pointer
  (loop pointer on &centre[2] as the original); finding: retyping one local flips commutative operand order at unrelated sites —
  recheck every product after a declaration change. CityLight::Render raw 156 -> 152. LEADS: SetColor4 belongs on Sprite (header);
  TraceTri into include/unk_4bb3a0.h with `std::vector<TraceTri*>* triData` (removes the cast, identical bytes); retry FlareString as
  a real std::string in InitEnvironment now the inline budget is right; CarShadowTarget's camera runs through RaceMode::DrawShadows /
  DrawShadowsExcept and two callers passing (int) pointers (unk_491fb0.cpp:580, unk_464ab0.cpp:230).

## Iteration 264 (Sprite colour setter, TraceTri, FlareString) (2026-12-18)

- **Sprite::SetColor (include/sprite.h).** One static inline member `SetColor(float* c, r, g, b, a)` replaces the four file-local
  copies (unk_4a8560 SetColor (Sprite::InitDefaults), unk_4a8ae0 SetColor (LoadingScreen, also a copy), unk_46fdf0 SetColour
  (ParallelShadow::Create), unk_40c790 SetColor4 (Stage::InitEnvironment)); old definitions in dated `#if 0`. Plain inline is enough
  for InitDefaults / LoadingScreen (were __forceinline): every function of the four TUs identical (InitEnvironment 63). Colour
  layout: 0x40..0x83 are four float[4] colours + the float at 0x80 (ModelFile's material reader fills them from the BMF material's
  four RGB triples and power * 100): a D3DMATERIAL7-sized block, but which colour is diffuse / ambient / specular / emissive is not
  settled (InitDefaults sets 0x40 and 0x70 to white), so the unk names stay, with a header comment. Not done: the element-wise colour
  stores in unk_481390 / unk_491fb0 / unk_4856e0 / unk_4766d0 (bytes not measured; unk_4766d0 is another agent's).
  - Reactors (sprite.h reaches 133 TUs, all six reactors): the member alone (+6 symbols) flipped FUN_004a2440 (1973 B) and SnowFall
    0x474c50 (4 B); typedef probes at the file top: FUN_004a2440 exact at +20..+58, SnowFall at +32, +44, +58 (not +1..+20, +52), so
    -6 settles both. **Settled with real changes:** SetRect (include/unk_481390.h, a 5-parameter inline with no caller left) retired
    (`#if 0`, -6): FUN_004a2440 / SnowFall exact, but LoadConfig 0x411600 then off (6 B; probes exact at +1, +4, +6; the other five
    exact at +1 and +4: the two six-symbol items do not weigh the same in that TU). +1: `Sprite::InitDefaults()` (0x4a8710) declared
    for every user like Assign (it was under SPRITE_EH_LAYOUT), tagged fakematch (residue choice) in the header. All six exact.
- **TraceTri (include/unk_4bb3a0.h).** The record moved to the header and `TraceNode::triData` is `std::vector<TraceTri*>*`; TraceNodeSweep
  reads `TraceTri* rec = (*list)[i];` (cast gone). Identical: 1630 B / 745.
- **Stage::InitEnvironment 0x4137c0: real strings, still 63 (2914 B), call list the original's.** With the budget spent by the 12
  setters, the iteration-262 retry holds: the throw message is a real std::string (`std::string msg(...); throw std::logic_error(msg + pp)`;
  MissingText2 cast gone) and the whole flare block is real std::string (flarePath typed std::string in the StSceneState view,
  `path = "data/global/flares/" + flarePath`, `path = "..."`, `std::string layer(path)`, `+=`, `layer = path`, `pp = path.c_str()`,
  which was 1939 in iteration 254). Retired as unused: FlarePath (0x408fd0 stand-in), FlareString's const char* / copy ctors,
  FlareStringBase::Assign / Eos / Append (phantoms 508 -> 506).
  - Not kept: skid / env on std::string too (dir `const std::string&` in stage.h, `skid = dir + "..."`, `env += num`): 2911 B / 799;
    `env.append(...)` 2913 / 763 — only the first env append calls _Eos where the original expands it. Freeing budget (one setter fewer,
    Live() as casts, Sprite::SetColor __forceinline: forceinline expansions do not spend the budget) always expands the CarBodyEnv
    temporary's _Tidy (0x742) first (888 / 900 / 916), which the original calls. `=` vs `assign`, `+=` vs `append` per site: no
    effect (wrapper levels are free; the budget is inlined size). Lead: what keeps 0x742's _Tidy out of line in the original while
    the first append's _Eos expands; skid / env stay FlareStringInl + MissingText2 until then.
  - Scheduling: particles b colour before its int fields, 0x1c after the colour: 63 (scheduler normalises). Left as iteration 263:
    skid fstp / int interleave, particles b 0x6c hoist, glow 0xb / 1 register swap (edx / ecx).
- Same TU unchanged: Stage::Stage 4880, FillCells 1693, StageGrid::Build 12, LoadEffect 1245.
- Result: full run MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0, every NONMATCHING line identical to the pre-change run of
  the 41 NONMATCHING files; reloccheck 104 findings, 0 definite; relocset 6 of 59; ehcheck 2 definite (503 / 501, eh-findings.txt
  unchanged); phantoms 508 -> 506 definite, no new row (analysis/phantom-findings.txt regenerated whole). Changed: include/sprite.h,
  include/unk_481390.h, include/unk_4bb3a0.h, include/unk_4137c0.h, src/unk_40c790.cpp, src/unk_46fdf0.cpp, src/unk_4a8560.cpp,
  src/unk_4a8ae0.cpp, src/unk_4bb170.cpp, analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of
  the changed files is present. ~115 single-file compiles + 2 full runs.

## Iteration 264 (ColModel, WindowRain) (2026-12-18)

- **ColModel::ColModel 0x419f30 (src/unk_419f00.cpp): 645 -> 55 differing, 2381 -> 2386 bytes (the original size), raw insdiff 276 -> 44
  lines.** Still NONMATCHING; EH structure unchanged (ehcheck --nonmatching: same structure). Two levers, both plain code:
  - **A local Vec3 for a difference vector shares a call temporary's slot.** The filter blocks are `Vec3 d = *p2; d -= *p1; if
    (d.SquaredLength() > eps)`. With the real Vec3 (copy ctor, empty dtor) VC6 forwards d.x from p2 (`fld [p2]`), copies d.y / d.z
    with integer moves, keeps the three differences on the x87 stack, and places d in the 12-byte temporaries' group at ebp-0x48 (the
    first Sub result's slot): the original's -0x44 / -0x40 copies, and every other slot of the function moves to the original's
    (645 -> 471). The POD S414Vec3 copies d.x too and gives d its own slot (1791). The old int iy / iz bit copies were a stand-in for
    exactly this. Use: float bit copies through stack slots at the bottom of the frame are a Vec3 local's fields.
  - **Constant-propagation jump threading.** The edge search `while (1) { if (e->id == 0) break; if (match) break; e++; }` followed by
    `id = e->id; if (id == 0) insert` joins both exits at the found test; VC6 then hoists the `next` load into it (5 bytes short) and
    hoists hi out of the loop. The original threads the empty-slot exit straight into the insert: written as `int id = 0;` with
    `id = e->id` only on the match break and `if (id == 0)` after the loop (inline function EdgeId), VC6 knows id == 0 on the
    empty-slot path and threads it; `next` is reloaded on both paths and hi inside the loop, as in the original (471 -> 59). Every
    other spelling (loop forms, `(id = e->id) == 0`, if/else arms, return-based helpers, ternary) gives the joined form; the
    syntactic `e->id == 0` re-test threads too but then the join reloads e->id (570). Use: when the original jumps from a loop exit
    past a re-test into its then-block, give the variable its known value on that path (initialise it, assign only on the other).
  - Insert order `id = next; e->id = id; next++; e->lo = lo; e->hi = hi` fixes the third edge's store order (59 -> 55).
  - Identical bytes, kept for readability: `tris[i].v[k] = &wverts[x]` (ColTri::v typed, no int casts), Vec3* pa / pb / pc (no casts
    at X87Cross / SetTriple), `EdgeEnt* table = new EdgeEnt[total]`, centre copy from `tris[i].c`. Old EDGE macro in a dated `#if 0`.
  - Measured, not kept: `float* n = tr->n;` before X87Cross (the exact sibling 0x41a890's spelling) gives 55 -> 26 (the `add esi,0x18`
    hunk); a one-use temp in a NONMATCHING function. Left (26 without it): lea base/index order at wverts[a], pa / pb / pc and the
    PlaneD vertex (original [a*16 + verts]), the centre copy (original: centers in eax, two loads ahead of the stores). Not a
    symbol-count tie (1-8 file-scope / 1-5 block-scope typedefs: no change); `&wverts[a]` / `a * 0x10 + wverts` spellings identical.
  - Header lead (not done, include/ is another agent's): `float* verts` of ColSrcMesh (include/unk_419f30.h) as `Vec3* verts` would
    retire the `(Vec3*)(vb + i * 3)` casts in the filter loop.
- **WindowRain::WindowRain 0x4766d0 (src/unk_4766d0.cpp): unchanged (934 / 924, 338).** The CarRain helper lever on the vertex loop:
  forceinline SetFlat(normal, u2, v2) (pointer parameters) with u1/v1 at the loop top gives the original's x87 sequence but 919 B / 363;
  colour in the helper 919 / 360; with u1/v1 after vertex 0 911 / 333 (under size, ebp keeps the zero too long). Pointer-parameter
  helper stores are not ranked ahead of the other cursor stores. Attempt line at the function.
- Compiles: ~115 single-file + 1 full run.
- Merge review (iteration 264): both accepted. ColModel::ColModel 645 -> 55 at the original size 2386: the filter blocks' real
  `Vec3 d = *p2; d -= *p1` (shares the Sub temporary's slot; every frame slot then lands as the original's) and an inline EdgeId with
  `int id = 0` set only on a match (VC6 threads the empty-slot exit straight into the insert: hi/next reloads, the 5-byte gap); typed
  stores replace int casts. Sprite::SetColor is one static inline member (four file-local copies retired; reactors settled by
  retiring the unused SetRect inline and declaring Sprite::InitDefaults for all users, tagged). TraceTri in include/unk_4bb3a0.h (cast
  gone). InitEnvironment's flare block and throw message are real std::string (63 unchanged); FlarePath and five FlareString members
  retired (phantoms 508 -> 506). Lead: ColSrcMesh::verts as Vec3* (include/unk_419f30.h) removes the (Vec3*)(vb + i*3) casts.

## Iteration 265 (ColModel verts, CarShadowTarget) (2026-12-18)

- **ColModel::ColModel 0x419f30 (src/unk_419f00.cpp): 55 -> 18 differing (2386 / 2386 B), raw insdiff 44 -> 22 -/+ lines.** Still
  NONMATCHING; the sibling 0x41a890 stays exact. Plain code, in order:
  - `ColSrcMesh::verts` is `Vec3*` (include/unk_419f30.h; only user this TU): the filter loop reads `&vb[ib]` (the `(Vec3*)(vb + i * 3)`
    casts are gone) and the weld loop copies `VP(lv) = VM->verts[i]; ... VP(&W[id - 1]) = VP(lv);` (the sibling's own wverts copy
    spelling; the `int* si / li` bit copies are gone). Identical bytes, BUT only without a `Vec3* s` local in between: with it the
    PlaneD x-term operand order flips (55 -> 59).
  - **Evidence for the named normal pointer:** the exact sibling 0x41a890 needs its `float* n = &tris[i].n.x;` before X87Cross
    (measured: 33 differing without it). Written the same way here, `float* n = tr->n;` gives the original's `add esi,0x18;
    mov [ebp-0x30],esi` before the first operator- call (X87Cross's output home stored early): 55 -> 22.
  - `ColVert* wv = wverts;` / `ColVert* vv = verts;` in the loop body (the sibling's `ColVert* wv = wverts;`): the four leas take
    the original's `[a*16 + base]` order (22 -> 18; wv alone 25, vv alone 23). Lever: when the original's lea has the scaled
    index first and ours the member base first, read the member array through a local pointer.
  - Not kept: a shared inline `TriNormal(n, p0, p1, p2)` for both constructors (fixes the cross hunk in both, but flips the PlaneD
    x-term in both: sibling 0 -> 6); PlaneD through vv (848: vv lives across calls); centre copy through a local / struct copy
    (41-810). Left (18): PlaneD vertex lea order and the centre copy (the original's is a 12-byte block copy two loads ahead).
  - **Tie finding:** file-scope typedefs, unused locals and renames move nothing, but ANY dead statement added to 0x419f30
    (probe only) flips the sibling's PlaneD x-term (0 -> 6 for 1..64 statements): these commutative ties depend on the code
    compiled before them in the TU, not on a symbol count. So every change to a function must be re-measured on its successors
    in the same TU.
- **CarShadowTarget retired: it is the ShadowUpdater** (include/unk_469630.h, old struct in `#if 0`; `#include "unk_4b9d30.h"`).
  CarRenderView's member at 0x20f0 is `ShadowUpdater shadowUpdater` (16 bytes: the std::vector<ShadowMesh*>), pad `unk20f1` ->
  `unk2100`. The camera is typed end to end as `Camera*`: RaceMode::DrawShadows / DrawShadowsExcept (slot 20 / 23, include/
  unk_481390.h; src/unk_4856e0.cpp, parameter `view`), Car::UpdateLighting / UpdateShadowTarget (both Car declarations, include/
  unk_481390.h and include/unk_45e480.h; src/unk_469630.cpp), callers pass `v` (ViewManager*, src/unk_491fb0.cpp) and `&s_view`
  (Camera, src/unk_464ab0.cpp) without the `(int)` casts; UpdateShadowTarget calls ShadowUpdater::Update(body, view, ...) (Camera
  and CarBody are SceneNodes). The context argument stays `int a` (not in scope). Old lines in dated `#if 0` blocks.
  - Bytes: every function of the four sources identical (unk_4856e0 PointsScreen 772, unk_491fb0 FUN_00493650 3496 unchanged).
  - Reactors: no residue move — `class Camera*` in the Car prototypes only declares Camera earlier (it is declared later in
    unk_481390.h anyway) and the parameter counts are unchanged; all six reactor TUs exact at the first measurement
    (winmain FUN_004a2270 1, SnowFall::InitParticles 15 unchanged). No settling declaration needed.
  - Phantoms 506 -> 505 definite (CarShadowTarget::Update row gone, no new row).
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0; every NONMATCHING function identical to the
  triage table except ColModel 55 -> 18 (triage.py rerun compared and the table restored); reloccheck 104 findings, 0 definite;
  relocset 6 of 59; ehcheck 2 definite (503 / 501, eh-findings.txt unchanged); phantoms 505 definite (analysis/phantom-findings.txt
  regenerated whole: the CarShadowTarget row and line shifts). Changed: include/unk_419f30.h, include/unk_469630.h,
  include/unk_481390.h, include/unk_45e480.h, src/unk_419f00.cpp, src/unk_469630.cpp, src/unk_4856e0.cpp, src/unk_491fb0.cpp,
  src/unk_464ab0.cpp, analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed
  files is present. ~105 single-file compiles + 1 full run.

## Iteration 265 (Car contacts) (2026-12-18)

- **Car::UpdateWheelContact 0x45c700 (src/unk_45ad10.cpp): 1138 / 235 -> 1144 / 182 (the original's size), raw insdiff -/+ lines
  96 -> 45.** Still NONMATCHING. Three natural changes, same values, no steering:
  - Bump-stop test through `int compBits = *(int*)&r[-1]; int limitBits = *(int*)&r[1]; if (compBits < limitBits)`, the statement form of
    the exact sibling ApplySuspensionForces (0x45c400) for the same spring fields: the original's eax compare and the ScenePoint
    operator* argument order after it (235 -> 220).
  - **Slot tie lever (new): a 4:4 slot tie follows the order of the variables' last references.** Arm B `vel = vNew; t2 = pNew;` (was
    t2 first): pNew, used last, takes t's slot (-0x24) and vNew -0x20 as the original (220 -> 212). Renames (5 pairs), declaration order
    and `pNew = prev; pNew += ...` do not move it. Same effect, worse code: clamping pNew in place with `t2 = pNew` after the inner if.
    Second witness: ProcessContacts' a/b tie (7:7) flips with the order of the two final stores (`steerDamage = b` first puts the v
    spill in a's group as the original, but moves the wheel IV base: 3727 B, not kept).
  - Stage table 0x38c typed as the settings' `float forceRange[20][2]` (W6_Stage `float range[30][2]`, W6_Pair retired in `#if 0`),
    copied element by element into Wheel::params, hit branch first (`if (ContactList(...)) {...} else contact = 0;`): the extra id
    reads give the wheelSurface IV the count that puts it above radius (radius -0x1c, IV -0x18: the first hunk of the brief is gone),
    1144 B. With the failure branch first the hit block is laid out after the `ret` (1139 / 323).
  - Tried without gain (listed at the function): names (not name-keyed), normal copy before the tyre store, `r +=` first, a
    W6_SetSurface helper, typed spring[i] / wheel[i] indexing (VC6 bases the IVs at spring+0x18 / wheel+0x128, original +0x28 /
    +0x12c; `Vec3 local(wheel[i].vec124)` and if/else damping do not move them), reference/pointer forms and W6_Pair::operator= for the
    range copy. Probe: `int type` before the normal copy spills type to a frame slot (the original holds it in ecx and reloads the IV).
    The split `local.y = wp[-1]; local.y += radius;` gives the original's operand order at the same 182 bytes (not taken, as in 2026-12-14).
  - Left (182): prologue lea ebx/esi and matrix-pointer schedule, dir.x fstp after the EH state-3 store, and the hit block (the
    original tests the failure first with `mov [contact],eax`, holds the tyre type in ecx across the normal copy, reloads the IV, and
    copies the range with one id read: `lea eax,[pair]; mov eax,[eax+4]`).
- **Car::ProcessContacts 0x459910 (src/unk_459890.cpp): 3722 / 344 unchanged; phantom retired.** `v->ApplyWheel(n)` called through the
  ContactView view (a phantom ContactView::ApplyWheel declaration) is now `ApplyWheel(n)` on this (Car::ApplyWheel 0x45a7a0), same bytes;
  the declaration is in a dated `#if 0`. Probes (not kept): `#define v ((ContactView*)this)` (350: `this` used directly does not give
  the v spill more counted references), Clamp01(float&) on a and b / on all six clamp sites / float& return with a SetDamage(const
  float&, const float&) (3720-3725 B; b's def becomes fld/fstp, the final stores stay int copies), SetDamage(a, b) by value (3727),
  swapped final stores (see the tie lever above: v joins a's group, but the wheel IV rebases).
- Car::PlaceAt 0x45cc30: not worked this round (143 unchanged; its first hunk is one fstp scheduled a slot early, as recorded).
- Merge review (iteration 265): both accepted. ColModel::ColModel 55 -> 18 (ColSrcMesh::verts typed Vec3*, casts gone; the loop-body
  array pointers wv / vv (3 uses each) and the named normal pointer `float* n = tr->n` copy the exact sibling 0x41a890's own spelling,
  which is load-bearing there (33 without it) — accepted on that evidence, though n is single-use). CarShadowTarget retired: the
  member at 0x20f0 is the ShadowUpdater and the camera is a Camera* from RaceMode::DrawShadows / DrawShadowsExcept through
  Car::UpdateLighting / UpdateShadowTarget (two (int) casts gone; the context argument is still int — lead). Car::UpdateWheelContact
  235 -> 182 at the original size 1144 (bump-stop bit compare in the exact sibling ApplySuspensionForces' own two-int form; the
  0x38c stage table typed float[30][2] as the settings' forceRange; finding: a 4:4 slot tie follows the order of the variables'
  LAST references). ProcessContacts: ContactView::ApplyWheel phantom retired (calls are Car::ApplyWheel). Phantoms 506 -> 504.
  Finding (w1): any dead statement in 0x419f30 flips the sibling's multiply order — re-measure the functions after every edit.

## Iteration 266 (shadow context, ColModel, MeshSet::Load) (2026-12-18)

- **The shadow-drawing context is the DrawContext, typed end to end.** What the callee reads: Car::SunFactor 0x45dac0 walks the
  context's array at +0x124 (data) / +0x12c (count) and tests each entry's type 1, flag 4 and boundsA flag bit 0 before using its
  mesh list (+0x124) and triangle cache (+0x128): the DrawContext's scene roots (DrawContext::roots of include/unk_4b7a40.h), which
  ParallelShadow::ProjectMeshes' caller (src/unk_46fdf0.cpp) already reads as ModelObjects with the same three tests. Both callers
  pass a DrawContext: the race's `m_unk0c` (src/unk_491fb0.cpp) and the mirror's static `s_context` (src/unk_464ab0.cpp).
  - RaceMode::DrawShadows / DrawShadowsExcept (slots 20 / 23) take `DrawContext* context` (include/unk_481390.h, src/unk_4856e0.cpp);
    Car::UpdateLighting / UpdateShadowTarget take `(Camera* view, DrawContext* context)` (both Car declarations, include/unk_481390.h
    and include/unk_45e480.h; src/unk_469630.cpp; UpdateShadowTarget does not read it, ShadowUpdater::Update has no context
    parameter); Car::SunFactor takes `DrawContext* context` (was `void* models`). The `(int)ctx` / `(int)&s_context` casts are gone.
  - UpdateLighting calls Car::SunFactor on this; the phantom CarRenderView::SunFactor (include/unk_469630.h) is retired (phantoms
    504 -> 503, no new row).
  - The unk_481390.h DrawContext's array is `NodeArray roots` of SceneNode* (was `ViewArray views` of ViewManager*; MirrorContext in
    include/unk_464ab0.h likewise); `ctx->roots.Add(v)` (the camera is added after Stage::CollectVisible's models) and
    ProjectMeshes' caller's `(ModelObject*)context->roots.m_data[v]` (a downcast now, was a ViewManager* cast). Same bytes.
  - **SunFactor's body stays on its views (fakematch, tagged).** The body on the real classes (roots as ModelObject: type,
    SceneNode::flags, boundsA.c / d / flags, meshes.At(0) -> MeshNode::chunks -> MeshChunk, triangleCache->records -> TriangleRecord,
    SceneVertex::green as the shade) has identical instructions but flips the reload order of the triangle index and the record
    cursor at the hit block's exit (4 bytes). Bisect (5 groups: model, records, cache, mesh, loop): each group alone on the real
    types is exact except the model group, but records + cache + mesh + loop together also flip it; the model condition alone
    through ModelObject flips it (all three tests needed through the view). Not a symbol-count tie (1-63 typedefs, 1-4 free
    prototypes before the function, unused locals: no change); hit / hitTri store orders, the hit copy field order, hit
    declaration orders, a SceneNode-typed test before the downcast, a SceneBounds reference: no settling form found. So SunFactor
    reads `(SunModels*)context`, tagged with the measurement; the header records the real types of every Sun* view.
  - Bytes: every function of unk_4856e0, unk_469630, unk_491fb0, unk_464ab0, unk_46fdf0, unk_459230 and the six reactor TUs
    identical at every step (winmain FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles exact): the prototypes
    keep their parameter counts and NodeArray replaces ViewArray one for one, so no settling declaration was needed.
- **ColModel::ColModel 0x419f30: 18 unchanged.** `centers[i] = *(ColLocal*)tr->center;` (a struct copy from the record's own centre)
  2401 B / 811. Attempt line at the function.
- **MeshSet::Load 0x401cf0: 6 unchanged.** A `const std::vector<ModelObject*>& parts = file->parts;` reference: 1203 B / 946 (it
  takes a register for the whole function). Attempt line at the function.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0, every NONMATCHING function identical to the
  triage table; reloccheck 104 findings, 0 definite; relocset 6 of 59; ehcheck 2 definite (503 / 501; eh-findings.txt unchanged);
  phantoms 503 definite, no new row (analysis/phantom-findings.txt regenerated whole: the CarRenderView::SunFactor row and line
  shifts). Changed: include/unk_481390.h, include/unk_45e480.h, include/unk_469630.h, include/unk_464ab0.h, include/unk_45dac0.h,
  src/unk_4856e0.cpp, src/unk_469630.cpp, src/unk_491fb0.cpp, src/unk_464ab0.cpp, src/unk_46fdf0.cpp, src/unk_45dac0.cpp,
  src/unk_419f00.cpp, src/unk_401c10.cpp, analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions
  of the changed files is present. ~95 single-file compiles + 1 full run.
- Leads: Car::DrawCar's `(a, b)` and RaceMode::DrawCars / DrawLights / DrawSetup are the same (context, view) pair still passed as
  `(int)` (src/unk_491fb0.cpp, src/unk_464ab0.cpp); CarRenderView::Draw459270 (phantom of Car::Draw459270, declared (ViewManager*,
  DrawContext*) while DrawCar passes its (a, b)) goes with DrawCar's typing: check that parameter order first. SunFactor's real-class body (scratch, identical instructions) needs a settling form for
  the i / record-cursor reload tie.

## Iteration 266 (Car contacts 2) (2026-12-18)

- **Car::UpdateWheelContact 0x45c700 (src/unk_45ad10.cpp): 1144 / 182 -> 1144 / 84 differing (the original's size), raw insdiff -/+ lines
  45 -> 30.** Still NONMATCHING. Two natural changes, same values, no steering:
  - **Sibling-shape lever: the same source block compiled in an exact function fixes the hit block.** Car::SetState 0x4658a0
    (src/unk_4654f0.cpp, exact) and Car::PlaceAt carry the same contact-surface block: failure branch first, `int tyre = ...surfaceType[id];`
    BEFORE the normal copy, the tyre pointer stored after it, the range copied through a two-use pointer (SetState `int* np`, PlaceAt `pr`).
    Written that way here (`int tyre` one-use, as spelled in SetState), every hit-block detail of the 265 brief appears: `mov [contact],eax`
    on the failure path, the type held in ecx across the normal copy, the surface IV reloaded after the tyre store, the one-id-read range
    copy (`lea eax,[..+0x38c]; mov eax,[eax+4]`) - 182 -> 103. In SetState and PlaceAt the same `tyre` local is spilled to a slot; here
    it stays in ecx, so a spilled local in one function says nothing about the register form in another. The fail-first layout depends on
    the range form: element copies put the hit block after `ret` (323), the range pointer keeps it in line (216 without the tyre local).
  - **Loop-increment lever: walk pointers advanced in the for statement** (`for (int i = 0; i < 4; i++, wp += .., r += ..)`, was two
    statements at the end of the body) change the latch's IV registers: the surface IV is reloaded into ecx as in the original
    (103 -> 84; the five other clause orders 81-103 bytes / 30-36 lines, one increment in the clause and one at the end 81-90 / 34-36).
  - Probe (cause of the prologue hunk): per-iteration `float* r = &spring[i].vel` (and/or wp) makes the leas compiler IVs, scheduled after
    the slot IVs exactly as the original's `lea ebx; lea esi`, but VC6 rebases them (spring+0x18 / wheel+0x128 instead of +0x28 / +0x12c:
    1141-1147 / 561-604). So the original's r / wp are compiler IVs with another base choice; the source form that yields those bases
    is not found (typed indexing, if/else damping, `Vec3 local(..)` were tried in 265).
  - No gain: `radius + wp[-1]` (identical), the asm operand homes in a block / 6 declaration orders, r / wp before radius or between radius
    and loadForce (107), for-init pointers (identical), `dir.x *= -t` (142), `float k = -t` first (1142 / 789), `Vec3 dir; dir = ..` (EH
    store moves to the original's place, pushes shift: 91-110), grip without W6_PassFloat (107). The split `local.y = wp[-1]; local.y +=
    radius;` is 84 bytes / 28 lines (not taken, as in 2026-12-14).
  - Left (84): prologue lea ebx/esi and the matrix pointer load scheduled early, the local.y operand order, the dir.x fstp before the EH
    state-3 store, `add ecx,0x5a` one slot early, latch (original stores the surface IV before loading the normal IV, both in ecx).
- **Car::ProcessContacts 0x459910: 3722 / 344 unchanged.** HitWheel::SetDamage(const float&, const float&) alone: 3725 / 1775 (the wheel IV
  rebases to [edi+0x284]); inspecting the recorded Clamp01(float&) variant shows the clamp block reloading the spring IV into ebx where the
  original reloads the wheelDamage IV into ecx, with the final stores still int copies - the fld/fstp stores follow that IV choice.
- **Car::PlaceAt 0x45cc30: 3623 / 143 unchanged.** UpdateWheelContact's explicit local.x / local.z / t / local.y order transplanted to qp
  (default-constructed qp): 3629 / 1111 (EH states move); its hit block already has the sibling shape and matches.
- Merge review (iteration 266): both accepted. The shadow context is the DrawContext end to end (RaceMode::DrawShadows /
  DrawShadowsExcept, Car::UpdateLighting / UpdateShadowTarget / SunFactor; both caller casts gone; the context's 0x124 array is
  NodeArray roots of SceneNode*; CarRenderView::SunFactor phantom retired, phantoms 503). SunFactor (exact) keeps its Sun* views,
  tagged with the 4-byte reload-swap evidence. Car::UpdateWheelContact 182 -> 84: the hit block follows the exact sibling
  Car::SetState 0x4658a0 (failure arm first, `int tyre` local — both present in SetState, so not steering) and the walk increments
  sit in the for statement. LEADS: DrawCar / DrawCars / DrawLights / DrawSetup still pass (context, view) as int (check
  Car::Draw459270's parameter order first); a real-class SunFactor body needs the hit-exit reload order settled.

## Iteration 267 (draw context, collision sweeps) (2026-12-18)

- **The (context, view) pair is typed end to end in the draw passes.** Parameter order checked first: RaceMode::DrawCars passes
  `DrawCar(b, a, ...)`, so Car::DrawCar's own `(a, b)` are (view, context), and Car::Draw459270 is declared (view, context) correctly
  (analysis/range-4563e0.md: the first stack argument is read as a camera, the second gets DrawContext 0x4b8340); no names swapped.
  Further evidence: DrawCar hands `b` to ParallelShadow::Prepare's context parameter, and Car::BuildVisibleParts adds the body to
  `a`'s array at +0x124 (DrawContext::roots).
  - RaceMode::DrawSetup / DrawSetupExcept / DrawCars / DrawLights / DrawLightsExcept (slots 18, 22, 19, 21, 24) take
    `(DrawContext* context, Camera* view[, int dt])` (include/unk_481390.h, src/unk_4856e0.cpp); the `(int)ctx` / `(int)v` /
    `(int)&s_context` / `(int)&s_view` casts in src/unk_491fb0.cpp and src/unk_464ab0.cpp are gone.
  - Car::DrawCar(Camera* view, DrawContext* context, int dt, Car* viewer), Car::RenderShadow(Camera* view, DrawContext* context),
    Car::BuildVisibleParts(DrawContext* context), Car::Draw459270(Camera* view, DrawContext* context) (was ViewManager*) in
    include/unk_45e480.h (and the disabled copy in unk_481390.h). CarShadow::Render / Prepare (include/unk_469630.h) take the Camera
    and the DrawContext.
  - DrawCar's light matrix `((RenderView*)b)->camera->lead->world` is `context->specials.m_data[0]->world.m`: the unk_481390.h
    DrawContext gains the three other node arrays of include/unk_4b7a40.h (solids 0x138, normals 0x14c, specials 0x160; the
    `unk138` pad retired), and 0x160 is the type-2 node list DrawContext::DrawViews hands to the device per index (slot 0x9c). The
    RenderView / RenderCamera / RenderLead views are retired.
  - BuildVisibleParts' hand-written push_back on the CarPtrArray view is `context->roots.Add(v->body)` (NodeArray::Add), same bytes;
    CarPtrArray retired (include/unk_468c40.h).
  - Phantoms retired: CarRenderView::Draw459270 (DrawCar calls Draw459270 on this) and EnvContext::FUN_004b8340 (Draw459270 calls
    `context->StampVisible()`, declared on the unk_481390.h DrawContext). Text-only phantom count 472 -> 470.
  - Reactors: after the typing (CarPtrArray retired: -7 in the LoadConfig TU through unk_411170.h -> unk_468c40.h; +2 DrawContext
    members everywhere) LoadConfig 0x411600 flipped (6 bytes; with CarPtrArray kept, 3). Typedef probes at the top of
    src/unk_411170.cpp: exact at +1 only (k = 1..7). **Settled with a real declaration:** DrawContext::StampVisible() (0x4b8340), the
    member Draw459270 needs (it retires the EnvContext phantom). All six reactors exact at the next measurement and identical to the
    pre-change run (FUN_004a2270 1, SnowFall::InitParticles 15 unchanged). Tagged `fakematch:` (residue choice) at the declaration:
    the member is real and replaces a phantom call, but its placement for every user is what lands the residue.
  - Bytes: every function of unk_4856e0, unk_469630, unk_459230, unk_468c40, unk_491fb0, unk_464ab0, unk_4b7a40, unk_46fdf0
    identical at every step.
- **SweepSphereEdge 0x4b4090 (src/unk_4b3470.cpp): EXACT (77 -> 0, 1029 B).** Lever (new): **one variable for the same role in two
  computations.** The original keeps the cylinder quadratic's linear coefficient and the end sphere's (`2 * wd`) in the same frame slot
  (0x64), so it used one variable (`b2`) for both; with a separate argument expression for the end sphere, VC6 ranked ee / t / b2 into
  other dead-parameter slots and scheduled the prologue differently (the 140-plus-iteration "slots and prologue" residue). With one
  b2, the slots (ee 0x54, t 0x60, b2 0x64) and the prologue are the original's. EH data identical (ehcheck), relocations clean.
  History moved to analysis/history/unk_4b3050.md (the file of its exact siblings).
- **FUN_004b3470 is BarycentricWeights (16 -> 11, 902 B).** Name: Car::SunFactor's declaration already used it and SkySampleBit /
  SkySampleBilinear (src/unk_4bb170.cpp) interpolate a triangle's texture coordinates with its weights (renamed there and in
  include/unk_4b3050.h). Lever (new): **a named local and a CSE temp of the same value rank differently in commutative operand
  order.** Writing `1.0f - r` at its four uses instead of the named q (VC6 keeps it as one common subexpression) makes it the left
  operand of `q * ratio`, the original's `fld q; fmul st,st(1)`: the out->x hunk is gone, nothing else moves. Not kept: ratio as one
  expression (910 / 159), unnamed inv (not CSE'd, 922 / 675), u.y / u.z after ap (75), `inv` assigned inside u.x (61), ScaleTo helper
  (11), f built without ap (868 / 623). Left: u.x (inv first in the original) and the u-first dot terms.
- **Car::CollectNearbyGeometry 0x4581f0: 83 unchanged.** The matrix pointer is `body->mat[0]` (was `(const float*)body + 8`), same
  bytes. Three-float axis constructors 940 / 753; `+=` arms in Extend 929 / 383; x arms without the named `a` 83, `t = mn.x; t = t + a` 925 / 417. Attempt line at the function.
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0 (was 2026 / 59). triage.py into a scratch table: every
  NONMATCHING function identical to the main repo's table except BarycentricWeights 16 -> 11, SweepSphereEdge gone, and ColModel 18 /
  UpdateWheelContact 1144 / 84 (the iteration 265 / 266 values the table had not been refreshed with); analysis/nonmatching-triage.md
  not rewritten. reloccheck 104 findings, 0 definite; relocset 6 of 58; ehcheck 2 definite (504 MATCH functions with EH / 502
  identical; eh-findings.txt regenerated whole, only its summary line changes); phantoms 503 -> 501 definite, no new row (rows
  EnvContext::FUN_004b8340 and CarRenderView::Draw459270 gone; analysis/phantom-findings.txt regenerated whole). Changed:
  include/unk_481390.h, include/unk_45e480.h, include/unk_469630.h, include/unk_468c40.h, include/unk_459230.h, include/unk_4b3050.h,
  src/unk_4856e0.cpp, src/unk_469630.cpp, src/unk_459230.cpp, src/unk_468c40.cpp, src/unk_491fb0.cpp, src/unk_464ab0.cpp,
  src/unk_4b3470.cpp, src/unk_4bb170.cpp, src/unk_4581f0.cpp, analysis/history/unk_4b3050.md, analysis/eh-findings.txt,
  analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed files is present (the
  SweepSphereEdge history in analysis/history/unk_4b3050.md; its NONMATCHING marker is now FUNCTION). ~70 single-file compiles + 1 full run.
- Leads: the same-role shared variable (SweepSphereEdge) and the CSE-vs-named operand rank (BarycentricWeights) are general levers:
  look for two quantities of one role in one slot of the original, and for a commutative operand order flipped against a named local.
  BarycentricWeights' remaining u.x / dot hunks may follow the second one (inv and u are named; the original ranks them left).

## Iteration 267 (image functions, AIDriver) (2026-12-18)

- **DecodeArgb32 0x4ab910 (was FUN_004ab910, src/unk_4aaca0.cpp): 51 -> 37 differing (1556 / 1556), raw insdiff 212 -> ~45 lines.** Each format case
  declares its own `unsigned char* row = img->pixels;` in a case block instead of one function-scope `row`. The original's row slot differs per
  case ([0x18], shared with w's spill, in case 0; [0x20] / [0x24] in others) and img / w spill at [0x14] / [0x18]: separate variables per case. A
  function-scope `row` got one slot for all cases and pushed img / w up by 4. **Lever: when a switch's cases reuse one hoisted local, and the
  original gives that local a different slot in each case, declare it per case.** It does not carry to ConvertImageFormat's `int n` (identical
  bytes). Left: case 6's OR pack schedules (a | g) | r where the original has (r | a) | g. The baseline had that order right, so the case blocks before
  it flip a scheduler tie: it is not a typedef-count tie (1-8 typedefs, no change). Also left: two row-end reload orders (cases 1 / 5).
- **LoadTga 0x4abf30 (was FUN_004abf30): bytes unchanged (2034 / 474), typing only.** It calls the real File::Error / File::Skip (RT_FILE_CHUNK_HELPERS
  at the top of the TU, as unk_4af230.cpp; every function of the file is unchanged) and the real `char FileReadByte(void*)` 0x4a5ec0, with `char packet`.
  Before, it called them through the ImageFileOps view. `int packet = FileReadByte()` sign-extends first: 1910 / 853.
- **ResizeBilinear 0x4ac920 (was FUN_004ac920): unchanged (1085 / 886).** Slot-tie probes on sy (the weights declaration order, sy placement) gave
  nothing.
- **AIDriver::FUN_0049f1f0: unchanged (522 / 163).** The speed1 y / z temps sit in the temporary slot group, so I tried them as an inline helper's
  locals. VC6 copy-propagates them and they are CSE'd with q1 (471 B). Helpers that write their parameters keep them apart but lose the shape (504-540 B).
  Not renamed: the declaration is in include/unk_481390.h.
- Names (evidence in the function comments): 0x4ab910 decodes any of the 8 formats to a new 32-bit ARGB buffer. 0x4abf30 is the Targa loader behind
  VidImage(const char*) 0x4aacd0. 0x4ac920 is a bilinear rescale plus format restore. 0x49f1f0 decides whether we are clearly faster than another
  car and sets the overtake push unk9c.
- **LEADS for the header owner** (no header was edited):
  - include/unk_4ab910.h: rename the FUN_004ab910 / FUN_004abf30 / FUN_004ac920 declarations to DecodeArgb32 / LoadTga / ResizeBilinear.
  - The same file's class ImageFileOps (Error / Skip / ReadByte) is now unused everywhere. Deleting it retires 3 definite phantom rows.
  - include/unk_4aaca0.h:22: `void VidImage::Sub4abf30(int)` should be `int VidImage::LoadTga(const char*)`. That is the phantom row, and its only
    caller is VidImage::Init1.
  - include/unk_4acd60.h:9: BitmapOps::Resize is the phantom for ResizeBilinear. Its parameters must be unsigned (div / jb).
  - include/unk_481390.h:80 plus src/unk_49fee0.cpp:484 / 490: AIDriver::FUN_0049f1f0 -> CanOvertake.
- Result (one full run): MATCH 2026 / NONMATCHING 59 / DIFF 0 / COMPILE FAILED 0. reloccheck: 104 findings, 0 definite. relocset: 6 of 59.
  ehcheck: 2 definite. phantoms: 503 definite (phantom-findings.txt was rewritten in full; only the two "real" names changed).
  Changed: src/unk_4aaca0.cpp, src/unk_49b8e0.cpp (dated lines only), this section. Every `//` line of the main repo's versions of both files is
  present. About 90 single-file compiles, most of them through try_variants.
- Merge review (iteration 267): both accepted. SweepSphereEdge 0x4b4090 EXACT (2027): one `b2` is the linear coefficient of
  whichever quadratic is being solved (cylinder, then end sphere) — the same meaning, so not reuse; pointer line added for the two
  replaced lines. The draw (context, view) pairs are DrawContext* / Camera* through RaceMode slots 18/19/21/22/24, Car::DrawCar /
  RenderShadow / BuildVisibleParts / Draw459270 and CarShadow (RenderView / RenderCamera / RenderLead / CarPtrArray views retired;
  LoadConfig re-settled with the real DrawContext::StampVisible declaration, tagged). BarycentricWeights (was FUN_004b3470) 16 -> 11.
  DecodeArgb32 (was FUN_004ab910) 51 -> 37 with a `row` per switch case (new lever: a block-scoped local gets its own slot per case);
  LoadTga / ResizeBilinear named; LoadTga on the real File helpers. Phantoms 503 -> 501. LEADS (header): include/unk_4ab910.h
  FUN_ names -> DecodeArgb32 / LoadTga / ResizeBilinear and retire ImageFileOps (3 phantom rows); VidImage::Sub4abf30(int) ->
  int LoadTga(const char*) (include/unk_4aaca0.h:22); BitmapOps::Resize (include/unk_4acd60.h:9, unsigned params);
  AIDriver::FUN_0049f1f0 -> CanOvertake (include/unk_481390.h:80, src/unk_49fee0.cpp:484/490).

## Iteration 268 (image/AI renames, BarycentricWeights, DecodeArgb32) (2026-12-18)

- **Header leads of iteration 267 done; phantoms 501 -> 495 definite, no new row.** Retired rows: VidImage::Sub4abf30, ImageFileOps::Error /
  Skip / ReadByte, ImageOps::Convert, BitmapOps::Resize.
  - include/unk_4ab910.h: ImageFileOps retired (no user since LoadTga calls the real File helpers); FUN_004ab910 -> `DecodeArgb32`;
    FUN_004abf30 and FUN_004ac920 retired (now members, below); ImageOps retired (its only users were ResizeBilinear's two Convert calls).
    Old text in dated `#if 0` blocks. This header is included only by src/unk_4aaca0.cpp.
  - **LoadTga is a member.** VidImage::Init1 (0x4aacd0, the VidImage(const char*) constructor) calls 0x4abf30 with the image in ecx, the name
    pushed and edx untouched: thiscall (a fastcall callee would take its second argument in edx). include/unk_4aaca0.h: `int LoadTga(const char*
    name)` replaces Sub4abf30(int), Init1 takes `const char* fileName`; the definition is `int VidImage::LoadTga(const char*)` (the Save 0x4ac730
    precedent: img->stride/bpp/bytesPerPixel/pixels are pitch/bits/bpp/data). Same symbol weight; bytes unchanged (2034 / 474); every reactor
    identical.
  - **Resize is BitmapOps::Resize(unsigned, unsigned, unsigned)**, defined in src/unk_4aaca0.cpp next to its exact siblings Downsample / Blit
    (LoadingScreen::Load's call is thiscall too: three pushes, edx untouched). Inside: inherited members, `fun_004ab910(this)` as Copy /
    Downsample (the original's `mov ecx,esi` without edx), Convert() as Save. Bytes 1085 / 886 -> 1088 / 884 (raw insdiff 190 -> 199: `this` is
    reloaded at the loop heads where the fastcall form, with its extra edx parameter symbol, reloaded img like the original; int parameters,
    uncast members, int oldFormat, src initialised from data: 884-885, no better).
  - **Declaring it on VidImage was measured and not kept.** The prototype weighs +4 in every TU (BitmapOps' -4 only in the 12 that include
    unk_4acd60.h): FUN_004a2440, LoadConfig and SnowFall::SnowFall flip (CheckTriangles 0x4a7920 stays exact at -4). Settling tried with real
    retirements of genuinely unused declarations (GameSound in unk_481390.h: every user is in `#if 0`; DisplayMode::GetRefresh /
    GetRefreshCount in rallytrophy.h: no caller): -GameSound fixes 4a2440 and SnowFall (LoadConfig 3), -GameSound -GetRefresh fixes LoadConfig
    but not SnowFall, -GameSound -GetRefresh -GetRefreshCount leaves only LoadConfig (9 bytes), -GetRefreshCount alone changes nothing.
    Typedef probes at -GameSound -GetRefresh: LoadConfig exact at k = 0, 2 (not 1, 3, 4, 5, 11), SnowFall exact at k = 3, 4, 5 (not 0, 1, 2, 11):
    no common offset nearby, and the iteration-199 residue table no longer predicts these (k = 11 failed). Everything reverted; no residue
    declarations added, nothing tagged. Lead: VidImage::Resize needs a -4 (mod 64) real change that also keeps SnowFall's window.
  - AIDriver::FUN_0049f1f0 -> CanOvertake (include/unk_481390.h, src/unk_49b8e0.cpp, the two calls in src/unk_49fee0.cpp): rename only, all
    six reactors identical, every function of both files identical (522 / 163 for it).
- **BarycentricWeights 0x4b3470: 11 unchanged (902).** The 267 lever (named local vs CSE temp) cannot reach inv (Length is a call; unnamed
  forms are not CSE'd): `const float inv`, declared-then-assigned, declared before `ScenePoint u` all 11; inv computed before u 898 / 636.
- **DecodeArgb32 0x4ab910: 37 unchanged (1556).** Case 6's pack in four written OR orders: all 37 (canonicalised; the schedule is a tie).
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0. triage.py into a scratch table: every NONMATCHING function
  identical to analysis/nonmatching-triage.md except the 265-267 values already noted (ColModel 18, UpdateWheelContact 1144 / 84,
  DecodeArgb32 37, BarycentricWeights 11, SweepSphereEdge gone) and Resize 1088 / 884; the table is not rewritten. reloccheck 104 findings,
  0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502 identical); phantoms 495 definite (analysis/phantom-findings.txt regenerated
  whole: the six rows above gone, line numbers shifted). Changed: include/unk_4ab910.h, include/unk_4aaca0.h, include/unk_4acd60.h,
  include/unk_481390.h, src/unk_4aaca0.cpp, src/unk_49b8e0.cpp, src/unk_49fee0.cpp, src/unk_4b3470.cpp, analysis/phantom-findings.txt, this
  section. Every `//` line of the main repo's versions of the changed files is present. ~115 single-file compiles + 1 full run.

## Iteration 268 (near-miss with new levers) (2026-12-18)

The four near misses at the original size, each checked against the levers of iterations 264-267 ((a) a 4:4 slot tie follows the
order of the last references, (b) a CSE temp and a named local rank differently in commutative operand order, (c) a block-scoped
local gets its own slot, (d) one variable for two same-role quantities, plus the `int id = 0` jump-threading form and the exact
sibling's spelling). No function moved; every try is a dated line at the function. ~45 single-file compiles + 1 full run.
- **SlotMenu::Frame 0x44ed90 (src/unk_44ea60.cpp): 1 byte unchanged** (the _Eos store `[ecx+edi]`, original `[edi+ecx]`: ptr / n
  base order, a commutative-operand question, so lever (b)). n unnamed (`Grow(len + count)` ... `EosInline(len + count)`): len is
  reloaded after the fill store (3390 B / 201) and the store stays ptr base; `const unsigned&` parameters, the _Eos body written
  directly in AppendN, `this->EosInline`, a parameter copy in EosInline: identical. Exe scan of every `mov [r+8],n; mov byte
  [x+y],0` pair: Frame's three _Eos stores are all n base in the original (ours: the two Erase sites are); the only other expanded
  append(1, c) in the exe (0x48c4b0) is ptr base with ptr loaded before len, so there is no exact sibling with this site's shape.
- **Stage::NearestCheckpoint 0x414dc0 (src/unk_414870.cpp): 478 / 8 unchanged** (the guard's count loads into eax after `mov ecx,eax`;
  original edi before it). /FAs: st is copy-propagated into `this` (edi in the first region, home -16); the count is a one-use temp
  web. Lever (c) (sec in a block): identical. Jump threading (`unsigned n = 0; if (count != 0) n = cell->cps.size(); if (n != 0)`):
  the exits thread but n is stored and the count still takes eax (479 / 250). Assigning cell in the guard after the count test (so
  the count load precedes the cell copy in the IR): 475 / 268, the cell add folds into the offsets. No slot or operand-order hunk,
  so (a) / (b) do not apply; (d) (count as i) was tried before.
- **T_56b0b4::Poll 0x496b30 (src/unk_495640.cpp): 1128 / 8 unchanged** (back-edge reload order eax = player*20 temp, then edx =
  this). Lever (a) does not fit: the frame is exact and `this` (0x2c) ranks above the temp (0x34) in both builds, so the reload
  order is not the slot rank order. this->DigitalSteering (a thiscall member: the original loads ecx from this's home), `!= 0` on
  the digital flag, SetThrottle(0), `if (Acquire() >= 0) reacquired = 1;`: identical.
  - **Name lead (header, not done):** T_56b0b4 is the DirectInput 8 game-controller manager (`ControllerInput`, the counterpart of
    MouseInput): per-player device lists through action mapping (EnumDevicesBySemantics), force-feedback effects, buffered device
    data into the car controls, settings from data/settings/input.ini, the "input: ..." log prefix; one instance (DAT_0056b0b4,
    `new T_56b0b4(window, 1)` in winmain). Rename sites: include/unk_495640.h (class, 5), include/rallytrophy.h (opaque class and
    the extern, 4), include/unk_458700.h (CarInput::device and comments, 4), src/unk_495640.cpp (23), src/winmain.cpp (3),
    src/unk_458700.cpp (2), src/unk_4303e0.cpp (2), src/unk_4243b0.cpp (1). Not renamed here: the definitions must follow the
    header's class name.
- **WrappedGlyphFont::PrintWide 0x4a97f0 (src/unk_4aa430.cpp): 782 / 9 unchanged** (slots only). Finding (lever (d) probe): pen and
  left as one variable (`pen += bearing; ... pen += advance;`) puts EVERY slot where the original has them (pen in the dead text
  slot, baseY in the new 0xc slot, bearing / advance in y, left shares pen's home) but pen leaves the x87 stack (768 / 345); `left
  += advance; pen = left;` the same. So the original's slot order is the plain count order with pen ranked as a full memory
  variable above baseY, while its code keeps pen on the x87 stack in the loop; ours defers the x87 pen's home (3 home refs: the
  def, the loop-entry load, the count <= 0 exit load) below baseY (4). Probes: an extra read of pen after the loop is an x87 read
  (788 B, slots unchanged); baseY without its final store (3 : 3, probe only) keeps baseY in the text slot. CSE bearing / advance
  (lever (b)) and swapped final stores: identical; newline order swapped: 17. Lead: what makes VC6 rank an x87 loop variable's
  home with its full count (the original) rather than last.
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0, the four functions at 1 / 8 / 8 / 9 as before;
  reloccheck 104 findings, 0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502; eh-findings.txt unchanged); phantoms 501
  definite, no new row (analysis/phantom-findings.txt regenerated whole: line shifts in unk_44ea60.cpp / unk_495640.cpp only).
  Changed: src/unk_44ea60.cpp, src/unk_414870.cpp, src/unk_495640.cpp, src/unk_4aa430.cpp (dated lines only), analysis/phantom-findings.txt,
  this section. Every `//` line of the main repo's versions of the changed files is present.
- Merge review (iteration 268): both accepted. LoadTga is VidImage::LoadTga (thiscall from Init1) and ResizeBilinear is
  BitmapOps::Resize(unsigned, unsigned, unsigned) (thiscall from LoadingScreen::Load); ImageFileOps / ImageOps / Sub4abf30 retired;
  AIDriver::CanOvertake named. Phantoms 501 -> 495. Resize accepted at 1088 / 884 (was 1085 / 886, size gap 5 -> 8): the calling
  convention is now the original's, which outranks the old fastcall form's closer reload points. The near-miss four did not move
  with the new levers (records at each function). LEADS: the `fun_004ab910(VidImage*)` alias in src/unk_4aaca0.cpp is DecodeArgb32
  under a second name — fold it (one declaration, the real image type); T_56b0b4 -> ControllerInput (DirectInput 8 controller manager;
  rename sites listed in the iteration 268 near-miss section); WrappedGlyphFont::PrintWide: what makes VC6 rank an x87 loop
  variable's home by its full reference count.

## Iteration 269 (DecodeArgb32 alias, ControllerInput, Game 0x433bc0) (2026-12-18)

- **DecodeArgb32 is one function on VidImage.** The `extern "C" fun_004ab910(VidImage*)` alias of src/unk_4aaca0.cpp (VidImage::Copy, BitmapOps::Downsample /
  Resize) and the second `DecodeArgb32(ImgW5*, int)` extern are folded into one declaration in include/unk_4ab910.h:
  `unsigned int* __fastcall DecodeArgb32(VidImage* img)` (one parameter: every caller passes the image in ecx with edx untouched and the body never reads
  edx). ConvertImageFormat takes the VidImage too (still the fastcall form with its dead edx; the member VidImage::Convert is +2, iteration 262), so its
  call is DecodeArgb32(img) and the CvtTwin alternatename follows its new mangled name. Both bodies use the real members (ImgW5 stride / bpp /
  bytesPerPixel / pixels are VidImage pitch / bits / bpp / data, also in SetFormat and the ALLOC macros). ImgW5 (include/unk_4ab010.h) has no user
  left and is retired. Bytes: every function of src/unk_4aaca0.cpp and src/unk_4acd60.cpp identical (DecodeArgb32 1556 / 37, ConvertImageFormat
  2282 / 1241, Resize 1088 / 884); no reactor includes these headers.
- **T_56b0b4 is ControllerInput** (evidence: iteration 268 near-miss section): the class in include/unk_495640.h, the opaque view and the extern in
  include/rallytrophy.h, the forward declaration and CarInput::device in include/unk_458700.h, the new-expression in src/winmain.cpp, every member
  definition and both context casts in src/unk_495640.cpp. Code lines with a trailing comment kept in dated `#if 0` blocks, the others under a dated
  pointer line; comment lines that use the old name keep it, with a dated note under them (src/unk_4243b0.cpp, src/unk_458700.cpp, src/unk_4303e0.cpp,
  both headers). A pure rename: every function of the eight files identical (Poll 1128 / 8), and the six reactors exact and unchanged.
- **Game::FUN_00433bc0 is Game::RunArcade** (include/unk_4303e0.h, the call in Game::Run, the definition). Evidence: Game::Run calls it for main menu
  entry 1 after `DAT_00501458 = 1; DAT_0050145c = 0`; DAT_00501458 is the arcade flag (TrackSelectMenu::LoadRallyData shows record->arcadeTime
  instead of record->time, SaveGame::SaveSlot writes savegame/arcade<slot>.SAV instead of rally<slot>.SAV), DAT_0050145c the damage switch; the body
  races the player against five AI cars (data/AI/ai1.ini, per-rally opponent tables DAT_004f7bc8 / DAT_004f7c30) over each rally's arcade stages
  (rally[].firstArcade / numArcade, GetArcadeStageCount). StartRace 0x433220 is entry 0. Rename only: all six reactors identical.
- **RunArcade structure (1848 / 1091 unchanged, raw insdiff 329 -/+ lines; ~40 compiles).** Kept with identical bytes (readability, after the exact
  sibling StartRace 0x433220): `int r` per case block, r's three other meanings named (stages / reached / status), the rally loop as
  `for (; count > 0; count--, rally++)` with its locals in the loop, `arcade` -> `resumed`, `unk1c` -> `carValue`. Not kept: case 2 without r
  (1832 / 1316), SelectedCar / SelectedPair (1840 / 1355), `RaceSession* rs` (identical), rally-aliased initial stores (copy-propagated, 1093).
  **Finding (probe): the frame difference is downstream of `limit` holding a register.** `volatile int limit` gives the original's zero = ebx, its
  slots for limit [0x28] / resumed [0x2c] and the rally loop's induction-variable slots (rally*4 at [0x1c] with carValue, rally-1 at [0x20] with
  carClass, e at [0x28] with limit; raw insdiff 329 -> 259), but ebp then becomes a pooled constant 1 (the 1.00 build's one-register role) instead
  of rally. A dead rally read at the loop bottom gives rally a register and drops the zero register (1328). So the original ranks, in the state
  loop, rally above limit and the constant 1; copy-propagated references do not count, so the missing weight is a reference that survives into
  the code. Lead: find a rally use in the state loop / count block that the original's code shows and ours lacks (the ebp reads at 0x433db8
  `sub edx,ebp` and the init stores from ebp are the only visible ones).
- Result (full run before the comment-only edits, and the final run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0. reloccheck 104 findings,
  0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502); phantoms 495 definite, no new row (analysis/phantom-findings.txt regenerated whole:
  the ControllerInput name in one row, line shifts). Changed: include/unk_4ab910.h, include/unk_4ab010.h, include/unk_495640.h, include/rallytrophy.h,
  include/unk_458700.h, include/unk_4303e0.h, src/unk_4aaca0.cpp, src/unk_495640.cpp, src/winmain.cpp, src/unk_458700.cpp, src/unk_4243b0.cpp,
  src/unk_4303e0.cpp, analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed files is present.
  ~60 single-file compiles + 2 full runs.

## Iteration 269 (CarRain, ScanObstacles) (2026-12-18)

- **CarRain::CarRain 0x46d830 (src/unk_46d830.cpp): 341 -> 274 differing, 1073 -> 1053 B (original 1048), raw insdiff 127 -> 103
  lines (72 -> 48 -/+).** Still NONMATCHING. Where the +25 bytes were: all in the vertex loop (the prologue differs in store order
  only): six extra ebp reload/store instructions of the spilled u2/v2 cursors (ours 13 loads / 5 stores / 3 `add [mem],0x2c`, the
  original 10 / 2 / 6) plus +0x2c store displacements where the original steps the cursor first.
  - **Lever (new): register ranking of tied loop variables.** The six per-field cursors tie on reference counts (except the
    normal); VC6 gives the registers in the order of each cursor's FIRST definition (increment) inside the loop and spills the last
    two (12 orders measured: e.g. `pColor += 11` first keeps colour, u/v spill). The order of the initialisations inside the loop's
    guard block does not count (4 declaration orders: identical spill), but a cursor initialised in an EARLIER block (before the
    `if (count > 0)`) ranks below all the others. Use: when the original spills variables whose first in-loop definitions come
    first in its schedule, look for an initialisation outside the loop's guard block.
  - Kept: pU2 / pV2 set up before the guard; loop = three u2/v2 pairs (store, store, step, step), the fourth pair's stores, the
    four vertices, the fourth pair's steps. The loop's first 20 instructions and its tail are now the original's. NOT the
    original's placement (its four u2/v2 init instructions follow the jle; ours precede it) — the only form found with the
    original's spill and the pairs first. Left: that, the vertex block schedule (VC6 issues vertex k+1's first stores before vertex
    k's normal y/z), the fourth pair's position, the prologue's trunkPos / hood m[1]/m[2] order (iteration 258 residue).
  - Not kept: `#pragma optimize("a", off)` (870-902; the original is /Oa), loops without the guard (379), redundant inner guard
    (798), for-increment clauses holding the steps (no ranking effect), dead `= 0` / top-of-function declarations (no effect),
    eight fourth-pair placements, SnowFall per-store steps, normal-first / chained normal stores, a ZeroPair(float&, float&) helper.
  - Merge review (iteration 269): the hoist was rejected at merge (the original's u2/v2 inits follow the jle, so it is steering in a
    NONMATCHING function); CarRain::CarRain's code is back to commit 403cd46 (341 / 1073 B), the attempt lines stay at the function.
- **AIDriver::ScanObstacles 0x49ffa0 (src/unk_49fee0.cpp): raw insdiff 126 -> 119 -/+ lines, 1146 -> 1144 B, 511 -> 518
  differing (positional; size gap 3 -> 5).** The distance test is `rel.Length() < 30.0f || (rel.Length() < 40.0f && ...)`: one
  sqrt as a CSE kept on the x87 stack with fcom / fcomp, the original's block exactly (the named `distance` local gave
  `fld st(0); fcomp`; lever (b) of iterations 264-268). Iterations 134 / 158 had measured this form by bytes only and not kept
  it; judged by raw insdiff it is a gain, flagged for review. Frame / structure: the call-argument register rotation after the
  `diff` call is unchanged by ocb placement (before r3: 562; after diff: 748), direct-initialised diff (identical), `own` in rel
  (965), or the u3 dead-y-copy form (1137 B, exits still merged). Left: that rotation (one invisible int temp in the original's
  IL between the diff call and r3), the dead unk0.y copy / +8 ob base without merging the two valid = 0 exits, lea [ebp+0x1cc] CSE.
- Compiles: ~100 single-file (most through try_variants) + 1 full run.
- Merge review (iteration 269): w1 accepted, w2 partly. DecodeArgb32 has one declaration on the real VidImage (alias and ImgW5
  retired; ConvertImageFormat takes the VidImage); T_56b0b4 is ControllerInput; 0x433bc0 is Game::RunArcade (arcade flag
  DAT_00501458, arcade<slot>.SAV), its reused `r` split into stages / reached / status (a variable-reuse fix). ScanObstacles' distance
  test written as two rel.Length() calls (one sqrt kept on the x87 stack as the original; raw insdiff 126 -> 119 lines although the
  differing count rose 511 -> 518 with the size) accepted as a plausible original spelling. CarRain's 341 -> 274 form REJECTED: it set
  up the u2/v2 cursors before the `count > 0` guard, where the original's inits follow the jle — steering in a NONMATCHING function;
  the body was restored and the result recorded at the function. The register-ranking finding stands (cursors get registers in the
  order of their first increment in the loop): a natural form with the inits inside the guard is the lead. RunArcade lead: rally
  needs one more surviving reference to outrank limit and the pooled constant 1.

## Iteration 270 (ViewManager 0x456b10, RunArcade) (2026-12-18)

- **ViewManager::FUN_00456b10 is ViewManager::UpdatePose (0x456b10).** Evidence: it is the camera's per-frame pose update — it saves the
  previous pose (previousPosition, previous, hasPrevious) and then writes the new one (position, the local rows, fov, nearPlane) from the stage
  camera zone or from the preset of `view` (0-5 chase with the ray-cast clearance, 6 rigid look-at, 7 / 8 mounted); Car::EndFrame 0x45b390 calls
  it once per frame with the frame time, PlaceCamera 0x4566e0 with 0 after resetting the smoothing. Renamed at the declaration
  (include/unk_481390.h, old line in a dated `#if 0`), the definition and both calls (src/unk_4563e0.cpp PlaceCamera, src/unk_45ad10.cpp
  Car::EndFrame; dated pointer lines naming d47d37b); the comments that use the old name keep it with a dated note (include/view_object.h,
  include/unk_481390.h).
- **ViewManager is the real class** (ctor 0x456490, vtable 0x4e1b74, `class ViewManager : public Camera`, retired views since iteration 236).
  The views left in this function were the Car ones: **G2_Car / G2_Body / STEP_CAR retired** (dated `#if 0`): the body reads the real Car
  (target, body, vec20b8; `car->SetCockpitView` without the `((Car*)car)` cast of the view) and CarBody (SceneNode position / local.m, and
  boundsA: unka4 / unka8 = a.y / a.z, unkb0 / unkb4 = b.y / b.z, unkb8 = c, size = d — the fields Car::SunFactor also reads as boundsA.c / d).
  Bytes 861 -> 863 (3491 / 3489): the only change is the chase block's `look += d * t` x term, whose commutative operand order flips
  (fld look.x; fadd tmp.x -> fld tmp.x; fadd look.x). Bisected: it follows the chase block's `body` type alone (G2_Body* there 861; CarBody*,
  const CarBody*, no body local: 863) — a tie, accepted for the real types (as Resize in iteration 268).
- **UpdatePose frame (finding, no fix).** /FAs listing plus both disassemblies: the 11 EH objects (p0, d, c, sph, lo, hi, hit, e, p, n, rows)
  already sit at the original's slots; only the top scalar slots differ. The slot groups come out ordered by their total counted references
  (original -0x10 / -0x14 / -0x18 / -0x1c / -0x20 totals 18 / 18 / 18 / 17 / 14; ours 21 / 19 / 18 / 14 / 14), so the difference is group
  MEMBERSHIP: in the original the `this` home (9 refs) is shared by view 6's row0 and the look-at's row2 (total 17), and the x87 temps of
  row2[2] (eye.z, then eye.z - pos.z) go to -0x14 and the dead matrix slot -0x20; ours keeps view 6's and the look-at's row0 in the matrix CSE
  web's slot (the self-copy `mov edi,[ebp-0x20]; mov [ebp-0x20],edi`), so those x87 temps join the `this` home (21), which then sorts first
  and pushes the three asm-operand groups down by 4. Tried (all dated at the function): look-at rows renamed (6 name sets: not name-keyed),
  view 6 row declaration orders, rows at function scope / at block tops, a `ViewManager* v = this;` alias (copy-propagated, 1067), view 6
  `row0 = matrix` (861 but the same self-copy: a tie flip). Lead: find what makes the original's row0 a separate home from the local.m CSE
  temp (the copy is there in both builds; only its slot differs).
- **Game::RunArcade 0x433bc0: 1848 / 1091 unchanged.** Read the original's state loop and count block for a rally use ours lacks: there is
  none in the final code (rally = ebp from `mov ebp,1`, whose value also feeds the stage / carValue / rally-home init stores; defined in case 1
  and case 4, spilled at the loop exit, read once by the count block's `sub edx,ebp`); the player setup and rally loop are the same code with
  ebp / ebx and the rally-loop IV slots renamed. Probe: without the 1.01 `DAT_00508f60 = 0;` store the allocation is unchanged (zero ebp, limit
  ebx), so that store is not the cause. Ranking reading from the probes of 255 / 269: ours has rally just below zero and limit above zero
  (one dead rally read gives rally ebx, limit ebp and no zero register), the original has limit below both rally and zero, so the missing
  weight is as much limit's (too heavy) as rally's. No effect: case 1 stage stored first, `count -= rally - 1`, `count = count - rally + 1`; worse:
  `return -1` at the state-99 exit (1828 / 1348).
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0. triage.py into a scratch table: every NONMATCHING function
  identical to analysis/nonmatching-triage.md except the 265-269 values already noted and UpdatePose 861 -> 863 (the table is not rewritten).
  reloccheck 104 findings, 0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502); phantoms 495 definite, no new row
  (analysis/phantom-findings.txt regenerated whole: line shifts in include/unk_481390.h and src/unk_4303e0.cpp only). Six reactors
  (FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles) exact and unchanged after the header steps (rename and comment
  lines only, no symbol-count change). Changed: include/unk_481390.h, include/view_object.h, src/unk_4563e0.cpp, src/unk_45ad10.cpp,
  src/unk_4303e0.cpp (dated lines), analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed
  files is present. ~50 single-file compiles + 1 full run.

## Iteration 270 (rain constructors) (2026-12-18)

- **CarRain::CarRain 0x46d830 (src/unk_46d830.cpp): no source change, 341 differing / 1073 B (original 1048).** Goal: the
  iteration-269 loop (u2/v2 pairs first, u2/v2 spilled) with the u2/v2 inits after the jle as in the original. Not found in ~60
  compiles. What was learned about the register ranking of the tied cursors:
  - In-guard inits are ranked by the first in-loop increment in every form tried: do-while, `for (j = count; j > 0; j--)`,
    `for (i = 0; i < count; i++)` (it also leaves a second cmp/jle), steps in the for-increment clause (so that clause is not the
    first def in the IL), a local struct holding the two cursors (VC6 enregisters struct members), DWORD* cursors, cursors derived
    from another cursor, a `float*&` helper, a forceinline helper taking u2/v2 as parameters, EffectVertex* qa/qb cursors (VC6
    rebases them to +0x24/+0x28 IVs), the indexed `v[k].field` form (strength reduction makes the per-field IVs and ranks them by
    first use; `normal.x/y/z` gives one IV per component, `normal = Vec3(0, 0, 0)` gives one), and mixed indexed/cursor forms.
  - A redundant nested `if (count > 0)` or a label between the u2/v2 inits and the rest is folded away before the ranking (no
    effect). Using u2/v2 after the loop has no effect (the end of the live range does not count). Hoisting one cursor (pU2 only)
    spills that cursor and the last in-guard one (v): the earlier-block effect is per cursor.
  - So with the inits after the jle, a source with the pairs first spills u/v; a source that spills u2/v2 has its first C/N/U/V
    step before any u2/v2 step and the scheduler does not lift pairs 1-2 above vertex 0. Closest in-guard schedules: SnowFall
    per-store steps (1064 B / 333 differing, but raw insdiff 86 -/+ lines vs 72; pairs 0-1 move up after vertex 0) and the current
    form (62 loop -/+ lines). The hoisted form stays rejected; the original's allocation with the inits after the jle needs a
    mechanism not found here (open lead: something that lowers u2/v2's rank without an earlier def, e.g. a TU-level tie like the
    symbol-count residue of iteration 199, or a different first-increment structure the scheduler then rearranges).
- **WindowRain::WindowRain 0x4766d0 (src/unk_4766d0.cpp): no source change, 338 differing / 934 B (original 924).** The ranking
  lever does not apply: all six cursors already have the original's registers (esi/edi free here). Uniform per-vertex orders
  and vertex-2 orders that end the ebp zero at vertex 2's normal (as the original) gave 911-922 B / 334-363 differing; none at the
  original size and better.
- Compiles: ~80 single-file + 1 full run.
- Merge review (iteration 270): both accepted. 0x456b10 is ViewManager::UpdatePose(float dt) (camera per-frame pose; called by
  Car::EndFrame and PlaceCamera) and reads the real Car / CarBody (G2_Car / G2_Body / STEP_CAR retired); 861 -> 863 from one
  operand-order tie in the chase block, accepted for the real types (as Resize in 268); pointer line for the retyped body added at
  merge. RunArcade and the two rain constructors unchanged (records at the functions). The rain cursor lever has no in-guard form;
  both rain constructors and RunArcade look like TU-level or allocator ties now — park them unless a new lever appears.

## Iteration 271 (AIDriver 0x49d970 / 0x49e3d0, Stage 0x417540) (2026-12-18)

- **Names (evidence at each definition).**
  - **AIDriver::FUN_0049d970 is UpdateLookAheadTarget.** ComputeSteer 0x49c100 calls it between UpdatePathTarget and ProportionalSteer
    0x49d950 (which steers by unk110 - steerOffset); it walks the path pieces from the current one (phase unkc0) until their summed length
    reaches look = forward speed * 1.43 + 1 (5 at least, 36 at most while unk170), keeps that segment, evaluates the racing line there
    (unk140) and 1.25 further (unk14c), offsets the target by the path width (unk48) and sets steerOffset (heading . unit perpendicular of
    target - car). The segment it keeps is **AIDriver::lookAheadSegment** (was `int unk17c`, now `AiSegment*`): FUN_0049d060 brakes when
    its curve value (unk14) exceeds 70; Reset / Init clear it. `(int)seg` / `(AiSegment*)unk17c` casts gone, bytes identical (d060 exact).
  - **AIDriver::FUN_0049e3d0 is UpdatePredictedTarget.** AIDriver::Update calls it right before FUN_0049d060, which reads the unkd4
    (= unk140 - car position) and unk24 it sets; it predicts the car 1.43 s ahead (horizontal speed capped at 15), advances the segment
    while the next one is closer (FUN_0049d720) and evaluates the line there (unk2c = position along the segment).
  - **Stage::FUN_00417540 is Stage::UpdateAnimal** (only callers ReplayRace::Update 0x48f363 and GhostRace::Update 0x48f7e3, exe scan).
    Stage::Load loads models/animal_run.bmf (owned13a4, the MeshSet animated by Interp) and the data/stage<N>.apf path records it walks;
    the five floats at Stage + 0x234..0x248 are the stage ini's AnimalSpeed (two), AnimalAnimationSpeed, AnimalActivateDistance,
    AnimalScareDistance, AnimalPropability (StageConfigLoader::LoadConfig 0x411600, include/unk_411600.h); 0x13ec.. is the replay log of the
    spawns (mode 1 records (record, time), mode 2 replays; SetReplayMode / Save / LoadSaveBlock).
  - Declarations: include/unk_481390.h (AIDriver and the partial Stage), include/stage.h; callers src/unk_49b8e0.cpp (Update, ComputeSteer),
    src/unk_48f130.cpp, src/unk_48f670.cpp; old lines as dated pointer lines naming da8e196.
- **Views retired / typed.**
  - PathSpline (a view of the Vec3Slot unk134, `Eval` = Vec3Slot::Spline 0x4a7f30; a definite phantom row) is retired: UpdateLookAheadTarget
    uses `Vec3Slot* spline = &unk134` and Spline (identical bytes; through `unk134.` directly 2632 B / 1321: the original keeps &unk134 in
    ebp for the stores and the calls). Old struct and lines in dated `#if 0` blocks.
  - No-op casts dropped (same bytes): 22 lines of `((Vec3*)cur->a)->x` / `((Vec3*)cur->b)->x` / `((Vec3*)&next->control[0])->x` in
    UpdatePredictedTarget, 8 `*(float*)&` reads of float members in UpdateLookAheadTarget.
  - Stage's animal words named in include/stage.h: unk136c / unk1370 / unk1374 / vec1384 / vec1390 / unk139c / unk13a0 are animalRecord /
    animalTime / animalActive / animalSide / animalDir / animalDistance / animalPhase (the last two `float`, as UpdateAnimal uses them;
    Stage::Reset's zero store identical). Users: Stage::Reset / NearSphere (src/unk_416f30.cpp), Stage::CollectVisible (src/unk_411170.cpp).
  - UpdateAnimal reads its scalar words through those real Stage members (and owned13a4, replayMode, saveHead, saveHead2); the AnimStageView
    stays only for the members whose Stage types differ (pos ScenePoint vs AVec ops, side / dir StVec3, records vector<StageProp> vs V24, the
    trace TriCollector parts, saveBlock int[0x80] vs the (record, time) pairs) and the ini floats inside StageScene's pad; its members are
    named after the ini keys / replay log. Bytes identical (2332 / 1480).
- **Structure.**
  - UpdateLookAheadTarget 1318 -> 1312 (2616 B of 2631; raw insdiff 348 -> 340 -/+ lines): vel2's length written out as
    `sqrt(x*x + y*y + z*z)` gives the original's z, y, x loads exactly; the inline Vec3::Length() of the same sum gives x, z, y (the inlined
    member reorders). The other five term orders 1316-1318, SquaredLength 1318. Lead (general): an inline member length and the same sum
    written out schedule differently — check the other Vec3::Length() sites whose original load order is z, y, x.
  - Finding: UpdateLookAheadTarget's frame differs only by dir2's place (original: before pts; ours: after acc, so pts / w / acc sit 12 bytes
    lower). dir2 and dir gain weight in the original from the unfolded y*y reads of sl / len2, so the long-known y*y fold is the one cause of
    both the 15-byte size gap and the frame shift. In the original the last dir.y zero store and the sl read are separated by the
    At(index + 2) call, which would force a reload if dir were address-taken; no source form found.
  - UpdatePredictedTarget 1526 unchanged: speed-cap statement orders (x,z,y / z,x,y / y,x,z, `speed = cap / speed`): 1526-1529 (the p.y * k
    fold precedes allocation, k is still consumed by the z multiply).
  - Symbol-count probes (1-16 typedefs before 0x49e3d0, 1-7 and 9 before 0x49d970 and 0x417540): identical results every time — the
    register rotations in these three functions are not the mod-64 tie.
- Reactors: the header steps are renames, one member retype (int unk17c -> AiSegment*) and two (int -> float); measured after each step:
  FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles exact and unchanged; every other function of the Stage TUs
  checked (unk_40c790.cpp, unk_416e70.cpp) identical to the triage table.
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0. triage.py into a scratch table: every NONMATCHING
  function identical to analysis/nonmatching-triage.md except the 265-270 values already noted and UpdateLookAheadTarget 1318 -> 1312 (the
  table is not rewritten). reloccheck 104 findings, 0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502); phantoms 495 -> 494
  definite, no new row (the PathSpline::Eval row is gone; analysis/phantom-findings.txt regenerated whole). Changed: include/unk_481390.h,
  include/stage.h, src/unk_49b8e0.cpp, src/unk_416f30.cpp, src/unk_48f130.cpp, src/unk_48f670.cpp, src/unk_411170.cpp,
  analysis/phantom-findings.txt, this section. Every `//` line of the main repo's versions of the changed files is present. ~95 single-file
  compiles (most through try_variants) + 1 full run.
- Leads: Stage's remaining animal view (AnimStageView) needs Stage members with the view's types: the ini floats as StageScene members at
  scene + 0x94 (count the data-member weight against the reactors first), side / dir / pos as Vec3-class members (iteration 231 measured
  AVec -> Vec3 at +5 bytes), the records as vector<StageProp> (a V24 -> std::vector swap was byte-identical in 2026-12-06), the trace as a
  TriCollector at 0x13b8 (Stage::Reset / Stage / ~Stage exact: check them), and saveBlock as 64 (record, time) pairs (LoadSaveBlock copies
  0x80 ints). AiSegment::unk14 is a float (|unk14| > 70 test in FUN_0049d060) also copied to AIDriver::unkec.

## Iteration 271 (ParallelShadow) (2026-12-18)

Targets in src/unk_46fdf0.cpp: Prepare 0x470940, ProjectMeshes 0x471ab0, RasteriseObject 0x4721b0. No byte gain; every try is a dated
line at its function. ~60 single-file compiles + 1 full run.
- **Prepare 0x470940: 404 unchanged (3336 / 3336, raw insdiff 76).**
  - Removed the leading empty `__asm { }` (byte-identical; pointer line naming da8e196 at the function).
  - **Typing lead (header, not this agent's file):** the fourth parameter is the lead caster, not a camera. Car::UpdateShadowTarget
    (src/unk_469630.cpp) passes `target` = v->body or v->caster, and Prepare hands it on to RenderToTexture / RasteriseSoftware, whose
    parameter is `ModelObject* lead` (today through a `(ModelObject*)camera` cast between unrelated types). Prototype (scratch edit of
    include/unk_46fdf0.h, restored): declare `void Prepare(RenderDevice*, void*, DrawContext*, ModelObject* lead, int)`, read the three
    world rows through a file-local `inline Vec3& WorldRow(ModelObject* node, int row) { return *(Vec3*)&node->world.m[row * 4]; }`
    (the shape of Camera::Right / Up / Forward), `DAT_005095c0 = lead->world;`, `X87Xform(..., lead->world.m)`,
    `DAT_00509600.Multiply(&lead->world, ...)`, `RenderToTexture(lead)` / `RasteriseSoftware(lead)`: byte-identical (404 / raw 76).
    The include/unk_469630.h views (`void* caster`) can then name ModelObject too.
  - push edi / pop esi: the esi / edi usage is line-for-line the original's; only the save nesting differs (original: edi outer,
    pushed in the entry block before the ready `je`, esi inner, popped right after the roots loop; ours: esi outer, both pushed after
    the `je`, both popped at the end). That one-byte shift over ~170 bytes is most of the 404. Not moved by `if (!ready) return;`,
    whole-Vec3 `c = camera->position;` in the six arms (406), or one function-scope loop counter for the three loops (identical).
- **ProjectMeshes 0x471ab0: 1792 / 1059 unchanged (raw 314, norm 222).** Slot map of the original read from the listing (at the
  function). Two structural findings, each reproducing an original instruction shape, not kept because the bytes rise:
  - `unsigned count = node->chunks.size();` (VC6's `_First == 0 ? 0 : _Last - _First`, the spelling RasteriseObject already uses)
    gives the original's jne/jmp arm order, the begin reload after the count test and the begin home reloaded at the loop head.
  - With it, `TriangleRecord* f = table->records[i];` right after the kind1c test, `f++` in the face loop and `cp` derived per face
    (`&f->circle.center_radius[2]`) give the original's records[i] slot store, the cp induction pointer set after the nf guard and
    nz / ny read through it with nx through the f slot: 1785 / 1106 / raw 314 / norm 204. Left on that form: the register roles
    (ours i esi, nf ebp, cp esi; original i ebp, nf esi, cp ebp: every cp access differs in its modrm byte), the IV anchor (ours
    +0x10 = &f->circle, original +0x18), the zero register (ebp) and the EmitVertex internals. Lead: what anchors the IV at +0x18 and
    gives cp ebp. `v0 = verts + idx[0]` on it reaches the original size (1788 / 1061) by dropping the original's WORD conversion, a
    coincidence.
  - The original stores the three indices as `*g_shadowIndexOut++ = n` (three `add eax,2`); that form costs bytes on both bases
    (1796 / 1087; 1807 / 1132).
- **RasteriseObject 0x4721b0: 29 unchanged.** `Vec3 e1; e1 = *v1;` (one more e1 reference): slots unchanged, 48.
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 58;
  ehcheck 2 definite; phantoms 495 definite. Changed: src/unk_46fdf0.cpp (the `__asm { }` removal with its pointer line, dated attempt
  lines at the three functions), this section. Every `//` line of the main repo's version of the file is present; include/ unchanged.
- Merge review (iteration 271): both accepted. Named with evidence: AIDriver::UpdateLookAheadTarget (0x49d970, 1318 -> 1312),
  AIDriver::UpdatePredictedTarget (0x49e3d0), Stage::UpdateAnimal (0x417540; Stage's animal members and the ini AnimalSpeed /
  AnimationSpeed / ActivateDistance / ScareDistance / Propability fields named); PathSpline view retired (phantoms 495 -> 494); 30
  no-op casts removed. The two raw-offset record reads in UpdateAnimal (`records.first + 0x20 + off`) predate this round (lead: a
  typed record). ParallelShadow unchanged; empty leading `__asm { }` in Prepare dropped (identical bytes). LEADS (header): Prepare's 4th
  parameter is the lead caster `ModelObject* lead`, not a camera (include/unk_46fdf0.h; measured identical, removes the
  (ModelObject*)camera cast); retire the rest of AnimStageView; UpdateLookAheadTarget's remaining gap is the unfolded y*y terms of the
  zeroed y components (dir2's slot weight).

## Iteration 272 (shadow lead, AnimStageView, CarBody names) (2026-12-19)

- **ParallelShadow::Prepare 0x470940: the fourth parameter is `ModelObject* lead`** (include/unk_46fdf0.h, old line in a dated `#if 0`;
  src/unk_46fdf0.cpp). Car::DrawCar 0x469630 passes the car body or its caster copy, and Prepare hands it on to RenderToTexture /
  RasteriseSoftware (their `ModelObject* lead`): the `(ModelObject*)camera` cast is gone. The body reads the lead's world rows through a
  file-local `WorldRow(node, row)` (the shape of Camera::Right / Up / Forward), `lead->world` for the 0x5095c0 copy, X87Xform and Multiply;
  the retyped body is covered by a dated pointer line naming 3ac94a9. Bytes identical (404 / 3336, every function of the file unchanged).
  CarShadow::Prepare (include/unk_469630.h, a view) keeps `void* caster`: its caller passes the RenderCaster view (`target`).
- **AnimStageView retired except the trace** (src/unk_416f30.cpp, include/stage.h, include/unk_40c830.h). Stage::UpdateAnimal 0x417540 now reads:
  - the stage ini's Animal* values as StageScene members (`scene.animalSpeed[2]`, animalAnimationSpeed, animalActivateDistance,
    animalScareDistance, animalPropability at scene + 0x94..0xa8 = Stage + 0x234..0x248; names as StageConfigLoader's);
  - the position as Stage::vec1378 (ScenePoint: `-=` / `+=` its own operators, `*= f5` written out per component, the int copies from the
    record's end point kept), side / dir as Stage::animalSide / animalDir, now `AnimVec` (AVec / AnimVec moved from the TU to include/stage.h
    with ScenePoint-operand overloads of `-=` / `=`; empty destructor as StVec3's, so Stage::Stage / ~Stage keep their EH data);
  - the records as StageProp (`StageProp* r = &recs13a8[idx]`: a / b / length / flag; the scan loop indexes `recs13a8[i].flag` /
    `recs13a8[i].a` instead of the hand-made `off += 0x24` and the raw `*(int*)((int)first + 0x20 + off)` read);
  - the spawn log as saveBlock (record, time) int pairs (`saveBlock[2 * k]` / `[2 * k + 1]`; Save / LoadSaveBlock keep the int[0x80]).
  - **Result: 2332 B, 1480 -> 1472 differing, raw insdiff 295 -> 223 -/+ lines** (the typed scan loop: VC6 strength-reduces
    `recs13a8[i]` itself and reloads first per pass as the original). E24 / V24 / AnimHist / REC / POS / DIR in dated `#if 0` blocks.
  - **Trace not retired (finding).** UpdateAnimal uses the object at Stage + 0x13b8 as a TriCollector (hits.Erase 0x484380, CollectInSphere,
    Cast 0x418b90). Probe: `TriCollector trace;` in place of `StPtrVec<void> ptrs13b8; StQuery query13c8;` makes ~Stage 0x40ebc0 2012 B / 770
    differing (exact 1975 before; it inlines TriVector's ~vector, while the original calls the out-of-line ~vector 0x401bb0 at 0x40efcd as for
    its other pointer vectors; ViewManager::~ViewManager 0x456620 does inline the same TriCollector destructor) and Stage::Stage 4880 -> 5810.
    Reverted. The view is now `AnimTraceView` (pad + AnimTrace at 0x13b8, dated comment); StQuery's pad is named after TriCollector's fields
    (head, mn, mx, sphere), see the reactor line.
  - Reactor: LoadConfig 0x411600 flipped (6 bytes) from the StageScene members (+6) and stage.h's AVec / AnimVec; typedef probes at the top of
    src/unk_411170.cpp: exact at +1 and +3 only (of 1..8). Settled with +3: StQuery's `BYTE pad[0x20]` -> `Tri* head; float mn[3], mx[3];
    SceneSphere* sphere;` (TriCollector's fields after the hit vector; UpdateAnimal writes the box and sphere there), tagged `fakematch:`.
    The other five reactors were unchanged (unk_40c830.h reaches every TU through unk_481390.h).
- **CarBody names (src/unk_41b9e0.cpp, include/unk_41b9e0.h; callers src/unk_4581f0.cpp).**
  - 0x41d7d0 is **CarBody::CollideWith(CarBody* other, int flag)**: it clips the other body's collision triangles against this body's box
    planes / sphere, tests them against its own (CShape::Test / Edge) and records contacts (triangle, point, normal, relative point velocity)
    in this body's contact array and, with flag, the mirrored ones in the other's; returns the hit count. Callers Car::CollideWithCar
    0x458590 (flag 1) and the tumbling prop (src/unk_40a640.cpp). The model reads use the real ColHolder (`attach->p`, was `*B1(x)->model`).
  - 0x41fc60 is **CarBody::ResolveContacts(Car* car, void* unused)**: the recorded contacts into force2 / torque2 impulses, damage reports
    above Car::damageSpeedMin (0x1080, 1000 without a car) to Car::AddContact 0x459890, the strongest hit kept (maxImpact / hitPos /
    hitImpulse / hitNormal), then Integrate and contactCount = 0. Its first argument is the Car (ApplyCarCollisions passes `this`): the
    ImpStage view's speedThreshold / AddContact were Car members; ImpStage::AddContact (a definite phantom row) is now unused and retired.
  - Bytes identical (CollideWith 6023 / 5249, ResolveContacts 1840 / 1539). M2_Body's phantom declaration (src/unk_4581f0.cpp) follows the
    name. Not renamed: U40A850Body::FUN_0041d7d0 / FUN_0041fc60 (include/unk_40a850.h), whose only callers are in src/unk_40a640.cpp (another
    agent's file this round): rename them with those call sites. Left as views: the contact array (B1 / BodyTail contacts + cnt: CarBody::elems
    is the opaque BodyElem, CHit / ImpContact / RespContact are three layouts of the same 0x50-byte record — one type for them is the next step)
    and CPointVel / FUN_004204f0 (defined as BodyAxis::PointVel 0x4204f0). ResolveContacts' `ImpStage* st` alias of the argument is gone
    (`car` directly, identical bytes). No structural work this round.
  - **Merge note:** src/unk_40a640.cpp (another agent's file this round) calls both on CarBody directly (lines 193 / 284:
    `a->FUN_0041d7d0(b, 1)`, `c->FUN_0041fc60(0, st)`) and does not compile until they read `a->CollideWith(b, 1)` /
    `c->ResolveContacts(0, st)`. Verified on a scratch copy with exactly those two lines changed: every function of the file identical
    (U40A850Prop::Fn 2074 / 1656, the rest MATCH).
- Result: full run 1 (all of src/): MATCH 2021 / NONMATCHING 57 / DIFF 6 / COMPILE FAILED 1 — the six DIFF are src/unk_40a640.cpp's
  functions (the compile failure above). Final full run (every src file, with src/unk_40a640.cpp replaced by the scratch copy carrying the
  two renamed calls): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0. triage.py into a scratch table: every NONMATCHING function
  identical to analysis/nonmatching-triage.md except the 265-271 values already noted and UpdateAnimal 1480 -> 1472 (table not rewritten).
  reloccheck 104 findings, 0 definite; relocset 6 of 58; ehcheck 2 definite (504 / 502); phantoms 494 -> 493 definite, no new row (the
  ImpStage::AddContact row is gone; the M2_Body row carries the new name; analysis/phantom-findings.txt regenerated whole). Reactors
  (FUN_004a2440, LoadConfig, LoadSlot, SnowFall, SunFactor, CheckTriangles) exact and unchanged after each header step (LoadConfig after the
  StQuery settling). Changed: include/unk_46fdf0.h, include/unk_40c830.h, include/stage.h, include/unk_41b9e0.h, include/unk_41fc60.h,
  src/unk_46fdf0.cpp, src/unk_416f30.cpp, src/unk_41b9e0.cpp, src/unk_4581f0.cpp, analysis/phantom-findings.txt, this section. Every `//`
  line of the main repo's versions of the changed files is present. ~85 single-file compiles + 2 full runs.

## Iteration 272 (TriCollector::Cast, U40A850Prop::Fn) (2026-12-19)

- **TriCollector::Cast 0x418b90 (src/unk_418760.cpp): 1626 -> 1009 differing, 2050 -> 2058 B (original 2054), raw insdiff 351 -> 108
  -/+ lines. EH data now identical (ehcheck --nonmatching: same structure, no hints; was a state-7 frame hint and an order hint).**
  Still NONMATCHING. The "honest 1626 baseline" of iteration 227 was not a register basin of the user operator=: it was the source.
  Levers, all plain source, in order of effect:
  - **Load order of the triangle's vertex pointers decides the callee-saved rotation.** `TVert* a = first->v[0]; b = v[1]; c = v[2];`
    (was c, a, b): loop 2's pa / pb / pc get edi / esi / ebp as in the original, and `first` (whose register is overwritten by the last
    of the three loads) moves from esi to ebp; with it this = esi, begin = edi, org = ebx in loop 1, the original's whole allocation.
    The c, a, b order was chosen in an older basin; every this/begin/first "rotation" probe since 2026-12-06 was downstream of it.
    General lever: when a loop variable is reloaded from its home each iteration and its register is reused inside the body, the
    register it gets is the one the LAST load of the body writes; fix the body's load order before chasing ranking.
  - **The loop-1 cursor as the exact sibling writes it** (Closest 0x4193a0: `unsigned i = 0; Tri** it = hits.begin(); for (; i <
    hits.size(); i++, it++) { Tri* t = *it;`): t in edx, the begin / i / it init instructions where the original has them. The old
    placement (between the mn / mx init and the compares) was chosen for bytes and put t in esi.
  - **sm copy-constructed from org, then `sm.x += e.x; sm.y += e.y; sm.z += e.z;`**: y / z become the original's int copies loaded back
    with fld (the old `sm.x = org[0]; sm.x += e.x; sm.y = org[1]; ...` spelling made VC6 keep org.y on the x87 stack). The inline
    `sm += e` (operator+= through its reference parameter) loads e.y / e.z first; member-wise loads sm first as the original.
  - `ScenePoint e; e = *(ScenePoint*)org; e += *(ScenePoint*)dir;` (declare-then-assign): the three pushes and the e / dv copies in the
    original's order. mn / mx as Closest's `lo = *(ScenePoint*)pos` (identical bytes, sibling form).
  - EH: the unreferenced state-7 local is `ScenePoint p` as in Closest (its slot follows the name: ebp-0xc like the original; the old
    `EmptyD z7` sat at -0x38), the loop cursor renamed `it` (Closest's name) to free `p`. The dead sweep sphere is the real SceneSphere
    (centre + radius; TriCollector::sphere is one) instead of the file-local SphY: identical bytes and EH. SphY / EmptyD in `#if 0`.
    `ScenePoint& n = first->n` without the identity cast (identical).
  - Left (108 lines): the state-0 store / `xor ebp,ebp` comes after the dv copies (original: first after the pushes); `n.x * org[0]`
    loads org first (den's `n.x * dir[0]` is right); the tail: edge is enregistered in edi from its init (`or edi,-1`; original immediate
    store, edge in ebp loaded late), so outPt gets ebp (+1 byte per use: the +4 size) and the copy / zero registers follow; vz / inv slots
    swapped. No change from: first / last / edge / bestT / bestTri declaration spots, dv declare-then-assign, `*(ScenePoint*)outPt =`,
    `*(ScenePoint*)outN = bestTri->n`, inv * v, sum orders, names. Worse: first before d2 (2007-2025 B), separate loop-2 iterator,
    first->n without n (1681), first / last after the cursor (2032).
- **U40A850Prop::Fn 0x40a850 (src/unk_40a640.cpp): 1656 -> 1659 differing (2074 B, original 2098), raw insdiff 501 -> 477 lines.**
  `c->force += g;` replaces the SetFi int-pun store: the original's `mov edx,[force.x] .. mov [force.x],edx` self-copies are VC6
  folding the zero x / z terms of the inline operator+= (`x + 0`), so the gravity add is the plain Vec3 add of `g(0, mass * -14.715, 0)`;
  SetFi (two `*(int*)&` puns) is in `#if 0`. Not kept (attempt lines at the function): drag as `c->force += dir * -(speedSq * k)` reads
  the 0x40b0c0 result through eax like the original (471 lines) but its x term loads force.x first (original: product first; y / z
  right) and the size drops to 2060 (1694 differing); the state test's `cmp [ecx+0x40],3 / mov eax,ecx / cmp [eax+0x40],2` (pointer
  CSE'd, state load not) is not reproduced by free or member inline accessors (identical), items.first[i], or mixed list-> / carList->
  spellings (two memory compares, 1616 differing at 2079 B, but no pointer copy; mixed, not kept); plain for loop (630 lines).
- **Name for 0x40a850 (header lead, not renamed: include/unk_40a850.h declares it and src/unk_411170.cpp calls it).** U40A850Prop is a
  view of U40A7B0Owner (include/unk_40a7b0.h, same layout): 0x4c float set to 1.45 by the Stage constructor = the drag factor k; 0x50
  CarBody = body (m_target); 0x54 = active (Sync clears m_54); 0x58 / 0x5c = list / stage (Set58 0x40a830 is called by Stage::SetRace
  0x4112a0 with `(RaceMode*, Stage*)`); 0x64 = time (Sync clears m_64). The Stage constructor builds one per `sign_` / `checkpoint`
  scene object (src/unk_40c790.cpp ~795/810) and Stage::StepElements 0x4112e0 calls 0x40a850 on each of Stage::signs with the frame
  dt. The list view is the RaceMode: vtable slot 14 (0x38) is `RaceMode::Slot14(Player*)` = Accept, `items` at +4 is m_players;
  the item is the Player (car at 0x28, `flagged` at 0x48 = flag48); the car is the Car (hits / applied at 0x14f4 / 0x14f8 are
  Car::stageRef fields, as NetRace::FUN_00481e20 reads `car->stageRef.applied`). Behaviour: a knockable roadside sign: each step it
  tests the car body of every accepted player whose state is not 2 or 3 against its own (distance^2 <= 1000, box overlap 0x4ad1d0, then the contact
  response 0x41d7d0 unless the player is flagged for reset), marks the car, counts hits and wakes up; while awake it sweeps its box
  into the shared query, adds gravity (1.5 g) and drag, integrates / collides / responds, and sleeps when velocity, spin and their
  changes are below 0.001 or after 30 s. Proposed: **U40A7B0Owner::Step(int dt)** (class name lead: StageSign), U40A850Prop /
  U40A850List / U40A850Item / U40A850Car retired into U40A7B0Owner / RaceMode / Player / Car (members: unk4c -> drag, m_54 -> active,
  m_58 -> race (RaceMode*), m_5c -> stage, m_64 -> time; Set58 -> SetRace). Header change for the owner of include/.
- Result (one full run): MATCH 2027 / NONMATCHING 58 / DIFF 0 / COMPILE FAILED 0; reloccheck 104 findings, 0 definite; relocset 6 of 58;
  ehcheck 2 definite (ehcheck --nonmatching: Cast same structure, Fn frame hints only); phantoms 494 definite. No analysis/*.txt changed.
  Changed: src/unk_418760.cpp (Cast body; old body and SphY / EmptyD in dated `#if 0` blocks; attempt lines), src/unk_40a640.cpp
  (gravity add; old line and SetFi in `#if 0`; attempt lines), this section. Every `//` line of the main repo's versions of both files is
  present; include/ unchanged. ~110 single-file compiles + 1 full run.
- Merge review (iteration 272, 2026-12-19): both accepted. ParallelShadow::Prepare takes `ModelObject* lead` (the
  (ModelObject*)camera casts gone); AnimStageView retired except the trace (AnimTraceView; typing the Stage member as TriCollector
  inlines ~Stage's vector destructor) -- UpdateAnimal 1480 -> 1472, the raw `records.first + 0x20 + off` read gone; LoadConfig's tie
  settled by StQuery's real TriCollector fields (tagged fakematch). CarBody::CollideWith 0x41d7d0 and CarBody::ResolveContacts
  0x41fc60 named (ImpStage::AddContact phantom retired; phantoms 494 -> 493); the two src/unk_40a640.cpp call sites renamed at merge
  with pointer lines. TriCollector::Cast 1626 -> 1009 with identical EH (vertex loads a, b, c; loop-1 cursor as Closest 0x4193a0's
  `unsigned i = 0; ... i++, p++` -- verified). U40A850Prop::Fn: `c->force += g` replaces the SetFi pun (1656 -> 1659, raw insdiff
  501 -> 477). LEADS (header): U40A850Prop::Fn is U40A7B0Owner::Step(int dt) (StageSign), its views map to RaceMode / Player / Car
  (iteration 272 TriCollector section); include/unk_40a850.h U40A850Body still declares FUN_0041d7d0 / FUN_0041fc60 (fold onto
  CarBody); Cast's tail edge/outPt registers.
