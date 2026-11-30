exec(open('gen10.py').read().split('# ================= Board 1')[0])
ON_B,ON_O='/_blob/51a2fde3ca50155a34461a664b17d841','/_blob/5a82c0018609abc4e24f55616ce3a7cb'
OFF_B,OFF_O='/_blob/0c7c26492702e0c9157110f8995afc13','/_blob/95b1f9ea712ece4f7e3a170d3f73bb26'
OY=60; SX,SY,SW,SH=143,129+OY,914,374; PLOT=SH-38
CY='#2FD8FF'
DW,DH=790,90; DX=(SW-DW)/2; DY=PLOT-DH-10

def dknob(x,y,v,col,lit,label,value,centre=False,s=0.6):
    D=104*s; cx=cy=D/2; R=40*s; ar=R+5
    a=-135+270*v; pa=math.radians(a)
    p0=(cx+R*0.40*math.sin(pa),cy-R*0.40*math.cos(pa)); p1=(cx+R*0.86*math.sin(pa),cy-R*0.86*math.cos(pa))
    a0=0 if centre else -135; lo,hi=min(a0,a),max(a0,a)
    arc=(f'<path d="{arcpath(cx,cy,ar,lo,hi)}" fill="none" stroke="{col}" stroke-width="6" stroke-opacity="0.22" stroke-linecap="round" class="lit"/>'
         f'<path d="{arcpath(cx,cy,ar,lo,hi)}" fill="none" stroke="{col}" stroke-width="2.2" stroke-linecap="round" class="lit"/>') if lit is not None else ''
    pc=col if lit else 'rgba(150,140,180,0.55)'
    svg=f'''<svg aria-hidden="true" width="{D:.1f}" height="{D:.1f}" viewBox="0 0 {D:.1f} {D:.1f}" style="position:absolute;left:0;top:0;overflow:visible">
<path d="{arcpath(cx,cy,ar,-135,135)}" fill="none" stroke="rgba(220,205,255,0.09)" stroke-width="2.2" stroke-linecap="round"/>{arc if lit else ''}
<line x1="{p0[0]:.2f}" y1="{p0[1]:.2f}" x2="{p1[0]:.2f}" y2="{p1[1]:.2f}" stroke="rgba(0,0,0,0.6)" stroke-width="3.2" stroke-linecap="round"/>
<line x1="{p0[0]:.2f}" y1="{p0[1]:.2f}" x2="{p1[0]:.2f}" y2="{p1[1]:.2f}" stroke="{pc}" stroke-width="1.8" stroke-linecap="round"/></svg>'''
    vc='#F3EEFF' if lit else '#6E6590'
    lc='#B9AEDB' if lit else '#6E6590'
    return (f'<div style="position:absolute;left:{x:.1f}px;top:{y:.1f}px;width:{D:.1f}px;height:{D:.1f}px;opacity:{1 if lit else 0.72}"><img src="{KB}" alt="" style="position:absolute;left:0;top:0;width:{D:.1f}px;height:{D:.1f}px">{svg}</div>'
            f'<div style="position:absolute;left:{x+D+4:.1f}px;top:{y+D/2-17:.1f}px;width:80px"><div style="font-size:14px;font-weight:600;color:{vc};font-variant-numeric:tabular-nums;line-height:18px">{value}</div><div style="font-size:11px;color:{lc};line-height:15px">{label}</div></div>')

chev=lambda c='#CBBEF2': f'<svg aria-hidden="true" width="9" height="6" viewBox="0 0 9 6"><path d="M1 1l3.5 3.5L8 1" fill="none" stroke="{c}" stroke-width="1.4" stroke-linecap="round"/></svg>'
def pill2(t,on=False,dim=False,col=CY,w=None):
    c='#F3EEFF' if on else ('#6E6590' if dim else '#CBBEF2')
    bg=f'linear-gradient(180deg,{col}33,{col}14)' if on else 'linear-gradient(180deg,rgba(255,255,255,0.07),rgba(255,255,255,0.02))'
    ring=f'0 0 0 1px {col}88,0 0 10px {col}40' if on else f'0 0 0 1px rgba(220,205,255,{0.08 if dim else 0.15})'
    ww=f'width:{w}px;box-sizing:border-box;' if w else ''
    return f'<div style="{ww}display:flex;align-items:center;gap:6px;height:22px;padding:0 10px;border-radius:11px;font-size:11.5px;font-weight:600;color:{c};background:{bg};box-shadow:inset 0 1px 0 rgba(255,255,255,0.12),{ring};white-space:nowrap">{t}</div>'
