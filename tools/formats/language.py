"""data/language/language_<name>.txt and credits.txt (docs/formats/language.md): LoadLanguageTexts 0x405090, LoadCredits 0x4262b0."""
from common import FormatError, Report, run

TEXT_COUNT = 0x1A3          # g_languageTexts: the program reads exactly this many lines


def parse_texts(data):
    """File::ReadLine 0x4a5ee0: leading CR and LF are skipped, so an empty line does not count as a text."""
    lines = [line for line in data.replace(b"\r", b"\n").split(b"\n") if line]
    if len(lines) < TEXT_COUNT:
        raise FormatError("%d texts, the program needs %d" % (len(lines), TEXT_COUNT))
    return lines[:TEXT_COUNT], lines[TEXT_COUNT:]


def parse_credits(data):
    """Returns [(text, flags)]; '\\' makes the next byte a flag of the line, CR is skipped, LF ends the line."""
    lines, text, flags, escaped = [], bytearray(), bytearray(), False
    for byte in data:
        if byte == 13:
            continue
        if byte == 10:
            lines.append((bytes(text), bytes(flags)))
            text, flags, escaped = bytearray(), bytearray(), False
        elif escaped:
            flags.append(byte)
            escaped = False
        elif byte == 92:
            escaped = True
        else:
            text.append(byte)
    return lines, len(text) + len(flags)


def _check(asset, data, report):
    if asset.leaf == "credits.txt":
        lines, lost = parse_credits(data)
        report.expect(not lost, "the last line has no line feed: %d bytes are dropped" % lost)
        report.flags |= {f for _, flags in lines for f in flags}
    else:
        try:
            texts, more = parse_texts(data)
        except FormatError as error:
            if not asset.superseded:
                raise
            report.note("%s: file of version 1.00 (%s)" % (asset.label, error))
            return
        report.left_over(sum(map(len, more)), "in lines after the last text")
        report.expect(max(map(len, texts)) < 1024, "a line of 1024 or more characters")


def check(files):
    report = Report("language")
    report.flags = set()
    run(report, files.select(lambda a: a.folder == "data/language" and a.leaf.endswith(".txt")), _check)
    report.note("credit flags used: %s" % " ".join(map(chr, sorted(report.flags))))
    return report
