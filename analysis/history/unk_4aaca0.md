# Attempt history: src/unk_4aaca0.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4aad10 `VidImage* VidImage::Create(int w, int h, int fmt)`

Was: PE transcription: the source form differed in two register choices around string initialization.
Was: same size; only the throw path swaps esi/edi (string pointer vs strlen register); tried msg local
2026-12-03: ~40 variants stuck at 2 bytes: early-return form, int b local, self return, string m local/assign/two-arg ctor, const char* msg local, extern char*, logic_error local, == 0 compares, store order
2026-12-04 (rung 5): permute.py 6 seeds x 60 rounds x 24 (360 rounds, ~70 min) never beat 2 bytes; reorder.py exhausted the store block; ~20 more hand forms (b local, guard order/!(..) early return, store orders, NULL compare, total local, <<3) all 2 bytes or worse; string ctor forms (m local, copy-init, const, direct logic_error(char*), cast) all 2 bytes
2026-12-04 rung 6 (agent, ~45 compiles): extern char* message (as unk_4ab910.cpp), include order, Create last / after a throwing or trivial function, named std::string, ThrowLE/ThrowOOM helpers (noreturn outlines the string: worse), discarded Bal(1) inline-budget calls, self local, early returns: same 2 bytes. The original seems to keep `this` live across the throw so the message gets edi.
2026-12-04 rung 7 (agent, 21 compiles): array view over width/height/pitch (int* dim), reference local for data, helper-style typed forms, forceinline OutOfMemory helper (worse), self local with all member access, p local for malloc result, const char*/begin-end string ctor, logic_error local, store block moved before/after malloc, palette first, else-branch, early return, <<3: all same 2 bytes or worse
2026-12-04 rung 9 (agent): exact. Evidence: every `mov edi,[0x50216c]; mov esi,edi; repnz scas` site in the exe is this "Out of memory" pointer (206 other std::string(char*) sites load esi first), so its declaration was the cause; the pointer is a file-static `static const char*` defined here (extern/global definition: 2 bytes). The throwinfo 0x4e4328 lists runtime_error, not logic_error.
