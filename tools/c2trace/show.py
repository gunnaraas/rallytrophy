# show.py TRACE LO HI [HOOK ...]: the largest function of a trace in source order, compact (line numbers count from the function start).
# The trace needs hook 1070592f; key bits are printed after ~, symbol numbers in {number/storage type}.
import re,sys
blk=[]
for l in open(sys.argv[1]):
    if l[0]=='@': blk.append([l.split()[1],l.split()[2],[]])
    elif blk: blk[-1][2].append(l.rstrip())
big=[b for b in blk if b[0]=='1070592f']; m=max(big,key=lambda b:len(b[2])); k=blk.index(m)
grp=blk[k:k+12]; lo,hi=int(sys.argv[2]),int(sys.argv[3]); hooks=sys.argv[4:] or ['107281cd']
c=lambda x: re.sub(r':14[9a]|\.[0-9a-f]+(?=~)|~0\b| sym0 \+0| s[0-9a-f]+(?=\])|k\d+\.\d+: ','',x)[:210]
seen=set()
for b in grp:
    if b[0] in hooks and b[0] not in seen:
        seen.add(b[0]) if b[0]!='1070592f' else None
        print('==',b[0],b[1],len(b[2]))
        for x in reversed(b[2]):
            n=int(x.split()[0])
            if lo<=n<=hi and '<-' in x: print(c(x))
