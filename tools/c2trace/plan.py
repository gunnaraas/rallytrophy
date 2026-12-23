"""Replay of the VC6 inliner per call site: running total, budget and share at each site of one function.

usage: plan.py OUT/c2t.out NAME     (a trace with the inline hooks, see inlsim.py in README.md)
Each line: site number, callee, cost, F = forced, total before the site and what it adds, budget, share, then the nested calls that stay calls.
From Python: run(top, bodies, sites=..., size=...) replays a changed list of sites or another caller size.
"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inlsim as I
def run(top,bodies,sites=None,size=None,verbose=True):
    size=size or top[1]; sites=sites or bodies[top[0]]
    total=[size]; out=[]
    def body(sites,depth,budget,row):
        start=budget
        for i,(c,cost,f) in enumerate(sites):
            if depth>8: row.append(I.short(c)); continue
            if not f and budget<cost and cost>40: row.append(I.short(c)+f'[need{cost} has{budget}]'); continue
            if not f and total[0]>35000: row.append(I.short(c)+'[TOTAL]'); continue
            if not f:
                total[0]+=cost
                if cost>40: budget-=cost
            if c in I.DROPPED: continue
            share=int(budget/(len(sites)-i))
            u=body(I_b.get(c,[]),depth+1,share,row)
            if not f: budget-=u; total[0]+=u
        return start-budget
    I_b=bodies
    budget=min(35000,max(1000,2*size))
    for i,(c,cost,f) in enumerate(sites):
        t0=total[0]; b0=budget; row=[]
        if not f and budget<cost and cost>40: row.append('CALLED budget')
        elif not f and total[0]>35000: row.append('CALLED total')
        else:
            if not f:
                total[0]+=cost
                if cost>40: budget-=cost
            if c not in I.DROPPED:
                share=int(budget/(len(sites)-i))
                u=body(bodies.get(c,[]),2,share,row)
                if not f: budget-=u; total[0]+=u
        out.append((i+1,I.short(c),cost,f,t0,total[0]-t0,b0,int(b0/(len(sites)-i)),row))
    if verbose:
        for o in out: print(o[0],o[1],'cost',o[2],'F' if o[3] else '','total',o[4],'+%d'%o[5],'budget',o[6],'share',o[7],', '.join(o[8]))
    return out
if __name__=='__main__':
    t,b,_=I.parse(sys.argv[1],sys.argv[2]); run(t,b)
