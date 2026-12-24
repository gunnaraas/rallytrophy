# vscan.py: compile many source variants of one file in parallel and score one function against the original.
# In the diff lines `-` is the ORIGINAL and `+` is the variant.
# usage (from a script): sys.path.insert(0, "tools/c2trace"); from vscan import scan
#   scan("tag", "src/x.cpp", 0x419f30, {"name": variant_source, ...}, base_source, show=4); objects stay in build/vscan/tag_name/
import os,sys,subprocess,difflib,time,concurrent.futures as cf
R=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))); sys.path.insert(0,R+'/tools')
from match import TARGET_EXE,marked_functions
from objcmp import PE,relocations
from triage import compare,original_size
C=R+'/build/vscan'
FL='/nologo /c /O2 /Oa /G6 /W3 /GX /YX'.split()
pe=PE(TARGET_EXE); RL=relocations(pe)
def cc(tag,n,src):
    d=f'{C}/{tag}_{n}'; os.makedirs(d,exist_ok=True); open(d+'/u.cpp','w').write(src)
    if os.path.exists(d+'/u.obj'): os.remove(d+'/u.obj')
    p=subprocess.run([R+'/tools/vc6.sh','cl',*FL,'/I',f'Z:{R}/include','/I',f'Z:{R}/src','/Fpu.pch','/Fou.obj','u.cpp'],cwd=d,capture_output=True,text=True,timeout=55)
    return n,(d if os.path.exists(d+'/u.obj') else None),p.stdout.strip()[-110:]
def scan(tag,file,addr,variants,base,show=0,quiet=True,exact=None):
    sym=next(n for a,n,_ in marked_functions(f'{R}/{file}') if a==addr)
    t=time.time()
    with cf.ThreadPoolExecutor(6) as ex: res=list(ex.map(lambda kv:cc(tag,*kv),dict(base=base,**variants).items()))
    out={}
    for n,d,e in res:
        if not d: print('FAIL',n,e.replace('\n',' ')); continue
        o=d+'/u.obj'; os_=original_size(o,sym,addr,pe); r=compare(o,sym,pe,RL,addr,os_,None); a,b=r[0],r[1]
        df=[x for x in difflib.unified_diff(a,b,lineterm='',n=0) if x[0] in '+-' and x[:3] not in('+++','---')]
        out[n]=df
    b=out['base']; print(f'{len(res)} compiled in {time.time()-t:.0f}s; base {len(b)} diff lines; same as base: {sum(v==b for v in out.values())-1}')
    for n,v in sorted(out.items(),key=lambda kv:len(kv[1])):
        if v!=b: print('*** EXACT' if not v else '   ',n,len(v),(' | '.join(v[:show]) if show else ''))
    return out
