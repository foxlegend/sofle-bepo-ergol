# SPDX-License-Identifier: GPL-2.0-or-later
import sys,re
sys.argv
src=open('test.py').read().split('tot=0')[0]
exec(src)
import sim
BIN='./t'
def run(s): return subprocess.run([BIN],input=s,capture_output=True,text=True,check=True).stdout
sim.run=run
K=lambda p,v:'K %d %d %d\n'%(*p,v)
D=lambda n:K(where[bych[n][0]][0] if n in bych else P(n),1)
Up=lambda n:K(where[bych[n][0]][0] if n in bych else P(n),0)
t=lambda n:D(n)+Up(n)
W='T 300\n'
MJ,NV,NM='TH_MAJ','TH_NAV','TH_NUM'
def go(title,cases):
  for h,T in ((0,US),(1,FR)):
    s='H %d\nN 1\n'%h
    for n,(x,_) in cases.items(): s+='#%s\n'%n+x+W+W*8
    r=play(s,T); bad=[]
    for n,(_,e) in cases.items():
        got=r[n][0] if isinstance(e,str) else [(m,c) for m,k,c in r[n][1]]
        if got!=e or r[n][2] or r[n][3]: bad.append((n,e,r[n]))
    print(title,'US' if h==0 else 'FR',len(cases),'cas, ecarts:',bad)
num={'7':'é','8':'p','9':'o','4':'u','5':'i','6':'e','1':'y','2':'x','3':'.','0':NV,'+':'b','-':'a','*':'à','/':'è','%':'KC_LSFT','€':'CTL_ESC','=':MJ,'.':'k',',':','}
go('pouces',{
 'maj tapee puis a a':(t(MJ)+t('a')+t('a'),'Aa'),
 'maj tapee puis é':(t(MJ)+t('é')+t('é'),'Éé'),
 'maj maintenue':(D(MJ)+t('a')+t('b')+Up(MJ)+t('c'),'ABc'),
 'maj roulee':(D(MJ)+D('e')+Up(MJ)+Up('e')+t('e'),'Ee'),
 '^ maj e':(t('dead_circumflex')+t(MJ)+t('e')+t('e'),'Êe'),
 'maj 1':(t(MJ)+t('"'),'1'),
 'maj oubliee':(t(MJ)+W*8+t('e'),'e'),
 'entree tapee':(t('a')+t(NM)+t('b'),'a\nb'),
 'chiffres maintenu':(D(NM)+W+''.join(t(v) for v in num.values())+Up(NM),''.join(num)),
 'chiffres rapide':(D(NM)+t('é')+t('u')+Up(NM)+t('e'),'74e'),
 'entree puis chiffre':(t(NM)+D(NM)+W+t('é')+Up(NM),'\n7'),
 '% altgr =':(D('KC_RALT')+t('=')+Up('KC_RALT')+t('='),'%='),
 'w':(t('w')+t(MJ)+t('w'),'wW'),
 'altgr':(D('KC_RALT')+t('o')+Up('KC_RALT')+t('o'),'œo'),
})
go('raccourcis',{'ctrl roule':(D('CTL_ESC')+D('c')+Up('CTL_ESC')+Up('c'),[(1,'c')]),'ctrl meme main':(D('CTL_ESC')+t('a')+Up('CTL_ESC'),[(1,'a')]),'ctrl pouce + c':(D('KC_LCTL')+t('c')+Up('KC_LCTL'),[(1,'c')]),'alt droite + tab':(D(('x'))+Up('x'),[]) if 0 else (D('CTL_ESC')+t('w')+Up('CTL_ESC'),[(1,'w')]),'nav ctrl+z':(D(NV)+t('à')+Up(NV),[(1,'z')]),'ctrl droit + a':(D('KC_RCTL')+t('a')+Up('KC_RCTL'),[(16,'a')])})
print('repetition | puis nav apres 150 ms :',run('#x\n'+t(NV)+D(NV)+W+Up(NV)+W+'#y\n'+t(NV)+'T 150\n'+D(NV)+W+t('t')+Up(NV)).replace('\n',' | '), 'attendu',kcs['KC_BACKSPACE'],kcs[kcal['KC_LEFT']] if 'KC_LEFT' in kcal else kcs['KC_LEFT'])
BIN='./th'
def roll(txt):
    s='';ks=list(txt)
    for i,c in enumerate(ks):
        s+=(D(c) if i==0 else '')+(D(ks[i+1]) if i+1<len(ks) else '')+Up(c)
    return s
go('mods repos',{
 'mot roule':(roll('est'),'est'),'mot roule 2':(roll('aurait'),'aurait'),'phrase':(roll('une'),'une'),
 'tapees':(''.join(t(c) for c in 'aujourd'),'aujourd'),
 'e+t maintenu (maj droite)':(D('t')+W+t('e')+Up('t'),'E'),
 'maj e + n':(D('e')+W+t('n')+Up('e'),'N'),
 'meme main rapide':(D('e')+D('a')+Up('a')+Up('e'),'ea'),
 'maj pouce + e':(t(MJ)+t('e')+t('e'),'Ee'),
})
go('mods repos rac.',{'ctrl meme main':(D('CTL_ESC')+t('a')+Up('CTL_ESC'),[(1,'a')]),'ctrl i + c':(D('i')+W+t('c')+Up('i'),[(1,'c')]),'ctrl s + a':(D('s')+W+t('a')+Up('s'),[(16,'a')]),'ctrl i + v bref':(D('i')+t('v')+Up('i'),[(1,'v')])})

print('echap tapee:',run('#\n'+t('CTL_ESC')+W).split(),kcs['KC_ESCAPE'])

i=len(B)-2; print('alt pouce droit + tab:',run('#\n'+K(pos[i],1)+t('KC_TAB')+K(pos[i],0)).split(),kcs['KC_TAB'])
print('PC bepo, AltGr+= :',run('H 2\n#\n'+D('KC_RALT')+D('=')+Up('=')+Up('KC_RALT')).split('#')[1].split('\n'),kcs['KC_EQUAL'])
