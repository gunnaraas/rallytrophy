from r8 import *
RC=U['Q_sizecc'][0].replace("std::string layer = path;","std::string layer(path);"); HH={'rallytrophy.h':h2}
def esc(s): return pre(s,"extern void Esc(int*);").replace("        int rings = config.GetInt(\"NumberOfRings\");\n","        int rings = config.GetInt(\"NumberOfRings\");\n        if (0) Esc(&rings);\n")
def blk(s,start): # own block from a statement to the end of the loop
    a=s.index(start); b=s.index("        }\n    }\n    if (scene.weatherEffect")+len("        }\n"); return s[:a]+"        {\n"+s[a:b]+"        }\n"+s[b:]
def thr(s):
    a=s.index("            throw std::runtime_error"); return s
Z={'esc':(esc(RC),HH),'esc_blk':(blk(esc(RC),"        int rings"),HH),'esc_blksky':(blk(esc(RC),"        this->sky = new Sky;"),HH)}
if __name__=='__main__':
    r=wprobes(Z)
    for k in Z:
        if r[k]: print(k); print('\n'.join([x for x in r[k][2] if not re.search('j[a-z]+ +0x',x)][:44]))
