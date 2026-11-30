import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
def nrm(a): a=np.array(a,float); return a/np.linalg.norm(a)

def save(rgb,alpha,name):
    Image.fromarray((np.dstack([np.clip(rgb,0,1),np.clip(alpha,0,1)])*255+0.5).astype(np.uint8),'RGBA').save(name,optimize=True)

# ---------------- glass bead node: R px radius at display size, rendered 4x
def bead(colour, name, R=13, pad=10, S=4):
    N=(2*(R+pad))*S
    yy,xx=(np.mgrid[0:N,0:N]+0.5)/S-(R+pad)
    x,y=xx/R,yy/R; r2=x*x+y*y; inside=r2<1
    z=0.78*np.sqrt(np.clip(1-r2,0,1))
    n=np.dstack([x*0.78,y*0.78,z+1e-6]); n/=np.linalg.norm(n,axis=2,keepdims=True)
    nx,ny,nz=n[...,0],n[...,1],n[...,2]
    c=hexc(colour)
    thick=np.clip(z/0.78,0,1)
    body=c*(0.30+0.55*thick**0.7)[...,None]                          # deeper colour where thicker
    caustic=np.exp(-(((x-0.30)**2+(y-0.42)**2)/0.10))                 # light focused low-right inside
    body+= (c*0.6+0.4)*(0.75*caustic)[...,None]
    F=0.04+0.96*(1-nz)**4
    env=0.35+0.65*np.clip(-ny*0.8+0.3,0,1)                            # sky above, dark below
    col=body*(1-F[...,None]*0.7)+np.dstack([env]*3)*(F*0.55)[...,None]
    L=nrm([-0.5,-0.7,0.55]); Hh=nrm(L+np.array([0,0,1]))
    spec=np.clip(nx*Hh[0]+ny*Hh[1]+nz*Hh[2],0,1)
    col+= (1.2*spec**180+0.25*spec**18)[...,None]
    rim=np.exp(-((np.sqrt(r2)-0.97)/0.035)**2)*inside
    col+= (0.35*rim*np.clip(0.5-ny,0,1))[...,None]*np.array([1,1,1])
    col=np.clip(col,0,1)
    a=inside.astype(float)
    # soft contact shadow + coloured glow on the surface below
    sh=gaussian_filter(np.roll(a,int(3*S),axis=0),2.2*S)*0.55*(1-a)
    glow=gaussian_filter(a,5*S)*0.55*(1-a)
    rgb=col*a[...,None]+(c*glow[...,None])
    al=np.clip(a+sh+glow,0,1)
    rgb=np.where(al[...,None]>0, (col*a[...,None]+c*glow[...,None])/np.maximum(al,1e-6)[...,None]*(1-sh/np.maximum(al,1e-6))[...,None],0)
    save(rgb,al,name)

# ---------------- ultra-thin CNC knob face (no pointer: lighting stays put while the value turns)
def knob(name, finish='silver', R=40, pad=12, S=4):
    N=(2*(R+pad))*S
    yy,xx=(np.mgrid[0:N,0:N]+0.5)/S-(R+pad)
    rr=np.hypot(xx,yy)/R; th=np.arctan2(yy,xx); inside=rr<1
    rng=np.random.default_rng(3)
    lathe=np.sin(rr*R*S*2.3+0.7*np.sin(rr*37))*0.5+0.5                   # fine turning grooves
    jitter=gaussian_filter(rng.standard_normal((N,N)),1.0)*0.15
    thL=np.arctan2(-0.7,-0.5)                                            # light from the top left
    aniso=np.abs(np.cos(th-thL))**14+0.55*np.abs(np.cos(th-thL-np.pi/2))**30   # radial streaks of machined metal
    if finish=='silver':
        base=0.50+0.34*aniso+0.05*(lathe-0.5)+0.03*jitter
        face=np.dstack([base*0.97,base*0.98,base*1.02])
    else:  # black anodised, faint violet sheen
        base=0.08+0.14*aniso+0.015*(lathe-0.5)+0.01*jitter
        face=np.dstack([base*0.95,base*0.90,base*1.20])
    # spindle dimple and a turned ring at the centre
    hub=rr<0.13
    face=np.where(hub[...,None],face*0.85+0.06*np.dstack([(np.cos(th-thL)*0.5+0.5)]*3),face)
    ring=np.exp(-((rr-0.13)/0.008)**2)
    face+= (0.25*ring*(np.cos(th-thL)*0.5+0.5))[...,None]
    # hairline chamfer: bright toward the light, dark away (diamond cut)
    ch=(rr>0.955)&inside
    chamfer=np.cos(th-thL)*0.5+0.5
    chcol=(0.35+0.85*chamfer**1.5) if finish=='silver' else (0.25+0.95*chamfer**1.5)
    face=np.where(ch[...,None],np.dstack([chcol]*3),face)
    edge=np.exp(-((rr-0.955)/0.006)**2)
    face-= (0.25*edge)[...,None]
    face=np.clip(face,0,1)
    a=np.clip((1-rr)*R*S*0.6+0.5,0,1)*inside+0                            # antialiased edge
    a=np.where(inside,np.clip((1-rr)*R*S,0,1),0.0)
    # very thin: a tight, short shadow only
    sh=gaussian_filter(np.roll(a,int(1.5*S),axis=0),1.6*S)*0.6*(1-a)
    al=np.clip(a+sh,0,1)
    rgb=np.where(al[...,None]>0,face*(a/np.maximum(al,1e-6))[...,None],0)
    save(rgb,al,name)

for nm,colour in [('violet','#A23CFF'),('cyan','#2FD8FF'),('amber','#FFB000'),('rose','#FF5FA8'),('lime','#B6F24A'),('ice','#DCE6FF')]:
    bead(colour,f'node-{nm}.png')
knob('knob-silver.png','silver'); knob('knob-black.png','black')
print('ok')
