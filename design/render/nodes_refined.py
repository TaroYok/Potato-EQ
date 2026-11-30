# Refined glass bead node: clearer and quieter than bead2. Colour sits mostly in the rim (where the light travels
# through more glass), the centre is close to clear, highlights are small and soft, the halo is faint.
import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
def save(rgb,alpha,name):
    Image.fromarray((np.dstack([np.clip(rgb,0,1),np.clip(alpha,0,1)])*255+0.5).astype(np.uint8),'RGBA').save(name,optimize=True)
def bead(colour,name,R=13,pad=12,S=4):
    N=(2*(R+pad))*S
    yy,xx=(np.mgrid[0:N,0:N]+0.5)/S-(R+pad)
    x,y=xx/R,yy/R; r=np.hypot(x,y)
    z=np.sqrt(np.clip(1-r*r,0,1)); c=hexc(colour)
    aa=np.clip((1-r)*R*S,0,1)
    # tint: light at the centre, deeper toward the rim
    edge=np.clip((r-0.35)/0.65,0,1)**1.6
    col=c*(0.74+0.30*edge)[...,None]
    # soft focused light inside the lower rim
    cres=np.exp(-((r-0.80)/0.12)**2)*np.clip(y+0.2,0,1)**1.8
    col=col+(0.35*c+0.25)*(0.55*cres)[...,None]
    # thin bright rim, brighter on top, and a darker refraction band just inside it
    col*= (1-0.30*np.exp(-((r-0.90)/0.06)**2))[...,None]
    col+= (0.40*np.exp(-((r-0.975)/0.018)**2)*(0.30+0.70*np.clip(-y+0.35,0,1)))[...,None]
    # small soft window reflection and a tiny point highlight
    wx,wy=(x+0.28)/0.24,(y+0.52)/0.12
    win=gaussian_filter(np.clip(1-(np.abs(wx)**2.4+np.abs(wy)**2.4),0,1),0.8*S)**0.9
    col+= (0.42*win)[...,None]
    pt=np.exp(-(((x+0.05)**2+(y+0.60)**2)/0.0016)); col+=(0.55*pt)[...,None]
    col=np.clip(col,0,1)
    # translucency: about half see-through in the middle, more solid at the rim
    a=aa*np.clip(0.50+0.40*edge+0.45*win+0.25*cres+0.3*pt,0,1)
    glow=gaussian_filter(aa,4*S)*0.28*(1-aa)
    al=np.clip(a+glow,0,1)
    rgb=(col*a[...,None]+c*glow[...,None])/np.maximum(al,1e-6)[...,None]
    save(rgb,al,name)
for nm,colour in [('violet','#A23CFF'),('cyan','#2FD8FF'),('amber','#FFB000'),('rose','#FF5FA8'),('lime','#B6F24A'),('ice','#DCE6FF')]:
    bead(colour,f'node3-{nm}.png')
print('ok')
