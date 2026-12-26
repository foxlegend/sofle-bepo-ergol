# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import json,re,subprocess
from html import escape
R=SRC+'/qmk_firmware/'
L=json.load(open(R+'keyboards/splitkb/aurora/sofle_v2/rev1/keyboard.json'))['layouts']['LAYOUT']['layout']
km=open(KM+'/keymap.c').read()
def layer(n):
    b=re.sub(r'//.*','',km.split('['+n+'] = LAYOUT(')[1].split('\n)')[0]).replace('RP_','BP_')
    k=re.findall(r'\w+(?:\([\w()]*\))?',b); assert len(k)==60; return k
B,N,M,G=layer('_BEPO'),layer('_NAV'),layer('_NUM'),layer('_REGL')
# les 4 caracteres de chaque touche, lus dans bepo_host.c
tout=open(KM+'/bepo_host.c').read(); src,srcE=tout.split('PROGMEM ergol[')[0],tout.split('PROGMEM ergol[')[1].split('};')[0]
D={'D_CIRC':'^','D_ACUT':'´','D_GRAV':'`','D_DIAE':'¨','D_TILD':'~','D_CEDL':'¸','D_RING':'˚','D_CARN':'ˇ','D_STRK':'/','D_MACR':'¯','D_BREV':'˘','D_OGON':'˛','D_DOTA':'˙','D_DACU':'˝','D_COMB':',','D_DOTB':'.','D_GREC':'α','D_CURR':'¤','D_CORN':'̛','D_CROC':'̉'}
T={}
for m in re.finditer(r"\[IDX(?:\((\w+)\)|_NUBS)\]\s*=\s*\{(.*?)\s*\},",src):
    f=re.findall(r"'\\?.'|0x[0-9A-F]+|D_\w+|0",m[2]); assert len(f)==4,m[0]
    o=[]
    for x in f:
        if x[0]=="'": o.append((x[1:-1][-1],0))
        elif x in D: o.append((D[x],1))
        elif x=='0': o.append(None)
        else: o.append((chr(int(x,16)),0))
    T[m[1] or 'BP_ECIR']=o
assert len(T)==49,len(T)
T['BP_EQL'][2]=('%',0); T['BP_EQL'][3]=('≠',0) ; T['BP_G'][3]=('µ',0) # exceptions de car()
D['D_1DK']='★'
TE={}
for m in re.finditer(r"\[IDX(?:\((\w+)\)|_NUBS)\]\s*=\s*\{(.*?)\s*\},",srcE):
    f=re.findall(r"'\\?.'|0x[0-9A-F]+|D_\w+|0",m[2]); assert len(f)==6,m[0]
    TE[m[1] or 'KC_NUBS']=[(x[1:-1][-1],0) if x[0]=="'" else (D[x],1) if x in D else None if x=='0' else (chr(int(x,16)),0) for x in f]
