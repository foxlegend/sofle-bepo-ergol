# SPDX-License-Identifier: GPL-2.0-or-later
import subprocess,os,re
src=open('test.py').read().split('tot=0')[0]; exec(src)
from PIL import Image
K=lambda n,v:'K %d %d %d\n'%(*(where[bych[n][0]][0] if n in bych else P(n)),v)
D=lambda n:K(n,1); Up=lambda n:K(n,0); t=lambda n:D(n)+Up(n)
NV,NM='TH_NAV','TH_NUM'
def run2(script):
    r=[]
    for e in ({},{'DROITE':'1'}):
        o=subprocess.run(['./vis'],input=script,capture_output=True,text=True,env={**os.environ,**e},check=True).stdout.splitlines()
        S=[l.split() for l in o]; r.append([(S[i],S[i+1]) for i in range(0,len(S),2)])
    return r
def im(v,s=4,on=(214,240,255)):
    a=Image.new('RGB',(32,128),(4,6,9)); 
    for i,b in enumerate(map(int,v[1:])):
        for k in range(8):
            if b>>k&1: a.putpixel((i%32,i//32*8+k),on)
    return a.resize((32*s,128*s),0)
if __name__=='__main__':
    W=lambda n:'T %d\n'%n
    sc=W(3000)+'S a\n'+W(6000)+'S b\n'+''.join(t(c) for c in 'bonjourtoutlemondevoici')+'S c\n'+W(200)+'S d\n'+D(NV)+W(260)+'S e\n'+W(100)+'S f\n'+W(600)+'S g\n'+Up(NV)+W(120)+'S h\n'+W(500)+D(NM)+W(900)+'S i\n'+Up(NM)+W(500)+D('KC_RALT')+W(1200)+'S j\n'+Up('KC_RALT')+W(400)+t('dead_circumflex')+W(1200)+'S k\n'+t(' ')+W(400)+D('TH_MAJ')+W(1200)+'S l\n'
    L,R=run2(sc); n=len(L); s=4
    sheet=Image.new('RGB',(6*(2*32*s+14+30),2*(128*s+20)),(40,42,48))
    for i in range(n):
        x=i%6*(2*32*s+44)+10;y=i//6*(128*s+20)+10
        sheet.paste(im(L[i][1]),(x,y)); sheet.paste(im(R[i][1]),(x+32*s+14,y))
    sheet.save('/tmp/o.png'); print(sheet.size)
