from s5 import *
import H
from s2 import U,Z,P,F,MEM,SOM
SO6=H.one(SOM,'    void SetUp(const Vec3& d)','    void SetUp(float x, float y, float z) { up.Set(x, y, z); }\n    void SetPosition(float x, float y, float z) { position.Set(x, y, z); }\n    void SetUp(const Vec3& d)')
U.update({'uS3':'axes.SetUp(0.0f, 1.0f, 0.0f);','uSV':'axes.SetUp(Vec3(0.0f, 1.0f, 0.0f));'})
Z.update({'zSet':'prod.position.Set(0.0f, 0.0f, 0.0f);','zS3':'prod.SetPosition(0.0f, 0.0f, 0.0f);'})
from s2 import form
def run(names,ex=lambda s:s,so=SO6,**k):
    it=[('_'.join(c),(ex(form(*c)),so)) for c in names]
    with mp.Pool(4,maxtasksperchild=1) as p: ds=p.starmap(get,it)
    for (n,a),d in zip(it,ds):
        if isinstance(d,str): print(n,'ERR',d)
        else:
            v=load(n,a); pre(v); t=fields(v).split('axes'); print(n,'raw',v.raw,'bad',v.bad,sc(cond(v),v.N),'axes',t[1])
    finepool(it,**k)
if __name__=='__main__':
    run(itertools.product(['uS3','uSV'],['zClr','zVec'],['p=','pSet'],['f=','fSet']))
