# Renders a 3D chrome bezel with embossed topographic relief (height field -> normals -> studio chrome shading).
import numpy as np, sys
from scipy.ndimage import gaussian_filter
from PIL import Image

S=2                                  # supersampling / retina scale
IW,IH=1200,620                       # output image (CSS px)
FX,FY,FW,FH=40,28,1120,520           # bezel frame inside the image
RING=66                              # bezel width
R_OUT,R_IN=60,26
iridescent = len(sys.argv)>1 and sys.argv[1]=='irid'
style = sys.argv[2] if len(sys.argv)>2 else 'green'

W,H=IW*S,IH*S
y,x=np.mgrid[0:H,0:W].astype(np.float64)/S          # CSS px coordinates
cx,cy=FX+FW/2,FY+FH/2
def sd_round_rect(px,py,hx,hy,r):
    qx=np.abs(px-cx)-hx+r; qy=np.abs(py-cy)-hy+r
    return np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-r
d_out=sd_round_rect(x,y,FW/2,FH/2,R_OUT)
d_in =sd_round_rect(x,y,FW/2-RING,FH/2-RING,R_IN)
t_out=np.clip(-d_out,0,None); t_in=np.clip(d_in,0,None)

# --- height: a full rounded chrome tube around the screen, then a small machined step down into the screen
inside_ring=(d_out<0)&(d_in>0)
sacross=np.clip(t_out/(t_out+t_in+1e-9),0,1)            # 0 at outer edge .. 1 at screen edge
A=26.0
tube=A*np.sqrt(np.clip(1-(2*sacross-1)**2,0,1))**0.9
step=np.clip(t_in/5,0,1)                                # crisp little step at the screen edge
hbase=tube*step + 3.0*(1-step)*np.clip(t_in/5,0,1)
# --- topographic relief, raised thin ridges on the top surface
rng=np.random.default_rng(11)
Fz=np.zeros_like(x)
for _ in range(8):
    hx,hy=rng.uniform(-60,IW+60),rng.uniform(-60,IH+60); s=rng.uniform(110,240); a=rng.uniform(-1,1.4)
    Fz+=a*np.exp(-((x-hx)**2+(y-hy)**2)/(2*s*s))
Fz+=0.10*np.sin(x/160+1.3)*np.cos(y/120+4.1)
Fz=(Fz-Fz.min())/(Fz.max()-Fz.min())
L=34
g=Fz*L-np.floor(Fz*L)
ridge=np.exp(-((g-0.5)/0.09)**2)
top_mask=np.clip((t_out-8)/8,0,1)*np.clip((t_in-10)/8,0,1)
h=hbase-0.45*ridge*top_mask        # engraved grooves, shallow

inside=(d_out<0)&(d_in>0)
h=np.where(inside,h,0.0)

# --- normals (in CSS px units)
gy,gx=np.gradient(h, 1.0/S)
n=np.dstack([-gx,-gy,np.ones_like(h)]); n/=np.linalg.norm(n,axis=2,keepdims=True)
nx,ny,nz=n[...,0],n[...,1],n[...,2]

# --- studio environment, looked up by reflection direction (view straight on)
rx,ry,rz=2*nz*nx,2*nz*ny,2*nz*nz-1
u,v=rx,-ry                                   # v>0 = reflection points up
env=0.50+0.50*np.clip((v+0.10)/0.75,0,1)                        # sky brighter above
env-=0.62*np.exp(-((v+0.16)/0.07)**2)                             # sharp dark horizon line
env-=0.30*np.clip((-v-0.25)/0.45,0,1)                             # darker floor
env+=0.30*np.exp(-((v+0.42)/0.10)**2)                             # floor bounce light
env+=0.55*np.exp(-(((u+0.45)/0.20)**2+((v-0.55)/0.13)**2))        # softbox top-left
env+=0.40*np.exp(-(((u-0.60)/0.16)**2+((v-0.30)/0.18)**2))        # strip light right
env=np.clip(env,0,1.25)

def ramp(stops,t):
    t=np.clip(t,0,1); out=np.zeros(t.shape+(3,))
    for i in range(len(stops)-1):
        (a,ca),(b,cb)=stops[i],stops[i+1]
        m=(t>=a)&(t<=b); f=((t-a)/(b-a))[m][:,None]
        out[m]=np.array(ca)*(1-f)+np.array(cb)*f
    return out
hexc=lambda s:[int(s[i:i+2],16)/255 for i in (1,3,5)]
if style=='green':
    stops=[(0,hexc('#001A14')),(0.22,hexc('#004A3B')),(0.42,hexc('#008A6E')),(0.58,hexc('#00AA88')),(0.74,hexc('#5ED6BC')),(0.88,hexc('#CFF7EC')),(1.0,hexc('#FFFFFF'))]
else:
    stops=[(0,hexc('#1E222B')),(0.30,hexc('#6B7080')),(0.50,hexc('#A9ADBA')),(0.70,hexc('#D8DAE2')),(0.88,hexc('#F6F7FA')),(1.0,hexc('#FFFFFF'))]
col=ramp(stops,env/1.15)

g2=Fz*L-np.floor(Fz*L)
catch=np.exp(-((g2-0.62)/0.07)**2)*top_mask
col*=(1-0.32*ridge*top_mask)[...,None]
col+=(0.16*catch)[...,None]

# thin-film iridescence on the steep bevels (restrained)
if iridescent:
    slope=np.clip((1-nz)*2.2,0,1)
    ph=(1-nz)*5.5+0.15*u
    film=0.5+0.5*np.cos(2*np.pi*(ph[...,None]+np.array([0.0,0.33,0.67])))
    col=col*(1-0.28*slope[...,None])+film*0.28*slope[...,None]

# specular highlights (two lights) + fresnel rim
def nrm(a): a=np.array(a,float); return a/np.linalg.norm(a)
for Ld,power,amt in [(nrm([-0.45,-0.65,0.62]),220,0.75),(nrm([0.6,-0.35,0.72]),90,0.35)]:
    Hh=nrm(Ld+np.array([0,0,1.0]))
    spec=np.clip(nx*Hh[0]+ny*Hh[1]+nz*Hh[2],0,1)**power*amt
    col+=spec[...,None]
col+=(0.22*(1-nz)**3)[...,None]

# ambient occlusion: cavities darker, plus contact shading where the lip meets the screen
ao=np.clip(gaussian_filter(h,4*S)-h,0,None)
col*=np.clip(1-0.035*ao,0.55,1)[...,None]
col*=np.clip(0.55+0.45*np.clip(t_in/6,0,1),0,1)[...,None]
col=np.clip(col,0,1)

alpha=inside.astype(np.float64)
# drop shadow on the page (green-tinted), under the whole object
outer=(d_out<0).astype(np.float64)
sh=gaussian_filter(np.roll(outer,int(16*S),axis=0),14*S)*0.42
sh2=gaussian_filter(np.roll(outer,int(4*S),axis=0),3*S)*0.25
shadow=np.clip(sh+sh2,0,0.6)*(1-outer)
shadow_col=np.array(hexc('#003D31'))
rgb=col*alpha[...,None]+shadow_col*shadow[...,None]
a=np.clip(alpha+shadow,0,1)
rgb=np.where(a[...,None]>0,rgb/np.maximum(a[...,None],1e-6),0)
img=np.dstack([rgb,a])
out=Image.fromarray((img*255+0.5).astype(np.uint8),'RGBA')
name=f"bezel-{style}{'-irid' if iridescent else ''}.png"
out.save(name,optimize=True)
print(name, out.size)
