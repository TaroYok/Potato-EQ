exec(open('gen11.py').read().split('# Board A')[0])
ON_B,ON_O='/_blob/40955cfb4d95c451ad148bbdc971334d','/_blob/72d79671b05d03b6a4561719d7cb93e7'
OFF_B,OFF_O='/_blob/f901b39a77eebf68d25d929ce2c6ad96','/_blob/0922573af64c672c87cd383454a4da39'
BH=890
_g=open('gen11.py').read(); exec(_g[_g.index("anim='''<style>"):_g.index("</style>'''")+11]); one_curve=pts(lambda i: 0.5-0.16*math.exp(-((i/100-0.62)/0.07)**2),SW,PLOT)
DW,DH=914,96; DXA,DYA=143,587+OY            # dock window, cut out of the glass sheet under its own tube
def dock_frame(lit): return ''                 # the tube is the border now
_dock=dock
def dock_window(lit):
    inner=_dock(lit).replace(f'left:{DX:.0f}px;top:{DY:.0f}px;','left:0;top:0;',1)
    inner=inner.replace('left:214px','left:230px').replace('left:366px','left:400px').replace('left:518px','left:570px')
    return (f'<div style="position:absolute;left:{DXA-2}px;top:{DYA-2}px;width:{DW+4}px;height:{DH+4}px;border-radius:16px;overflow:hidden;'
            f'background:linear-gradient(180deg,#151120 0%,#0B0912 100%)"><div style="position:absolute;left:2px;top:2px;width:{DW}px;height:{DH}px">{inner}</div></div>')
img=lambda src,cls='': f'<img src="{src}" alt="" class="{cls}" style="position:absolute;left:0;top:{OY}px;width:1200px;height:820px;display:block">'

body=hdr('One tube: lights off','A single neon tube wraps the analyzer and the knobs, with a shared bar between them; dark until there is a band')+screen(flat,'','')+dock_window(False)+img(OFF_B)+img(OFF_O)
page('One tube lights off',body,'MergedOff.dc.html',1200,BH); dark('project/MergedOff.dc.html')
body=hdr('One tube: lights on','The first node lights the whole tube; the band colour shows on the knob rings')+screen(eq_pts(SW,PLOT),nodes_on,'')+dock_window(True)+img(ON_B)+img(ON_O)
page('One tube lights on',body,'MergedOn.dc.html',1200,BH); dark('project/MergedOn.dc.html')
x3,y3=nodexy(0.62)
one_node=f'<div class="pe-node" style="position:absolute;left:{x3-30:.1f}px;top:{y3-30:.1f}px;width:60px;height:60px"><div style="position:absolute;left:{30-x3:.1f}px;top:{30-y3:.1f}px">{bead(x3,y3,"cyan",3,"selected")}</div></div>'
off_layer=screen(flat,'','')+dock_window(False); on_layer=screen(one_curve,one_node,'')+dock_window(True)
body=anim+hdr('One tube: power-on, looping','A node appears, then the tube warms up with a soft flicker (slowed down here; about 400 ms in the plugin)')+f'<div class="pe-out">{off_layer}</div><div class="pe-in">{on_layer}</div>'+img(OFF_B)+img(OFF_O)+f'<div class="pe-light">{img(ON_B)}{img(ON_O)}</div>'
page('One tube power-on',body,'MergedPowerOn.dc.html',1200,BH); dark('project/MergedPowerOn.dc.html')
print('ok')
