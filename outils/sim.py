# SPDX-License-Identifier: GPL-2.0-or-later
from chemins import *
import re,subprocess,unicodedata,json,itertools,random
Q=SRC+'/qmk_firmware/quantum/'
kcs={}
src=open(Q+'keycodes.h').read()
for m in re.finditer(r'^\s+(KC_\w+)\s*=\s*(0x[0-9A-F]+|KC_\w+)',src,re.M):
    v=m[2]; kcs[m[1]]=int(v,16) if v.startswith('0x') else kcs.get(v)
def host(fn):
    """table PC cible reconstruite depuis l'en-tete QMK : (kc,shift,altgr)->(char,dead)"""
    d={};al={}
    for l in open(Q+'keymap_extras/'+fn):
        m=re.match(r'#define (\w+)\s+(\S+)\s*// (.*)$',l)
        if not m: continue
        e=m[2];sh='S(' in e; ag='ALGR(' in e
        base=re.sub(r'S\(|ALGR\(|\)','',e); 
        if base in al: kc,s0,a0=al[base]; sh|=s0; ag|=a0
        else: kc=kcs[base]
        al[m[1]]=(kc,sh,ag)
        c=m[3].strip(); dead='(dead)' in c; c=c.replace('(dead)','').strip()
        if c=='(backslash)': c='\\'
        assert len(c)==1,(l,c)
        if c=='´' and dead: c="'"
        if c=='¨' and dead and 'us_int' in fn: c='"'
        if c.isalpha() and c.lower()!=c.upper() and c not in 'µ' or c in 'ß':
            if c!='ß':
                if (kc,sh,ag) in d: continue
                if c.lower()!=c and fn.startswith('keymap_us') or (not ag and c.isascii()):
                    d[kc,False,ag]=(c.lower(),False); d.setdefault((kc,True,ag),(c.upper(),False)); continue
        d[kc,sh,ag]=(c,dead)
    d[kcs['KC_SPACE'],False,False]=(' ',False);d[kcs['KC_SPACE'],True,False]=(' ',False)
    return d
US=host('keymap_us_international.h');FR=host('keymap_french.h')
comb={'^':'\u0302',"'":'\u0301','`':'\u0300','"':'\u0308','¨':'\u0308','~':'\u0303'}
KP={kcs['KC_KP_%d'%i]:i for i in range(10)}
class PC:
    def __init__(s,table,winc=False): s.t=table;s.winc=winc==1;s.hexa=winc==2;s.out='';s.sc=[];s.prev=set();s.pm=0;s.dead=None;s.alt=None;s.num=True;s.comp=None
    def emit(s,c):
        if s.comp is not None: s.comp+=c
        else: s.out+=c
    def report(s,mods,keys):
        if s.pm&4 and not mods&4 and s.alt: 
            if s.alt[0]=='+': assert s.hexa and len(s.alt)==5,s.alt; s.emit(chr(int(s.alt[1:],16)))
            else: assert s.alt[0]=='0'; s.emit(bytes([int(s.alt)]).decode('cp1252'))
            s.alt=None
        if mods&4 and not s.pm&4: s.alt=''
        for k in keys:
            if k not in s.prev: s.down(k,mods)
        s.prev=set(keys);s.pm=mods
    def down(s,k,mods):
        sh=bool(mods&0x22);ag=bool(mods&0x40);ctl=mods&0x11;alt=mods&4;gui=mods&0x88
        if k in KP and alt and s.num: s.alt+=str(KP[k]);return
        if alt and k==kcs['KC_KP_PLUS']: s.alt='+';return
        if alt and s.alt and s.alt[0]=='+':
            c=s.t[k,False,False][0]; assert c in 'abcdef',c; s.alt+=c; return
        if k==kcs['KC_NUM_LOCK']: s.num=not s.num;return
        if k==kcs['KC_SCROLL_LOCK'] and s.winc: s.comp='';return
        if k==kcs['KC_ENTER']:
            if s.comp is not None: c=s.comp;s.comp=None;assert c[0]=='u';s.out+=chr(int(c[1:],16))
            else: s.out+='\n'
            return
        if (ctl or alt or gui): s.sc.append((mods,k,s.t.get((k,sh,ag),('?',0))[0]));return
        if (k,sh,ag) not in s.t: s.emit('<%d>'%k);return
        c,d=s.t[k,sh,ag]
        if s.dead:
            dd=s.dead;s.dead=None
            if c==' ' : s.emit(dd);return
            r=unicodedata.normalize('NFC',c+comb[dd])
            if dd=="'" and c in 'cC': r={'c':'ç','C':'Ç'}[c]
            if len(r)==1 and not d: s.emit(r)
            else: s.emit(dd+c)
            return
        if d: s.dead=c
        else: s.emit(c)
