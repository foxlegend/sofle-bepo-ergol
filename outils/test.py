# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
from sim import *
import subprocess
# position de chaque touche dans la vraie keymap (couche 0 + couche nav pour % et ê)
km=open(KM+'/keymap.c').read()
kb=open('kb.h').read()
import re
rows=re.findall(r'\{([^{}]*)\}',kb.split('{',1)[1])
pos={}
for r,row in enumerate(rows):
    for c,k in enumerate(row.replace('\\','').split(',')):
        if k.strip().startswith('k'): pos[int(k.strip()[1:])]=(r,c)
def layer(n):
    body=km.split('['+n+'] = LAYOUT(')[1].split('\n)')[0]
    body=re.sub(r'//.*','',body)
    body=body.replace('LAYOUT(','');ks=re.findall(r'[\w]+(?:\([\w()]*\))?',body); assert len(ks)==60,(n,len(ks)); return ks
B=[re.sub('^RP_','BP_',k) for k in layer('_BEPO')];N=layer('_NAV');M=layer('_NUM');E_=[re.sub('^RP_','BP_',k) for k in layer('_ERGOL')];layer('_REGL')
bp={}
for l in open(Q+'keymap_extras/keymap_bepo.h'):
    m=re.match(r'#define (BP_\w+)\s+(KC_\w+)\s',l)
    if m: bp[m[1]]=kcs[m[2]] if m[2] in kcs else None
kcal=dict(re.findall(r'^\s+(KC_\w+)\s+= (KC_\w+),',src,re.M))
for l in open(Q+'keymap_extras/keymap_bepo.h'):
    m=re.match(r'#define (BP_\w+)\s+(KC_\w+)\s',l)
    if m: bp[m[1]]=kcs.get(m[2]) or kcs[kcal[m[2]]]
bp['KC_SPC']=kcs['KC_SPACE']
where={}
for i,k in enumerate(B):
    if k in bp: where.setdefault(bp[k],(pos[i],False))
for i,k in enumerate(N):
    if k=='CH_ECIR': where.setdefault(bp['BP_ECIR'],(pos[i],True))
    if k in bp: where.setdefault(bp[k],(pos[i],True))
E,PC_=kcs['KC_MINUS'],kcs['KC_EQUAL']; bepo[E]=['=','°','%','≠']; bepo.pop(PC_); where.pop(PC_,None)
assert set(where)==set(bepo),set(bepo)-set(where)
P=lambda k:pos[B.index({'KC_ESC':'CTL_ESC','KC_LCTL':'CTL_ESC'}.get(k,k))]
SH,AG,NAV,CT,AL,GU=P('KC_LSFT'),P('KC_RALT'),P('TH_NAV'),P('KC_LCTL'),P('KC_LALT'),P('KC_LGUI')
d=lambda p:'K %d %d 1\n'%p+('T 250\n' if p==pos[B.index('TH_NAV')] else '')
u=lambda p:'K %d %d 0\n'%p
def key(kc,lv=0,mods=()):
    p,nav=where[kc]; m=list(mods)+([SH] if lv&1 else [])+([AG] if lv&2 else [])+([NAV] if nav else [])
    return ''.join(map(d,m))+d(p)+u(p)+''.join(map(u,reversed(m)))
bych={}
for kc,l in bepo.items():
    for lv,c in enumerate(l):
        if c and len(c)==1: bych.setdefault(c,(kc,lv))
        elif c and c not in bych: bych[c]=(kc,lv)
def typ(c): return key(*bych[c])
tot=0
in1252=lambda c: (lambda:(c.encode('cp1252'),True)[1])() if not _bad(c) else False
def _bad(c):
    try:c.encode('cp1252');return False
    except: return True
