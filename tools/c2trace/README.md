# c2trace: watch the VC6 back end compile a function

`proxy.c` is a stand-in `c2.dll` that loads the real one (`c2real.dll`), puts breakpoints on chosen back-end functions and
prints the function's instruction list each time one is reached. It does not change the generated code (checked: identical
disassembly with and without it). Everything it builds goes to `build/c2trace/`; the toolchain is not touched.

    tools/c2trace/trace.sh src/unk_44ea60.cpp build/c2trace/run 1070592f,1070448f,107281cd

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
| 0x10730ab7 and neighbours | color.c, register colouring (not read yet) |
| 0x10751ea0 | schedmd.c, scheduling (not read yet) |
| 0x10733b7b | stack.c, frame layout (not read yet) |

`DumpAll.java` is the headless Ghidra script that writes the decompilation (`c2.c`) and the function index.

`show.py` prints a trace compactly; `vscan.py` compiles a dictionary of source variants in parallel (about 0.2 s each) and scores
one function against the original executable.
