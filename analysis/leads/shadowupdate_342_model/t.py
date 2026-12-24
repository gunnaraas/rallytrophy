import H
UHV=H.UH if "Vec3 position;" in H.UH else H.one(H.UH,'''    float pos[3];                  // 0x00
    float normal[3];               // 0x0c
''','''    Vec3 position;                 // 0x00
    Vec3 normal;                   // 0x0c
''')
def tr(n,src,so,v3,hook):
    r=H.comp(n,src,so,v3,hook=hook,keep=True,uh=UHV if '//UHV' in src else H.UH)
    if r[1] is None: raise Exception(r[2])
    return f'{H.X}/v/{n}/c2t.out'
def prof(a,b): return ''
