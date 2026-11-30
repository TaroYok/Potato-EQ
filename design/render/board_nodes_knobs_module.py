import json, math
exec(open('gen3.py').read().split('# B2: silver chrome bezel')[0])
B={'violet':'/_blob/14d2ab7df36cb9d3be8bffa32d6b29d6','cyan':'/_blob/92c517b4b8f1b9a24b2d2b24090358ec','amber':'/_blob/3ebde61c50606eb8f4da3f89cd2077f7',
   'rose':'/_blob/d9d89d93f6ada48f5075ed66b3243e0d','lime':'/_blob/b61cb86c324acdb931b05310050ad94c','ice':'/_blob/049380842d47bd32bfaa888701005e2e'}
HEX={'violet':'#A23CFF','cyan':'#2FD8FF','amber':'#FFB000','rose':'#FF5FA8','lime':'#B6F24A','ice':'#DCE6FF'}
KS='/_blob/bfad443aa5608e74f264c0e35d4339c3'; KB='/_blob/1df4565ff3da3361d942b4cf178bc166'
NEON='#A23CFF'
def dark(p):
    s=open(p).read(); s=s.replace('color:#0F1A17;background:#FFFFFF','color:#F3EEFF;background:#07060B',1); open(p,'w').write(s)

def bead(cx,cy,c,num,state='normal'):
    sc={'normal':1.0,'hover':1.14,'selected':1.14,'bypassed':1.0}[state]
    d=50*sc; x,y=cx-d/2,cy-d/2
    out=''
    if state=='selected':
        out+=f'<div style="position:absolute;left:{cx-21}px;top:{cy-21}px;width:42px;height:42px;border-radius:50%;box-shadow:0 0 0 1.5px {HEX[c]},0 0 14px 2px {HEX[c]}88,inset 0 0 8px {HEX[c]}55"></div>'
    if state=='hover':
        out+=f'<div style="position:absolute;left:{cx-20}px;top:{cy-20}px;width:40px;height:40px;border-radius:50%;box-shadow:0 0 0 1px rgba(255,255,255,0.28)"></div>'
    op='0.42' if state=='bypassed' else '1'
    filt='filter:grayscale(1);' if state=='bypassed' else ''
    out+=f'<img src="{B[c]}" alt="" style="position:absolute;left:{x:.1f}px;top:{y:.1f}px;width:{d:.1f}px;height:{d:.1f}px;opacity:{op};{filt}">'
    if state=='bypassed':
        out+=f'<div style="position:absolute;left:{cx-15}px;top:{cy-15}px;width:30px;height:30px;border-radius:50%;border:1.2px dashed rgba(230,220,255,0.55);box-sizing:border-box"></div>'
    tc='rgba(255,255,255,0.6)' if state=='bypassed' else '#FFFFFF'
    out+=f'<span style="position:absolute;left:{cx-12}px;top:{cy-8}px;width:24px;text-align:center;font-size:{12*sc:.0f}px;line-height:16px;font-weight:700;color:{tc};text-shadow:0 1px 2px rgba(0,0,0,0.85),0 0 4px rgba(0,0,0,0.6);font-variant-numeric:tabular-nums">{num}</span>'
    return out

def arcpath(cx,cy,r,a0,a1):
    p=lambda a:(cx+r*math.sin(math.radians(a)),cy-r*math.cos(math.radians(a)))
    x0,y0=p(a0); x1,y1=p(a1); large=1 if a1-a0>180 else 0
    return f'M{x0:.2f},{y0:.2f} A{r},{r} 0 {large} 1 {x1:.2f},{y1:.2f}'

