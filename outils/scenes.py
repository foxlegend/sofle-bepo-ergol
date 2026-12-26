# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import subprocess,json,re
from html import escape
src=open('test.py').read().split('tot=0')[0]; exec(src)
K=lambda n,v:'K %d %d %d\n'%(*(where[bych[n][0]][0] if n in bych else P(n)),v)
D=lambda n:K(n,1); Up=lambda n:K(n,0); t=lambda n:D(n)+Up(n); W='T 1200\n'
NV,NM='TH_NAV','TH_NUM'
sc=[('Bépo',W+'S a\n',''),
 ('Maj tapée',t('TH_MAJ')+W+'S b\n',W*8),
 ('AltGr maintenue',D('KC_RALT')+W+'S c\n',Up('KC_RALT')),
 ('Accent ^ en attente',t('dead_circumflex')+W+'S d\n',t(' ')),
 ('NAV',D(NV)+W+'S e\n',Up(NV)),
 ('Chiffres',D(NM)+W+'S f\n',Up(NM)),
 ('Réglages',D(NV)+W+D('KC_RALT')+W+'S g\n',Up('KC_RALT')+Up(NV)),
 ('Lettres enfoncées (B, E, T)',W*3+D('b')+Up('b')+D('e')+D('t')+'S h\n',Up('t')+Up('e')),
 ('Ctrl maintenue',D('CTL_ESC') +W+'S i\n' if False else W+'S i\n',''),
]
import os
def deux(script):
    r=[]
    for e in ({},{'DROITE':'1'}):
        o=subprocess.run(['./vis'],input=script,capture_output=True,text=True,env={**os.environ,**e},check=True).stdout.splitlines()
        r.append([l.split() for l in o])
    G,Dr=r
    return [(G[i][1],[tuple(map(int,x.split(','))) for x in G[i][2:]],[list(map(int,G[i+1][1:])),list(map(int,Dr[i+1][1:]))]) for i in range(0,len(G),2)]
scen=deux(''.join(a+b for _,a,b in sc))
kb=json.load(open(SRC+'/qmk_firmware/keyboards/splitkb/aurora/sofle_v2/rev1/keyboard.json'))
lay=kb['layouts']['LAYOUT']['layout'];leds=kb['rgb_matrix']['layout']
led={tuple(l['matrix']):i for i,l in enumerate(leds) if 'matrix' in l}
def disp(c): # 0..128 -> rendu ecran
    m=lambda v:min(255,int(255*(v/128)**.55)) if v else 0
    return '#%02x%02x%02x'%tuple(map(m,c))
U=62;S=3
def oled(img,x,y,s=S):
    o=f'<rect x="{x-8}" y="{y-8}" width="{32*s+16}" height="{128*s+16}" rx="8" fill="#000" stroke="#555" stroke-width="2"/>'
    p=''.join(f'M{x+i%32*s} {y+(i//32*8+b)*s}h{s}v{s}h-{s}z' for i,v in enumerate(img) for b in range(8) if v>>b&1)
    return o+f'<path d="{p}" fill="#dff4ff"/>'
def legend(pos): return ''
def scene(ix,titre,x0,y0):
    _,c,o=scen[ix]; s=f'<text x="{x0}" y="{y0+30}" font-size="30" font-weight="700" fill="#fff" font-family="Inter">{escape(titre)}</text>'
    y0+=60; ul=c[0]; 
    for side in (0,1):
        gx=x0+130+(0 if side==0 else 6.9*U+30); u=disp(c[0 if side==0 else 35])
        s+=f'<rect x="{gx-14}" y="{y0-14}" width="{7*U+22}" height="{5.75*U+30}" rx="24" fill="#16181d" stroke="{u}" stroke-width="7"/>'
    for i,k in enumerate(lay):
        r=tuple(k['matrix']); 
        if r not in led: continue
        right=k['x']>8; kx=k['x']-(9.5 if right else 0); gx=x0+130+(6.9*U+30 if right else 0)
        col=c[led[r]]; f=disp(col)
        lab=faces[ix][i] if faces.get(ix) else ''
        lum=sum(int(f[j:j+2],16)*w for j,w in ((1,.3),(3,.59),(5,.11)))
        s+=f'<rect x="{gx+kx*U+3:.0f}" y="{y0+k["y"]*U+3:.0f}" width="{U-6}" height="{k.get("h",1)*U-6:.0f}" rx="9" fill="{f if any(col) else "#24272e"}" stroke="#30343c"/>'
        if lab: s+=f'<text x="{gx+kx*U+U/2:.0f}" y="{y0+(k["y"]+k.get("h",1)/2)*U+8:.0f}" font-size="{24 if len(lab)<=2 else 15 if len(lab)<=4 else 12}" font-weight="600" fill="{"#111" if lum>110 else "#fff" if any(col) else "#555b66"}" text-anchor="middle" font-family="Inter, DejaVu Sans">{escape(lab)}</text>'
    s+=oled(o[0],x0+10,y0)+oled(o[1],int(x0+130+13.9*U+60),y0)
    return s