led=lambda on,dim=False: f'<span style="width:6px;height:6px;border-radius:50%;background:{CY if on else ("rgba(220,205,255,0.12)" if dim else "rgba(220,205,255,0.25)")};box-shadow:{f"0 0 6px {CY}" if on else "none"}"></span>'
def icon_btn(svg,dim=False):
    return f'<div style="width:24px;height:24px;border-radius:8px;display:flex;align-items:center;justify-content:center;opacity:{0.45 if dim else 1};background:linear-gradient(180deg,rgba(255,255,255,0.08),rgba(255,255,255,0.02));box-shadow:inset 0 1px 0 rgba(255,255,255,0.12),0 0 0 1px rgba(220,205,255,0.14)">{svg}</div>'
power=lambda c: f'<svg aria-hidden="true" width="12" height="12" viewBox="0 0 14 14"><path d="M4.2 3.6a5 5 0 1 0 5.6 0" fill="none" stroke="{c}" stroke-width="1.7" stroke-linecap="round"/><path d="M7 1.5v5" stroke="{c}" stroke-width="1.7" stroke-linecap="round"/></svg>'
trash='<svg aria-hidden="true" width="11" height="12" viewBox="0 0 13 14"><path d="M1.5 3.5h10M5 3.5V2h3v1.5M3 3.5l.7 9h5.6l.7-9" fill="none" stroke="#CBBEF2" stroke-width="1.5" stroke-linecap="round" stroke-linejoin="round"/></svg>'

def dock_frame(lit):
    # the dock's light: border + glow in the band colour. Lit layer is separate so it can fade.
    base=(f'<div style="position:absolute;left:0;top:0;width:{DW}px;height:{DH}px;border-radius:16px;'
          f'background:linear-gradient(180deg,rgba(30,25,44,0.74) 0%,rgba(12,10,19,0.86) 100%);backdrop-filter:blur(14px) saturate(140%);-webkit-backdrop-filter:blur(14px) saturate(140%);'
          f'box-shadow:inset 0 1px 0 rgba(255,255,255,0.10),inset 0 0 0 1px rgba(220,205,255,0.09),0 0 0 1px rgba(0,0,0,0.55),0 14px 30px rgba(0,0,0,0.55)"></div>')
    light=(f'<div class="glow" style="position:absolute;left:0;top:0;width:{DW}px;height:{DH}px;border-radius:16px;pointer-events:none;'
           f'box-shadow:inset 0 0 0 1px {CY}80,0 0 0 0.5px {CY}55,0 0 18px {CY}38,inset 0 0 14px {CY}14"></div>'
           f'<div class="glow" style="position:absolute;left:18px;right:18px;top:0;height:1px;background:linear-gradient(90deg,transparent,{CY}CC,transparent)"></div>')
    return base+(light if lit else '')