def knob(x,y,img,s,v,col,label=None,value=None,centre=False):
    D=104*s; cx=cy=D/2; R=40*s
    a=-135+270*v
    ar=R+6*s if s>0.8 else R+5
    sw=2.2 if s<0.8 else 2.6
    pa=math.radians(a); px0,py0=cx+R*0.40*math.sin(pa),cy-R*0.40*math.cos(pa); px1,py1=cx+R*0.86*math.sin(pa),cy-R*0.86*math.cos(pa)
    a0=0 if centre else -135
    lo,hi=(min(a0,a),max(a0,a))
    svg=f'''<svg aria-hidden="true" width="{D:.1f}" height="{D:.1f}" viewBox="0 0 {D:.1f} {D:.1f}" style="position:absolute;left:0;top:0;overflow:visible">
<path d="{arcpath(cx,cy,ar,-135,135)}" fill="none" stroke="rgba(220,205,255,0.10)" stroke-width="{sw}" stroke-linecap="round"/>
<path d="{arcpath(cx,cy,ar,lo,hi)}" fill="none" stroke="{col}" stroke-width="{sw*3}" stroke-opacity="0.22" stroke-linecap="round"/>
<path d="{arcpath(cx,cy,ar,lo,hi)}" fill="none" stroke="{col}" stroke-width="{sw}" stroke-linecap="round"/>
<line x1="{px0:.2f}" y1="{py0:.2f}" x2="{px1:.2f}" y2="{py1:.2f}" stroke="rgba(0,0,0,0.55)" stroke-width="{3.2*max(s,0.8):.2f}" stroke-linecap="round"/>
<line x1="{px0:.2f}" y1="{py0:.2f}" x2="{px1:.2f}" y2="{py1:.2f}" stroke="{col}" stroke-width="{1.8*max(s,0.8):.2f}" stroke-linecap="round"/>
</svg>'''
    out=f'<div style="position:absolute;left:{x:.1f}px;top:{y:.1f}px;width:{D:.1f}px;height:{D:.1f}px"><img src="{img}" alt="" style="position:absolute;left:0;top:0;width:{D:.1f}px;height:{D:.1f}px">{svg}</div>'
    if label:
        out+=f'<div style="position:absolute;left:{x+D/2-50:.1f}px;top:{y+D-6*s:.1f}px;width:100px;text-align:center"><div style="font-size:{15 if s>1 else 13}px;font-weight:600;color:#F3EEFF;font-variant-numeric:tabular-nums;line-height:17px">{value}</div><div style="font-size:{12 if s>1 else 11}px;color:#B9AEDB;line-height:15px">{label}</div></div>'
    return out

def screen_slice(x,y,w,h,curve=True,fn=None):
    g=f'''<svg aria-hidden="true" width="{w}" height="{h}" viewBox="0 0 {w} {h}" style="position:absolute;left:0;top:0">{dbgrid(w,h,'rgba(190,160,255,0.14)','rgba(255,255,255,0.30)')}{fgrid(w,h,'rgba(190,160,255,0.11)','rgba(190,160,255,0.22)','rgba(210,185,255,0.40)')}'''
    if curve:
        pts_=fn if fn else f'0,{h/2} {w},{h/2}'
        g+=f'<polyline points="{pts_}" fill="none" stroke="#000" stroke-opacity="0.55" stroke-width="7" stroke-linejoin="round"/><polyline points="{pts_}" fill="none" stroke="#FFFFFF" stroke-width="2.5" stroke-linejoin="round"/>'
    g+='</svg>'
    return f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;border-radius:14px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%);box-shadow:0 0 0 1px rgba(190,160,255,0.14),inset 0 1px 0 rgba(255,255,255,0.06)">{g}'

H2=lambda x,y,t,sub: f'<div style="position:absolute;left:{x}px;top:{y}px"><div style="font-size:15px;font-weight:600;color:#F3EEFF">{t}</div><div style="font-size:12px;color:#B9AEDB;margin-top:3px">{sub}</div></div>'
cap=lambda cx,y,t: f'<span style="position:absolute;left:{cx-60}px;top:{y}px;width:120px;text-align:center;font-size:12px;color:#B9AEDB">{t}</span>'

