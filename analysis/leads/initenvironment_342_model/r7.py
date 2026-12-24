from r4 import *
V={}
CC={'rallytrophy.h':hcc}
cp=gw(rep(simp,lf,pc))
V['size_cc']=(rep(P,(L2,""),(A2,"ConfigVector2 size = config.GetVector2(sizeKey);")).replace("ConfigVector3 loc = { l3.values[0], l3.values[1], l3.values[2] };","ConfigVector3 loc = l3;"),CC)
V['skylocal']=rep(P,("        this->sky = new Sky;\n        this->sky->direction = vec1c;","        Sky* sky = new Sky;\n        this->sky = sky;\n        sky->direction = vec1c;")).replace("this->sky->SetBase","sky->SetBase")
V['glowlocal']=rep(P,("        layer += config.GetString(\"GlowMap\");","        const char* glow = config.GetString(\"GlowMap\");\n        layer += glow;"))
V['glowdirect']=rep(P,("        float glowSize = config.GetFloat(\"GlowSize\");\n",""),("&texCache, glowSize)","&texCache, config.GetFloat(\"GlowSize\"))"))
V['layerassign']=rep(P,("std::string layer(path);","std::string layer = path;"))
V['tensones']=P.replace(D,"            char tens = kDigits[i / 10];\n            char ones = kDigits[i % 10];\n"+"".join(f"            {k}[4] = tens;\n            {k}[5] = ones;\n" for k in('mapKey','sizeKey','locKey')))
V['calc']=P.replace(D,"            int tens = i / 10;\n            int ones = i % 10;\n"+"".join(f"            {k}[4] = kDigits[tens];\n            {k}[5] = kDigits[ones];\n" for k in('mapKey','sizeKey','locKey')))
V['ringsinloop']=rep(P,("        int rings = config.GetInt(\"NumberOfRings\");\n        path = \"data/global/flares/\";","        path = \"data/global/flares/\";")).replace("        for (int i = 0; i < rings; i++) {","        int rings = config.GetInt(\"NumberOfRings\");\n        for (int i = 0; i < rings; i++) {")
V['rcref']=rep(P,("SceneColor rc = scene.particleColor;","const SceneColor& rc = scene.particleColor;"))
V['vec3loc']=rep(P,(L3,""),(A3,"Vec3 loc((const Vec3&)config.GetVector3(locKey));")).replace("loc.values[0], loc.values[1], loc.values[2]","loc.x, loc.y, loc.z")
V['addappend']=P.replace("layer += config.GetString(mapKey);","layer = path + config.GetString(mapKey);").replace("            layer = path;\n","")
if __name__=='__main__': wprobes(V)