for hn,(h,T) in {'US':(0,US),'AZERTY':(1,FR)}.items():
  for winc in (0,1):
   for num in (1,0):
    s='H %d\nW %d\nN %d\n'%(h,winc,num);exp={}
    for kc,l in bepo.items():
        for lv,c in enumerate(l):
            if not c or len(c)>1 or (kc==100 and lv==2): continue
            s+='#%d/%d\n'%(kc,lv)+key(kc,lv)
            exp['%d/%d'%(kc,lv)]=c if (not _bad(c) or winc) else (' '.replace(' ','\u00a0') if c=='\u202f' else '')
    r=play(s,T,winc,bool(num));bad=[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3] or r[k][4]]
    print(hn,'wincompose' if winc else '-','num',num,len(exp),'caracteres, ecarts:',bad); tot+=len(exp)
    if not winc: print('   sans sortie :',''.join(v for v in [bepo[int(k.split('/')[0])][int(k.split('/')[1])] for k in exp if exp[k]=='']))
  # touches mortes + lettres
  dm={'dead_circumflex':'\u0302','dead_acute':'\u0301','dead_grave':'\u0300','dead_diaeresis':'\u0308','dead_tilde':'\u0303','dead_cedilla':'\u0327','dead_abovering':'\u030a','dead_caron':'\u030c'}
  s='H %d\nW 0\nN 1\n'%h;exp={}
  for n,cb in dm.items():
    for b in 'aeiouyncszAEIOUYNCSZ':
        x=unicodedata.normalize('NFC',b+cb)
        if len(x)==1 and not _bad(x): s+='#%s+%s\n'%(n,b)+typ(n)+typ(b);exp['%s+%s'%(n,b)]=x
  for n,c in (('dead_circumflex','^'),('dead_grave','`'),('dead_tilde','~'),('dead_diaeresis','¨'),('dead_acute','´')):
    s+='#%s sp\n'%n+typ(n)+typ(' ');exp[n+' sp']=c
  s+='#stroke\n'+typ('dead_stroke')+typ('o')+typ('dead_stroke')+typ('O');exp['stroke']='øØ'
  s+='#annule\n'+typ('dead_circumflex')+d(P('KC_ESC'))+u(P('KC_ESC'))+typ('e');exp['annule']='e'
  r=play(s,T);print(hn,len(exp),'accents, ecarts:',[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3]])
  # texte réel, avec frappe chevauchée (touche suivante enfoncée avant relâchement)
  txt="Dès Noël, où un zéphyr haï me vêt de glaçons würmiens, je dîne d’exquis rôtis de bœuf au kir, à l’aÿ d’âge mûr, & cætera ! ÀÉÈÇÊ « 12 345,67 € » [a] {b} if (x != y && z >= 0) { s = \"C:\\\\tmp\" + 'q'; } ~/.bashrc | grep -v '#' > out_2 ; a@b.fr 100 % … — `ls` $HOME * ^ ? éé êê ''"
  def seq(c):
    if c in bych and c!='ê' and c!='Ê': return [bych[c]]
    n=unicodedata.normalize('NFD',c); inv={v:k for k,v in dm.items()}
    return [bych[inv[n[1]]],bych[n[0]]]
  ks=[k for c in txt for k in seq(c)]
  s='H %d\nN 1\n#t\n'%h; pend=''
  for kc,lv in ks:
    p,nav=where[kc]; m=([SH] if lv&1 else [])+([AG] if lv&2 else [])+([NAV] if nav else [])
    if m or nav: s+=pend+key(kc,lv);pend=''
    elif pend==u(p): s+=pend+d(p);pend=u(p)
    else: s+=d(p)+pend;pend=u(p)
  r=play(s+pend,T);print(hn,'texte roulé:',r['t'][0]==txt);
  if r['t'][0]!=txt: print(r['t'][0])
  assert not r['t'][2] and not r['t'][3]
  # raccourcis
  C=lambda c,m=(CT,):key(*bych[c],mods=m)
  s='H %d\n'%h
  tests=[('Ctrl+c',C('c')),('Ctrl+a',C('a')),('Ctrl+z',C('z')),('Ctrl+w',C('w')),('Ctrl+m',C('m')),('Ctrl+Maj+t',C('T')),('Ctrl+plus',C('+')),('Ctrl+moins',C('-')),('Ctrl+/',C('/')),('Ctrl+touche1',key(bych['"'][0],0,(CT,))),('Ctrl+Maj+touche1',key(bych['"'][0],1,(CT,))),('Win+touche2',key(bych['«'][0],0,(GU,))),('Alt+f',C('f',(AL,))),('Ctrl+é',C('é')),('Ctrl+.',C('.')),('Win+Maj+s',key(*bych['S'],mods=(GU,)))]
  for n,x in tests: s+='#%s\n'%n+x
  i=N.index('CT_C'); s+='#nav C(BP_C)\n'+d(NAV)+d(pos[i])+u(pos[i])+u(NAV)
  r=play(s,T)
  for n,v in r.items(): print('  ',n,'->',v[1],repr(v[0]))
  # verr maj + changement
  s='H %d\nN 1\n#caps\n'%h+d(NAV)+d(pos[N.index('KC_CAPS')])+u(pos[N.index('KC_CAPS')])+u(NAV)+''.join(typ(c) for c in 'aéœ"')+typ('A')+typ('+')+typ(',')
  r=play(s,T);print(hn,'caps:',r['caps'][0])
  # répétition : la lettre reste enfoncée
  s='H %d\n#h\n'%h+d(where[bych['e'][0]][0]); r=play(s,T); print(hn,'e maintenu ->',r['h'][3])
# mode bépo natif : sorties brutes
r=run('H 2\n#x\n'+typ('œ')+typ('é')); print('BP brut:',r.split('#x')[1].split('\n'))
