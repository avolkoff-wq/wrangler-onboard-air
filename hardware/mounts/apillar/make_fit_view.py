import trimesh,numpy as np,matplotlib
matplotlib.use('Agg');import matplotlib.pyplot as plt
from matplotlib.patches import Rectangle,FancyBboxPatch,Polygon
t=trimesh.load('apillar_wedge.stl');cap=trimesh.load('A_pillar_cap-without_ball.stl')
cy=cap.bounds[:,1].mean()
a=np.radians(27.9);u=np.array([np.cos(a),0,np.sin(a)]);n=np.array([-np.sin(a),0,np.cos(a)]);w=np.array([0,1,0])
top=(t.vertices@n).max()
fig,ax=plt.subplots(1,2,figsize=(15,6.8),gridspec_kw={'width_ratios':[1,1.15]})
# FRONT: project slices onto (u,w)
A=ax[0]
def sl(depth):
    s=t.section(plane_origin=n*(top-depth),plane_normal=n)
    return s
s=sl(3.0)
fl=sl(0.25)
for e in fl.discrete:
    P=np.c_[e@u,e@w];A.fill(P[:,0],P[:,1],color='#999',alpha=.18,lw=0)
for e in s.discrete:
    P=np.c_[e@u,e@w];A.plot(P[:,0],P[:,1],'k',lw=1.3)
# hole centre
hole=[q for q in s.discrete if 44<np.ptp(q@u)<47][0];cx,cw=((hole@u).min()+(hole@u).max())/2,((hole@w).min()+(hole@w).max())/2
A.add_patch(FancyBboxPatch((cx-26.5,cw-15),53,30,boxstyle='round,pad=0,rounding_size=3',fill=False,ec='#2b6cd6',lw=2,ls='--'))

A.add_patch(FancyBboxPatch((cx-26.5,cw-15),53,30,boxstyle='round,pad=0,rounding_size=3',fc='#3a3f45',ec='#2b6cd6',lw=2,alpha=.9))
A.add_patch(Rectangle((cx-23,cw-7),25,14,fc='#1d6fd6',ec='w',lw=1))   # 1.14" screen ~25 x 14
A.text(cx-10.5,cw,'экран 1.14"',color='w',ha='center',va='center',fontsize=9)
A.add_patch(plt.Circle((cx+13.5,cw),8.5,fc='#c9ccd1',ec='w',lw=1.2))   # encoder knob
A.add_patch(plt.Circle((cx+13.5,cw),6.5,fill=False,ec='#888',lw=.8))
A.text(cx+13.5,cw,'ручка',ha='center',va='center',fontsize=9)
A.text(cx,cw+17,'рамка DinMeter 53 × 30',color='#2b6cd6',ha='center',fontsize=11)
A.text(cx,cw-19.5,'окно в детали 45.6 × 23.1 (чёрное) под корпусом 45 × 22.5',color='k',ha='center',fontsize=9.5)
A.plot(hole@u,hole@w,'k--',lw=1.2,zorder=5)
A.set_aspect('equal');A.grid(alpha=.2);A.set_title('Спереди, перпендикулярно экрану\nсерое: плоская часть площадки, синее: DinMeter',fontsize=12)
A.set_xlim(cx-45,cx+45);A.set_ylim(cw-25,cw+25)
# SIDE: section through centre with DinMeter
B=ax[1]
for m,c,f in ((cap,'#d42020',True),(t,'k',False)):
    ss=m.section(plane_origin=[0,cy,0],plane_normal=[0,1,0])
    for e in ss.discrete:
        if f:B.fill(e[:,0],e[:,2],color=c,alpha=.13,lw=0)
        B.plot(e[:,0],e[:,2],color=c,lw=1.2)
# DinMeter silhouette in plate frame: centre of hole in 3D
c3=n*(top-3.0)+u*cx+w*cw; c3[1]=cy
def P(du,dn): p=c3+u*du+n*dn; return [p[0],p[2]]
face=3.0  # hole slice was 3 below top; front face ~ at top
bez=[P(-26.5,3.0),P(26.5,3.0),P(26.5,3.0+4),P(-26.5,3.0+4)]          # bezel ~4 mm proud of the face
knob=[P(5,7),P(22,7),P(22,7+7),P(5,7+7)]                          # knob ~17 dia, ~7 high
body=[P(-22.5,3.0),P(22.5,3.0),P(22.5,3.0-27),P(-22.5,3.0-27)]       # body behind panel, total ~32
B.add_patch(Polygon(bez,fc='#2b6cd6',alpha=.35,ec='#2b6cd6'));B.add_patch(Polygon(knob,fc='#c9ccd1',ec='#666'))
B.add_patch(Polygon(body,fc='#2b6cd6',alpha=.15,ec='#2b6cd6',ls='--'))
B.text(*P(-12,9.5),'DinMeter',color='#2b6cd6',ha='center',fontsize=11,rotation=27.9)
B.set_aspect('equal');B.grid(alpha=.2);B.set_title('Сбоку, разрез по центру окна\nкрасное: крышка ручки, синее: DinMeter (рамка + корпус)',fontsize=12)
B.set_xlabel('вдоль крышки, мм');fig.suptitle('Клин под DinMeter, экран 25° к крышке: посадка (площадка 60 × 36, R1.5)\nрамка 53 × 30 и корпус 45 × 22.5 × 32 по M5Stack; экран и ручка нарисованы примерно, по фото',fontsize=14)
plt.tight_layout();plt.savefig('apillar_fit.png',dpi=115)
