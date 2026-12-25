# Texts: language_<name>.txt, credits.txt

Our reader: `language.py`. The list of languages, `language.ini`, is in [config-keys.md](config-keys.md).
See also [language-parser.md](../analysis/language-parser.md).

## data/language/language_<name>.txt

Reader: `LoadLanguageTexts` 0x405090. One text per line, exactly 0x1a3 = 419 lines, Windows code page 1252. The line number (from 0, without the empty
lines) is the text number used by `GetText(n)`. There is no comment and no escape.

Examples of number ranges: 0xb5 + rally (names), 0xbf + 10 * rally + stage (stage names), 0xf1 + surface, 0x138 + car model.

- `File::ReadLine` skips empty lines: an empty text cannot be written, and an added blank line does no harm.
- The files of the disc have 410 lines and do not work with 1.01. The patch brings 419.
- With fewer than 419 lines, or a last line without a line end, the game hangs while reading ([bzf.md](bzf.md)); further lines are not read. A port should give an empty text.
- A line may have 1023 characters at most; the game does not check this.
- Program 1.00 reads 410 lines.

## data/language/credits.txt

Reader: `LoadCredits` 0x4262b0 and `AddCreditLine` 0x4263f0. Byte by byte: CR is skipped, LF ends the line, a backslash makes the next byte a flag of
the line. Flags `0` .. `3` choose one of four colours (`g_creditColors`, 0x508930): white, light blue, red, orange (the last flag wins); others are
ignored. Empty lines count.

- A last line without LF is dropped.
- The byte after a backslash is never shown, so a backslash cannot be written. Flags hold until the end of the line.
- The line buffer has 256 bytes and the flag buffer 16. Neither is checked.