# ================= Board 1: nodes and knobs
body=f'''<div style="position:absolute;left:40px;top:24px;display:flex;align-items:baseline;gap:14px">
<span style="font-size:22px;font-weight:700;letter-spacing:-0.01em;color:#F3EEFF">Nodes and knobs</span>
<span style="font-size:14px;color:#B9AEDB">Glass bead nodes, ultra-thin CNC knobs. Pointer and value ring are drawn live, so the lighting never turns.</span></div>
{H2(40,80,'Node states','A tinted glass bead you can see the curve through')}'''
SWW,SHH=540,190
st=[('normal','Normal',1),('hover','Hover',2),('selected','Selected',3),('bypassed','Bypassed',4)]
s_=screen_slice(40,128,SWW,SHH)
for i,(k,t,n) in enumerate(st):
    cx=70+i*135; s_+=bead(cx,SHH/2,'violet',n,k)+f'<span style="position:absolute;left:{cx-60}px;top:{SHH-26}px;width:120px;text-align:center;font-size:12px;color:#CBBEF2">{t}</span>'
body+=s_+'</div>'
body+=H2(620,80,'Band colours','Each band keeps its colour on the node, its knob rings and its panel')
s_=screen_slice(620,128,540,SHH)
for i,c in enumerate(['violet','cyan','amber','rose','lime','ice']):
    cx=50+i*88; s_+=bead(cx,SHH/2,c,i+1)+f'<span style="position:absolute;left:{cx-40}px;top:{SHH-26}px;width:80px;text-align:center;font-size:12px;color:#CBBEF2">{c.capitalize()}</span>'
body+=s_+'</div>'
body+=H2(40,352,'Knobs','Each face is 0.8 mm thick, turned on a lathe: fine grooves, radial sheen and a diamond-cut edge')
# big knobs
body+=f'<div style="position:absolute;left:40px;top:400px;width:1120px;height:270px;border-radius:18px;background:linear-gradient(180deg,#100D18,#08070C);box-shadow:0 0 0 1px rgba(190,160,255,0.12),inset 0 1px 0 rgba(255,255,255,0.05)"></div>'
body+=knob(90,428,KS,1.45,0.62,NEON,'Gain','+4.5 dB',centre=True)
body+=knob(330,428,KB,1.45,0.48,NEON,'Frequency','1.20 kHz')
body+=cap(90+75,640,'Brushed aluminium')+cap(330+75,640,'Black anodised')
# small sizes
for i,(img,v,lab,val,col) in enumerate([(KS,0.30,'Q','0.71',NEON),(KB,0.75,'Ratio','3.0:1',NEON),(KS,0.55,'Freq','880 Hz','#2FD8FF'),(KB,0.40,'Q','1.40','#FFB000')]):
    body+=knob(610+i*130,440,img,0.75,v,col,lab,val)
body+=f'<span style="position:absolute;left:610px;top:620px;width:520px;font-size:12px;color:#B9AEDB">At panel size. The ring takes the band colour; gain fills out from the centre.</span>'
page('Nodes and knobs', body, 'NodesKnobs.dc.html', 1200, 700); dark('project/NodesKnobs.dc.html')

