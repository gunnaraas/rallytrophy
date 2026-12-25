# Text configuration files

Purpose: all numbers and names of the game that are not models, sounds or tables. Extensions: `.ini`, `.txt`, `.snd`; not the texts in `data/language/*.txt`.
This page describes the grammar and the checksum. The keys of every file are in [config-keys.md](config-keys.md).
Reader: `tools/formats/ini.py` (grammar, checksum) and `ini_keys.py` (the key tables, generated from the `ConfigKey` arrays in `src/`).

| Address | Function | Part |
|---|---|---|
| 0x4076c0 | `Config::Define(keys, count)` | makes one typed entry per key |
| 0x406ce0 | `Config::Load(file, requireAll, verifyChecksum, expected)` | reads the file, checks the checksum |
| 0x405670 .. 0x4067e0 | `ParseString`, `ParseInt`, `ParseFloat`, `ParseVector2/3/4` | one value |
| 0x4079c0 | `Config::Validate` | every key must have a value |
| 0x407c90 | `Config::Find` | linear search, exact spelling |
| 0x407d50 .. 0x408820 | `GetInt`, `GetFloat`, `GetString`, `GetVector2/3/4` | |

## Grammar

    # comment to the end of the line
    Key = 1.5;
    Name = "text with spaces";
    Vector = {1.0, 2.0, 3.0};

- Separators are space, tab, CR, LF, comma and both braces. Braces and commas are decoration: `{1.0 2.0}` means the same.
- `;` and `#` count **inside quotation marks too**: a text cannot contain them ("missing string"). A line end inside a text belongs to it.
- `;` ends a statement. A `#` also ends the statement that was begun. A last statement without `;` or `#` is dropped without a message
  (surfacesounds/snow.ini and snowbank.ini have one).
- The `=` must stand alone, with a separator on both sides. `Key=1;` and `Key =1;` are errors.
- Keys are compared with case. Text is the part between the first two quotation marks.
- int is `atoi`, float is `atof`: reading stops at the first wrong character, so `1.0.` is 1.0 (this occurs in 18 shipped files).
- Words after the needed ones are ignored.
- The type comes from the key table, not from the file: `1` for a float key is 1.0. No range is checked.
- Unknown keys, a missing value and, with `requireAll`, a missing key throw. Every caller passes `requireAll`, so **no key has a default**.
- A key that occurs twice keeps the last value. This does not occur in the shipped files.

Limits: the statement buffer has 1024 bytes and the word buffer 256. The program does not check either.

Messages: "missing variable name", "missing '='", "missing integer value", "missing float value", "missing string", "unknown variable", "missing variable",
"storage file not found". They end the program.

## Checksum

CRC-16 with polynomial 0x1021 (table `g_crcTable`, 0x4f2c10), start value 0xdead, no reflection and no final XOR, over all bytes of the file:
`crc = (crc << 8) ^ table[(crc >> 8) ^ byte]`.

It is used for four files only. All 71 shipped ones match.

| File | Expected values |
|---|---|
| car.ini, engine.ini, tires.ini | `g_carIniChecksums` 0x4fb134, `g_engineIniChecksums` 0x4fb18c, `g_tiresIniChecksums` 0x4fb1e4; 22 each, by car |
| tire<0-4>dynamics.ini | five constants in `Car::LoadTyreDynamics` 0x465e90 |

A wrong checksum in a network game throws. Otherwise the game goes on with `g_dataCorrupted` = 1, and records are not kept.

## For a port

- Keep the dropped last statement and the `atof` rule, or correct the few files. Stop on overlong statements.
- A changed car file breaks the checksum. A port that lets people edit cars needs its own rule for records and network games.

## Differences between the versions

The grammar and the checksum are the same. Program 1.01 needs more keys in three menu files. The patch brings them under a new path, `data/extras/mainmenu.ini`,
`racemenu.ini` and `soundmenu.ini` (in `Data/extras.bzf`); the old ones stay unused in `Data/menu.bzf`. It also adds `data/settings/input.ini`.
