# Style guide for documentation and comments

Documents follow the [Google developer documentation style guide](https://developers.google.com/style). Code comments
follow the comment rules of the [Google C++ style guide](https://google.github.io/styleguide/cppguide.html#Comments).
This page lists the rules that matter most here, and the few that are specific to this project.

## Documents

- **Lead with the answer.** The first sentence says what the page is for. The first paragraph of a section states its
  result; evidence follows.
- **Describe the present.** Write how things are, not how they came to be. History belongs in Git and in
  `analysis/history/`.
- **Use short, active sentences** in the present tense. Address the reader as "you".
- **Use sentence case** for headings, and make each heading say what the section contains.
- **Use numbered lists for steps**, bulleted lists for items without an order, and tables for data with several
  properties.
- **Define a term once** and then use the same word for it. The [glossary](#glossary) has the terms of this project.
- **Put code in code font**: functions, files, flags, addresses in text that refer to code.
- **Leave out filler**: no praise, no announcements ("it is important to note"), no bold for emphasis in every
  paragraph.
- **Mark uncertainty.** Say whether something is measured, inferred or unknown. Don't state a guess as a fact.
- Give a date only to a measurement that can go out of date.
- Wrap text at 120 characters.

## Comments

Good names come first. Add a comment when the code can't say it.

**Files** start with one or two sentences on what the file contains.

**Classes** have a comment that says what an object of the class represents and who owns it, if that isn't clear.

**Functions** have a comment that says what the function does and returns, starting with a verb: "Finds the nearest
reset point." Leave it out if the name and the parameters say it all. Mention units, ranges, null pointers and side
effects that a caller has to know.

**Inside a function**, comment what is surprising: a formula, a magic number, a bug of the original. Don't repeat the
code in words.

**Members** have a comment on meaning and unit, after the offset.

Write comments as full sentences, and keep them to a few lines. Anything longer goes into `docs/` (what the game does)
or `analysis/history/` (how the function was matched), with a link.

Comments don't contain dates, iteration numbers, commit hashes, earlier names, disabled code, or stories of how the
text was found. Three kinds of marker are exceptions, because tools read them or because the reader must not "clean up"
the line.

### Markers

| Marker | Meaning |
|---|---|
| `// FUNCTION: RALLYTROPHY 0x...` | The function below compiles to the bytes at this address. |
| `// NONMATCHING: RALLYTROPHY 0x...` | It doesn't yet. Say what differs. |
| `// SYMBOL: ...` | The mangled name, for a function that the compiler generates. |
| `// fakematch: <date>: ...` | A spelling chosen for its bytes, without other evidence. Say what differs without it, in one or two lines. |
| `// asm-kept: ...` | Assembly that the original's authors wrote. Give the evidence. |
| `// History: analysis/history/<file>.md` | Earlier attempts and measurements for the function. |

Example:

```cpp
// Finds the reset point nearest to `position` within its grid cell, then moves `back` points towards the start.
// Returns a fixed default point if the cell has none.
// FUNCTION: RALLYTROPHY 0x414dc0
// History: analysis/history/unk_414870.md
ResetPoint* Stage::NearestResetPoint(Vec3* position, int back)
```

Comments are free to change: they don't affect the compiled code. Run the matcher after an edit anyway, because moving a
declaration by accident does.

## Glossary

| Term | Meaning |
|---|---|
| exact, byte-exact | The compiled bytes equal the original's, apart from addresses that the linker fills in. |
| unit | One source file of the original, recognized by its borders in the executable. |
| guard | The small initializer for `std::ctype<wchar_t>::id` that ends every C++ unit. |
| folded function | One of several equal functions that the linker merged into a single copy. |
| inline budget | The compiler's limit on how much code it expands inline in one function. |
| tie | Two equally good choices of the compiler, decided by the number of symbols. |
| fakematch | A spelling we chose only because it gives the right bytes. |
| 1.00 build | The unpatched executable, used as a second source of evidence. |
