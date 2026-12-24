# Texts: language_<name>.txt, credits.txt

Our reader: `language.py`. The list of languages, `language.ini`, is in [config-keys.md](config-keys.md).
See also [language-parser.md](../analysis/language-parser.md).

## data/language/language_<name>.txt

Reader: `LoadLanguageTexts` 0x405090. One text per line, exactly 0x1a3 = 419 lines, Windows code page 1252. The line number (from 0, without the empty
lines) is the text number used by `GetText(n)`. There is no comment and no escape.

Examples of number ranges: 0xb5 + rally (names), 0xbf + 10 * rally + stage (stage names), 0xf1 + surface, 0x138 + car model.

- `File::ReadLine` skips empty lines: an empty text cannot be written, and an added blank line does no harm.
- The files of the disc have 410 lines and do not work with 1.01. The patch brings 419.
- `g_texts[i]` is left as it was when a line is missing; the game then uses a null pointer. A port should give an empty text.

## data/language/credits.txt

Reader: `LoadCredits` 0x4262b0 and `AddCreditLine` 0x4263f0. Byte by byte: CR is skipped, LF ends the line, a backslash makes the next byte a flag of
the line. Flags `0` .. `3` choose one of four colours (`g_creditColors`, 0x508930): white, light blue, red, orange (the last flag wins); others are
ignored. Empty lines count.

- A last line without LF is dropped.
- The line buffer has 256 bytes and the flag buffer 16. Neither is checked.
