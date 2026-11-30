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
    fs=11.5*sc*(1.1 if z<1 else 1); style=EMB(z,c) if state!='bypassed' else 'color:rgba(255,255,255,0.5)'
    out+=f'<span style="position:absolute;left:{cx-20*z:.1f}px;top:{cy-fs*0.62:.1f}px;width:{40*z:.1f}px;text-align:center;font-size:{fs:.1f}px;line-height:{fs*1.2:.1f}px;font-weight:600;letter-spacing:-0.02em;font-variant-numeric:tabular-nums;{style}">{num}</span>'
    return out
_dc=dock_content
def dock_content(sel,lit,open_menu=None):
    return _dc(sel,lit,open_menu).replace('color:#fff;text-shadow:0 1px 2px rgba(0,0,0,0.85)',EMB(1,sel['c']) if sel else EMB(1))


THEMES['Topo']=dict(name='Topography',rest=('/_blob/18d4504de7f3ec4ca7e684ff239c66d6','/_blob/e1809e8666ef27747c6669f825c16a7d'),peak=('/_blob/f12c8eedbea2c08cf8ed5eb08f0da255','/_blob/3947ad2cf6a85fb93b96c06029db7b8a'))
THEMES['SoftPearl']=dict(name='Soft black pearl',rest=('/_blob/7f7eb7a63129058864046a9a8fbb60bd','/_blob/e1809e8666ef27747c6669f825c16a7d'),peak=('/_blob/22060f30cebd2d498f62cd5365aace3a','/_blob/3947ad2cf6a85fb93b96c06029db7b8a'))
NODE_Z=0.8
_bead=bead
def bead(cx,cy,c,num,state='normal',z=None):
    return _bead(cx,cy,c,num,state,NODE_Z if z is None else z)
themed('ThemeTopoMetal.dc.html','Topo','Theme: Topography, metal lines','Metal contour lines; on peaks the metal near the tube catches the neon and the glass refracts it. Smaller nodes',True)
themed('ThemeSoftPearlMetal.dc.html','SoftPearl','Theme: Soft black pearl, reflective','Softer colour; on peaks the pearl metal near the tube catches the neon and the glass refracts it. Smaller nodes',True)
print('ok')
