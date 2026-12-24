# replay of the web number allocator (LIFO reuse) with inserted / removed webs
import re,sys
def load(fn):
    ev=[];cur={};n=0;split=None
    for l in open(fn,errors='replace'):
        m=re.match(r'@V split (.*)',l)
        if m: split=[cur[int(x)] for x in m[1].split()]; continue
        m=re.match(r'@L (new|free) (\{\S+\}) web (\d+)(?: from ([vs]\d+))? from (.*)',l)
        if not m: continue
        k,ty,w,c,st=m[1],m[2],int(m[3]),m[4] or '',m[5]
        if k=='new':
            n+=1; id=(n,ty+c); src=None
            if '10720d43' in st: src=[s for s in split if s[1]==id[1]][0]
            cur[w]=id; ev.append(['new',id,src,'I' if '10720d43' in st else 'X' if '10721465' in st or '10721530' in st else 'S',w])
        else:
            ev.append(['free',cur.pop(w),None,'B' if '10720628' in st else 'M' if '10725b79' in st else 'S',w])
    return ev
def run(ev):
    num={};free=[];nx=1;i=0;last={}
    while i<len(ev):
        e=ev[i]
        if e[0]=='new' and e[3]=='I' or e[0]=='free' and e[3] in 'B':
            j=i
            while j<len(ev) and ev[j][0]==e[0] and ev[j][3]==e[3]: j+=1
            g=ev[i:j]; g=sorted(g,key=lambda x:num[x[2]] if e[0]=='new' else num[x[1]])
        else: j=i+1; g=[e]
        for x in g:
            if x[0]=='new':
                if free: num[x[1]]=free.pop()
                else: num[x[1]]=nx; nx+=1
            else: free.append(num[x[1]])
        i=j
    return num
if __name__=='__main__':
    ev=load(sys.argv[1]); num=run(ev)
    bad=[(e,num[e[1]]) for e in ev if e[0]=='new' and num[e[1]]!=e[4]]; print(len(ev),'mismatch',len(bad),bad[:6])
