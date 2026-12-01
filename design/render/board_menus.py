_g=open('gen21.py').read(); exec(_g[:_g.index("mboard('MeterTopoLUFS.dc.html'")])
# taller glass: 50 px more at the top for the header. Image starts at 60; everything inside moves down 50.
IMGT=60; YS=50; OY=IMGT+YS
SY=129+OY; DYA=587+OY; BY=DYA; MY=129+OY
BH_=940
IMGH=lambda src: f'<img src="{src}" alt="" style="position:absolute;left:0;top:{IMGT}px;width:{PW_}px;height:{820+YS}px;display:block">'
HC=IMGT+16+44          # header centre line on the board
def svgi(inner,w=16,h=16,vb='0 0 16 16'): return f'<svg aria-hidden="true" width="{w}" height="{h}" viewBox="{vb}">{inner}</svg>'
C='#CBBEF2'
I_PREV=svgi(f'<path d="M10 3.5 5.5 8 10 12.5" fill="none" stroke="{C}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/>')
I_NEXT=svgi(f'<path d="M6 3.5 10.5 8 6 12.5" fill="none" stroke="{C}" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/>')
I_SAVE=svgi(f'<path d="M8 2.5v7M5 6.8 8 9.8l3-3" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/><path d="M2.5 10.5v2.2c0 .5.4.8.8.8h9.4c.4 0 .8-.3.8-.8v-2.2" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round"/>')
I_COPY=svgi(f'<rect x="2.5" y="4.5" width="7.5" height="9" rx="1.6" fill="none" stroke="{C}" stroke-width="1.5"/><path d="M6 2.5h5.9c.9 0 1.6.7 1.6 1.6V11" fill="none" stroke="{C}" stroke-width="1.5" stroke-linecap="round"/>')
I_UNDO=svgi(f'<path d="M5.5 4 2.5 7l3 3" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/><path d="M3 7h6.5a4 4 0 0 1 0 8H7" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round"/>')
I_REDO=svgi(f'<path d="M10.5 4l3 3-3 3" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round" stroke-linejoin="round"/><path d="M13 7H6.5a4 4 0 0 0 0 8H9" fill="none" stroke="{C}" stroke-width="1.6" stroke-linecap="round"/>')
I_COG=lambda c=C: svgi(f'<path d="M8 1.6l1.2 1.7 2-.5.5 2 1.8 1-.9 1.9.9 1.9-1.8 1-.5 2-2-.5L8 14.4l-1.2-1.7-2 .5-.5-2-1.8-1 .9-1.9-.9-1.9 1.8-1 .5-2 2 .5z" fill="none" stroke="{c}" stroke-width="1.4" stroke-linejoin="round"/><circle cx="8" cy="8" r="2.3" fill="none" stroke="{c}" stroke-width="1.4"/>',17,17)
I_SEARCH=svgi(f'<circle cx="7" cy="7" r="4.3" fill="none" stroke="#9E94C2" stroke-width="1.5"/><path d="M10.3 10.3 13.5 13.5" stroke="#9E94C2" stroke-width="1.6" stroke-linecap="round"/>',14,14)
def STAR(on): return svgi(f'<path d="M8 2.2l1.75 3.6 3.95.55-2.85 2.8.68 3.95L8 11.25 4.47 13.1l.68-3.95L2.3 6.35l3.95-.55z" fill="{"#E6C8FF" if on else "none"}" stroke="{"#E6C8FF" if on else "#6E6590"}" stroke-width="1.3" stroke-linejoin="round"/>',14,14)

