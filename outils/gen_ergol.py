# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import re,tomllib
d=tomllib.load(open(SRC+'/ergol/keymaps/fr/ergol.toml','rb'))
R=['GRV 1 2 3 4 5 6 7 8 9 0 MINS EQL'.split(),'Q W E R T Y U I O P LBRC RBRC'.split(),'A S D F G H J K L SCLN QUOT BSLS'.split(),'NUBS Z X C V B N M COMM DOT SLSH'.split()]
DEAD={'^':'D_CIRC','´':'D_ACUT','`':'D_GRAV','¨':'D_DIAE','~':'D_TILD','¸':'D_CEDL','˚':'D_RING','ˇ':'D_CARN','/':'D_STRK','¯':'D_MACR','˘':'D_BREV','˛':'D_OGON','˙':'D_DOTA','”':'D_DACU',',':'D_COMB','µ':'D_GREC','¤':'D_CURR','*':'D_1DK'}
def lire(art):
    L=[l for l in art.strip('\n').split('\n') if '│' in l]
    out={}
    for r in range(4):
        h,b=[re.split('[│┃┆]',l)[1:-1] for l in L[2*r:2*r+2]]
        for k,x,y in zip(R[r],h,b):
            f=lambda c,i:(c.ljust(5)[i],c.ljust(5)[i-1]=='*')
            out[k]=(f(y,1),f(x,1),f(y,3),f(x,3))
    return out
def val(c):
    ch,dead=c
    if ch==' ': return 0
    if dead:
        return DEAD[ch]
    return ord(ch)
b=lire(d['base']);a=lire(d['altgr'])
T={}
for k in sum(R,[]):
    base,sh,o,osh=b[k]; _,_,g,gs=a[k]
    if sh[0].isalpha() and base[0]==' ': base=(sh[0].lower(),False)
    if o[0].isalpha() and not o[1] and osh[0]==' ' and o[0] not in 'µ': osh=({'ß':'ẞ'}.get(o[0],o[0].upper()),False)
    T[k]=[val(x) for x in (base,sh,g,gs,o,osh)]
sp=d['spacebar'];T['SPC']=[32]+[ord(sp[k]) for k in('shift','altgr','altgr_shift','1dk','1dk_shift')]
def c(v):
    if isinstance(v,str): return v
    if v==0: return '0'
    if v<128: return "'%s'"%({92:'\\\\',39:"\\'"}.get(v,chr(v)))
    return '0x%04X'%v
def code():
    o=[]
    for k in sum(R,['SPC']) if False else sum(R,[])+['SPC']:
        idx='[IDX_NUBS]' if k=='NUBS' else '[IDX(KC_%s)]'%k
        cm=' '.join(chr(v) if not isinstance(v,str) and v>127 and v not in(0xa0,0x202f,0x2011) else '' for v in T[k]).split()
        o.append('    %-15s = {%s},%s'%(idx,', '.join('%-6s'%c(v) for v in T[k]),' // '+' '.join(cm) if cm else ''))
    return '\n'.join(o)
if __name__=='__main__': print(code())
