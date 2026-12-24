#!/usr/bin/env python3
"""Parses every real file of Rally Trophy with the readers in this folder and reports what they cannot explain.

usage: python3 -I check.py check [--exe FILE] [--game DIR] [--patch DIR] [--saves DIR]... [-v] [NAME...]

  --game DIR    installed or extracted game folder (the one that holds Data/)
  --patch DIR   unpacked patch 1.01, laid over the game (optional)
  --saves DIR   folder searched for files the game wrote: *.sav, *.dat, *.hs, *.rep, device.cfg, options.cfg (repeatable)
  --exe FILE    RallyTrophy.exe 1.01: source of the archive key, the cipher key and the checksums
  NAME          readers to run (default all): bzf ini language bmf tga audio shader font reset npf spf apf aipath saves
Exit status 1 when anything is unexplained, out of its documented range, or fails. Prints no content of the files.
"""
import argparse
import importlib
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
REPO = os.path.dirname(os.path.dirname(HERE))

import common                                                                   # noqa: E402
import exe                                                                      # noqa: E402
import ini                                                                      # noqa: E402

READERS = "bzf ini language bmf tga audio shader font reset npf spf apf aipath saves".split()
# Not game formats: programs, libraries, sound drivers, the shipped manual, the renderer's files.
NOT_DATA = (".exe", ".dll", ".asi", ".flt", ".m3d", "readme.txt")
DYNAMICS_CHECKSUMS = (0x660B, 0xE153, 0x8CB3, 0xB053, 0x080E)                     # Car::LoadTyreDynamics 0x465e90


def expected_checksum(tables):
    def find(path):
        parts = path.split("/")
        if parts[-1] in tables and parts[-2].startswith("car_"):
            return tables[parts[-1]][int(parts[-2][4:]) - 1]
        if path.startswith("data/global/dynamics/tire"):
            return DYNAMICS_CHECKSUMS[int(parts[-1][4])]
        return None
    return find


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("command", choices=["check"])
    ap.add_argument("names", nargs="*", metavar="NAME")
    ap.add_argument("--exe", default=os.path.join(REPO, "orig", "RallyTrophy.exe"))
    ap.add_argument("--game", default=os.path.join(REPO, "extracted", "Program Files", "JoWooD", "Rally Trophy"))
    ap.add_argument("--patch")
    ap.add_argument("--saves", action="append", default=[])
    ap.add_argument("-v", action="store_true", help="print every remark, not the first five of each kind")
    o = ap.parse_args()
    unknown = [n for n in o.names if n not in READERS]
    if unknown:
        ap.error("unknown reader: " + " ".join(unknown))
    for folder in [o.game] + ([o.patch] if o.patch else []) + o.saves:
        if not os.path.isdir(folder):
            ap.error("no such folder: " + folder)

    program = exe.Exe(o.exe)
    roots = [("game", o.game)] + ([("patch", o.patch)] if o.patch else [])
    files = common.GameFiles(roots, program.archive_key())
    files.checksums = expected_checksum(program.checksums())
    files.cipher_key = program.cipher_key()
    files.saves = sorted(os.path.join(d, n) for root in o.saves for d, _, names in os.walk(root) for n in names)

    reports = []
    print("%-9s %6s %13s %12s %13s %8s" % ("reader", "files", "bytes", "unexplained", "out of range", "failed"))
    for name in o.names or READERS:
        r = importlib.import_module(name).check(files)
        reports.append(r)
        print("%-9s %6d %13d %12d %13d %8d" % (name, r.files, r.bytes, r.unexplained, len(r.range_errors), len(r.failures)))
        for title, items in (("failed", r.failures), ("range", r.range_errors), ("note", r.notes)):
            for text in items if o.v else items[:5]:
                print("    %s: %s" % (title, text))
            if len(items) > 5 and not o.v:
                print("    ... %d more (-v)" % (len(items) - 5))
    if not o.names:
        covered = files.seen
        rest = [a for a in files.assets if a.label not in covered and not a.path.endswith(NOT_DATA)]
        print("files of the game: %d, read by a reader: %d" % (len(files.assets), len(covered)))
        others = [a for a in files.assets if a.path.endswith(NOT_DATA)]
        print("programs, libraries, sound drivers, manual (not game data): %d" % len(others))
        print("data files without a reader: %s" % (", ".join(a.label for a in rest) or "none"))
    return 0 if all(r.clean for r in reports) else 1


if __name__ == "__main__":
    sys.exit(main())
