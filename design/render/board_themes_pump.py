_g=open('gen15.py').read(); exec(_g[:_g.index("board('PearlOff.dc.html'")])
THEMES={
 'Pearl':dict(name='Black pearl',rest=('/_blob/8d5ca0ff286c5fc5c1da125996c103ee','/_blob/e1809e8666ef27747c6669f825c16a7d'),
              peak=('/_blob/eee86afc02ac5ea48ceb65550197f7b4','/_blob/3947ad2cf6a85fb93b96c06029db7b8a')),
 'SoftPearl':dict(name='Soft black pearl',rest=('/_blob/0201cb3bc7008b3730078587cdccace2','/_blob/e1809e8666ef27747c6669f825c16a7d'),
              peak=('/_blob/8a0c5f1217ee64e2af1ea68bf0464945','/_blob/3947ad2cf6a85fb93b96c06029db7b8a'))}
PUMP='''<style>
/* 2 s loop = four beats at 120 BPM with uneven hits. Each hit: ~15 ms attack, ~300 ms release. */
@keyframes pe-pump{0%{opacity:0}0.8%{opacity:1}16%{opacity:0.06}25%{opacity:0}25.8%{opacity:0.45}40%{opacity:0}50%{opacity:0}50.8%{opacity:0.8}66%{opacity:0.05}75%{opacity:0}75.8%{opacity:0.35}90%,100%{opacity:0}}
@keyframes pe-spec{0%{transform:scaleY(1)}0.8%{transform:scaleY(1.07)}16%{transform:scaleY(1.005)}25%{transform:scaleY(1)}25.8%{transform:scaleY(1.03)}40%,50%{transform:scaleY(1)}50.8%{transform:scaleY(1.055)}66%{transform:scaleY(1.004)}75%{transform:scaleY(1)}75.8%{transform:scaleY(1.025)}90%,100%{transform:scaleY(1)}}
.pump{animation:pe-pump 2s linear infinite}
.spec{transform-box:view-box;transform-origin:50% 100%;animation:pe-spec 2s linear infinite}
@media (prefers-reduced-motion:reduce){.pump{animation:none;opacity:0}.spec{animation:none}}
</style>'''
def themed(fname,theme,title,sub,pump=False):
    th=THEMES[theme]; sel=B3
    ro=readout(sel['t'],sel['c'],fmt_db(db(sel['t'])))
    scr=screen(eq_pts(SW,PLOT),nodes_for(3)+ro,'')
    if pump:
        scr=scr.replace('fill="url(#gel)"/>','fill="url(#gel)" class="spec"/>').replace('stroke-width="6" stroke-opacity="0.35"/>','stroke-width="6" stroke-opacity="0.35" class="spec"/>').replace('stroke="#D7B5FF" stroke-width="1.4"/>','stroke="#D7B5FF" stroke-width="1.4" class="spec"/>')
    body=(PUMP if pump else '')+hdr(title,sub)+scr+dock_content(sel,True)+IMG(th['rest'][0])+IMG(th['rest'][1])
    if pump: body+=f'<div class="pump">{IMG(th["peak"][0])}{IMG(th["peak"][1])}</div>'
    page(title,body,fname,1200,890); dark('project/'+fname)
themed('ThemePearl.dc.html','Pearl','Theme: Black pearl','Neon at resting brightness, a touch lower than before')
themed('ThemePearlPump.dc.html','Pearl','Black pearl: peak pump, looping','Loud peaks nudge the tube up to its old full brightness, then it eases back (about 15 ms in, 300 ms out)',True)
themed('ThemeSoftPearl.dc.html','SoftPearl','Theme: Soft black pearl','Neon at resting brightness, a touch lower than before')
themed('ThemeSoftPearlPump.dc.html','SoftPearl','Soft black pearl: peak pump, looping','Loud peaks nudge the tube up to its old full brightness, then it eases back (about 15 ms in, 300 ms out)',True)
print('ok')