assert len(TE)==49,len(TE)
E=layer('_ERGOL')
RARE='⁰⁴⁵⁶⁷⁸⁹₀₁₂₃₄₅₆₇₈₉≤≥−≠′″ĳĲəƏſẞ\u202f'
NAME={'KC_ESC':'Échap','KC_TAB':'Tab','KC_LSFT':'Maj','KC_RSFT':'Maj','KC_LGUI':'Win','KC_LALT':'Alt','KC_LCTL':'Ctrl','KC_RCTL':'Ctrl','CH_PERC':'%','CH_ECIR':'ê','CH_PLUS':'+','CH_MINS':'-','CH_ASTR':'*','CH_SLSH':'/','CH_COMM':',','CH_DOT':'.','CH_EQL':'=','CH_EURO':'€','CH_PRIM':'′','CH_DPRM':'″','CH_DEG':'°','CH_PERM':'‰','CT_Z':'Annuler\nCtrl+Z','CT_X':'Couper\nCtrl+X','CT_C':'Copier\nCtrl+C','CT_V':'Coller\nCtrl+V','BH_BEPO':'Taper en\nbépo','BH_ERGOL':'Taper en\nErgo-L','CTL_ESC':'Ctrl\nÉchap','TH_MAJ':'Maj','TH_NAV':'Retour\narrière','TH_NUM':'Entrée','C(KC_BSPC)':'Effacer\nmot ←','KC_BSPC':'Retour\narrière','KC_SPC':'Espace','KC_RALT':'AltGr','KC_ENT':'Entrée','KC_MUTE':'Muet','XXXXXXX':'',
'KC_PGUP':'Page ↑','KC_PGDN':'Page ↓','KC_HOME':'Début','KC_END':'Fin','KC_UP':'↑','KC_DOWN':'↓','KC_LEFT':'←','KC_RGHT':'→','KC_DEL':'Suppr','KC_INS':'Inser','KC_CAPS':'Verr.\nmaj.','KC_PSCR':'Impr.\nécran','KC_APP':'Menu','C(KC_LEFT)':'Ctrl\n←','C(KC_RGHT)':'Ctrl\n→','C(BP_Z)':'Annuler\nCtrl+Z','C(BP_X)':'Couper\nCtrl+X','C(BP_C)':'Copier\nCtrl+C','C(BP_V)':'Coller\nCtrl+V','MO(_REGL)':'RÉGL.','BP_PERC':'%','BP_ECIR':'ê',
'QK_BOOT':'Mode\nflash','BH_US':'PC en\nUS Intl','BH_FR':'PC en\nAZERTY','BH_OS':'PC en\nbépo','BH_WINC':'Saisie\nUnicode','BH_AIDE':'Couleurs\naide','BH_FICHE':'Écran\nfixe','BH_DECOR':'Décor\nsuivant','KC_VOLD':'Vol −','KC_VOLU':'Vol +','KC_MPRV':'Piste\npréc.','KC_MPLY':'Lecture\npause','KC_MNXT':'Piste\nsuiv.','RM_TOGG':'RGB\non/off','RM_NEXT':'Effet\nsuivant','RM_HUEU':'Teinte\n+','RM_HUED':'Teinte\n−','RM_SATU':'Satur.\n+','RM_SATD':'Satur.\n−','RM_VALU':'Lumin.\n+','RM_VALD':'Lumin.\n−'}
NAME.update({'CH_%d'%i:str(i) for i in range(10)}); NAME.update({'BP_PLUS':'+','BP_MINS':'-','BP_ASTR':'*','BP_SLSH':'/','BP_COMM':',','BP_DOT':'.','BP_EQL':'=','BP_EURO':'€'})
for i in range(1,13): NAME['KC_F%d'%i]='F%d'%i
U,MX,MY=150,60,200
W=int(14.5*U+2*MX); H=MY+int(5.75*U)+150
F='font-family="Inter, DejaVu Sans"'
def txt(x,y,s,size,fill,w=500,a='middle'): return f'<text x="{x:.0f}" y="{y:.0f}" font-size="{size}" fill="{fill}" font-weight="{w}" text-anchor="{a}" {F}>{escape(s)}</text>'
def center(cx,cy,s,fill,w=600):
    ls=s.split('\n'); n=max(map(len,ls)); size=60 if n<=2 else 44 if n<=3 and len(ls)==1 else 32 if n==6 and len(ls)==1 else 36 if n<=6 and len(ls)==1 else 28 if n<=7 else 25
    h=size*1.2; y=cy-(len(ls)-1)*h/2+size*.36
    return ''.join(txt(cx,y+i*h,l,size,fill,w) for i,l in enumerate(ls))
INK,GREY,LINE='#1c2430','#a3abb7','#cfd5de'
STY={'char':('#ffffff',LINE,INK),'fn':('#e6eaf0','#c3cad5','#3a4555'),'off':('#f1f3f6','#e3e7ec',GREY),'held':('#1f5fbf','#1f5fbf','#ffffff'),'act':('#dcebff','#8db8f0','#123f80')}
RED,PUR='#c2410c','#7c3aed'
SP={'\u00a0':'esp. insécable','\u202f':'esp. fine','\u2011':'tiret insécable'}
def cap(c,x,y,size,w=600,base=INK):
    ch,dead=c
    if ch in '̛̉': return txt(x,y-6,'cornu' if ch=='̛' else 'crochet',21,RED,600)+f'<circle cx="{x-48:.0f}" cy="{y-(36 if size==42 else 98):.0f}" r="8" fill="{RED}"/>'
    col=RED if dead else PUR if ch in RARE else base
    if ch in SP: return txt(x,y-8,SP[ch],19,col,600)
    if ch in "„“”‘’′″" or (dead and ch in '´`¨¸˚ˇ~^¯˘˛˙˝'):
        z=size*(1.45 if ch in "„“”‘’′″" else 1.9); up={'¸':0,'˛':0,'~':.30}.get(ch, .12 if ch in '„' else (.02 if size>45 else .22) if ch in "“”‘’′″" else .42)
        s=txt(x,y+z*up-(14 if ch=='„' else 0)-(22 if ch in '¸˛' else 0),ch,z,col,w).replace('Inter, DejaVu Sans','DejaVu Serif')
    else: s=txt(x,y,ch,size,col,w)
    if dead: s+=f'<circle cx="{x-48:.0f}" cy="{y-(36 if size==42 else 98):.0f}" r="8" fill="{RED}"/>'
    return s
