# SPDX-License-Identifier: GPL-2.0-or-later
# Bépo : couverture complète, sur les trois PC et les trois modes d'envoi
src_=open('test_ergol.py').read().split("ini='N 1")[0]; exec(src_)
import gen_mortes as GM
off={}  # bépo officiel : relu tel quel
exec(open('audit_bepo.py').read().split("print(len(bepo)")[0].split("import importlib")[0].split("dead_currency='¤'\",\"\"))")[0]+"dead_currency='¤'\",\"\"))")
off={k:list(v) for k,v in bepo.items()}
exec(open('test.py').read().split('tot=0')[0])
P=lambda k:pos[B.index({'KC_ESC':'CTL_ESC','KC_LCTL':'CTL_ESC'}.get(k,k))]
SH,AG,NAV,NUM=P('KC_LSFT'),P('KC_RALT'),P('TH_NAV'),P('TH_NUM')
ici={}
for i,k in enumerate(B):
    if k in bp: ici.setdefault(bp[k],pos[i])
def g(kc,lv): 
    m=([SH] if lv&1 else [])+([AG] if lv&2 else []); return ''.join(map(d,m))+d(ici[kc])+u(ici[kc])+''.join(map(u,reversed(m)))
E,PC_=kcs['KC_MINUS'],kcs['KC_EQUAL']
voie={}
for kc,l in off.items():
    if kc not in ici: continue
    l=['=','°','%','≠'] if kc==E else l
    for lv,c in enumerate(l):
        if c: voie.setdefault(c,g(kc,lv))
CHN={'CH_ECIR':'ê','CH_EURO':'€','CH_PERM':'‰','CH_PRIM':'′','CH_DPRM':'″','CH_DEG':'°'}
for L_,t_ in ((N,NAV),(M,NUM)):
    for i,k in enumerate(L_):
        if k in CHN: voie.setdefault(CHN[k],d(t_)+'T 250\n'+d(pos[i])+u(pos[i])+u(t_))
i=N.index('CH_ECIR'); voie.setdefault('Ê',d(NAV)+'T 250\n'+d(SH)+d(pos[i])+u(pos[i])+u(SH)+u(NAV))
voie['µ']=g(kcs[bp_['BP_G']] if 0 else [k for k in off if off[k][0]=='g'][0],3)
tous=[c for l in off.values() for c in l if c]
print('caractères et touches mortes du bépo officiel :',len(set(tous)),'; sans aucun chemin :',sorted(set(tous)-set(voie)))
def l1(x):
    try: x.encode('cp1252'); return True
    except: return False
for hn,(h,T) in (('US',(0,US)),('AZERTY',(1,FR)),('BEPO',(2,None))):
    if T is None:
        T={}
        dn={'dead_circumflex':'^','dead_acute':"'",'dead_grave':'`','dead_diaeresis':'¨','dead_tilde':'~'}
        for kc,l in off.items():
            for lv,c in enumerate(l):
                if c and len(c)==1: T[kc,bool(lv&1),bool(lv&2)]=(c,False)
                elif c in dn: T[kc,bool(lv&1),bool(lv&2)]=(dn[c],True)
    direct={v[0] for v in T.values() if not v[1]}
    for w in ((0,1,2) if h<2 else (0,)):
        s='H %d\nD 0\nW %d\nN 1\n'%(h,w);exp={}
        for j,(c,q) in enumerate(voie.items()):
            if len(c)>1: continue
            s+='#c%d\n'%j+q; exp['c%d'%j]=c if w or l1(c) or c in direct else {'\u202f':'\u00a0'}.get(c,'')
        n1=len(exp)
        if h<2:
            for k_,nom in GM.ORD:
                q=voie['dead_'+nom]; prs,esp,soi=GM.P[k_]
                for b_,x in prs+[(' ',soi),(None,soi)]:
                    if b_ and b_ not in voie: continue
                    s+='#%s+%s\n'%(nom,{' ':'esp'}.get(b_,b_))+q+(voie[b_] if b_ else q); exp['%s+%s'%(nom,{' ':'esp'}.get(b_,b_))]=x if w or l1(x) or x in direct else ''
        r=play(s,T,w); bad=[(k,exp[k],r[k][0]) for k in exp if r[k][0]!=exp[k] or r[k][2] or r[k][3] or (r[k][4])]
        print(hn,('sans','WinCompose','code Windows')[w],n1,'caractères +',len(exp)-n1,'accents, écarts :',len(bad),bad[:6])
