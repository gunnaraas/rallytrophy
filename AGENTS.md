# Instructions for AI agents

Follow [CONTRIBUTING.md](CONTRIBUTING.md): it has the rules for the source, the checks before a merge and the files that
must never be committed. For comments and documents, follow the [style guide](docs/style-guide.md). Read the
[compiler guide](analysis/NOTES.md) and the [architecture overview](docs/architecture/overview.md) before you edit code.

These rules are for agents only.

## Evidence

- Report what you measured. Keep measured, inferred and unknown apart, and say when a check was skipped.
- A function is exact only if `match.py` says so. Equal bytes don't prove that a name or a spelling is the original's.
- Use decompiler output to understand behavior. Don't copy it into the source.
- Before you retry an idea, search `analysis/history/` and [NOTES-log.md](analysis/NOTES-log.md) for the function's
  address. Most ideas have been tried.

## Working side by side

- Give each agent its own workspace: `tools/mkws.sh DIR`. Never let two agents edit the same file or header.
- Merge a workspace against the commit it was made from. A newer base silently reverts lines.
- Stage only your own files, and leave unrelated changes alone.
- Agents that share one checkout announce their range in `analysis/COORDINATION.md`, which Git ignores.

## Commits

- Write short, imperative commit messages, such as "Name the members of Wheel".
- Merge only if every GitHub check says "pass". A cancelled check isn't a pass, although `gh pr checks` then exits with 0.

## Binary analysis

Ghidra and the REA server are optional and needed only for new analysis of the executable.

- Set `GHIDRA_INSTALL_DIR`, and give the server a JDK 21.
- An REA session holds one binary at a time. Don't open a second one while an analysis runs.
- REA can't open disc images. Extract them first.
- Parse large results with [rea_digest.py](tools/rea_digest.py). They stay in `tool-results/`, which Git ignores.
- Leave out the copy protection (section `.cms_t`) and third-party code (Miles, Bink, GameSpy).
