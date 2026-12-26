# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import json,re,sys
src_=open('test.py').read().split('tot=0')[0]; exec(src_)
# référence : xkb fr(ergol), indépendante du fichier .toml utilisé pour écrire la table
KS=dict({k:v for k,v in names.items() if not k.startswith('dead')},EuroSign='€',cent='¢',notequal='≠',lessthanequal='≤',greaterthanequal='≥',mu='µ',eacute='é',acircumflex='â',Acircumflex='Â',ocircumflex='ô',Ocircumflex='Ô',ucircumflex='û',Ucircumflex='Û',icircumflex='î',Icircumflex='Î',idiaeresis='ï',Idiaeresis='Ï',ntilde='ñ',Ntilde='Ñ',onesuperior='¹',twosuperior='²',threesuperior='³',asciitilde='~')
blk=open('/usr/share/X11/xkb/symbols/fr').read().split('xkb_symbols "ergol" {')[1].split('\n};')[0]
SUP={'dead_circumflex','dead_acute','dead_grave','dead_diaeresis','dead_tilde','dead_cedilla','dead_abovering','dead_caron','dead_stroke','dead_macron','dead_breve','dead_ogonek','dead_abovedot','dead_doubleacute','dead_belowcomma','dead_greek','dead_currency'}
ref={};ign=set()
xk2=dict(xk,AE11='KC_MINUS',AE12='KC_EQUAL')
for m in re.finditer(r'key <(\w+)>\s*\{\[([^\]]*)\]\}',blk):
    if m[1] not in xk2: continue
    o=[]
    for x in [y.strip() for y in m[2].split(',')]:
        if len(x)==1:o.append(x)
        elif x=='VoidSymbol':o.append(None)
        elif re.match(r'U[0-9A-F]{4}$',x):o.append(chr(int(x[1:],16)))
        elif x=='ISO_Level5_Latch':o.append('1DK')
        elif x in KS:o.append(KS[x])
        elif x in SUP:o.append(x)
        elif x.startswith('dead'):o.append(None);ign.add(x)
        else: raise SystemExit(x)
    ref[kcs[xk2[m[1]]]]=o
print(len(ref),'touches ; touches mortes non gérées :',sorted(ign))
al={'KC_GRV':'KC_GRAVE','KC_MINS':'KC_MINUS','KC_EQL':'KC_EQUAL','KC_QUOT':'KC_QUOTE','KC_BSLS':'KC_BACKSLASH','KC_COMM':'KC_COMMA','KC_SLSH':'KC_SLASH','KC_SPC':'KC_SPACE','KC_LBRC':'KC_LEFT_BRACKET','KC_RBRC':'KC_RIGHT_BRACKET','KC_SCLN':'KC_SEMICOLON','KC_DOT':'KC_DOT'}
w2={}
for i,k in enumerate(E_):
    v=bp.get(k) or kcs.get(al.get(k,k))
    if v in ref: w2[v]=pos[i]
print('touches Ergo-L absentes de la couche de base :',[ref[k][:2] for k in ref if k not in w2])
SH,AG=pos[E_.index('KC_LSFT')],pos[E_.index('KC_RALT')]
DK=[k for k in ref if ref[k][0]=='1DK'][0]
def e(kc,lv,mods=()):
    m=list(mods)+([SH] if lv&1 else [])+([AG] if lv in(2,3) else [])
    pre=d(w2[DK])+u(w2[DK]) if lv>=4 else ''
    return pre+''.join(map(d,m))+d(w2[kc])+u(w2[kc])+''.join(map(u,reversed(m)))
# hôte bépo réel
BPt={}
Rb={}
blk2=open('/usr/share/X11/xkb/symbols/fr').read()
bepo[kcs['KC_MINUS']]=['=','°','≠','′']; bepo[kcs['KC_EQUAL']]=['%','`','‰','″']
dn={'dead_circumflex':'^','dead_acute':"'",'dead_grave':'`','dead_diaeresis':'¨','dead_tilde':'~'}
for kc,l in bepo.items():
    for lv,c in enumerate(l):
        if c and len(c)==1: BPt[kc,bool(lv&1),bool(lv&2)]=(c,False)
        elif c in dn: BPt[kc,bool(lv&1),bool(lv&2)]=(dn[c],True)
H={'US':(0,US),'AZERTY':(1,FR),'BEPO':(2,BPt)}
chars={}
for kc,l in ref.items():
    if kc not in w2: continue
    for lv,c in enumerate(l):
        if c and c not in chars: chars[c]=(kc,lv)
