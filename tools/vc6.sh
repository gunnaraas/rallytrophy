#!/bin/sh
# Run a VC6 SP5 tool (cl, link, dumpbin, ...) under Wine in the rt-vc6 distrobox.
# usage: tools/vc6.sh cl /c /O2 foo.c
#        Works from the host or from inside the container; the cwd is preserved.
set -e
TOOLCHAIN=$(cd "$(dirname "$0")/../toolchain" && pwd)

if [ -z "$CONTAINER_ID" ] && [ ! -f /run/.containerenv ]; then
	exec distrobox enter rt-vc6 -- "$0" "$@"
fi
# Inside another distrobox without Wine: hop to the host, then into rt-vc6.
if ! command -v wine >/dev/null 2>&1 && command -v distrobox-host-exec >/dev/null 2>&1; then
	exec distrobox-host-exec distrobox enter rt-vc6 -- "$0" "$@"
fi

tool=$1
shift
win() { echo "Z:$1" | tr / '\\'; }
export WINEPREFIX="$HOME/.local/share/wineprefixes/rt-vc6"
export WINEDEBUG=-all
BIN=${RT_VC_BIN:-bin}  # RT_VC_BIN=bin_rtm selects the VC6 RTM compiler (cl 12.00.8168)
export WINEPATH="$(win "$TOOLCHAIN/vc98/$BIN");$(win "$TOOLCHAIN/msdev98/bin")"
export INCLUDE="$(win "$TOOLCHAIN/vc98/include")"
export LIB="$(win "$TOOLCHAIN/vc98/lib")"
case $tool in
*/*) exec wine "$tool" "$@" ;;  # a program of our own beside the tools, like build/linker/link.exe
esac
exec wine "$TOOLCHAIN/vc98/$BIN/$tool.exe" "$@"
