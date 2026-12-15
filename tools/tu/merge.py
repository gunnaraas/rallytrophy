#!/usr/bin/env python3
# merge.py OUT FILE... : merge src files into one TU, items ordered by function marker address.
import re,sys,collections
def parse(text):
    """split into top-level items: list of dict(text, kind) ; leading comments/blank attach to following item"""
    L=text.split('\n')
    items=[];cur=[];depth=0;i=0;incm=False
    started=False  # has the current item got code yet
    buf=[]
    def flush():
        nonlocal buf
        if buf: items.append('\n'.join(buf)); buf=[]
    n=len(L);i=0
    while i<n:
        line=L[i]
        s=line.strip()
        if depth==0 and not started:
            if s=='' or s.startswith('//'):
                buf.append(line);i+=1;continue
            if s.startswith('/*') and '*/' in s:
                buf.append(line);i+=1;continue
            if s.startswith('#'):
                buf.append(line)
                while L[i].rstrip().endswith('\\'):
                    i+=1;buf.append(L[i])
                i+=1;flush();continue
        # code line: scan chars
        started=True
        buf.append(line)
        j=0;inl=False
        done=False
        while j<len(line):
            c=line[j]
            if incm:
                if line.startswith('*/',j): incm=False;j+=2;continue
                j+=1;continue
            if line.startswith('//',j): break
            if line.startswith('/*',j): incm=True;j+=2;continue
            if c in '"\'':
                q=c;j+=1
                while j<len(line) and line[j]!=q:
                    if line[j]=='\\': j+=1
                    j+=1
                j+=1;continue
            if c=='{': depth+=1
            elif c=='}':
                depth-=1
                if depth==0:
                    # look ahead on rest of line / next lines for ';'
                    rest=line[j+1:].strip()
                    if rest.startswith(';'):
                        done=True
                    elif rest=='' :
                        # peek next non-blank line
                        k=i+1
                        while k<n and L[k].strip()=='' : k+=1
                        if k<n and L[k].strip().startswith(';'):
                            buf.extend(L[i+1:k+1]);i=k;done=True
                        else:
                            # struct needs ';' typically on same line; decide: function body or block end
                            done=True
                    else:
                        done=('=' not in ''.join(buf[-1:]) and False) or rest.startswith(';') or True
            elif c==';' and depth==0:
                done=True
            j+=1
            if done and depth==0:
                # consume rest of line only
                pass
        if done and depth==0:
            flush();started=False
        i+=1
    flush()
    return items
MK=re.compile(r'(?:FUNCTION|NONMATCHING): RALLYTROPHY 0x([0-9a-fA-F]+)')
def key(it):
    a=[int(x,16) for x in MK.findall(it)]
    return min(a) if a else None
def kind(it):
    body=[l for l in it.split('\n') if l.strip() and not l.strip().startswith('//') and not l.strip().startswith('/*')]
    if body and all(l.strip().startswith('#') for l in body): return 'pp'
    return 'code'
if __name__=='__main__':
    out=sys.argv[1];files=sys.argv[2:]
    allitems=[]  # (fileidx, seq, text)
    per=[]
    for fi,f in enumerate(files):
        its=parse(open(f,errors='surrogateescape').read())
        per.append(its)
    # sort files by min key
    fmin=[min([key(x) for x in its if key(x) is not None] or [1<<40]) for its in per]
    order=sorted(range(len(files)),key=lambda i:fmin[i])
    top=[];pre=[];body=[]
    seen=set()
    for fi in order:
        its=per[fi]
        keys=[key(x) for x in its]
        # attach unmarked code items to next marked in same file
        nxt=[None]*len(its);cur=None
        for k in range(len(its)-1,-1,-1):
            if keys[k] is not None: cur=keys[k]
            nxt[k]=cur
        firstm=next((k for k in range(len(its)) if keys[k] is not None),len(its))
        last=None
        for k,it in enumerate(its):
            kd=kind(it)
            if kd=='pp' and key(it) is None and k<firstm:
                ls=[l for l in it.split('\n') if l.strip().startswith('#')]
                if len(ls)==1 and ls[0].strip() in seen and ls[0].strip().startswith('#include'):
                    # drop duplicate include, keep its comments
                    cm=[l for l in it.split('\n') if not l.strip().startswith('#')]
                    if any(l.strip() for l in cm): top.append('\n'.join(cm))
                    continue
                for l in ls: seen.add(l.strip())
                if all(l.startswith('#include') for l in ls) or not ls:
                    top.append(it)
                else:
                    pre.append(it)
                continue
            if k<firstm:
                pre.append(it);continue
            kk=keys[k] if keys[k] is not None else nxt[k]
            if kk is None: kk=last if last is not None else 1<<40
            last=kk
            body.append((kk,fi,k,it))
    body.sort(key=lambda t:(t[0],order.index(t[1]),t[2]))
    # trailing items (after the last marker in file) got key=last-of-file keep order via k
    res='\n'.join(top)+'\n'+'\n'.join(pre)+'\n'+'\n'.join(t[3] for t in body)+'\n'
    open(out,'w').write(res)
    print('files',[files[i] for i in order],'items',sum(len(p) for p in per))