ini='N 1\n'
def ergol_on(): return 'E\n'
total=0
for hn,(h,T) in H.items():
    for winc in (0,1,2):
        s='H %d\nD 1\nW %d\nN 1\n'%(h,winc);exp={}
        direct={v[0] for v in T.values() if not v[1]}
        for kc,l in ref.items():
            if kc not in w2: continue
            for lv,c in enumerate(l):
                if not c or len(c)>1: continue
                k='%d/%d'%(kc,lv); s+='#%s\n'%k+e(kc,lv)
                ok=not _bad(c) if False else None
                try: c.encode('cp1252'); r1=True
                except: r1=False
                exp[k]=c if (r1 or winc or c in direct) else {'\u202f':'\u00a0','‑':'-'}.get(c,'')
        r=play(s,T,winc); bad=[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3] or r[k][4]]
        print(hn,('sans','WinCompose','code Windows')[winc],len(exp),'caractères, écarts :',bad); total+=len(exp)
        if not winc: print('   sans sortie :',''.join(sorted({ref[int(k.split('/')[0])][int(k.split('/')[1])] for k in exp if exp[k]==''})))
    # toutes les touches mortes, avec toutes les lettres accessibles
    DD={'dead_circumflex':'\u0302','dead_acute':'\u0301','dead_grave':'\u0300','dead_tilde':'\u0303','dead_diaeresis':'\u0308','dead_abovering':'\u030a','dead_cedilla':'\u0327','dead_caron':'\u030c'}
    import gen_mortes as GM
    def cp1252(x):
        try: x.encode('cp1252'); return True
        except: return False
    for winc in (0,1,2):
        s='H %d\nD 1\nW %d\nN 1\n'%(h,winc);exp={};hors=set()
        for (k_,nom) in GM.ORD:
            n='dead_'+nom
            if n not in chars: hors.add(nom); continue
            prs,esp,soi=GM.P[k_]
            for b_,x in prs+[(' ',esp),(None,soi)]:
                if b_ is None: seq_=e(*chars[n])*2
                elif b_==' ': seq_=e(*chars[n])+e(kcs['KC_SPACE'],0)
                elif b_ not in chars: continue
                else: seq_=e(*chars[n])+e(*chars[b_])
                kk='%s+%s'%(nom,'esp' if b_==' ' else b_); s+='#%s\n'%kk+seq_
                exp[kk]=x if winc or cp1252(x) or x in direct else ''
        r=play(s,T,winc); bad=[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3] or r[k][4]]
        print(hn,('sans','WinCompose','code Windows')[winc],len(exp),'accents, écarts :',bad[:6],len(bad),'; hors Ergo-L :',hors)
    s='H %d\nD 1\nW 0\nN 1\n'%h;exp={}
    sans=lambda c:e(*chars[c])
    for t_,q,x in (('1dk seul puis lettre sans',e(DK,0)+sans('w')+sans('w'),'ww'),('1dk echap',e(DK,0)+d(P('KC_ESC'))+u(P('KC_ESC'))+'T 300\n'+sans('e'),'e'),('1dk espace',e(DK,0)+e(kcs['KC_SPACE'],0),'’'),('1dk maj pouce e',e(DK,0)+d(P('TH_MAJ'))+u(P('TH_MAJ'))+sans('e')+sans('e'),'Èe'),('caps',d(NAV)+d(pos[N.index('KC_CAPS')])+u(pos[N.index('KC_CAPS')])+u(NAV)+sans('a')+sans('é')+sans('1')+sans(','),'AÉ1,')):
        s+='#%s\n'%t_+q; exp[t_]=x
    r=play(s,T);print(hn,len(exp),'cas particuliers, écarts :',[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3]])
    # couches communes en Ergo-L
    s='H %d\nD 1\nN 1\n#num\n'%h+d(P('TH_NUM'))+'T 250\n'+''.join(d(p)+u(p) for p in [pos[M.index('CH_'+x)] for x in '7 8 9 4 5 6 1 2 3 0 PLUS MINS ASTR SLSH COMM DOT EQL PERC EURO'.split()])+u(P('TH_NUM'))
    for c in 'ZXCV': i=N.index('CT_'+c); s+='#ct%s\n'%c+d(NAV)+d(pos[i])+u(pos[i])+u(NAV)
    ct=pos[E_.index('CTL_ESC')]; gu=pos[E_.index('KC_LGUI')]
    for n,q in (('ctrl c',e(*chars['c'],mods=(ct,))),('ctrl maj t',e(*chars['T'],mods=(ct,))),('ctrl 1',e(*chars['1'],mods=(ct,))),('win 2',e(*chars['2'],mods=(gu,))),('ctrl /',e(*chars['/'],mods=(ct,))),('ctrl -',e(*chars['-'],mods=(ct,))),('ctrl =',e(*chars['='],mods=(ct,)))): s+='#%s\n'%n+q
    r=play(s,T); print('  ',repr(r['num'][0]),r['num'][0]=='7894561230+-*/,.=%€',{k:v[1] for k,v in r.items() if k!='num'})
# longs textes
import glob
txt=''
for f in glob.glob(SRC+'/ergol/corpus/**/*.txt',recursive=True)[:3]: txt+=open(f,errors='ignore').read()[:4000]
txt+="Dès Noël, où un zéphyr haï me vêt de glaçons würmiens, je dîne d’exquis rôtis de bœuf au kir, à l’aÿ d’âge mûr, & cætera ! « 12 345,67 € » [a] {b} if (x != y && z >= 0) { s = \"C:\\tmp\" + 'q'; } ~/.bashrc | grep -v '#' > out_2 ; `ls` $HOME * ^ ? … — – 100 %"
inv={v:k for k,v in dict(DD).items()}
def suite(c):
    if c in chars: return [chars[c]]
    n=unicodedata.normalize('NFD',c)
    if len(n)==2 and n[1] in inv and n[0] in chars: return [chars[inv[n[1]]],chars[n[0]]]
    return None
txt=''.join(c for c in txt if c==' ' or suite(c)); chars[' ']=(kcs['KC_SPACE'],0)
def imp(c):
    try:c.encode('cp1252');return True
    except:return False
txt=''.join(c for c in txt if imp(c))
for hn,(h,T) in H.items():
    s='H %d\nD 1\nN 1\n#t\n'%h; pend=''
    for c in txt:
        for kc,lv in suite(c):
            if lv: s+=pend+e(kc,lv);pend=''
            else: s+=d(w2[kc])+(pend if pend!=u(w2[kc]) else '');  s=s if pend!=u(w2[kc]) else s[:-len(d(w2[kc]))]+pend+d(w2[kc]); pend=u(w2[kc])
    r=play(s+pend,T)['t'][0]; print(hn,'texte de',len(txt),'caractères, frappe roulée :',r==txt)
    if r!=txt:
        i=next(i for i in range(len(txt)) if r[i:i+1]!=txt[i]); print(repr(txt[i-20:i+20]),repr(r[i-20:i+20]))
