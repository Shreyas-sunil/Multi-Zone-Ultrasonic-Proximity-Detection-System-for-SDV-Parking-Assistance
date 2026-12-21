import matplotlib
matplotlib.use("Agg")
import matplotlib.pyplot as plt
from matplotlib.patches import FancyBboxPatch, Wedge, Rectangle, FancyArrowPatch, Circle
import numpy as np
plt.rcParams["font.family"]="DejaVu Serif"
plt.rcParams["font.size"]=9
OUT="/tmp/build/"

# ---------- Fig 1: sensor layout, top view ----------
fig,ax=plt.subplots(figsize=(7.2,4.4),dpi=200)
# car body (rear at x=0, car extends to +x)
ax.add_patch(FancyBboxPatch((0,-0.85),4.0,1.7,boxstyle="round,pad=0,rounding_size=0.35",fc="#eef1f5",ec="#34495e",lw=1.2))
ax.text(2.0,0,"Car (top view)\nrear bumper on the left",ha="center",va="center",fontsize=9,color="#34495e")
rear=[("RL",0.10,0.70,200),("RCL",0.0,0.25,180),("RCR",0.0,-0.25,180),("RR",0.10,-0.70,160)]
front=[("FL",3.90,0.70,30),("FR",3.90,-0.70,-30)]
cols={"FAR":"#d6eaf8","NEAR":"#fdebd0","CLOSE":"#fadbd8","STOP":"#e6b0aa"}
def fan(x,y,ang,rmax,lab):
    for r,c in [(rmax,cols["FAR"]),(1.0 if rmax>1.2 else 0.8,cols["NEAR"]),(0.6,cols["CLOSE"]),(0.3,cols["STOP"])]:
        ax.add_patch(Wedge((x,y),r,ang-22,ang+22,fc=c,ec="none",alpha=0.9,zorder=1))
for n,x,y,a in rear: fan(x,y,a,1.6,n)
for n,x,y,a in front: fan(x,y,a,1.2,n)
for n,x,y,a in rear+front:
    ax.add_patch(Circle((x,y),0.06,fc="#c0392b",ec="k",zorder=5))
    dx=-0.28 if x<1 else 0.28
    ax.text(x+dx*0.2,y+0.13,n,fontsize=8,ha="center",zorder=6,weight="bold")
# obstacle examples
ax.add_patch(Circle((-1.05,0.35),0.04,fc="k")); ax.text(-1.05,0.47,"pole",ha="center",fontsize=8)
ax.add_patch(Rectangle((-1.5,-1.15),0.12,0.7,fc="#7f8c8d")); ax.text(-1.44,-1.27,"kerb",ha="center",fontsize=8)
# legend
y0=1.85
for i,(k,lab) in enumerate([("STOP","STOP  < 0.30 m, continuous tone"),("CLOSE","CLOSE 0.30 to 0.60 m, fast beep"),("NEAR","NEAR  0.60 to 1.00 m, medium beep"),("FAR","FAR   1.00 to 1.60 m rear (1.20 m front), slow beep")]):
    ax.add_patch(Rectangle((1.05,y0-0.25*i),0.18,0.16,fc=cols[k],ec="k",lw=0.5))
    ax.text(1.3,y0-0.25*i+0.08,lab,va="center",fontsize=8)
ax.text(-1.75,-1.75,"Four rear sensors at 0.50 m height, about 0.40 to 0.45 m apart; two front-corner sensors.\nZone arcs drawn to scale (metres). Sensor beam shown as about 44 degrees wide.",fontsize=7.5,color="#444")
ax.set_xlim(-1.8,5.2); ax.set_ylim(-1.95,2.15); ax.set_aspect("equal"); ax.axis("off")
plt.tight_layout(); plt.savefig(OUT+"fig1_layout.png",dpi=200); plt.close()

# ---------- Fig 2: block diagram (minimal) ----------
fig,ax=plt.subplots(figsize=(7.6,5.0),dpi=200)
ax.set_xlim(0,112); ax.set_ylim(0,66); ax.axis("off")
def box(x,y,w,h,t,fc="#eef1f5",fs=7.5,bold=False):
    ax.add_patch(FancyBboxPatch((x,y),w,h,boxstyle="round,pad=0.3,rounding_size=1.2",fc=fc,ec="#2c3e50",lw=0.9))
    ax.text(x+w/2,y+h/2,t,ha="center",va="center",fontsize=fs,weight="bold" if bold else "normal")
