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
base=ramp([(0,'#CFE9E1'),(0.5,'#EEF8F5'),(1,'#FFFFFF')],np.clip(1-(y-PY)/PH*0.55,0,1))
diff=np.clip(npl[...,0]*-0.3+npl[...,1]*-0.5+npl[...,2]*0.81,0,1)
colp=base*(0.80+0.22*diff)[...,None]
colp+= (0.30*spec(npl,[-0.4,-0.7,0.6],18))[...,None]                       # satin sheen
colp*= (1-np.where(major,0.30,0.20)*groove*face)[...,None]                 # etched lines read as darker
colp = colp*(1-0.10*groove*face)[...,None] + hexc('#00AA88')*(0.10*groove*face)[...,None] # hint of green in the etching
inP=(dp<0)

# ---------------- chrome tube bezel
BX,BY,BW,BH=72,58,1056,516; RING=58; RO,RI=74,16
cx,cy=BX+BW/2,BY+BH/2
do=sdrr(cx,cy,BW/2,BH/2,RO); di=sdrr(cx,cy,BW/2-RING,BH/2-RING,RI)
to=np.clip(-do,0,None); ti=np.clip(di,0,None)
sac=np.clip(to/(to+ti+1e-9),0,1)
A=24.0
tube=A*np.clip(1-(2*sac-1)**2,0,1)**0.5
step=np.clip(ti/4,0,1)
hb=tube*step
inB=(do<0)&(di>0)
hb=np.where(inB,hb,0)
nb=normals(hb); nx,ny,nz=nb[...,0],nb[...,1],nb[...,2]
rx,ry=2*nz*nx,2*nz*ny; u,v=rx,-ry
env=0.50+0.50*np.clip((v+0.10)/0.75,0,1)
env-=0.62*np.exp(-((v+0.16)/0.07)**2)
env-=0.30*np.clip((-v-0.25)/0.45,0,1)
env+=0.30*np.exp(-((v+0.42)/0.10)**2)
env+=0.55*np.exp(-(((u+0.45)/0.20)**2+((v-0.55)/0.13)**2))
env+=0.40*np.exp(-(((u-0.60)/0.16)**2+((v-0.30)/0.18)**2))
env=np.clip(env,0,1.25)
colb=ramp([(0,'#001A14'),(0.22,'#004A3B'),(0.42,'#008A6E'),(0.58,'#00AA88'),(0.74,'#5ED6BC'),(0.88,'#CFF7EC'),(1.0,'#FFFFFF')],env/1.15)
if irid:
    slope=np.clip((1-nz)*2.4,0,1); ph=(1-nz)*4.5+0.2*u
    film=0.5+0.5*np.cos(2*np.pi*(ph[...,None]+np.array([0.0,0.33,0.67])))
    colb=colb*(1-0.22*slope[...,None])+film*0.22*slope[...,None]
colb+=(0.80*spec(nb,[-0.45,-0.65,0.62],220)+0.32*spec(nb,[0.6,-0.35,0.72],90))[...,None]
colb+=(0.20*(1-nz)**3)[...,None]
colb*=np.clip(0.45+0.55*np.clip(ti/5,0,1),0,1)[...,None]
colb=np.clip(colb,0,1)

# ---------------- compositing: page shadow, plate, bezel shadow on plate, bezel
page=np.ones((H,W,3))
plate_sh=gaussian_filter(np.roll(inP.astype(float),int(14*S),axis=0),12*S)*0.30
img=page*(1-plate_sh[...,None])+hexc('#003D31')*plate_sh[...,None]*0  # darken page
img=page*(1-plate_sh[...,None]*0.9)
img=np.where(inP[...,None],colp,img)
bshadow=gaussian_filter(np.roll((do<0).astype(float),int(9*S),axis=0),8*S)*0.55
contact=gaussian_filter(np.roll((do<0).astype(float),int(2*S),axis=0),2*S)*0.35
shade=np.clip(bshadow+contact,0,0.75)*inP*(do>=0)
img=img*(1-shade[...,None])+hexc('#00382D')*shade[...,None]*0.35
img=np.where(inB[...,None],colb,img)
# antialias by downsampling 2x happens in the browser (image shown at half size); write RGBA with the screen hole transparent
alpha=np.ones((H,W)); alpha[(di<=0)]=0.0
out=np.dstack([np.clip(img,0,1),alpha])
name='panel'+('-irid' if irid else '')+'.png'
Image.fromarray((out*255+0.5).astype(np.uint8),'RGBA').save(name,optimize=True)
print(name)