def header(open_=None):
    y=HC-15; h=''
    h+=f'<div style="position:absolute;left:104px;top:{HC-12}px;font-size:18px;font-weight:700;letter-spacing:-0.01em;color:#F3EEFF">Potato EQ</div>'
    x0=426
    h+=btn(x0,y,30,30,I_PREV,'Previous preset')
    pill=(f'<div style="display:flex;align-items:baseline;gap:8px;margin-right:auto;padding-left:2px"><span style="font-size:13px;font-weight:600;color:#F3EEFF">Vocal Air</span>'
          f'<span style="font-size:11px;color:#9E94C2">Vocals</span></div>'+chev())
    h+=btn(x0+36,y,240,30,pill,'Presets',open_=open_=='presets',col=NEON).replace('justify-content:center','justify-content:space-between;padding:0 12px;box-sizing:border-box')
    h+=btn(x0+282,y,30,30,I_NEXT,'Next preset')+btn(x0+318,y,30,30,I_SAVE,'Save preset')
    # A/B
    ab=''.join(f'<div style="width:28px;height:22px;display:flex;align-items:center;justify-content:center;border-radius:8px;font-size:12px;font-weight:700;'
               +(f'color:#fff;background:linear-gradient(180deg,{NEON}55,{NEON}22);box-shadow:inset 0 1px 0 rgba(255,255,255,0.18),0 0 0 1px {NEON}99' if s=='A' else 'color:#9E94C2')+f'">{s}</div>' for s in 'AB')
    h+=f'<div title="A/B compare" style="position:absolute;left:810px;top:{y}px;height:30px;box-sizing:border-box;padding:4px;display:flex;gap:2px;border-radius:10px;{GLASSBTN}">{ab}</div>'
    h+=btn(878,y,30,30,I_COPY,'Copy A to B')+btn(930,y,30,30,I_UNDO,'Undo')+btn(966,y,30,30,I_REDO,'Redo')
    h+=btn(1277,y-1,34,32,I_COG(NEON if open_=='settings' else C),'Settings',open_=open_=='settings',col=NEON)
    return h

POP='background:linear-gradient(180deg,rgba(36,30,54,0.92),rgba(14,12,22,0.96));backdrop-filter:blur(18px);-webkit-backdrop-filter:blur(18px);box-shadow:inset 0 1px 0 rgba(255,255,255,0.16),inset 0 0 0 1px rgba(220,205,255,0.14),0 22px 48px rgba(0,0,0,0.65),0 0 26px rgba(162,60,255,0.16)'
def presets_menu():
    x,y,w,h=426,HC+22,470,458
    out=f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;border-radius:16px;{POP}">'
    out+=(f'<div style="position:absolute;left:12px;top:12px;right:12px;height:32px;border-radius:10px;display:flex;align-items:center;gap:8px;padding:0 10px;'
          f'background:rgba(0,0,0,0.25);box-shadow:inset 0 0 0 1px rgba(220,205,255,0.14)">{I_SEARCH}<span style="font-size:12.5px;color:#8E84B0">Search presets</span></div>')
    cats=[('All presets',None),('Favorites',None),('Factory',None),('User',None),('-',None),('Vocals',True),('Drums',None),('Bass',None),('Guitars',None),('Keys and synths',None),('Mix bus',None),('Mastering',None)]
    cy=56; cl=''
    for c,sel in cats:
        if c=='-': cl+=f'<div style="height:1px;margin:6px 8px;background:rgba(220,205,255,0.10)"></div>'; continue
        st=f'background:linear-gradient(90deg,{NEON}33,{NEON}10);box-shadow:inset 0 0 0 1px {NEON}55;color:#fff;font-weight:600' if sel else 'color:#CBBEF2'
        cl+=f'<div style="height:27px;display:flex;align-items:center;padding:0 10px;border-radius:8px;font-size:12.5px;{st}">{c}</div>'
    out+=f'<div style="position:absolute;left:10px;top:{cy}px;width:136px">{cl}</div>'
    out+=f'<div style="position:absolute;left:154px;top:{cy}px;width:1px;bottom:56px;background:rgba(220,205,255,0.10)"></div>'
    rows=[('Vocal Air','Factory',True,True),('Vocal Presence','Factory',False,True),('Vocal De-mud','Factory',False,False),('Vocal Warmth','Factory',False,False),
          ('Sibilance Tamer','Factory · Dynamic',False,False),('Breath Control','Factory · Dynamic',False,False),('Backing Vocal Tuck','Factory',False,False),('Podcast Clean','Factory',False,False),
          ('My Lead Vox','User',False,True),('Choir Glue','User',False,False)]
    rl=''
    for n,tag,sel,fav in rows:
        st=f'background:linear-gradient(90deg,{NEON}30,{NEON}0E);box-shadow:inset 0 0 0 1px {NEON}55;' if sel else ''
        tick=f'<svg aria-hidden="true" width="12" height="10" viewBox="0 0 12 10"><path d="M1.5 5.2l3 3L10.5 1.8" fill="none" stroke="#E6C8FF" stroke-width="1.7" stroke-linecap="round" stroke-linejoin="round"/></svg>' if sel else '<span style="width:12px"></span>'
        rl+=(f'<div style="height:30px;display:flex;align-items:center;gap:9px;padding:0 10px;border-radius:8px;{st}">{tick}'
             f'<span style="font-size:12.5px;font-weight:{600 if sel else 500};color:{"#fff" if sel else "#E4DCFF"}">{n}</span>'
             f'<span style="margin-left:auto;font-size:10.5px;color:#8E84B0">{tag}</span>{STAR(fav)}</div>')
    out+=f'<div style="position:absolute;left:162px;top:{cy}px;right:10px">{rl}</div>'
    out+=f'<div style="position:absolute;left:0;right:0;bottom:48px;height:1px;background:rgba(220,205,255,0.10)"></div>'
    fb=lambda t,x_,w_: btn(x_,h-40,w_,30,f'<span style="font-size:12px;font-weight:600;color:#E4DCFF">{t}</span>',t)
    out+=fb('Save as…',12,96)+fb('Import',114,80)+fb('Export',200,80)
    out+=f'<span style="position:absolute;right:14px;bottom:17px;font-size:11px;color:#8E84B0">10 presets</span>'
    return out+'</div>'