def arr(x1,y1,x2,y2,t="",both=False,c="#2c3e50",dy=0.8):
    ax.add_patch(FancyArrowPatch((x1,y1),(x2,y2),arrowstyle="<|-|>" if both else "-|>",mutation_scale=8,color=c,lw=0.9))
    if t: ax.text((x1+x2)/2,(y1+y2)/2+dy,t,ha="center",fontsize=5.8,color="#333")
names=[("RL","PE7","PB4 TIM3_CH1"),("RCL","PE8","PB5 TIM3_CH2"),("RCR","PE10","PB0 TIM3_CH3"),("RR","PE12","PB1 TIM3_CH4"),("FL","PE13","PE9 TIM1_CH1"),("FR","PE14","PE11 TIM1_CH2")]
for i,(n,tr,ec) in enumerate(names):
    y=58-i*8.4
    box(1,y,12,6,f"HC-SR04\n{n}",fc="#fef9e7",fs=6.8)
    box(16.5,y+1.6,8,2.8,"divider",fc="#ffffff",fs=5.6)
    arr(13,y+3,16.5,y+3)
    arr(24.5,y+4.6,48,y+4.6,f"echo: {ec}",dy=0.6)
    arr(48,y+0.9,13,y+0.9,f"trigger: {tr}",dy=0.6)
box(1,0.5,30,6,"HC-SR04 test source (other car)\ntrigger PE15, own random timer",fc="#f4ecf7",fs=6.0)
arr(48,3.5,31,3.5,"PE15",dy=0.6)
box(48,1,30,63,"",fc="#eaf2f8")
ax.text(63,61.5,"Park-assist ECU",ha="center",weight="bold",fontsize=8.5)
ax.text(63,59.4,"STM32F407G-DISC1, 168 MHz",ha="center",va="top",fontsize=6.3)
inner=["TIM3 and TIM1 input capture,\n1 MHz, both edges","On-chip RNG:\nrandom firing delay","FreeRTOS tasks: schedule, check,\ntrack, warn, diagnose","On-chip CRC unit:\nsettings check","User button PA0:\nreverse gear input","On-board LEDs PD12 to PD15:\nwarning stage and mode"]
for i,t in enumerate(inner):
    box(50.5,48-i*8.6,25,6.2,t,fc="#ffffff",fs=6.0)
box(90,46,21,8,"Buzzer via\ntransistor (chime)",fc="#e8f8f5",fs=6.8)
arr(78,50,90,50,"TIM9_CH1 PE5",dy=-2.4)
box(90,28,21,8,"DS18B20\nair temperature",fc="#e8f8f5",fs=6.8)
arr(90,32,78,32,"1-Wire PD3",dy=-2.4)
box(90,10,21,8,"PC (logging,\nsettings)",fc="#e8f8f5",fs=6.8)
arr(78,14,90,14,"USB OTG PA11/PA12",both=True,dy=-2.4)
plt.savefig(OUT+"fig2_block.png",dpi=200,bbox_inches="tight"); plt.close()

# ---------- Fig 3: processing chain ----------
fig,ax=plt.subplots(figsize=(8.4,2.8),dpi=200)
ax.set_xlim(0,100); ax.set_ylim(0,30); ax.axis("off")
steps=["1 Fire a\npair with\nrandom\ndelay","2 Echo\ntime to\ndistance","3 Motion\ncheck with\nwheel\ntravel","4 Firing-\ndelay\ncheck","5 Track:\nspeed, time\nto contact","6 Shape and\nposition\n(pole/wall)","7 Obstacle\nmemory","8 Warning\nstage,\nchime,\nCAN"]
w=10.6
for i,s in enumerate(steps):
    x=1+i*12.3
    box(x,11.5,w,14,s,fc="#eaf2f8" if i not in (2,3,6) else "#fdebd0",fs=6.3)
    if i<len(steps)-1: arr(x+w,18.5,x+12.3,18.5)
box(14,1,72,7,"Sensor health monitor runs beside steps 1 to 4: no echo, blocked, interfered",fc="#fdedec",fs=7)
ax.text(1,28.3,"Orange: steps that use the vehicle's own motion (from CAN) or its own firing times",fontsize=7,color="#a04000")
plt.savefig(OUT+"fig3_chain.png",dpi=200,bbox_inches="tight"); plt.close()

