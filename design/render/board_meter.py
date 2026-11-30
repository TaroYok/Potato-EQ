_g=open('gen20.py').read(); exec(_g[:_g.index("themed('ThemeTopoMetal.dc.html'")])
MX,MY,MW,MH=1141,129+OY,170,554
PW_=1454
IMGW=lambda src: f'<img src="{src}" alt="" style="position:absolute;left:0;top:{OY}px;width:{PW_}px;height:820px;display:block">'
LO,HI=-36.0,0.0
def seg(opts,active,w=146):
    cells=''.join(f'<div style="flex:1;height:22px;display:flex;align-items:center;justify-content:center;border-radius:9px;font-size:11.5px;font-weight:600;'
                  +(f'color:#FFFFFF;background:linear-gradient(180deg,{NEON}55,{NEON}22);box-shadow:inset 0 1px 0 rgba(255,255,255,0.18),0 0 0 1px {NEON}99,0 0 10px {NEON}33' if o==active else 'color:#9E94C2')
                  +f'">{o}</div>' for o in opts)
    return f'<div style="position:absolute;left:12px;top:12px;width:{w}px;height:26px;box-sizing:border-box;padding:2px;display:flex;gap:2px;border-radius:11px;{GLASSBTN}">{cells}</div>'
def bar(x,top,h,w,val,hold,lo,hi,target=None,warn=None,label=''):
    f=lambda v:(min(max(v,lo),hi)-lo)/(hi-lo)
    fh=h*f(val); hy=top+h*(1-f(hold))
    stops=[(0,'#5A2AA8'),(0.55,'#A23CFF'),(0.8,'#D7B5FF')]
    grad='linear-gradient(0deg,'+','.join(f'{c} {p*100:.0f}%' for p,c in stops)+')'
    out=(f'<div style="position:absolute;left:{x}px;top:{top}px;width:{w}px;height:{h}px;border-radius:5px;background:linear-gradient(180deg,rgba(255,255,255,0.035),rgba(255,255,255,0.015));box-shadow:inset 0 0 0 1px rgba(220,205,255,0.09)">'
         f'<div style="position:absolute;left:2px;right:2px;bottom:2px;height:{max(fh-4,0):.1f}px;border-radius:3px;background:{grad};background-size:100% {h-4}px;background-position:bottom;box-shadow:0 0 10px {NEON}55"></div>')
    if warn is not None and val>warn:   # part above the warning level: hatched and brighter, so it isn't colour alone
        wh=h*(f(val)-f(warn))
        out+=f'<div style="position:absolute;left:2px;right:2px;top:{h-fh+2:.1f}px;height:{max(wh-2,0):.1f}px;border-radius:3px 3px 0 0;background:repeating-linear-gradient(135deg,#FF5FA8 0 3px,#FF8FC4 3px 6px)"></div>'
    out+='</div>'
    out+=f'<div style="position:absolute;left:{x-2}px;top:{hy-1:.1f}px;width:{w+4}px;height:2px;border-radius:1px;background:#FFFFFF;box-shadow:0 0 6px rgba(255,255,255,0.6)"></div>'
    out+=f'<span style="position:absolute;left:{x-10}px;top:{top+h+6}px;width:{w+20}px;text-align:center;font-size:11px;font-weight:600;color:#CBBEF2">{label}</span>'
    return out
def scale(top,h,lo,hi,step):
    out=''
    v=hi
    while v>=lo-0.01:
        y=top+h*(hi-v)/(hi-lo)
        out+=f'<span style="position:absolute;left:4px;top:{y-7:.1f}px;width:26px;text-align:right;font-size:10px;color:#9E94C2;font-variant-numeric:tabular-nums">{("−" if v<0 else "")+str(int(abs(v)))}</span>'
        out+=f'<div style="position:absolute;left:34px;top:{y:.1f}px;width:4px;height:1px;background:rgba(220,205,255,0.25)"></div>'
        v-=step
    return out
def stat(x,y,label,value):
    return f'<div style="position:absolute;left:{x}px;top:{y}px;width:70px"><div style="font-size:10.5px;color:#9E94C2;line-height:14px">{label}</div><div style="font-size:13.5px;font-weight:600;color:#F3EEFF;font-variant-numeric:tabular-nums;line-height:18px">{value}</div></div>'
