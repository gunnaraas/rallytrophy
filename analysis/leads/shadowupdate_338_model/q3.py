import pickle,itertools,collections,sys,time
from pads import sc
import multiprocessing as mp
ops,C,dl,N0=pickle.load(open('dl.pkl','rb'))
DP=[82,85,87,96,99,101,110,114,116,195,198,200]; LP=[147,167,183]; KP=[148,168,184]; XP=[20,21]
a1=[q for q,o in enumerate(ops) if o[0]!='t']  # skeleton index -> op index
SK=[(k,x) for k,x,_ in ops if k!='t']; GT=[0]*(len(SK)+1); g=0
for k,x,_ in ops:
    if k=='t': GT[g]+=x
    else: g+=1
ownend=min(i for i,(k,x) in enumerate(SK) if k=='f'); ca=[i for i,(k,x) in enumerate(SK) if k=='a']
OWN=ca[12]; MID=[i for i in ca if i>ownend][0]
def run(gt,ins):
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; N={}; TN=[]
    for i in range(len(gt)):
        x=gt[i]; 
        while x:
            if nt==et: nt=G;et=G=G+32
            d=min(x,et-nt); nt+=d; x-=d
        TN.append(nt-1)
        if i==len(SK): break
        for _ in range(ins.get(i,0)):
            if free: free.pop(); continue
            if n1==e1: n1=G;e1=G=G+32
            n1+=1
        k,z=SK[i]
        if k=='a':
            if free: N[z]=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                N[z]=n1; n1+=1
        elif z in N: free.append(N[z])
    N['g']=G; return N,TN
def mk(d,l,k,x):
    gt=GT[:]
    for ps,n in ((DP,d),(LP,l),(KP,k),(XP,x)):
        for p in ps: gt[p]+=n
    return gt
def work(a):
    d,l,k,x=a; gt=mk(*a); r=[]
    for o in range(32):
        for m in ((0,8,16,24) if o else range(32)):
            N,TN=run(gt,{OWN:o,MID:m}); s=sc(C,N); r.append((s.count('x')+s.count('f'),s,a,o,m,(TN[147]&1023,TN[167]&1023,TN[183]&1023),N['g']))
    return r
if __name__=='__main__':
    N,TN=run(GT,{}); print(sc(C,N),all(N[i]==N0[i] for i in N0),TN[147],TN[167],TN[183],N['g'])
    grid=[(d,l,k,x) for d in range(0,9) for l in range(0,10) for k in range(0,4) for x in range(0,8)]
    with mp.Pool(6) as p: R_=[z for q in p.imap_unordered(work,grid,8) for z in q]
    print(len(R_),collections.Counter(r[0] for r in R_)); R_.sort(key=lambda r:(r[0],r[3]+r[4],r[2]))
    print(collections.Counter(r[1] for r in R_).most_common(25))
    for r in R_[:40]: print(r)
