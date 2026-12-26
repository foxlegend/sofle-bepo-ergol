# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import json,glob,math,re,sys
from collections import Counter
src=open('draw.py').read().split("NAME={")[0].split("RARE=")[0]; exec(src)
# place -> (main, doigt, colonne, rangée, x, y)
pos=[]
for k in L:
    r,c=k['matrix']; m=0 if r<5 else 1; pos.append((m,({5:0,4:0,3:1,2:2,1:3,0:3}[c] if r%5<4 else 4),c,r%5,k['x'],k['y']))
HOME={(p[0],p[1]):p for p in pos if p[3]==2 and p[2] in(1,2,3,4)}
SP=55
comb={'^':'âêîôûÂÊÎÔÛ','¨':'äëïöüÿÄËÏÖÜ','´':'áíóúÁÉÍÓÚ','`':'ìòÌÒ','~':'ãõÃÕ'}
base=dict(zip('âêîôûäëïöüÿáíóúéìòãõ','aeiouaeiouyaioueioao'))
def carte(noms,tab,dk):
    M={}
    def put(c,seq):
        s=[x for x in seq]
        cost=sum(1+.6*bool(lv)+(.35*math.dist(pos[i][4:],HOME[pos[i][0],pos[i][1]][4:]) if pos[i][1]<4 else 0) for i,lv in s)
        if c not in M or cost<M[c][0]: M[c]=(cost,s)
    star=None; mort={}
    for i,n in enumerate(noms):
        t=tab.get(n)
        if not t: continue
        for lv,x in enumerate(t[:4]):
            if x and x[1]: mort.setdefault(x[0],(i,lv))
            elif x: put(x[0],[(i,lv)])
        if t[0]==('★',1): star=i
    if star is not None:
        for i,n in enumerate(noms):
            t=tab.get(n)
            if t:
                for lv in(4,5):
                    if t[lv] and not t[lv][1]: put(t[lv][0],[(star,0),(i,lv-4)])
                    if t[lv] and t[lv][1] and t[lv][0] not in mort: mort[t[lv][0]]=None
    for d,cs in comb.items():
        if mort.get(d):
            for c in cs:
                b=base[c.lower()]; b=b.upper() if c.isupper() else b
                if b in M: put(c,[mort[d]]+M[b][1])
    return {c:s for c,(k,s) in M.items()}
names_e=[ {'BP_A':'KC_A','BP_U':'KC_S','BP_I':'KC_D','BP_E':'KC_F','BP_T':'KC_J','BP_S':'KC_K','BP_R':'KC_L','BP_N':'KC_SCLN'}.get(n,n) for n in E]
Mb=carte(B,T,False)
Me=carte(names_e,TE,True)
# é d'Ergo-L : ★ + S etc. sont dans la table ; ë ï ü : ★★ + lettre
star=[i for i,n in enumerate(names_e) if TE.get(n) and TE[n][0]==('★',1)][0]
for c in 'ëïüöäÿËÏ':
    if c not in Me: Me[c]=[(star,0),(star,0)]+Me[base[c.lower()].upper() if c.isupper() else base[c.lower()]]
def lire(paths):
    t=''
    for p in paths:
        s=open(p,errors='ignore').read(); t+=s+'\n'
    return t
Rr=SRC+'/'
code=[*glob.glob(Rr+'kalamine/kalamine/*.py'),*glob.glob(Rr+'ergol/code/[cdklsx]*.js'),*glob.glob(Rr+'qmk_firmware/quantum/*.c'),*glob.glob(Rr+'qmk_firmware/lib/python/qmk/*.py')]
code=[p for p in code if 'purify' not in p]
txt={'fr':lire([Rr+'ergol/corpus/fr.txt']).replace('’',"'"),'en':lire([Rr+'ergol/corpus/en.txt']).replace('’',"'").replace('“','"').replace('”','"'),
 'code':re.sub(r'(?m)^[ \t]+','',re.sub(r'/\*.*?\*/','',lire(code),flags=re.S))}
