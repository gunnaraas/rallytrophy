import pickle,itertools,collections
from pads import sc
import multiprocessing as mp
ops,C,late,N0=pickle.load(open('dlA.pkl','rb'))
DP=[98,101,103,112,115,117,126,130,132,209,212,214]; LP=[37,47,53]; XP=[21,22]
SK=[(k,x) for k,x,_ in ops if k!='t']; GT=[0]*(len(SK)+1); g=0; LI=None
for k,x,i in ops:
    if late[0] and i>=late[0] and LI is None: LI=g
    if k=='t': GT[g]+=x
    else: g+=1
ownend=min(i for i,(k,x) in enumerate(SK) if k=='f'); ca=[i for i,(k,x) in enumerate(SK) if k=='a']
OWN=ca[12]; MID=[i for i in ca if i>ownend][0]
def run(gt,ins):
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; N={}
    for i in range(len(gt)):
        if i==LI: G+=late[1]
        x=gt[i]
        while x:
            if nt==et: nt=G;et=G=G+32
            d=min(x,et-nt); nt+=d; x-=d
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
    N['g']=G; return N
def work(a):
    d,l,x=a; gt=GT[:]; r=[]
    for ps,n in ((DP,d),(LP,l),(XP,x)):
        for p in ps: gt[p]+=n
    for o in range(32):
        for m in ((0,4,8,12,16,20,24,28) if o else range(32)):
            N=run(gt,{OWN:o,MID:m}); s=sc(C,N); r.append((s.count('x')+s.count('f'),o+m,s,a,o,m,N['g']))
    return r
if __name__=='__main__':
    print(sc(C,run(GT,{})),LI)
    with mp.Pool(6) as p: R_=[z for q in p.imap_unordered(work,[(d,l,x) for d in range(9) for l in range(10) for x in range(7)],8) for z in q]
    print(len(R_),collections.Counter(r[0] for r in R_)); R_.sort()
    print(collections.Counter(r[2] for r in R_).most_common(16))
    print('no shift:'); [print(r) for r in [r for r in R_ if r[1]==0][:12]]
    print('best:'); [print(r) for r in R_[:25]]
