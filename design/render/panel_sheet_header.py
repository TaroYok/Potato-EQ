# One continuous thin glass sheet over the whole panel; the bezel is a raised, molded bump in that sheet.
import numpy as np, sys
from scipy.ndimage import gaussian_filter, map_coordinates
from PIL import Image
import os as _o0
YS=int(_o0.environ.get('YSHIFT','0'))          # extra glass at the top for the header
S=2; IW,IH=1454,820+YS; W,H=IW*S,IH*S
y,x=np.mgrid[0:H,0:W].astype(np.float64)/S
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
def sdrr(cx,cy,hx,hy,r):
    qx=np.abs(x-cx)-hx+r; qy=np.abs(y-cy)-hy+r
    return np.hypot(np.maximum(qx,0),np.maximum(qy,0))+np.minimum(np.maximum(qx,qy),0)-r
def normals(h):
    gy,gx=np.gradient(h,1.0/S); n=np.dstack([-gx,-gy,np.ones_like(h)]); return n/np.linalg.norm(n,axis=2,keepdims=True)
def nrm(a): a=np.array(a,float); return a/np.linalg.norm(a)
def ramp(stops,t):
    t=np.clip(t,0,1); out=np.zeros(t.shape+(3,))
    for i in range(len(stops)-1):
        (a,ca),(b,cb)=stops[i],stops[i+1]; m=(t>=a)&(t<=b); f=((t-a)/(b-a))[m][:,None]; out[m]=hexc(ca)*(1-f)+hexc(cb)*f
    return out

# ---- layout
PX,PY,PW,PH=20,16,1414,780+YS; PR=58           # the whole panel (sheet edge)
cx,cy=600,316+YS                                # analyzer centre (unchanged from the single-bezel panel)
cyd=635+YS                                     # dock window centre, right under the shared divider
YDIV=545+YS; OCY,OHY=406+YS,319                    # shared divider bar; one outer tube around both windows
CHX,CHY,CR=499,229,45                        # bezel centre line (half sizes, corner radius)
WB,A=28.0,22.0                               # bump half-width scale and height
dp=sdrr(PX+PW/2,PY+PH/2,PW/2,PH/2,PR); tp=np.clip(-dp,0,None); inP=dp<0
XDIV=1099; MCX,MHX=1226,85                     # meter column: vertical divider bar and meter window
OCX,OHX=(101+1353)/2,(1353-101)/2              # outer tube now wraps analyzer, dock and meter
dout=np.abs(sdrr(OCX,OCY,OHX,OHY,CR))
dseg=np.hypot(np.maximum(np.abs(x-cx)-CHX,0),y-YDIV)
KS=18.0; hmix=np.clip(0.5+0.5*(dseg-dout)/KS,0,1)
dvert=np.hypot(x-XDIV,np.maximum(np.abs(y-OCY)-OHY,0))
dc=np.minimum(np.minimum(dout,dseg),dvert)                     # flush join: the bar meets the outer tube with no swelling
dc2=dc
HOLE=(CHX-WB*1.5, CHY-WB*1.5, 14)            # screen: just inside where the bump has faded out
dh=sdrr(cx,cy,HOLE[0],HOLE[1],HOLE[2]); dh2=sdrr(cx,cyd,CHX-WB*1.5,48,14); dh3=sdrr(MCX,OCY,MHX,OHY-WB*1.5,14); inHole=(dh<0)|(dh2<0)|(dh3<0)

# ---- under the glass: satin lilac-white plate etched with dense contours
rng=np.random.default_rng(23); Fz=np.zeros_like(x)
for _ in range(10):
    hx,hy=rng.uniform(-80,IW+80),rng.uniform(-80,IH+80); s=rng.uniform(90,230); a=rng.uniform(-1,1.4)
    Fz+=a*np.exp(-((x-hx)**2+(y-hy)**2)/(2*s*s))
Fz+=0.08*np.sin(x/180+1.0)*np.cos(y/140+2.0)
Fz=(Fz-Fz.min())/(Fz.max()-Fz.min())
L=120; g=Fz*L-np.floor(Fz*L)
gyF,gxF=np.gradient(Fz*L,1.0/S); grad=np.hypot(gxF,gyF)+1e-6
dist=np.minimum(g,1-g)/grad
major=(np.floor(Fz*L+0.5)%5==0)
groove=np.exp(-(dist/np.where(major,0.75,0.5))**2)
plate=ramp([(0,'#08070C'),(0.6,'#100D18'),(1,'#1A1626')],np.clip(1-(y-PY)/PH,0,1))
import os as _os
BLADE=float(_os.environ.get('BLADE','0'))
if BLADE>0:   # subtle marbled-blade texture in the black plate, under the etched contours
    tex=np.asarray(Image.open('blade-tex.png').convert('RGB').resize((W,H)),dtype=np.float64)/255
    plate=plate*(1-BLADE)+np.maximum(plate,tex)*BLADE