# ================= Board 2: band module over the analyzer
OY=60
SX,SY,SW,SH=143,129+OY,914,374
PLOT=SH-38
ep=eq_pts(SW,PLOT)
def nodexy(t): i=t*100; return SW*t, PLOT*(1-eq(i))
svg=f'''<svg aria-hidden="true" width="{SW}" height="{PLOT}" viewBox="0 0 {SW} {PLOT}" style="position:absolute;left:0;top:0">
<defs><linearGradient id="gel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{NEON}" stop-opacity="0.78"/><stop offset="0.55" stop-color="{NEON}" stop-opacity="0.30"/><stop offset="1" stop-color="{NEON}" stop-opacity="0.05"/></linearGradient></defs>
{dbgrid(SW,PLOT,'rgba(190,160,255,0.16)','rgba(255,255,255,0.42)')}{fgrid(SW,PLOT,'rgba(190,160,255,0.13)','rgba(190,160,255,0.26)','rgba(210,185,255,0.48)')}
<polygon points="0,{PLOT} {spec_pts(SW,PLOT)} {SW},{PLOT}" fill="url(#gel)"/>
<polyline points="{spec_pts(SW,PLOT)}" fill="none" stroke="{NEON}" stroke-width="6" stroke-opacity="0.35"/>
<polyline points="{spec_pts(SW,PLOT)}" fill="none" stroke="#D7B5FF" stroke-width="1.4"/>
<polyline points="{ep}" fill="none" stroke="#000000" stroke-opacity="0.55" stroke-width="7" stroke-linejoin="round"/>
<polyline points="{ep}" fill="none" stroke="#FFFFFF" stroke-width="2.5" stroke-linejoin="round"/></svg>'''
nd=''
bands=[(0.07,'amber',1,'normal'),(0.25,'lime',2,'normal'),(0.62,'cyan',3,'selected'),(0.80,'rose',4,'normal')]
for t,c,n,s in bands:
    x,y=nodexy(t); nd+=bead(x,y,c,n,s)