def mesure(t,M):
    seq=[];nb=0;manq=Counter()
    for c in t:
        if c in ' \t\n': seq.append(None); continue
        if c not in M: manq[c]+=1; seq.append(None); continue
        nb+=1; seq+= [(i,lv) for i,lv in M[c]]
    pr=[x for x in seq if x]; n=len(pr); r={}
    P=lambda x:pos[x[0]]
    r['frappes par caractère']=n/nb
    r['avec modificateur']=sum(lv>0 for _,lv in pr)/n
    f=Counter((P(x)[0],P(x)[1]) for x in pr); r['doigts']=[f[0,d]/n for d in range(4)]+[f[1,d]/n for d in(3,2,1,0)]
    r['repos']=sum(P(x)[3]==2 and P(x)[2] in(1,2,3,4) for x in pr)/n
    r['colonne du bord']=sum(P(x)[2]==5 for x in pr)/n
    r['colonne centrale']=sum(P(x)[2]==0 for x in pr)/n
    r['éloignement']=sum(math.dist(P(x)[4:],HOME[P(x)[0],P(x)[1]][4:]) for x in pr if P(x)[1]<4)/n
    bi=Counter((a[0],b[0]) for a,b in zip(seq,seq[1:]) if a and b); N=sum(bi.values()); S=Counter(); top=Counter()
    for (a,b),k in bi.items():
        p,q=pos[a],pos[b]
        if 4 in(p[1],q[1]) or p[0]!=q[0]: S['alternance']+=k; continue
        if a==b: S['doublée']+=k; continue
        if p[1]==q[1]: S['même doigt']+=k; top[(a,b)]+=k; continue
        S['roulement intérieur' if q[1]>p[1] else 'roulement extérieur']+=k
        if abs(p[1]-q[1])==1 and abs(p[3]-q[3])>=2: S['ciseaux']+=k
        if {p[1],q[1]}=={2,3} and 0 in(p[2],q[2]): S['écartement']+=k
    for k,v in S.items(): r[k]=v/N
    sk=Counter((a[0],b[0]) for a,m,b in zip(seq,seq[1:],seq[2:]) if a and b and m); Ns=sum(sk.values())
    r['même doigt à une lettre près']=sum(k for (a,b),k in sk.items() if a!=b and pos[a][1]<4 and pos[a][:2]==pos[b][:2])/Ns
    red=tot=0
    for (a,b,c),k in Counter((a[0],b[0],c[0]) for a,b,c in zip(seq,seq[1:],seq[2:]) if a and b and c).items():
        tot+=k; p,q,s=pos[a],pos[b],pos[c]
        if p[0]==q[0]==s[0] and 4 not in(p[1],q[1],s[1]) and len({p[1],q[1],s[1]})>=2 and (q[1]-p[1])*(s[1]-q[1])<0: red+=k
    r['volte-face']=red/tot
    r['_top']=[(a,b,k/N) for (a,b),k in top.most_common(8)]; r['_manq']=manq.most_common(6); r['_nb']=nb
    return r
if __name__=='__main__':
    res={}
    for c,t in txt.items():
        for n,M,tb in(('bépo',Mb,B),('ergol',Me,names_e)):
            r=res[c,n]=mesure(t,M)
            tt=T if n=='bépo' else TE
            r['_top']=[((tt[tb[a]][0][0]+tt[tb[b]][0][0]),round(100*k,2)) for a,b,k in r['_top']]
    ks=[k for k in res['fr','bépo'] if k[0]!='_' and k!='doigts']
    print('%-30s'%''+''.join('%14s'%(c+' '+n) for c,n in res))
    for k in ks: print('%-30s'%k+''.join('%14.2f'%(r.get(k,0)*(1 if k in('éloignement','frappes par caractère') else 100)) for r in res.values()))
    for q,r in res.items(): print(q,'doigts',[round(100*x,1) for x in r['doigts']],r['_top'],r['_manq'],r['_nb'])
    json.dump({c+'|'+n:{k:v for k,v in r.items() if k[0]!='_'} for (c,n),r in res.items()},open('analyse.json','w'),ensure_ascii=False)
