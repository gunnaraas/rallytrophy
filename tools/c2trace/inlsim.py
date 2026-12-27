#!/usr/bin/env python3
"""Replay the inline decisions of c2.dll (inline.c, 0x107181a8) from a trace, with another caller size.

Trace first: tools/c2trace/trace.sh FILE.cpp OUT 107180fd,107181a8,107181e3,1071870d,10718765,10718890,10718bf5,10762258
usage: inlsim.py OUT/c2t.out NAME_PART [LOW HIGH]
Without LOW HIGH: checks that the replay gives the traced decisions and prints the calls left. With them: prints each
range of caller sizes that leaves the same calls. The rule is in analysis/NOTES-log.md (iteration 303).
"""
import re, sys

SITE = re.compile(r'@I +line (-?\d+) site-left (\d+) size (-?\d+) budget (-?\d+) total (\d+) (FORCE )?(.*?) -> (.*)')

DROPPED = set()


def parse(path, part):
    """Returns name, size, the caller's sites and the site list of every body, in reading order."""
    bodies, stack, top, on, log = {}, [], None, False, []
    for l in open(path, errors='replace'):
        if not l.startswith('@I'):
            continue
        if l.startswith('@I FUNCTION'):
            m = re.match(r'@I FUNCTION (.*?) size (-?\d+)', l)
            on = part in m[1] and top is None
            if on:
                top, stack = (m[1], int(m[2])), []
            continue
        if m := re.match(r'@I +body depth (\d+) budget (-?\d+) of (.*)', l):
            del stack[int(m[1]) - 1:]
            stack.append([m[3], []])
            bodies.setdefault(m[3], stack[-1][1]) if not on else bodies.__setitem__(m[3], stack[-1][1])
        elif 'dropped after reading' in l and stack and stack[-1][1]:   # the body returns a class object: stays a call, its size is spent
            name = stack[-1][1][-1][0]
            DROPPED.add(name)
            if on:
                log[-1] = log[-1][:2] + ('CALL (dropped)',)
        elif m := SITE.match(l):
            del stack[(len(l) - len(l[2:].lstrip()) - 3) // 2:]
            stack[-1][1].append((m[7], int(m[3]), bool(m[6])))
            if on:
                log.append((len(stack), m[7], m[8].strip()))
    return top, bodies, log


def replay(top, bodies, size=None, top_sites=None):
    size = top[1] if size is None else size
    total, log = [size], []

    def body(name, sites, depth, budget):
        start = budget
        for i, (callee, cost, force) in enumerate(sites):
            if depth > 8:
                log.append((depth, callee, 'CALL (depth)')); continue
            if not force and budget < cost and cost > 40:
                log.append((depth, callee, 'CALL (budget)')); continue
            if not force and total[0] > 35000:
                log.append((depth, callee, 'CALL (total)')); continue
            log.append((depth, callee, 'CALL (dropped)' if callee in DROPPED else 'inline'))
            if not force:
                total[0] += cost
                if cost > 40:
                    budget -= cost
            if callee in DROPPED:
                continue
            share = int(budget / (len(sites) - i))
            if callee not in bodies:
                log.append((depth + 1, callee, 'UNKNOWN BODY')); continue
            used = body(callee, bodies[callee], depth + 1, share)
            if not force:
                budget -= used; total[0] += used
        return start - budget
    body(top[0], top_sites or bodies[top[0]], 1, min(35000, max(1000, 2 * size)))
    return log


def short(n):
    m = re.match(r'\?\??([\w$]+)', n)
    return (m[1] if m else n) + ('/' + n[-14:] if n.startswith('?assign') or n.startswith('??0') else '')


def outcome(log):
    """Calls left per top-level site."""
    out = []
    for d, n, v in log:
        if d == 1:
            out.append([short(n) + ('' if v == 'inline' else ' CALLED')])
        elif v != 'inline':
            out[-1].append(short(n) + ('?' if v == 'UNKNOWN BODY' else ''))
    return out


if __name__ == '__main__':
    top, bodies, log = parse(sys.argv[1], sys.argv[2])
    print(top)
    mine = replay(top, bodies)
    print('replay equals trace:', mine == log, len(log), 'decisions')
    if len(sys.argv) < 4:
        for s in outcome(mine): print('  ', s[0], '| calls:', ', '.join(s[1:]) or '-')
    else:
        last = None
        for size in range(int(sys.argv[3]), int(sys.argv[4])):
            o = outcome(replay(top, bodies, size))
            if o != last:
                print('size', size)
                for i, s in enumerate(o):
                    if last is None or s != last[i]: print('    site', i + 1, s[0], '| calls:', ', '.join(s[1:]) or '-')
                last = o
