import numpy as np, sim, matplotlib
matplotlib.use("Agg"); import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch
Ts=np.arange(0.040,0.0751,0.00025)
A=np.array([sim.baseline(T,frames=6000) for T in Ts]); B=np.array([sim.baseline(T,frames=6000,med=True) for T in Ts])
P=np.array([np.mean([sim.proposed(T,frames=6000,seed=s) for s in range(4)]) for T in Ts])
res={"A":(A.mean(),A.max()),"B":(B.mean(),B.max()),"P":(P.mean(),P.max(),Ts[P.argmax()])}
print(res)
np.save("simres.npy",np.vstack([Ts,A,B,P]))
CA,CB,CP="#8C8C8C","#E07B39","#1F5FA8"
fig=plt.figure(figsize=(8.4,7.0))
gs=fig.add_gridspec(2,2,height_ratios=[1.15,1],width_ratios=[1.5,1],wspace=0.25,hspace=0.42)
ax=fig.add_subplot(gs[0,:]); ins=fig.add_subplot(gs[1,0]); bx=fig.add_subplot(gs[1,1])
ax.fill_between(Ts*1000,0,A*100,color=CA,alpha=0.12,lw=0)
ax.plot(Ts*1000,A*100,color=CA,lw=1.0,label="Sequential firing, raw reading")
ax.plot(Ts*1000,B*100,color=CB,lw=1.0,label="Sequential firing + median of 3")
ax.plot(Ts*1000,P*100,color=CP,lw=2.0,label="Proposed method")
ax.set_xlim(40,75); ax.set_ylim(0,45)
ax.set_xlabel("Firing period of the interfering sensor (ms)",fontsize=9)
ax.set_ylabel("Frames showing a false obstacle (%)",fontsize=9)
ax.set_title("(a) False-obstacle rate for each interferer period",fontsize=9.5,loc="left")
ax.tick_params(labelsize=8); ax.grid(alpha=0.25)
ax.legend(fontsize=7.8,frameon=False,loc="upper left",ncol=3,bbox_to_anchor=(0,1.0),handlelength=1.6,columnspacing=1.2)
ins.fill_between(Ts*1000,0,P*100,color=CP,alpha=0.15,lw=0)
ins.plot(Ts*1000,P*100,color=CP,lw=1.6); ins.axhline(1,color="#C00000",lw=1,ls="--")
ins.text(40.5,1.04,"1 % target (requirement R4)",color="#C00000",fontsize=7.5,va="bottom")
ins.annotate("worst case: interferer period\nequals the 55 ms slot",(55,P.max()*100),(57.5,1.3),fontsize=7.5,
             arrowprops=dict(arrowstyle="-|>",color="k",lw=0.8))
ins.set_xlim(40,75); ins.set_ylim(0,1.6); ins.tick_params(labelsize=8); ins.grid(alpha=0.25)
ins.set_xlabel("Firing period of the interfering sensor (ms)",fontsize=9)
ins.set_ylabel("False-obstacle frames (%)",fontsize=9)
ins.set_title("(b) Proposed method only, enlarged scale",fontsize=9.5,loc="left")
for sp in ["top","right"]: ins.spines[sp].set_visible(False)
for s in ["top","right"]: ax.spines[s].set_visible(False)
names=["Sequential","Sequential\n+ median","Proposed"]
mean=[A.mean()*100,B.mean()*100,P.mean()*100]; worst=[A.max()*100,B.max()*100,P.max()*100]
x=np.arange(3); w=0.36
b1=bx.bar(x-w/2,mean,w,color=[CA,CB,CP],alpha=0.55,edgecolor="k",lw=0.6,label="Mean over all periods")
b2=bx.bar(x+w/2,worst,w,color=[CA,CB,CP],edgecolor="k",lw=0.6,label="Worst period")
for bars in (b1,b2):
    for r in bars:
        v=r.get_height(); bx.text(r.get_x()+r.get_width()/2,v+0.8,f"{v:.2f}" if v<1 else f"{v:.1f}",ha="center",fontsize=7.5)
bx.set_xticks(x); bx.set_xticklabels(names,fontsize=8); bx.set_ylim(0,50)
bx.set_ylabel("False-obstacle frames (%)",fontsize=9); bx.tick_params(labelsize=8)
bx.set_title("(c) Mean and worst case",fontsize=9.5,loc="left")
from matplotlib.patches import Patch
bx.legend(handles=[Patch(fc="#BBBBBB",alpha=0.55,ec="k",lw=0.6,label="mean over all periods"),Patch(fc="#555555",ec="k",lw=0.6,label="worst period")],frameon=False,loc="upper left",ncol=2,fontsize=7.2)
for s in ["top","right"]: bx.spines[s].set_visible(False)
fig.text(0.085,0.995,"Simulated setup: one HC-SR04 watches an empty zone. A second HC-SR04, standing in for another car's sensor, faces it from 1 m away\n"
         "and fires every 40 to 75 ms. Any obstacle the zone reports is false. 6,000 frames per point.",fontsize=8,va="top")
fig.subplots_adjust(top=0.885,bottom=0.08,left=0.085,right=0.985)
fig.savefig("figs/fig_sim.png",dpi=220,facecolor="white")
