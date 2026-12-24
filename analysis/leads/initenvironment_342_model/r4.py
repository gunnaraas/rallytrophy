from t1 import *; from sz import *
lf=('scene.HasLensFlare()','scene.lensFlare'); pc=('scene.GetParticleColor()','scene.particleColor')
def gw(s): return s.replace('scene.GetWeatherEffect()','scene.weatherEffect')
P=gw(rep(base,lf,pc))
FN="void Stage::InitEnvironment(const std::string& dir)\n{\n"
def pre(s,code): return rep(s,(FN,code+"\n"+FN))
i0=P.index("    Sprite::SetColor(sprite6b4.emissive"); i1=P.index("}\n",i0)
G=P[i0:i1]
def glow(helper,calls): return pre(P[:i0]+calls+P[i1:],helper)
body="Sprite::SetColor(s.emissive, 0, 0, 0, 0); s.unkb8 = -1; s.srcBlend = 2; s.destBlend = 2; s.materialSources = 0xb; Sprite::SetColor(s.ambient, 0, 0, 0, 0); s.flags = 2; s.fogColorMode = 1;"
V={}
V['glowref']=glow("static inline void InitGlow(Sprite& s) { "+body+" }","    InitGlow(sprite6b4);\n    InitGlow(sprite788);\n")
V['glowptr']=glow("static inline void InitGlow(Sprite* p) { Sprite& s = *p; "+body+" }","    InitGlow(&sprite6b4);\n    InitGlow(&sprite788);\n")
V['glowparam']=glow("static inline void InitGlow(Sprite& s, int blend, int sources) { "+body.replace("Blend = 2","Blend = blend").replace("0xb;","sources;")+" }","    InitGlow(sprite6b4, 2, 0xb);\n    InitGlow(sprite788, 2, 0xb);\n")
D=re.search(r"            mapKey\[4\] = .*?locKey\[5\] = kDigits\[i % 10\];\n",P,re.S)[0]
V['dighelp']=pre(P.replace(D,"            SetNumber(mapKey, i);\n            SetNumber(sizeKey, i);\n            SetNumber(locKey, i);\n"),"static inline void SetNumber(char* key, int n) { key[4] = kDigits[n / 10]; key[5] = kDigits[n % 10]; }")
V['dighelp2']=pre(P.replace(D,"".join(f"            {k}[4] = Digit(i / 10);\n            {k}[5] = Digit(i % 10);\n" for k in('mapKey','sizeKey','locKey'))),"static inline char Digit(int n) { return kDigits[n]; }")
V['digchain']=P.replace(D,"            locKey[4] = sizeKey[4] = mapKey[4] = kDigits[i / 10];\n            locKey[5] = sizeKey[5] = mapKey[5] = kDigits[i % 10];\n")
import re as _r
def blend(s):
    return _r.sub(r"(\S+?)(\.|->)srcBlend = (\w+);\n\s+\S+destBlend = (\w+);",r"SetBlend(&(\1), \3, \4);".replace("&(","&("),s)
b=P[P.index(FN):]
def subbody(f): return P[:P.index(FN)]+f(b)
def fb(s): 
    s=_r.sub(r"(sprites908\[0\]|sprite6b4|sprite788)\.srcBlend = (\w+);\n\s+\S+destBlend = (\w+);",r"SetBlend(&\1, \2, \3);",s)
    return _r.sub(r"(sprite9dc|sprite9e0)->srcBlend = (\w+);\n\s+\S+destBlend = (\w+);",r"SetBlend(\1, \2, \3);",s)
V['blend']=pre(subbody(fb),"static inline void SetBlend(Sprite* s, int src, int dst) { s->srcBlend = src; s->destBlend = dst; }")
V['cacheget']=pre(subbody(lambda s:s.replace("&texCache","&Cache(this)").replace("texCache.Load","Cache(this).Load")),"static inline TextureCacheState& Cache(Stage* s) { return s->texCache; }")
V['cachearg']=pre(subbody(lambda s:s.replace("&texCache","Cache(this)")),"static inline TextureCacheState* Cache(Stage* s) { return &s->texCache; }")
V['skyget']=pre(subbody(lambda s:s.replace("this->sky->SetBase","GetSky(this)->SetBase").replace("this->sky->AddLayer","GetSky(this)->AddLayer")),"static inline Sky* GetSky(Stage* s) { return s->sky; }")
if __name__=='__main__': probes(V)