def dock(lit):
    h=dock_frame(lit)
    if lit:
        head=(f'<div style="position:absolute;left:14px;top:12px;display:flex;align-items:center;gap:8px">'
              f'<div style="position:relative;width:24px;height:24px"><img src="{B["cyan"]}" alt="" style="position:absolute;left:-13px;top:-13px;width:50px;height:50px"><span style="position:absolute;left:0;top:4px;width:24px;text-align:center;font-size:11px;font-weight:700;color:#fff;text-shadow:0 1px 2px rgba(0,0,0,0.85)">3</span></div>'
              f'<span style="font-size:14px;font-weight:600;color:#F3EEFF;width:62px">Band 3</span>{icon_btn(power(CY))}{icon_btn(trash)}</div>'
              f'<div style="position:absolute;left:14px;top:52px;display:flex;gap:6px">{pill2("Bell "+chev())}{pill2("Stereo "+chev())}</div>')
        ks=[(0.62,'Frequency','1.20 kHz',False),(0.38,'Gain','−3.5 dB',True),(0.42,'Q','0.71',False)]
        tg=[pill2(led(True)+'Dynamic',True,w=104),pill2(led(False)+'Sidechain',w=104),pill2(led(False)+'Solo',w=104)]
    else:
        head=(f'<div style="position:absolute;left:14px;top:12px;display:flex;align-items:center;gap:8px">'
              f'<div style="width:22px;height:22px;border-radius:50%;box-sizing:border-box;border:1.2px dashed rgba(220,205,255,0.28)"></div>'
              f'<span style="font-size:14px;font-weight:600;color:#6E6590">No band</span></div>'
              f'<div style="position:absolute;left:14px;top:44px;width:170px;font-size:11.5px;line-height:15px;color:#8E84B0">Double-click the curve to add a band</div>')
        ks=[(0.5,'Frequency','–',False),(0.5,'Gain','–',True),(0.5,'Q','–',False)]
        tg=[pill2(led(False,True)+'Dynamic',dim=True,w=104),pill2(led(False,True)+'Sidechain',dim=True,w=104),pill2(led(False,True)+'Solo',dim=True,w=104)]
    h+=head
    h+=f'<div style="position:absolute;left:198px;top:14px;width:1px;height:{DH-28}px;background:rgba(220,205,255,0.10)"></div>'
    for i,(v,lab,val,c) in enumerate(ks):
        h+=dknob(214+i*152,(DH-62.4)/2,v,CY,lit if lit else None,lab,val,centre=c)
    h+=f'<div style="position:absolute;left:{DW-136}px;top:14px;width:1px;height:{DH-28}px;background:rgba(220,205,255,0.10)"></div>'
    h+=f'<div style="position:absolute;left:{DW-118}px;top:{(DH-76)/2}px;display:flex;flex-direction:column;gap:5px">{"".join(tg)}</div>'
    return f'<div style="position:absolute;left:{DX:.0f}px;top:{DY:.0f}px;width:{DW}px;height:{DH}px">{h}</div>'

def screen(curve_pts, nodes_html, dock_html):
    svg=f'''<svg aria-hidden="true" width="{SW}" height="{PLOT}" viewBox="0 0 {SW} {PLOT}" style="position:absolute;left:0;top:0">
<defs><linearGradient id="gel" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="{NEON}" stop-opacity="0.78"/><stop offset="0.55" stop-color="{NEON}" stop-opacity="0.30"/><stop offset="1" stop-color="{NEON}" stop-opacity="0.05"/></linearGradient></defs>
{dbgrid(SW,PLOT,'rgba(190,160,255,0.16)','rgba(255,255,255,0.42)')}{fgrid(SW,PLOT,'rgba(190,160,255,0.13)','rgba(190,160,255,0.26)','rgba(210,185,255,0.48)')}
<polygon points="0,{PLOT} {spec_pts(SW,PLOT)} {SW},{PLOT}" fill="url(#gel)"/>
<polyline points="{spec_pts(SW,PLOT)}" fill="none" stroke="{NEON}" stroke-width="6" stroke-opacity="0.35"/>
<polyline points="{spec_pts(SW,PLOT)}" fill="none" stroke="#D7B5FF" stroke-width="1.4"/>
<polyline points="{curve_pts}" fill="none" stroke="#000000" stroke-opacity="0.55" stroke-width="7" stroke-linejoin="round"/>
<polyline points="{curve_pts}" fill="none" stroke="#FFFFFF" stroke-width="2.5" stroke-linejoin="round"/></svg>'''
    return f'''<div style="position:absolute;left:{SX-2}px;top:{SY-2}px;width:{SW+4}px;height:{SH+4}px;border-radius:16px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%)">
<div style="position:absolute;left:2px;top:2px;width:{SW}px;height:{PLOT}px">{svg}{dblabels(PLOT,"#CBBEF2")}{dock_html}{nodes_html}</div>
<div style="position:absolute;left:2px;top:{PLOT+2}px;width:{SW}px;height:38px;background:rgba(162,60,255,0.10);box-shadow:inset 0 1px 0 rgba(190,160,255,0.22)">
<div style="position:absolute;left:0;top:3px;width:{SW}px;height:30px">{flabels(SW,'#E4DCFF')}</div></div></div>'''

