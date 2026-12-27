# c2trace: watch the VC6 back end compile a function

`proxy.c` is a stand-in `c2.dll` that loads the real one (`c2real.dll`), puts breakpoints on chosen back-end functions and
prints the function's instruction list each time one is reached. It does not change the generated code (checked: identical
disassembly with and without it). Everything it builds goes to `build/c2trace/`; the toolchain is not touched.

    tools/c2trace/trace.sh src/slot_menu.cpp build/c2trace/run 1070592f,1070448f,107281cd

Output: `@@ <hook address> <hook ordinal>`, then per instruction (last instruction first) `line address opcode: dst <- operands`.
An operand is `t`/`r` symbol`{number/storage type}`, `#const`, or `[.. B=base I=index]`; `~key` is its sort key.
A write watch (`WATCH_ADDR FROM_HOOK`) prints each writer of an address with its call stack; heap addresses repeat between runs
as long as the command and the source are the same.

Functions of c2.dll 12.0.8966 (image base 0x10700000) known so far:

| Address | What |
|---|---|
| 0x1070592f, 0x1070448f | start of global optimizer passes; the list is still in source form at the first one |
| 0x107130cb | shared-expression pass (creates the numbered temps) |
| 0x1070f584 / 0x1070f6ae | sort of commutative operands / its comparison (key at operand +0xc, larger first) |
| 0x1070da9a / 0x1070db59 | sort key / its low 16 bits (`key.py`) |
| 0x107079c3 | symbol pool: 32 symbols per block, number = DAT_1079bc4c++ |
| 0x1072930f, 0x1072ac94 | address-mode folding: base = first operand of the add, index = second |
| 0x10730ab7 and neighbours | color.c, register colouring (read: analysis/NOTES.md, section 2) |
| 0x10751ea0 | schedmd.c, scheduling (read: analysis/NOTES.md, section 2) |
| 0x10733b7b | stack.c, frame layout (read: analysis/NOTES.md, section 2) |

`DumpAll.java` is the headless Ghidra script that writes the decompilation (`c2.c`) and the function index.

`show.py` prints a trace compactly; `vscan.py` compiles a dictionary of source variants in parallel (about 0.2 s each) and scores
one function against the original executable.

## Added 2026-12-22 (iteration 302)

Extra hooks; always list `10733b7b` too, it gives the function:

- `1074b617,10733ce3`: stack-slot candidates (size, references, interference), then the slots with members and offsets (`@S`).
- `1073b176`: the scheduler's ready list per cycle in pick order (`@R`): priority, earliest cycle, input position.
- `10724985`: reloads put on block edges (`@L reload`). `107237f9,10724a85`: register webs created and freed (`@L new` / `free`).
  Since 2026-12-22 `@L` lines of constant webs also print the 64-bucket table key (`v` value or `s` symbol number, 0x10727f41).
- `107330fd`: global register choice (`@C`): web, priority, allowed registers with cost, predicted and chosen register.
- `1073c97c,1073cc74`: block-local scratch registers (`@T`): hint, rotor position, free registers, then the register taken.

Register numbers: 1 eax, 2 ecx, 3 edx, 4 ebx, 6 ebp, 7 esi, 8 edi. Let one trace finish building the proxy before starting others in
parallel. The rules read with these hooks are in analysis/NOTES-log.md, iteration 302.

c2 0x10707e22 numbers the shared-expression temps: one per distinct (opcode, type, operands), in block-walk order.

## Added 2026-12-22 (iteration 303)

Inline decisions (`@I`, one line per call site: callee, node count, budget, verdict), hooks
`107180fd,107181a8,107181e3,1071870d,10718765,10718890,10718bf5,10762258`. `inlsim.py OUT/c2t.out NAME` replays them;
with two numbers it lists the calls left for each caller node count in that range, which gives the count the original had.

Two files in OUT, read by the proxy when present: `globals.on` writes every c2 global at each function start (`gN.bin`), to compare what
the function before left behind; `poke.txt` (`NAME_PART ADDR VALUE`) sets a global there, as a causal test only.

- `10725b42`: colouring priority check (`@P`): the real priority, weight and reference count of each new web beside the values computed from
  the rule (4724 of 4726 webs equal in five files). `ok` / `BAD` starts the line. Formula: comment above `prio` in `proxy.c`.
  Also `@Q` lines (2026-12-22): one per counted reference of a web (weight, frequency, blocks), and one per reload (0x164) and spill (0x163).

## Added 2026-12-22 (iteration 304)

- `1071e1ed`, `1071e235`, `1070429b`, `10736945`: `@J` lines, one per tail merge, retargeted jump or copied block; jump operands print `->label`.
- The `@I FUNCTION` line shows `esp N`, the value of 0x107ac388 left by the function before.

## Scheduler hooks (iteration 304)

