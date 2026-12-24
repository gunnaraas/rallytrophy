#!/usr/bin/env python3
"""Start a game executable under Wine on an INVISIBLE display, take screenshots, and list the files it opens.

usage: playtest.py EXE --out DIR [--prefix DIR] [--container NAME] [--seconds N] [--do SCRIPT] [--compare LIST] [-- ARG ...]
  EXE          must lie in a writable copy of the installed game (it finds its data beside itself); needs DXVK's 32-bit
               d3d8.dll and d3d9.dll there when the Wine build has none
  --out        screenshots (NAME.png), files.txt (files opened below the game folder, in order, each once), wine.log.
               The screenshots show the game's art: never put them into the repository
  --prefix     Wine prefix [$RT_GAME_PREFIX]; use a copy, a run writes HDPath into its registry
  --container  distrobox that has Wine [$RT_WINE_CONTAINER, default rt-vc6]; "" runs wine directly
  --seconds    hard time limit [60]; the prefix's processes are ended then
  --do         steps separated by commas, run one after the other:
                 wait:SECONDS   shot:NAME   key:Return (xdotool key names)   down:Up   up:Up   click:X:Y   type:TEXT
               The default is wait:15,shot:end. After the last step the program is ended.
  --size       of the display [1024x768]
  --compare    files.txt of another run (the original's): prints what only one of them opened and the first difference in order

It starts its own Xvfb, checks that this is the display used, removes WAYLAND_DISPLAY, and sends sound to a null device. Only
what it started is stopped: Xvfb by its pid, Wine by `wineserver -k` of exactly this prefix (so never pass the prefix that the
compiler uses). Runs on the host; from inside a distrobox it starts itself there. Never types a product key: see linking.md.
exit status: 0 the program ended by itself with 0 or was ended by us, 1 it crashed or ended with another code, 2 setup error
"""
import argparse
import difflib
import os
import re
import shutil
import subprocess
import sys
import threading
import time

OPEN = re.compile(r'(?:NtCreateFile|NtOpenFile|CreateFileW).*?L"((?:[^"\\]|\\.)*)"')
CRASH = re.compile(r'Unhandled exception|dispatch_exception.*code=(?:c|80000003)|MessageBox')


def fail(text):
    print("playtest: " + text, file=sys.stderr)
    sys.exit(2)


def compare(ours, other):
    a, b = [l.split("\n")[0] for l in open(other)], ours
    print("opened: %d here, %d in %s" % (len(b), len(a), other))
    for title, x, y in (("only here", b, a), ("only there", a, b)):
        only = [f for f in x if f not in set(y)]
        print("  %s: %d%s" % (title, len(only), "".join("\n    " + f for f in only[:40])))
    for tag, i, _, j, _ in difflib.SequenceMatcher(None, a, b, False).get_opcodes():
        if tag != "equal":
            print("  first difference in order: place %d there, %d here" % (i, j))
            return
    print("  same files in the same order")


