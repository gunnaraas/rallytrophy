import re,glob,os,sys
R=re.compile(r'(?:FUNCTION|NONMATCHING|STUB)\w*:\s*RALLYTROPHY\s+0x([0-9a-fA-F]+)')
ex={'unk_41c390.cpp','unk_41d7d0.cpp'}
m=[]
for f in glob.glob('src/*.cpp'):
    for l in open(f,errors='ignore'):
        r=R.search(l)
        if r: m.append((int(r.group(1),16),os.path.basename(f)))
m.sort()
m=[x for x in m if 0x401000<=x[0]<0x460000]
runs=[]
for a,f in m:
    if runs and runs[-1][0]==f: runs[-1][2]=a;runs[-1][3]+=1
    else: runs.append([f,a,a,1])
seen={}
for i,r in enumerate(runs): seen.setdefault(r[0],[]).append(i)
print("runs:")
for r in runs: print(f"{r[1]:x}-{r[2]:x} {r[0]} n={r[3]}")
print("INTERLEAVE:")
for f,ix in seen.items():
    if len(ix)>1:
        lo,hi=ix[0],ix[-1]
        print(f, "runs",len(ix), "span",hex(runs[lo][1]),hex(runs[hi][2]),"between:",sorted({runs[k][0] for k in range(lo,hi+1)}-{f}))