import runpy
faces={}
short={**{'CH_%d'%i:str(i) for i in range(10)},'CH_PLUS':'+','CH_MINS':'-','CH_ASTR':'*','CH_SLSH':'/','CH_COMM':',','CH_DOT':'.','CH_EQL':'=','CH_PERC':'%','CH_EURO':'€','CH_ECIR':'Ê','CT_Z':'Annul.','CT_X':'Coup.','CT_C':'Copie','CT_V':'Coll.','BH_BEPO':'bépo','BH_ERGOL':'ErgoL','KC_LSFT':'Maj','TH_MAJ':'Maj','CTL_ESC':'Ctrl','KC_LGUI':'Win','KC_LALT':'Alt','KC_TAB':'Tab','TH_NAV':'Effacer','KC_SPC':'Espace','KC_RALT':'AltGr','TH_NUM':'Entrée','KC_RCTL':'Ctrl','KC_BSPC':'Effacer','KC_DEL':'Suppr','KC_CAPS':'V.maj','KC_ESC':'Échap','KC_UP':'↑','KC_DOWN':'↓','KC_LEFT':'←','KC_RGHT':'→','KC_PGUP':'Pg↑','KC_PGDN':'Pg↓','KC_HOME':'Déb.','KC_END':'Fin','KC_ENT':'Entrée','KC_LCTL':'Ctrl','KC_PSCR':'Impr','KC_APP':'Menu','KC_INS':'Ins','C(BP_Z)':'Annul.','C(BP_X)':'Coup.','C(BP_C)':'Copie','C(BP_V)':'Coll.','C(KC_LEFT)':'mot←','C(KC_RGHT)':'mot→','C(KC_BSPC)':'mot⌫','MO(_REGL)':'Régl.','BH_US':'US','BH_FR':'FR','BH_OS':'BP','BH_WINC':'WinC','BH_AIDE':'Aide','BH_FICHE':'Écran','BH_DECOR':'Décor','QK_BOOT':'Flash','KC_VOLU':'Vol+','KC_VOLD':'Vol−','KC_MUTE':'Muet','KC_MPRV':'Préc','KC_MPLY':'Lect','KC_MNXT':'Suiv'}
R=layer('_REGL'); D9={'BP_%d'%i:str(i) for i in range(10)}
def face(k,lv):
    if k in short: return short[k]
    if k in D9: return D9[k]
    if k.startswith('KC_F'): return k[3:]
    if k.startswith('RM_'): return 'RGB'
    if k in ('XXXXXXX','_______'): return ''
    kc=kcs['KC_EQUAL'] if k=='BP_PERC' else bp.get(k)
    if k=='BP_PERC' or (k=='BP_EQL' and lv==2): return '%'
    if k=='BP_EURO': return '€'
    c=bepo.get(kc,[None]*4)[lv]
    names={'dead_circumflex':'^','dead_acute':'´','dead_grave':'`','dead_diaeresis':'¨','dead_tilde':'~','dead_cedilla':'¸','dead_abovering':'˚','dead_caron':'ˇ','dead_stroke':'/'}
    if c and len(c)>1: c=names.get(c,'')
    return {None:'','\u00a0':'','\u202f':''}.get(c,c.upper() if c and lv==0 and c.isalpha() else c)
def lay_faces(top,lv=0): return [face(B[i] if k=='_______' else k,lv) for i,k in enumerate(top)]
faces={0:lay_faces(B),1:lay_faces(B,1),2:lay_faces(B,2),4:lay_faces(N),5:lay_faces(M),6:lay_faces(R),7:lay_faces(B)}
circ=dict(zip('AEIOU','âêîôû')); circ={'A':'â','E':'ê','I':'î','O':'ô','U':'û'}
faces[3]=[circ.get(f,f) for f in lay_faces(B)]
if __name__=='__main__':
    Ww=int(130+13.9*U+60+110+30); Hh=490
    def sheet(fn,items):
        h=Hh*len(items)+30
        svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{Ww}" height="{h}"><rect width="100%" height="100%" fill="#0b0c0f"/>'+''.join(scene(i,t_,20,20+Hh*j) for j,(i,t_) in enumerate(items))+'</svg>'
        open('/tmp/s.svg','w').write(svg); subprocess.run(['rsvg-convert','/tmp/s.svg','-o',fn],check=True)
    sheet(IMG+'/6-couleurs-frappe.png',[(0,'Bépo'),(1,'Maj'),(2,'AltGr'),(3,'Accent ^ en attente')])
    sheet(IMG+'/7-couleurs-couches.png',[(4,'NAV'),(5,'Chiffres'),(6,'Réglages')])