# bépo de référence : xkb
names=dict(dollar='$',numbersign='#',endash='–',paragraph='¶',quotedbl='"',emdash='—',doublelowquotemark='„',guillemotleft='«',guillemotright='»',less='<',greater='>',leftdoublequotemark='“',rightdoublequotemark='”',parenleft='(',parenright=')',bracketleft='[',bracketright=']',lessthanequal='≤',greaterthanequal='≥',at='@',asciicircum='^',plus='+',plusminus='±',notsign='¬',minus='-',onequarter='¼',slash='/',division='÷',onehalf='½',asterisk='*',multiply='×',threequarters='¾',equal='=',degree='°',notequal='≠',minutes='′',percent='%',grave='`',permille='‰',seconds='″',bar='|',brokenbar='¦',eacute='é',Eacute='É',ampersand='&',section='§',oe='œ',OE='Œ',egrave='è',Egrave='È',exclam='!',exclamdown='¡',eth='ð',ETH='Ð',schwa='ə',SCHWA='Ə',ae='æ',AE='Æ',ugrave='ù',Ugrave='Ù',EuroSign='€',comma=',',semicolon=';',rightsinglequotemark='’',copyright='©',thorn='þ',THORN='Þ',ssharp='ß',registered='®',trademark='™',masculine='º',ccedilla='ç',Ccedilla='Ç',ecircumflex='ê',Ecircumflex='Ê',agrave='à',Agrave='À',backslash='\\',braceleft='{',braceright='}',leftsinglequotemark='‘',period='.',colon=':',ellipsis='…',periodcentered='·',asciitilde='~',apostrophe="'",question='?',questiondown='¿',dagger='†',doubledagger='‡',ordfeminine='ª',space=' ',nobreakspace='\u00a0',underscore='_',dead_greek='µ',dead_currency='¤')
xk={'TLDE':'KC_GRAVE','BKSL':'KC_BACKSLASH','LSGT':'KC_NONUS_BACKSLASH','SPCE':'KC_SPACE'}
for r,ks in (('AE','1 2 3 4 5 6 7 8 9 0 MINUS EQUAL'),('AD','Q W E R T Y U I O P LEFT_BRACKET RIGHT_BRACKET'),('AC','A S D F G H J K L SEMICOLON QUOTE'),('AB','Z X C V B N M COMMA DOT SLASH')):
    for i,k in enumerate(ks.split()): xk['%s%02d'%(r,i+1)]='KC_'+k
bepo={}
blk=open('/usr/share/X11/xkb/symbols/fr').read().split('xkb_symbols "bepo" {')[1].split('\n};')[0]
for m in re.finditer(r'key <(\w+)>\s*\{.*?\[([^\]]*)\]',blk):
    n,b=m[1],m[2]
    if n not in xk: continue
    m2=re.search(r'key <%s>.*?\[\s*([^"\]]*?)\s*\]\s*\}'%n,blk)
    m2=re.findall(r'key <%s>[^\n]*\[([^\[\]]*)\]\s*\}'%n,blk)
    lv=[x.strip() for x in m2[0].split(',')]
    o=[]
    for x in lv:
        if len(x)==1:o.append(x)
        elif re.match(r'U[0-9A-F]{4}$',x):o.append(chr(int(x[1:],16)))
        elif x in names:o.append(names[x])
        else:
            assert x.startswith('dead'),x; o.append(x)
    bepo[kcs[xk[n]]]=o+[None]*(4-len(o))
assert len(bepo)==49,len(bepo)
def run(script):
    return subprocess.run(['./t'],input=script,capture_output=True,text=True,check=True).stdout
def play(script,table,winc=False,num=True):
    pc=PC(table,winc);pc.num=num
    res={};cur=None
    for l in run(script).splitlines():
        if l[0]=='#':
            if cur is not None: res[cur]=(pc.out,pc.sc,pc.pm,pc.prev,pc.dead)
            cur=l[1:].strip();pc.out='';pc.sc=[]
        elif cur is not None:
            p=list(map(int,l.split()[1:]));pc.report(p[0],p[1:])
    res[cur]=(pc.out,pc.sc,pc.pm,pc.prev,pc.dead)
    return res
