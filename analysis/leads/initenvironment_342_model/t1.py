import sys; sys.path.insert(0,'SCRATCH')
from v import *
C2="struct ConfigVector2 { ~ConfigVector2() {} float values[2]; };"; C3="struct ConfigVector3 { ~ConfigVector3() {} float values[3]; };"
hcc=rep(H,(C2,"struct ConfigVector2 { ConfigVector2() {} ConfigVector2(const ConfigVector2& o) { values[0] = o.values[0]; values[1] = o.values[1]; } ~ConfigVector2() {} float values[2]; };"),
 (C3,"struct ConfigVector3 { ConfigVector3() {} ConfigVector3(const ConfigVector3& o) { values[0] = o.values[0]; values[1] = o.values[1]; values[2] = o.values[2]; } ~ConfigVector3() {} float values[3]; };"))
L2="            const ConfigVector2& s2 = config.GetVector2(sizeKey);\n"; L3="            const ConfigVector3& l3 = config.GetVector3(locKey);\n"
A2="ConfigVector2 size = { s2.values[0], s2.values[1] };"; A3="ConfigVector3 loc = { l3.values[0], l3.values[1], l3.values[2] };"
simp=rep(base,(L2,""),(A2,"ConfigVector2 size = config.GetVector2(sizeKey);"),(L3,""),(A3,"ConfigVector3 loc = config.GetVector3(locKey);"))
