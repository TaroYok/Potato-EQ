_g=open('gen13.py').read(); exec(_g[:_g.index("body=hdr(")])
ON_B,ON_O='/_blob/8a0c5f1217ee64e2af1ea68bf0464945','/_blob/3947ad2cf6a85fb93b96c06029db7b8a'
OFF_B,OFF_O='/_blob/3c16ec24ca4d367e10a765c1d3727c28','/_blob/ca59e5ed649bd78ef454e93aa4bb2b25'
BX,BY=DXA,DYA   # dock window origin on the board

def fq(t): return 20*1000**t
def fmt_f(f): return f'{f:.0f} Hz' if f<1000 else f'{f/1000:.2f} kHz'
def db(t): return (eq(t*100)-0.5)*36
def fmt_db(d): return ('+' if d>=0.05 else ('−' if d<=-0.05 else ''))+f'{abs(d):.1f} dB'

# ---- curve glyphs (original line drawings), 28x16
GLYPH={'Bell':'M1 11 C8 11 10 3 14 3 C18 3 20 11 27 11','Low Shelf':'M1 4 C8 4 10 4 14 7.5 C18 11 20 11 27 11',
 'Low Cut':'M3 15 C5 8 8 6 12 6 L27 6','High Shelf':'M1 11 C8 11 10 11 14 7.5 C18 4 20 4 27 4','High Cut':'M1 6 L16 6 C20 6 23 8 25 15',
 'Notch':'M1 5 L11 5 C12.6 5 13 15 14 15 C15 15 15.4 5 17 5 L27 5','Band Pass':'M2 15 C8 15 10 4 14 4 C18 4 20 15 26 15',
 'Tilt Shelf':'M1 12 C9 12 11 11 14 8 C17 5 19 4 27 4','Flat Tilt':'M1 13 L27 3'}
def glyph(name,col,w=28,h=16,sw=1.8):
    return f'<svg aria-hidden="true" width="{w}" height="{h}" viewBox="0 0 28 16"><path d="M1 8 H27" stroke="rgba(220,205,255,0.14)" stroke-width="1"/><path d="{GLYPH[name]}" fill="none" stroke="{col}" stroke-width="{sw}" stroke-linecap="round" stroke-linejoin="round"/></svg>'
ICON={'Dynamic':'<path d="M1.5 12 Q8 1.5 14.5 12" fill="none" stroke="{c}" stroke-width="1.6" stroke-linecap="round"/><path d="M1.5 12 Q8 7 14.5 12" fill="none" stroke="{c}" stroke-width="1.2" stroke-dasharray="1.6 1.8" stroke-linecap="round"/>',
 'Sidechain':'<path d="M1.5 8h8M6.5 5l3 3-3 3" fill="none" stroke="{c}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/><path d="M13 3v10" stroke="{c}" stroke-width="1.6" stroke-linecap="round"/>',
 'Solo':'<path d="M3 11V8.5a5 5 0 0 1 10 0V11" fill="none" stroke="{c}" stroke-width="1.5"/><rect x="2" y="9.5" width="3" height="4.5" rx="1" fill="{c}"/><rect x="11" y="9.5" width="3" height="4.5" rx="1" fill="{c}"/>',
 'Band on':'<path d="M5 4.2a5.2 5.2 0 1 0 6 0" fill="none" stroke="{c}" stroke-width="1.6" stroke-linecap="round"/><path d="M8 2v5.5" stroke="{c}" stroke-width="1.6" stroke-linecap="round"/>',
 'Delete':'<path d="M2.5 4.5h11M6 4.5V3h4v1.5M4 4.5l.7 9h6.6l.7-9" fill="none" stroke="{c}" stroke-width="1.4" stroke-linecap="round" stroke-linejoin="round"/>',
 'Stereo':'<circle cx="6" cy="8" r="4.3" fill="none" stroke="{c}" stroke-width="1.4"/><circle cx="10" cy="8" r="4.3" fill="none" stroke="{c}" stroke-width="1.4"/>'}
def ico(name,c,s=16): return f'<svg aria-hidden="true" width="{s}" height="{s}" viewBox="0 0 16 16">'+ICON[name].replace('{c}',c)+'</svg>'
GLASSBTN='background:linear-gradient(180deg,rgba(255,255,255,0.08),rgba(255,255,255,0.02));box-shadow:inset 0 1px 0 rgba(255,255,255,0.13),0 0 0 1px rgba(220,205,255,0.15)'
def btn(x,y,w,h,inner,title,on=False,col=CY,dim=False,open_=False):
    st=GLASSBTN
    if on: st=f'background:linear-gradient(180deg,{col}38,{col}12);box-shadow:inset 0 1px 0 rgba(255,255,255,0.16),0 0 0 1px {col}99,0 0 10px {col}44'
    if open_: st=f'background:linear-gradient(180deg,rgba(255,255,255,0.14),rgba(255,255,255,0.05));box-shadow:inset 0 1px 0 rgba(255,255,255,0.18),0 0 0 1px {col}AA'
    return f'<div title="{title}" style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;border-radius:9px;display:flex;align-items:center;justify-content:center;gap:5px;opacity:{0.38 if dim else 1};{st}">{inner}</div>'

