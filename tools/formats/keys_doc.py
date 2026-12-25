#!/usr/bin/env python3
"""Compares docs/formats/config-keys.md with the ConfigKey arrays in src/ (names and types); needs no game file.

usage: python3 -I keys_doc.py        exit status 1 on any difference

A key in the document may be a pattern: <S> and <S15> are the surfaces, [1-6] is one digit, <00-31> a counted number with leading zeros, <1-10> one without,
(A/B) one of these words. "Keys: `NAME` (N)" above a table names the array of the source."""
import itertools
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TYPES = {"STRING": "string", "INT": "int", "FLOAT": "float", "VECTOR2": "2 floats", "VECTOR3": "3 floats", "VECTOR4": "4 floats"}


SURFACES = ["%s%d" % (kind, n) for kind, count in (("R", 5), ("T", 10), ("S", 5)) for n in range(count)]


def expand(pattern):
    """Every key name that a pattern of the document stands for, in counting order."""
    parts = []
    for text in re.split(r"(\[[^]]+\]|<\d+-\d+>|<S>|<S15>|\([^)]+\))", pattern):
        if text in ("<S>", "<S15>"):
            parts.append(SURFACES[:15] if text == "<S15>" else SURFACES)
        elif text[:1] == "[":
            inner = text[1:-1]
            span = re.fullmatch(r"(\d)-(\d)", inner)
            parts.append([str(n) for n in range(int(span[1]), int(span[2]) + 1)] if span
                         else [c for c in re.sub(r"(\d)-(\d)", lambda m: "".join(map(str, range(int(m[1]), int(m[2]) + 1))), inner)])
        elif text[:1] == "<":
            low, high = text[1:-1].split("-")
            width = len(low) if len(low) == len(high) else 0
            parts.append([str(n).zfill(width) for n in range(int(low), int(high) + 1)])
        elif text[:1] == "(":
            parts.append(text[1:-1].split("/"))
        else:
            parts.append([text])
    return ["".join(p) for p in itertools.product(*parts)]


def document_tables(text):
    """{array name: {key: type}} of the document. A row may list several patterns and one type, or one type for each."""
    tables, now = {}, None
    for line in text.split("\n"):
        if line.startswith("## "):
            now = None
        head = re.search(r"Keys: `(\w+)`", line)
        if head:
            now = tables.setdefault(head[1], {})
        elif now is not None and line.startswith("| `"):
            cells = [c.strip() for c in line.split("|")]
            patterns, types = re.findall(r"`([^`]+)`", cells[1]), [t.strip() for t in cells[2].split(",")]
            for i, pattern in enumerate(patterns):
                for key in expand(pattern):
                    if key in now:
                        raise ValueError("%s is in two rows" % key)
                    now[key] = types[i] if len(types) == len(patterns) else types[0] if len(types) == 1 else "?"
    return tables


def source_tables(folder):
    """{array name: {key: type}} of every ConfigKey array with literal entries."""
    tables = {}
    for name in sorted(os.listdir(folder)):
        with open(os.path.join(folder, name), encoding="latin-1") as f:
            text = re.sub(r"//[^\n]*", "", f.read())
        for found in re.finditer(r"ConfigKey (\w+)\[\w*\]\s*=\s*\{(.*?)\}\s*;", text, re.S):
            entries = re.findall(r'\{\s*"([^"]+)",\s*(?:CONFIG_(\w+)|(\d))\s*\}', found[2])
            if entries:
                numbered = list(TYPES.values())
                tables[found[1]] = {k: TYPES[t] if t else numbered[int(n)] for k, t, n in entries}
    return tables


def compare(document, source):
    out = []
    for name in sorted(set(document) | set(source)):
        if name == "g_rallyInfoKeys" and source.get(name) == source.get("g_trackInfoKeys"):
            continue                        # the second reader of info.ini has its own copy of the table
        if name not in document or name not in source:
            out.append("%s: only in the %s" % (name, "source" if name in source else "document"))
            continue
        doc, src = document[name], source[name]
        out += ["%s: %s is not in the document" % (name, k) for k in src if k not in doc]
        out += ["%s: %s is not in the source" % (name, k) for k in doc if k not in src]
        out += ["%s: %s is %s in the document, %s in the source" % (name, k, doc[k], src[k]) for k in src if doc.get(k, src[k]) != src[k]]
    return out


def main():
    with open(os.path.join(ROOT, "docs", "formats", "config-keys.md"), encoding="utf-8") as f:
        document = document_tables(f.read())
    source = source_tables(os.path.join(ROOT, "src"))
    findings = compare(document, source)
    print("\n".join(findings + ["%d tables, %d keys in the source, %d differences" % (
        len(source), sum(map(len, source.values())), len(findings))]))
    return 1 if findings else 0


if __name__ == "__main__":
    sys.exit(main())
