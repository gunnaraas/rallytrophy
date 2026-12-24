import shutil,sys,re,subprocess,difflib,os,concurrent.futures as cf
W='REPO/'; sys.path[:0]=[W+'tools',W+'tools/c2trace']
import vscan,inlsim
from match import marked_functions
A=0x4137c0; F='src/unk_40c790.cpp'; base=open(W+F).read()
H=open(W+'include/rallytrophy.h').read()
INL='107180fd,107181a8,107181e3,1071870d,10718765,10718890,10718bf5,10762258'
WEB='10733b7b,107237f9,10724a85,107204d6,10721785,10725b42,107330fd'
def rep(s,*prs):
    for a,b in prs:
        assert s.count(a)==1,(s.count(a),a); s=s.replace(a,b)
    return s
def hdr(src,**files):  # inline a changed header: a dir with the changed copies in front
    return src
def build(name,src,hdrs={}):
    d=W+'build/vscan/ie_'+name; os.makedirs(d,exist_ok=True); open(d+'/u.cpp','w').write(src)
    inc=f'Z:{W}include'
    if hdrs:
        shutil.rmtree(d+'/inc',ignore_errors=True); shutil.copytree(W+'include',d+'/inc'); inc='inc'
        for h,t in hdrs.items(): open(d+'/inc/'+h,'w').write(t)
    if os.path.exists(d+'/u.obj'): os.remove(d+'/u.obj')
    p=subprocess.run([W+'tools/vc6.sh','cl',*vscan.FL,'/I',inc,'/I',f'Z:{W}src','/Fpu.pch','/Fou.obj','u.cpp'],cwd=d,capture_output=True,text=True,timeout=90)
    if not os.path.exists(d+'/u.obj'): return name,None,p.stdout[-600:]
    sym=next(n for a,n,_ in marked_functions(W+F) if a==A); o=d+'/u.obj'
    r=vscan.compare(o,sym,vscan.pe,vscan.RL,A,vscan.original_size(o,sym,A,vscan.pe),None)
    df=[x for x in difflib.unified_diff(r[0],r[1],lineterm='',n=0) if x[0] in '+-' and x[:3] not in('+++','---')]
    return name,(len(df),r[2:],df),None
def run(vs,show=0,n=6):
    with cf.ThreadPoolExecutor(4) as ex: res=list(ex.map(lambda kv:build(kv[0],*(kv[1] if isinstance(kv[1],tuple) else (kv[1],))),vs.items()))
    for nm,r,e in res:
        print(nm, 'FAIL '+e if r is None else (r[0],r[1]), '' if r is None or not show else ' | '.join(r[2][:show]))
    return {a:b for a,b,c in res}
