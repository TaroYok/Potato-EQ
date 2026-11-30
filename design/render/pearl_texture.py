# Original procedural "black pearl" finish in the style of a Doppler Black Pearl: near-black metal with fluid,
# heavily warped swirls of violet, electric blue and magenta, lit like polished candy-coated metal.
# Output 2400x1640 (2x of the 1200x820 panel image).
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from PIL import Image
W,H=2400,1640
rng=np.random.default_rng(11)
def field(sig,aniso=(1,1)):
    n=gaussian_filter(rng.standard_normal((H,W)),(sig*aniso[0],sig*aniso[1]),mode='wrap'); return n/n.std()
yy,xx=np.mgrid[0:H,0:W].astype(float)
def warp(f,ax,ay):
    return map_coordinates(f,[(yy+ay)%H,(xx+ax)%W],order=1,mode='wrap')
# flowing liquid-metal marble: three rounds of domain warping on a multi-scale field
base=field(120)*1.0+field(50)*0.55+field(20)*0.25+field(8)*0.10
q1x,q1y=field(140)*90,field(140)*90
m=warp(base,q1x,q1y)
q2x,q2y=gaussian_filter(m,6)*70,gaussian_filter(np.roll(m,300,1),6)*70
m=warp(m,q2x,q2y)
m=warp(m,gaussian_filter(m,4)*40,-gaussian_filter(m,4)*25)
m=(m-m.mean())/m.std()
# bands of colour following the flow (the swirled "ink lines" of the finish)
s=np.sin(m*2.6)                       # flowing bands
band=np.clip(s*0.5+0.5,0,1)
hue=np.clip(field(260)*0.5+0.5+0.25*np.sin(m*1.1),0,1)   # slow drift between blue, violet and magenta
hexc=lambda h:np.array([int(h[i:i+2],16)/255 for i in (1,3,5)])
blue,violet,mag=hexc('#2338E8'),hexc('#7B2FE6'),hexc('#C23BC8')
tint=np.where(hue[...,None]<0.5, blue+(violet-blue)*(hue[...,None]*2), violet+(mag-violet)*((hue[...,None]-0.5)*2))
# mostly black: colour only lives in the bright bands, the rest falls to deep black-violet
amt=gaussian_filter(band,1.5)**2.6
import os
MIX=float(os.environ.get('PT_MIX','0.4')); TA=float(os.environ.get('PT_TINT','0.50')); SP=float(os.environ.get('PT_SPEC','0.20'))
tint=tint*(1-MIX)+hexc('#5A4A86')*MIX               # softer, less saturated colour
col=hexc('#0B0912')+(tint*TA)*amt[...,None]+hexc('#1A1028')*(1-amt)[...,None]*0.55
# polished metal: treat the marble as height and light it, plus pearly sheen streaks
hgt=gaussian_filter(band,2.0)
gy,gx=np.gradient(hgt); nrm=np.dstack([-gx*28,-gy*28,np.ones_like(gx)]); nrm/=np.linalg.norm(nrm,axis=2,keepdims=True)
L=np.array([-0.45,-0.6,0.66]); L/=np.linalg.norm(L); Hh=L+np.array([0,0,1]); Hh/=np.linalg.norm(Hh)
spec=np.clip((nrm*Hh).sum(2),0,1)**60
col+=(np.array([0.85,0.80,1.0])*spec*0.55*np.clip(amt*1.4,0,1))[...,None] if False else np.array([0.85,0.80,1.0])*(spec*SP*np.clip(amt*1.4,0,1))[...,None]
fine=np.clip(np.sin(m*9.0)*0.5+0.5,0,1)**8*amt*0.10          # thin bright filaments inside the bands
col+=(tint*0.6+0.4)*fine[...,None]
col=np.clip(col,0,1)
Image.fromarray((col*255+0.5).astype(np.uint8)).save(os.environ.get('PT_OUT','pearl-tex-soft.png'))
Image.fromarray((col*255+0.5).astype(np.uint8)).resize((1200,820)).save(os.environ.get('PT_OUT','pearl-tex-soft.png').replace('.png','-preview.jpg'),quality=88)
print('ok')
