import numpy as np, sys
C=343.4  # m/s at 20 C
CAP=2.5; TOFCAP=2*CAP/C          # 14.56 ms
LISTEN0=0.6e-3
D_INT=1.0                         # interferer 1 m away, facing the sensor
VMAX=2.0
def logistic(n, x0=0.3141, r=3.99):
    x=x0; out=np.empty(n)
    for i in range(n):
        x=r*x*(1-x); out[i]=x
    return out
def reading(t_trig, Ti, phase):
    # first interferer pulse arriving in listening window -> ghost distance, else None (clear)
    t0=t_trig+LISTEN0; t1=t_trig+TOFCAP
    # interferer fires at phase + k*Ti ; arrival = fire + D/c
    a=D_INT/C
    k=np.ceil((t0-a-phase)/Ti)
    ta=phase+k*Ti+a
    if ta<=t1: return C*(ta-t_trig)/2
    return None
def baseline(Ti, frames=4000, period=0.360, med=False):
    false=0; buf=[]
    for k in range(frames):
        r=reading(k*period, Ti, 0.0123)
        if med:
            buf=(buf+[r if r is not None else 9.9])[-3:]
            r=sorted(buf)[1] if len(buf)==3 else None
            r=None if (r is None or r>CAP) else r
        if r is not None: false+=1
    return false/frames
def proposed(Ti, frames=4000, slot=0.055, nslot=3, seed=1, J=0.015):
    jit=logistic(frames*4, x0=0.2718+0.001*seed)*J
    t=0.0; j=0; false=0; hist=[]; conf=False; dhat=v=0; miss=0
    for k in range(frames):
        # one reading per frame for this zone, plus up to 2 boost readings while a candidate exists
        nread=1
        for s in range(nslot):
            if s>0 and not (hist and not conf): continue
            tt=t+s*slot+jit[j]; j+=1
            r=reading(tt, Ti, 0.0123)
            if r is None:
                hist=[]; 
                if conf:
                    miss+=1
                    if miss>=3: conf=False
                continue
            if conf:
                pred=dhat+v*(tt-tl)
                if abs(r-pred)<=0.06: dhat,v,tl=r,v,tt; miss=0
                else:
                    miss+=1
                    if miss>=3: conf=False
                continue
            hist=(hist+[(tt,r)])[-3:]
            if len(hist)==3:
                (ta,a),(tb,b),(tc,c)=hist
                s1=(b-a)/(tb-ta); s2=(c-b)/(tc-tb)
                fit=a+s1*(tc-ta)
                if abs(s1)<=VMAX and abs(s2)<=VMAX and abs(c-fit)<=0.02:
                    conf=True; dhat=c; v=(c-a)/(tc-ta); tl=tc; miss=0
        if conf: false+=1
        t+=nslot*slot
    return false/frames
if __name__=="__main__":
    Ts=np.arange(0.040,0.0751,0.0005)
    A=[baseline(T) for T in Ts]; B=[baseline(T,med=True) for T in Ts]; P=[proposed(T) for T in Ts]
    np.save("sim.npy",np.vstack([Ts,A,B,P]))
    print("mean A %.3f B %.3f P %.5f  max A %.3f B %.3f P %.5f"%(np.mean(A),np.mean(B),np.mean(P),max(A),max(B),max(P)))