def main():
    if not shutil.which("Xvfb") and shutil.which("distrobox-host-exec"):
        # The host does not get our environment, only what is named.
        keep = [k + "=" + os.environ[k] for k in ("RT_GAME_PREFIX", "RT_WINE_CONTAINER") if k in os.environ]
        os.execvp("distrobox-host-exec", ["distrobox-host-exec", "env", "-C", os.getcwd()] + keep
                  + ["python3", "-I", os.path.abspath(__file__)] + sys.argv[1:])
    ap = argparse.ArgumentParser(usage=__doc__)
    ap.add_argument("exe")
    ap.add_argument("--out", required=True)
    ap.add_argument("--prefix", default=os.environ.get("RT_GAME_PREFIX"))
    ap.add_argument("--container", default=os.environ.get("RT_WINE_CONTAINER", "rt-vc6"))
    ap.add_argument("--seconds", type=float, default=60)
    ap.add_argument("--do", default="wait:15,shot:end")
    ap.add_argument("--size", default="1024x768")
    ap.add_argument("--compare")
    ap.add_argument("--debug", default="+file,+seh", help="WINEDEBUG channels")
    argv = sys.argv[1:]
    args = []
    if "--" in argv:
        args = argv[argv.index("--") + 1:]
        argv = argv[:argv.index("--")]
    o = ap.parse_args(argv)
    if not o.prefix or not os.path.isfile(os.path.join(o.prefix, "system.reg")):
        fail("--prefix must name an existing Wine prefix")
    if os.path.basename(os.path.realpath(o.prefix)) == "rt-vc6":
        fail("this is the compiler's prefix")
    exe, out = os.path.abspath(o.exe), os.path.abspath(o.out)
    game = os.path.dirname(exe)
    os.makedirs(out, exist_ok=True)
    asound = os.path.join(out, "asound.conf")
    with open(asound, "w") as f:
        f.write("pcm.!default { type null }\nctl.!default { type null }\n")

    # The display: a free number chosen by Xvfb itself.
    r, w = os.pipe()
    xvfb = subprocess.Popen(["Xvfb", "-displayfd", str(w), "-screen", "0", o.size + "x24", "-nolisten", "tcp"],
                            pass_fds=[w], stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
    os.close(w)
    with os.fdopen(r) as f:
        number = f.readline().strip()
    display = ":" + number
    if not number or display == os.environ.get("DISPLAY"):
        xvfb.terminate()
        fail("no display of our own")
    local = dict(os.environ, DISPLAY=display)
    local.pop("WAYLAND_DISPLAY", None)
    geometry = subprocess.run(["xdotool", "getdisplaygeometry"], env=local, capture_output=True, text=True).stdout.split()
    if "x".join(geometry) != o.size:
        xvfb.terminate()
        fail("display %s has the wrong size: not ours" % display)

    enter = ["distrobox", "enter", o.container, "--"] if o.container else []
    env = ["env", "-u", "WAYLAND_DISPLAY", "-u", "PULSE_SERVER", "DISPLAY=" + display, "WINEPREFIX=" + o.prefix]
    run = env + ["WINEDEBUG=" + o.debug, "ALSA_CONFIG_PATH=" + asound,
                 "WINEDLLOVERRIDES=d3d8,d3d9=n,b;winepulse.drv=;winemenubuilder.exe=;mscoree,mshtml=", "DXVK_LOG_PATH=none"]
    files, crashes = [], []
    log = open(os.path.join(out, "wine.log"), "w", errors="replace")
    print("display %s, prefix %s" % (display, o.prefix))
    started = time.time()
    proc = subprocess.Popen(enter + run + ["sh", "-c", 'cd "$1" && shift && exec wine "$@"', "sh", game, exe] + args,
                            env=local, stdin=subprocess.DEVNULL, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
                            text=True, errors="replace")
    below = game.lower() + "/"

    def reader():
        seen = set()
        for line in proc.stdout:
            m = OPEN.search(line)
            if m:
                path = m.group(1).replace("\\\\", "/").lower()
                at = path.find(below)
                if at >= 0:
                    name = path[at + len(below):]
                elif re.match(r"(\?\?/|/\?\?/)?d:/", path):
                    name = "d:/" + path.split("d:/", 1)[1]
                elif not re.match(r"(/?\?\?/|//\?/)?[a-z]:|/", path):
                    name = path
                else:
                    continue
                if name and name not in seen:
                    seen.add(name)
                    files.append(name)
                continue
            if CRASH.search(line):
                crashes.append("%.1f s: %s" % (time.time() - started, line.strip()))
            log.write(line)

    thread = threading.Thread(target=reader, daemon=True)
    thread.start()

    def left():
        return o.seconds - (time.time() - started)

    code = None
    try:
        for step in o.do.split(","):
            what, _, value = step.partition(":")
            if what == "wait":
                end = time.time() + min(float(value), max(left(), 0))
                while time.time() < end and proc.poll() is None:
                    time.sleep(0.1)
            elif what == "shot":
                subprocess.run(["import", "-window", "root", os.path.join(out, value + ".png")], env=local, timeout=20)
            elif what in ("key", "down", "up"):
                # The game polls DirectInput, a zero-length press would be lost.
                if what != "up":
                    subprocess.run(["xdotool", "keydown", value], env=local)
                if what == "key":
                    time.sleep(0.12)
                if what != "down":
                    subprocess.run(["xdotool", "keyup", value], env=local)
            elif what == "click":
                x, y = value.split(":")
                subprocess.run(["xdotool", "mousemove", x, y, "sleep", "0.2", "mousedown", "1", "sleep", "0.1", "mouseup", "1"], env=local)
            elif what == "type":
                subprocess.run(["xdotool", "type", value], env=local)
            else:
                fail("unknown step " + step)
            if proc.poll() is not None:
                print("the program ended after %.1f s, before or during step %s" % (time.time() - started, step))
                break
            if left() <= 0:
                print("time limit reached at step " + step)
                break
    finally:
        code = proc.poll()
        subprocess.run(enter + env + ["wineserver", "-k"], env=local, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        try:
            proc.wait(15)
        except subprocess.TimeoutExpired:
            proc.kill()
        thread.join(5)
        xvfb.terminate()
        xvfb.wait()
        log.close()
        os.remove(asound)
    with open(os.path.join(out, "files.txt"), "w") as f:
        f.writelines(name + "\n" for name in files)
    print("exit code %s; %d files opened" % ("- (ended by us)" if code is None else code, len(files)))
    for line in crashes[:10]:
        print("  " + line)
    if o.compare:
        compare(files, o.compare)
    return 1 if code or any("Unhandled" in c for c in crashes) else 0


if __name__ == "__main__":
    sys.exit(main())
