import trimesh,numpy as np,matplotlib
matplotlib.use('Agg');import matplotlib.pyplot as plt
t=trimesh.load('apillar_wedge.stl');cap=trimesh.load('A_pillar_cap-without_ball.stl')
cy=cap.bounds[:,1].mean()
def sec(m,y):
    s=m.section(plane_origin=[0,y,0],plane_normal=[0,1,0])
    return [] if s is None else [np.c_[v[:,0],v[:,2]] for v in [s.vertices[e] for e in s.vertex_nodes]] if False else [s.vertices[l.points][:,[0,2]] for l in s.entities]
fig,axs=plt.subplots(1,2,figsize=(14,6),gridspec_kw={'width_ratios':[1.25,1]})
ax=axs[0]
for p in sec(cap,cy): ax.fill(p[:,0],p[:,1],color='#d42020',alpha=.15,lw=0)
for p in sec(t,cy+14): ax.plot(p[:,0],p[:,1],'k',lw=1.4)
for p in sec(cap,cy): ax.plot(p[:,0],p[:,1],color='#d42020',lw=1)
# cap face line and plate line
def top(x):
    l,_,_=cap.ray.intersects_location([[x,cy,60]],[[0,0,-1]]);return l[:,2].max()
x0,x1=50-30,50+30; z0,z1=top(x0+2),top(x1-2); fs=np.arctan2(z1-z0,x1-x0)
ax.plot([x0-15,x1+8],[z0-15*np.tan(fs),z0+(x1+8-x0)*np.tan(fs)],'--',color='#d42020',lw=1)
a=fs+np.radians(25); L=62
ax.plot([x0,x0+L*np.cos(a)],[z0+1,z0+1+L*np.sin(a)],'--',color='#2b6cd6',lw=1.2)
th=np.linspace(fs,a,30);R=40;ax.plot(x0+R*np.cos(th),z0+1+R*np.sin(th),color='#2b6cd6',lw=1)
ax.text(x0+R*np.cos(a/2+fs/2)+2,z0+R*np.sin(a/2+fs/2)+1,'25°',color='#2b6cd6',fontsize=15,fontweight='bold')
ax.text(84,19,'плоскость крышки ручки',color='#d42020',fontsize=10,ha='left')
ax.text(77,45,'плоскость экрана M5',color='#2b6cd6',fontsize=10,ha='left')
ax.set_aspect('equal');ax.grid(alpha=.25);ax.set_xlabel('вдоль крышки, мм (вправо = вверх по стойке)');ax.set_ylabel('от стойки, мм')
ax.set_title('Сбоку, разрез рядом с вырезом',fontsize=13,pad=14);ax.set_xlim(-3,112)
ax=axs[1];ax.axis('off')
rows=[('Угол экрана к крышке','25°'),('Угол экрана к основанию крышки',f'{np.degrees(a):.1f}°'),('Наклон самой крышки',f'{np.degrees(fs):.1f}°'),
('Верх клина над крышкой','25.5 мм'),('Корпус DinMeter уходит ниже крышки','31.5 мм'),('Вырез','45.6 × 23.1 мм (1/32 DIN)'),('Лицевая панель','60 × 36 мм, R1.5 (плоская часть 57 × 33, рамка 53 × 30)'),('Материал','ASA, вторым PETG; не PLA')]
tb=ax.table(cellText=rows,colWidths=[.62,.38],loc='center',cellLoc='left');tb.scale(1,2.1);tb.set_fontsize(12)
for (r,c),cell in tb.get_celld().items(): cell.set_edgecolor('#ccc')
ax.set_title('Параметры',fontsize=13)
fig.suptitle('Крышка ручки JL с клином под DinMeter · угол экрана к крышке 25°',fontsize=14)
plt.tight_layout();plt.savefig('apillar_wedge.png',dpi=120)
