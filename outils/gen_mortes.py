from chemins import *
import yaml,unicodedata
Y={d['name']:d for d in yaml.safe_load(open(SRC+'/kalamine/kalamine/data/dead_keys.yaml'))}
ORD=[('CIRC','circumflex'),('ACUT','acute'),('GRAV','grave'),('DIAE','diaeresis'),('TILD','tilde'),('CEDL','cedilla'),('RING','abovering'),('CARN','caron'),('STRK','stroke'),('MACR','macron'),('BREV','breve'),('OGON','ogonek'),('DOTA','abovedot'),('DACU','doubleacute'),('COMB','belowcomma'),('DOTB','belowdot'),('GREC','greek'),('CURR','currency')]
P={}
for k,n in ORD:
    b,a=str(Y[n]['base']),str(Y[n]['alt'])
    b,a=(unicodedata.normalize('NFC',x) if len(b)!=len(a) else x for x in (b,a))
    assert len(b)==len(a),(n,len(b),len(a)); assert all(ord(c)<65536 for c in a+b)
    P[k]=(list(zip(b,a)),str(Y[n]['alt_space']),str(Y[n]['alt_self']))
# cornu et crochet (vietnamien, langues africaines) : absents de kalamine, pris dans les tables Compose de X11
import re
for k,n in (('CORN','horn'),('CROC','hook')):
    pr=re.findall(r'^<dead_%s> +<([A-Za-z])>\s*:\s*"(.)"'%n,open('/usr/share/X11/locale/en_US.UTF-8/Compose',errors='ignore').read(),re.M)
    P[k]=(sorted(pr),chr(0x31B if k=='CORN' else 0x309),chr(0x31B if k=='CORN' else 0x309)); ORD.append((k,n))
if __name__=='__main__':
    o=['// SPDX-License-Identifier: GPL-2.0-or-later','// Touches mortes : lettre -> caractère accentué. Inclus par bepo_host.c.','// Tables de kalamine (https://github.com/OneDeadKey/kalamine), licence MIT,','// Copyright (c) 2018 Fabien Cazenave, dont Ergo-L est issu. Cornu et crochet : X11.','#pragma once','','typedef struct {','    uint16_t base, cp;','} paire_t;','','// clang-format off','static const paire_t PROGMEM paires[] = {']
    deb=[0]
    for k,n in ORD:
        o.append('    // %s'%n)
        pr=['{0x%04X,0x%04X}'%(ord(b),ord(a)) for b,a in P[k][0]]
        for i in range(0,len(pr),7): o.append('    '+','.join(pr[i:i+7])+',')
        deb.append(deb[-1]+len(pr))
    o+=['};','','// Début de chaque touche morte dans le tableau ci-dessus, dans l\'ordre des codes D_*','static const uint16_t PROGMEM paires_debut[] = {'+', '.join(map(str,deb))+'};','','// Suivie d\'une espace (règle d\'Ergo-L), et doublée','static const uint16_t PROGMEM dead_espace[] = {'+', '.join('0x%04X'%ord(P[k][1]) for k,_ in ORD)+'};','static const uint16_t PROGMEM dead_alone[]  = {'+', '.join('0x%04X'%ord(P[k][2]) for k,_ in ORD)+'};','// clang-format on','']
    open(KM+'/mortes.h','w').write('\n'.join(o)); print(deb[-1],'paires')
