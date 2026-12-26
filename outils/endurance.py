# SPDX-License-Identifier: GPL-2.0-or-later
from oled2 import *
import subprocess,random,time
random.seed(4)
def reg(nom): # touche de la couche réglages
    R=layer('_REGL'); p=pos[R.index(nom)]
    return D(NV)+'T 300\n'+D('KC_RALT')+'T 60\n'+'K %d %d 1\nK %d %d 0\n'%(*p,*p)+Up('KC_RALT')+Up(NV)+'T 300\n'
allp=[p for p in pos.values()]
for dispo in ('BH_BEPO','BH_ERGOL'):
    for h in ('BH_US','BH_FR','BH_OS'):
        s=reg(dispo)+reg(h)
        for dec in range(4):
            # frappe au hasard sur TOUTES les touches, appuis longs, courts et mêlés (sauf mode flash)
            bas=set(); 
            for _ in range(700):
                p=random.choice(allp)
                if p in bas: s+='K %d %d 0\n'%p; bas.discard(p)
                elif p!=pos[0]: s+='K %d %d 1\n'%p; bas.add(p)
                if len(bas)>5: q=random.choice(sorted(bas)); s+='K %d %d 0\n'%q; bas.discard(q)
                if random.random()<.15: s+='T %d\n'%random.choice((60,250,900))
            for p in sorted(bas): s+='K %d %d 0\n'%p
            s+='T 2500\n'+reg('BH_DECOR')
        t0=time.time()
        for e in ({},{'DROITE':'1'}):
            r=subprocess.run(['./vis'],input=s+'S a\n',capture_output=True,text=True,env={**os.environ,**e},timeout=50); assert r.returncode==0,r.stderr[-800:]
        r=subprocess.run(['./t'],input=re.sub(r'[S].*\n','',s),capture_output=True,text=True,timeout=50); assert r.returncode==0,r.stderr[-800:]
        fin=[l for l in r.stdout.splitlines() if l[0]=='R'][-1]
        print(dispo,h,'ok, rien ne reste enfoncé :',fin=='R 0','%.1fs'%(time.time()-t0))
