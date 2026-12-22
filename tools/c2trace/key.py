"""Low 16 bits of the VC6 commutative-operand sort key (c2.dll 0x1070db59); larger key = first operand.

Full key: depth << 24 | node count << 16 | these bits. Constants have count 0. A symbol with a single definition uses the
hash of that defining expression instead of its own number.
"""
def leaf(i): h=(i>>16)^(i&0xffff); return (((h<<5)>>16)^((h&0x7ff)<<5))&0xffff
def var(i): return (i<<6)&0xffff           # storage type 3 symbols
def mem(basekey,disp=0,op=0x14c): d=disp&0xffffffff; return ((((d>>16)^(d&0xffff))-0x145+op)+basekey*0x100)&0xffff
