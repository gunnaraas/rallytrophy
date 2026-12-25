#!/bin/sh
# Trace the VC6 SP5 back end (c2.dll) while it compiles one file. See README.md here.
# usage: tools/c2trace/trace.sh FILE.cpp OUT_DIR HOOKS [LINE_LO LINE_HI [WATCH_ADDR FROM_HOOK]]
#        HOOKS: comma-separated hex addresses of c2 phase functions; the trace is OUT_DIR/c2t.out
set -e
ROOT=$(cd "$(dirname "$0")/../.." && pwd); T=$ROOT/build/c2trace/bin
SRC=$(realpath "$1"); mkdir -p "$2"; OUT=$(realpath "$2"); HOOKS=$3
if [ ! -f "$T/c2.dll" ] || [ "$ROOT/tools/c2trace/proxy.c" -nt "$T/c2.dll" ]; then
	mkdir -p "$T"; cp "$ROOT"/toolchain/vc98/bin/* "$T"/; mv "$T/c2.dll" "$T/c2real.dll"
	(cd "$ROOT/tools/c2trace" && "$ROOT/tools/vc6.sh" cl /nologo /O2 /LD proxy.c "/Fo$(echo "Z:$T/" | tr / '\\')" "/Fe$(echo "Z:$T/c2.dll" | tr / '\\')" /link /DEF:proxy.def)
fi
cd "$OUT"
printf '%s\n%8d %8d\n%8s %8d\n%s\n' c2t.out "${4:-0}" "${5:-9999999}" "${6:-0}" "${7:-0}" "$HOOKS" > c2t.cfg
# with a precompiled header, as match.py compiles (the symbol numbers depend on it); only the second pass is traced
rm -f includes.cpp
python3 -I -c 'import sys; sys.path.insert(0, sys.argv[1]); import match; match.split_source(sys.argv[2], ".")' "$ROOT/tools" "$SRC"
RUN='if [ -f includes.cpp ]; then wine "$0" "$@" /Ycincludes.pch.h /Fpincludes.pch includes.cpp; rm -f c2t.out; exec wine "$0" "$@" /Yuincludes.pch.h /Fpincludes.pch /Fotrace.obj "$(basename "$SRC")"; fi; exec wine "$0" "$@" /Fotrace.obj "Z:$SRC"'
set -- env SRC="$SRC" WINEPREFIX="$HOME/.local/share/wineprefixes/rt-vc6" WINEDEBUG=-all WINEPATH="Z:$T;Z:$ROOT/toolchain/msdev98/bin" \
	INCLUDE="Z:$ROOT/toolchain/vc98/include" LIB="Z:$ROOT/toolchain/vc98/lib" \
	sh -c "$RUN" "$T/cl.exe" /nologo /c /O2 /Oa /G6 /W3 /I "Z:$ROOT/include" /I "Z:$(dirname "$SRC")" /GX
if command -v wine >/dev/null 2>&1; then exec "$@"; fi
if command -v distrobox-host-exec >/dev/null 2>&1; then exec distrobox-host-exec distrobox enter rt-vc6 -- "$@"; fi
exec distrobox enter rt-vc6 -- "$@"
