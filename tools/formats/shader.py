"""Shaders, data/shaders/*.sha (docs/formats/media.md): LoadShaderFile 0x4a3930 passes the text to the renderer DLL unread."""
from common import Report, run


def parse(data):
    """The file is an effect source of Direct3D 8 (D3DX): text with comments. Returns (textures, techniques) declared."""
    text = data.decode("ascii")
    code = "\n".join(line.split("//")[0] for line in text.splitlines()).split()
    return code.count("texture"), code.count("technique")


def _check(asset, data, report):
    textures, techniques = parse(data)
    report.expect(techniques > 0, "no technique")


def check(files):
    report = run(Report("shader"), files.select(lambda a: a.leaf.endswith(".sha")), _check)
    report.note("text for the renderer DLL (bbdx8.dll); its grammar is Direct3D's, not the game's")
    return report
