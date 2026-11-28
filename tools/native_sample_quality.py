#!/usr/bin/env python3
"""Fidelity-aware sample budgeting for native sequenced music.

Compare reconstructed PCM at each permitted rate to the original. Keep the
existing largest-sample-first allocator as a reference, then greedily spend
the same memory on the least damaging reductions. Weight frequent/loud
instruments and transient/high-frequency loss; never truncate samples or
change the playback clock. The selected plan cannot score worse than the
reference on the documented objective.
"""
import numpy as np
from scipy import signal

RATE_STEPS=((1,1),(3,4),(1,2),(3,8),(1,4),(3,16),(1,8))

def sample_size(n,a,b):
    return ((n*a+b-1)//b+27)//28*16 if n else 0

def source_weights(grid,n):
    hits=np.zeros(n); gain=np.zeros(n)
    for row in grid:
        for _,ins,_,note,vol in row:
            if note<96 and vol:
                hits[ins]+=1;gain[ins]+=(vol/127)**2
    # A rare exposed instrument must not be sacrificed purely because it
    # has fewer hits. Weight grows sublinearly with usage.
    return 1+np.sqrt(hits)+np.sqrt(gain)

def measure(x,a,b):
    if a==b or not len(x):return 0.0
    y=signal.resample_poly(x,a,b)
    restored=signal.resample_poly(y,b,a)[:len(x)]
    assert len(restored)==len(x)
    d=x-restored
    power=max(1e-10,float(np.mean(x*x)))
    transient=np.diff(x); terr=np.diff(d)
    hp=max(1e-10,float(np.mean(transient*transient))) if len(x)>1 else power
    edge=float(np.mean(terr*terr))/hp if len(terr) else 0
    return float(np.mean(d*d))/power+.25*edge

def choose_rates(samples,grid,limit):
    n=len(samples); weights=source_weights(grid,n)
    sizes=[[sample_size(len(x),a,b) for a,b in RATE_STEPS] for x in samples]
    assert sum(s[-1] for s in sizes)<=limit, "minimum native samples exceed budget"
    losses=[[measure(x,a,b)*float(weights[i]) for a,b in RATE_STEPS]
            if len(x) else [0.0]*len(RATE_STEPS) for i,x in enumerate(samples)]
    def total(r):return sum(sizes[i][k] for i,k in enumerate(r))
    def loss(r):return sum(losses[i][k] for i,k in enumerate(r))
    def plan(quality):
        r=[0]*n
        while total(r)>limit:
            can=[i for i,k in enumerate(r) if sizes[i][k] and k+1<len(RATE_STEPS)]
            assert can
            def cost(i):
                k=r[i];saved=sizes[i][k]-sizes[i][k+1]
                if not saved:return (float("inf"),i)
                return (max(0.,losses[i][k+1]-losses[i][k])/saved,i)
            i=min(can,key=cost) if quality else max(can,key=lambda j:(sizes[j][r[j]],-j))
            r[i]+=1
        return r
    baseline=plan(False); candidate=plan(True)
    # Restore any affordable step after the greedy pass, choosing the
    # greatest weighted improvement per byte without exceeding budget.
    while True:
        spare=limit-total(candidate); options=[]
        for i,k in enumerate(candidate):
            if k and sizes[i][k-1]-sizes[i][k]<=spare:
                improvement=losses[i][k]-losses[i][k-1]
                if improvement>0:options.append((improvement/max(1,sizes[i][k-1]-sizes[i][k]),i))
        if not options:break
        _,i=max(options);candidate[i]-=1
    selected=candidate if loss(candidate)<=loss(baseline) else baseline
    report=dict(metric="usage-weighted normalized reconstruction error + transient error",
       baseline_error=loss(baseline),selected_error=loss(selected),
       baseline_bytes=total(baseline),selected_bytes=total(selected),
       baseline_rates=[RATE_STEPS[k][0]/RATE_STEPS[k][1] for k in baseline],
       selected_rates=[RATE_STEPS[k][0]/RATE_STEPS[k][1] for k in selected])
    assert total(selected)<=limit and loss(selected)<=loss(baseline)+1e-9
    return selected,report

if __name__=="__main__":
    # A long low-frequency bass and shorter bright percussion: do not
    # sacrifice the bright instrument just because both need compression.
    t=np.arange(48000)/48000
    waves=[.8*np.sin(2*np.pi*180*t),.6*np.sin(2*np.pi*11000*t[:24000])]
    grid=[[(0,0,3,48,100),(1,1,3,48,100)] for _ in range(20)]
    r,rep=choose_rates(waves,grid,25000)
    assert rep["selected_error"]<=rep["baseline_error"] and rep["selected_bytes"]<=25000
    print(rep)
