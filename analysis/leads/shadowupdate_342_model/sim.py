import re
def load(f):
    ev=[]
    # the function is the last '@@'-less run; take everything after the last restart (kind 4 class 1 next 0)
    for l in open(f,errors='replace'):
        if l.startswith('@Y free'):
            m=re.match(r'@Y free (\d+) kind (\d+)',l)
            if m[2] not in('3','7','8'): ev.append(('f',int(m[2]),int(m[1])))
        elif l.startswith('@Y'):
            m=re.match(r'@Y kind (\d+) class (\d+) next (new|\d+)(.*?) from',l)
            if not m: continue
            k=int(m[1])
            if m[2]=='1': ev.append(('a',k,m[3],'reused' in m[4],'107131e3' in l or '10708ea5' in l))
            elif m[2]=='0': ev.append(('a',3,m[3],'reused' in m[4]))
    st=[i for i,e in enumerate(ev) if e[0]=='a' and e[1]!=3 and e[2]=='0']
    # longest function
    st.append(len(ev)); b=max(zip(st,st[1:]),key=lambda p:p[1]-p[0]); return ev[b[0]:b[1]]
