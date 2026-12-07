# Attempt history: src/config.cpp

Moved verbatim from the source comments of functions that are now exact (2026-12-06 cleanup).

## 0x4079c0 `int Config::Validate()`

Was: NONMATCHING, built 707 = original 707 bytes, 51 differing: the original stores the EH state byte (1) for the filename temp after
its string grow call, we store it before. Tried: ctor/assign/+=/copy forms of the filename temp, explicit file_error local.
2026-12-04: ~40 more variants, none below 51 (ctor/copy-init/ctor(n)/iterator forms inline _Tidy and shrink to 671 bytes; assign(name,n) forms equal 51;
assign(name) 71; filename declared before/between message steps 719; message ctor-from-literal 127). The original's Tidy stays a call but its state store trails the grow.
2026-12-04 (rung 10): 51 -> 0. The filename is the implicit const char* -> string temporary, exactly as Load's
"unknown variable" throw (Load shows the same Tidy call / inline assign / late state store). It needs less inline
budget left: two extra vector::size() expansions before the message (any position before it; vector::empty/
capacity count one each, operator[]/begin/end/string members none) make VC6 keep _Tidy out of line.
Natural forms tried without gain: empty()/size() guards, break + post-check, while forms, at(), entry local, iterators.
Throws a filename-bearing missing-variable error for the first entry that was never assigned.
2026-12-05 (debug-log lever): not applicable. The 1.00 logger sites here are all file_error's "file error: %s %s", which 1.01 still calls (empty FUN_00402c90, already in the header ctor); no compiled-out log to restore.
