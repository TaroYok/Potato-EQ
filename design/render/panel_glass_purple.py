import numpy as np, sys
from scipy.ndimage import gaussian_filter
from PIL import Image
S=2; IW,IH=1200,640; W,H=IW*S,IH*S
y,x=np.mgrid[0:H,0:W].astype(np.float64)/S
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
def sdrr(cx,cy,hx,hy,r):
    qx=np.abs(x-cx)-hx+r; qy=np.abs(y-cy)-hy+r
    return np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-r
def normals(h):
    gy,gx=np.gradient(h,1.0/S); n=np.dstack([-gx,-gy,np.ones_like(h)]); return n/np.linalg.norm(n,axis=2,keepdims=True)
def nrm(a): a=np.array(a,float); return a/np.linalg.norm(a)
def spec(n,Ld,p):
    Hh=nrm(nrm(Ld)+np.array([0,0,1.0])); return np.clip(n[...,0]*Hh[0]+n[...,1]*Hh[1]+n[...,2]*Hh[2],0,1)**p
def ramp(stops,t):
    t=np.clip(t,0,1); out=np.zeros(t.shape+(3,))
    for i in range(len(stops)-1):
        (a,ca),(b,cb)=stops[i],stops[i+1]; m=(t>=a)&(t<=b); f=((t-a)/(b-a))[m][:,None]; out[m]=hexc(ca)*(1-f)+hexc(cb)*f
    return out
irid = 'irid' in sys.argv

# ---------------- faceplate: satin mint-white slab with a rounded edge and dense etched contours
PX,PY,PW,PH=20,16,1160,600; PR=58
dp=sdrr(PX+PW/2,PY+PH/2,PW/2,PH/2,PR); tp=np.clip(-dp,0,None)
EB=10.0
hp=EB*np.sqrt(1-(1-np.minimum(tp/EB,1))**2)
rng=np.random.default_rng(23); Fz=np.zeros_like(x)
for _ in range(10):
    hx,hy=rng.uniform(-80,IW+80),rng.uniform(-80,IH+80); s=rng.uniform(90,230); a=rng.uniform(-1,1.4)
    Fz+=a*np.exp(-((x-hx)**2+(y-hy)**2)/(2*s*s))
Fz+=0.08*np.sin(x/180+1.0)*np.cos(y/140+2.0)
Fz=(Fz-Fz.min())/(Fz.max()-Fz.min())
L=120; g=Fz*L-np.floor(Fz*L)
# line width stays constant in pixels: scale the groove by the local gradient
gyF,gxF=np.gradient(Fz*L,1.0/S); grad=np.hypot(gxF,gyF)+1e-6
dist=np.minimum(g,1-g)/grad                      # px distance to nearest contour
major=(np.floor(Fz*L+0.5)%5==0)
groove=np.exp(-(dist/np.where(major,0.75,0.5))**2)
face=np.clip((tp-EB)/4,0,1)
hp=hp-0.35*groove*face
npl=normals(hp)
base=ramp([(0,'#E2DAF0'),(0.5,'#F4F1FA'),(1,'#FFFFFF')],np.clip(1-(y-PY)/PH*0.55,0,1))
diff=np.clip(npl[...,0]*-0.3+npl[...,1]*-0.5+npl[...,2]*0.81,0,1)
colp=base*(0.80+0.22*diff)[...,None]
colp+= (0.30*spec(npl,[-0.4,-0.7,0.6],18))[...,None]                       # satin sheen
colp*= (1-np.where(major,0.30,0.20)*groove*face)[...,None]                 # etched lines read as darker
colp = colp*(1-0.10*groove*face)[...,None] + hexc('#6B3FC2')*(0.10*groove*face)[...,None] # hint of green in the etching
inP=(dp<0)

# ---------------- clear tinted glass tube bezel
from scipy.ndimage import map_coordinates
BX,BY,BW,BH=72,58,1056,516; RING=58; RO,RI=74,16
cx,cy=BX+BW/2,BY+BH/2
do=sdrr(cx,cy,BW/2,BH/2,RO); di=sdrr(cx,cy,BW/2-RING,BH/2-RING,RI)
to=np.clip(-do,0,None); ti=np.clip(di,0,None)
sac=np.clip(to/(to+ti+1e-9),0,1)
A=24.0
tube=A*np.clip(1-(2*sac-1)**2,0,1)**0.5
inB=(do<0)&(di>0)
hb=np.where(inB,tube,0)
nb=normals(hb); nx,ny,nz=nb[...,0],nb[...,1],nb[...,2]