def toggle(on): 
    return (f'<div style="width:34px;height:20px;border-radius:10px;position:relative;flex:none;'
            +(f'background:linear-gradient(180deg,{NEON}AA,{NEON}66);box-shadow:inset 0 0 0 1px {NEON},0 0 10px {NEON}55' if on else 'background:rgba(255,255,255,0.08);box-shadow:inset 0 0 0 1px rgba(220,205,255,0.18)')
            +f'"><div style="position:absolute;top:2px;left:{16 if on else 2}px;width:16px;height:16px;border-radius:50%;background:linear-gradient(180deg,#FFFFFF,#D9D2EE);box-shadow:0 1px 2px rgba(0,0,0,0.5)"></div></div>')
def segs(opts,act,w=None):
    cells=''.join(f'<div style="padding:0 9px;height:22px;display:flex;align-items:center;justify-content:center;flex:1;border-radius:7px;font-size:11.5px;font-weight:600;white-space:nowrap;'
                  +(f'color:#fff;background:linear-gradient(180deg,{NEON}55,{NEON}22);box-shadow:inset 0 1px 0 rgba(255,255,255,0.18),0 0 0 1px {NEON}99' if o==act else 'color:#9E94C2')
                  +f'">{o}</div>' for o in opts)
    ww=f'width:{w}px;' if w else ''
    return f'<div style="{ww}display:flex;gap:2px;padding:3px;border-radius:10px;box-sizing:border-box;{GLASSBTN}">{cells}</div>'
def slider(v,w=150):
    return (f'<div style="width:{w}px;height:20px;position:relative;flex:none"><div style="position:absolute;left:0;right:0;top:8px;height:4px;border-radius:2px;background:rgba(255,255,255,0.10)"></div>'
            f'<div style="position:absolute;left:0;width:{v*w:.0f}px;top:8px;height:4px;border-radius:2px;background:{NEON};box-shadow:0 0 8px {NEON}"></div>'
            f'<div style="position:absolute;left:{v*w-8:.0f}px;top:2px;width:16px;height:16px;border-radius:50%;background:linear-gradient(180deg,#FFFFFF,#D9D2EE);box-shadow:0 1px 3px rgba(0,0,0,0.5)"></div></div>')
def row(label,ctrl,hint=None):
    hh=f'<div style="font-size:10.5px;color:#8E84B0;line-height:13px">{hint}</div>' if hint else ''
    return f'<div style="display:flex;align-items:center;gap:10px;min-height:34px"><div style="flex:1"><div style="font-size:12.5px;color:#E4DCFF;line-height:16px">{label}</div>{hh}</div>{ctrl}</div>'