- `1073af90` (list scheduler, after rating): `@D` function and region, then one `@N` line per node: `ok` / `BAD` (real priority against the one
  computed by `graph()` in proxy.c), input position, line, op, priority, height, latency, unit, predecessors, successors as
  `>to:type:delay:computed delay:fold`, operands. Node 0 is the start, the last node the end.
- `1073b669`: `@K instr`, each instruction in the order picked.
- `schedsim.py c2t.out [NAME]` replays every region with the cycle model and compares it with the `@K` lines; with NAME it prints cycle, node and priority.
  Trace with `10733b7b,1073af90,1073b669`.
- Measured on 10 files: 33520 of 33606 priorities equal, 3833 of 3834 regions replayed exactly.

## x87 hooks (iteration 305)

- `@X` lines, hooks `1076eced,10763d93,107645d8,107646cb,10765d51,107664e9` (list `10729511` too, it gives the function): `swap` (commutative operands exchanged at selection),
  `select` (operand kinds and the chosen form), `web` (variable offered a stack position, taken or refused), `dies` (the instruction its pop goes with), `fxch`.
- Measured on 4 files: load order 724 of 737 (in the rest the first operand is a float constant), pop / reversed forms 179 of 179, pops 387 of 390 next to the predicted instruction (before or after it).

## Loop hooks (iteration 306)

- `@H` lines, hooks `107450d7,10744b4c,10744f84,107477ec,107478c1,10747970,10747b59,10754627,107486aa,10745da1,10745dd5,10745de1,10745dfa,10745e13,10745e23,10745e3a,10745e4a,10745e5a,10745e85`:
  `LOOP` (one loop, inner first), `hoist`, `reduce` (candidate for strength reduction), `new IV` / `start` / `update` / `behind`, `combine`, `test candidate`, and the
  preheader and latch after each step. Line numbers are those the compiler sees: compare them with each other, not with the file.
- `loopcheck.py c2t.out ... [-v]` checks the order rules on these lines and prints the counts. Latches are checked by replaying the insertions.

Iteration 310: hook `10732f7c` prints `@N2` lines, one per uncoloured neighbour web of positive weight that adds to the cost of a register for the web being coloured (its number, symbol, priority, weight, allowed registers).

## Added 2026-12-22 (iteration 313): symbol numbers

- `10707e6a`: creation of a temporary (`@E num op <- operands`). `107017eb` / `10706247`: symbol taken from / returned to the pool
  (`@Y`: kind, class, number, callers; `free`).
- Class 1 numbers follow the order of first mention: a named local or reference takes one, each field of a frame local takes one
  (right side of an assignment before the left side), a local with a constructor takes two. Blocks hold 32 numbers.
- An inlined call numbers its parameters `this` first, then the last to the first. A parameter that can be substituted by its
  argument gives its number back after the body, and the last number given back is used first.
- Product of two fields of frame locals: the larger field number comes first. Sum of two such products: the larger sum of the two
  numbers comes first. `key.py` has `field`, `deref` and `first_mentions`; run it for the self-test.

## Added 2026-12-23 (iteration 321): region splits

- `107204d6`: `@V split`, the webs about to be split and, per block, the registers taken, the webs live and the spill markers (`^` start, `$` end).
- `10721785` (list `10725b42` too): `@V regions block:region(<predecessors)`, functions of 100 blocks or more and splits of three webs or more.
- Rule read (0x107216f1): in layout order a block joins the region of its first predecessor with a register still free in both. Where a block's
  predecessors lie in different regions, the ends of the others get a marker, and all split webs are stored there.

## Added 2026-12-23 (iteration 325): `plan.py`

`plan.py OUT/c2t.out NAME` prints the running inline total, the budget and the share at each call site (needs a trace with the inline hooks of
`inlsim.py`). Use it for functions near the 35000 limit: write each call decision of the original as a window for the total and compare.

## Added 2026-12-23 (iteration 330): `webnum.py`

Replays the allocator of register web numbers (freed numbers are reused last in first out) from a trace with `@L new / free` and `@V split`
lines, and answers which web would get which number if one were added or removed. Full colouring ties go to the highest number.

## Added 2026-12-24 (iteration 344): how many numbers are missing

Two files in OUT, for causal tests only (the result is not the real build); hooks `107180fd,10707e6a`:

- `skip.txt` (`NAME_PART K N [K N ...]`): N unused shared-expression temporaries are taken right after the K-th one of the function. `@Z` lines print the first
  number and the count. Scan N: if some N makes the function exact, the difference is only the amount of code in front.
- `size.txt` (`NAME_PART N`): the caller's inline node count. With it, `int zz0; zz0 = 0; ...` at the top of the function adds own symbols without moving the budget.

The rule and the results are in analysis/NOTES-log.md, iteration 344.
