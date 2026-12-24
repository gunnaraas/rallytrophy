import re,sys
def body(f):
    blk=[]
    for l in open(f,errors='replace'):
        if l.startswith('@@'): blk.append([l.split()[1],[]])
        elif l[0]!='@' and blk: blk[-1][1].append(l.rstrip())
    b=max((b for b in blk if b[0]=='107281cd'),key=lambda b:len(b[1]))
    return list(reversed(b[1]))
def nums(f,t_all):
    """t_all: list of the build's 12 sums as [(offa,offb)*3] in code order; returns numbers by axis from products with field/field"""
    pr=[];g=[]
    for l in body(f):
        if ' op16f ' in l:
            rhs=l.split('<-')[1]; q=re.findall(r'(\[14c sym0 \+0 B=)?[rt][0-9a-f]+:1\w+\{(\d+)/(\d)[^}]*\}',rhs)
            g.append([(int(b),bool(a)) for a,b,c in q][:2])
        if ' op161 ' in l: pr.append(g[-3:]); g=[]
    return pr
def key(a,b): return (max(a,b)+2*min(a,b))%2048
def table(f,sums,role):
    """prints field numbers for prod/axes; matches products to axes by key order (code order = key order)"""
    P=nums(f,None); 
    for nm,ix in (('prod',(6,7,8)),('axes',(9,10,11))):
        pos={};rows=[]
        for i in ix:
            pp=[(a[0],b[0]) for a,b in P[i]]; pp.sort(key=lambda p:-key(*p)); rl=role(sums[i]).split(); r={}
            for (a,b),x in zip(pp,rl):
                big,small=max(a,b),min(a,b); p,q=(big,small) if x[0]=='P' else (small,big)
                pos.setdefault(x[1],set()).add(p); r[x[1]]=q
            rows.append(tuple(r.get(c) for c in 'xyz'))
        print('   ',nm,'pos',tuple(sorted(pos.get(c,[])) for c in 'xyz'),'R',rows[0],'U',rows[1],'F',rows[2])
def temps(f):
    """squares op16f x*x where the operand is a register temp: numbers in trace order"""
    o=[]
    for l in body(f):
        m=re.search(r' op16f .*<- (?:\S*:)?14a\{(\d+)/(\d)[^}]*\}\S*, (?:\S*:)?14a\{(\d+)/',l)
        if m and m[1]==m[3] and int(m[1])>30: o.append(f'{m[1]}/{m[2]}')
    return ' '.join(o)
