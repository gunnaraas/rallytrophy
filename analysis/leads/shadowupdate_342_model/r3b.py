from H import *
import num
from triage import compare
def rep(n):
    o=f'{X}/v/{n}/trace.obj'; r=compare(o,SYM,pe,RL,A,original_size(o,SYM,A,pe),None); show((n,r[0],r[1])); num.table(f'{X}/v/{n}/c2t.out',sums(r[1]),role)
def tr(vs,hook='107281cd,10733b7b'):
    with cf.ThreadPoolExecutor(4) as ex: rs=list(ex.map(lambda kv:comp(kv[0],*(kv[1] if isinstance(kv[1],tuple) else (kv[1],)),hook=hook,keep=True),vs.items()))
    for r in rs:
        if r[1] is None: print(r[0],'FAIL',r[2]); continue
        show(r); s=sums(r[2])
        print('    squares',num.temps(f'{X}/v/{r[0]}/c2t.out'))
        try: num.table(f'{X}/v/{r[0]}/c2t.out',s,role)
        except Exception as e: print('   table',repr(e))
        shutil.rmtree(f'{X}/v/{r[0]}')
if __name__=='__main__': rep('tE'); rep('tf')
