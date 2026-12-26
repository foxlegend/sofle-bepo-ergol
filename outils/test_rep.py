# SPDX-License-Identifier: GPL-2.0-or-later
src_=open('test_ergol.py').read().split("total=0")[0]; exec(src_)
def tenir(c,ms): kc,lv=chars[c]; m=([SH] if lv&1 else [])+([AG] if lv in(2,3) else []); return (d(w2[DK])+u(w2[DK]) if lv>=4 else '')+''.join(map(d,m))+d(w2[kc])+'T %d\n'%ms+u(w2[kc])+''.join(map(u,m))+'T 900\n'
for hn in ('US','AZERTY'):
    h,T=H[hn]; s='H %d\nD 1\nW 0\nN 1\n'%h
    for c in '=-é#a5': s+='#%s bref\n'%c+tenir(c,300)+'#%s long\n'%c+tenir(c,1500)
    s+='#interrompu\n'+''.join(map(d,[AG,w2[chars['='][0]]]))+'T 700\n'+u(AG)+d(w2[chars['e'][0]])+'T 1500\n'+u(w2[chars['e'][0]])+u(w2[chars['='][0]])+'T 900\n'
    r=play(s,T); print(hn,{k:(v[0] if len(v[0])<6 else v[0][:3]+'… x%d'%len(v[0])) for k,v in r.items()}, all(not v[2] and not v[3] for v in r.values()))
