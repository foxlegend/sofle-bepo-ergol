# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
# Ce que le bépo officiel (xkb fr(bepo)) sait faire, et ce que donne notre clavier à la même place
import re,sys
exec(open('sim.py').read().split("def run(script)")[0].replace(",dead_greek='µ',dead_currency='¤'",""))
import importlib,gen_mortes as G
t=open(KM+'/bepo_host.c').read()
tab=t.split('PROGMEM bepo[')[1].split('};')[0]
nm={'BP_'+k:v for k,v in re.findall(r'#define BP_(\w+)\s+(KC_\w+)\s',open(Q+'keymap_extras/keymap_bepo.h').read())}
al={'KC_GRV':'KC_GRAVE','KC_MINS':'KC_MINUS','KC_EQL':'KC_EQUAL','KC_QUOT':'KC_QUOTE','KC_BSLS':'KC_BACKSLASH','KC_COMM':'KC_COMMA','KC_SLSH':'KC_SLASH','KC_SPC':'KC_SPACE','KC_LBRC':'KC_LEFT_BRACKET','KC_RBRC':'KC_RIGHT_BRACKET','KC_SCLN':'KC_SEMICOLON'}
nom={'D_'+k:'dead_'+n for k,n in G.ORD}
our={}
for m in re.finditer(r"\[IDX(?:\((\w+)\)|_NUBS)\]\s*=\s*\{(.*?)\s*\},",tab):
    f=re.findall(r"'\\?.'|0x[0-9A-F]+|D_\w+|0",m[2]); k=nm.get(m[1],m[1]) if m[1] else 'KC_NONUS_BACKSLASH'
    our[kcs.get(al.get(k,k)) or kcs[k]]=[x[1:-1][-1] if x[0]=="'" else nom[x] if x[0]=='D' else None if x=='0' else chr(int(x,16)) for x in f]
dif=[(bepo[k][0],['seule','Maj','AltGr','Maj+AltGr'][i],a,b) for k in bepo for i,(a,b) in enumerate(zip(bepo[k],our[k])) if a!=b]
print(len(bepo)*4,'places comparées ; différences (touche, niveau, bépo officiel, nous) :'); [print('  ',d) for d in dif]