def meter(mode):
    h=''
    BT,BH=128,282
    if mode=='LUFS':
        h+=seg(['LUFS','dB'],'LUFS')
        h+=('<div style="position:absolute;left:0;top:50px;width:170px;text-align:center"><div style="font-size:34px;font-weight:700;letter-spacing:-0.02em;color:#F3EEFF;font-variant-numeric:tabular-nums;line-height:38px">−9.8</div>'
            '<div style="font-size:11px;color:#B9AEDB;margin-top:2px">Integrated LUFS</div></div>')
        h+=scale(BT,BH,LO,HI,6)
        tgt=-14; ty=BT+BH*(HI-tgt)/(HI-LO)
        h+=bar(44,BT,BH,22,-7.4,-5.9,LO,HI,label='M')+bar(74,BT,BH,22,-8.6,-7.7,LO,HI,label='S')+bar(112,BT,BH,22,-0.8,-0.5,LO,HI,warn=-1,label='TP')
        h+=f'<div style="position:absolute;left:40px;top:{ty:.1f}px;width:60px;height:0;border-top:1.5px dashed rgba(255,255,255,0.7)"></div>'
        h+=f'<span style="position:absolute;left:4px;top:{ty-7:.1f}px;width:26px;text-align:right;font-size:10px;font-weight:700;color:#FFFFFF;font-variant-numeric:tabular-nums">−14</span><div style="position:absolute;left:32px;top:{ty-0.5:.1f}px;width:8px;height:1.5px;background:#FFFFFF"></div>'
        h+=f'<div style="position:absolute;left:12px;top:440px;width:146px;height:1px;background:rgba(220,205,255,0.10)"></div>'
        h+=stat(14,450,'Range','5.2 LU')+stat(90,450,'True peak','−0.8 dB')
        h+=btn(12,506,146,30,'<span style="font-size:12px;font-weight:600;color:#E4DCFF">Target −14 LUFS</span>'+chev(),'Loudness target',col=NEON)
    else:
        h+=seg(['LUFS','dB'],'dB')
        h+=('<div style="position:absolute;left:0;top:50px;width:170px;text-align:center"><div style="font-size:34px;font-weight:700;letter-spacing:-0.02em;color:#F3EEFF;font-variant-numeric:tabular-nums;line-height:38px">−0.9</div>'
            '<div style="font-size:11px;color:#B9AEDB;margin-top:2px">Output peak dB</div></div>')
        lo,hi=-60,0
        h+=scale(BT,BH,lo,hi,12)
        h+=bar(42,BT,BH,13,-3.2,-2.1,lo,hi,label='')+bar(58,BT,BH,13,-3.9,-2.6,lo,hi,label='')
        h+=bar(98,BT,BH,13,-0.9,-0.4,lo,hi,warn=-1,label='')+bar(114,BT,BH,13,-1.3,-0.8,lo,hi,label='')
        h+=f'<span style="position:absolute;left:38px;top:{BT+BH+6}px;width:38px;text-align:center;font-size:11px;font-weight:600;color:#CBBEF2">In</span>'
        h+=f'<span style="position:absolute;left:94px;top:{BT+BH+6}px;width:38px;text-align:center;font-size:11px;font-weight:600;color:#CBBEF2">Out</span>'
        h+=f'<div style="position:absolute;left:12px;top:440px;width:146px;height:1px;background:rgba(220,205,255,0.10)"></div>'
        h+=stat(14,450,'In peak','−3.2 dB')+stat(90,450,'Out peak','−0.9 dB')
        h+=btn(12,506,146,30,'<span style="font-size:12px;font-weight:600;color:#E4DCFF">Peak and RMS</span>'+chev(),'Meter ballistics',col=NEON)
    return (f'<div style="position:absolute;left:{MX-2}px;top:{MY-2}px;width:{MW+4}px;height:{MH+4}px;border-radius:16px;overflow:hidden;background:linear-gradient(180deg,#151120 0%,#0B0912 100%)">'
            f'<div style="position:absolute;left:2px;top:2px;width:{MW}px;height:{MH}px">{h}</div></div>')
MTH={'Topo':dict(rest=('/_blob/TOPO_REST','/_blob/TOPO_REST_O'),peak=('/_blob/TOPO_PEAK','/_blob/TOPO_PEAK_O')),
     'SoftPearl':dict(rest=('/_blob/SP_REST','/_blob/SP_REST_O'),peak=('/_blob/SP_PEAK','/_blob/SP_PEAK_O'))}
def mboard(fname,theme,title,sub,mode):
    th=MTH[theme]; sel=B3
    ro=readout(sel['t'],sel['c'],fmt_db(db(sel['t'])))
    scr=screen(eq_pts(SW,PLOT),nodes_for(3)+ro,'')
    scr=scr.replace('fill="url(#gel)"/>','fill="url(#gel)" class="spec"/>').replace('stroke-width="6" stroke-opacity="0.35"/>','stroke-width="6" stroke-opacity="0.35" class="spec"/>').replace('stroke="#D7B5FF" stroke-width="1.4"/>','stroke="#D7B5FF" stroke-width="1.4" class="spec"/>')
    body=PUMP+hdr(title,sub)+scr+dock_content(sel,True)+meter(mode)+IMGW(th['rest'][0])+IMGW(th['rest'][1])
    body+=f'<div class="pump">{IMGW(th["peak"][0])}{IMGW(th["peak"][1])}</div>'
    page(title,body,fname,PW_,890); dark('project/'+fname)
import json,os
if os.path.exists('meter_blobs.json'):
    bl=json.load(open('meter_blobs.json'))
    def sub_(p):
        return '/_blob/'+bl.get(p[7:],p[7:])
    for t in MTH:
        for k in ('rest','peak'): MTH[t][k]=tuple(sub_(p) for p in MTH[t][k])
mboard('MeterTopoLUFS.dc.html','Topo','Loudness meter: LUFS','Its own window on the right, framed by the same neon tube. Integrated loudness, momentary, short-term and true peak against the target','LUFS')
mboard('MeterTopoDB.dc.html','Topo','Loudness meter: dB','Switched to dB: input and output peak with RMS, left and right','dB')
mboard('MeterSoftPearlLUFS.dc.html','SoftPearl','Loudness meter: LUFS, soft black pearl','The same meter on the soft black pearl theme','LUFS')
print('ok')
