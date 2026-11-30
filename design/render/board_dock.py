exec(open('gen11.py').read().split('# Board A')[0])
ON_B,ON_O='/_blob/212ab4b9bd36f31cc293261719459d50','/_blob/15166216962e6ff29db9fea559e3f805'
OFF_B,OFF_O='/_blob/14d78f535112a6f9c14bbf0fe4da34ee','/_blob/f71f2dbbdd7223a4516841fbf6a38099'
BH=980
_g=open('gen11.py').read(); exec(_g[_g.index("anim='''<style>"):_g.index("</style>'''")+11]); one_curve=pts(lambda i: 0.5-0.16*math.exp(-((i/100-0.62)/0.07)**2),SW,PLOT)
DW,DH=914,96; DXA,DYA=143,682+OY            # dock window, cut out of the glass sheet under its own tube
def dock_frame(lit): return ''                 # the tube is the border now
_dock=dock
def dock_window(lit):
    inner=_dock(lit).replace(f'left:{DX:.0f}px;top:{DY:.0f}px;','left:0;top:0;',1)
    inner=inner.replace('left:214px','left:230px').replace('left:366px','left:400px').replace('left:518px','left:570px')
    return (f'<div style="position:absolute;left:{DXA-2}px;top:{DYA-2}px;width:{DW+4}px;height:{DH+4}px;border-radius:16px;overflow:hidden;'
            f'background:linear-gradient(180deg,#151120 0%,#0B0912 100%)"><div style="position:absolute;left:2px;top:2px;width:{DW}px;height:{DH}px">{inner}</div></div>')
img=lambda src,cls='': f'<img src="{src}" alt="" class="{cls}" style="position:absolute;left:0;top:{OY}px;width:1200px;height:910px;display:block">'

body=hdr('Separate dock: lights off','The knobs get their own window and their own neon tube, both dark until there is a band')+screen(flat,'','')+dock_window(False)+img(OFF_B)+img(OFF_O)
page('Separate dock lights off',body,'DockOff.dc.html',1200,BH); dark('project/DockOff.dc.html')
body=hdr('Separate dock: lights on','The first node lights both tubes; the band colour shows on the knob rings')+screen(eq_pts(SW,PLOT),nodes_on,'')+dock_window(True)+img(ON_B)+img(ON_O)
page('Separate dock lights on',body,'DockOn.dc.html',1200,BH); dark('project/DockOn.dc.html')
x3,y3=nodexy(0.62)
one_node=f'<div class="pe-node" style="position:absolute;left:{x3-30:.1f}px;top:{y3-30:.1f}px;width:60px;height:60px"><div style="position:absolute;left:{30-x3:.1f}px;top:{30-y3:.1f}px">{bead(x3,y3,"cyan",3,"selected")}</div></div>'
off_layer=screen(flat,'','')+dock_window(False); on_layer=screen(one_curve,one_node,'')+dock_window(True)
body=anim+hdr('Separate dock: power-on, looping','A node appears, then both tubes warm up with a soft flicker (slowed down here; about 400 ms in the plugin)')+f'<div class="pe-out">{off_layer}</div><div class="pe-in">{on_layer}</div>'+img(OFF_B)+img(OFF_O)+f'<div class="pe-light">{img(ON_B)}{img(ON_O)}</div>'
page('Separate dock power-on',body,'DockPowerOn.dc.html',1200,BH); dark('project/DockPowerOn.dc.html')
print('ok')