def dock_content(sel, lit, open_menu=None):
    """sel: dict with colour, num, type, slope, t (log position), q"""
    h=''
    y0=(DH-32)/2
    if lit:
        c=HEX[sel['c']]
        h+=f'<div style="position:absolute;left:14px;top:{DH/2-14}px;width:28px;height:28px"><img src="{B[sel["c"]]}" alt="" style="position:absolute;left:-11px;top:-11px;width:50px;height:50px"><span style="position:absolute;left:0;top:6px;width:28px;text-align:center;font-size:12px;font-weight:700;color:#fff;text-shadow:0 1px 2px rgba(0,0,0,0.85)">{sel["num"]}</span></div>'
        h+=btn(52,y0,50,32,glyph(sel['type'],c)+chev(),'Shape',open_=open_menu=='shape',col=c)
        cut=sel['type'] in ('Low Cut','High Cut','Low Shelf','High Shelf','Band Pass','Tilt Shelf')
        h+=btn(108,y0,98,32,f'<span style="font-size:12px;font-weight:600;color:{"#F3EEFF" if cut else "#6E6590"};font-variant-numeric:tabular-nums">{sel["slope"] if cut else "12 dB/oct"}</span>'+chev(),'Slope',dim=not cut,open_=open_menu=='slope',col=c)
        h+=btn(212,y0,42,32,ico('Stereo','#CBBEF2')+chev(),'Stereo placement',col=c)
        f=fq(sel['t']); d=db(sel['t'])
        gain_ok=sel['type'] not in ('Low Cut','High Cut','Notch','Band Pass')
        ks=[(sel['t'],'Frequency',fmt_f(f),False,True),((d+18)/36,'Gain',fmt_db(d) if gain_ok else '–',True,gain_ok),(sel['qv'],'Q',sel['q'],False,True)]
        for i,(v,lab,val,cen,ok) in enumerate(ks): h+=dknob(286+i*158,(DH-62.4)/2,v,c,ok,lab,val,centre=cen)
        bx=[784,822,860]
        h+=btn(bx[0],14,34,30,ico('Dynamic',c),'Dynamic EQ',on=True,col=c)+btn(bx[1],14,34,30,ico('Sidechain','#CBBEF2'),'Sidechain',col=c)+btn(bx[2],14,34,30,ico('Solo','#CBBEF2'),'Solo',col=c)
        h+=btn(bx[0],52,34,30,ico('Band on',c),'Band on',col=c)+btn(bx[1],52,34,30,ico('Delete','#CBBEF2'),'Delete band',col=c)
    else:
        g='rgba(200,190,230,0.45)'
        h+=btn(52,y0,50,32,glyph('Bell',g),'Shape',dim=True)+btn(108,y0,98,32,'','Slope',dim=True)+btn(212,y0,42,32,ico('Stereo',g),'Stereo placement',dim=True)
        for i,lab in enumerate(['Frequency','Gain','Q']): h+=dknob(286+i*158,(DH-62.4)/2,0.5,CY,False,lab,'&nbsp;',centre=(lab=='Gain'))
        for i,n in enumerate(['Dynamic','Sidechain','Solo']): h+=btn([784,822,860][i],14,34,30,ico(n,g),n,dim=True)
        for i,n in enumerate(['Band on','Delete']): h+=btn([784,822][i],52,34,30,ico(n,g),n,dim=True)
    h+=f'<div style="position:absolute;left:270px;top:14px;width:1px;height:{DH-28}px;background:rgba(220,205,255,0.10)"></div><div style="position:absolute;left:768px;top:14px;width:1px;height:{DH-28}px;background:rgba(220,205,255,0.10)"></div>'
    return (f'<div style="position:absolute;left:{BX-2}px;top:{BY-2}px;width:{DW+4}px;height:{DH+4}px;border-radius:16px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%)">'
            f'<div style="position:absolute;left:2px;top:2px;width:{DW}px;height:{DH}px">{h}</div></div>')

def readout(t,c,text2):
    x,y=nodexy(t); f=fq(t)
    return (f'<div style="position:absolute;left:{x-70:.1f}px;top:{y-58:.1f}px;width:140px;display:flex;justify-content:center">'
            f'<div style="display:flex;gap:8px;align-items:baseline;padding:5px 10px;border-radius:9px;white-space:nowrap;background:linear-gradient(180deg,rgba(34,28,50,0.86),rgba(14,12,22,0.92));'
            f'box-shadow:inset 0 1px 0 rgba(255,255,255,0.14),0 0 0 1px {HEX[c]}66,0 6px 14px rgba(0,0,0,0.5)">'
            f'<span style="font-size:12.5px;font-weight:700;color:#FFFFFF;font-variant-numeric:tabular-nums">{fmt_f(f)}</span>'
            f'<span style="font-size:12.5px;font-weight:600;color:{HEX[c]};font-variant-numeric:tabular-nums">{text2}</span></div></div>')