def draw(fn,title,sub,legend,face):
    o=[f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{H}"><rect width="100%" height="100%" fill="#f8f9fb"/>',
       txt(MX,85,title,58,INK,700,'start'),txt(MX,142,sub,34,'#566173',400,'start')]
    for i,k in enumerate(L):
        x=k['x']-(2 if k['x']>8 else 0); x=MX+x*U; y=MY+k['y']*U; h=k.get('h',1)*U
        sty,body=face(i,x+U/2,y+h/2); f,s,_=STY[sty]
        r=U/2-8 if i in (42,43) else 18
        o.append(f'<rect x="{x+6:.0f}" y="{y+6:.0f}" width="{U-12}" height="{h-12:.0f}" rx="{r}" fill="{f}" stroke="{s}" stroke-width="3"/>'+body)
    x=MX
    for col,t,shape in legend:
        o.append((f'<circle cx="{x+14}" cy="{H-62}" r="13" fill="{col}"/>' if shape=='dot' else f'<rect x="{x}" y="{H-78}" width="32" height="32" rx="7" fill="{col}" stroke="#8d98a8" stroke-width="2"/>')+txt(x+44,H-51,t,30,'#3a4555',500,'start')); x+=44+len(t)*17+60
    assert x<W+40,(fn,x)
    open('/tmp/a.svg','w').write(''.join(o)+'</svg>')
    subprocess.run(['rsvg-convert','/tmp/a.svg','-o',IMG+'/'+fn],check=True)
def base(i,cx,cy):
    k=B[i]
    if k=='KC_TAB': return 'act',center(cx,cy,'Tab',STY['act'][2])
    if k in('BP_W','BP_PERC'):
        a,b=T[k][:2]
        return 'act',(txt(cx,cy+22,'W',64,STY['act'][2],600) if k=='BP_W' else cap(b,cx,cy-12,42,500,STY['act'][2])+cap(a,cx,cy+50,52,600,STY['act'][2]))
    if k=='KC_SPC': return 'char',center(cx,cy-20,'Espace',INK)+txt(cx,cy-62,'esp. insécable',19,'#566173',600)
    if k in('TH_NAV','TH_NUM'):
        return 'fn',center(cx,cy-22,NAME[k],STY['fn'][2])+f'<rect x="{cx-52:.0f}" y="{cy+(26 if k=="TH_NUM" else 38):.0f}" width="104" height="34" rx="17" fill="#1f5fbf"/>'+txt(cx,cy+(51 if k=='TH_NUM' else 63),'NAV' if k=='TH_NAV' else 'CHIFFRES',26 if k=='TH_NAV' else 18,'#fff',700)
    if k=='TH_MAJ': return 'act',center(cx,cy,'Maj',STY['act'][2])
    if k not in T: return ('off' if k=='XXXXXXX' else 'fn'),center(cx,cy,NAME[k],STY['fn'][2])
    a,b=T[k][:2]
    if a[0].isalpha() and b[0]==a[0].upper(): return 'char',txt(cx,cy+22,b[0],64,INK,600)
    return 'char',cap(b,cx,cy-12,42,500,'#566173')+cap(a,cx,cy+50,52,600)
def altgr(i,cx,cy):
    k=B[i]
    if k=='KC_RALT': return 'held',center(cx,cy,'AltGr','#fff')
    if k not in T and k!='KC_SPC': return 'off',center(cx,cy,NAME[k],GREY,500)
    a,b=T[k][2:]
    if not a and not b: return 'off',''
    if a and b and a[0].upper()==b[0]!=a[0] : pass
    s=''
    if b: s+=cap(b,cx,cy-12,42,500,'#566173')
    if a: s+=cap(a,cx,cy+50 if a[0]!='_' else cy+44,52,600)
    return 'char',s
