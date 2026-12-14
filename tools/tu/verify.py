import sys,collections
new=sys.argv[1];olds=sys.argv[2:]
def cm(p): return collections.Counter(l.rstrip() for l in open(p,errors='replace') if l.strip().startswith('//'))
o=collections.Counter()
for p in olds: o+=cm(p)
n=cm(new)
print('missing (old not in new):');[print('  ',repr(k),v) for k,v in (o-n).items()]
print('added (new not in old):');[print('  ',repr(k)[:140],v) for k,v in (n-o).items()]
