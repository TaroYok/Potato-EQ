# Original procedural "dark marbled blade" texture, inspired by the reference: near-black plum,
# smoky lavender clouds, faint crimson, streaked along a shallow diagonal. Output 2400x1640 (2x of 1200x820).
import numpy as np
from scipy.ndimage import gaussian_filter, map_coordinates
from PIL import Image
W,H=2400,1640
rng=np.random.default_rng(7)
def fbm(oct_sig, amps, aniso=(1.0,1.0)):
    out=np.zeros((H,W))
    for s,a in zip(oct_sig,amps):
        n=gaussian_filter(rng.standard_normal((H,W)),(s*aniso[0],s*aniso[1]),mode='wrap'); out+=a*n/n.std()
    return out
# streak direction: rotate coordinates by ~-18 degrees so the grain runs like a blade
yy,xx=np.mgrid[0:H,0:W].astype(float)
th=np.radians(-18); u=xx*np.cos(th)-yy*np.sin(th); v=xx*np.sin(th)+yy*np.cos(th)
warp1=fbm([90,40],[1,0.5]); warp2=fbm([90,40],[1,0.5])
base=fbm([160,70,30,12,5],[1,0.6,0.35,0.18,0.08],aniso=(0.55,1.6))
# domain warp twice for marbling
wy=yy+warp1*60; wx=xx+warp2*60
m1=map_coordinates(base,[wy%H,wx%W],order=1,mode='wrap')
m2=map_coordinates(m1,[(yy+m1*35)%H,(xx+m1*55)%W],order=1,mode='wrap')
m=(m2-m2.mean())/m2.std()
clouds=np.clip((m+0.2)/2.6,0,1)**1.6                   # smoky lighter areas
veins=np.exp(-(np.abs(np.sin(m*3.1+v/260))/0.10)**2)*0.35 # thin bright veins following the marble
red=np.clip(fbm([200,80],[1,0.5])/2.5+0.2,0,1)          # faint crimson patches
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
col=hexc('#07050B')[None,None,:]*np.ones((H,W,1))
col+=(hexc('#3A2257')-hexc('#07050B'))*clouds[...,None]
col+=(hexc('#8E6BBE')-hexc('#3A2257'))*(clouds**3*0.55)[...,None]
col+=hexc('#B79BE0')*(veins*clouds)[...,None]*0.55
col+=(hexc('#3B0F22'))*(red*(1-clouds)*0.55)[...,None]
col=np.clip(col,0,1)
Image.fromarray((col*255+0.5).astype(np.uint8)).save('blade-tex.png')
Image.fromarray((col*255+0.5).astype(np.uint8)).resize((1200,820)).save('blade-tex-preview.jpg',quality=88)
print('ok')
