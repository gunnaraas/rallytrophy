Unmodified files of zlib 1.1.3 (July 9th, 1998) by Jean-loup Gailly and Mark Adler, from
https://zlib.net/fossils/zlib-1.1.3.tar.gz
(sha256 cae5847bc0e1cf113d3f70d037400da3e47c2e2b7b1c96b0b08447a5fbb906f4). License: see `zlib.h` and `README`.

Only the files the inflate part needs. Rally Trophy links them statically; `tools/zlibcheck.py` compiles them and
compares the result with the original program: all 28 functions are byte-exact with `/Od`.