img=lambda src,cls='': f'<img src="{src}" alt="" class="{cls}" style="position:absolute;left:0;top:{OY}px;width:1200px;height:640px;display:block">'
hdr=lambda t,sub: f'''<div style="position:absolute;left:40px;top:24px;display:flex;align-items:baseline;gap:14px">
<span style="font-size:22px;font-weight:700;letter-spacing:-0.01em;color:#F3EEFF">{t}</span><span style="font-size:14px;color:#B9AEDB">{sub}</span></div>'''

flat=f'0,{PLOT/2} {SW},{PLOT/2}'
def nodexy(t): return SW*t, PLOT*(1-eq(t*100))
bands=[(0.07,'amber',1,'normal'),(0.25,'lime',2,'normal'),(0.62,'cyan',3,'selected'),(0.80,'rose',4,'normal')]
nodes_on=''.join(bead(*nodexy(t),c,n,s) for t,c,n,s in bands)

# Board A: empty, lights off
body=hdr('Empty: lights off','No bands yet, so the bezel tube and the dock border stay dark')+screen(flat,'',dock(False))+img(OFF_B)+img(OFF_O)
page('Empty lights off',body,'LightsOff.dc.html',1200,700); dark('project/LightsOff.dc.html')
# Board B: band added, lights on
body=hdr('Band added: lights on','The first node switches on the bezel and the dock border; the dock border takes the selected band colour')+screen(eq_pts(SW,PLOT),nodes_on,dock(True))+img(ON_B)+img(ON_O)
page('Band added lights on',body,'LightsOn.dc.html',1200,700); dark('project/LightsOn.dc.html')
# Board C: looping power-on preview
anim='''<style>
@keyframes pe-in{0%,28%{opacity:0}32%,92%{opacity:1}100%{opacity:0}}
@keyframes pe-out{0%,28%{opacity:1}32%,92%{opacity:0}100%{opacity:1}}
@keyframes pe-light{0%,36%{opacity:0}50%{opacity:0.55}54%{opacity:0.38}72%,92%{opacity:1}100%{opacity:0}}
@keyframes pe-node{0%,28%{transform:scale(0.5)}34%{transform:scale(1.12)}40%,100%{transform:scale(1)}}
.pe-in{animation:pe-in 5s linear infinite}.pe-out{animation:pe-out 5s linear infinite}
.pe-light,.pe-in .glow{animation:pe-light 5s ease-in-out infinite}
.pe-node{animation:pe-node 5s ease-out infinite;transform-origin:center}
@media (prefers-reduced-motion:reduce){.pe-in,.pe-light,.pe-in .glow,.pe-node{animation:none;opacity:1;transform:none}.pe-out{animation:none;opacity:0}}
</style>'''
x3,y3=nodexy(0.62)
one_node=f'<div class="pe-node" style="position:absolute;left:{x3-30:.1f}px;top:{y3-30:.1f}px;width:60px;height:60px"><div style="position:absolute;left:{30-x3:.1f}px;top:{30-y3:.1f}px">{bead(x3,y3,"cyan",3,"selected")}</div></div>'
one_curve=pts(lambda i: 0.5-0.16*math.exp(-((i/100-0.62)/0.07)**2),SW,PLOT)
# off screen with a flat curve underneath; on screen fades in on top
scr_off=screen(flat,'',dock(False)); scr_on=screen(one_curve,one_node,dock(True))
body=anim+hdr('Power-on, looping','A node appears, then the bezel tube and the dock border warm up with a soft flicker (slowed down here; about 400 ms in the plugin)')+f'<div class="pe-out">{scr_off}</div><div class="pe-in">{scr_on}</div>'+img(OFF_B)+img(OFF_O)+f'<div class="pe-light">{img(ON_B)}{img(ON_O)}</div>'
page('Power-on loop',body,'LightsPowerOn.dc.html',1200,700); dark('project/LightsPowerOn.dc.html')
print('ok')
