# How this decompilation works: the guide

This file says what the target is, how Visual C++ 6 turns source into the bytes we compare with, and what to do with a
function that does not match. The history behind it, with all measurements and dead ends, is in
[NOTES-log.md](NOTES-log.md).

Contents:

1. [The target](#1-the-target)
2. [How Visual C++ 6 decides things](#2-how-visual-c-6-decides-things)
3. [A function that does not match](#3-a-function-that-does-not-match)
4. [The two open items](#4-the-two-open-items)
5. [Quirks of the original](#5-quirks-of-the-original)
6. [Finding things in the log](#6-finding-things-in-the-log)

How to read the rules:

- **log 302** means the sections of NOTES-log.md whose heading starts with "Iteration 302". Some iterations have
  several parts.
- **[T]** traced: seen in the running compiler, or replayed from a trace. **[R]** read in the decompiled compiler, not
  tested. **[O]** observed in compiler output only; the cause is not known, so it may have exceptions.
- Addresses `0x4.....` are in the game. Addresses `0x107.....` are in the code generator, c2.dll 12.0.8966.
- Older log sections use older function and file names. Look up the address, not the name.

## 1. The target

### State

2,110 of 2,111 game functions are byte-exact; [PROGRESS-REPORT.md](PROGRESS-REPORT.md) has the current numbers. Two
things are open: 6 bytes of one function and one unwind table ([section 4](#4-the-two-open-items)). About 200 lines
tagged `// fakematch:` mark places where we chose a spelling for its bytes, not because the original probably had it.
Making those plain is the remaining work on the source (log 357 to 363). Count them with
`grep -rn "fakematch:" src include`.

### Executable

| Item | Value |
|---|---|
| File | `orig/RallyTrophy.exe`, official Patch 1.01 (not in the repository) |
| sha256 | `2d5b2632a6467edb31eb43e8decf237d47e11d62e9b6f37bf8d528e4ad0d83b7` |
| Image base | 0x400000 |
| Game code | 0x401000 to 0x4bcfc6, functions aligned to 16 bytes |
| Runtime library | from 0x4bd000 (`operator delete` is the first function); not decompiled |
| zlib 1.1.3 (inflate) | 0x4cf7b0 to 0x4d3daf; byte-exact from the public source with `/Od` (log 342, fifth part) |
| Cleanup code for exceptions | behind the library code in `.text` |
| `.rdata` | from 0x4e0000: float constants, vtables, unwind tables, imports |
| `.data`, `.bss` | from 0x4f1000: string literals, tables, variables |

**SecuROM.** The entry point of the file (0x591fdc) is the loader of the copy protection in the sections `.cms_t` and
`.cms_d`. It is not game code. 0x4c0000 to 0x4c4fff of `.text` is encrypted; it holds library code only. Every import
call of the game goes to one slot instead of its import; [api_callsites.csv](api_callsites.csv) names the real
function for all 304 places. The comparison masks these operands. Do not document or commit anything that gets round
the protection.

**A second witness.** The 1.00 build has almost the same code at other addresses. [tools/v100.py](../tools/v100.py)
finds a function's partner. It misses some; `Stage::InitEnvironment`, for example, is at 0x411f00 there. 1.00 contains
calls of a debug log. In 1.01 most of them are gone. Whether they are there as dead code has to be decided for each
function, because dead calls take part in the inlining (2.6): `DEBUG_LOG` in [debug_log.h](../include/debug_log.h)
stands in about 210 places, and the function that loads sound samples needs it. The constructors `Stage::Stage` and
`Car::Car` must not have it: they would exceed the inlining limit (log 324, 325, 347).

### Toolchain

The Rich header of the executable lists the tools that made its objects:

| Objects | Tool | What it is |
|---|---|---|
| 157 C++, 4 C | compiler 12.00.8966 | **Visual C++ 6 SP5: the game** |
| 153 C, 20 C++, 35 assembler | 12.00.8047, MASM 6.13 | the static runtime library (LIBCMT) |
| 1 C, 14 C++ | 12.00.8168 | VC6 without service pack: a prebuilt library |
| 1 C | 12.00.8943 | SP4 Processor Pack: one object |
| 16, 1 and 3 | implib 7.00.9210, VS2002 | libraries of the DirectX 8 SDK |
| - | link 6.00.8447 | the linker of SP5 |

To set up `toolchain/` (not in the repository):

- Copy Visual C++ 6 Professional and lay the English files of SP5 on top. Give all files lower-case names.
- The code generator of SP5 is hidden on its disc as `enu/os/system/msvcep.dll`. Install it as `c2.dll` in `vc98/bin`;
  its version must be **12.0.8966**.
- Some headers are stored under 8.3 names. They need their long names: `algorithm`, `exception`, `functional`,
  `stdexcept`, `streambuf`, `strstream` and a few SDK files. The list is in `SETUP/VS98PRO.INF` on the disc.
- Right versions: cl 12.00.8804 (driver), c1 8867, c1xx 8964, c2 8966, link 6.00.8447. Our objects then carry the same
  compiler id as the game's.
- The tools run under Wine in a distrobox container named `rt-vc6`, with the Wine prefix
  `~/.local/share/wineprefixes/rt-vc6`. [tools/vc6.sh](../tools/vc6.sh) calls them: `tools/vc6.sh cl /c /O2 foo.c`. It
  works from the host and from inside the container.

### Flags

| What | Flags |
|---|---|
| All game code | `/nologo /c /O2 /Oa /G6 /W3` |
| C++ also | `/GX` (exceptions), run-time type information off |
| Precompiled header | the original used `/Yc` and `/Yu`; match.py does the same per file |
| Link | static runtime (LIBCMT), `/OPT:REF,ICF`; see [linking.md](linking.md) |

- `/Oa` (assume no aliasing) is certain: without it hundreds of exact functions are lost.
- The precompiled header is certain too. Only with `/Yu` are uninitialised variables laid out from last to first, as
  in the original; without it their order follows a hash of their names (linking.md).
- No per-file flags, no other compiler build. Both were searched thoroughly (sections "Global-cause audit" and
  "Compiler-build and renderer-DLL witness check" of the log). Do not search again.

### Daily commands

| Command | What it does |
|---|---|
| `python3 -I tools/match.py [--quiet] [--changed] [files]` | compile and compare every marked function |
| `python3 -I tools/ci.py` | the checks that need no compiler, among them the links in the documents |
| `RT_EXTRA_FLAGS=/DRT_LAYOUT_CHECKS python3 -I tools/match.py` | also check the offsets of class members |

The markers are `// FUNCTION: RALLYTROPHY 0x...` for an exact function and `// NONMATCHING: RALLYTROPHY 0x...` for one
that is not. All tools are described in [tools/README.md](../tools/README.md). The rules for the source are in
[AGENTS.md](../AGENTS.md).

### Division into objects

- Every C++ object of the game ends with a small guard for `std::ctype<wchar_t>::id`, because each one includes the
  stream headers. There are 157 guards, as many as the Rich header has C++ objects. So the borders between the source
  files are known. [units.csv](units.csv) lists each unit with its range, file and evidence (log 171, 172, 343).
- The C objects have no guard. They are public code (MD5, GameSpy key code) and one small import library member; their
  borders are less certain.
- The units from 0x4a4c20 on were linked from a static library, `engine.lib` in our link; the name is ours
  (linking.md).
- "Function A stands between functions of file B" is **not** proof that they share a file: inline and template
  functions are placed elsewhere. Check for a guard between them first: [tools/tu/](../tools/tu/README.md).

### Names

The executable has no debug information and no source paths. **No name in this repository is the original's**, except
names visible in strings, in the DLL interface, or in the libraries. The evidence for our choices is in tables:

| Table | Contents |
|---|---|
| [file_names.csv](file_names.csv) | old and new file names (`unk_40c790.cpp` became `stage.cpp`) |
| [names.csv](names.csv) | functions and variables that had a `FUN_` or `DAT_` name |
| [fields.csv](fields.csv) | class members |
| [globals.csv](globals.csv) | address, name and type of globals. A new global needs a row here, or the relocation check loses its address |

A file still called `unk_...` holds little more than its guard. A member still called `unk...` has no known meaning.

### Assembly

39 functions contain inline assembly that the original's authors wrote themselves (x87 matrix code, `fistp`, `rdtsc`).
It stays, tagged `// asm-kept:` with the evidence. Signs of such code: a frame with `push ecx; mov [ebp-4],ecx`,
`dec`/`jne` loops, use of the x87 stack no compiler produces (log 155 to 158). Do not add other assembly.

## 2. How Visual C++ 6 decides things

Most rules here were read in the code generator and checked with traces. They replace the empirical rules of the older
log sections (before iteration 300), which often were right for one function only.
[tools/c2trace](../tools/c2trace/README.md) shows each decision for a real file.

The order of work in the compiler helps to understand the rest:

1. The front end (c1xx) writes an intermediate form and counts the nodes of each function.
2. The code generator (c2) expands inline functions. Symbols get numbers when they are first mentioned.
3. Shared expressions get temporaries; operands of `+` and `*` are sorted; loops are optimised.
4. x87 values get stack positions, integer values get registers, the rest gets stack slots.
5. Jumps are cleaned up, common ends merged, short ends copied.
6. Instructions are scheduled.

A change early in this list moves everything behind it. A difference in step 6 is often caused in step 2.

### 2.1 Operand order

**The sort [T].** The operands of a commutative operation are sorted by a 32-bit key. The larger key comes first
(0x1070f584, key at 0x1070da9a). Writing `b * a` for `a * b` therefore changes nothing by itself.

| Bits of the key | Meaning |
|---|---|
| 24 to 31 | depth of the expression |
| 16 to 23 | number of nodes (constants count 0) |
| 0 to 15 | hash of the operand |

The hash decides between operands of equal shape:

| Operand | Hash | Wraps at |
|---|---|---|
| shared-expression temporary number n | `n << 6` | 1024 |
| other symbol number n | `(n & 0x7ff) << 5`, xor the high bits | 2048 |
| memory read | displacement, type, and `key(base) << 8` | the base counts only by its lowest bits |

A symbol with a single definition uses the hash of the expression that defines it. [key.py](../tools/c2trace/key.py)
computes keys. Example: `SlotMenu::Frame` 0x44ed90 and the `ColModel` constructor 0x419f30. Log 300, 302, 313, 344.

**So the numbers matter [T].** Symbols are numbered at their first mention:

- The right side of an assignment comes before the left side.
- A named local takes one number, a local with a constructor two, each used field of a local structure one.
- Names that are never used take none in the code generator.
- Inlined call: `this` first, then the parameters from last to first. A parameter replaced by its argument gives its
  number back.
- Shared expressions get one number per different expression, in the order of the code. Copies come last.
- All numbers come in blocks of 32 from one counter, so one more symbol can move all later ones by 32, or none.

Example: `CarBody::ResolveContacts` 0x41fc60. Log 313, fourth part.

**Amount of code [T].** Because the numbers wrap, a swapped pair can mean that the code *in front of it* is too short
or too long, not that its own statement is wrong. `skip.txt` and `size.txt` of c2trace test this. It is a diagnosis;
never add dummies. Example: `TrackSelectMenu::LoadRallyData` 0x442b20, `Car::LoadDriver` 0x455070. Log 344 (the second
section of that number).

**What does move an operand:**

| Source form | Effect | Example | Log |
|---|---|---|---|
| member function instead of free helper on a vector | y and z are numbered later. Wrong order in y and z with x right points here | `RainEffect::Update` 0x473470 | 335 |
| empty constructor or destructor on a small value class | no code, but its temporaries are numbered | `ReflectionUpdater::Update` 0x4b9d30 | 354 |
| parentheses around a float expression with an operator in it | one more temporary number; no instruction | - | 339 |
| a named local more or less | moves the numbers behind it | `Stage::AddPoint` 0x4149d0 | 360 |
| `v *= 1.0f / v.Length()` instead of three products | the original's form for normalising | `TriCollector::Cast` 0x418b90 | 360 |

**Which operand is loaded on the x87 stack [T].** After the sort there is a second decision (0x10762fc3):

- If the first operand is *memory* (member, pointer, array element) and the second is a named local or a value, they
  are swapped.
- Then the first operand is loaded and the other one is the memory operand of `fmul` or `fadd`.
- So `member * local` loads the local. The member is loaded first only if both are memory, or if the member is a
  *value*: returned by an inline accessor, or converted.

Example: `AIDriver::UpdateLookAheadTarget` 0x49d970, which reads the width through an accessor. Log 305.

**Sums of three terms.** The compiler does not keep the grouping you write in all cases, and our byte check can hide a
different grouping behind an equal length. Use [x87check.py](../tools/x87check.py). Example: `ParallelShadow::Prepare`
0x470940. Log 279, 280, 317.

**Addresses `[a+b]` [T].** The base is the first operand of the add after the same sort (0x1072930f). How the address
is written in C++ does not matter by itself. Log 300.

### 2.2 The x87 stack

- **Expression values stay on the stack [R].** At eight levels the deepest one is stored.
- **A local used once disappears [T].** If its stored value is used directly once, it is forwarded into the use.
  `u = a * b; u *= c;` is the same as `u = a * b * c`. It leaves an entry that counts in the scheduling window (2.5).
- **Other float locals compete for the stack** by the same priority as integers for registers. One stays on the stack
  only if its life nests with those already there: last in, first out [T]. Otherwise it lives in memory.
- **A value across a call** is stored and loaded again [R].
- **A dead local is popped at the end of the full expression [T],** at the first instruction that leaves no expression
  value on the stack (387 of 390 cases). An earlier pop in the original means that a statement ended there.
- **Pop forms [T].** Both operands on the stack: `faddp`, `fmulp`. Only the second one: `fsub` becomes `fsubr`, `fdiv`
  becomes `fdivr`.
- **`v.x *= (k = expr);`** and then `v.y = v.y * k` gives the shape "store and keep" [O]. Log 293.
- **A float returned through two inline levels** is copied with `fld`/`fstp`, through one level with an integer move
  [O]. Example: `ViewManager::UpdatePose` 0x456b10. Log 307.

Example for all of these: `AIDriver::UpdateLookAheadTarget` 0x49d970 and `AIDriver::CanOvertake` 0x49f1f0. Log 305,
333.

### 2.3 Floats and constants

- A cast to `int` calls `__ftol`. An inline `fistp` comes from the original's own `FloatToInt` assembly.
- `x / 1000.0f` and `x * 0.001f` are different code.
- A comparison of floats with integer instructions is a comparison of their bits in the source:
  `*(int*)&a <= *(int*)&b`.
- An 8-byte memory operand means a `double` constant.
- Any `__asm` in a function forces an `ebp` frame and gives its operands a place in memory.
- Float literals are shared between objects; named constants are not. A string literal lies in `.data`, a
  `const char x[]` in `.rdata` (linking.md).
- **Literal or named constant [T].** In a function with inline assembly, a named float constant lowers the counted
  references of the assembly's operands from 3 to 2. That moves stack slots. Literals: `SnowFall::InitParticles`
  0x475030, `ControllerInput::Poll` 0x496b30. Named: `BitmapOps::Resize` 0x4ac920. Before you name a constant, check
  that the original loads it from memory at every use. Log 302, 305, 306.
- The game sets the FPU to 24-bit precision. This matters when you run code, not when you compare it:
  [determinism.md](../docs/behaviour/determinism.md).

### 2.4 Registers

Two mechanisms exist. Find out first which one your difference belongs to.

**Values that live across blocks ("webs") [T].**

- They are coloured in order of priority. Each block of the function adds or takes away: - block where the web is
  used: `+ freq * n * weight of its references` - block it only lives through: `- freq * n` - `n` is the number of
  different webs used in the block; `freq` doubles with each loop level.
- A normal reference weighs 2. A constant that could be an immediate weighs 0, or 1 if the other operand is memory.
- Equal priority: the web defined later comes first [R]. Still equal: the higher web *number* comes first [T]. Numbers
  of freed webs are reused, last freed first.
- A web takes the cheapest register. On a tie: `eax, ecx, edx, esi, edi, ebx, ebp`. A copy to or from a coloured web
  is a preference; taking a register that another web prefers costs.
- A web with fewer than two references and a small weight is dropped and read from memory [R].

Example: `Stage::NearestResetPoint` 0x414dc0 (one declaration moved into the guarded block), `Game::RunArcade`
0x433bc0. Log 302, 303, 329.

**Values inside one block [T].**

- A copy into a fixed register is taken as a hint. Otherwise `eax`, `ecx`, `edx` are given out in turn.
- The turn starts at `eax` once per function, not per block. One pick more or less shifts all later ones.
- A member read inside an expression takes a turn. A member read through an **inline accessor** is a web of its own
  and takes none.

Example: `RaceSession::RaceLoop` 0x493650. Log 302, 320, 359.

**Splitting.**

- A web that finds no register is split by regions of the flow graph. The form of an exit (`return x;` or a jump to a
  common end) can so change registers in an earlier loop. Example: `LobbyScreen::Draw` 0x43b1d0. Log 321.
- Functions with fewer than 100 blocks follow another rule than larger ones (0x107223d5). Log 355.
- `continue` and the nested form place a web's split differently. Example: `TriCollector::Cast` 0x418b90,
  `TraceNodeSweep` 0x4bb3a0. Log 307.
- Constants are kept in 64 buckets by value or symbol number modulo 64 (0x10727f41). This causes the ties of 2.11.

**Loops [T].** Log 306; [loopcheck.py](../tools/c2trace/loopcheck.py) replays the rules.

- Expressions moved out of a loop go to the end of the block before it, in the order the source evaluates them.
- Pointers the compiler makes from an index start behind all of them.
- At the loop's end the pointer created last is stepped first. That is the one that comes first in the source.
- Counting down to zero happens only if the counter has no other use.
- Two stepped values with the same step become one.
- A pointer stepped by hand next to the counter gets one pointer per field; `base + i` does not. An inline helper with
  a reference parameter per field gives a pointer per field. Example: `WindowRain::WindowRain` 0x4766d0. Log 308, 311.
- If the original works out an address from its indices again at each use, write the indexed expression at each use.
  Example: `RecordTable::InsertRallyRecord` 0x490310.

### 2.5 Instruction scheduling

[schedsim.py](../tools/c2trace/schedsim.py) replays the scheduler (3,833 of 3,834 regions). Log 304.

- **Window [T].** At most 81 entries are scheduled together. Entries without code count too: copies of x87 values,
  exception-state markers, `fxch`. So a spelling that adds no instruction can move every later window.
- **Barriers [T].** Nothing moves across a call or an exception-state marker.
- **Priority [T].** `(height + number of dependents) * 1024`, plus 32768 if the instruction reads memory, plus 2^23 if
  it feeds the closing jump. Height is the longest chain of delays below it. Ties: the earlier instruction first.
- **Per cycle [T].** Up to three instructions, but only one integer or memory instruction and one x87 instruction.
- **x87 instructions never pass each other [T].** An `fadd` in another place is a difference in an earlier step.

| Delay | Instructions |
|---|---|
| 1 | most integer instructions, `fld`, `fst`, `fxch` |
| 3 | `fadd`, `fsub`, `fmul`, `fild`, `movzx`, `movsx` |
| 10 | `imul` |
| 39 / 70 | `fdiv` / `fsqrt` |

**Aliasing despite `/Oa` [T].** Two accesses through *pointers or references* with the same offset inside the
pointed-to object are kept in order. A full member path (`this->a.b`) is not affected. Each such dependency raises the
priority of the earlier store. So these decide the order of stores:

- a setter with a reference parameter, or an assignment written out: `SoundSystem::Update` 0x499f80 (log 306, 307)
- the order of helper calls, such as identity before zero: `CarRain::CarRain` 0x46d830, `Car::PlaceAt` 0x45cc30 (log
  309)
- whole-object assignment: a block of stores in strict order usually is one (log 320)

**Constructed locals.** A marker between two locals is a barrier. Declare locals with constructors together to remove
it. Example: `BoxesOverlap` 0x4ad1d0 (log 304), `StageSign::Step` 0x40a850 (log 336).

A scheduling idea is only disproved if you tested it with the right window position (log 336).

### 2.6 Inlining

[inlsim.py](../tools/c2trace/inlsim.py) replays the decisions (248 of 251 functions);
[plan.py](../tools/c2trace/plan.py) helps with large functions. Log 303.

**The rule [T].**

1. Each function has a size in nodes, counted by the front end.
2. The budget of a function is twice its size, at least 1,000 and at most 35,000.
3. Call sites are judged in the order of the code. The sites inside an expanded body come directly after it.
4. A body of 40 nodes or less is always expanded and costs nothing.
5. A larger body is expanded if its size fits in the budget that is left. It is then subtracted.
6. An expanded body gets as its own budget: what is left, divided by the number of sites left. The **last** site gets
   the most.
7. Nesting deeper than 8 is a call. If the running total exceeds 35,000, everything after it is a call [R].
8. `__forceinline` skips the budget and is free.

**Never expanded:** functions with variable arguments, bodies with `try`, bodies that need exception states in a
caller without any. `operator+` that returns a `std::string` is charged but stays a call. A plain `static` function is
not expanded without `inline`.

| Measured size | Nodes |
|---|---|
| empty function | 12 |
| `g = 1;` | 4 |
| call | 4, plus 2 per argument |
| `if (g) k = 1;` | 12 |
| braces round one statement, `!= 0` | 2 each |
| `for (int i = 0; i < g; ++i) k = 1;` | 28 |
| read of a member instead of a global | 2 more |

**What follows from it:**

- Accessors and setters are call sites. Adding or removing them changes the share of every nested call. Containers of
  the real library often work only when the accessors around them exist. Example: `LobbyScreen::Draw` 0x43b1d0. Log
  321, 340.
- A call that should be expanded (or the reverse) is a question of size: compute the range that gives the original's
  calls, then look for natural code of that size. Example: `VidImage::LoadTga` 0x4abf30, `Stage::Stage` 0x40c9b0,
  `Car::Car` 0x45e480 (near the limit of 35,000). Log 303, 325, 347.
- `#pragma inline_depth` and `auto_inline` do not help (log 303, 360).

These older ideas are wrong: the budget is spent from the end backwards; there is a fixed number of expansions; dummy
calls as ballast are needed.

### 2.7 Stack slots

**Order of the locals [T].** Candidates are sorted by size (small first), then by number of references (many first).
On a tie, the local that reached the count first wins. References are counted after shared expressions are removed.

**Packing [T].** Each local in that order takes the first place that is free while it lives:

1. the stack place of a parameter that is no longer used, in ascending order
2. an existing slot, from the last one created back to the first, if the slot is at least half as large as the local
3. a new slot

With an `ebp` frame the first slot has the highest address, with an `esp` frame the lowest. In frames above 0x80 bytes
the slots are then sorted by references divided by size. Example: `Car::Car` 0x45e480, which needed the right size of
one array. Log 302, 324, 325.

- **One variable or two?** Which uses share *one* local decides the slots. Try to merge or split locals before
  anything else. Example: `MeshSet::Load` 0x401cf0 (one `node`), `WrappedGlyphFont::PrintWide` 0x4a97f0 (one `pen`).
  Log 323, 333.
- **Inline assembly** counts every local in scope once more. A brace scope that ends before the assembly changes that.
  Example: `CarBody::ResolveContacts` 0x41fc60. Log 312.
- **An object that is declared and never used** has no slot, but the unwind table shows an offset for it. That offset
  depends on the sizes of the named locals and, within a block, on a hash of their **names** [T].
  [localslots.py](../tools/localslots.py) computes it. Example: `CarBody::Collide` 0x41ca70. Log 328. Names of locals
  that are used have no effect.
- A frame 4 to 8 bytes too large often is a temporary with a constructor that the original does not have, or the
  reverse [O].

[slotmap.py](../tools/slotmap.py) shows the slots of both sides.

### 2.8 Jumps, common ends and epilogues

Log 304, in the section on jump cleanup. Example: `std::operator+` 0x408fd0.

- **Merging [T].** Two jumps to the same label whose code before the jump is equal are merged if the equal part is
  **more than 20 bytes**, or if it is a whole block. The comparison includes the registers.
- **Copying [T].** A `jmp` to code that ends with a return or jump within **20 bytes** is replaced by a copy of that
  code. This gives the repeated epilogues. Conditional jumps never get a copy.
- **The function in front matters [T].** Both limits use an estimate of the length that depends on the frame kind of
  the *previous* function in the object (`ebp` or `esp`). It only matters for a block of 20 or 21 bytes. This explains
  the "naked predecessor" of older sections.
- **Jump threading [T].** A jump goes past a test whose result is already known, if the test is the first real
  instruction at the target. A member read or a pointer local in front of the test prevents it. Example:
  `Stage::LoadEffect` 0x410720. Log 310, third part.
- `if (a && b)` and two nested `if` differ by a block border. Example: `NetRace::ServiceNetwork` 0x4831c0. Log 361.
- `if (caps & 4) x = 1; else x = 0;` is not the same as `(caps >> 2) & 1`. Example:
  `GraphicsMenu::ApplyDetailSettings` 0x42a210. Log 332.
- The cases of a `switch` come out in the order of the source.

### 2.9 Exceptions: states and unwind tables

match.py does not compare the unwind tables. [ehcheck.py](../tools/ehcheck.py) does; [ehmap.py](../tools/ehmap.py)
prints the table of an original function.

- Every constructed object with a destructor gets one entry, in the order of construction. An empty destructor counts.
  Plain structures have none.
- The state is stored only if a call that can throw follows. Several constructions without a call between them share
  one store.
- A callee whose body was compiled **earlier in the same object** and cannot throw is known as such: no store in front
  of it. If the original has a frame or a store and ours has none, look at the order of the functions. Example:
  `file_error` constructor 0x409390 (section "Emission order").
- A class passed by value is entry 0 of the *called* function.
- `V h = a + b;` builds the result in place. `V h; h = a + b;` does not, and has another entry.
- A dead `mov [esp], 0` at the start belongs to a function that returns a class with a destructor by value.
- An entry with parent -1 and no cleanup comes from code that can never run. Example: `Config::Validate` 0x4079c0. Log
  337, 355.
- The bytes can be right and the unwind table wrong. Run ehcheck after every change in a function with objects.
  Example: `AIDriver::UpdateLookAheadTarget` 0x49d970. Log 362.
- A local class must not have the name of a real class: the linker then takes one destructor for both. Log 332.

### 2.10 Order in an object and in the program

Order of the functions in one object [O, checked by linking]:

1. normal functions, in the order of their definitions
2. directly behind the first function that needs them: implicit members, and inline functions of classes outside the
   precompiled header
3. members of templates
4. the `ctype<wchar_t>::id` guard
5. inline members from the precompiled header that were not expanded

- The linker folds equal functions into one, in three separate groups: inline and template, public, static. So several
  empty functions remain: 0x402c90 (inline), 0x48e660 (public), `TraceAxisGuid` 0x495640 (static). Log 355.
- Initialised variables lie in the order of their definitions, string literals behind them. A variable set to 0 goes
  to `.bss`.
- The order of static initialisers is the order of the objects. There are 265.
- A normal link has 2,060 functions in the original's order. What remains is in [linking.md](linking.md).

### 2.11 Ties by symbol count

A few functions change by some bytes when the number of declarations in front of them changes. The pattern repeats
after 64 [T]. The cause is the table of constants with 64 buckets (2.4). Log 199, 308.

| Function | State at the last measurement (log 357, 360) |
|---|---|
| `Stage::LoadConfig` 0x411600 | exact at two of 64 positions, so it breaks easily |
| `SetupDlgProc` 0x4a2440 | exact at most positions |
| `SnowFall::SnowFall` 0x474c50, `Car::Car` 0x45e480 | exact at all 64, but they were sensitive in earlier states |

- **What counts:** every declaration: externs, types, enumerators, class members, prototypes with their parameters.
  What does not: `#define`, comments, a repeated `extern`, names and their length.
- **When a header change breaks one of them,** measure first: add k = 0 to 63 lines `extern int` behind the last
  include in a scratch copy, and note the values of k that are exact. Then remove or move real declarations worth that
  number: unused classes ([unused.py](../tools/unused.py)), private things in public headers, needless includes.
- **Never** commit dummy declarations.
- This is not a general tool. Do not try it on a function that is not known to be sensitive.

### 2.12 Templates and containers

- The original uses the `std::string`, `std::vector`, `std::deque` and `std::queue` of VC6. A class of ours that
  imitates one is nearly always wrong. Its presence usually means that accessors are missing (2.6). Log 321, 324, 340.
- A loop that reads a vector's first pointer again on every pass is `v[i]` on the real container.
- A `vector` with `push_back` in the original: look at which nested functions are calls and compute the share with
  inlsim. Example: `TriCollector` (log 324, second part).
- The engine has containers of its own (`Array`, `List`). Its lists free their nodes in the destructor.
- `Vec3` has an empty destructor in the original; the unwind tables prove it (log 229). So do `MatrixRow` and others
  (log 354).
- Copying: `a = b` for a whole vector, three assignments, and a copy constructor are three different results. Decide
  it for each place.

## 3. A function that does not match

### 3.1 What to try, in this order

**1. Look at the facts.**

| Question | Tool |
|---|---|
| Same size? Same `ret N`? What differs? | [insdiff.py](../tools/insdiff.py) with `--resolve`; `match.py` |
| Same constants and offsets? | [numdiff.py](../tools/numdiff.py) |
| Same calls in the same order? | [calls.py](../tools/calls.py) |
| Same constructed objects? | [ehmap.py](../tools/ehmap.py) |
| Same float operations? | [x87check.py](../tools/x87check.py) |

A wrong number of calls comes first; registers and order come last. A shifted jump makes many lines differ, so do not
trust the raw line count alone.

**2. Use the real types.** Replace casts, raw offsets, local copies of a class ("views") and stand-in types by the
real class. This alone made `Stage::FillCells` 0x40f390 (log 318) and `Car::LoadTextures` 0x463940 (log 334) exact.

**3. Find the nearest exact relative.** The authors copied their own code. [twins.py](../tools/twins.py) finds similar
functions, [idiom.py](../tools/idiom.py) finds a given instruction pattern. Take over the *structure*. Example:
`SelectSavedDevice` 0x4a2270 got its form from `SetupDlgProc` 0x4a2440 (log 334).

**4. Remove what we invented.** Locals that cache a member, helpers used once, `volatile`, copies through `int`:
remove them **before** you work out what the compiler would need. Two inventions can each look necessary only because
the other one is there. If three lines do the same thing in x, y and z, write them the same way. Log 328, 333, 357,
360.

**5. Write vector code on whole vectors.** Operators and members of `Vec3` and `SceneTransform`, rows of a matrix
assigned whole, `v *= 1.0f / v.Length()`.

**6. Add missing accessors and setters, all together.** One alone on a wrong base says little. `CarInput::Update`
0x458b30 was 6 bytes off with one accessor, and exact with all of them (log 361). See also log 320.

**7. Use the real containers,** then compute the inlining again (2.6).

**8. Check the flow.** Early `return` or common end, `continue` or nested `if`, one variable or two, declaration
inside or outside a block.

**9. Try an empty constructor or destructor** on small value classes, if only the order of terms differs (2.1).

**10. Trace.** With [tools/c2trace](../tools/c2trace/README.md):

- find the *first* decision that differs, and which rule makes it
- write down the condition: "this web needs a priority above 69"
- make **one** limited set of variants aimed at that condition and test it
- if nothing meets it, write the condition above the function and stop

**11. Ask 1.00.** If the same source gives the 1.00 code of the function too, except for the same bytes, the structure
is right.

### 3.2 What has proved useless

| Attempt | Why |
|---|---|
| other flags, other compiler builds | searched completely; there is no hidden switch |
| swapping `a * b` | the compiler sorts (2.1) |
| renaming locals or functions | no effect, except on unused objects (2.7) |
| the permuter ([permute.py](../tools/permute.py)) on a near miss | about 1,300 compiles on six near misses moved nothing; it helps only when the structure is right |
| dummy locals, dummy calls, `volatile` | can reach the bytes, but explain nothing and hide the cause |
| dead log calls of 1.00 as a general cure | they mattered in few functions and are wrong in the two largest constructors (section 1) |
| more variants of a form that has failed | without a condition from a trace they repeat the same result |
| changing the symbol count | works only for the functions in 2.11 |
| macros instead of inline functions | parentheses count, but the idea did not hold (log 339) |

If you accept a steered spelling, tag it `// fakematch:` with the measured difference of the plain form. AGENTS.md has
the rules.

### 3.3 Checks that equal bytes do not cover

match.py masks addresses and does not look outside the function. Run these too:

| What can be wrong | Check |
|---|---|
| a call or global with the wrong target | [reloccheck.py](../tools/reloccheck.py), [relocset.py](../tools/relocset.py) |
| unwind table and cleanup code | `ehcheck.py`, with `--nonmatching` for the others |
| order and grouping of float operations | `x87check.py --exact` |
| vtables, initialisers, data, folded functions | [linkcheck.py](../tools/linkcheck.py), [link.py](../tools/link.py) |
| methods declared on the wrong class | [phantoms.py](../tools/phantoms.py) |
| offsets of members | match.py with `/DRT_LAYOUT_CHECKS` |
| whether the linked program works | [playtest.py](../tools/playtest.py) |

Known gaps:

- A name that is wrong at **every** place passes reloccheck. That is how a wrong library function stayed unseen (log
  320, fourth part).
- x87check can miss a different grouping of three terms (log 345).
- `insdiff --norm` hides stack offsets, so equal output there does not mean equal bytes.

## 4. The two open items

### 4.1 Stage::InitEnvironment 0x4137c0

`src/stage.cpp`. 6 of 2,914 bytes differ. The full list of attempts is in the comment above the function; log 344,
345, 348 and 355 have the analysis.

**The difference.** Two "glow" sprites are filled near the end of the function. The constants 0xb (`materialSources`)
and 1 (`fogColorMode`) are held in registers. The original has 0xb in `edx` and 1 in `ecx`; ours has them the other
way round. Everything else is equal.

**What is known:**

- As far as tested the structure is right, but equal code can hide another form: the ring digits were one (log, 2026-12-31). The function was written a second time from the machine code only, and came out with the
  same 6 bytes (log 345).
- The 1.00 build (0x411f00) has the same registers as 1.01. Our source with the 1.00 form of `Config::Load` gives the
  1.00 code, except for these bytes.
- The three constants -1, 0xb and 1 have the same priority (18). So their web numbers decide. These come from webs
  freed by an earlier region split, and 1 always gets a lower number than 0xb.
- It is **not** the symbol count and not the amount of code in front (log 344).
- The inlining gives the original's calls only in a range of a few nodes. Compute it with inlsim.py for each new form
  (log 342, 344).

**The best lead** (log 348): set `surfaceId = -1` directly behind `materialSources`. As it stands this is 57 bytes
off. But the result is *exactly* the original as soon as the web of the new `Sky` object (priority 66) is coloured
before that of the constant 2 (priority 69). A patched compiler showed it. The source must therefore have one of
these, with no change in the instructions:

- one more web in the block of `sky->direction = ...`
- two more webs in the block of the `SetBase` call
- three more uses between the skid sprite and the first particle sprite

The patch is
[initenvironment_348_surfaceid_after_sources.patch](leads/initenvironment_348_surfaceid_after_sources.patch). The
other leads are in [leads/](leads/README.md).

**Why the lead is stuck** (log 364): names, setters and helpers that leave the instructions alone can add a web only for
the result of a call. That brings the constant 2 from 69 down to 68, and 66 is needed. Empty blocks, constant
conditions and one-trip loops are gone before the colouring and add nothing. `surfaceId` has to stand behind
`materialSources`, but not necessarily directly behind it. So the source would need a difference in structure, or the
lead is a coincidence.

**Tried without success:** every order of the glow fields (3,360), one helper for both sprites, setters for the
integers, colour members as classes with constructors, accessors on `Stage`, `Sky`, `Sprite` and `Vec3` (75 forms and
440 pairs), all forms of the ring loop and its digits, locals and references for every pointer involved, real strings.

**Reviewed again on 2026-12-31** with the aim of refuting the points above: nothing was refuted and no form was found. On the lead's order a tie
of the constant 2 and `Sky` is enough (2 at most 66, or `Sky` at least 69). See the last section of the log.

**A second test for new forms** (log, 2026-12-31): the same text with the two-argument `Config::Load` has to give the 1.00 code too. The present text does, except
for the size of SnowFall and the same registers. That puts the body at 1893 to 1896 inline nodes.

**Reopen it only with new evidence,** such as a relative of this code in another function, or a new rule about webs.

### 4.2 Unwind table of Game::CreateTextRenderers 0x430cf0

`src/game.cpp`. The code is exact. The unwind table of the original has 11 states, ours has 5. ehcheck reports it as
its one definite finding. Log 337 and 355.

**What is known:**

- States 0 to 4 are the `operator delete` of the five `new` in the function. We have them.
- States 5 to 10 have parent -1 and no cleanup. No instruction refers to them.
- The 1.00 build (0x42ee90) has the same code with 5 states. So the six were added for 1.01. That patch also replaced
  the font archive, so the font code was being worked on.
- Only code that can never run leaves such states: under a constant condition, behind a `return`, in a loop with no
  passes. Six dead `new` would do it.
- The six entries take 48 bytes in `.rdata` (at 0x4e7a98). A byte-identical link needs them.

**Tried:** about 80 forms with empty constructors, destructors and temporaries. They give a state with a cleanup, or
none. An empty `try` also leaves states, but three dead `try` blocks do not agree with the frame slot of the cleanups.

**Why it stays open:** the text of dead code is not in the executable. Any text we write would be invented, so we did
not write one.

## 5. Quirks of the original

The behaviour is described in [docs/behaviour](../docs/behaviour/README.md); the full list of oddities is
[quirks.md](../docs/behaviour/quirks.md). **Keep them.** A "fix" changes the bytes. Those that most often surprise
someone who reads the source:

| Quirk | Where |
|---|---|
| Vector times matrix multiplies by the stack words at the *address* of the matrix pointer, not by the matrix | `scene_transform.cpp`, used by `ai_obstacles.cpp` |
| Variables used without a value | `ai_obstacles.cpp` |
| Replay: between samples the handbrake is taken from the brake value | `rec_pool.cpp` |
| Changing the renderer frees the wrong DLL | `RenderPluginLoader::SelectDevice` 0x4bbff0 |
| A limit for the aligning torque is compared with a member that nothing writes | `car_animation.cpp` |
| `AIDriver::unk98` is always 0, so two terms do nothing | `ai_driver.cpp` |
| No bounds check on the 256 contacts of a collision | `car_body.cpp` |

**Folded functions.** The linker kept one copy of equal functions. An address can therefore stand for many functions,
and a call to it can look absurd:

| Address | Stands for |
|---|---|
| 0x402c90 | all empty inline functions, among them the destructor of `Vec3` |
| 0x48e660 | empty public functions, among them `RaceMode::Lock` |
| 0x4b8580 | destructors of `Array` for pointer types |

**Dead code and data.** Some of it is still visible: unused locals such as `Vec3 v` in `CarBody::Collide` (only in the
unwind table), globals that are written and never read, tables of an editor for pace notes (0x500ea0 to 0x5012cf),
constants of functions that the linker dropped. Keep them with a short comment. They are needed for the data to be
equal.

## 6. Finding things in the log

[NOTES-log.md](NOTES-log.md) is the working diary of this project, unchanged. **References such as "NOTES iteration
300", "NOTES 339" or "log 300" in the source, in the tools and in other documents mean the sections of NOTES-log.md**
whose heading starts with "Iteration 300" or "Iteration 339". A reference to a heading in quotes, such as "Emission
order", means the log too.

How it is ordered:

- It starts with general sections: toolchain, layout, landmarks, and studies with a date in the heading (November
  2026).
- Then come the iterations in ascending order, from the first ones of the overnight loop to 363. Some have several
  sections ("first part", "second part") or two with the same number.
- **Later sections correct earlier ones.** Before you rely on a statement, search the address or the topic further
  down.
- Up to iteration 299 the rules are empirical. From 300 on they are read from the compiler.
- Names change. Many functions are `FUN_...` and files `unk_...` in it. Search by address. File names:
  [file_names.csv](file_names.csv).
- Lead files the log mentions, and old lines in `#if 0`, are often gone from the tree.
  [leads/README.md](leads/README.md) names the commit that has them.

Useful searches:

    grep -n '^## ' analysis/NOTES-log.md          # all headings
    grep -n -i '49d970' analysis/NOTES-log.md     # everything about one function
    grep -n 'RULE' analysis/NOTES-log.md          # rules as they were found

The attempts on a single function are in `analysis/history/`, one file per source file. The older archive is
[NOTES-archive.md](NOTES-archive.md).

| Topic | Sections of the log |
|---|---|
| **Target and build** | |
| Rich header, SecuROM, toolchain | "Toolchain (from the Rich header)", "SecuROM", "Build and matching environment" |
| Map of the code, library functions | "Code layout (`.text`)", "Landmarks" |
| Flags and compiler builds ruled out | "Global-cause audit (2026-11-17)", "Compiler-build and renderer-DLL witness check (2026-11-19)" |
| Precompiled header | "Emission order and ..." (first findings), 346 (the real one) |
| The original's own assembly | 155, 156, 157, 158 |
| Division into objects | 164 to 168 (partly withdrawn), 171, 172, 183, 343, 344 (first) |
| Linking the program | 338 third part, 339 third part, 342 third and sixth part, 355, 358; [linking.md](linking.md) |
| Data in the source | 339 fifth part, 342 ninth part, 343, 344 (first) |
| zlib | 342 fifth part |
| 1.00 as a witness | 324, 325 first part, 337 third part |
| Dead log calls of 1.00 (not a general rule) | "Rung 10, iteration 38" (a list item), 322 third part; limited by 324, 325, 347 |
| **Compiler** | |
| Operand order: the sort | 300, 301, 302 (expression numbering); before that 293 and 295 (replaced) |
| Symbol and temporary numbers | 302 (second), 313 fourth part |
| Numbers modulo 1024 and 2048 | 344 (second) |
| Member function or free helper | 335 second part |
| Parentheses, macros | 338 fourth part, 339 first part |
| Empty constructors and destructors | 229 (Vec3 destructor), 354 |
| x87 selection, stack, pops | 305 (x87 selection and stack pass) |
| Grouping of float sums | 279, 280, 317 third part |
| Named float constants | 302, 305 (named float constants), 306 (float-constant sweep), 339 third part |
| Register priority and choice | 302, 303 (global register colouring priority), 304 (first), 329 |
| Accessors and scratch registers | 320 third part, 359 |
| Region splits | 321 second and third part, 330, 336 third part, 355 |
| `continue` and web splits | 307 (last section) |
| Loops and induction variables | 306 (first), 308 (rain constructors), 311 |
| Scheduler | 304 (instruction scheduler), 305 (first), 327, 336 first part |
| Alias edges | 306 (alias edges), 307 (alias edges), 309 |
| Inline budget | 303 (first), 321 third part, 324, 336 third part, 347; "VC6 inline budget, measured" is replaced |
| Stack slots | 302, 312 fourth part, 323 first part, 324, 325 third part; `SLOTS.md` and iteration 130 are replaced |
| Slots of unused locals | 328 first part, 338 first part |
| Tail merging, epilogues, previous function | 304 (jump cleanup), 314 first part |
| Jump threading | 310 third part |
| Exceptions: states | "EH unwind states and frames (2026-11-16 study)", "Emission order and ...", 218, 219, 231, 332 third part |
| Order of functions, folding | 346, 355, 358 |
| Symbol-count ties | 171, 199, 232, 308 (LoadConfig's tie traced), 352, 354, 357, 358, 360 |
| **Types and names** | |
| `Vec3` and `ScenePoint` | 229, 230, 254, 289 |
| One `Stage`, `Car`, `Game`, `RenderDevice` | 207 to 217, 234, 241, 342 second part |
| Real `std::string` | 262, 340 first part, 341 second part |
| Real `std::vector` and `std::queue` | "Hand-written STL instances: use the real template", 323 fourth part, 324 second part, 358 |
| Look-alike types replaced | 356 |
| Methods on the wrong class | 221, 238, 239, 339 second part |
| Names of functions, members, files | 338 fifth part, 340 second part, 342 first and seventh part, 353 |
| **Work on the source** | |
| Steering removed, audits | 337 third part, 338 fourth part, 340 third part, 357, 359, 360, 361, 362, 363 |
| Removal of dead blocks and dated comments | "Cleanup (2026-12-27)" |
| **Open items** | |
| Stage::InitEnvironment | 252, 286, 305 (first), 316 third part, 329 to 331, 335 first part, 336 third part, 344 (second), 345, 348, 355 |
| Game::CreateTextRenderers | 337 first part, 355 |