def section(t): return f'<div style="font-size:11.5px;font-weight:600;color:#B9AEDB;margin:14px 0 4px">{t}</div>'
THUMB={'Topo':'/_blob/TH_TOPO','SoftPearl':'/_blob/TH_SP'}
def theme_card(key,name,sel):
    ring=f'box-shadow:0 0 0 1.5px {NEON},0 0 14px {NEON}55' if sel else 'box-shadow:0 0 0 1px rgba(220,205,255,0.16)'
    tick=(f'<div style="position:absolute;right:6px;top:6px;width:18px;height:18px;border-radius:50%;background:{NEON};display:flex;align-items:center;justify-content:center;box-shadow:0 0 8px {NEON}">'
          f'<svg aria-hidden="true" width="10" height="8" viewBox="0 0 12 10"><path d="M1.5 5.2l3 3L10.5 1.8" fill="none" stroke="#fff" stroke-width="2" stroke-linecap="round" stroke-linejoin="round"/></svg></div>') if sel else ''
    return (f'<div style="flex:1"><div style="position:relative;height:92px;border-radius:12px;overflow:hidden;{ring};background:#07060B url({THUMB[key]}) no-repeat;background-size:cover;background-position:left top">{tick}</div>'
            f'<div style="margin-top:7px;font-size:12.5px;font-weight:{600 if sel else 500};color:{"#fff" if sel else "#CBBEF2"}">{name}</div></div>')
def settings_menu(theme):
    x,y,w=931,HC+22,380
    b='<div style="padding:4px 16px 16px">'
    b+=section('Theme')+f'<div style="display:flex;gap:12px">{theme_card("Topo","Topography",theme=="Topo")}{theme_card("SoftPearl","Soft black pearl",theme=="SoftPearl")}</div>'
    b+=section('Neon')+row('Light pump',toggle(True),'Glow follows loud peaks')+row('Pump amount',slider(0.3,120))+row('Follow reduced motion',toggle(True),'Holds the glow still when the system asks')
    b+=section('Analyzer')+row('Range',segs(['±6','±12','±18','±30'],'±18',188))+row('Speed',segs(['Slow','Medium','Fast'],'Medium',188))+row('Tilt',segs(['0','3','4.5 dB/oct'],'4.5 dB/oct',188))+row('Note names',toggle(False))
    b+=section('Processing')+row('Phase',segs(['Zero latency','Linear'],'Zero latency',188))+row('Oversampling',segs(['Off','2×','4×'],'Off',188))
    b+=section('Interface')+row('Size',segs(['100%','125%','150%'],'100%',188))
    b+='</div>'
    return f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;border-radius:16px;{POP}">{b}</div>'

def hboard(fname,theme,title,sub,open_=None):
    th=MTH[theme]; sel=B3
    ro=readout(sel['t'],sel['c'],fmt_db(db(sel['t'])))
    scr=screen(eq_pts(SW,PLOT),nodes_for(3)+ro,'')
    scr=scr.replace('fill="url(#gel)"/>','fill="url(#gel)" class="spec"/>').replace('stroke-width="6" stroke-opacity="0.35"/>','stroke-width="6" stroke-opacity="0.35" class="spec"/>').replace('stroke="#D7B5FF" stroke-width="1.4"/>','stroke="#D7B5FF" stroke-width="1.4" class="spec"/>')
    body=PUMP+hdr(title,sub)+scr+dock_content(sel,True)+meter('LUFS')+IMGH(th['rest'][0])+IMGH(th['rest'][1])
    body+=f'<div class="pump">{IMGH(th["peak"][0])}{IMGH(th["peak"][1])}</div>'
    body+=header(open_)
    if open_=='presets': body+=presets_menu()
    if open_=='settings': body+=settings_menu(theme)
    page(title,body,fname,PW_,BH_); dark('project/'+fname)
import json,os
MTH={'Topo':dict(rest=('/_blob/HTOPO_REST','/_blob/H_REST_O'),peak=('/_blob/HTOPO_PEAK','/_blob/H_PEAK_O')),
     'SoftPearl':dict(rest=('/_blob/HSP_REST','/_blob/H_REST_O'),peak=('/_blob/HSP_PEAK','/_blob/H_PEAK_O'))}
BL=json.load(open('header_blobs.json')) if os.path.exists('header_blobs.json') else {}
def fix(html):
    for k,v in BL.items(): html=html.replace('/_blob/'+k+'"','/_blob/'+v+'"').replace('/_blob/'+k+')','/_blob/'+v+')')
    return html
_page=page
def page(t,b,f,w,h): _page(t,fix(b),f,w,h)
hboard('MenuPresets.dc.html','Topo','Presets menu','A slim header on the glass above the tube. The preset name opens the browser: categories, search, favourites','presets')
hboard('MenuSettings.dc.html','Topo','Settings','The cog opens settings: theme, neon light pump, analyzer, processing and size','settings')
hboard('MenuSettingsPearl.dc.html','SoftPearl','Settings, soft black pearl picked','Switching the theme card changes the whole panel','settings')
print('ok')