# what sits behind the glass: the faceplate, with the glass's own soft shadow + caustic on it
page=np.ones((H,W,3))
plate_sh=gaussian_filter(np.roll(inP.astype(float),int(14*S),axis=0),12*S)*0.30
under=page*(1-plate_sh[...,None]*0.9)
under=np.where(inP[...,None],colp,under)
outerB=(do<0).astype(float)
gshadow=gaussian_filter(np.roll(outerB,int(10*S),axis=0),9*S)*0.22
caustic=gaussian_filter(np.roll(np.clip(hb/A,0,1)**3,int(12*S),axis=0),5*S)*0.55
under=under*(1-gshadow[...,None]*hexc('#9FE6D3')[None,None,:]*0+ 0)  # keep
under=under*(1-gshadow[...,None])+hexc('#6B3FC2')*(gshadow*0.55)[...,None]
under=under+hexc('#C9A7FF')*(caustic*inP*(1-inB))[...,None]*0.5

# refraction: look up the plate behind, shifted by the surface slope (thicker = stronger bend)
thick=hb*2.0
k=1.25
sy=(y + ny*thick*k)*S; sx=(x + nx*thick*k)*S
refr=np.dstack([map_coordinates(under[...,c],[sy,sx],order=1,mode='nearest') for c in range(3)])
# absorption through the tinted glass (Beer–Lambert): reds absorbed most, greens least
absorb=np.array([0.0105,0.0245,0.0040])          # royal purple: greens absorbed most
trans=np.exp(-thick[...,None]*absorb[None,None,:])
body=refr*trans + hexc('#6B3FC2')*(0.06*np.clip(thick/48,0,1))[...,None]
# reflection of the studio (neutral), weighted by fresnel; steep sides reflect more
rx,ry=2*nz*nx,2*nz*ny; u,v=rx,-ry
env=0.55+0.45*np.clip((v+0.10)/0.75,0,1)
env-=0.55*np.exp(-((v+0.16)/0.07)**2)
env+=0.60*np.exp(-(((u+0.45)/0.20)**2+((v-0.55)/0.13)**2))
env+=0.40*np.exp(-(((u-0.60)/0.16)**2+((v-0.30)/0.18)**2))
env+=1.10*np.exp(-((v-0.42)/0.06)**2)                           # long strip light: streak along the top/bottom runs
env+=0.85*np.exp(-((u+0.42)/0.06)**2)                           # and along the side runs
env=np.clip(env,0,1.6)
F=0.05+0.95*(1-nz)**5
F=np.clip(F*1.6+0.10*np.exp(-((v-0.42)/0.06)**2)+0.10*np.exp(-((u+0.42)/0.06)**2),0,0.92)
refl=np.dstack([env*0.95,env,env*0.98])
glass=body*(1-F[...,None])+refl*F[...,None]
# total-internal-reflection darkening on the steep inner walls, a bright core line along the crest
glass*= (1-0.42*np.clip((1-nz)*1.8,0,1)**2)[...,None]
crest=np.exp(-((sac-0.5)/0.10)**2)*inB
glass+= (0.04*crest)[...,None]
if irid:
    slope=np.clip((1-nz)*2.4,0,1); ph=(1-nz)*4.5+0.2*u
    film=0.5+0.5*np.cos(2*np.pi*(ph[...,None]+np.array([0.0,0.33,0.67])))
    glass=glass*(1-0.18*slope[...,None])+film*0.18*slope[...,None]
glass+=(0.95*spec(nb,[-0.45,-0.65,0.62],260)+0.45*spec(nb,[0.6,-0.35,0.72],120))[...,None]
glass*=np.clip(0.55+0.45*np.clip(ti/4,0,1),0,1)[...,None]
glass=np.clip(glass,0,1)

img=np.where(inB[...,None],glass,under)
alpha=np.ones((H,W)); alpha[(di<=0)]=0.0
out=np.dstack([np.clip(img,0,1),alpha])
name='glass-purple'+('-irid' if irid else '')+'.png'
Image.fromarray((out*255+0.5).astype(np.uint8),'RGBA').save(name,optimize=True)
print(name)
