#!/usr/bin/env python3
"""Provisional stack offsets of named locals in VC6 (c2 0x107011e1 / 0x10703f31, NOTES iteration 328).

Frame layout moves only locals that something references. A named local without references (an unused object that shows up only in the
unwind data) keeps the offset it gets while the locals are read: minus the sizes of all named locals up to and including itself, outer
blocks first, and within a block by a 16-bucket hash of the NAME (same bucket: last declared first).

usage: localslots.py NAME:SIZE [NAME:SIZE ...] [--at NAME]
Give the locals of the function in declaration order, outermost block first, `/` between blocks. Prints each local's bucket and offset;
with --at it prints the offset the local NAME would get in each of the 16 buckets, so that a fitting name can be looked for.
"""
import sys


def bucket(name):
    x = 0
    for c in name:
        x = ((x << 2) + (x >> 4) + ord(c)) & 0xffffffff
    return (x ^ (x >> 16)) & 15


def layout(blocks, forced=None):
    """blocks: lists of (name, size); forced: {name: bucket}. Returns (name, size, bucket, offset) in slot order."""
    at, out, forced = 0, [], forced or {}
    for block in blocks:
        b = [forced.get(n, bucket(n)) for n, _ in block]
        for i in sorted(range(len(block)), key=lambda i: (b[i], -i)):
            at -= block[i][1]
            out.append((*block[i], b[i], at))
    return out


def main(argv):
    target = None
    if "--at" in argv:
        i = argv.index("--at")
        target = argv[i + 1]
        argv = argv[:i] + argv[i + 2:]
    if not argv:
        sys.exit(__doc__)
    blocks = [[]]
    for a in argv:
        if a == "/":
            blocks.append([])
        else:
            name, size = a.rsplit(":", 1)
            blocks[-1].append((name, int(size, 0)))
    for name, size, b, at in layout(blocks):
        print("%-16s size %-4d bucket %2d  ebp-0x%x" % (name, size, b, -at))
    if target:
        for b in range(16):
            at = next(r[3] for r in layout(blocks, {target: b}) if r[0] == target)
            print("%s in bucket %2d: ebp-0x%x" % (target, b, -at))


if __name__ == "__main__":
    main(sys.argv[1:])