def menu(x,ybottom,w,items,selected,col,glyphs=True,title=''):
    rh=28; hgt=len(items)*rh+12
    rows=''
    for i,it in enumerate(items):
        sel=it==selected
        bg=f'background:linear-gradient(90deg,{col}30,{col}10);box-shadow:inset 0 0 0 1px {col}55;' if sel else ''
        g=glyph(it,col if sel else '#CBBEF2',24,14,1.6) if glyphs else ''
        tick=f'<svg aria-hidden="true" width="12" height="10" viewBox="0 0 12 10" style="margin-left:auto"><path d="M1.5 5.2l3 3L10.5 1.8" fill="none" stroke="{col}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/></svg>' if sel else ''
        rows+=(f'<div style="display:flex;align-items:center;gap:10px;height:{rh-2}px;margin:1px 0;padding:0 10px;border-radius:8px;{bg}font-size:12.5px;font-weight:{600 if sel else 500};'
               f'color:{"#FFFFFF" if sel else "#E4DCFF"};font-variant-numeric:tabular-nums">{g}<span>{it}</span>{tick}</div>')
    return (f'<div style="position:absolute;left:{x}px;top:{ybottom-hgt}px;width:{w}px;height:{hgt}px;box-sizing:border-box;padding:6px;border-radius:14px;'
            f'background:linear-gradient(180deg,rgba(36,30,54,0.90),rgba(14,12,22,0.95));backdrop-filter:blur(16px);-webkit-backdrop-filter:blur(16px);'
            f'box-shadow:inset 0 1px 0 rgba(255,255,255,0.16),inset 0 0 0 1px rgba(220,205,255,0.14),0 18px 40px rgba(0,0,0,0.6),0 0 22px {col}22">{rows}</div>')

SHAPES=['Bell','Low Shelf','Low Cut','High Shelf','High Cut','Notch','Band Pass','Tilt Shelf','Flat Tilt']
SLOPES=['6 dB/oct','12 dB/oct','18 dB/oct','24 dB/oct','30 dB/oct','36 dB/oct','48 dB/oct','72 dB/oct','96 dB/oct','Brickwall']
B3={'c':'cyan','num':3,'type':'Bell','slope':'12 dB/oct','t':0.62,'q':'0.71','qv':0.42}
B1={'c':'amber','num':1,'type':'Low Cut','slope':'24 dB/oct','t':0.07,'q':'0.71','qv':0.42}
def nodes_for(selnum):
    bl=[(0.07,'amber',1),(0.25,'lime',2),(0.62,'cyan',3),(0.80,'rose',4)]
    return ''.join(bead(*nodexy(t),c,n,'selected' if n==selnum else 'normal') for t,c,n in bl)
IMG=lambda src: f'<img src="{src}" alt="" style="position:absolute;left:0;top:{OY}px;width:1200px;height:820px;display:block">'
def board(fname,title,sub,lit,sel=None,open_menu=None):
    if lit:
        ro=readout(sel['t'],sel['c'],sel['slope'] if sel['type'] in ('Low Cut','High Cut') else fmt_db(db(sel['t'])))
        scr=screen(eq_pts(SW,PLOT),nodes_for(sel['num'])+ro,'')
    else: scr=screen(flat,'','')
    body=hdr(title,sub)+scr+dock_content(sel,lit,open_menu)+IMG(ON_B if lit else OFF_B)+IMG(ON_O if lit else OFF_O)
    if open_menu=='shape': body+=menu(BX+48,BY-10,178,SHAPES,sel['type'],HEX[sel['c']])
    if open_menu=='slope': body+=menu(BX+104,BY-10,150,SLOPES,sel['slope'],HEX[sel['c']],glyphs=False)
    page(title,body,fname,1200,890); dark('project/'+fname)

board('SoftPearlOff.dc.html','Soft black pearl: lights off','Lower contrast, softer colour and a gentler sheen',False)
board('SoftPearlOn.dc.html','Soft black pearl: band 3 selected','Exact frequency and gain on the selected node; compact controls in the dock',True,B3)
board('SoftPearlShapeMenu.dc.html','Soft black pearl: shape menu','The curve icon is the dropdown: every filter shape drawn as a line',True,B3,'shape')
board('SoftPearlSlopeMenu.dc.html','Soft black pearl: slope menu','On a cut, the slope menu runs from 6 to 96 dB/oct, plus Brickwall',True,B1,'slope')
