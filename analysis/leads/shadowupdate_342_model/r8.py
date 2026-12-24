from H import *
from r3b import tr
def dm(s,k,at='    SceneTransform invBody, invCam, prod, invProd;\n'):
    return one(s,at,at+''.join(f'    int zz{i}; zz{i} = {i};\n' for i in range(k)))
if __name__=='__main__': tr({f'd{k}':dm(Esrc,k) for k in (8,16,19,20,21,24)})