def other(keys,held):
    def f(i,cx,cy):
        k=keys[i]
        if B[i] in held: return 'held',center(cx,cy,held[B[i]],'#fff')
        if k=='_______':
            kk=B[i]; t=NAME.get(kk) or (T[kk][0][0] if kk in T else '')
            return 'off',center(cx,cy,t,GREY,500)
        if k=='XXXXXXX': return 'off',''
        return 'act',center(cx,cy,NAME[k],STY['act'][2])
    return f
off=('#f1f3f6','grisée : inchangée, ou vide','sq'); held=('#1f5fbf','touche à maintenir','sq'); dead=(RED,'touche morte (accent, puis lettre)','dot')
pill=('#1f5fbf','maintenue : ouvre la couche','sq')
draw('1-bepo.png','Bépo','En bas : touche seule. En haut : avec Maj. Maj au pouce : tapée ou maintenue. Ctrl tapée seule : Échap.',[dead,pill,('#dcebff','déplacée par rapport au TypeMatrix','sq')],base)
draw('2-bepo-altgr.png','Bépo avec AltGr','En bas : AltGr. En haut : AltGr + Maj. Écarts avec le bépo : %, ≠ et µ.',[held,dead,(PUR,'saisie Unicode à activer','dot'),off],altgr)
draw('3-navigation.png','NAV : navigation et touches F','Maintenir Retour arrière (pouce gauche). La main gauche a Win, Alt, Ctrl et Maj sous les doigts.',[held,('#dcebff','touche active','sq'),off],other(N,{'TH_NAV':'NAV'}))
draw('4-reglages.png','Réglages','Maintenir Retour arrière, puis AltGr. On choisit ici la disposition réglée sur le PC.',[held,('#dcebff','touche active','sq'),off],other(G,{'TH_NAV':'NAV','KC_RALT':'RÉGL.\n(AltGr)'}))
draw('5-chiffres.png','Chiffres','Maintenir Entrée (pouce droit) : pavé numérique à gauche, ′ ″ ° ‰ à droite.',[held,('#dcebff','touche active','sq'),off],other(M,{'TH_NUM':'CHIFFRES'}))
POS=dict(zip('BP_A BP_U BP_I BP_E BP_T BP_S BP_R BP_N'.split(),'KC_A KC_S KC_D KC_F KC_J KC_K KC_L KC_SCLN'.split()))
def eg(bas,haut,special):
    def f(i,cx,cy):
        k=POS.get(E[i],E[i])
        if special and k==special: return 'held',center(cx,cy,'★' if special=='KC_O' else 'AltGr','#fff')
        if k=='KC_SPC' and bas==0: return base(i,cx,cy) if False else ('char',center(cx,cy-20,'Espace',INK)+txt(cx,cy-62,'esp. fine',19,'#566173',600))
        if k in('TH_NAV','TH_NUM','TH_MAJ'):
            if bas: return 'off',center(cx,cy,NAME[k],GREY,500)
            return base([j for j,q in enumerate(B) if q==k][0],cx,cy)
        if k not in TE: return ('off' if bas or k=='XXXXXXX' else 'fn'),center(cx,cy,NAME[k],GREY if bas else STY['fn'][2])
        a,b=TE[k][bas],TE[k][haut]
        if not a and not b: return 'off',''
        if a and b and a[0].isalpha() and b[0]==a[0].upper() and bas==0: return 'char',txt(cx,cy+22,b[0],64,INK,600)
        g=''
        if b: g+=cap(b,cx,cy-12,42,500,'#566173')
        if a: g+=cap(a,cx,cy+(44 if a[0]=='_' else 50),58 if a[0]=='★' else 52,600)
        return 'char',g
    return f
draw('11-ergol.png','Ergo-L','En bas : touche seule. En haut : avec Maj. La touche ★ ouvre les accents : la taper, puis la lettre.',[dead,pill],eg(0,1,None))
draw('12-ergol-accents.png','Ergo-L après ★','Taper ★, relâcher, puis la touche. En haut : la même avec Maj. ★ deux fois : tréma.',[('#1f5fbf','touche à taper avant','sq'),dead,(PUR,'saisie Unicode à activer','dot'),off],eg(4,5,'KC_O'))
draw('13-ergol-altgr.png','Ergo-L avec AltGr : les symboles','En bas : AltGr. En haut : AltGr + Maj.',[held,dead,(PUR,'saisie Unicode à activer','dot'),off],eg(2,3,'KC_RALT'))
