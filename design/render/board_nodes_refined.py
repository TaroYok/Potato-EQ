_g=open('gen18.py').read(); exec(_g[:_g.index("themed('ThemeTopo.dc.html'")])
B={'violet':'/_blob/38ce55937a2ceba213a304447f32a08d','cyan':'/_blob/39aa3fe2cab7f59dba4ab3b9d0a77611','amber':'/_blob/ce44c202d29eda841faea227b9462581',
   'rose':'/_blob/fb200ec8c32f147bd59b7856f77dbc3d','lime':'/_blob/d87f1050ce84f80777c540d8e9ab27e9','ice':'/_blob/e42b589d7305a30be1900b235cda6203'}
# number pressed into the glass: no drop shadow, just a hairline light edge above and dark edge below
def light(c,k=0.72):
    h=HEX[c] if c in HEX else c; r,g,b=[int(h[i:i+2],16) for i in (1,3,5)]
    return '#%02X%02X%02X'%tuple(int(v+(255-v)*k) for v in (r,g,b))
def EMB(z=1,c=None): return f'color:{light(c)+"E6" if c else "rgba(255,255,255,0.86)"};text-shadow:0 {-0.6*z:.2f}px 0 rgba(255,255,255,0.32),0 {0.7*z:.2f}px 0 rgba(20,10,40,0.30)'
def bead(cx,cy,c,num,state='normal',z=1.0):
    sc={'normal':1.0,'hover':1.12,'selected':1.12,'bypassed':1.0}[state]*z
    d=50*sc; x,y=cx-d/2,cy-d/2; out=''
    R=13*sc
    if state=='selected':
        out+=f'<div style="position:absolute;left:{cx-R-5*z:.1f}px;top:{cy-R-5*z:.1f}px;width:{2*R+10*z:.1f}px;height:{2*R+10*z:.1f}px;border-radius:50%;box-shadow:0 0 0 {1.3*z:.1f}px {HEX[c]}CC,0 0 {10*z:.0f}px {HEX[c]}55"></div>'
    if state=='hover':
        out+=f'<div style="position:absolute;left:{cx-R-4*z:.1f}px;top:{cy-R-4*z:.1f}px;width:{2*R+8*z:.1f}px;height:{2*R+8*z:.1f}px;border-radius:50%;box-shadow:0 0 0 {1*z:.1f}px rgba(255,255,255,0.30)"></div>'
    filt='filter:grayscale(1);opacity:0.45;' if state=='bypassed' else ''
    out+=f'<img src="{B[c]}" alt="" style="position:absolute;left:{x:.1f}px;top:{y:.1f}px;width:{d:.1f}px;height:{d:.1f}px;{filt}">'
    if state=='bypassed':
        out+=f'<div style="position:absolute;left:{cx-R-2*z:.1f}px;top:{cy-R-2*z:.1f}px;width:{2*R+4*z:.1f}px;height:{2*R+4*z:.1f}px;border-radius:50%;border:{1.1*z:.1f}px dashed rgba(230,220,255,0.45);box-sizing:border-box"></div>'
    fs=11.5*sc; style=EMB(z,c) if state!='bypassed' else 'color:rgba(255,255,255,0.5)'
    out+=f'<span style="position:absolute;left:{cx-20*z:.1f}px;top:{cy-fs*0.62:.1f}px;width:{40*z:.1f}px;text-align:center;font-size:{fs:.1f}px;line-height:{fs*1.2:.1f}px;font-weight:600;letter-spacing:-0.02em;font-variant-numeric:tabular-nums;{style}">{num}</span>'
    return out
_dc=dock_content
def dock_content(sel,lit,open_menu=None):
    return _dc(sel,lit,open_menu).replace('color:#fff;text-shadow:0 1px 2px rgba(0,0,0,0.85)',EMB(1,sel['c']) if sel else EMB(1))

# Board: refined nodes, zoomed and at real size
SWW,SHH=1120,560
g=f'<svg aria-hidden="true" width="{SWW}" height="{SHH}" viewBox="0 0 {SWW} {SHH}" style="position:absolute;left:0;top:0">'
for k in range(0,SWW,28): g+=f'<line x1="{k}" y1="0" x2="{k}" y2="{SHH}" stroke="rgba(190,160,255,0.12)"/>'
for k in range(0,SHH,28): g+=f'<line x1="0" y1="{k}" x2="{SWW}" y2="{k}" stroke="rgba(190,160,255,0.12)"/>'
for yy in (150,365,480):
    g+=f'<polyline points="0,{yy+16} {SWW},{yy-16}" fill="none" stroke="#000" stroke-opacity="0.5" stroke-width="7"/><polyline points="0,{yy+16} {SWW},{yy-16}" fill="none" stroke="#fff" stroke-width="2.5"/>'
g+='</svg>'
cols=['violet','cyan','amber','rose','lime','ice']
inner=g
lab=lambda cx,y,t: f'<span style="position:absolute;left:{cx-70}px;top:{y}px;width:140px;text-align:center;font-size:12px;color:#CBBEF2">{t}</span>'
for i,c in enumerate(cols):
    cx=95+i*186; cy=150+16-32*cx/SWW
    inner+=bead(cx,cy,c,i+1,'normal',z=3.0)+lab(cx,232,c.capitalize()+' · 3×')
for i,(st,t) in enumerate([('normal','Normal'),('hover','Hover'),('selected','Selected'),('bypassed','Bypassed')]):
    cx=160+i*270; cy=365+16-32*cx/SWW
    inner+=bead(cx,cy,'cyan',3,st,z=2.0)+lab(cx,412,t+' · 2×')
for i,c in enumerate(cols):
    cx=95+i*186; cy=480+16-32*cx/SWW
    inner+=bead(cx,cy,c,i+1,'selected' if i==1 else 'normal',z=1.0)+lab(cx,508,'Actual size')
body=hdr('Glass nodes, refined','More translucent, colour held in the rim, small soft highlights, numbers pressed into the glass')+\
     f'<div style="position:absolute;left:40px;top:90px;width:{SWW}px;height:{SHH}px;border-radius:16px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%);box-shadow:0 0 0 1px rgba(190,160,255,0.14)">{inner}</div>'
page('Glass nodes refined',body,'NodesRefined.dc.html',1200,680); dark('project/NodesRefined.dc.html')
themed('ThemeTopoNodes.dc.html','Topo','Theme: Topography, refined nodes','Same theme with the clearer glass nodes',True)
themed('ThemeSoftPearlNodes.dc.html','SoftPearl','Theme: Soft black pearl, refined nodes','Same theme with the clearer glass nodes',True)
print('ok')
