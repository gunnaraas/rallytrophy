from group import *
import multiprocessing as mp
last={}
N0=go2({})
for i,n in N0.items():
    if i!='g': last[n]=i
KF,KR,KU=last[413],last[579],last[587]
def sim2(mv,c1,tm):
    """mv field->(event,order); c1: (op,count), tm: (op, +-count) temps at op"""
    n1,e1,nt,et,G=0,32,64,96,128; free=[]; N={}; at=collections.defaultdict(list)
    for f,(e,o) in mv.items(): at[OI[e]].append((o,T[f]))
    gone={T[f] for f in mv}; debt=0
    for q,(k,x,_) in enumerate(ops):
        l=[z for _,z in sorted(at.get(q,()))]
        for z in l+([None]*c1[1] if q==c1[0] else []):
            if free: v=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                v=n1;n1+=1
            if z is not None: N[z]=v
        if q==tm[0]:
            if tm[1]<0: debt=-tm[1]
            y=max(tm[1],0)
        else: y=0
        if k=='t': 
            d=min(debt,x); debt-=d; y+=x-d
        while y:
            if nt==et: nt=G;et=G=G+32
            d=min(y,et-nt); nt+=d; y-=d
        if k=='a':
            if x in gone: continue
            if free: N[x]=free.pop()
            else:
                if n1==e1: n1=G;e1=G=G+32
                N[x]=n1; n1+=1
        elif k=='f' and x in N: free.append(N[x])
    N['g']=G; return N
def sc(N):
    s=score(N); g=lambda k:N[T[k]]
    return s+' '+('.' if g('fx')<N[KF] else 'k')+('.' if g('rx')>N[KR] else 'k')+('.' if g('ux')<N[KU] else 'k')
bd=lambda s:sum(s.count(c) for c in 'xfk')
O=lambda f,*o:[(n,d) for n,d in o]
cur=('cur',{})
PX=[cur]+[(f'l1{n}',{'ppx':(1083,o),**({'prx':(1083,p)} if p is not None else {})}) for n,o,p in (('p',0,None),('rp',1,0),('pr',0,1))]+[('own',{'ppx':(61,0)})]+[('late',{'ppx':(2021,0)})]+[('l1after',{'ppx':(1097,0)}),('l1after_r',{'ppx':(1097,0),'prx':(1083,0)})]
UX=[cur,('u_m',{'pux':(551,1)}),('uf_m',{'pux':(551,1),'pfx':(551,2)}),('u_l1',{'pux':(1097,2)}),('uf_l1',{'pux':(1097,2),'pfx':(1097,3)})]
FX=[cur,('own_zyx',{'f'+c:(137,i) for i,c in enumerate('zyx')}),('own_xyz',{'f'+c:(137,i) for i,c in enumerate('xyz')}),('ownx',{'fx':(137,0)})]
UU=[cur,('own_zxy',{'u'+c:(145,i) for i,c in enumerate('zxy')}),('ownx',{'ux':(145,0)}),('own_xyz',{'u'+c:(145,i) for i,c in enumerate('xyz')})]
AX=[cur,('late',{'ax':(2033,0)}),('l1',{'ax':(1439,0)})]
own,mid,ml=OI[109],OI[368],OI[698]
def work(c):
    mv={}; r=[]
    for n,d in c: mv.update(d)
    for cp,cn in ((own,'o'),(mid,'m')):
        for a in range(0,34,1):
            for tp in (own,ml):
              for b in ((0,) if a else range(-40,41,2)):
                N=sim2(mv,(cp,a),(tp,b)); 
                s=sc(N); r.append((bd(s)+abs(N['g']-768)//32*.5,s,[n for n,_ in c],cn,a,'own' if tp==own else 'ml',b))
            for b in range(-32,33,4):
                N=sim2(mv,(cp,a),(ml,b)); s=sc(N); r.append((bd(s)+abs(N['g']-768)//32*.5,s,[n for n,_ in c],cn,a,'ml',b))
    r.sort(key=lambda t:t[0]); return r[:4]
if __name__=='__main__':
    print(sc(sim2({},(0,0),(0,0))))
    with mp.Pool(7) as p: R_=[x for l in p.imap_unordered(work,list(itertools.product(PX,UX,FX,UU,AX)),4) for x in l]
    R_.sort(key=lambda t:(t[0],str(t[2]))); print(len(R_),collections.Counter(r[0] for r in R_))
    pickle.dump(R_,open('t_Y/g3.pkl','wb'))
    seen=set()
    for r in R_:
        k=str(r[2])
        if k in seen: continue
        seen.add(k); print(r)
        if len(seen)>45: break