sel_x,sel_y=nodexy(0.62)
CY='#2FD8FF'
# module card, anchored under the selected node
CW,CH=372,166
cx0=SX+sel_x-CW/2-90; cy0=SY+sel_y-30-CH
pill=lambda t,w,on=False,col=CY: f'<div style="display:flex;align-items:center;gap:6px;height:26px;padding:0 11px;border-radius:13px;font-size:12px;font-weight:600;color:{"#F3EEFF" if on else "#CBBEF2"};background:{f"linear-gradient(180deg,{col}33,{col}14)" if on else "linear-gradient(180deg,rgba(255,255,255,0.08),rgba(255,255,255,0.02))"};box-shadow:inset 0 1px 0 rgba(255,255,255,0.14),0 0 0 1px {col+"88" if on else "rgba(220,205,255,0.16)"}{f",0 0 12px {col}44" if on else ""};white-space:nowrap">{t}</div>'
led=lambda on: f'<span style="width:6px;height:6px;border-radius:50%;background:{CY if on else "rgba(220,205,255,0.25)"};box-shadow:{f"0 0 6px {CY}" if on else "none"}"></span>'
chev='<svg aria-hidden="true" width="9" height="6" viewBox="0 0 9 6"><path d="M1 1l3.5 3.5L8 1" fill="none" stroke="#CBBEF2" stroke-width="1.4" stroke-linecap="round"/></svg>'
power=f'<svg aria-hidden="true" width="14" height="14" viewBox="0 0 14 14"><path d="M4.2 3.6a5 5 0 1 0 5.6 0" fill="none" stroke="{CY}" stroke-width="1.6" stroke-linecap="round"/><path d="M7 1.5v5" stroke="{CY}" stroke-width="1.6" stroke-linecap="round"/></svg>'
trash='<svg aria-hidden="true" width="13" height="14" viewBox="0 0 13 14"><path d="M1.5 3.5h10M5 3.5V2h3v1.5M3 3.5l.7 9h5.6l.7-9" fill="none" stroke="#CBBEF2" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/></svg>'
ib=lambda icon,lab: f'<div title="{lab}" style="width:28px;height:28px;border-radius:9px;display:flex;align-items:center;justify-content:center;background:linear-gradient(180deg,rgba(255,255,255,0.09),rgba(255,255,255,0.02));box-shadow:inset 0 1px 0 rgba(255,255,255,0.14),0 0 0 1px rgba(220,205,255,0.16)">{icon}</div>'
card=f'''<div style="position:absolute;left:{cx0:.0f}px;top:{cy0:.0f}px;width:{CW}px;height:{CH}px;border-radius:18px;
background:linear-gradient(180deg,rgba(34,28,50,0.80) 0%,rgba(14,12,22,0.90) 100%);backdrop-filter:blur(16px) saturate(140%);-webkit-backdrop-filter:blur(16px) saturate(140%);
box-shadow:inset 0 1px 0 rgba(255,255,255,0.20),inset 0 0 0 1px rgba(220,205,255,0.14),0 0 0 1px rgba(0,0,0,0.6),0 22px 48px rgba(0,0,0,0.65),0 0 30px {CY}22">
<div style="position:absolute;left:16px;right:16px;top:0;height:1px;background:linear-gradient(90deg,transparent,{CY}AA,transparent)"></div>
<div style="position:absolute;left:14px;top:12px;right:14px;display:flex;align-items:center;gap:8px">
<div style="position:relative;width:28px;height:28px"><img src="{B['cyan']}" alt="" style="position:absolute;left:-11px;top:-11px;width:50px;height:50px"><span style="position:absolute;left:0;top:6px;width:28px;text-align:center;font-size:12px;font-weight:700;color:#fff;text-shadow:0 1px 2px rgba(0,0,0,0.85)">3</span></div>
<span style="font-size:15px;font-weight:600;color:#F3EEFF;margin-right:4px">Band 3</span>
{pill('Bell '+chev,0)}{pill('Stereo '+chev,0)}
<div style="flex:1"></div>{ib(power,'Band on')}{ib(trash,'Delete band')}</div>
<div style="position:absolute;left:0;top:50px;width:{CW}px;height:1px;background:rgba(220,205,255,0.10)"></div><div style="position:absolute;left:{CW-128}px;top:62px;width:1px;height:90px;background:rgba(220,205,255,0.10)"></div>
{knob(10,54,KB,0.62,0.62,CY,'Frequency','1.20 kHz')}
{knob(92,54,KS,0.62,0.38,CY,'Gain','−3.5 dB',centre=True)}
{knob(174,54,KB,0.62,0.42,CY,'Q','0.71')}
<div style="position:absolute;left:{CW-14-100}px;top:62px;width:100px;display:flex;flex-direction:column;gap:7px">{pill(led(True)+'Dynamic',0,True)}{pill(led(False)+'Sidechain',0)}{pill(led(False)+'Solo',0)}</div>
</div>'''
# connector from node to card
conn=f'<div style="position:absolute;left:{SX+sel_x-0.5:.1f}px;top:{SY+sel_y-30:.1f}px;width:1px;height:12px;background:linear-gradient(0deg,{CY},{CY}00)"></div>'
body=f'''<div style="position:absolute;left:40px;top:24px;display:flex;align-items:baseline;gap:14px">
<span style="font-size:22px;font-weight:700;letter-spacing:-0.01em;color:#F3EEFF">Band module</span>
<span style="font-size:14px;color:#B9AEDB">Smoked glass panel under the selected node, tinted with that band's colour</span></div>
<div style="position:absolute;left:{SX-2}px;top:{SY-2}px;width:{SW+4}px;height:{SH+4}px;border-radius:16px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%)">
<div style="position:absolute;left:2px;top:2px;width:{SW}px;height:{PLOT}px">{svg}{dblabels(PLOT,'#CBBEF2')}</div>
<div style="position:absolute;left:2px;top:{PLOT+2}px;width:{SW}px;height:38px;background:rgba(162,60,255,0.10);box-shadow:inset 0 1px 0 rgba(190,160,255,0.22)">
<div style="position:absolute;left:0;top:3px;width:{SW}px;height:30px">{flabels(SW,'#E4DCFF')}</div></div>
</div>
<img src="/_blob/51a2fde3ca50155a34461a664b17d841" alt="" style="position:absolute;left:0;top:{OY}px;width:1200px;height:640px;display:block">
<img src="/_blob/5a82c0018609abc4e24f55616ce3a7cb" alt="" style="position:absolute;left:0;top:{OY}px;width:1200px;height:640px;display:block">
<div style="position:absolute;left:{SX}px;top:{SY}px;width:{SW}px;height:{PLOT}px">{nd}</div>{conn}{card}'''
page('Band module', body, 'BandModule.dc.html', 1200, 700); dark('project/BandModule.dc.html')
print('cards at',cx0,cy0)
