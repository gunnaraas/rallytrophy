# Contributing

Every function already compiles to the original bytes. Contributions make the source more readable, the names more
accurate and the documents more useful, without changing those bytes.

Set up the matcher first ([README](README.md#build-and-compare)). The [compiler guide](analysis/NOTES.md) explains why a
small edit can change the output.

## What is left to do

- **Lines tagged `// fakematch:`.** Each marks a spelling chosen for its bytes. Work on one function at a time and
  rewrite all its tagged lines together: one often looks necessary only because of the others.
- **Members called `unk...`** and vague names, when there is evidence for a better one.
- **The [open item](analysis/NOTES.md#4-the-open-item)** of the compiler guide, only with new evidence.

## Make a change

1. Create a branch from `main`. Keep to one topic for each pull request.
2. Edit, then compare the file:

   ```sh
   python3 -I tools/match.py --quiet src/your_file.cpp
   ```

   After a change to a header, compare every file that includes it.
3. Run the [checks](#checks-before-a-merge) for the whole tree.
4. Open a pull request. Say what changed and what the evidence is.

## Rules for the source

- **Don't change behavior**, and keep the bugs of the original ([list](docs/behaviour/quirks.md)).
- **Write C++, not assembly.** The exception is assembly that the original's authors wrote, tagged `// asm-kept:` with
  the evidence.
- **Use typed members.** Write `obj->radius`, not `*(float*)((char*)obj + 0x58)`. Add an unknown member to the class with
  its offset in a comment.
- **Declare each type once**, in a header.
- **Don't steer the compiler.** No dummy declarations, no invented dead code, no `volatile` or temporaries that exist
  only for the bytes. If a function can't match without such a line, tag the line `// fakematch:` and say what differs
  without it. A helper of ours with a single user that exists for the bytes needs the tag too.
- **Keep an include that looks unused** until `tools/link.py` passes without it. Some bring in data that no function
  reads.
- **Keep the address** in the marker above each function. Names can change; the address identifies the function.
- **Follow the [style guide](docs/style-guide.md)** for comments and documents.

## Checks before a merge

Run all of these. None of the results may get worse.

| Command (`python3 -I tools/...`) | Expected result |
|---|---|
| `match.py --quiet` | 2111 MATCH, 0 DIFF, 0 COMPILE FAILED |
| `reloccheck.py --quiet` | 0 findings: every address in the code leads to the right thing |
| `relocset.py --quiet` | 0 differ |
| `ehcheck.py --quiet` | 554 of 555 exception tables identical (the other is `Game::CreateTextRenderers`) |
| `x87check.py --exact` | 0 findings: floating-point operations in the same order |
| `phantoms.py --quiet` | 0 definite: no method declared on the wrong class |
| `linkcheck.py --with-data` | 0 left, 0 data definitions and 0 vtable slots differ |
| `link.py` | Both links finish, and the size check passes |
| `ci.py` | All ok |
| `progress.py` | Updates the progress report; commit it if the numbers changed |

`x87check.py` accepts `--part 1/8` to `--part 8/8` to run in parallel.

GitHub runs only `ci.py`, because it has neither the compiler nor the game. So a green check there doesn't mean that
the code matches. [tools/README.md](tools/README.md) describes every tool.

## What not to commit

- Game files: disc images, executables, DLLs, archives or anything extracted from them.
- The compiler.
- Anything that bypasses the copy protection or the product key check, or explains how to.
- Raw dumps from analysis tools, local paths, credentials or personal settings.

Contributions are accepted under the [GNU GPL v3](LICENSE).