PEARL=float(_os.environ.get('PEARL','0'))
METALREFL=float(_os.environ.get('METALREFL','0'))   # how much of the tube's light the metal reflects (pump: rest < peak)
METALTOPO=_os.environ.get('METALTOPO','0')=='1'      # topography lines as metal instead of flat etched lilac
# direction from each point toward the tube, and how much tube light reaches it
gyd,gxd=np.gradient(dc,1.0/S); gl=np.hypot(gxd,gyd)+1e-6; tx,ty=-gxd/gl,-gyd/gl
reach=np.exp(-np.maximum(dc-WB*0.9,0)/85.0)
TUBECOL=hexc('#A23CFF')*0.85+hexc('#E6C8FF')*0.35
Ldir=np.array([-0.55,-0.83])                          # studio key light, top left, in the plane
if PEARL>0:   # black pearl finish replaces the plate and its etched contours
    ptex=np.asarray(Image.open(_os.environ.get('PEARLTEX','pearl-tex.png')).convert('RGB').resize((W,H)),dtype=np.float64)/255
    plate=ptex*PEARL
    lum=ptex.mean(2); metal=np.clip((lum-0.06)/0.22,0,1)
    hm=gaussian_filter(lum,1.5*S); gyh,gxh=np.gradient(hm); gh=np.hypot(gxh,gyh)+1e-6; mx,my=gxh/gh,gyh/gh
    face=np.clip(-(mx*tx+my*ty),0,1)                  # metal slopes that face the tube catch it
    plate+=TUBECOL*(METALREFL*0.55*metal*reach*(0.25+0.75*face**2))[...,None]
elif METALTOPO:
    # metal lines: brightness follows how each line faces the light, like machined/engraved metal
    lx,ly=gxF/grad,gyF/grad                             # across-line direction
    key=np.abs(lx*Ldir[0]+ly*Ldir[1])**3
    tube=np.abs(lx*tx+ly*ty)**2
    w=np.where(major,1.0,0.7)*groove
    metalc=hexc('#2E2A3E')+(hexc('#B4ABCF')-hexc('#2E2A3E'))*(0.12+0.88*key)[...,None]
    plate=plate*(1-w[...,None]*0.7)+metalc*(w*0.7)[...,None]
    plate+=TUBECOL*(METALREFL*0.32*w*reach**1.6*(0.15+0.85*tube**2))[...,None]
else:
    plate+=hexc('#9C86D9')*(np.where(major,0.30,0.17)*groove)[...,None]

# ---- the sheet: thin everywhere, a smooth molded bump for the bezel, rounded at the panel's edge
EB=10.0
edge=EB*np.sqrt(1-(1-np.minimum(tp/EB,1))**2)            # rounded sheet edge
b1=np.exp(-(np.abs(dc)/WB)**4); b2=b1*0
bump=A*np.maximum(b1,b2)
T0=1.6                                                  # sheet thickness
h=np.where(inP,edge*0.25+bump,0.0)
thick=np.where(inP,T0+bump*1.9,0.0)
n=normals(h); nx,ny,nz=n[...,0],n[...,1],n[...,2]

# refraction of the plate through the sheet (screen area is left for the live screen beneath)
k=0.95
sy=(y+ny*thick*k)*S; sx=(x+nx*thick*k)*S
refr=np.dstack([map_coordinates(plate[...,c],[sy,sx],order=1,mode='nearest') for c in range(3)])
absorb=np.array([0.012,0.030,0.004])
body=refr*np.exp(-thick[...,None]*absorb[None,None,:])
glow=np.clip(bump/A,0,1)
if PEARL>0 or METALTOPO:   # the tube is solid glowing glass: the finish beneath mostly doesn't show through it
    occ=np.clip(glow*1.25,0,1)**0.9; OK_=0.92 if PEARL>0 else 0.7
    body=body*(1-OK_*occ)[...,None]+hexc('#0B0714')*(OK_*occ)[...,None]
crestline=np.exp(-(np.minimum(np.abs(dc),np.abs(dc2))/(WB*0.45))**2)
import os
LIGHT=float(os.environ.get('LIGHT','1')); DLIGHT=float(os.environ.get('DLIGHT',os.environ.get('LIGHT','1'))); SUF=os.environ.get('SUF','')
NEON=hexc('#A23CFF'); CORE=hexc('#E6C8FF')
LMAP=np.where(b1>=b2,LIGHT,DLIGHT)            # each tube has its own switch
body=body+NEON*((0.74*LMAP+0.07*(1-LMAP))*glow**1.2)[...,None]+CORE*(0.30*LMAP*crestline*glow)[...,None]

