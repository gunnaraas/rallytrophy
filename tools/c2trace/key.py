"""Low 16 bits of the VC6 commutative-operand sort key (c2.dll 0x1070db59); larger key = first operand.

Full key: depth << 24 | node count << 16 | these bits. Constants have count 0. A symbol with a single definition uses the
hash of that defining expression instead of its own number.
"""
def leaf(i): h=(i>>16)^(i&0xffff); return (((h<<5)>>16)^((h&0x7ff)<<5))&0xffff
def var(i): return (i<<6)&0xffff           # storage type 3 symbols
def mem(basekey,disp=0,op=0x14c): d=disp&0xffffffff; return ((((d>>16)^(d&0xffff))-0x145+op)+basekey*0x100)&0xffff


# 2026-12-22 (iteration 313): keys of whole operands, checked against traced keys by the self-test below.
def field(i): return 0x10000 | leaf(i)     # field of a frame local: its own symbol number i, larger number first (i << 5)
def deref(i, temp=False, disp=0): return 0x10000 | mem(var(i) if temp else leaf(i), disp)  # [symbol i + disp]


def first_mentions(names, start, block):
    """Symbol numbers of `names` in order of first mention, from `start`; after a multiple of 32 the pool goes on at `block`."""
    n, c = {}, start
    for x in names:
        if x not in n:
            n[x] = c
            c = block if c % 32 == 31 else c + 1
    return n


if __name__ == "__main__":
    # ReflectionUpdater::Update, invProd sums: numbers 22.. with the next block at 224 (traced low 16 bits)
    n = first_mentions("m0 m12 m2 m14 m1 m13 out12 m4 m5 m6 out13 m9 m10 m8".split(), 22, 224)
    assert (n["m0"], n["m13"], n["m6"], n["out13"], n["m9"], n["m8"]) == (22, 27, 31, 224, 225, 227)
    assert [leaf(n[x]) for x in ("m0", "m12", "m2", "m14", "m9", "m8")] == [0x2c0, 0x2e0, 0x300, 0x320, 0x1c20, 0x1c60]
    # CarBody::ResolveContacts, contact fields through temporaries and matrix rows through inlined parameters
    assert [mem(var(i)) for i in (2087, 1952, 2125, 2100)] == [0xc007, 0x0007, 0x4007, 0x0007]
    assert [mem(leaf(i)) for i in (496, 503, 483, 454)] == [0x0007, 0xe007, 0x6007, 0xc007]
    assert (deref(2087, True), deref(503), field(23)) == (0x1c007, 0x1e007, 0x102e0)
    print("ok")
