import numpy as np
from scipy.ndimage import gaussian_filter
from PIL import Image
hexc=lambda s:np.array([int(s[i:i+2],16)/255 for i in (1,3,5)])
def save(rgb,alpha,name):
    Image.fromarray((np.dstack([np.clip(rgb,0,1),np.clip(alpha,0,1)])*255+0.5).astype(np.uint8),'RGBA').save(name,optimize=True)
def bead(colour,name,R=13,pad=12,S=4,ring=False):
    N=(2*(R+pad))*S
    yy,xx=(np.mgrid[0:N,0:N]+0.5)/S-(R+pad)
    x,y=xx/R,yy/R; r=np.hypot(x,y); inside=r<1
    z=np.sqrt(np.clip(1-r*r,0,1)); nz=z
    c=hexc(colour)
    # transmission: centre clear-tinted, darker toward the rim (fresnel reflects the dark room)
    F=0.04+0.96*(1-nz)**5
    trans=c*(0.55+0.45*nz**0.6)[...,None]
    # refracted light pooled inside the lower rim (crescent caustic)
    cres=np.exp(-((r-0.80)/0.13)**2)*np.clip(y+0.15,0,1)**1.5
    trans=trans+(0.55*c+0.45)*(0.95*cres)[...,None]
    # soft inner glow from below-right
    trans+= c*(0.35*np.exp(-((x-0.15)**2+(y-0.35)**2)/0.25))[...,None]
    col=trans*(1-F)[...,None]
    # dark refractive edge then thin bright rim
    col*= (1-0.55*np.exp(-((r-0.93)/0.06)**2))[...,None]
    col+= (0.55*np.exp(-((r-0.985)/0.02)**2)*(0.35+0.65*np.clip(-y+0.3,0,1)))[...,None]
    # window reflection: rounded rectangle top-left, warped onto the sphere
    wx,wy=(x+0.30)/0.30,(y+0.50)/0.17
    win=gaussian_filter(np.clip(1-(np.abs(wx)**2.6+np.abs(wy)**2.6),0,1),0.9*S)**0.8
    win*=np.clip(1-r*1.05,0,1)**0.2
    col+= (0.75*win)[...,None]
    pt=np.exp(-(((x+0.12)**2+(y+0.56)**2)/0.003))
    col+= (1.0*pt)[...,None]
    col=np.clip(col,0,1)
    # alpha: glass lets the background through in the middle, opaque at the rim
    aa=np.clip((1-r)*R*S,0,1)
    a=aa*np.clip(0.78+0.22*(1-nz)+0.6*win+cres*0.4,0,1)
    sh=gaussian_filter(np.roll(aa,int(2.5*S),axis=0),2.0*S)*0.5*(1-aa)
    glow=gaussian_filter(aa,6*S)*0.6*(1-aa)
    al=np.clip(a+sh+glow,0,1)
    rgb=(col*a[...,None]+c*glow[...,None])/np.maximum(al,1e-6)[...,None]
    save(rgb,al,name)
for nm,colour in [('violet','#A23CFF'),('cyan','#2FD8FF'),('amber','#FFB000'),('rose','#FF5FA8'),('lime','#B6F24A'),('ice','#DCE6FF')]:
    bead(colour,f'node-{nm}.png')
