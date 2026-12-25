"""The .bmf model file (docs/formats/bmf.md): ModelFile::ModelFile 0x4af950 and the readers up to 0x4b2330."""
import array
import collections
import sys

from common import Cursor, FormatError, Report, run

Part = collections.namedtuple("Part", "name parent transform position meshOffset flags center radius min max")
Material = collections.namedtuple(
    "Material", "unk10 unk14 srcBlend destBlend unk0c ambient diffuse emissive specular power surfaceId effectKind alpha "
                "flags unkb4 name texture texture2 texture3")
Batch = collections.namedtuple("Batch", "tag material vertex_count triangle_count vertices triangles")
Mesh = collections.namedtuple("Mesh", "flags center radius min max vertices polys batches")
Node = collections.namedtuple("Node", "kind part extra mesh")
Track = collections.namedtuple("Track", "min max cell blocks")
VERTEX_WORDS = {"BATCH": 11, "BATCH2": 9}
TRIANGLE_WORDS = {"BATCH": 4, "BATCH2": 3}


class Model:
    def __init__(self):
        self.info = None
        self.materials = []
        self.nodes = []
        self.track = None
        self.skipped = []       # (tag, size) of the chunks that the game skips and this reader does not know


def words(kind, data):
    values = array.array(kind, data)
    if sys.byteorder == "big":
        values.byteswap()
    return values


def chunk(c):
    """The head of a chunk: returns its tag and a cursor over its payload; `c` is moved behind the chunk."""
    start = c.pos
    size = c.u32()
    tag = c.cstr()
    if size < c.pos - start or start + size > c.end:
        raise FormatError("chunk %r at %#x has size %d" % (tag, start, size))
    body = Cursor(c.data, c.pos, start + size)
    c.pos = start + size
    return tag, body


def expect_empty(c, tag):
    if c.left:
        raise FormatError("%d bytes left in the %s chunk that ends at %#x" % (c.left, tag, c.end))


def read_part(c):
    return Part(c.cstr(), c.i32(), c.unpack("16f"), c.vec3(), c.vec3(), c.i32(), c.vec3(), c.f32(), c.vec3(), c.vec3())


def read_material(c):
    ints = c.unpack("5i")
    colours = [c.vec3() for _ in range(4)]
    return Material(*ints, *colours, *c.unpack("f2if2i"), c.cstr(), c.cstr(), c.cstr(), c.cstr())


def read_mesh(c, material_count):
    flags, center, radius, low, high = c.i32(), c.vec3(), c.f32(), c.vec3(), c.vec3()
    vertices, polys, batches = None, None, []
    while c.left:
        tag, body = chunk(c)
        if tag == "VERTEXLIST":
            vertices = words("f", body.take(body.i32() * 12))
        elif tag == "POLYLIST":
            polys = words("I", body.take(body.i32() * 16))          # material and three corners
        elif tag in VERTEX_WORDS:
            material, nv, nt = body.unpack("3i")
            batches.append(Batch(tag, material, nv, nt, words("f", body.take(nv * 4 * VERTEX_WORDS[tag])),
                                 words("H", body.take(nt * 2 * TRIANGLE_WORDS[tag]))))
            step = TRIANGLE_WORDS[tag]
            for k in range(3):
                if nt and max(batches[-1].triangles[k::step]) >= nv:
                    raise FormatError("illegal vertex index")
            if not 0 <= material < material_count:
                raise FormatError("illegal material index in a batch")
        else:
            raise FormatError("unknown chunk %r in a MODEL chunk" % tag)
        expect_empty(body, tag)
    if polys and max(polys[0::4]) >= material_count:
        raise FormatError("illegal material index in a POLYLIST")
    return Mesh(flags, center, radius, low, high, vertices, polys, batches)


def read_node(tag, c, material_count):
    part = read_part(c)
    mesh = None
    if tag == "MESH":
        extra = (c.i32(),)
        inner, body = chunk(c)
        if inner != "MODEL":
            raise FormatError("BMF mesh chunk read failed")
        mesh = read_mesh(body, material_count)
    elif tag == "LIGHT":
        extra = c.unpack("i3ffi2fi4f")
    elif tag == "CAMERA":
        extra = c.unpack("3f")
    elif tag == "CAMERA2":
        extra = c.unpack("3fi")
    elif tag == "SCENE":        # skipped by the game
        extra = c.unpack("3i")
    else:
        raise FormatError("unknown node %r" % tag)
    expect_empty(c, tag)
    return Node(tag, part, extra, mesh)


def parse(data):
    model = Model()
    file = Cursor(data)
    tag, main = chunk(file)
    if tag != "MAIN":
        raise FormatError("BMF main chunk loading failed")
    while main.left:
        tag, c = chunk(main)
        if tag == "INFO":               # skipped by the game
            model.info = (c.u32(), c.cstr(), c.cstr())
            expect_empty(c, tag)
        elif tag == "MATERIALLIST":
            for _ in range(c.i32()):
                inner, body = chunk(c)
                if inner != "MATERIAL":
                    raise FormatError("BMF Material list chunk read failed")
                model.materials.append(read_material(body))
                expect_empty(body, inner)
            expect_empty(c, tag)
        elif tag == "HIERARCHY":
            for _ in range(c.i32()):
                inner, body = chunk(c)
                model.nodes.append(read_node(inner, body, len(model.materials)))
            expect_empty(c, tag)
        elif tag == "TRACK":
            bounds = c.vec3(), c.vec3(), c.vec3()
            blocks = []
            for _ in range(c.i32()):
                inner, body = chunk(c)
                if inner != "MODEL":
                    raise FormatError("unknown chunk %r in a TRACK chunk" % inner)
                blocks.append(read_mesh(body, len(model.materials)))
            expect_empty(c, tag)
            model.track = Track(*bounds, blocks)
        else:
            model.skipped.append((tag, c.left))
    return model, file.left


def meshes(model):
    out = [n.mesh for n in model.nodes if n.mesh]
    return out + model.track.blocks if model.track else out


def check_parents(nodes, report):
    """A parent is the N-th node that is not a SCENE, counted from 1; 0 = none."""
    placed = 0
    for node in nodes:
        report.expect(0 <= node.part.parent <= placed, "node %s: parent %d" % (node.part.name, node.part.parent))
        placed += node.kind != "SCENE"


def _check(asset, data, report):
    model, left = parse(data)
    report.left_over(left, "after MAIN")
    for tag, size in model.skipped:
        report.left_over(size, "in chunk " + tag)
    for m in model.materials:
        report.expect(1 <= m.srcBlend <= 13 and 1 <= m.destBlend <= 13, "material %s: blend" % m.name)
        report.finite(m.ambient + m.diffuse + m.emissive + m.specular + (m.power, m.alpha), "material " + m.name)
    check_parents(model.nodes, report)
    for node in model.nodes:
        report.finite(node.part.transform + node.part.position + node.part.meshOffset, "node " + node.part.name)
    for mesh in meshes(model):
        report.finite(mesh.center + mesh.min + mesh.max + (mesh.radius,), "mesh bounds")
        for b in mesh.batches:
            step = VERTEX_WORDS[b.tag]
            for k in range(3):
                axis = b.vertices[k::step]
                if axis:
                    report.expect(max(map(abs, axis)) < 1e6, "vertex coordinate")
        if mesh.vertices is not None and mesh.polys:
            count = len(mesh.vertices) // 3
            report.expect(max(max(mesh.polys[k::4]) for k in (1, 2, 3)) < count, "POLYLIST vertex index")


def check(files):
    return run(Report("bmf"), files.select(lambda a: a.leaf.endswith(".bmf")), _check)