# ---------- Fig 4: state machines ----------
fig,axs=plt.subplots(1,2,figsize=(7.6,3.9),dpi=200,gridspec_kw={"width_ratios":[1.05,1]})
ax=axs[0]; ax.set_xlim(0,100); ax.set_ylim(0,100); ax.axis("off")
ax.set_title("(a) System modes",fontsize=9)
S={"OFF":(15,88),"SELF-TEST":(50,88),"STANDBY":(85,88),"ACTIVE":(85,48),"DEGRADED":(50,48),"FAILED":(15,48)}
for k,(x,y) in S.items():
    ax.add_patch(FancyBboxPatch((x-12,y-6),24,12,boxstyle="round,pad=0.3,rounding_size=3",fc="#eaf2f8" if k!="FAILED" else "#fadbd8",ec="#2c3e50"))
    ax.text(x,y,k,ha="center",va="center",fontsize=7,weight="bold")
def a2(ax,p,q,t,dy=0,rad=0.0):
    ax.add_patch(FancyArrowPatch(p,q,arrowstyle="-|>",mutation_scale=8,lw=0.8,connectionstyle=f"arc3,rad={rad}"))
    ax.text((p[0]+q[0])/2,(p[1]+q[1])/2+dy,t,fontsize=5.8,ha="center",color="#333")
a2(ax,(27,88),(38,88),"power on",3)
a2(ax,(62,88),(73,88),"all pass",3)
a2(ax,(85,82),(85,54.5),"",0)
ax.text(87,70,"reverse\nselected",fontsize=5.8)
a2(ax,(78,54.5),(78,82),"",0)
ax.text(60,70,"reverse\nreleased",fontsize=5.8)
a2(ax,(73,50),(62,50),"",0)
ax.text(67.5,57,"one sensor\nfaulty/blocked",fontsize=5.8,ha="center")
a2(ax,(62,45),(73,45),"",0,0)
ax.text(67.5,36,"sensor\nrecovers",fontsize=5.8,ha="center")
a2(ax,(38,48),(27,48),"",0)
ax.text(32.5,30,"2 adjacent rear\nsensors lost",fontsize=5.8,ha="center")
a2(ax,(45,82),(22,54.5),"",0)
ax.text(18,68,"test fails",fontsize=5.8)
ax.text(2,2,"SELF-TEST fires every sensor once and checks the echo line.\nA fault gives a 3 s tone, as on production cars.\nDEGRADED drops the lost zone; the other zones\nkeep working. FAILED gives one long\ntone and turns warnings off until the next power-up.",fontsize=6.0,color="#333")

ax=axs[1]; ax.set_xlim(0,100); ax.set_ylim(0,100); ax.axis("off")
ax.set_title("(b) Warning stage of one zone",fontsize=9)
Z=[("CLEAR","> 1.60 m","silent"),("FAR","1.00 to 1.60 m","2 beeps/s"),("NEAR","0.60 to 1.00 m","4 beeps/s"),("CLOSE","0.30 to 0.60 m","8 beeps/s"),("STOP","< 0.30 m","continuous")]
cl=["#ffffff","#d6eaf8","#fdebd0","#fadbd8","#e6b0aa"]
for i,(n,d,b) in enumerate(Z):
    y=88-i*17
    ax.add_patch(FancyBboxPatch((8,y-6),36,12,boxstyle="round,pad=0.3,rounding_size=3",fc=cl[i],ec="#2c3e50"))
    ax.text(26,y+1.5,n,ha="center",fontsize=7,weight="bold"); ax.text(26,y-3,d,ha="center",fontsize=5.8)
    ax.text(48,y,b,fontsize=6.3,va="center")
    if i<4:
        ax.add_patch(FancyArrowPatch((20,y-6.3),(20,y-10.7),arrowstyle="-|>",mutation_scale=7,lw=0.8))
        ax.add_patch(FancyArrowPatch((32,y-10.7),(32,y-6.3),arrowstyle="-|>",mutation_scale=7,lw=0.8))
ax.text(66,70,"Move down a stage when\ndistance falls below the\nlimit, or when time to\ncontact < 1.5 s.\n\nMove back up only when\ndistance exceeds the limit\nby 5 cm (hysteresis).\n\nUNAVAILABLE: zone sensor\nfaulty or blocked.",fontsize=6.0,va="top")
plt.tight_layout(); plt.savefig(OUT+"fig4_fsm.png",dpi=200); plt.close()
print("ok")
