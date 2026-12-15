#!/usr/bin/env python3
# renum.py SRC.cpp : rebind `// SYMBOL: _$E<n>` anchors to the _$E symbols of build/obj/<name>.obj by exact bytes
import re,sys,csv,subprocess,os,ast
ROOT=os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
src=sys.argv[1];dry='--dry' in sys.argv
name=os.path.splitext(os.path.basename(src))[0]
obj=f'{ROOT}/build/obj/{name}.obj'
exe=f'{ROOT}/orig/RallyTrophy.exe'
sizes={}
for fn in('functions.csv','functions_extra.csv'):
    for r in csv.DictReader(open(f'{ROOT}/analysis/{fn}')): sizes[int(r['entry'],16)]=int(r['size'])
ent=sorted(sizes)
def lim(a):
    l=[e for e in ent if e>a]; return str(l[0]-a) if l else ''
def cmp(sym,a):
    r=subprocess.run([sys.executable,'-I',f'{ROOT}/tools/objcmp.py',obj,sym,exe,hex(a),str(sizes[a]),lim(a)],capture_output=True,text=True)
    return r.returncode==0
r=subprocess.run([sys.executable,'-I',f'{ROOT}/tools/objcmp.py',obj,'__nosuch__',exe,'0x401000','1'],capture_output=True,text=True)
m=re.search(r'defined: (\[.*\])',r.stdout+r.stderr)
syms=ast.literal_eval(m.group(1))
E=sorted({int(s[3:]) for s in syms if re.fullmatch(r'_\$E\d+',s)})
lines=open(src).read().split('\n')
anch=[]
for i,l in enumerate(lines):
    m=re.match(r'\s*//\s*SYMBOL:\s*_\$E(\d+)\s*$',l)
    if m:
        j=i-1
        while j>=0 and not re.search(r'FUNCTION: RALLYTROPHY 0x',lines[j]): j-=1
        a=int(re.search(r'0x([0-9a-fA-F]+)',lines[j]).group(1),16)
        anch.append((a,i,int(m.group(1))))
anch.sort()
used=set();res=[];last=-1
for a,i,old in anch:
    ok=None
    for e in E:
        if e in used or e<=last: continue
        if cmp(f'_$E{e}',a): ok=e;break
    res.append((a,i,old,ok))
    if ok is not None: used.add(ok);last=ok
for a,i,old,ok in res: print(hex(a),'E%d'%old,'->',ok)
if not dry:
    for a,i,old,ok in res:
        if ok is not None and ok!=old: lines[i]=re.sub(r'_\$E\d+','_$E%d'%ok,lines[i])
    open(src,'w').write('\n'.join(lines))
