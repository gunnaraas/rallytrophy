from r7 import *
Q=rep(V['vec3loc'],("std::string layer(path);","std::string layer = path;"))
U={'Q':Q}
U['Q_sizeimp']=rep(Q,(L2,""),(A2,"ConfigVector2 size = config.GetVector2(sizeKey);"))
h2=rep(H,(C2,"struct ConfigVector2 { ConfigVector2() {} ConfigVector2(const ConfigVector2& o) { values[0] = o.values[0]; values[1] = o.values[1]; } ~ConfigVector2() {} float values[2]; };"))
U['Q_sizecc']=(U['Q_sizeimp'],{'rallytrophy.h':h2})
U['Q_tensones']=Q.replace(D,"            char tens = kDigits[i / 10];\n            char ones = kDigits[i % 10];\n"+"".join(f"            {k}[4] = tens;\n            {k}[5] = ones;\n" for k in('mapKey','sizeKey','locKey')))
U['Q_vec3dir']=rep(P,(L3,""),(A3,"const Vec3& loc = (const Vec3&)config.GetVector3(locKey);")).replace("loc.values[0], loc.values[1], loc.values[2]","loc.x, loc.y, loc.z")
if __name__=='__main__': wprobes(U)
