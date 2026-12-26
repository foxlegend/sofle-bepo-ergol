# SPDX-License-Identifier: GPL-2.0-or-later
# Maj du pouce : tapée, annulée, maintenue ; espace normale ou insécable
exec(open('test.py').read().split('tot=0')[0]); import subprocess
P_=lambda n:pos[B.index(n)] if n in B else pos[where[bych[n][0]][0]] if False else None
def K(n,v):
    p=pos[B.index(n)] if n in B else (where[bych[n][0]][0] if n in bych else P(n)); return 'K %d %d %d\n'%(*p,v)
t=lambda n:K(n,1)+K(n,0); W=lambda ms:'T %d\n'%ms; M='TH_MAJ'; a,b='BP_A' if 'BP_A' in B else 'a','b'
A_=t('a'); X=t('b'); SP=t('KC_SPC')
cas=[('tapée, a b',t(M)+A_+X,t(M),1,0),]
def rap(s,h,d,exe='./t'):
    o=subprocess.run([exe],input='H %d\nD %d\nN 1\n#x\n'%(h,d)+s,capture_output=True,text=True); assert not o.returncode,o.stderr[-500:]
    return [tuple(int(x) for x in l.split()[1:]) for l in o.stdout.split('#x')[-1].strip().splitlines()]
def maj(rs): # un rapport avec une touche : Maj présente ?
    return [bool(r[0]&0x22) for r,q in zip(rs[0:],[()]+rs) if len(r)>1 and len(r)>len(q)]
sc={'tapée, a, b':(t(M)+A_+X,[1,0]),'2 appuis rapides, a':(t(M)+t(M)+A_,[0]),'2 appuis lents, a':(t(M)+W(600)+t(M)+A_,[0]),'3 appuis rapides, a, b':(t(M)*3+A_+X,[1,0]),'4 appuis, a':(t(M)*4+A_,[0]),
 'maintenue a b, relâchée, a':(K(M,1)+W(250)+A_+X+K(M,0)+A_,[1,1,0]),'maintenue tout de suite, a':(K(M,1)+A_+K(M,0)+X,[1,0]),'annulée, puis tapée, a':(t(M)+t(M)+W(400)+t(M)+A_,[1]),'annulée, puis maintenue, a, b':(t(M)+t(M)+W(400)+K(M,1)+W(250)+A_+K(M,0)+X,[1,0]),
 'tapée, 2,2 s, a':(t(M)+W(2200)+A_,[0]),'tapée, espace, a':(t(M)+SP+A_,[0,0]),'Maj auriculaire maintenue, a':(K('KC_LSFT',1)+A_+K('KC_LSFT',0)+X,[1,0])}
bad=[];n=0
for exe in('./t','./th'):
  for h in(0,1,2):
    for d in(0,1):
        for k,(s,att) in sc.items():
            r=rap(s,h,d,exe); n+=1; g=maj(r)
            if g!=[bool(x) for x in att] or r[-1]!=(0,): bad.append((exe,h,d,k,g,r))
        # espaces : tapée -> 44 sans Maj ; maintenue -> pas une espace simple
        r=rap(t(M)+SP,h,d,exe); n+=1
        if (0,44) not in r or any(len(x)>1 and x!=(0,44) for x in r): bad.append((exe,h,d,'espace après Maj tapée',r))
        r=rap(K(M,1)+W(250)+SP+K(M,0),h,d,exe); n+=1
        if (0,44) in r or r[-1]!=(0,): bad.append((exe,h,d,'espace, Maj maintenue',r))
print(n,'cas, écarts',len(bad)); [print(x) for x in bad[:12]]
