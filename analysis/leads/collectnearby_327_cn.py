from v1 import *
s=open(R+'/src/unk_4581f0.cpp').read(); m=[(a,n) for a,n,_ in marked_functions(R+'/src/unk_4581f0.cpp') if a==0x4581f0][0]
h='static __forceinline void ScaleEdge(Vec3& edge, const float& lo, const float& hi)\n{\n    float width;\n    edge.x *= (width = hi - lo);\n    edge.y *= width;\n    edge.z *= width;\n}\n'
M='#define EXTEND(e, mn, mx) { float len = e; if (NEG(e)) mn += len; else mx += len; }\n#define NEG(f) (*(unsigned int*)&(f) & 0x80000000)\n'
k=s.index('void Car::CollectNearbyGeometry()'); a=s.index('    ax.x *= hi.x - lo.x;',k); b=s.index('    const float* trans = &body->position.x;\n    const float* point = (const float*)&lo;',a)
sc=''.join('    ScaleEdge(%s, lo.%s, hi.%s);\n'%(v,c,c) for v,c in(('ax','x'),('ay','y'),('az','z')))
t=s[:a]+sc+s[b:]; e='    Extend(ax, mn, mx);\n    Extend(ay, mn, mx);\n    Extend(az, mn, mx);\n'
j=s.rindex('\n}\n',0,k)+3
u=t.replace(e,''.join('    EXTEND(%s.%s, mn.%s, mx.%s);\n'%(v,c,c,c) for v in('ax','ay','az') for c in 'xyz'))
P=lambda x:(x[:j]+h+M+x[j:])
np=lambda x:x.replace('lo.y = (lo.y - 1.5f);','lo.y -= 1.5f;')
run({'base':s,'np':np(s),'u':P(u),'unp':P(np(u)),'tnp':P(np(t)),'unph':P(np(u)).replace('Vec3 mn, mx, h;','Vec3 mn, mx;').replace('    h.x = mx.x - mn.x;','    Vec3 h;\n    h.x = mx.x - mn.x;')},14,0x4581f0,m[1])