# reflections: a finite-distance camera, so flat glass reflects a gently varying studio
D=1700.0
vx,vy,vz=(x-cx)/D,(y-cy)/D,np.ones_like(x); vl=np.sqrt(vx*vx+vy*vy+vz*vz); vx,vy,vz=vx/vl,vy/vl,vz/vl
dot=nx*vx+ny*vy+nz*vz
rx,ry,rz=2*dot*nx-vx,2*dot*ny-vy,2*dot*nz-vz
u,v=rx,-ry
env=0.55+0.45*np.clip((v+0.10)/0.75,0,1)
env-=0.55*np.exp(-((v+0.16)/0.07)**2)
env+=0.60*np.exp(-(((u+0.45)/0.20)**2+((v-0.55)/0.13)**2))
env+=0.40*np.exp(-(((u-0.60)/0.16)**2+((v-0.30)/0.18)**2))
env+=1.10*np.exp(-((v-0.42)/0.06)**2)+0.85*np.exp(-((u+0.42)/0.06)**2)
env=np.clip(env,0,1.6)
F=np.clip((0.04+0.96*(1-np.clip(dot,0,1))**5)*1.6,0,0.9)
# a broad window reflection sweeping diagonally across the whole sheet (sells the flat glass)
sweep=np.exp(-(((x-y*0.55)-430)/150)**2)*0.10+np.exp(-(((x-y*0.55)-760)/40)**2)*0.07
refl=np.dstack([env*0.97,env*0.98,env])
glass=body*(1-F[...,None])+refl*F[...,None]+sweep[...,None]
glass*=(1-0.40*np.clip((1-nz)*1.8,0,1)**2)[...,None]
def spec(Ld,p):
    Hh=nrm(nrm(Ld)+np.array([0,0,1.0])); return np.clip(nx*Hh[0]+ny*Hh[1]+nz*Hh[2],0,1)**p
glass+=(0.95*spec([-0.45,-0.65,0.62],260)+0.45*spec([0.6,-0.35,0.72],120))[...,None]
# bright rim where the sheet's rounded edge catches the light
rim=np.exp(-((tp-2.0)/1.6)**2)*inP
glass+=(0.35*rim*np.clip(0.4+(-(y-cy)/PH),0,1))[...,None]
lit=np.clip(bump/A,0,1)*LMAP
bloom=gaussian_filter(lit,10*S)*0.55+gaussian_filter(lit,28*S)*0.35
glass+=hexc('#A24BFF')*(bloom*(1-np.clip(bump/A*1.3,0,1)))[...,None]
GLINT=float(_os.environ.get('GLINT','0'))   # light refracting in the glass on peaks: flanks of the tube and the sheet's edge
if GLINT>0:
    flank=np.clip((1-nz)*3.0,0,1)**1.5*np.exp(-np.maximum(dc-WB*1.6,0)/30.0)*(1-np.clip(bump/A,0,1))
    glass+=TUBECOL*(GLINT*(0.22*flank+0.14*rim))[...,None]
glass=np.clip(glass,0,1)

# page with the panel's soft shadow
page=np.ones((H,W,3))*hexc('#05040A')
shadow=gaussian_filter(np.roll(inP.astype(float),int(14*S),axis=0),12*S)*0.28
page=page*(1-shadow[...,None])
img=np.where(inP[...,None],glass,page)
alpha=np.where(inHole,0.0,1.0)
Image.fromarray((np.dstack([img,alpha])*255+0.5).astype(np.uint8),'RGBA').save(f'sheet-header-base{SUF}.png',optimize=True)

# overlay for the screen: the same sheet's reflections, as a see-through white layer
ov=np.clip(F*env*0.55+sweep*0.45,0,0.25)*inHole
spill=np.clip(bloom*0.9,0,0.35)*inHole
ov_rgb=(np.ones((H,W,3))*ov[...,None]+hexc('#A24BFF')*spill[...,None])/np.maximum(ov+spill,1e-6)[...,None]
ov=np.clip(ov+spill,0,0.5)
Image.fromarray((np.dstack([ov_rgb,ov])*255+0.5).astype(np.uint8),'RGBA').save(f'sheet-header-overlay{SUF}.png',optimize=True)
hx_,hy_,hr_=HOLE
print('meter hole', MCX-MHX, OCY-(OHY-WB*1.5), 2*MHX, 2*(OHY-WB*1.5)); print('hole', round(cx-hx_,1), round(cy-hy_,1), round(2*hx_,1), round(2*hy_,1), hr_)
