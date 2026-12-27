# Decomp analysis index

This directory tracks the byte-matching reconstruction. The generated
[progress report](PROGRESS-REPORT.md) and the root project README provide the overview;
the [work log](PROGRESS.md) records what was done when.

## Inventories and workflow

- [`functions.csv`](functions.csv) and
  [`functions_extra.csv`](functions_extra.csv): original function addresses,
  sizes, and names/notes used by the matcher and progress generator.
- [`modules.csv`](modules.csv): address ranges grouped by subsystem.
- [`file_names.csv`](file_names.csv): the old and new name of every source file that was called `unk_<address>`,
  and what the new name rests on. Remarks with a date keep the old names; look them up there.
- [`NOTES.md`](NOTES.md): the guide: target executable, how the compiler decides,
  what to do with a function that does not match, the open items.
- [`NOTES-log.md`](NOTES-log.md): the working diary behind the guide.
- [`LOOP.md`](LOOP.md): what is left to do and the checks before a merge.
- `COORDINATION.md`: local, untracked board for agents sharing one checkout.

## Range maps

The `range-<address>.md` files describe the functions and source files in an
address range. Start with the range matching the function address, or consult
`modules.csv` to find a subsystem's range.

Topic-specific analysis in this directory includes
[`mesh-triangle-cache.md`](mesh-triangle-cache.md),
[`model-name-state.md`](model-name-state.md),
[`racemode-base.md`](racemode-base.md),
[`file-open.md`](file-open.md),
[`keyboard-hook.md`](keyboard-hook.md),
[`mouse-hook.md`](mouse-hook.md),
[`fpu-control.md`](fpu-control.md), and
[`list-helpers.md`](list-helpers.md).

`NOTES-log.md`, `NOTES-archive.md`, `PROGRESS.md` and `PROGRESS-archive.md` are history;
`NOTES.md` and `LOOP.md` are current.

## Local analysis artifacts

Large REA result dumps and scratch experiments belong under `tool-results/`
or `analysis/scratches/`; those local artifacts are ignored by Git. Some
historical evidence snapshots are tracked here because analysis notes cite
them. Parse new REA output with the repository's
[REA digest helper](../tools/rea_digest.py); do not add raw dumps.
