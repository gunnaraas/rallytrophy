from pads import *
import auto
def full(items,mx=32,show=3):
    vs=[(k,sa(k,a)) for k,a in items] if len(items)<2 else None
    if vs is None:
        vs=[]
        for k,a in items: vs.append((k,sa(k,a)))      # serial: LATE / CS are globals
    for n,v in vs:
        if isinstance(v,str): print(n,'ERR',v[:300]); continue
        try:
            auto.CS[0]=next((i for i,e in enumerate(v.ev) if e[0]=='a' and e[1]!=3 and len(e)>4 and e[4]),None); auto.LATE[:]=list(v.late)
            r=sorted(scan(v,mx).items())[:show]; print(n,'raw',v.raw,'bad',v.bad,sc(cond(v),v.N),'|',' || '.join(f'{k[1]} {" ".join(x[:6])}' for k,x in r)); print('      ',fields(v))
        except Exception as e: print(n,v.raw,'scan',repr(e))
        shutil.rmtree(f'{X}/v/a_{n}',ignore_errors=True)
    return dict(vs)
if __name__=='__main__':
    from r8 import dm
    import r6,r7
    full([('E',(base,)),('d16',(dm(base,16),)),('uch',(r6.V['uchain'],)),('pa',r7.V['pa'])])
