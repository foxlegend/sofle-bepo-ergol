# SPDX-License-Identifier: GPL-2.0-or-later
import scenes as Z,subprocess,os
D,Up,P=Z.D,Z.Up,Z.pos
K=lambda i:'K %d %d 1\n'%tuple(P[i])+'K %d %d 0\n'%tuple(P[i])
R=Z.layer('_REGL')
def reg(i): return D(Z.NV)+'T 400\n'+D('KC_RALT')+K(i)+Up('KC_RALT')+Up(Z.NV)
def run(sc,**e):
    p=subprocess.run(['./vis'],input=sc,capture_output=True,text=True,env={**os.environ,**e}); assert p.returncode==0,p.stderr[-800:]
    return [l for l in p.stdout.splitlines()]
S='T 40\nS x\n'
leds=lambda o:[l for l in o if l[0]=='S']; scr=lambda o:[l for l in o if l[0]=='O']
n=lambda o:len(set(leds(o)))
a=reg(R.index('BH_AIDE'))
print('branchement, maître : LED fixes',n(run(S*60))==1)
print('branchement, esclave qui reçoit Ergo-L : LED fixes',n(run('S x\nR 1\n'+S*60,ESCLAVE='1')[2:])==1)
o=leds(run('R 0\nT 200\nS x\nR 1\n'+S*60,ESCLAVE='1')); print('esclave, changement : vague puis repos',len(set(o))>10,len(set(o[-25:]))==1)
o=leds(run('T 200\n'+a+'S x\n'+reg(2)+S*60)); ch=[x!=o[-1] for x in o[1:]]
print("aide coupée : vague visible",any(ch))
o=run('T 200\n'+(reg(2)+reg(1))*30+S*60); print('30 allers-retours rapides puis repos',len(set(leds(o)[-20:]))==1)
o=run('T 200\n'+reg(1)+S*50); print('même disposition rechoisie : pas de vague',n(o)==1)
b='T 400\n'+reg(2); 
print('aide NAV demandée pendant la vague : visible',scr(run(b+D(Z.NV)+'T 500\nS x\n'))[0].split()[1:]!=scr(run(b+'T 500\nS x\n'))[0].split()[1:])
# passage de l'horloge 32 bits / longue durée : la vague ne revient pas
o=leds(run(b+'T 60000\n'+S*30)); print('plus rien ensuite',len(set(o))==1)
